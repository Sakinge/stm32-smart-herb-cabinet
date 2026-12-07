#include "main.h"

/* ==================== 智能中药保存柜 —— 软件模拟四季 ====================
 * 硬件真相: 12 个 LED(绿×4+红×4+黄×4) 两两并联, 只有 2 组三色灯:
 *   组R(上+下): 湿度灯  PA8=绿  PA9=红  PA10=黄
 *   组C(左+右): 温度灯  PA11=绿 PA12=红 PA15=黄
 * 数码管位置: 上=湿度  下=季节  左=天数  右=温度
 * 灯: 绿=适宜  黄=偏高/偏低  红=恶劣;  低电平点亮(SetBits=灭, ResetBits=亮)
 */

/* ==================== 引脚定义 ==================== */
#define HUMI_GREEN   GPIO_Pin_8    /* 湿度灯 绿(适宜) */
#define HUMI_RED     GPIO_Pin_9    /* 湿度灯 红(恶劣) */
#define HUMI_YELLOW  GPIO_Pin_10   /* 湿度灯 黄(偏湿/偏干) */
#define TEMP_GREEN   GPIO_Pin_11   /* 温度灯 绿(适宜) */
#define TEMP_RED     GPIO_Pin_12   /* 温度灯 红(恶劣) */
#define TEMP_YELLOW  GPIO_Pin_15   /* 温度灯 黄(偏高/偏低) */

#define ALL_LED (HUMI_GREEN|HUMI_RED|HUMI_YELLOW|TEMP_GREEN|TEMP_RED|TEMP_YELLOW)

/* ==================== 季节定义 ==================== */
#define SEASON_SPRING 0   /* 春·温暖略湿 */
#define SEASON_SUMMER 1   /* 夏·高温高湿 */
#define SEASON_AUTUMN 2   /* 秋·适宜     */
#define SEASON_WINTER 3   /* 冬·低温干燥 */
#define SEASON_MAX    SEASON_WINTER

#define DAYS_PER_SEASON 30   /* 每季安全期天数(四季统一 30 天) */
#define DAYS_BLINK_LIMIT 3   /* 剩余天数 <= 此值时天数数字闪烁 */

/* 温湿度档位分界(用于灯色):
 * 绿 = [lo, hi];  黄 = [lo-margin, hi+margin] 内非绿;  红 = 更极端 */
#define TEMP_OK_LO   10
#define TEMP_OK_HI   25
#define TEMP_MARGIN  5
#define HUMI_OK_LO   40
#define HUMI_OK_HI   60
#define HUMI_MARGIN  20

/* 季节环境表: {温度℃, 湿度%RH} */
typedef struct{
    unsigned char Temp;
    unsigned char Humi;
} SeasonCfg;

const SeasonCfg SeasonTable[4] = {
    {18, 75},   /* 春: 温暖略湿 → 温度绿 + 湿度黄 */
    {33, 85},   /* 夏: 高温高湿 → 温度红 + 湿度红 */
    {20, 45},   /* 秋: 适宜     → 温度绿 + 湿度绿 */
    {5,  35},   /* 冬: 低温干燥 → 温度黄 + 湿度黄 */
};

/* ==================== 运行状态 ==================== */
static unsigned char Season;      /* 当前季节 */
static unsigned char SafeDays;    /* 安全剩余天数 */
static unsigned char AutoRun;     /* KEY4: 1=运行 0=暂停 */
static unsigned char Emergency;   /* KEY3 按住: 虫害紧急 */
static unsigned char Flash;       /* 500ms 闪烁电平 0/1 */

/* ==================== 函数实现 ==================== */

/* LED IO 初始化 */
void LedIoInit(void){
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8|GPIO_Pin_9|GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12|GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_SetBits(GPIOA, ALL_LED);
}

/* 全灭所有灯 */
static void LedAllOff(void){
    GPIO_SetBits(GPIOA, ALL_LED);
}

/* 档位判断: 0=绿(适宜) 1=黄(偏高/偏低) 2=红(恶劣) */
static unsigned char LevelOf(int val, int lo, int hi, int margin){
    if(val >= lo && val <= hi) return 0;
    if(val >= lo - margin && val <= hi + margin) return 1;
    return 2;
}

/* 更新状态灯: 温度灯(组C) + 湿度灯(组R) */
static void UpdateLights(void){
    unsigned char tl, hl;
    LedAllOff();

    /* 虫害紧急: 全灯快闪 */
    if(Emergency){
        if(Flash) GPIO_ResetBits(GPIOA, ALL_LED);
        return;
    }

    tl = LevelOf(SeasonTable[Season].Temp, TEMP_OK_LO, TEMP_OK_HI, TEMP_MARGIN);
    hl = LevelOf(SeasonTable[Season].Humi, HUMI_OK_LO, HUMI_OK_HI, HUMI_MARGIN);

    /* 暂停: 灯慢闪提示(数码管仍正常显示), 灭半周期实现闪烁 */
    if(!AutoRun && !Flash) return;

    /* 温度灯(组C 左+右) */
    if(tl == 0)      GPIO_ResetBits(GPIOA, TEMP_GREEN);
    else if(tl == 1) GPIO_ResetBits(GPIOA, TEMP_YELLOW);
    else             GPIO_ResetBits(GPIOA, TEMP_RED);

    /* 湿度灯(组R 上+下) */
    if(hl == 0)      GPIO_ResetBits(GPIOA, HUMI_GREEN);
    else if(hl == 1) GPIO_ResetBits(GPIOA, HUMI_YELLOW);
    else             GPIO_ResetBits(GPIOA, HUMI_RED);
}

/* 刷新数码管缓存:
 * SmgBuf[0..1]=季节(下) [2..3]=温度(右) [4..5]=湿度(上) [6..7]=天数(左) */
static void UpdateDisplay(void){
    unsigned char i;
    unsigned char c;
    unsigned char t, h, d;

    /* 虫害紧急: 4 个灯管全显闪烁 "--" */
    if(Emergency){
        c = Flash ? SMG_DASH : SMG_BLANK;
        for(i = 0; i < 8; i++) SmgBuf[i] = c;
        return;
    }

    t = SeasonTable[Season].Temp;
    h = SeasonTable[Season].Humi;
    d = SafeDays;

    SmgBuf[0] = 0;          SmgBuf[1] = Season + 1;   /* 下=季节 01~04 */
    SmgBuf[2] = t/10%10;    SmgBuf[3] = t%10;         /* 右=温度 */
    SmgBuf[4] = h/10%10;    SmgBuf[5] = h%10;         /* 上=湿度 */
    SmgBuf[6] = d/10%10;    SmgBuf[7] = d%10;         /* 左=天数 */

    /* 天数快结束: 数字闪烁 */
    if(d <= DAYS_BLINK_LIMIT && !Flash){
        SmgBuf[6] = SMG_BLANK;
        SmgBuf[7] = SMG_BLANK;
    }
}

/* 按键处理(每10ms调用) */
static u8 lastKeys = 0;
static void ProcessKeys(void){
    u8 keys = Key_Scan();
    u8 pressed = keys & (keys ^ lastKeys);   /* 按下沿 */
    lastKeys = keys;

    if(pressed & KEY_BIT1){          /* KEY1: 切换季节(同时复位天数) */
        Season = (Season >= SEASON_MAX) ? SEASON_SPRING : (Season + 1);
        SafeDays = DAYS_PER_SEASON;
    }
    if(pressed & KEY_BIT2){          /* KEY2: 复位天数 */
        SafeDays = DAYS_PER_SEASON;
    }
    if(keys & KEY_BIT3){             /* KEY3: 虫害紧急(按住) */
        Emergency = 1;
    }else{
        Emergency = 0;
    }
    if(pressed & KEY_BIT4){          /* KEY4: 暂停/恢复运行 */
        AutoRun = !AutoRun;
    }
}

/* 1秒任务: 安全天数递减, 到0自动切换季节 */
static void Tick1s(void){
    if(!AutoRun) return;             /* 暂停 */
    if(Emergency) return;            /* 紧急时天数暂停 */

    if(SafeDays > 0){
        SafeDays--;                  /* 每天 -1 */
    }else{
        /* 天数到 0 → 自动切换下一季节并复位天数 */
        Season = (Season >= SEASON_MAX) ? SEASON_SPRING : (Season + 1);
        SafeDays = DAYS_PER_SEASON;
    }
}

int main(void){
    SystemInit();
    TIM2_Int_Init(999, 71);   /* 1ms 基准中断 */
    SegIoInit();
    PosIoInit();
    LedIoInit();
    Key_Init();

    Season = SEASON_SPRING;
    SafeDays = DAYS_PER_SEASON;
    AutoRun = 1;

    while(1){
        if(clock2.t2msf){            /* 数码管扫描 每2ms */
            clock2.t2msf = 0;
            smg.SegSel++;
            if(smg.SegSel > 7) smg.SegSel = 0;
            UpdateDisplay();
            SmgShow();
        }
        if(clock2.t10msf){           /* 按键扫描 每10ms */
            clock2.t10msf = 0;
            ProcessKeys();
        }
        if(clock2.t500msf){          /* 闪烁 每500ms */
            clock2.t500msf = 0;
            Flash = !Flash;
        }
        if(clock2.t1sf){             /* 1秒任务 */
            clock2.t1sf = 0;
            Tick1s();
        }
        UpdateLights();              /* 状态灯刷新 */
    }
}
