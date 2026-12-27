/* PB12 is shared with the expander interrupt. Only pull it LOW or release it.
 * TIM5 runs at 1 MHz, independently of the TIM2 touch capture. */
volatile u32 dht_error, dht_progress, dht_raw, dht_preamble;
volatile u32 dht_high[40];
void DHT11_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIOB->OTYPER |= GPIO_PIN_12;
    GPIOB->BSRR = GPIO_PIN_12;
    DHT11_IO_IN();
    __HAL_RCC_TIM5_CLK_ENABLE();
    TIM5->CR1=0;
    TIM5->PSC=HAL_RCC_GetPCLK1Freq()*2U/1000000U-1U;
    TIM5->ARR=0xffffffffU;
    TIM5->EGR=TIM_EGR_UG;
    TIM5->CR1=TIM_CR1_CEN;
}

static u32 wait_end(u32 high,u32 limit)
{
    u32 start=TIM5->CNT;
    while (((GPIOB->IDR & GPIO_PIN_12)!=0U)==high) {
        if ((u32)(TIM5->CNT-start)>=limit) return limit;
    }
    return TIM5->CNT-start;
}

static u8 sample(u8 data[5])
{
    unsigned i;
    u32 fall,ack,high,lo;
    dht_progress=0;dht_preamble=0;dht_raw=0;
    GPIOB->BSRR=(u32)GPIO_PIN_12<<16;
    DHT11_IO_OUT();
    delay_ms(22);
    if(GPIOB->IDR & GPIO_PIN_12) {DHT11_IO_IN();return 1;}
    GPIOB->BSRR=GPIO_PIN_12;
    DHT11_IO_IN();
    if(wait_end(0,60)>=60) return 2;
    fall=wait_end(1,180);
    if(fall>=180)return 3;
    ack=wait_end(0,160);
    if(ack>=160)return 4;
    high=wait_end(1,160);
    dht_preamble=(fall<<16)|(ack<<8)|high;
    if(high>=160)return 5;
    for(i=0;i<40;i++) {
        lo=wait_end(0,125);
        if(lo>=125)return 6;
        high=wait_end(1,125);
        if(high>=125)return 7;
        dht_high[i]=high;
        data[i/8]=(u8)((data[i/8]<<1)|(high>=48));
        dht_progress=i+1;
    }
    dht_raw=((u32)data[0]<<24)|((u32)data[1]<<16)|((u32)data[2]<<8)|data[3];
    if((u8)(data[0]+data[1]+data[2]+data[3])!=data[4])return 8;
    if(!data[0] || data[0]>100 || data[2]>60)return 9;
    return 0;
}

u8 DHT11_Read_Data(u8 *temp,u8 *humi)
{
    u8 data[5]={0};
    dht_error=sample(data);
    if(dht_error)return (u8)dht_error;
    *humi=data[0];
    *temp=(data[3]&0x80U)?(u8)(0-data[2]):data[2];
    return 0;
}
