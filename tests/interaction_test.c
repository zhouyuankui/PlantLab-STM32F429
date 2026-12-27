#include "../USER/interaction.h"
#include "../USER/scene.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static uint16_t im[CAM_W*CAM_H];
static int hand(unsigned t,int x,int open){
    int i,j,a,b;
    memset(im,0,sizeof im);
    if(x>=0)for(j=10;j<44;j++)for(i=x;i<x+19;i++){
        if(j<25 && (!open || (i-x)%5>=3))continue;
        for(a=0;a<4;a++)for(b=0;b<4;b++)im[(4*j+a)*CAM_W+i*4+b]=0xd46b;
    }
    return vision_sample(t,im);
}
static void shot(char *file){
    FILE *f=fopen(file,"wb");assert(f);fwrite(scene_buffer(),2,480*272,f);fclose(f);
}
int main(void){
    unsigned t;int i,seen=0;Garden g={23,60,92,81,0,0,1,0,0};
    motion_reset();for(t=0;t<900;t+=20)motion_sample(t,3,1,1000);
    assert(!io.tilt && !io.moving && !io.shake);
    for(;t<1500;t+=20)motion_sample(t,(t-900)/2,1,985);
    assert(io.tilt>=9 && !io.shake);
    scene_draw(&g,0,10,21,11,0);shot("tilt.raw");
    motion_sample(1500,-140,0,980);assert(io.shake==1 && io.leaves && !io.surprise);
    motion_sample(1520,900,0,980);assert(io.shake==2 && io.surprise && io.moving);
    motion_sample(1960,10,0,1000);scene_draw(&g,0,10,21,11,0);shot("shake.raw");
    for(t=1980;t<4800;t+=20)motion_sample(t,3,1,1000);
    assert(!io.shake && !io.surprise && !io.leaves && !io.moving);
    air_reset();for(t=0;t<2000;t+=130)assert(!air_sample(t,433+t%13));
    assert(!air_sample(2100,530) && !air_sample(2230,440));
    assert(!air_sample(2400,580) && !air_sample(2530,620));
    assert(air_sample(2680,435)==NEAR_WATER);
    for(t=3000;t<7200;t+=130)seen+=air_sample(t,610)==NEAR_FEED;
    assert(seen==1 && !air_sample(7300,440));
    vision_reset();for(t=0;t<2100;t+=70)assert(!hand(t,-1,0));
    for(i=0;i<4;i++)assert(!hand(2100+70*i,6+i*6,0));
    assert(hand(2380,30,0)==SWIPE_R);
    for(i=0;i<5;i++)assert(!hand(2450+i*70,30-i*6,0));
    for(i=0;i<4;i++)assert(!hand(2800+i*70,-1,0));
    for(i=0;i<4;i++)assert(!hand(3100+70*i,52-i*6,0));
    assert(hand(3380,28,0)==SWIPE_L);
    for(i=0;i<4;i++)assert(!hand(3500+i*70,-1,0));
    for(i=0;i<20;i++)assert(!hand(3800+i*70,25,0));
    for(i=0;i<4;i++)assert(!hand(5300+i*70,-1,0));
    for(i=0,seen=0;i<36;i++)seen+=hand(5600+i*70,25,1)==PALM;
    assert(seen==1);
    io.imu=113;io.ap=io.valid=1;io.cam=1;io.fps=15;io.preview=im;screen=3;
    scene_draw(&g,0,10,21,11,0);shot("controls.raw");
    io.flip=1;vision_reset();
    for(t=0;t<2100;t+=70)assert(!hand(t,-1,0));
    for(i=0;i<4;i++)assert(!hand(2100+70*i,6+i*6,0));
    assert(hand(2380,30,0)==SWIPE_L);
    puts("PASS: tilt + shake stages + recovery, proximity debounce/hold, both swipes, fist rejection, open palm and release lock");
    return 0;
}
