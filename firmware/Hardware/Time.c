#include "main.h"
#include "time.h"

volatile clock2_ clock2;

/* 定时器2初始化：arr=999, psc=71 -> 1ms 中断一次 */
void TIM2_Int_Init(unsigned short arr, unsigned short psc)
{
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    TIM_TimeBaseStructure.TIM_Period = arr;
    TIM_TimeBaseStructure.TIM_Prescaler = psc;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    TIM_Cmd(TIM2, ENABLE);
}

void TIM2_IRQHandler(void)
{
    if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
    {
        clock2.ms++;
        if((clock2.ms & 0x0001) == 0) clock2.t2msf = 1;    /* 每2ms */
        if((clock2.ms % 10) == 0)     clock2.t10msf = 1;   /* 每10ms */
        if((clock2.ms % 500) == 0)    clock2.t500msf = 1;  /* 每500ms */
        if(clock2.ms >= 1000){
            clock2.ms = 0;
            clock2.t1sf = 1;                                /* 每1s */
        }
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}
