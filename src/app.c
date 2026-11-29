#include "app.h"
#include "board.h"
#include "bsp.h"
#include "ssd1306.h"
#include "debug.h"

#include <stdio.h>
#include <string.h>

/* ln(x) 的多项式近似（atanh 变换，前 6 项），避免链接 libm 省 Flash；
 * x 在 0.2~5 范围内误差 <1%，温度显示足够。 */
static float my_logf(float x)
{
    float z = (x - 1.0f) / (x + 1.0f);
    float z2 = z * z;
    float s = z * (1.0f + z2 * (1.0f / 3.0f + z2 * (1.0f / 5.0f + z2 * (1.0f / 7.0f + z2 * (1.0f / 9.0f + z2 / 11.0f)))));
    return 2.0f * s;
}

meas_t g_meas;

static u8  g_ui_page = 0;
static u8  g_chg_off = 0, g_bst_off = 0;
static u32 g_key_t0 = 0;
static int g_key_prev = 0, g_key_long = 0;

/* ---------- 小工具 ---------- */
static float fmax4(const float *a){
    float m = a[0];
    for(int i=1;i<4;i++) if(a[i]>m) m=a[i];
    return m;
}
static void f2s(char *b, int n, float v){
    int c = (int)(v*100.0f + (v>=0?0.5f:-0.5f));
    if(c<0) snprintf(b,n,"-%d.%02d",(-c)/100,(-c)%100);
    else    snprintf(b,n,"%d.%02d", c/100, c%100);
}
static void f3s(char *b, int n, float v){
    int c = (int)(v*1000.0f + (v>=0?0.5f:-0.5f));
    if(c<0) snprintf(b,n,"-%d.%03d",(-c)/1000,(-c)%1000);
    else    snprintf(b,n,"%d.%03d", c/1000, c%1000);
}

void clear_fault(void){
    out_flt_rst(1);
    Delay_Ms(5);
    out_flt_rst(0);
}

/* ---------- 初始化 ---------- */
void app_init(void)
{
    memset(&g_meas,0,sizeof(g_meas));
    g_meas.oled_ok = oled_init();
    out_chg_off(0);
    out_bst_off(0);
    out_flt_rst(0);
    led_run(0);
    led_flt(0);
}

/* ---------- 采样换算 ---------- */
void app_meas_update(void)
{
    u16 cv = bsp_adc_read(ACH_VREF);
    /* ADC 满量程电压：由 2.495V 基准反推；异常时退回 3.3V */
    float vfs = (cv > 200) ? ((VREF_MV/1000.0f) * 4095.0f / (float)cv) : 3.3f;

    #define PV(ch) (vfs * (float)bsp_adc_read(ch) / 4095.0f)

    g_meas.vin  = PV(ACH_VIN)  * K_VIN;
    g_meas.vout = PV(ACH_VOUT) * K_VOUT;
    g_meas.vbus = PV(ACH_BUS)  * K_BUS;

    float tap3 = PV(ACH_TAP3) * K_TAP3;
    float tap2 = PV(ACH_TAP2) * K_TAP2;
    float tap1 = PV(ACH_TAP1) * K_TAP1;

    float visup = PV(ACH_ISUP);
    float viout = PV(ACH_IOUT);
    g_meas.isup = (visup - ISUP_OFFSET_V) / (ISUP_GAIN * R308_OHM);
    g_meas.iout = viout / (IOUT_GAIN * R503_OHM);
    if(g_meas.iout < 0) g_meas.iout = 0;

    float capn = g_meas.isup * R308_OHM;   /* CAP_N 相对地的小压降 */
    g_meas.cell[0] = tap1 - capn;
    g_meas.cell[1] = tap2 - tap1;
    g_meas.cell[2] = tap3 - tap2;
    g_meas.cell[3] = g_meas.vbus - tap3;

    /* NTC：上拉 3V3 与 ADC 参考同源，ratio 直接由码值比得到 */
    u16 c8 = bsp_adc_read(ACH_NTC);
    float ratio = (c8 > 0 && c8 < 4095) ? ((float)c8 / 4095.0f) : 0.5f;
    float rt = NTC_RTOP * ratio / (1.0f - ratio);
    float tk = 1.0f / (1.0f/298.15f + my_logf(rt / NTC_R25) / NTC_B);
    g_meas.temp_c = tk - 273.15f;

    g_meas.inok  = in_inok();
    g_meas.outen = in_outen_fb();
    g_meas.flt   = in_flt_fb();

    int soc = (int)(g_meas.vbus / PACK_V_CV * 100.0f + 0.5f);
    if(soc < 0) soc = 0;
    if(soc > 100) soc = 100;
    g_meas.soc_pct = soc;
}

/* ---------- 冗余软件保护（叠加在硬件之上） ---------- */
void app_control(void)
{
    float mx = fmax4(g_meas.cell);

    /* 过压/单体超限：停止充电（硬件已有 CV/OVP，这里再兜一层） */
    int ov = (mx > CELL_V_ABS - 0.03f) ||
             (g_meas.vbus > PACK_V_ABS - 0.05f) ||
             (g_meas.vin  > VIN_OV + 0.2f);
    g_chg_off = ov ? 1 : 0;
    out_chg_off(g_chg_off);

    /* 7V 软件截止：母线过低时关升压，保护超容不过放，带回差 */
    if(g_meas.vbus < VBUS_CUTOFF)            g_bst_off = 1;
    else if(g_meas.vbus > VBUS_CUTOFF + 0.3f) g_bst_off = 0;
    out_bst_off(g_bst_off);
}

/* ---------- LED ---------- */
void app_leds(u32 now_ms)
{
    led_flt(g_meas.flt ? 1 : 0);
    if(g_meas.inok) led_run(1);                 /* 输入正常：常亮 */
    else            led_run((now_ms/500) & 1);  /* 掉电：1Hz 闪 */
}

/* ---------- 按键（SW2） ---------- */
void app_key_scan(u32 now_ms)
{
    int k = in_key();
    if(k && !g_key_prev){ g_key_t0 = now_ms; g_key_long = 0; }
    if(k && !g_key_long && (now_ms - g_key_t0) > 1500){
        g_key_long = 1;
        g_ui_page ^= 1;                         /* 长按：切换 OLED 页面 */
        printf("[KEY] long -> page %d\r\n", g_ui_page);
    }
    if(!k && g_key_prev){
        if(!g_key_long && (now_ms - g_key_t0) > 30){
            clear_fault();                      /* 短按：清故障锁存 */
            printf("[KEY] short -> clear fault\r\n");
        }
    }
    g_key_prev = k;
}

/* ---------- UART 调试台 ---------- */
static char g_line[32];
static int  g_ln = 0;

static void console_cmd(const char *c)
{
    switch(c[0]){
    case 'h':
        printf("cmds: r=report c=clear p=page s=raw h=help\r\n");
        break;
    case 'r':
        app_report();
        break;
    case 'c':
        clear_fault();
        printf("fault cleared\r\n");
        break;
    case 'p':
        g_ui_page ^= 1;
        printf("page %d\r\n", g_ui_page);
        break;
    case 's': {
        printf("raw:");
        for(int i=0;i<ACH_COUNT;i++) printf(" %d", bsp_adc_read(i));
        printf("\r\n");
        break;
    }
    case 0:
        break;
    default:
        printf("?\r\n");
    }
}

void app_console(void)
{
    int ch;
    while((ch = bsp_uart_getc()) >= 0){
        if(ch == '\r' || ch == '\n'){
            g_line[g_ln] = 0;
            if(g_ln) console_cmd(g_line);
            g_ln = 0;
        } else if(ch == 8 || ch == 127){
            if(g_ln) g_ln--;
        } else if(g_ln < (int)sizeof(g_line)-1){
            g_line[g_ln++] = (char)ch;
        }
    }
}

/* ---------- 上报 ---------- */
void app_report(void)
{
    int vin = (int)(g_meas.vin*1000), vout=(int)(g_meas.vout*1000), vbus=(int)(g_meas.vbus*1000);
    int c0=(int)(g_meas.cell[0]*1000),c1=(int)(g_meas.cell[1]*1000),c2=(int)(g_meas.cell[2]*1000),c3=(int)(g_meas.cell[3]*1000);
    int isup=(int)(g_meas.isup*1000), iout=(int)(g_meas.iout*1000), t=(int)(g_meas.temp_c*10);
    printf("VIN %dmV VOUT %dmV VBUS %dmV | C %d %d %d %d mV | IUP %dmA IOUT %dmA | T %d.%dC | INK%d OUT%d FLT%d SOC%d%% CHGoff%d BSToff%d\r\n",
        vin,vout,vbus, c0,c1,c2,c3, isup,iout, t/10,(t%10+10)%10,
        g_meas.inok,g_meas.outen,g_meas.flt,g_meas.soc_pct, g_chg_off,g_bst_off);
}

/* ---------- OLED 界面 ---------- */
void app_oled_ui(void)
{
    if(!g_meas.oled_ok) return;

    char a[12],b[12],c[12],d[12];

    if(g_ui_page == 0){
        f2s(a,sizeof a,g_meas.vin);  f2s(b,sizeof b,g_meas.vout);
        f2s(c,sizeof c,g_meas.vbus);
        oled_puts(0,0,"SUPERCAP UPS");
        oled_printf(1,0,"VIN %sV",a);
        oled_printf(1,66,"OUT %sV",b);
        oled_printf(2,0,"BUS %sV  %d%%",c,g_meas.soc_pct);
        f2s(a,sizeof a,g_meas.cell[0]); f2s(b,sizeof b,g_meas.cell[1]);
        f2s(c,sizeof c,g_meas.cell[2]); f2s(d,sizeof d,g_meas.cell[3]);
        oled_printf(3,0,"C1%s C2%s",a,b);
        oled_printf(4,0,"C3%s C4%s",c,d);
        f3s(a,sizeof a,g_meas.isup); f2s(b,sizeof b,g_meas.iout);
        oled_printf(5,0,"IUP%sA IO%sA",a,b);
    } else {
        oled_puts(0,0,"STATUS");
        oled_printf(1,0,"INOK %d  OUTEN %d", g_meas.inok, g_meas.outen);
        oled_printf(2,0,"FLT  %d  CHGoff %d", g_meas.flt, g_chg_off);
        oled_printf(3,0,"BSToff %d  SOC %d%%", g_bst_off, g_meas.soc_pct);
        f2s(a,sizeof a,g_meas.temp_c);
        oled_printf(4,0,"TEMP %sC",a);
        oled_puts(6,0,"KEY:short=clr long=pg");
        oled_puts(7,0,"UART: h help");
    }
}
