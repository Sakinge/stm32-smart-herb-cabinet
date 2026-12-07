#ifndef __KEY_H
#define __KEY_H
#include "sys.h"

#define KEY1 PBin(4)
#define KEY2 PBin(5)
#define KEY3 PBin(6)
#define KEY4 PBin(7)

/* 按键位图 */
#define KEY_BIT1 0x01
#define KEY_BIT2 0x02
#define KEY_BIT3 0x04
#define KEY_BIT4 0x08

void Key_Init(void);
unsigned char Key_Scan(void);   /* 返回去抖后的当前按键位图，电平稳定时才非0 */

#endif
