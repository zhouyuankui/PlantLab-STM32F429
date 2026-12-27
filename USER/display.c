#include "display.h"
#include "sys.h"
#include "oled.h"
#include "interaction.h"
#include "lcd.h"
#include <stdio.h>
#include <string.h>
extern u8 OLED_GRAM[128][8];
#include "scene.h"
#define NIGHT 0x08e5U
volatile unsigned oled_refreshes;
static void rect(int x,int y,int w,int h,u8 on)
{
    int i,j;
    for(i=0;i<w;i++) for(j=0;j<h;j++) OLED_DrawPoint(x+i,y+j,on);
}
static void pixel_art(int x,int y,const char *const *a,int rows,int flip)
{
    int j,i;
    for(j=0;j<rows;j++) {
        int n=strlen(a[j]);
        for(i=0;i<n;i++) if(a[j][i]=='#') OLED_DrawPoint(x+(flip?n-i-1:i),y+j,1);
    }
}
static void plant(const Garden *g,unsigned hour,unsigned frame)
{
    static const char *const leaf[]={"######.....",".#######...","..##..###..","...####.##.",".....####.#",".........##"};
    static const char *const limp[]={"......####.","...###..###","..##..###..",".##.####...",".#.###.....","####.......","##........."};
    static const char *const flower[]={"....###....","...#####...",".###...###.","###..#..###","###.###.###",".##..#..##.","..##...##..","..#######..","..##...##.."};
    static const char *const bud[]={"..##..",".####.","#.####",".####.","..##.."};
    static const char *const sun[]={"....#....",".#.....#.","...###...","..#####..","#.#####.#","..#####..","...###...",".#.....#.","....#...."};
    static const char *const moon[]={"...####.","..###...",".###....",".###....",".###....","..###..#","...####."};
    static const char *const cloud[]={"...####...","..######..",".#########","##########"};
    static const int wave[]={0,0,1,1,1,0,0,-1,-1,-1};
    Climate c=garden_climate(g);
    int i,y,d,ok=c==MILD || c==NO_DATA;
    int wind=ok?wave[frame%10]:0;
    int top=g->growth>=85?15:g->growth>=68?19:g->growth>=42?24:g->growth>=18?30:35;
    int upright=ok && g->growth>=18;
    if (c==DAMP || g->rain) {
        pixel_art(6,5,cloud,4,0);
        for(i=0;i<4;i++)rect(7+i*3,11+(frame+i*4)%13,1,3,1);
    } else if (c==CHILLY) {
        for(i=0;i<5;i++){ y=4+(frame+i*7)%19;rect(5+i*13,y,3,1,1);rect(6+i*13,y-1,1,3,1); }
    } else if(hour>=19 || hour<6) {
        pixel_art(6,6,moon,7,0);rect(21,3,1,1,1);rect(54,11,1,1,1);
    } else pixel_art(6,6+wind,sun,9,0);
    if (c==DRY || c==HOT || c==THIRSTY) for(i=0;i<3;i++)rect(8+i*4,17+((frame+i*3)%9),1,3,1);
    for(y=top;y<43;y++)rect(35+(y<33?wind:0),y,2,1,1);
    if(g->species==1) {
        rect(32,top,8,42-top,1);rect(33,top+2,1,39-top,0);
        rect(25,31,4,6,1);rect(27,34,7,3,1);rect(39,37,6,3,1);rect(43,32,4,8,1);
    } else if(g->species==2) {
        rect(29,top+1,15,8,1);rect(25,top+4,22,4,1);rect(32,top-2,7,5,1);
        if(g->growth>=68){rect(31,top+4,2,2,0);rect(39,top+2,2,2,0);}
    } else for(i=0;i<(g->growth>=42?2:1);i++) {
        y=36-i*9-(upright?5:0);
        pixel_art(25+i*wind,y,upright?leaf:limp,upright?6:7,0);
        pixel_art(36+i*wind,y-2,upright?leaf:limp,upright?6:7,1);
    }
    if(g->growth>=85){pixel_art(30+wind,7,flower,9,0);i=frame%12<6?20:50;rect(i,12,3,1,1);rect(i+1,11,1,3,1);}
    else if(g->growth>=68)pixel_art(33+wind,15,bud,5,0);
    rect(14,60,44,1,1);rect(20,42,32,5,1);rect(22,43,28,2,0);
    for(y=0;y<13;y++){d=y/4;rect(22+d,47+y,28-2*d,1,1);}
    if(io.surprise){
        rect(29,49,4,4,0);rect(40,49,4,4,0);rect(34,54,5,4,0);
        rect(55,35,2,5,1);rect(55,42,2,2,1);return;
    }
    rect(30,50,2,frame%25==0?1:3,0);rect(40,50,2,frame%25==0?1:3,0);
    rect(34,ok?55:54,4,1,0);rect(33,ok?54:55,1,1,0);rect(38,ok?54:55,1,1,0);
    if(g->rain) {rect(56,35,7,1,1);rect(59,32,1,7,1);}
}
void display_start(void){
    LCD_Clear(NIGHT);
    if(io.oled){
        OLED_CS=1;OLED_WR=1;OLED_RD=1;
        OLED_Init();
    }
}
static void draw_oled(const Garden *g,unsigned demo,unsigned hour,unsigned minute,unsigned frame,const char *notice)
{
    int i;char s[55];
    memset(OLED_GRAM,0,sizeof(OLED_GRAM));
    plant(g,hour,frame);
    for(i=2;i<63;i+=3) OLED_DrawPoint(69,i,1);
    sprintf(s,"%c %02u:%02u",demo?'D':'L',hour,minute); OLED_ShowString(76,0,(u8*)s,12);
    if(g->valid) sprintf(s,"T%3d C",g->temp); else strcpy(s,"T -- C");
    OLED_ShowString(75,12,(u8*)s,16);
    if(g->valid) sprintf(s,"H%3d %%",g->humidity); else strcpy(s,"H -- %");
    OLED_ShowString(75,28,(u8*)s,16);
    /* Limit the status to the eight characters that fit beside the plant. */
    strncpy(s,notice?notice:garden_label(garden_climate(g)),8);s[8]=0;
    OLED_ShowString(75,43,(const u8*)s,12);
    rect(75,56,49,1,1);rect(75,61,49,1,1);rect(75,56,1,6,1);rect(123,56,1,6,1);rect(77,58,45*g->growth/100,2,1);
    OLED_Refresh_Gram();oled_refreshes++;
}
void display_garden(const Garden *g,unsigned demo,unsigned hour,unsigned minute,unsigned frame,const char *notice){
    if(io.oled)draw_oled(g,demo,hour,minute,frame,notice);
    if(lcddev.width==480 && lcddev.height==272){
        scene_draw(g,demo,hour,minute,frame,notice);
        LCD_Color_Fill(0,0,479,271,scene_buffer());
    }
}
