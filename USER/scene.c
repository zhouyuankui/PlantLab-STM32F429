#include "interaction.h"
#include "scene.h"
#include "assets.h"
#include <stdio.h>
#include <string.h>
/* 480x272 RGB565, off-screen page in unused space inside the original LTDC reservation. */
#ifdef HOST_PREVIEW
static uint16_t page[480*272];
#else
#define page ((uint16_t*)0xC0080000UL)
#endif
uint16_t *scene_buffer(void){return page;}
unsigned screen,light,network;
History charts[2];
void history_add(const Garden *g,unsigned demo){
    History *r=&charts[demo];
    r->t[r->pos]=g->valid?g->temp:-128;
    r->h[r->pos]=g->humidity;
    r->pos=(r->pos+1)%60;if(r->n<60)++r->n;
}
#define RGB(n) ((uint16_t)((((n)>>19)<<11)|((((n)>>10)&63)<<5)|(((n)>>3)&31)))
#define PINE RGB(0x102f32)
#define INK RGB(0x153634)
#define MILK RGB(0xfff9dc)
#define MINT RGB(0xa7ebae)
#define SEA RGB(0x65d7ea)
#define SUN RGB(0xffcc66)
#define GRAY RGB(0x9bbdb7)
#define ROSE RGB(0xff9788)
static int bend;
static void box(int x,int y,int w,int h,uint16_t col){
    int i,j;uint16_t *p;
    if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
    if(x+w>480)w=480-x;
    if(y+h>272)h=272-y;
    if(w<=0||h<=0)return;
    for(j=0;j<h;j++){
        int a=x,b=x+w;
        if(bend && j+y<160){
            int offset=bend*(160-j-y)/50;
            a+=offset;b+=offset;if(a<0)a=0;if(b>312)b=312;
            if(a>=b)continue;
        }
        p=page+(j+y)*480+a;for(i=a;i<b;i++)*p++=col;
    }
}
static void type(int x,int y,const char *s,int cn,uint16_t col,int k){
    int i,j,a,b,n,w=cn?16:10;const uint16_t *glyph;
    while(*s){
        n=(unsigned char)*s++-(cn?1:32);
        glyph=(cn?cn_font:eng_font)+n*18;
        for(j=0;j<18;j++)for(i=0;i<w;i++)if(glyph[j]&(1U<<i)){
            for(a=0;a<k;a++)for(b=0;b<k;b++){
                int xx=x+i*k+a, yy=y+j*k+b;
                if((unsigned)xx<480 && (unsigned)yy<272)page[yy*480+xx]=col;
            }
        }
        x+=w*k;
    }
}
#define txt(x,y,s,c) type(x,y,s,0,c,1)
#define cn(x,y,s,c) type(x,y,s,1,c,1)
static void tile(int x,int y,int w,int h,uint16_t c){box(x*2,y*2,w*2,h*2,c);}
static void disk(int x,int y,int r,uint16_t c){
    int j,k=r;
    for(j=0;j<=r;j++){while(k*k+j*j>r*r)--k;tile(x-k,y+j,k*2+1,1,c);if(j)tile(x-k,y-j,k*2+1,1,c);}
}
static void star(int x,int y,uint16_t color){tile(x-2,y,5,1,color);tile(x,y-2,1,5,color);}
static int swing(unsigned f){static const int v[]={0,1,1,2,2,2,1,1,0,-1,-1,-2,-2,-2,-1,-1};return v[f%16];}
static void sky(unsigned theme,unsigned f,Climate c){
    const uint16_t *bg=theme==1?bg1:theme==2?bg2:theme==3?bg3:bg0;
    int y,x,i;uint16_t *line;uint16_t shade=theme==1?RGB(0x6c789c):theme==2?RGB(0xd8e6ed):MILK;
    for(y=0;y<122;y++){
        line=page+y*960;
        for(x=0;x<156;x++)line[x*2]=line[x*2+1]=line[x*2+480]=line[x*2+481]=*bg++;
    }
    if(theme==1){disk(123,23,10,MILK);disk(127,19,9,RGB(0x273a68));star(40,24+swing(f),SUN);star(99,38-swing(f),MILK);}
    else if(theme!=2){disk(125,24,13,RGB(0xffde80));disk(125,24,10,RGB(0xfff69b));}
    for(i=0;i<3;i++){
        x=(int)((f/3U+i*69)%205)-24; y=30+((i*17)%35);
        if(x>137)continue;
        disk(x,y,5,shade);disk(x+7,y-3,7,shade);disk(x+13,y,5,shade);tile(x-7,y,28,5,shade);
    }
    if(c==DAMP || c==CHILLY){for(i=0;i<29;i++){
        x=3+i*41%150;y=5+(int)((f*(c==DAMP?4:1)+i*57)%85);
        if(c==DAMP)tile(x,y,1,4,RGB(0xddfaff));else if(i%3==0)star(x,y,MILK);else tile(x,y,2,2,MILK);
    }}
}
static void petal(int x,int y,int dir,int droop){
    int i,h,yy;
    for(i=0;i<=20;i++){
        h=(i<10?i:20-i)*6/10;yy=y+(droop?i/2:-i/2);
        tile(x+i*dir,yy-h,1,2*h+2,RGB(0x145349));
        if(h>0)tile(x+i*dir,yy-h+1,1,h,RGB(0x98d748));
        if(h>1)tile(x+i*dir,yy+1,1,h-1,RGB(0x429e4b));
    }
}
static void blossom(int x,int y){
    static const int dx[]={0,5,9,10,9,5,0,-5,-9,-10,-9,-5};
    static const int dy[]={-10,-9,-5,0,5,9,10,9,5,0,-5,-9};int i;
    for(i=0;i<12;i++)disk(x+dx[i],y+dy[i],5,RGB(0xaa561e));
    for(i=0;i<12;i++)disk(x+dx[i],y+dy[i],4,i%2?RGB(0xffdc31):RGB(0xffb923));
    disk(x,y,8,RGB(0x77392a));disk(x,y,6,RGB(0x9c4b21));
    for(i=-3;i<=3;i+=3){tile(x+i,y-3,2,2,SUN);tile(x+i-1,y+1,2,2,RGB(0x562a25));}
}
static void tree(int x,int y,int size,unsigned f,int pink){
    int i,a,b,r;uint16_t trunk=RGB(0x6a392d);
    tile(x-4,y,9,84-y,trunk);tile(x-2,y,3,83-y,RGB(0xab5d37));
    for(i=0;i<14;i++){tile(x-i-2,y+15-i,4,3,trunk);tile(x+i,y+18-i,3,3,trunk);}
    for(i=0;i<9;i++){
        a=x+((i*13)%33-16)*size/12;b=y+((i*19)%23-12)*size/12;r=size-(i%3);
        disk(a,b,r+1,pink?RGB(0x923e57):INK);disk(a,b,r,pink?RGB(0xed7899):RGB(0x4b9d64));
        disk(a-1,b-3,r-2,pink?RGB(0xffb6c1):RGB(0x9bce59));
        if(pink)star(a-2,b-3,MILK);
    }
    if(pink)for(i=0;i<6;i++)tile(44+i*13+swing(f+i),y+4+(f+i*19)%43,2,2,RGB(0xffc2d0));
}
static void cactus(int x,int y,unsigned growth){
    int i,dy,dx;uint16_t dark=RGB(0x13584b),green=RGB(0x4cb877);
    for(i=-1;i<=1;i+=2){dx=x+i*16;dy=y+(i>0?8:13);if(dy>69)continue;
        disk(dx,dy,5,dark);tile(dx-5,dy,11,14,dark);tile(i>0?x:dx,dy+6,17,10,dark);
        disk(dx,dy,3,green);tile(dx-3,dy,7,12,green);tile(i>0?x:dx,dy+8,17,6,green);
    }
    disk(x,y,10,dark);tile(x-10,y,21,85-y,dark);disk(x,y,8,green);tile(x-8,y,17,83-y,green);
    tile(x-6,y,3,82-y,RGB(0xa1dc79));tile(x+4,y,3,82-y,RGB(0x1a8661));
    for(i=y+3;i<80;i+=7){tile(x,i,2,1,MILK);tile(x+6,i-3,1,1,MILK);}
    if(growth>=68){disk(x,y-10,4,ROSE);if(growth>=85){disk(x-5,y-12,4,RGB(0xe54e75));disk(x+5,y-12,4,RGB(0xe54e75));disk(x,y-15,4,RGB(0xff8fa4));disk(x,y-10,3,SUN);}}
}
static void pot(int happy,unsigned f,int night){
    int y,d;
    for(y=0;y<5;y++)tile(47+y*2,110+y,62-y*4,1,RGB(0x35624a));
    for(y=0;y<25;y++){
        d=y/5;tile(56+d,86+y,44-2*d,1,RGB(0x663731));
        if(y<23){tile(58+d,86+y,40-2*d,1,RGB(0xc05f3f));tile(60+d,86+y,33-2*d,1,RGB(0xf38a57));tile(61+d,86+y,3,1,RGB(0xffb46c));}
    }
    tile(53,80,50,10,RGB(0x663731));tile(55,82,46,6,RGB(0xca5b40));tile(55,82,42,5,RGB(0xffb46c));tile(58,82,30,1,RGB(0xffdc98));
    if(io.surprise){
        for(y=0;y<2;y++){
            int a=69+18*y;disk(a,96,5,INK);disk(a,96,3,MILK);disk(a,96,1,INK);
        }
        disk(78,104,4,INK);disk(78,105,2,ROSE);
        tile(107,79,3,9,SUN);tile(107,90,3,3,SUN);return;
    }
    for(y=0;y<2;y++){
        int x=68+17*y; tile(x,94,4,night||f%28<2?2:5,INK);
        if(!night && f%28>=2)tile(x,94,1,2,MILK);
        tile(x-3+6*y,100,4,2,RGB(0xe75442));
    }
    tile(75,happy?102:100,7,2,INK);tile(73,happy?100:102,2,2,INK);tile(82,happy?100:102,2,2,INK);
}
static void landscape(const Garden *g,unsigned f,int night){
    Climate c=garden_climate(g);int happy=c==MILD||c==NO_DATA,droop=!happy||g->growth<18;
    int y=g->growth<18?70:64-(int)g->growth*30/100,x=78+(happy?swing(f):0),i;
    sky(night?1:(c==DAMP||c==CHILLY)?2:(c==HOT||c==DRY)?3:0,f,c);
    if(io.tilt>3 || io.tilt<-3){
        int dir=io.tilt>0?1:-1;
        for(i=0;i<5;i++){
            int a=78+dir*((int)((f*5+i*31)%126)-63),b=35+i*9+swing(f+i);
            tile(a-6,b,13,1,MILK);tile(a-3-dir*3,b+2,7,1,SEA);
        }
    }
    bend=io.tilt+(io.leaves && io.leaves<19?swing(f*3)*4:0);
    if(g->species==1)cactus(x,y+4,g->growth);
    else if(g->species==2)tree(x,y+4,6+g->growth/14,f,g->growth>=68);
    else {
        tile(x-2,y,5,82-y,INK);tile(x-1,y,2,81-y,RGB(0x81c945));
        petal(x,68,-1,droop);petal(x,65,1,droop);
        if(g->growth>=42){petal(x,55,-1,droop);petal(x,51,1,droop);}
        if(g->growth>=85)blossom(x,y);
        else if(g->growth>=68){disk(x,y,6,INK);disk(x,y-2,5,SUN);tile(x-4,y,9,4,RGB(0x63b34c));}
    }
    bend=0;
    pot(happy,f,night);
    if(io.leaves)for(i=0;i<(io.shake==2?15:9);i++){
        int age=io.leaves-i%6*2,a=78+(i*29%51-25)+swing(f+i)*3+age*(i%3-1)/2;
        int b=y+i%7+age*3/2;
        if(age<=0 || b>=113)continue;
        tile(a-2,b,5,2,INK);tile(a-1,b-1,3,3,g->species==2?ROSE:i%2?SUN:MINT);
        tile(a+swing(f+i),b-2,2,2,MILK);
    }
    if(g->rain){for(i=0;i<8;i++){int t=41+(f*4+i*31)%38;tile(52+i*7,t,2,4,SEA);tile(52+i*7,t,1,2,MILK);}}
    else if(g->feed){star(50,64-f%21,SUN);star(102,70-f%25,MILK);}
    else if(happy && !night){x=33+swing(f/2)*3;y=50+swing(f)*2;disk(x-3,y-2,3,MILK);tile(x-4,y,9,5,INK);tile(x-2,y,2,5,SUN);tile(x+2,y,2,5,SUN);tile(x+5,y+1,1,1,INK);}
}
static void history(const History *r){
    int k,j,px=0,py=0,x,y,v,have,lo,range;char s[12];
    box(0,0,312,244,PINE);cn(15,10,Z_chart,MINT);cn(201,10,Z_fixed,GRAY);
    for(k=0;k<2;k++){
        uint16_t col=k?SEA:SUN;
        cn(14,30+k*98,k?Z_air:Z_temp1,col);txt(85,31+k*98,k?"%":"C",col);
        lo=k?0:-20;range=k?100:80;
        for(j=0;j<3;j++){y=59+98*k+j*30;box(51,y,245,1,RGB(0x294a4b));sprintf(s,"%3d",lo+range-j*range/2);txt(10,y-9,s,GRAY);}
        have=0;
        for(j=0;j<r->n;j++){
            int idx=(r->pos+60-r->n+j)%60;
            if(r->t[idx]==-128){have=0;continue;}
            v=k?r->h[idx]:r->t[idx];x=294-(r->n-1-j)*4;y=119+98*k-(v-lo)*60/range;
            if(have){box(px,py,5,2,col);box(x,y<py?y:py,2,(y<py?py-y:y-py)+2,col);}
            box(x-1,y-1,3,3,col);px=x;py=y;have=1;
        }
    }
    if(!r->n)cn(115,92,Z_empty,MILK);
    txt(46,224,"-177s",GRAY);cn(263,224,Z_latest,GRAY);
}
static void guide(void){
    const char *const info[]={Z_k0,Z_switch,Z_feed,Z_panel,Z_clock,Z_mode,Z_net};
    const char *const keys[]={"1","2","3","4","5","6","0"};int i;
    box(0,0,312,244,PINE);cn(16,10,Z_actions,MINT);cn(144,10,Z_rem,SUN);
    for(i=0;i<7;i++){
        int y=40+i*26;
        cn(18,y,info[i],MILK);txt(157,y,keys[i],SUN);
        if(i==0)txt(198,y,"K0 / TPAD",GRAY);
        else if(i==5)txt(198,y,"K2",GRAY);
        else if(i==3)txt(198,y,"K1 Live",GRAY);
        else {cn(198,y,Z_long,GRAY);txt(235,y,i==1?"K1":i==2?"K0":i==4?"K2":"UP",GRAY);}
    }
    txt(18,222,"LOGO / K1",SUN);cn(128,222,Z_back,MILK);
}
static void controls_page(void){
    char s[36];int x,y;
    box(0,0,480,272,PINE);box(320,0,160,244,INK);
    if(io.cam && io.preview){
        for(y=0;y<240;y++){
            if(io.flip){for(x=0;x<320;x++)page[y*480+x]=io.preview[CAM_W*CAM_H-1-y*CAM_W-x];}
            else memcpy(page+y*480,io.preview+y*CAM_W,640);
        }
        if(io.area>=90 && io.area<=2700 && !io.moving && io.warm==18){
            x=io.cx*4+2;y=io.cy*4+2;
            box(x-7,y-1,15,3,INK);box(x-1,y-7,3,15,INK);
            box(x-6,y,13,1,SUN);box(x,y-6,1,13,SUN);
        }
        if(io.warm<18 || io.moving){box(6,6,152,25,PINE);cn(15,9,Z_cal,SUN);}
    }else if(io.oled){
        type(28,26,"OLED",0,MINT,2);txt(127,40,"128 x 64",MILK);
        cn(29,85,Z_shortWater,SEA);cn(174,85,Z_holdFeed,MINT);
        box(30,115,255,9,INK);
        if(io.valid)box(30,115,io.ps/4,9,io.nearby?SUN:SEA);
        cn(29,148,Z_motion,MILK);cn(174,148,Z_shake,MILK);
        box(30,182,255,2,GRAY);box(151+6*io.tilt,176,12,14,io.shake?SUN:MINT);
        txt(31,208,"AP3216C  +  MPU9250",GRAY);
    }else txt(84,109,"OV5640 OFFLINE",ROSE);
    cn(332,8,Z_vision,MINT);cn(405,8,io.mode==BOTH?Z_all:io.mode==CAM_ONLY?Z_camOnly:io.mode==AIR_ONLY?Z_apOnly:Z_pause,SUN);
    if(io.oled){
        txt(332,36,"P7  OLED",MINT);
        sprintf(s,"SHAKE %u",io.shakes);txt(332,65,s,io.shake?SUN:MILK);
    }else{
    sprintf(s,"CAM %2d FPS",io.fps);txt(332,33,s,io.cam?MILK:ROSE);
    cn(332,55,Z_hand,GRAY);sprintf(s,"%d",io.fingers);txt(373,55,s,SUN);cn(393,55,Z_palm,MILK);
    cn(332,77,Z_wave,SEA);
    }
    box(332,101,134,1,PINE);
    if(io.ap && io.valid)sprintf(s,"PS %d/%d",io.ps,io.base);else strcpy(s,"PS --");
    txt(332,107,s,io.nearby?SUN:io.ap?MILK:ROSE);
    cn(332,130,Z_shortWater,SEA);cn(402,130,Z_holdFeed,MINT);
    sprintf(s,"ALS %d",io.als);txt(332,153,s,GRAY);
    if(io.imu)sprintf(s,"IMU %+d",io.tilt);else strcpy(s,"IMU OFFLINE");
    txt(332,179,s,io.imu?MILK:ROSE);
    sprintf(s,"%+d %+d",io.ax,io.ay);txt(332,203,s,io.shake?SUN:GRAY);
    txt(10,248,"K0/8",SUN);cn(58,248,Z_level,MILK);
    txt(127,248,"K1/7",SUN);cn(175,248,Z_back,MILK);
    txt(244,248,"K2/9",SUN);cn(292,248,Z_adjust,MILK);
    if(!io.oled){txt(362,248,"UP 180",SUN);cn(430,248,Z_flip,MILK);}
}
void scene_draw(const Garden *g,unsigned demo,unsigned h,unsigned m,unsigned frame,const char *notice){
    const char *const names[]={Z_sun,Z_cactus,Z_sakura};
    const char *const state[]={Z_no,Z_warm,Z_cold,Z_hot,Z_dry,Z_wet,Z_need};
    Climate c=garden_climate(g);char s[40];int i,night=light==2 || (!light && (h>=19||h<6));
    const char *stage=g->growth<18?Z_wilt:g->growth<42?Z_seed:g->growth<68?Z_leaf:g->growth<85?Z_bud:Z_bloom;
    if(screen==3){controls_page();return;}
    if(screen==1) history(&charts[demo]);else if(screen==2)guide();else {
        landscape(g,frame,night);
        box(9,8,116,25,PINE);cn(16,11,Z_title,MILK);cn(87,11,demo?Z_demo:Z_live,demo?SUN:MINT);
        box(9,39,80,24,PINE);cn(17,42,state[c],c==MILD?MINT:SUN);
        if(g->feed) {box(259,9,43,24,PINE);cn(265,12,Z_fert,SUN);}
    }
    box(312,0,168,244,INK);box(312,0,3,244,RGB(0x224744));
    cn(329,10,names[g->species],MILK);cn(428,10,stage,MINT);
    sprintf(s,"%02u:%02u",h,m);txt(329,34,s,GRAY);cn(390,34,light==0?Z_auto:night?Z_night:Z_day,GRAY);txt(430,34,network==1?"WEB":"  -",network==1?MINT:GRAY);
    box(329,59,134,1,RGB(0x355855));
    for(i=0;i<2;i++){
        int y=70+i*38,v=i?g->humidity:g->temp;
        uint16_t col=i?SEA:SUN;
        cn(329,y+7,i?Z_hum:Z_temp,GRAY);
        if(g->valid)sprintf(s,"%3d",v);else strcpy(s," --");
        type(373,y,s,0,col,2);txt(442,y+10,i?"%":"C",col);
        if(!i){box(437,y+8,4,4,col);box(438,y+9,2,2,INK);}
    }
    for(i=0;i<2;i++){
        unsigned val=i?g->water:g->growth;int y=151+i*43;
        cn(329,y,i?Z_water:Z_grow,MILK);sprintf(s,"%3u%%",val);txt(424,y,s,MILK);
        box(329,y+24,134,7,RGB(0x355855));box(329,y+24,134*val/100,7,i?SEA:MINT);
    }
    box(0,244,480,28,RGB(0x0b2429));
    if(notice){
        if (notice[0]>='1' && notice[0]<='3' && notice[1]==' ') {
            box(0,244,480,28,SUN);
            sprintf(s,"IR  %c",notice[0]);txt(14,249,s,INK);
            if (notice[0]=='1') {
                cn(88,249,Z_watered,INK);cn(210,249,Z_water,INK);
                sprintf(s,"%u%%",g->water);txt(251,249,s,INK);
                if (!strcmp(notice,"1 FULL")) txt(314,249,"FULL",INK);
            } else if (notice[0]=='2') {
                cn(88,249,Z_switch,INK);cn(210,249,names[g->species],INK);
            } else {
                cn(88,249,!strcmp(notice,"3 FED")?Z_fed:Z_wait,INK);
                cn(210,249,Z_fert,INK);sprintf(s,"x%u",g->feed);txt(251,249,s,INK);
            }
        } else if(!strncmp(notice,"CAM:",4) || !strncmp(notice,"AP:",3)){
            int cam=notice[0]=='C';
            txt(14,249,cam?"OV5640":"AP3216C",MINT);
            if(cam){
                cn(104,249,notice[5]=='P'?Z_open:notice[5]=='L'?Z_left:Z_right,SUN);
                cn(168,249,notice[5]=='P'?Z_watered:Z_switch,MILK);
                if(notice[5]!='P')cn(284,249,names[g->species],MINT);
            }else cn(104,249,notice[4]=='F'?Z_holdFeed:Z_shortWater,SUN);
        } else {
            txt(12,249,notice,SUN);
            if(!strcmp(notice,"WEB ON"))txt(140,249,"http://192.168.1.30",MILK);
        }
    } else {
        txt(12,249,"K0",MINT);cn(38,249,Z_k0,MILK);
        txt(94,249,"K1",MINT);cn(119,249,screen==1?(io.oled?Z_sensorPage:Z_toCam):screen?Z_back:demo?Z_weather:Z_k1,MILK);
        txt(178,249,"K2",MINT);cn(203,249,demo?Z_live:Z_demo,MILK);
        txt(263,249,"UP",MINT);cn(290,249,demo?Z_seedbtn:Z_up,MILK);
        if(network==1)txt(349,249,"192.168.1.30",SEA);
        else {txt(361,249,"7",MINT);cn(380,249,Z_vision,MILK);}
    }
}
