#include "main.h"

smg_ smg;
unsigned char SmgBuf[8] = {0,0,0,0,0,0,0,0};

/* 共阴数码管段码: 0~9, A~F, '-', 空 */
unsigned char smg_seg_code[] = {
    0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f,  /* 0~9 */
    0x77,0x7c,0x39,0x5e,0x79,0x71,                       /* A~F */
    0x40,0x00,                                         /* '-', 空 */
    0x73                                             /* 'P' */
};

/* 段选 PA0~PA7 */
const unsigned short smg_seg_pin[8]   = {GPIO_Pin_0,GPIO_Pin_1,GPIO_Pin_2,GPIO_Pin_3,GPIO_Pin_4,GPIO_Pin_5,GPIO_Pin_6,GPIO_Pin_7};
/* 位选 PB8~PB15(低电平选中) */
const unsigned short smg_digit_pin[8] = {GPIO_Pin_8,GPIO_Pin_9,GPIO_Pin_10,GPIO_Pin_11,GPIO_Pin_12,GPIO_Pin_13,GPIO_Pin_14,GPIO_Pin_15};

/* 段选 IO 初始化 */
void SegIoInit(void){
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOA, GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7);
}

/* 位选 IO 初始化 */
void PosIoInit(void){
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8|GPIO_Pin_9|GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_SetBits(GPIOB, GPIO_Pin_8|GPIO_Pin_9|GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15);
}

/* 数码管动态扫描：点亮当前位(SmgBuf[smg.SegSel]) */
void SmgShow(void){
    unsigned char i;
    unsigned char code = smg_seg_code[SmgBuf[smg.SegSel]];

    /* 先关掉所有位选(消隐，防拖影) */
    GPIO_SetBits(GPIOB, GPIO_Pin_8|GPIO_Pin_9|GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15);

    /* 输出段码到 PA0~PA7 */
    for(i=0;i<8;i++){
        if(code & 0x01) GPIO_SetBits(GPIOA, smg_seg_pin[i]);
        else            GPIO_ResetBits(GPIOA, smg_seg_pin[i]);
        code >>= 1;
    }

    /* 选中当前位 */
    GPIO_ResetBits(GPIOB, smg_digit_pin[smg.SegSel]);
}
