#include "app.h"
#include "bsp.h"
#include "debug.h"

int main(void)
{
    SystemCoreClockUpdate();
    Delay_Init();
    bsp_init();            /* gpio + opa + adc(+cal) + uart1 115200 */
    app_init();            /* oled + 初始状态 */

    printf("\r\n==============================\r\n");
    printf(" CH32V203 Supercap UPS v1.0\r\n");
    printf("==============================\r\n");
    printf(" UART 115200 on PA9/PA10\r\n");
    printf(" Press 'h' for help\r\n\r\n");

    u32 tick = 0;
    while(1){
        app_console();
        app_key_scan(tick);
        app_leds(tick);

        if(tick % 20 == 0){        /* ~200ms 采样 + 控制 */
            app_meas_update();
            app_control();
        }
        if(tick % 100 == 0){       /* ~1s 上报 + OLED */
            app_report();
            app_oled_ui();
        }

        Delay_Ms(10);
        tick += 10;
    }
}
