#ifndef APP_H
#define APP_H

#include "ch32v20x.h"

typedef struct {
    float vin, vout, vbus;     /* V */
    float cell[4];             /* V */
    float isup, iout;          /* A (isup 带符号：放电为正) */
    float temp_c;              /* ℃ */
    int   inok, outen, flt;    /* 回读状态 0/1 */
    int   soc_pct;             /* 粗略电量 0..100 */
    int   oled_ok;
} meas_t;

extern meas_t g_meas;

void app_init(void);
void app_meas_update(void);
void app_control(void);        /* 冗余软件保护：CHG_OFF / BST_OFF */
void app_leds(u32 now_ms);
void app_key_scan(u32 now_ms);
void app_console(void);        /* UART 调试命令行 */
void app_oled_ui(void);
void app_report(void);

#endif /* APP_H */
