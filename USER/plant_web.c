#include "plant_web.h"
#include "lwip_comm.h"
#include "lwip/tcp.h"
#include "malloc.h"
#include <string.h>
#include <stdio.h>

/* Optional, direct Ethernet connection. lwIP is polled only in main context. */
typedef struct { unsigned busy,n;char req[768]; } Session;
static Session clients[4];
static unsigned active,water;
static const Garden *current;
static unsigned example_mode;
static char answer[2400];
static const char body[]=
"HTTP/1.0 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"
"<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width, initial-scale=1'>"
"<title>\344\270\200\347\233\206\346\231\264\351\233\250</title><style>body{margin:8vh auto;width:88%%;max-width:560px;background:#123334;color:#fdf7de;font:18px/1.8 sans-serif}"
"small{color:#a7ebae}b{font-size:30px;color:#65d7ea}button{padding:12px 24px;border:0;background:#ffe09b;color:#153634;font-weight:bold;border-radius:10px;font-size:18px}a{color:#bdf5dc}</style>"
"<small>PLANT LAB &nbsp; / &nbsp; %s</small><h1>\344\270\200\347\233\206\346\231\264\351\233\250 \302\267 %s</h1>"
"<p>\346\260\224\346\270\251 <b>%s</b> &nbsp; \347\233\270\345\257\271\346\271\277\345\272\246 <b>%s</b></p>"
"<p>\347\224\237\351\225\277\345\200\274 %u / 100\343\200\200\350\231\232\346\213\237\346\260\264\345\210\206 %u / 100</p><form method=post action=/water><button>\346\265\207\346\260\264 +25</button> &nbsp; <a href=/>\345\210\267\346\226\260\347\212\266\346\200\201</a></form>"
"<p><small>\345\275\223\345\211\215\351\241\265\351\235\242\344\270\216\345\274\200\345\217\221\346\235\277\346\250\241\345\274\217\345\220\214\346\255\245\357\274\214\346\274\224\347\244\272\346\225\260\346\215\256\344\270\216\345\256\236\346\265\213\346\225\260\346\215\256\347\213\254\347\253\213\343\200\202</small></p>";
static const char *names[]={"\345\220\221\346\227\245\350\221\265","\344\273\231\344\272\272\346\216\214","\346\250\261\350\212\261\346\240\221"};
static void release(void *arg,err_t e){(void)e;if(arg)((Session*)arg)->busy=0;}
static err_t finish(struct tcp_pcb *pcb,Session *cl)
{
    cl->busy=0;tcp_arg(pcb,NULL);tcp_recv(pcb,NULL);tcp_err(pcb,NULL);tcp_poll(pcb,NULL,0);
    if(tcp_close(pcb)!=ERR_OK){tcp_abort(pcb);return ERR_ABRT;}return ERR_OK;
}
static err_t timeout(void *arg,struct tcp_pcb *pcb){return finish(pcb,(Session*)arg);}
static err_t receive(void *arg,struct tcp_pcb *pcb,struct pbuf *b,err_t error)
{
    Session *s=arg;
    const char *resp="HTTP/1.0 404 Not Found\r\nConnection: close\r\n\r\n";
    char t[16],h[16];
    if(!b)return finish(pcb,s);
    tcp_recved(pcb,b->tot_len);
    if(error!=ERR_OK || s->n+b->tot_len>=sizeof(s->req)){pbuf_free(b);return finish(pcb,s);}
    s->n+=pbuf_copy_partial(b,s->req+s->n,b->tot_len,0);pbuf_free(b);s->req[s->n]=0;
    if(!strstr(s->req,"\r\n"))return ERR_OK;
    if(!strncmp(s->req,"POST /water HTTP/",17)) {
        water=1;resp="HTTP/1.0 303 See Other\r\nLocation: /\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
    } else if(!strncmp(s->req,"GET / HTTP/",11)) {
        if(current->valid){sprintf(t,"%d C",current->temp);sprintf(h,"%d%%",current->humidity);}
        else {strcpy(t,"--");strcpy(h,"--");}
        sprintf(answer,body,example_mode?"\346\274\224\347\244\272":"\345\256\236\346\265\213",names[current->species],t,h,current->growth,current->water);resp=answer;
    }
    if(tcp_write(pcb,resp,(u16_t)strlen(resp),TCP_WRITE_FLAG_COPY)==ERR_OK)tcp_output(pcb);
    return finish(pcb,s);
}
static err_t accept_client(void *arg,struct tcp_pcb *pcb,err_t e)
{
    unsigned i;(void)arg;(void)e;
    for(i=0;i<4;i++)if(!clients[i].busy){
        clients[i].busy=1;clients[i].n=0; tcp_arg(pcb,&clients[i]);
        tcp_recv(pcb,receive);tcp_err(pcb,release);tcp_poll(pcb,timeout,10);return ERR_OK;
    }
    tcp_abort(pcb);return ERR_ABRT;
}
unsigned web_start(void)
{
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
unsigned web_poll(Garden *g,unsigned demo)
{
    unsigned count=6;
    if(!active)return 0;
    current=g;example_mode=demo;
    while(count-- && ETH_GetRxPktSize(ETH_Handler.RxDesc))lwip_pkt_handle();
    lwip_periodic_handle();
    if(water){water=0;return 1;}return 0;
}
