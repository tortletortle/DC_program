#ifndef BSP_H
#define BSP_H

#include "ch32v20x.h"

void bsp_init(void);              /* gpio + adc + opa + uart */
void bsp_gpio_init(void);
void bsp_adc_init(void);
void bsp_opa_init(void);
void bsp_uart_init(uint32_t baud);

u16  bsp_adc_read(u8 ch);         /* 已加芯片校准偏置，0..4095 */
u16  bsp_adc_raw(u8 ch);          /* 原始值 */

int  bsp_uart_getc(void);         /* 非阻塞，无数据返回 -1 */
void bsp_uart_putc(char c);

#endif /* BSP_H */
