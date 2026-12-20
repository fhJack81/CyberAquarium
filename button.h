#pragma once
// ================= 功能按键模块 =================
// 轻触按键接在 PIN_BUTTON 与 GND 之间（内部上拉）。
// 单击：切换场景；双击：重新开启配网热点 120 秒；长按 5 秒：恢复出厂设置。

#include <Arduino.h>

enum BtnEvent : uint8_t {
  BTN_NONE = 0,   // 无事件
  BTN_CLICK,      // 单击
  BTN_DOUBLE,     // 双击
  BTN_LONG,       // 长按 5 秒
};

// 初始化按键引脚
void buttonInit();

// 周期调用，返回本次识别到的按键事件
BtnEvent buttonPoll(uint32_t nowMs);
