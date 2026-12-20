#pragma once
// ================= 显示与画布模块 =================
// 240x240 全屏离屏画布（16 位色，约占 115KB RAM），所有场景先画到画布，
// 再由 displayPresent() 一次性推送到 ST7789 屏幕，避免闪烁。
// 屏幕驱动为工程内置的精简 ST7789 SPI 驱动（Arduino SPI + GPIO），不依赖 TFT_eSPI。
// 画布像素在内存中按大端字节序存放（可直接按字节写入 ST7789），
// 外部统一使用正常 RGB565 颜色，调用下面的图元函数即可，函数内部处理字节序。

#include <Arduino.h>
#include "pin_config.h"

#define SCREEN_W 240
#define SCREEN_H 240

// 由 8 位 RGB 组合成 RGB565 颜色
#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

extern uint16_t* fb;  // 画布像素缓冲（字节序已交换），索引 = y * SCREEN_W + x

// 把正常 RGB565 颜色转换为画布内部存储的字节序
#define SWAP565(c) ((uint16_t)(((c) >> 8) | ((c) << 8)))

// 画布底层写入（rawColor 必须是 SWAP565 后的颜色），供高性能绘制循环直接使用
inline void gfxRawPixel(int x, int y, uint16_t rawColor) {
  if (fb != nullptr && (unsigned)x < (unsigned)SCREEN_W && (unsigned)y < (unsigned)SCREEN_H) {
    fb[y * SCREEN_W + x] = rawColor;
  }
}

// 初始化屏幕、背光 PWM、离屏画布
void displayInit();

// 设置背光亮度百分比（10 ~ 100），通过 LEDC PWM 输出到 BL 引脚
void displaySetBrightness(uint8_t percent);

// 设置画面方向（0 / 90 / 180 / 270 度），立即生效
void displaySetRotation(uint16_t deg);

// 标记下一帧推送前需要清屏（旋转或偏移改变后调用）
void displayInvalidate();

// 把画布推送到屏幕，offsetX/offsetY 为画面位置微调（像素，可为负）
void displayPresent(int16_t offsetX, int16_t offsetY);

// ---------------- 颜色工具 ----------------
// HSV 转 RGB565（h: 0~359, s/v: 0~255）
uint16_t hsv565(uint16_t h, uint8_t s, uint8_t v);

// 颜色按比例变暗（scale: 0~255，255 为原色）
uint16_t dim565(uint16_t c, uint8_t scale);

// 两个颜色线性混合（t: 0 返回 a，255 返回 b）
uint16_t mix565(uint16_t a, uint16_t b, uint8_t t);

// ---------------- 快速图元（颜色为正常 RGB565） ----------------
void gfxClear(uint16_t c);
void gfxFillRect(int x, int y, int w, int h, uint16_t c);
void gfxBlendRect(int x, int y, int w, int h, uint16_t c, uint8_t alpha);
void gfxPixel(int x, int y, uint16_t c);
void gfxBlendPixel(int x, int y, uint16_t c, uint8_t alpha);
void gfxLine(int x0, int y0, int x1, int y1, uint16_t c);
void gfxCircle(int cx, int cy, int r, uint16_t c);
void gfxFillCircle(int cx, int cy, int r, uint16_t c);
uint16_t gfxGetPixel(int x, int y);

// ---------------- 5x7 点阵文本 ----------------
// 文本像素宽度（不含尾部间距）
int textWidth(const char* s, uint8_t scale);

// 在 (x, y) 处以左上角为基准绘制文本（小写自动转大写）
void drawText(int x, int y, const char* s, uint8_t scale, uint16_t color);

// 以 cx 为水平中心绘制文本
void drawTextCentered(int cx, int y, const char* s, uint8_t scale, uint16_t color);
