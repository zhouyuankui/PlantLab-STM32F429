#include "garden.h"
#include "display.h"
#include "board.h"
#include "scene.h"
#include "remote.h"
#include "plant_web.h"
#include "sys.h"
#include "delay.h"
#include "led.h"
#include "key.h"
#include "usart.h"

Garden live,example;
volatile u32 rendered_frames,sensor_attempts,sensor_good;
volatile u8 demo,scenario;
static const char *notice;
static u32 notice_at;
static void hint(const char *s){notice=s;notice_at=HAL_GetTick();}
/* Report a short press on release. A hold fires once, never also a tap. */
static u8 action(u32 now){
    static u8 last,stable,held;
    static u32 changed,pressed;
    u8 k=(!KEY0)?1:(!KEY1)?2:(!KEY2)?3:WK_UP?4:0;
    u8 out=0;
    if(k!=last){last=k;changed=now;}
    if(k!=stable && now-changed>=24){
        if(!k && !held) out=stable;
        stable=k;held=0;pressed=now;
    }
    if(stable && !held && now-pressed>=850){held=1;out=stable+4;}
    return out;
}
int main(void)
{
    u32 now,last_draw=0,last_touch=0,last_step,last_sample;
    unsigned hour,minute;
    u8 key,ir;
    Garden *g;
    board_start();display_start();Remote_Init();
    garden_reset(&live);board_restore(&live);
    garden_reset(&example);garden_preset(&example,0);
    last_step=HAL_GetTick();last_sample=last_step-1000U;
    for(;;) {
        now=HAL_GetTick();key=action(now);ir=Remote_Scan();
        g=demo?&example:&live;
        if(web_poll(g,demo))key=1;
        if(now-last_touch>=90U){last_touch=now;if(board_touch())key=1;}
        switch(ir){
            case IR_ONE:key=1;break;case IR_TWO:key=6;break;case IR_THREE:key=5;break;
            case IR_FOUR:key=9;break;case IR_FIVE:key=7;break;case IR_SIX:key=3;break;
            case IR_ZERO:key=8;break;case IR_LOGO:key=10;break;
            case IR_UP:case IR_DOWN:if(demo)key=2;break;
        }
        if(key)notice=0;
        switch(key){
            case 1:garden_water(g);hint("WATERED");break;
            case 2:
                if(screen)screen=0;
                else if(demo){scenario=(scenario+1)%4;garden_preset(g,scenario);}
                else screen=1;
                break;
            case 3:demo^=1;screen=0;last_step=now;g=demo?&example:&live;break;
            case 4:
                if(demo){garden_reset(g);hint("SEEDED");}
                else hint(board_save(&live)?"SAVED":"NO SAVE");break;
            case 5:if(!g->feed){g->feed=6;hint("FED");}else hint("ACTIVE");break;
            case 6:g->species=(g->species+1)%3;screen=0;break;
            case 7:light=(light+1)%3;screen=0;break;
            case 8:
                board_time(&hour,&minute);display_garden(g,demo,hour,minute,rendered_frames,"LINK...");
                network=web_start();hint(network==1?"WEB ON":"NO LINK");
                now=HAL_GetTick();last_step=now;break;
            case 9:screen=screen==1?0:1;break;
            case 10:screen=screen==2?0:2;break;
        }
        if(now-last_sample>=3000U){
            last_sample=now;board_read(&live);sensor_attempts++;
            if(live.valid)sensor_good++;
            history_add(&live,0);if(demo)history_add(&example,1);
            printf("DHT valid=%u T=%d H=%d G=%u W=%u\r\n",live.valid,live.temp,live.humidity,live.growth,live.water);
        }
        if(now-last_step>=1000U){last_step+=1000U;garden_tick(g,demo);LED0=!LED0;}
        if(notice && HAL_GetTick()-notice_at>=1700U)notice=0;
        if(now-last_draw>=125U || key){
            last_draw=now;board_time(&hour,&minute);
            LED1=(garden_climate(g)==MILD || !g->valid);
            display_garden(g,demo,hour,minute,rendered_frames,notice);
            rendered_frames++;
        }
        delay_ms(3);
    }
}
