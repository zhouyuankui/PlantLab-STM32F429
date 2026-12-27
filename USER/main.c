#include "interaction.h"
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
/* Counts are exposed in the Keil watch window: indices 0..2 are keys 1..3. */
volatile u32 ir_actions[3];
static const char *notice;
static u32 notice_at;
static void hint(const char *s){notice=s;notice_at=HAL_GetTick();}
static u32 last_step;
unsigned sample_missed;
volatile unsigned web_start_requested;
Garden *app_plant(void){return demo?&example:&live;}
/* Called by lwIP in the main loop only, after validating the target mode. */
void app_control(unsigned cmd){
    Garden *g=app_plant();
    switch(cmd){
        case WEB_WATER:garden_water(g);screen=0;hint("WEB: WATER");break;
        case WEB_FEED:if(!g->feed)g->feed=6;screen=0;hint("WEB: FED");break;
        case WEB_LIVE:case WEB_DEMO:
            demo=cmd==WEB_DEMO;last_step=HAL_GetTick();screen=0;notice=0;break;
        case WEB_CAL:inputs_reset();hint("CAL: CLEAR VIEW");break;
        case WEB_FLIP:io.flip=!io.flip;vision_reset();break;
        case WEB_SEED:if(demo){garden_reset(g);hint("SEEDED");}break;
        default:
            if(cmd>=WEB_SCREEN)screen=cmd-WEB_SCREEN;
            else if(cmd>=WEB_INPUT){io.mode=cmd-WEB_INPUT;inputs_reset();}
            else if(cmd>=WEB_WEATHER){if(demo){scenario=cmd-WEB_WEATHER;garden_preset(g,scenario);screen=0;}}
            else if(cmd>=WEB_LIGHT)light=cmd-WEB_LIGHT;
            else {g->species=cmd-WEB_SPECIES;screen=0;hint("WEB: PLANT");}
    }
}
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
    u32 now,last_draw=0,last_touch=0,last_sample;
    unsigned hour,minute;
    u8 key,ir,number,event;
    Garden *g;
    board_start();display_start();Remote_Init();
    garden_reset(&live);board_restore(&live);
    garden_reset(&example);garden_preset(&example,0);
    last_step=HAL_GetTick();last_sample=last_step-1000U;
    for(;;) {
        web_poll();
        now=HAL_GetTick();key=action(now);ir=Remote_Scan();
        if(web_start_requested){web_start_requested=0;key=8;}
        if(screen==3 && key==1)key=12;
        if(screen==3 && key==3)key=13;
        if(screen==3 && key==4)key=14;
        event=inputs_poll(now);
        g=demo?&example:&live;
        if(now-last_touch>=90U){last_touch=now;if(board_touch())key=1;}
        number=ir_number(ir);
        if(number){
            static const u8 commands[3]={1,6,5};
            ++ir_actions[number-1];
            screen=0; /* Always show the actual plant for these shortcuts. */
            key=commands[number-1];
        }
        switch(ir){
            case IR_SEVEN:key=11;break;case IR_EIGHT:key=12;break;case IR_NINE:key=13;break;
            case IR_FOUR:key=9;break;case IR_FIVE:key=7;break;case IR_SIX:key=3;break;
            case IR_ZERO:key=8;break;case IR_LOGO:key=10;break;
            case IR_UP:case IR_DOWN:if(demo)key=2;break;
        }
        if(key)notice=0;
        else if(event && (screen==0 || screen==3)){
            screen=0;
            switch(event){
                case NEAR_WATER:garden_water(g);hint("AP: WATER");break;
                case NEAR_FEED:if(!g->feed)g->feed=6;hint("AP: FEED");break;
                case SWIPE_L:g->species=(g->species+2)%3;hint("CAM: LEFT");break;
                case SWIPE_R:g->species=(g->species+1)%3;hint("CAM: RIGHT");break;
                case PALM:garden_water(g);hint("CAM: PALM / WATER");break;
            }
        }
        switch(key){
            case 1:
                if(number)hint(g->water==100 ? "1 FULL":"1 WATER");
                else hint(g->water==100 ? "FULL":"WATERED");
                garden_water(g);break;
            case 2:
                if(screen==1)screen=3;
                else if(screen)screen=0;
                else if(demo){scenario=(scenario+1)%4;garden_preset(g,scenario);}
                else screen=1;
                break;
            case 3:demo^=1;screen=0;last_step=now;g=demo?&example:&live;break;
            case 4:
                if(demo){garden_reset(g);hint("SEEDED");}
                else hint(board_save(&live)?"SAVED":"NO SAVE");break;
            case 5:
                if(!g->feed){g->feed=6;hint(number?"3 FED":"FED");}
                else hint(number?"3 ACTIVE":"ACTIVE");
                break;
            case 6:
                g->species=(g->species+1)%3;screen=0;
                if(number)hint(g->species==0?"2 SUN":g->species==1?"2 CACTUS":"2 CHERRY");
                break;
            case 7:light=(light+1)%3;screen=0;break;
            case 8:
                board_time(&hour,&minute);display_garden(g,demo,hour,minute,rendered_frames,"LINK...");
                network=web_start();hint(network==1?"WEB ON":"NO LINK");
                now=HAL_GetTick();last_step=now;break;
            case 9:screen=screen==1?0:1;break;
            case 10:screen=screen==2?0:2;break;
            case 11:screen=screen==3?0:3;break;
            case 12:inputs_reset();hint("CAL: KEEP STILL / CLEAR VIEW");break;
            case 14:if(!io.oled){io.flip=!io.flip;vision_reset();}break;
            case 13:
                if(io.oled)io.mode=io.mode==AIR_ONLY?QUIET:AIR_ONLY;
                else io.mode=(io.mode+1)%4;
                inputs_reset();
                hint(io.mode==BOTH?"AP + CAM":io.mode==AIR_ONLY?"AP ONLY":io.mode==CAM_ONLY?"CAM ONLY":"GESTURES OFF");break;
        }
        if(now-last_sample>=3000U){
            /* Keep a single missed DHT read as a gap in the chart. Retain the
             * last good display for one period, never invent a measurement. */
            Garden sample=live;
            last_sample=now;board_read(&sample);sensor_attempts++;
            if(sample.valid){sensor_good++;sample_missed=0;live=sample;}
            else if(sample_missed)live.valid=0;
            else sample_missed=1;
            history_add(&sample,0);if(demo)history_add(&example,1);
            printf("DHT valid=%u T=%d H=%d G=%u W=%u\r\n",sample.valid,sample.temp,sample.humidity,live.growth,live.water);
        }
        if(now-last_step>=1000U){last_step+=1000U;garden_tick(g,demo);LED0=!LED0;}
        if(notice && HAL_GetTick()-notice_at>=3500U)notice=0;
        if(now-last_draw>=90U || key || event){
            last_draw=now;board_time(&hour,&minute);
            LED1=(garden_climate(g)==MILD || !g->valid);
            display_garden(g,demo,hour,minute,rendered_frames,notice);
            rendered_frames++;
        }
        delay_ms(3);
    }
}
