#ifndef __SYSTEM_CH32V20X_H
#define __SYSTEM_CH32V20X_H

#include "ch32v20x.h"

/* CH32V20x 内部高速时钟 HSI = 24 MHz (芯片固定值，板上不接外部晶振) */
extern uint32_t SystemCoreClock;

void SystemInit(void);
void SystemCoreClockUpdate(void);

#endif
