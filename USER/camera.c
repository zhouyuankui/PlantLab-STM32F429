#include "interaction.h"
#include "ov5640.h"
#include "pcf8574.h"
#include "dcmi.h"
#include "delay.h"
#include <string.h>
#define NO_FRAME 255U
#define ROWS 4U
/* Inside LTDC's 0x1F4000 reservation, after the 480x272 front and back pages. */
static u16 *frames[3];
static u32 chunks[2][CAM_W*ROWS/2];
static const u32 stripe_pixels=CAM_W*ROWS, stripes=CAM_H/ROWS;
static u16 stripe;
static u8 writing;
static volatile u8 ready=NO_FRAME,held=NO_FRAME,running,fault;
static u32 last_frame;
volatile u32 camera_frames, camera_restarts, camera_errors, camera_last_error;

/* The LTDC and DMA2D also use SDRAM. Keep the real-time DCMI DMA targets
 * in internal SRAM; copy each completed stripe while DMA fills the other. */
static void rgb_stripe(void)
{
    u32 bank;
    if (!running || fault) return;
    bank=(DMA2_Stream1->CR & DMA_SxCR_CT) ? 0U:1U;
    memcpy(frames[writing] + stripe*stripe_pixels, chunks[bank], stripe_pixels*2U);
    if (++stripe == stripes) {
        stripe=0;
        ready=writing;
        ++camera_frames;
        writing=(writing+1U)%3U;
        if (writing==held) writing=(writing+1U)%3U;
    }
}

u16 *capture_take(void)
{
    u8 bank;
    u32 mask=__get_PRIMASK();
    __disable_irq();
    bank=ready;
    if (bank!=NO_FRAME) { held=bank; ready=NO_FRAME; }
    __set_PRIMASK(mask);
    return bank==NO_FRAME ? NULL : frames[bank];
}

void jpeg_data_process(void) {} /* RGB only */
void HAL_DCMI_ErrorCallback(DCMI_HandleTypeDef *h)
{
    if (h==&DCMI_Handler && running) {
        ++camera_errors;
        camera_last_error=h->ErrorCode;
        fault=1;
    }
}
static void stop_stream(void)
{
    u32 start=HAL_GetTick();
    running=0;
    DCMI->CR &= ~DCMI_CR_CAPTURE;
    while ((DCMI->CR & DCMI_CR_CAPTURE) && HAL_GetTick()-start<250U) {}
    HAL_NVIC_DisableIRQ(DCMI_IRQn);
    HAL_NVIC_DisableIRQ(DMA2_Stream1_IRQn);
    __HAL_DMA_DISABLE(&DMADMCI_Handler);
    __HAL_DCMI_DISABLE(&DCMI_Handler);
    while ((DMA2_Stream1->CR & DMA_SxCR_EN) && HAL_GetTick()-start<260U) {}
    if (DCMI->CR & DCMI_CR_CAPTURE) {
        __HAL_RCC_DCMI_FORCE_RESET();
        __HAL_RCC_DCMI_RELEASE_RESET();
        DCMI_Init();
        HAL_NVIC_DisableIRQ(DCMI_IRQn);
    }
}

static void start_stream(u32 addr0, u32 addr1, u16 words)
{
    DCMI_DMA_Init(addr0,addr1,words,DMA_MDATAALIGN_WORD,DMA_MINC_ENABLE);
    HAL_NVIC_SetPriority(DMA2_Stream1_IRQn,0,0);
    HAL_NVIC_SetPriority(DCMI_IRQn,1,0);
    DCMI->ICR=0x1fU;
    DCMI->IER=DCMI_IT_ERR|DCMI_IT_OVF;
    HAL_NVIC_ClearPendingIRQ(DCMI_IRQn);
    HAL_NVIC_EnableIRQ(DCMI_IRQn);
    DCMI_Handler.ErrorCode=HAL_DCMI_ERROR_NONE;
    fault=0;
    running=1;
    __HAL_DCMI_ENABLE(&DCMI_Handler);
    /* DMA targets SRAM, not the LCD command register. */
    __HAL_DMA_ENABLE(&DMADMCI_Handler);
    DCMI->CR |= DCMI_CR_CAPTURE;
}


static void begin(void){
    ready=held=NO_FRAME; writing=0; stripe=0;
    dcmi_rx_callback=rgb_stripe;
    start_stream((u32)chunks[0],(u32)chunks[1],stripe_pixels/2U);
    last_frame=HAL_GetTick();
}
void camera_init(void){
    unsigned i;
    GPIO_InitTypeDef pins={0};
    /* Hold OLED CS and WR inactive with weak pulls while probing SCCB.
     * On a camera these lines are outputs, so do not drive them. */
    __HAL_RCC_GPIOB_CLK_ENABLE();__HAL_RCC_GPIOH_CLK_ENABLE();
    pins.Mode=GPIO_MODE_INPUT;pins.Pull=GPIO_PULLUP;
    pins.Pin=GPIO_PIN_7;HAL_GPIO_Init(GPIOB,&pins);
    pins.Pin=GPIO_PIN_8;HAL_GPIO_Init(GPIOH,&pins);
    for(i=0;i<3;i++){
        if(!OV5640_Init())break;
        delay_ms(20);
    }
    if(i==3){
        /* Release the camera bus before claiming the shared P7 data pins.
         * No runtime switch on a stalled camera stream. */
        if(PCF8574_Init()==0 && PCF8574_ReadBit(DCMI_PWDN_IO)){
            delay_ms(20);io.oled=1;io.mode=AIR_ONLY;
        }
        return;
    }
    OV5640_RGB565_Mode(); OV5640_Light_Mode(0); OV5640_Color_Saturation(3);
    OV5640_Brightness(4); OV5640_Contrast(3); OV5640_Sharpness(33);
    if(!OV5640_Focus_Init()) OV5640_Focus_Constant();
    OV5640_OutSize_Set(16,4,CAM_W,CAM_H);delay_ms(90);
    for(i=0;i<3;i++)frames[i]=(u16*)0xC0100000UL+i*CAM_W*CAM_H;
    DCMI_Init(); HAL_NVIC_DisableIRQ(DCMI_IRQn); __HAL_DCMI_DISABLE(&DCMI_Handler);
    begin();
}
const uint16_t *camera_poll(uint32_t now){
    static unsigned retries;
    u16 *im;
    if(!running)return NULL;
    if(fault || now-last_frame>1000U){
        stop_stream();io.cam=0;io.preview=NULL;io.fps=0;
        if(++retries<=3){++camera_restarts;begin();}
        return NULL;
    }
    im=capture_take();
    if(im){io.cam=1;last_frame=now;retries=0;io.preview=im;}
    return im;
}
