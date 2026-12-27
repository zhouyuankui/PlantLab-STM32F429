#include "interaction.h"
#include <stdlib.h>
#include <string.h>
Controls io;
static struct {
    int n,zero,x,y,z,prevx,prevy,prevz,hits,active,settle;
    uint32_t hit,burst,moved;
} m;
void motion_reset(void){
    memset(&m,0,sizeof m);
    io.moving=io.tilt=io.shake=io.leaves=io.surprise=0;
}
void motion_sample(uint32_t now,int x,int y,int z){
    int delta,lean,age;
    io.ax=x;io.ay=y;io.az=z;
    if(m.n<22){
        m.zero+=x;m.x=x;m.y=y;m.z=z;m.prevx=x;m.prevy=y;m.prevz=z;
        if(++m.n==22)m.zero/=22;
        return;
    }
    delta=abs(x-m.prevx)+abs(y-m.prevy)+abs(z-m.prevz);
    m.prevx=x;m.prevy=y;m.prevz=z;
    m.x+=(x-m.x)/4;m.y+=(y-m.y)/4;m.z+=(z-m.z)/4;
    lean=(m.x-m.zero)/24;io.tilt=lean<-18?-18:lean>18?18:lean;
    if(delta>100 || abs(x-m.x)+abs(y-m.y)+abs(z-m.z)>90){m.moved=now;m.settle=1;}
    if(now-m.moved>550)m.settle=0;
    io.moving=m.settle;
    if(now-m.hit>320)m.hits=0;
    if(delta>185){m.hit=now;m.hits++;}
    if((delta>420 || m.hits>=2) && (!m.active || now-m.burst>=850 || (delta>755 && io.shake==1))){
        io.shake=delta>755?2:1;io.shakes++;m.active=1;m.burst=now;m.hits=0;
    }
    if(m.active){
        age=(int)(now-m.burst);
        io.leaves=age/35+1;io.surprise=io.shake==2 && age<1550;
        if(age>=2200){io.leaves=io.shake=0;m.active=0;}
    }
}
static struct {int n,sum,count,fired;uint32_t start;} air;
void air_reset(void){memset(&air,0,sizeof air);io.nearby=io.base=0;}
int air_sample(uint32_t now,int ps){
    int diff;
    io.ps=ps;
    if(air.n<8){air.sum+=ps;io.base=air.sum/++air.n;return 0;}
    diff=ps-io.base;
    if(!io.nearby){
        if(diff<32){
            air.count=0;io.base+=(ps-io.base)/8;return 0;
        }
        if(++air.count==1){air.start=now;return 0;}
        air.fired=0;io.nearby=1;
    }else if(diff<14){
        air.count=io.nearby=0;return air.fired?NONE:NEAR_WATER;
    }else if(!air.fired && now-air.start>=1500){air.fired=1;return NEAR_FEED;}
    return 0;
}

/* 80x60 skin-colour foreground. Largest connected region supplies the
 * trajectory; separated vertical fingers above a broad palm confirm a pose. */
#define W 80
#define H 60
#define N (W*H)
static uint16_t bg[N],queue[N];
static unsigned char mask[N];
static struct {int warm,locked,missing,track,x,y,open,frames,lastx,lasty;
               uint32_t start,pose;} v;
void vision_reset(void){
    memset(&v,0,sizeof v);io.warm=io.area=io.fingers=0;
}
static void add(int i,int *tail){if(mask[i]==1){mask[i]=2;queue[(*tail)++]=(uint16_t)i;}}
static int blob(void){
    int i,j,k,num,a,b,l,r,t,d,xx,yy,best=0,sx=0,sy=0,top=0,bot=0,left=0,right=0;
    int runs,line,span,widest=0,good=0,peak=0;
    for(i=0;i<N;i++)if(mask[i]==1){
        num=0;add(i,&num);l=W;t=H;r=d=xx=yy=0;
        for(k=0;k<num;k++){
            j=queue[k];a=j%W;b=j/W;xx+=a;yy+=b;
            if(a<l)l=a;
            if(a>r)r=a;
            if(b<t)t=b;
            if(b>d)d=b;
            if(a)add(j-1,&num);
            if(a<W-1)add(j+1,&num);
            if(b)add(j-W,&num);
            if(b<H-1)add(j+W,&num);
        }
        if(num>best && r-l>=6 && d-t>=9){
            best=num;sx=xx;sy=yy;top=t;bot=d;left=l;right=r;
        }
    }
    io.area=best;io.fingers=0;
    if(best<90 || best>2700)return 0;
    io.cx=sx/best;io.cy=sy/best;
    for(b=top+1;b<=bot;b++){
        line=runs=span=0;
        for(a=left;a<=right+1;a++){
            if(a<=right && mask[b*W+a]){line++;span++;}
            else {if(span>=2 && span<=(right-left+1)/3)runs++;span=0;}
        }
        if(b<=top+(bot-top)/2 && runs>=3 && runs<=5){good++;if(runs>peak)peak=runs;}
        if(b>top+(bot-top)/3 && line>widest)widest=line;
    }
    if(good>=3 && widest>=13 && widest*2>right-left && best>=240)io.fingers=peak;
    return 1;
}
int vision_sample(uint32_t now,const uint16_t *pixels){
    int i,p,q,r,g,b,diff,dx,dy,result=NONE;
    for(i=0;i<N;i++){
        int pos=(i/W*4+2)*CAM_W+(i%W)*4+2;
        p=pixels[io.flip?CAM_W*CAM_H-1-pos:pos];q=bg[i];
        r=(p>>11)*8;g=((p>>5)&63)*4;b=(p&31)*8;
        diff=abs(r-(q>>11)*8)+abs(g-((q>>5)&63)*4)+abs(b-(q&31)*8);
        mask[i]=diff>60 && r>=56 && g>=28 && b>=16 && r>g+5 && r>b+12 &&
                g>b-16 && r-g<122 && g-b<100 && r<3*g;
        if(v.warm<18 || (!mask[i] && !(v.warm%16)))bg[i]=(uint16_t)p;
    }
    io.warm=v.warm<18?v.warm:18;
    v.warm=v.warm==1023?32:v.warm+1;
    if(io.warm<18)return NONE;
    if(!blob()){
        if(++v.missing>=3){v.track=v.locked=v.open=0;v.missing=3;}
        return NONE;
    }
    v.missing=0;
    if(v.locked)return NONE;
    if(!v.track || now-v.start>1100 || abs(io.cx-v.lastx)>25 || abs(io.cy-v.lasty)>18){
        v.start=now;v.x=io.cx;v.y=io.cy;v.track=1;v.frames=0;v.open=0;
    }
    v.lastx=io.cx;v.lasty=io.cy;v.frames++;
    dx=io.cx-v.x;dy=io.cy-v.y;
    if(abs(dx)>=24 && abs(dy)*2<abs(dx) && v.frames>=3 && now-v.start>=100)
        result=dx<0?SWIPE_L:SWIPE_R;
    if(io.fingers && abs(dx)<9 && abs(dy)<10){
        if(!v.open)v.pose=now;
        if(++v.open>=5 && now-v.pose>=500)result=PALM;
    }else v.open=0;
    if(result)v.locked=1;
    return result;
}
