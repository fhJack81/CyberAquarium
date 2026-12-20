#pragma once
// ================= TFT_eSPI 屏幕配置文件（已停用，仅作参考） =================
// 说明：工程现已改用 display.cpp 内置的精简 ST7789 驱动（Arduino SPI + GPIO，约 100 行），
// 不再依赖 TFT_eSPI 库。本文件保留仅用于记录屏幕引脚与驱动参数。
// 加载机制：TFT_eSPI 2.5.x（本机 2.5.43）在 TFT_eSPI.h 中通过
//   #if __has_include(<tft_setup.h>)
// 读取工程目录下的本文件；只要编译时工程目录在头文件搜索路径中即可生效。
// 兜底：本机 Arduino/libraries/TFT_eSPI/User_Setup.h 也已同步为同一套配置，
// 即使工程目录的 tft_setup.h 未被找到，屏幕引脚与驱动仍然正确。
// 若更换了库版本或移植到 PlatformIO，请把本文件复制为库目录的 User_Setup.h，
// 或在 platformio.ini 的 build_flags 中加入 -include tft_setup.h。
// 屏幕：1.54 寸 IPS，ST7789V2 驱动，240x240，8 针带 CS，SPI 接口。
// 重要：TFT_eSPI 2.5.43 的 Processors/TFT_eSPI_ESP32_C3.h 中 SPI_PORT 原为 SPI2_HOST，
// 在 ESP32 Core 3.x（IDF 5.x）下 SPI2_HOST=1，但 C3 的 REG_SPI_BASE(i) 只认 2，
// 会导致 SPI 寄存器基址为 0、tft.init() 崩溃（Store access fault）。本机库已改为 #define SPI_PORT 2。

#define CYBER_AQUARIUM_TFT_SETUP 1
#define USER_SETUP_LOADED 1
#define ST7789_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 240

// 1.54 寸 IPS 屏通常需要开启反色，如果显示黑白颠倒可注释掉下面这行
#define TFT_INVERSION_ON
// 如果显示红蓝颠倒，取消下面这行注释
// #define TFT_RGB_ORDER TFT_BGR

#include "pin_config.h"

#define TFT_SCLK PIN_TFT_SCLK
#define TFT_MOSI PIN_TFT_MOSI
#define TFT_CS   PIN_TFT_CS
#define TFT_DC   PIN_TFT_DC
#define TFT_RST  PIN_TFT_RST
// 背光由本工程用 LEDC 独立调光，不交给 TFT_eSPI 控制

// SPI 时钟：先用 27MHz，细杜邦线/长线更稳定；确认显示正常后可尝试提到 40000000
#define SPI_FREQUENCY       27000000
#define SPI_READ_FREQUENCY  20000000
