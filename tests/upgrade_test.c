#include <assert.h>
#include <stdio.h>
#include "../USER/garden.h"
#include "../USER/scene.h"
#include "../USER/remote.h"
int main(void){
 Garden a={0};int i; NecState d={0};unsigned packet=0x00ff9867U,ir=0;
 garden_reset(&a);a.valid=1;a.temp=23;a.humidity=30;assert(garden_climate(&a)==DRY);
 a.species=1;assert(garden_climate(&a)==MILD);a.species=2;assert(garden_climate(&a)==DRY);
 a.temp=14;a.humidity=57;assert(garden_climate(&a)==MILD);
 a.feed=6;garden_tick(&a,1);assert(a.growth==25 && a.feed==5);
 for(i=0;i<75;i++){a.temp=i%50;history_add(&a,0);}assert(charts[0].n==60 && charts[0].pos==15 && charts[0].t[15]==15 && charts[1].n==0);
 a.valid=0;history_add(&a,0);assert(charts[0].t[15]==-128);
 nec_interval(&d,13500,100);for(i=31;i>=0;i--)ir=nec_interval(&d,(packet>>i)&1U?2250:1125,200-i*2);
 assert(ir==IR_TWO);assert(nec_interval(&d,11250,309)==0);
 {
  static const uint32_t keys[]={0x00ff6897U,0x00ff9867U,0x00ffb04fU};
  unsigned j;
  for(j=0;j<3;j++) {
   nec_interval(&d,13500,400+j*300);
   for(i=31;i>=0;i--)ir=nec_interval(&d,((keys[j]>>i)&1?2250:1125)+(i%2?100:-100),470+j*300);
   assert(ir_number(ir)==j+1);
   assert(!nec_interval(&d,11250,580+j*300));
  }
  assert(ir_number(IR_LOGO)==0 && ir_number(IR_ZERO)==0);
 }
 puts("Passed: three species, fertilizer, 60-sample ring, missing data, live/demo isolation and IR select/hold.");
 return 0;
}
