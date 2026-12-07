#include "stm32f10x.h"
#include "key.h"

/* 按键 IO 初始化：PB4~PB7 下拉输入，按下为高 */
void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}

/* 按键扫描：软件去抖。每10ms调用一次，连续3次相同才认为稳定(约30ms) */
unsigned char Key_Scan(void)
{
    static unsigned char cur = 0, cnt = 0;
    unsigned char raw = (KEY1?KEY_BIT1:0) | (KEY2?KEY_BIT2:0) |
                        (KEY3?KEY_BIT3:0) | (KEY4?KEY_BIT4:0);

    if(raw != cur){
        cur = raw;
        cnt = 0;
        return 0;               /* 电平有变化，重新去抖 */
    }
    if(cnt < 3){
        cnt++;
        return 0;               /* 去抖未完成 */
    }
    return cur;                 /* 稳定，返回当前按键位图 */
}
