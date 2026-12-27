#include "board.h"
#include "sys.h"
#include "delay.h"
#include "led.h"
#include "key.h"
#include "usart.h"
#include "sdram.h"
#include "lcd.h"
#include "interaction.h"
#include "dht11.h"
#include "pcf8574.h"
#include "24cxx.h"
#include "tpad.h"
#include <string.h>

static u8 pad_ok;
static u32 base_sec;

static u32 digit_pair(const char *s) {return (s[0]-'0')*10U+(s[1]-'0');}
void board_start(void)
{
    const char *b=__TIME__;
    HAL_Init(); Stm32_Clock_Init(360,25,2,8); delay_init(180); uart_init(115200);
    LED_Init(); KEY_Init(); SDRAM_Init(); LCD_Init(); LCD_Display_Dir(1);
    PCF8574_Init(); LCD_Clear(0x1186); inputs_init();
    /* DHT11 data and PCF8574 INT share this pulled-up pin. */
    DHT11_Init();
    pad_ok=(TPAD_Init(2)==0 && tpad_default_val>0 && tpad_default_val<15000);
    base_sec=digit_pair(b)*3600+digit_pair(b+3)*60+digit_pair(b+6);
    printf("PlantLab boot TPAD=%u\r\n",pad_ok);
}
void board_read(Garden *g)
{
    u8 t=0,h=0;
    /* Read the expander first: PB12 is also its interrupt line. */
    PCF8574_ReadBit(BEEP_IO);
    if (DHT11_Read_Data(&t,&h)) {g->valid=0;return;}
    g->temp=(int)(int8_t)t;g->humidity=h;g->valid=1;
}
unsigned board_touch(void) {return pad_ok && TPAD_Scan(0);}
void board_time(unsigned *hour, unsigned *minute)
{
    u32 code,forget,seconds;
    if ((RCC->BDCR & RCC_BDCR_RTCEN) && (RCC->BDCR & RCC_BDCR_LSERDY)) {
        code=RTC->TR; forget=RTC->DR; (void)forget;
        *hour=((code>>20)&3)*10+((code>>16)&15);
        *minute=((code>>12)&7)*10+((code>>8)&15);
        if (*hour<24 && *minute<60) return;
    }
    /* No backup clock: show elapsed time since build-time seed. */
    seconds=(base_sec + HAL_GetTick()/1000U)%86400U;
    *hour=seconds/3600; *minute=seconds/60%60;
}
/* Two eight-byte records. Only written on request, never during demo. */
static u8 seq,slot=1;
static u8 record_ok(u8 *b)
{
    return b[0]=='P' && b[1]=='L' && b[2]>=1 && b[2]<=3 && b[4]<=100 && b[5]<=100 &&
        b[6]==(u8)(b[3]^b[4]^b[5]^(b[2]-1)^0xa5) && b[7]==0x5a;
}
unsigned board_restore(Garden *g)
{
    u8 a[8],b[8],*r;
    AT24CXX_Read(192,a,8);AT24CXX_Read(200,b,8);
    if(!record_ok(a) && !record_ok(b))return 0;
    slot=record_ok(b) && (!record_ok(a) || (u8)(b[3]-a[3])<128);
    r=slot?b:a;seq=r[3];g->species=r[2]-1;g->growth=r[4];g->water=r[5];return 1;
}
unsigned board_save(const Garden *g)
{
    u8 r[8]={'P','L',1,0,0,0,0,0x5a},check[8];
    u16 addr=slot?192:200;
    r[2]=1+g->species;r[3]=seq+1;r[4]=g->growth;r[5]=g->water;r[6]=r[3]^r[4]^r[5]^g->species^0xa5;
    AT24CXX_WriteOneByte(addr+7,0); AT24CXX_Write(addr,r,8); AT24CXX_Read(addr,check,8);
    if(memcmp(r,check,8))return 0;
    seq=r[3];slot^=1;return 1;
}
