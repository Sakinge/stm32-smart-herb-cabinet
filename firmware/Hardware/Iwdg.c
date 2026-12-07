#include "main.h"

void IwdgInit(uint8_t prer, uint16_t rlr)//看门狗初始化函数
{
    IWDG->KR = 0X5555; 
    IWDG->PR = prer;    
    IWDG->RLR = rlr;    
    IWDG->KR = 0XAAAA;  
    IWDG->KR = 0XCCCC; 
}

void IwdgFeed(void)//喂狗
{
    IWDG->KR = 0XAAAA;  
}
