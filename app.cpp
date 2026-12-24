// ================= 应用级共享状态与操作实现 =================
#include "app.h"
#include "display.h"
#include "fish.h"
#include "fireworks.h"
#include "picture.h"
#include <WiFi.h>

AppRuntime rt;

static uint32_t s_sceneEnterMs = 0;  // 当前场景进入时间（自动轮播计时用）
static uint32_t s_lastUpdateMs = 0;  // 上次逻辑更新时刻
static uint32_t s_lastRenderMs = 0;  // 上次渲染时刻

// 图片场景显示底部短提示时的画布备份区（提示固定绘制在 y=212 起 16 行内）
static uint16_t s_toastBackup[SCREEN_W * 16];

// 图片场景按需推屏状态：静态图片只在内容 / 提示 / 偏移变化时推送一次，
// 不再每帧重复刷屏，避免 ST7789 持续写显存导致的轻微闪烁
static bool s_picNeedPush = true;      // 图片画面需要重新推送
static bool s_picToastShown = false;   // 上次推屏时是否叠加了底部提示
static uint32_t s_picToastUntil = 0;   // 上次推屏时的提示结束时刻
static int8_t s_picLastOffX = 0;       // 上次推屏时的 X 偏移
static int8_t s_picLastOffY = 0;       // 上次推屏时的 Y 偏移

#define CAROUSEL_MS 20000UL  // 自动轮播间隔 20 秒
#define FRAME_MS_ANIM 45     // 鱼缸/烟花/GIF 动画帧间隔（约 22fps）
#define FRAME_MS_STATIC 500  // 静态照片场景检查间隔（降低刷新频率，避免背景闪烁）

/**
 * 在屏幕底部显示一条短提示
 */
void showToast(const char* msg, uint32_t ms) {
  snprintf(rt.toastMsg, sizeof(rt.toastMsg), "%s", msg);
  rt.toastUntilMs = millis() + ms;
}

/**
 * 内部：切换到指定场景；persist=true 且场景确实变化时才写入 NVS
 */
static void applyScene(uint8_t scene, bool persist) {
  if (scene > 2) scene = 0;
  bool changed = (scene != settings.scene);
  settings.scene = scene;
  if (persist && changed) settingsSave();
  s_sceneEnterMs = millis();
  if (scene == 1) {
    fireworksInit();
  } else if (scene == 2) {
    pictureMarkDirty();
    s_picNeedPush = true;  // 进入或刷新图片场景后推送一次完整画面
  }
}

/**
 * 切换场景：保存设置（仅场景变化时写闪存）、重置进入时间并初始化目标场景状态
 */
void setScene(uint8_t scene) { applyScene(scene, true); }

/**
 * 自动轮播切换场景：只改内存状态，不写闪存，避免每 20 秒一次 NVS 磨损
 */
void nextSceneAuto() { applyScene((uint8_t)((settings.scene + 1) % 3), false); }

/**
 * 按 鱼缸 -> 烟花 -> 图片 -> 鱼缸 循环切换场景（用户操作，写入闪存）
 */
void nextScene() { applyScene((uint8_t)((settings.scene + 1) % 3), true); }

/**
 * 触发一次投食：撒下当前投食量的鱼食并累计喂食次数
 */
void doFeed() {
  fishFeed(settings.feedAmount);
  rt.fedCount++;
}

/**
 * 换水：水质恢复清澈
 */
void doWaterChange() {
  fishWaterChange();
  showToast("WATER CHANGED", 1500);
}

/**
 * 重置鱼群：重建鱼群并清空喂食次数
 */
void doResetFish() {
  fishReset();
  rt.fedCount = 0;
  showToast("FISH RESET", 1500);
}

/**
 * 立即产卵（转发给鱼群模块）
 */
bool doBreedNow() { return fishBreedNow(); }

/**
 * 立即发射一发烟花；如果当前不在烟花场景则先切换过去
 */
void forceLaunchFirework() {
  if (settings.scene != 1) setScene(1);
  fireworksLaunch(true);
}

/**
 * 把亮度、画面方向等输出相关设置应用到硬件
 */
void applyOutputSettings() {
  displaySetBrightness(settings.brightness);
  displaySetRotation(settings.rotation);
  s_picNeedPush = true;  // 画面方向/位置微调等输出设置变化后，图片场景需要重新推屏
}

/**
 * 恢复出厂设置：清空 NVS 里的全部设置与 WiFi 记录后重启
 */
void factoryReset() {
  showToast("FACTORY RESET", 1000);
  settingsEraseAll();
  WiFi.disconnect(true, true);
  WiFi.mode(WIFI_OFF);
  delay(200);
  ESP.restart();
}

/**
 * 绘制屏幕叠加层：仅保留底部短提示（已去掉顶部配网文字条）
 */
static void drawOverlays(uint32_t nowMs) {
  // 底部短提示
  if (rt.toastMsg[0] != '\0' && (int32_t)(rt.toastUntilMs - nowMs) > 0) {
    int w = textWidth(rt.toastMsg, 1);
    int bx = (SCREEN_W - w) / 2 - 8;
    gfxBlendRect(bx, 212, w + 16, 16, RGB565(0, 0, 0), 190);
    drawTextCentered(SCREEN_W / 2, 217, rt.toastMsg, 1, RGB565(0, 240, 255));
  }
}

/**
 * 初始化应用运行期状态与场景
 */
void appInit() {
  memset(&rt, 0, sizeof(rt));
  rt.fedCount = 0;
  rt.sensorOk = false;
  fishInit();
  fireworksInit();
  pictureInit();
  s_sceneEnterMs = millis();
  s_lastUpdateMs = millis();
  s_lastRenderMs = 0;
  applyOutputSettings();
}

/**
 * 主循环逻辑更新：自动轮播 + 当前场景模拟
 */
void appUpdate(uint32_t nowMs) {
  // 自动轮播：开启时每 20 秒切换一次场景（不写闪存，减少 NVS 磨损）
  if (settings.autoCarousel && (nowMs - s_sceneEnterMs) >= CAROUSEL_MS) {
    nextSceneAuto();
  }

  float dt = (float)(nowMs - s_lastUpdateMs) / 1000.0f;
  s_lastUpdateMs = nowMs;
  if (dt < 0.0f) dt = 0.0f;
  if (dt > 0.1f) dt = 0.1f;

  switch (settings.scene) {
    case 0: fishUpdate(dt); break;
    case 1: fireworksUpdate(dt); break;
    case 2: break;  // 图片场景为静态展示，无需逻辑更新
    default: break;
  }
}

/**
 * 主循环渲染：按场景帧率绘制当前场景 + 叠加层，并推送到屏幕
 */
void appRender(uint32_t nowMs) {
  // 静态照片与 GIF 分开处理：静态照片降低刷新频率，GIF 仍按动画帧率播放
  uint32_t frameMs = FRAME_MS_ANIM;
  if (settings.scene == 2 && !pictureIsAnimated()) frameMs = FRAME_MS_STATIC;
  if (nowMs - s_lastRenderMs < frameMs) return;
  s_lastRenderMs = nowMs;

  switch (settings.scene) {
    case 0: fishRender(nowMs); break;
    case 1: fireworksRender(nowMs); break;
    case 2:
      // 每次调用前清零动画自行推屏标记，由 pictureRender 决定是否置 1
      pictureAnimAutoPresent = 0;
      pictureRender(nowMs);
      break;
    default: break;
  }

  if (settings.scene == 2) {
    bool hasToast = (rt.toastMsg[0] != '\0' && (int32_t)(rt.toastUntilMs - nowMs) > 0);

    // 动画帧：pictureRender 已把当前帧推到屏幕，这里只负责叠加底部短提示
    if (pictureAnimAutoPresent) {
      s_picNeedPush = false;
      s_picLastOffX = settings.offsetX;
      s_picLastOffY = settings.offsetY;
      s_picToastShown = hasToast;
      s_picToastUntil = hasToast ? rt.toastUntilMs : 0;
      if (hasToast) {
        memcpy(s_toastBackup, fb + 212 * SCREEN_W, sizeof(s_toastBackup));
        drawOverlays(nowMs);
        displayPresent(settings.offsetX, settings.offsetY);
        memcpy(fb + 212 * SCREEN_W, s_toastBackup, sizeof(s_toastBackup));
      }
      return;
    }

    // 静态画面（或动画帧未到切换时间）：仅在画面需要更新、提示出现/消失或偏移变化时推屏一次，
    // 其余时间不重复刷屏（避免持续写 ST7789 显存带来的轻微闪烁）
    bool offsetChanged = (settings.offsetX != s_picLastOffX || settings.offsetY != s_picLastOffY);
    bool toastChanged = (hasToast != s_picToastShown) ||
                        (hasToast && rt.toastUntilMs != s_picToastUntil);
    if (!s_picNeedPush && !offsetChanged && !toastChanged) return;

    s_picNeedPush = false;
    s_picLastOffX = settings.offsetX;
    s_picLastOffY = settings.offsetY;
    s_picToastShown = hasToast;
    s_picToastUntil = hasToast ? rt.toastUntilMs : 0;

    // 有底部短提示时先备份该区域，叠加绘制并推屏后恢复，避免提示残留
    if (hasToast) {
      memcpy(s_toastBackup, fb + 212 * SCREEN_W, sizeof(s_toastBackup));
      drawOverlays(nowMs);
      displayPresent(settings.offsetX, settings.offsetY);
      memcpy(fb + 212 * SCREEN_W, s_toastBackup, sizeof(s_toastBackup));
    } else {
      displayPresent(settings.offsetX, settings.offsetY);
    }
    return;
  }

  drawOverlays(nowMs);
  displayPresent(settings.offsetX, settings.offsetY);
}
