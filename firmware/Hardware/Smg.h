#ifndef __SMG_H
#define __SMG_H

/* 数码管段码索引(对应 Smg.c 里的 smg_seg_code 表) */
#define SMG_A     10   /* 'A' */
#define SMG_DASH  16   /* '-' */
#define SMG_BLANK 17   /* 空(全灭) */
#define SMG_P     18   /* 'P' */

void SegIoInit(void);
void PosIoInit(void);
void SmgShow(void);

typedef struct{
    unsigned char PosSel;
    unsigned char SegSel;
} smg_;
extern smg_ smg;

extern unsigned char SmgBuf[8];   /* 8 位数码管显示缓存 */

#endif
