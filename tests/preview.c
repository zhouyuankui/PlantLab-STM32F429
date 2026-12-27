#include "scene.h"
#include <stdio.h>
int main(void){Garden g={0};int i;garden_reset(&g);garden_preset(&g,0);
for(i=0;i<6;i++){
 g.growth=i==3?14:93;g.species=i%3;g.humidity=i==3?26:60;screen=i==4?1:i==5?2:0;
 if(screen==1){int j;for(j=0;j<60;j++){g.temp=22+j%8;g.humidity=57+j%13;history_add(&g,1);}}
 scene_draw(&g,1,i==2?21:10,25,7,0);fwrite(scene_buffer(),2,480*272,stdout);
}return 0;}
