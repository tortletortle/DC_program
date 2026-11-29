#ifndef SSD1306_H
#define SSD1306_H

#include "ch32v20x.h"

/* 返回 1=检测到并初始化成功，0=未接(后续写操作自动跳过) */
int  oled_init(void);
void oled_clear(void);
void oled_puts(u8 page, u8 col, const char *s);   /* page 0..7, col 0..127 */
void oled_printf(u8 page, u8 col, const char *fmt, ...);

#endif /* SSD1306_H */
