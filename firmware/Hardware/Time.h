#ifndef __TIME_H
#define __TIME_H

/* 定时器标志结构体 */
typedef struct{
    unsigned short ms;        /* 毫秒计数 0~999 */
    unsigned char  t2msf;     /* 2ms 标志(数码管扫描) */
    unsigned char  t10msf;    /* 10ms 标志(按键扫描) */
    unsigned char  t500msf;   /* 500ms 标志(黄灯闪烁) */
    unsigned char  t1sf;      /* 1s 标志(倒计时/时段轮换) */
} clock2_;

extern volatile clock2_ clock2;

void TIM2_Int_Init(unsigned short arr, unsigned short psc);

#endif
