// ================= 功能按键模块实现 =================
#include "button.h"
#include "pin_config.h"

#define BTN_DEBOUNCE_MS  25    // 消抖时间
#define BTN_DOUBLE_MS    400   // 双击最大间隔（两次抬起之间）
#define BTN_CLICK_GAP_MS 400   // 单击判定等待时间：不小于双击窗口，避免第二下被拆成两次单击
#define BTN_LONG_MS      5000  // 长按触发时间

static uint8_t s_lastRaw = 1;       // 上次原始电平
static uint32_t s_rawChangeMs = 0;  // 原始电平变化时间
static bool s_pressed = false;      // 消抖后的按下状态
static bool s_longFired = false;    // 本次按下是否已触发长按
static uint32_t s_pressMs = 0;      // 本次按下开始时间
static bool s_clickPending = false; // 是否在等待第二下以判定单击/双击
static uint32_t s_releaseMs = 0;    // 上一次抬起时间

/**
 * 初始化按键引脚（内部上拉，按下为低电平）
 */
void buttonInit() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  s_lastRaw = (uint8_t)digitalRead(PIN_BUTTON);
  s_rawChangeMs = millis();
}

/**
 * 周期调用，返回识别到的按键事件
 */
BtnEvent buttonPoll(uint32_t nowMs) {
  uint8_t raw = (uint8_t)digitalRead(PIN_BUTTON);
  if (raw != s_lastRaw) {
    s_lastRaw = raw;
    s_rawChangeMs = nowMs;
  }

  // 电平稳定超过消抖时间才更新按下状态
  if (nowMs - s_rawChangeMs >= BTN_DEBOUNCE_MS) {
    bool nowPressed = (s_lastRaw == LOW);
    if (nowPressed != s_pressed) {
      s_pressed = nowPressed;
      if (s_pressed) {
        // 按下瞬间
        s_pressMs = nowMs;
        s_longFired = false;
      } else {
        // 抬起瞬间
        if (!s_longFired) {
          if (s_clickPending && (nowMs - s_releaseMs) <= BTN_DOUBLE_MS) {
            // 与上次单击组成双击
            s_clickPending = false;
            return BTN_DOUBLE;
          }
          s_clickPending = true;
          s_releaseMs = nowMs;
        }
      }
    }
  }

  // 按住不放：满 5 秒触发长按（只触发一次）
  if (s_pressed && !s_longFired && (nowMs - s_pressMs) >= BTN_LONG_MS) {
    s_longFired = true;
    s_clickPending = false;
    return BTN_LONG;
  }

  // 抬起后等待超时仍没有第二下：判定为单击
  if (s_clickPending && !s_pressed && (nowMs - s_releaseMs) > BTN_CLICK_GAP_MS) {
    s_clickPending = false;
    return BTN_CLICK;
  }

  return BTN_NONE;
}
