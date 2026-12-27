#include "sys.h"
#include "remote.h"

/* TIM1_CH1 on PA8. A free-running 1 MHz clock avoids timing by ISR latency. */
static volatile uint8_t pending;
static NecState decoder;
void Remote_Init(void)
{
    GPIO_InitTypeDef io = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM1_CLK_ENABLE();
    io.Pin=GPIO_PIN_8;
    io.Mode=GPIO_MODE_AF_PP;
    io.Pull=GPIO_PULLUP;
    io.Speed=GPIO_SPEED_HIGH;
    io.Alternate=GPIO_AF1_TIM1;
    HAL_GPIO_Init(GPIOA,&io);
    TIM1->CR1=0;
    TIM1->PSC=(2U*HAL_RCC_GetPCLK2Freq()/1000000U)-1U; /* APB2 /2 */
    TIM1->ARR=0xffff;
    TIM1->CCMR1=TIM_CCMR1_CC1S_0 | (3U<<4);
    TIM1->CCER=TIM_CCER_CC1P | TIM_CCER_CC1E;
    TIM1->EGR=TIM_EGR_UG;
    TIM1->SR=0;
    TIM1->DIER=TIM_DIER_CC1IE;
    HAL_NVIC_SetPriority(TIM1_CC_IRQn,1,0);
    HAL_NVIC_EnableIRQ(TIM1_CC_IRQn);
    TIM1->CR1=TIM_CR1_CEN;
}

void TIM1_CC_IRQHandler(void)
{
    static uint16_t prev;
    static uint32_t prev_ms;
    uint32_t sr=TIM1->SR;
    uint16_t tick=(uint16_t)TIM1->CCR1;
    uint32_t now=HAL_GetTick();
    uint8_t code;
    if (sr & TIM_SR_CC1OF) TIM1->SR=~TIM_SR_CC1OF;
    if (!(sr & TIM_SR_CC1IF) || (sr & TIM_SR_CC1OF) || now-prev_ms>20U) {
        decoder.remaining=0;
    } else {
        code=nec_interval(&decoder,(uint16_t)(tick-prev),now);
        if (code) pending=code;
    }
    prev=tick; prev_ms=now;
}
uint8_t Remote_Scan(void)
{
    uint32_t mask=__get_PRIMASK();
    uint8_t result;
    __disable_irq();
    result=pending;
    pending=0;
    __set_PRIMASK(mask);
    return result;
}
