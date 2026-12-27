#include "plant_web.h"
#include "scene.h"
#include "interaction.h"
#include "board.h"
#include "lwip_comm.h"
#include "lwip/tcp.h"
#include "malloc.h"
#include "web_page.h"
#include <string.h>
#include <stdio.h>

/* One request per connection. Keep each response alive until all segments
 * have been queued. The compressed document lives in flash, not the heap. */
typedef struct {
    unsigned busy,n,left,idle;
    const unsigned char *next;
    char buf[2048];
} Session;
static Session clients[4];
static unsigned active;
static const char bad[]="HTTP/1.0 400 Bad Request\r\nConnection: close\r\n\r\n";
static const char conflict[]="HTTP/1.0 409 Conflict\r\nConnection: close\r\n\r\n";
static const char missing[]="HTTP/1.0 404 Not Found\r\nConnection: close\r\n\r\n";
static const char redirect[]="HTTP/1.0 303 See Other\r\nLocation: /\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
static void release(void *arg,err_t e){(void)e;if(arg)((Session*)arg)->busy=0;}
static err_t finish(struct tcp_pcb *pcb,Session *cl){
    cl->busy=0;tcp_arg(pcb,NULL);tcp_recv(pcb,NULL);tcp_err(pcb,NULL);
    tcp_sent(pcb,NULL);tcp_poll(pcb,NULL,0);
    if(tcp_close(pcb)!=ERR_OK){tcp_abort(pcb);return ERR_ABRT;}return ERR_OK;
}
static err_t pump(Session *s,struct tcp_pcb *pcb){
    while(s->left && tcp_sndbuf(pcb)){
        unsigned len=tcp_sndbuf(pcb);
        if(len>TCP_MSS)len=TCP_MSS;
        if(len>s->left)len=s->left;
        if(tcp_write(pcb,s->next,(u16_t)len,TCP_WRITE_FLAG_COPY)!=ERR_OK)break;
        s->next+=len;s->left-=len;s->idle=0;
    }
    tcp_output(pcb);
    return s->left?ERR_OK:finish(pcb,s);
}
static err_t sent(void *arg,struct tcp_pcb *pcb,u16_t n){
    Session *s=arg;(void)n;s->idle=0;return pump(s,pcb);
}
static err_t timeout(void *arg,struct tcp_pcb *pcb){
    Session *s=arg;
    if(++s->idle>5)return finish(pcb,s);
    return s->next?pump(s,pcb):ERR_OK;
}
static const char *snapshot(Session *s){
    Garden *g=app_plant();History *h=&charts[demo];unsigned j,hour,minute;
    char *p=s->buf;int n;
    board_time(&hour,&minute);
    n=snprintf(p,sizeof(s->buf),
      "HTTP/1.0 200 OK\r\nContent-Type: application/json\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"
      "{\"demo\":%u,\"scenario\":%u,\"species\":%u,\"growth\":%u,\"water\":%u,\"feed\":%u,\"rain\":%u,"
      "\"valid\":%u,\"stale\":%u,\"temp\":%d,\"humidity\":%d,\"climate\":%u,\"light\":%u,\"screen\":%u,\"hour\":%u,\"minute\":%u,"
      "\"oled\":%d,\"cam\":%d,\"fps\":%d,\"flip\":%d,\"mode\":%d,\"imu\":%d,\"tilt\":%d,\"shakes\":%u,\"surprise\":%d,"
      "\"ap\":%d,\"ps\":%d,\"als\":%d,\"base\":%d,\"near\":%d,\"events\":%u,\"last\":%u,\"moving\":%d,\"history\":[",
      (unsigned)demo,(unsigned)scenario,g->species,g->growth,g->water,g->feed,g->rain,
      g->valid,demo?0:sample_missed,g->temp,g->humidity,(unsigned)garden_climate(g),light,screen,hour,minute,
      io.oled,io.cam,io.fps,io.flip,io.mode,io.imu,io.tilt,io.shakes,io.surprise,
      io.ap&&io.valid,io.ps,io.als,io.base,io.nearby,io.events,io.last,io.moving);
    if(n<0 || (unsigned)n>sizeof(s->buf)-60*16-4)return bad;
    p+=n;
    for(j=0;j<h->n && j<60;j++){
        unsigned i=(h->pos+60-h->n+j)%60;
        if(j)*p++=',';
        if(h->t[i]==-128){memcpy(p,"null",4);p+=4;}
        else p+=sprintf(p,"[%d,%u]",(int)h->t[i],(unsigned)h->h[i]);
    }
    strcpy(p,"]}");return s->buf;
}
static unsigned command(const char *name){
    static const struct {const char *label;unsigned id;} cmds[]={
        {"water",WEB_WATER},{"feed",WEB_FEED},{"cal",WEB_CAL},{"live",WEB_LIVE},
        {"demo",WEB_DEMO},{"seed",WEB_SEED},{"flip",WEB_FLIP},
        {"plant0",10},{"plant1",11},{"plant2",12},{"light0",20},{"light1",21},{"light2",22},
        {"weather0",30},{"weather1",31},{"weather2",32},{"weather3",33},
        {"input0",40},{"input1",41},{"input2",42},{"input3",43},
        {"page0",50},{"page1",51},{"page2",52},{"page3",53}};
    unsigned i;
    for(i=0;i<sizeof(cmds)/sizeof(cmds[0]);i++)if(!strcmp(name,cmds[i].label))return cmds[i].id;
    return 0;
}
static const char *route(Session *s){
    char *line=s->buf,*end=strstr(line," HTTP/1.");unsigned cmd;
    if(!end || end>strstr(line,"\r\n"))return bad;
    *end=0;
    if(!strcmp(line,"GET /state"))return snapshot(s);
    if(!strcmp(line,"GET /"))return (const char*)web_page;
    if(!strcmp(line,"POST /water")){app_control(WEB_WATER);return redirect;}
    if(strncmp(line,"POST /do/",9))return missing;
    if((line[9]!='0' && line[9]!='1') || line[10]!='/')return bad;
    if(line[9]-'0'!=demo)return conflict;
    cmd=command(line+11);
    if(!cmd)return bad;
    if((!demo && (cmd==WEB_SEED || (cmd>=WEB_WEATHER && cmd<WEB_INPUT))) ||
       (!io.cam && (cmd==WEB_FLIP || cmd==WEB_INPUT || cmd==WEB_INPUT+2)))return conflict;
    app_control(cmd);return snapshot(s);
}
static err_t receive(void *arg,struct tcp_pcb *pcb,struct pbuf *b,err_t error){
    Session *s=arg;const char *resp;
    if(!b)return s->left?ERR_OK:finish(pcb,s);
    tcp_recved(pcb,b->tot_len);
    if(s->next){pbuf_free(b);return ERR_OK;}
    if(error!=ERR_OK || s->n+b->tot_len>=sizeof(s->buf)){pbuf_free(b);return finish(pcb,s);}
    s->n+=pbuf_copy_partial(b,s->buf+s->n,b->tot_len,0);pbuf_free(b);s->buf[s->n]=0;
    if(!strstr(s->buf,"\r\n\r\n"))return ERR_OK;
    resp=route(s);s->next=(const unsigned char*)resp;
    s->left=s->next==web_page?sizeof(web_page):strlen(resp);
    return pump(s,pcb);
}
static err_t accept_client(void *arg,struct tcp_pcb *pcb,err_t e){
    unsigned i;(void)arg;(void)e;
    for(i=0;i<4;i++)if(!clients[i].busy){
        Session *s=&clients[i];s->busy=1;s->n=s->left=s->idle=0;s->next=NULL;
        tcp_arg(pcb,s);tcp_recv(pcb,receive);tcp_err(pcb,release);tcp_sent(pcb,sent);tcp_poll(pcb,timeout,2);return ERR_OK;
    }
    tcp_abort(pcb);return ERR_ABRT;
}
unsigned web_start(void){
    static unsigned initialized;
    struct tcp_pcb *pcb,*listener;
    if(active)return 1;
    if(!initialized){
        my_mem_init(SRAMIN);
        if(lwip_comm_init())return 2;
        initialized=1;
    }
    pcb=tcp_new();if(!pcb)return 2;
    if(tcp_bind(pcb,IP_ADDR_ANY,80)!=ERR_OK){tcp_close(pcb);return 2;}
    listener=tcp_listen(pcb);if(!listener){tcp_close(pcb);return 2;}
    tcp_accept(listener,accept_client);active=1;return 1;
}
void web_poll(void){
    unsigned count=6;
    if(!active)return;
    while(count-- && ETH_GetRxPktSize(ETH_Handler.RxDesc))lwip_pkt_handle();
    lwip_periodic_handle();
}
