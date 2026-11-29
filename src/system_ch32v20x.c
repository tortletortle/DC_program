#include "system_ch32v20x.h"

uint32_t SystemCoreClock = 48000000;

/* 位定义（与 sdk/ch32v20x.h 一致，这里按需引用，避免头文件重复包含问题） */
#ifndef RCC_CTLR_HSION
#define RCC_CTLR_HSION          ((uint32_t)0x00000001)
#define RCC_CTLR_HSIRDY         ((uint32_t)0x00000002)
#define RCC_CTLR_PLLON          ((uint32_t)0x01000000)
#define RCC_CTLR_PLLRDY         ((uint32_t)0x02000000)
#define RCC_CTLR_HSEON          ((uint32_t)0x00010000)
#define RCC_CTLR_HSERDY         ((uint32_t)0x00020000)
#endif

#ifndef RCC_CFGR0_SW
#define RCC_CFGR0_SW            ((uint32_t)0x00000003)
#define RCC_CFGR0_SW_HSI        ((uint32_t)0x00000000)
#define RCC_CFGR0_SW_HSE        ((uint32_t)0x00000001)
#define RCC_CFGR0_SW_PLL        ((uint32_t)0x00000002)
#define RCC_CFGR0_SWS           ((uint32_t)0x0000000C)
#define RCC_CFGR0_SWS_PLL       ((uint32_t)0x00000008)
#define RCC_CFGR0_HPRE          ((uint32_t)0x000000F0)
#define RCC_CFGR0_HPRE_DIV1     ((uint32_t)0x00000000)
#define RCC_CFGR0_PPRE2         ((uint32_t)0x00000000)
#define RCC_CFGR0_PPRE1         ((uint32_t)0x00000000)
#define RCC_CFGR0_ADCPRE        ((uint32_t)0x0000C000)
#define RCC_CFGR0_ADCPRE_DIV8   ((uint32_t)0x0000C000)
#define RCC_CFGR0_PLLSRC        ((uint32_t)0x00010000)
#define RCC_CFGR0_PLLXTPRE      ((uint32_t)0x00020000)
#define RCC_CFGR0_PLLMULL       ((uint32_t)0x003C0000)
#endif

#define FLASH_ACR_LATENCY       ((uint32_t)0x00000012) /* 48MHz: 1 wait state */

static void SetSysClockTo48_HSI(void)
{
    /* HSI 已在复位后启动；这里等待稳定 */
    while((RCC->CTLR & RCC_CTLR_HSIRDY) == 0);

    /* 复位时钟配置到默认 */
    RCC->CFGR0 &= (uint32_t)0xF0FF0000;
    RCC->CTLR  &= (uint32_t)0xFEF6FFFF;  /* 关 HSE */
    RCC->CTLR  &= (uint32_t)0xFFFBFFFF;  /* 关 PLL */
    RCC->CFGR0 &= (uint32_t)0xFF00FFFF;
    RCC->INTR  = 0x009F0000;

    /* Flash 等待周期：48MHz 需要 1WS */
    FLASH->ACTLR |= FLASH_ACR_LATENCY;

    /* PLL: 源 = HSI/2(12MHz)，倍频 ×4 → 48MHz */
    RCC->CFGR0 &= (uint32_t)~(RCC_CFGR0_PLLSRC | RCC_CFGR0_PLLXTPRE | RCC_CFGR0_PLLMULL);
    RCC->CFGR0 |= (uint32_t)(2 << 18);   /* PLLMULL = 2 → ×4 */

    /* PCLK2 = HCLK, PCLK1 = HCLK/2, ADC = PCLK2/8 */
    RCC->CFGR0 |= (uint32_t)(RCC_CFGR0_HPRE_DIV1 | RCC_CFGR0_ADCPRE_DIV8);

    /* 开 PLL */
    RCC->CTLR |= RCC_CTLR_PLLON;
    while((RCC->CTLR & RCC_CTLR_PLLRDY) == 0);

    /* 切 SYSCLK 到 PLL */
    RCC->CFGR0 &= (uint32_t)~RCC_CFGR0_SW;
    RCC->CFGR0 |= RCC_CFGR0_SW_PLL;
    while((RCC->CFGR0 & RCC_CFGR0_SWS) != RCC_CFGR0_SWS_PLL);
}

void SystemInit(void)
{
    RCC->CTLR |= RCC_CTLR_HSION;
    while((RCC->CTLR & RCC_CTLR_HSIRDY) == 0);

    RCC->CFGR0 &= (uint32_t)0xF0FF0000;
    RCC->CTLR  &= (uint32_t)0xFEF6FFFF;
    RCC->CTLR  &= (uint32_t)0xFFFBFFFF;
    RCC->CFGR0 &= (uint32_t)0xFF00FFFF;
    RCC->INTR  = 0x009F0000;

    SetSysClockTo48_HSI();
}

void SystemCoreClockUpdate(void)
{
    uint32_t tmp = 0, pllmull = 0;

    tmp = RCC->CFGR0 & RCC_CFGR0_SWS;
    switch(tmp)
    {
    case 0x00:  SystemCoreClock = 24000000; break;  /* HSI 24MHz */
    case 0x04:  SystemCoreClock = 8000000;   break; /* HSE 未配置，保守值 */
    case 0x08:
        pllmull = ((RCC->CFGR0 & RCC_CFGR0_PLLMULL) >> 18) + 2;
        /* HSI/2 = 12MHz */
        SystemCoreClock = (24000000 >> 1) * pllmull;
        break;
    default:    SystemCoreClock = 24000000; break;
    }

    tmp = (RCC->CFGR0 & RCC_CFGR0_HPRE) >> 4;
    if(tmp < 8) tmp = 0;
    else if(tmp < 0x0A) tmp = 1;
    else if(tmp < 0x0B) tmp = 2;
    else if(tmp < 0x0C) tmp = 3;
    else if(tmp < 0x0D) tmp = 4;
    else if(tmp < 0x0E) tmp = 6;
    else if(tmp < 0x0F) tmp = 7;
    else                 tmp = 9;
    SystemCoreClock >>= tmp;
}
