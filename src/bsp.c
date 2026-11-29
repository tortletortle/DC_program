#include "bsp.h"
#include "board.h"
#include "debug.h"   /* Delay_*, USART_Printf_Init, printf 重定向(USART1) */

static vs16 adc_cal = 0;

/* ---------------- GPIO ---------------- */
void bsp_gpio_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);

    /* 控制输出：推挽 */
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;

    gpio.GPIO_Pin = CHG_OFF_PIN;  GPIO_Init(CHG_OFF_PORT, &gpio);
    gpio.GPIO_Pin = BST_OFF_PIN;  GPIO_Init(BST_OFF_PORT, &gpio);
    gpio.GPIO_Pin = FLT_RST_PIN;  GPIO_Init(FLT_RST_PORT, &gpio);
    gpio.GPIO_Pin = LED_RUN_PIN;  GPIO_Init(LED_RUN_PORT, &gpio);
    gpio.GPIO_Pin = LED_FLT_PIN;  GPIO_Init(LED_FLT_PORT, &gpio);

    /* 默认：不干预硬件，灯灭 */
    out_chg_off(0);
    out_bst_off(0);
    out_flt_rst(0);
    led_run(0);
    led_flt(0);

    /* 状态输入：INOK / OUTEN_FB / FLT_FB 下拉(浮空亦可)，KEY 上拉 */
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    gpio.GPIO_Pin = INOK_PIN;     GPIO_Init(INOK_PORT, &gpio);
    gpio.GPIO_Pin = OUTEN_FB_PIN; GPIO_Init(OUTEN_FB_PORT, &gpio);
    gpio.GPIO_Pin = FLT_FB_PIN;   GPIO_Init(FLT_FB_PORT, &gpio);

    gpio.GPIO_Mode = GPIO_Mode_IPU;
    gpio.GPIO_Pin = KEY_PIN;      GPIO_Init(KEY_PORT, &gpio);
}

/* ---------------- ADC ---------------- */
void bsp_adc_init(void)
{
    GPIO_InitTypeDef gpio = {0};
    ADC_InitTypeDef adc = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_ADC1, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div8);

    /* PA0..PA7 全部模拟输入（VIN/VOUT/ISUP/IOUT/BUS/TAP3/TAP2/TAP1） */
    gpio.GPIO_Mode = GPIO_Mode_AIN;
    gpio.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 |
                    GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_Init(GPIOA, &gpio);

    /* PB0/PB1 模拟（NTC / VREF）；PB10/11/14/15 为 OPA 输入，同样模拟 */
    gpio.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_10 |
                    GPIO_Pin_11 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOB, &gpio);

    adc.ADC_Mode = ADC_Mode_Independent;
    adc.ADC_ScanConvMode = DISABLE;
    adc.ADC_ContinuousConvMode = DISABLE;
    adc.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    adc.ADC_DataAlign = ADC_DataAlign_Right;
    adc.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &adc);

    ADC_Cmd(ADC1, ENABLE);
    ADC_BufferCmd(ADC1, DISABLE);   /* 与官方例程一致，扩大输入范围 */

    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));
    adc_cal = Get_CalibrationValue(ADC1);
}

u16 bsp_adc_raw(u8 ch)
{
    ADC_RegularChannelConfig(ADC1, ch, 1, ADC_SampleTime_239Cycles5);
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));
    return ADC_GetConversionValue(ADC1);
}

u16 bsp_adc_read(u8 ch)
{
    s16 v = (s16)bsp_adc_raw(ch) + adc_cal;
    if(v < 0) v = 0;
    if(v > 4095) v = 4095;
    return (u16)v;
}

/* ---------------- OPA (内部运放，CH0 输入 + OUT0 输出) ---------------- */
void bsp_opa_init(void)
{
    OPA_InitTypeDef opa = {0};

    /* OPA1: +PB15  -PB11  输出 PA3(IOUT_AMP) */
    opa.OPA_NUM = OPA1;
    opa.PSEL = CHP0;
    opa.NSEL = CHN0;
    opa.Mode = OUT_IO_OUT0;
    OPA_Init(&opa);
    OPA_Cmd(OPA1, ENABLE);

    /* OPA2: +PB14  -PB10  输出 PA2(ISUP_AMP) */
    opa.OPA_NUM = OPA2;
    opa.PSEL = CHP0;
    opa.NSEL = CHN0;
    opa.Mode = OUT_IO_OUT0;
    OPA_Init(&opa);
    OPA_Cmd(OPA2, ENABLE);
}

/* ---------------- UART (USART1: PA9 TX / PA10 RX) ---------------- */
void bsp_uart_init(uint32_t baud)
{
    USART_Printf_Init(baud);   /* 同时完成 printf 重定向所需的 USART1 配置 */
}

int bsp_uart_getc(void)
{
    if(USART_GetFlagStatus(USART1, USART_FLAG_RXNE) != RESET){
        return (int)(USART_ReceiveData(USART1) & 0xFF);
    }
    return -1;
}

void bsp_uart_putc(char c)
{
    while(USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
    USART_SendData(USART1, (u8)c);
}

/* ---------------- 汇总 ---------------- */
void bsp_init(void)
{
    bsp_gpio_init();
    bsp_opa_init();
    bsp_adc_init();
    bsp_uart_init(115200);
}
