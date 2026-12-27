#include "interaction.h"
#include "sys.h"
#include "myiic.h"
#include "delay.h"
#define AP 0x3c
static u8 mpu;
volatile unsigned motion_id,ap_config,bus_errors;
static int send_byte(u8 b){IIC_Send_Byte(b);return !IIC_Wait_Ack();}
static int reg_write(u8 addr,u8 reg,u8 value){
    IIC_Start();
    if(!send_byte(addr)||!send_byte(reg)||!send_byte(value))return 0; /* Wait_Ack stops on timeout */
    IIC_Stop();return 1;
}
static int reg_read(u8 addr,u8 reg,u8 *b,unsigned n){
    IIC_Start();if(!send_byte(addr)||!send_byte(reg))return 0;
    IIC_Start();if(!send_byte(addr|1))return 0;
    while(n){--n;*b++=IIC_Read_Byte(n!=0);}IIC_Stop();return 1;
}
void inputs_init(void){
    u8 b=0;
    camera_init();IIC_Init();
    if(reg_write(AP,0,4)){
        delay_ms(55);
        if(reg_write(AP,0,3)&&reg_read(AP,0,&b,1)){ap_config=b;io.ap=b==3;}
    }
    for(mpu=0xd0;mpu<=0xd2;mpu+=2){
        if(!reg_read(mpu,0x75,&b,1))continue;
        motion_id=b;
        if(b!=0x71&&b!=0x73&&b!=0x70&&b!=0x68)continue;
        if(!reg_write(mpu,0x6b,1))continue;
        delay_ms(40);
        /* +/-4 g, 8192 counts per g, 100 Hz accelerometer. */
        if(reg_write(mpu,0x6c,0)&&reg_write(mpu,0x1c,8)&&reg_write(mpu,0x1a,3)&&
           reg_write(mpu,0x19,9)&&(b==0x68||reg_write(mpu,0x1d,3))){io.imu=b;break;}
    }
    inputs_reset();
}
void inputs_reset(void){motion_reset();air_reset();vision_reset();}
static int mg(const u8 *p){return (int16_t)((p[0]<<8)|p[1])*1000/8192;}
int inputs_poll(uint32_t now){
    static u32 mt,pt,ft,blocked,previous;
    static int lock,fail_m,fail_p;
    u8 b[6];unsigned i;int event=0,cam_event=0;
    const u16 *pixels;
    if(io.imu && now-mt>=18){
        mt=now;
        if(reg_read(mpu,0x3b,b,6)){
            motion_sample(now,mg(b),mg(b+2),mg(b+4));fail_m=0;io.samples++;
        }else{bus_errors++;if(++fail_m>=6){io.imu=0;motion_reset();}}
    }
    if(io.ap && now-pt>=130){
        pt=now;
        for(i=0;i<6;i++)if(!reg_read(AP,0x0a+i,b+i,1))break;
        if(i==6){
            fail_p=0;io.readings++;io.als=(b[3]<<8)|b[2];
            io.valid=!(b[4]&64);
            if(io.valid)event=air_sample(now,((b[5]&63)<<4)|(b[4]&15));
            else air_reset();
        }else{bus_errors++;air_reset();if(++fail_p>=6)io.ap=0;}
    }
    pixels=camera_poll(now);
    if(pixels)io.images++;
    if(now-ft>=1000){io.fps=(io.images-previous)*1000U/(now-ft);ft=now;previous=io.images;}
    if(io.moving){event=0;air_reset();vision_reset();}
    if(io.mode==CAM_ONLY||io.mode==QUIET)event=0;
    if(!io.cam)vision_reset();
    if(pixels && !io.moving)cam_event=vision_sample(now,pixels);
    if(lock && now-blocked>=1100)lock=0;
    if(lock)return 0;
    if(!event && (io.mode==CAM_ONLY || (io.mode==BOTH && !io.nearby)))event=cam_event;
    if(event){blocked=now;lock=1;io.last=event;io.events++;}
    return event;
}
