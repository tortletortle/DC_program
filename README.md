# 超级电容 UPS 主控固件 (CH32V203C8T6)

## 定位
USB 供电的软硬件并存超级电容 UPS 主控。板载不带单片机时也可正常工作（走板载 USB 5V），单片机只做测量、保护、状态指示与 OLED/串口交互。

核心：CH32V203C8T6 (RISC-V2B, 48MHz, 64KB Flash / 20KB RAM)，不接外部晶振（内部 HSI 24MHz → PLL 48MHz）。

## 目录
```
.
├── src/                 应用层 + 板级驱动
│   ├── main.c           入口、系统初始化、跳转 APP 入口
│   ├── app.c/app.h      测量、保护、充放电状态机、OLED/串口展示
│   ├── bsp.c/bsp.h      GPIO/ADC/OPA/USART/I2C/LED/按键板级封装
│   ├── ssd1306.c/.h     OLED (SSD1306, I2C, 地址 0x78)
│   ├── system_ch32v20x.c/.x  时钟/启动 (SystemInit, 48MHz HSI)
│   ├── ch32v20x_conf.h  标准外设库配置头 (WCH 库要求)
│   └── ch32v20x_it.h    中断头 (仅 include debug.h)
├── sdk/ch32v20x/        WCH 官方 SDK (External/Peripheral/Core/Debug/Startup/Ld)
├── CMakeLists.txt       CMake 工程
├── build.py             无 CMake 环境时的手动一键构建脚本 (Windows + xpack 工具链)
└── README.md
```

## 硬件接线 / 功能对照 (按你的答复固化)

| 模块 | 引脚/网络 | 说明 |
|------|-----------|------|
| 供电 | USB 5V | 无单片机时也可正常工作；单片机从板载 5V 供电 |
| UART (调试口) | USART1: PA9(TX)/PA10(RX) | 纯调试口，115200 8N1，无业务协议 |
| J5 / I2C | I2C: PB10(SCL)/PB11(SDA) | 接 OLED (SSD1306，I2C 地址 0x78)；预留可挂其他 I2C 设备 |
| SW1 | PA0 (EXTI0) | 复位；按键功能：短按清故障（FLT） |
| SW2 | PA1 (EXTI1) | 短按清故障；长按翻 OLED 显示页 |
| LED 指示 | 板载指示灯 | 充电/放电/故障状态指示（具体闪烁规律见 bsp_led_set） |
| 测量通道 | ADC1 多路 | VIN / VOUT / VBUS / 4 芯电压 tap / 充放电电流 / NTC 温度 |
| 保护反馈 | GPIO 输入 | IN_OK / OUT_EN / FLT / CHG_OFF / BST_OFF（软件冗余保护叠加在硬件保护之上） |

> 参数（分压电阻、分流器、NTC R25/B 值、过压/欠压阈值等）未随固件一起下发，需按你的实际 PCB 原理图在 `src/app.c` / `src/bsp.c` 里自行决断并校准。

## 行为概要
- 上电 → SystemInit(48MHz) → 外设初始化 → 主循环 10ms 周期采样测量。
- 超级电容组电压/各芯电压、充放电电流、NTC 温度实时采集；SOC 按 VBUS / PACK_V_CV 估算。
- 软件冗余保护：欠压/过压/过温/过流，触发后拉 FLT，OLED 与串口打印故障码，需按 SW1/SW2 短按清除。
- 串口调试命令（UART1 115200）：`r` 报告、`c` 清故障、`p` 切页、`s` 原始ADC、`h` 帮助。
- OLED 显示：VIN/VOUT/VBUS、4 芯电压、充放电电流、温度、SOC%、充电/放电/开关状态。

## 构建

### 方案 A：一键脚本 (Windows, 无需 CMake)
安装 RISC-V 工具链（例如 xpack riscv-none-elf-gcc 15.2.0，把 `bin` 加到 PATH），在工程根目录运行：

```
python build.py
```

产物：`build/supercap_ups.elf` / `.hex` / `.bin`（ text ≈ 22KB，远小于 64KB Flash）。

### 方案 B：CMake
```
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/riscv-none-elf-gcc.cmake   # 或设置 -DCMAKE_C_COMPILER=riscv-none-elf-gcc
cmake --build build
```
（`cmake/riscv-none-elf-gcc.cmake` 需自行补充：`CMAKE_SYSTEM_NAME=Generic`, `CMAKE_C_COMPILER=riscv-none-elf-gcc`, `CMAKE_ASM_COMPILER=riscv-none-elf-gcc`, `CMAKE_OBJCOPY=riscv-none-elf-objcopy`，flags 已在 CMakeLists 里带 `-march=rv32imac_zicsr_zifencei -mabi=ilp32`。）

## 烧录
用 WCH-LinkE (或任意 RISC-V 调试器) 按 SWD 接线：
- PA13 → SWCLK, PA14 → SWDIO, GND, 以及目标板 3.3V/5V 参考电压。

烧录 `.hex`（或通过 WCH 工具烧录 `.bin` 到 Flash 0x00000000）。

## 注意
- `sdk/` 为 WCH 官方 SDK 原文件，未作修改；应用层全部在 `src/`。
- 没有示例代码可参考，所有逻辑已按芯片手册自行实现并通过本机 RISC-V GCC 编译链接通过；硬件层面的电阻分压/分流器/NTC 参数仍需你按实板测量校准后填入代码。