#ifndef BOARD_H
#define BOARD_H

#include "ch32v20x.h"

/*
 * 超容 UPS 监控板  supercap_ups  主控 CH32V203C8T6
 * 所有数值均由原理图电阻/器件反推，bench 实测后可在 app_config 中微调。
 */

/* ---------- 分压比：物理电压 = ADC 引脚电压 * K ---------- */
#define K_VIN     11.0f        /* R711 100k / R712 10k   -> 满量程 ~36.3V */
#define K_VOUT    4.333333f    /* R713 100k / R714 30k   -> ~14.3V */
#define K_BUS     3.142857f    /* R715 120k / R716 56k   -> ~10.37V */
#define K_TAP3    2.785714f    /* R717 100k / R718 56k   -> ~9.19V  */
#define K_TAP2    2.0f         /* R719 100k / R720 100k  -> ~6.6V   */
#define K_TAP1    1.5f         /* R721 100k / R722 200k  -> ~4.95V  */

/* ---------- 基准与电流采样 ---------- */
#define VREF_MV         2495.0f   /* CJ431 2.495V，接 ADC ch9 用于校准 */
#define R308_OHM        0.020f    /* 超容回路采样电阻 */
#define R503_OHM        0.020f    /* 输出回路采样电阻 */
#define ISUP_GAIN       20.0f     /* 超容电流差分放大倍数 */
#define ISUP_OFFSET_V   1.65f     /* 超容电流放大器偏置 (V1P65) */
#define IOUT_GAIN       52.0f     /* 输出电流同相放大倍数 */

/* ---------- NTC (CMFA 103F3435, 10k@25C, B=3435) ---------- */
#define NTC_R25         10000.0f
#define NTC_B           3435.0f
#define NTC_RTOP        10000.0f  /* R723 */

/* ---------- 超容组与阈值（设计标称值） ---------- */
#define CELLS           4
#define CELL_V_ABS      2.70f     /* 单体绝对上限 */
#define CELL_V_CV       2.38f     /* 恒压充电目标 */
#define PACK_V_ABS      (CELLS * CELL_V_ABS)   /* 10.80V */
#define PACK_V_CV       (CELLS * CELL_V_CV)    /* 9.52V  */

#define VIN_OV          14.0f     /* 输入过压断开点(硬件比较器) */
#define VIN_UV_OK       10.8f     /* 输入欠压接通点 */
#define VIN_UV_LOSS     9.9f      /* 判主电掉电点 */
#define VBUS_CUTOFF     7.0f      /* 软件关升压保护超容不过放 */
#define VBOOST_NOM      12.0f     /* 升压输出标称 */
#define PG_ON           11.4f     /* 输出接通门限 */
#define PG_OFF          10.0f     /* 输出断开门限 */
#define ISCP_A          1.81f     /* 输出短路锁存门限 */
#define ICHARGE_A       0.79f     /* 充电恒流值 */

/* ---------- ADC 通道 ---------- */
enum {
    ACH_VIN = 0, ACH_VOUT = 1, ACH_ISUP = 2, ACH_IOUT = 3, ACH_BUS = 4,
    ACH_TAP3 = 5, ACH_TAP2 = 6, ACH_TAP1 = 7, ACH_NTC = 8, ACH_VREF = 9,
    ACH_COUNT = 10
};

/* ---------- 控制输出 ---------- */
#define CHG_OFF_PORT   GPIOB
#define CHG_OFF_PIN    GPIO_Pin_8     /* 高=停止充电 */
#define BST_OFF_PORT   GPIOB
#define BST_OFF_PIN    GPIO_Pin_9     /* 高=关升压/7V截止 */
#define FLT_RST_PORT   GPIOA
#define FLT_RST_PIN    GPIO_Pin_15    /* 高脉冲=清短路锁存 */
#define LED_RUN_PORT   GPIOC
#define LED_RUN_PIN    GPIO_Pin_13    /* 绿：运行 */
#define LED_FLT_PORT   GPIOB
#define LED_FLT_PIN    GPIO_Pin_3     /* 红：故障 */

/* ---------- 状态输入（经分压的 FT 脚） ---------- */
#define INOK_PORT      GPIOB
#define INOK_PIN       GPIO_Pin_12    /* 高=输入正常 */
#define OUTEN_FB_PORT  GPIOB
#define OUTEN_FB_PIN   GPIO_Pin_13    /* 高=输出级已使能 */
#define FLT_FB_PORT    GPIOA
#define FLT_FB_PIN     GPIO_Pin_8     /* 高=故障锁存 */
#define KEY_PORT       GPIOB
#define KEY_PIN        GPIO_Pin_4     /* SW2，低有效 */

/* ---------- 内联操作 ---------- */
static inline void led_run(int on){ GPIO_WriteBit(LED_RUN_PORT, LED_RUN_PIN, on ? Bit_SET : Bit_RESET); }
static inline void led_flt(int on){ GPIO_WriteBit(LED_FLT_PORT, LED_FLT_PIN, on ? Bit_SET : Bit_RESET); }
static inline void out_chg_off(int on){ GPIO_WriteBit(CHG_OFF_PORT, CHG_OFF_PIN, on ? Bit_SET : Bit_RESET); }
static inline void out_bst_off(int on){ GPIO_WriteBit(BST_OFF_PORT, BST_OFF_PIN, on ? Bit_SET : Bit_RESET); }
static inline void out_flt_rst(int on){ GPIO_WriteBit(FLT_RST_PORT, FLT_RST_PIN, on ? Bit_SET : Bit_RESET); }

static inline int in_inok(void){ return GPIO_ReadInputDataBit(INOK_PORT, INOK_PIN) == Bit_SET; }
static inline int in_outen_fb(void){ return GPIO_ReadInputDataBit(OUTEN_FB_PORT, OUTEN_FB_PIN) == Bit_SET; }
static inline int in_flt_fb(void){ return GPIO_ReadInputDataBit(FLT_FB_PORT, FLT_FB_PIN) == Bit_SET; }
static inline int in_key(void){ return GPIO_ReadInputDataBit(KEY_PORT, KEY_PIN) == Bit_RESET; } /* 按下=1 */

#endif /* BOARD_H */
