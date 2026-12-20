#pragma once
// ================= 应用级共享状态与操作 =================
#include <Arduino.h>
#include "settings.h"

// 运行期状态（不持久化）
struct AppRuntime {
  uint32_t fedCount;        // 已喂食次数（鱼群重置时清零）
  bool sensorOk;            // MPU6050 是否在线
  bool apActive;            // 配网热点是否开启
  char apSsid[33];          // 热点名称
  uint32_t apRemainSec;     // 热点剩余秒数
  bool staConnected;        // 是否已连上路由器 WiFi
  char staSsid[33];         // 已连接 WiFi 名称
  char staIp[16];           // 设备在局域网中的 IP
  char toastMsg[28];        // 屏幕底部短提示
  uint32_t toastUntilMs;    // 提示过期时间
};

extern AppRuntime rt;

// 在屏幕底部显示一条短提示（英文/数字，最长约 26 字符）
void showToast(const char* msg, uint32_t ms = 1500);

// ---- 场景切换 ----
void setScene(uint8_t scene);  // 切换场景并保存设置（仅场景变化时写闪存）
void nextScene();              // 按 鱼缸 -> 烟花 -> 图片 -> 鱼缸 循环切换（用户操作，写闪存）
void nextSceneAuto();          // 自动轮播切换（不写闪存，避免 NVS 磨损）

// ---- 玩法动作（按键、震动、网页按钮共用）----
void doFeed();                 // 手动/震动触发投食（按当前投食量）
void doWaterChange();          // 换水
void doResetFish();            // 重置鱼群
bool doBreedNow();             // 立即产卵，返回是否成功
void forceLaunchFirework();    // 立即发射烟花（若不在烟花场景会先切过去）

// 把亮度/旋转等输出相关设置应用到硬件（设置变更后调用）
void applyOutputSettings();

// 恢复出厂设置并重启
void factoryReset();

// 主循环中的场景调度（在 .ino 里调用）
void appInit();
void appUpdate(uint32_t nowMs);
void appRender(uint32_t nowMs);
