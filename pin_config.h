#pragma once
// ================= 赛博鱼缸 引脚配置 =================
// 已按教程接线图核对（ESP32-C3 SuperMini 板：USB 口朝上时
// 左排从上到下为 GPIO5/6/7/8/9/10/20/21，右排从上到下为 5V/GND/3V3/GPIO4/3/2/1/0）。
// 引脚严格按教程接线图固定，不可擅自更改（屏幕 SCLK=6、MOSI=7、CS=10、DC=3、RST=4、BL=5；
// MPU6050 SDA=8、SCL=9；按键=1；VCC 均接 3.3V，GND 接 GND）。
// 注意：若 BACKLIGHT 选择常亮方案，把屏幕 BL 接到 3.3V 即可（切勿接 5V，会损坏屏幕）。

// ---- 1.54 寸 IPS 屏幕（ST7789V2，8 针带 CS，SPI）----
#define PIN_TFT_SCLK 6    // 屏幕 SCL（亮绿线）-> 左排第 2 脚 GPIO6
#define PIN_TFT_MOSI 7    // 屏幕 SDA（深绿线）-> 左排第 3 脚 GPIO7
#define PIN_TFT_CS   10   // 屏幕 CS（淡紫线） -> 左排第 6 脚 GPIO10
#define PIN_TFT_DC   3    // 屏幕 DC（酒红线） -> 右排 GPIO3
#define PIN_TFT_RST  4    // 屏幕 RST（宝蓝线）-> 右排 GPIO4
#define PIN_TFT_BL   5    // 屏幕 BL 背光（灰线）-> 左排第 1 脚 GPIO5（PWM 调光；接 3.3V 常亮时此脚悬空）

// ---- MPU6050 姿态传感器（I2C，用于敲击 / 晃动喂鱼）----
// 严格按接线图：SDA 接 GPIO8（薄荷绿线），SCL 接 GPIO9（深藏青线）。
// 注意：GPIO8/9 是 ESP32-C3 的 strapping 引脚，MPU6050 模块自带 4.7k 上拉电阻可保证上电为高电平；
// 请勿拔掉传感器后启动或改用其他引脚，接线以教程接线图为准。
#define PIN_I2C_SDA  8    // MPU6050 SDA（薄荷绿线）-> 左排第 4 脚 GPIO8
#define PIN_I2C_SCL  9    // MPU6050 SCL（深藏青线）-> 左排第 5 脚 GPIO9

// ---- 功能按键（轻触按键，一端接 GPIO1，另一端接 GND，内部上拉）----
#define PIN_BUTTON   1    // 按键（蓝线）-> 右排 GPIO1；按键另一脚黑线接 GND

// ---- 供电（参考）----
// 屏幕 VCC、MPU6050 VCC 均接 3.3V（红线）；屏幕/MPU6050/按键的另一端接 GND（黑线）

// ---- 硬件限值 ----
#define BACKLIGHT_PWM_FREQ 20000  // 背光 PWM 频率 20kHz（避开可闻噪声）
#define BACKLIGHT_PWM_BITS 10     // 背光 PWM 分辨率 10 位
