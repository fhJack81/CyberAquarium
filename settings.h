#pragma once
// ================= 持久化设置（NVS / Preferences） =================
// 所有网页控制台可调的参数都保存在这里，修改后自动写入 NVS，断电重启不丢失。

#include <Arduino.h>

// 鱼群上限：ESP32-C3 无 PSRAM，RAM 与帧率都有限，硬性限制最多 12 条鱼
#define MAX_FISH 12

struct Settings {
  uint8_t scene;           // 当前场景：0 鱼缸 / 1 烟花 / 2 图片
  bool autoCarousel;       // 自动轮播（20 秒切换场景）
  uint8_t feedAmount;      // 每次震动投食量 1~8（颗）
  uint8_t tapSensitivity;  // 震动灵敏度 1~10（越大越灵敏）
  uint8_t growthSpeed;     // 生长速度 1~10
  uint8_t maxSize;         // 体型上限 1~10
  bool waterMonitor;       // 水质监测开关（开启后水质约 4 天耗尽）
  bool autoCull;           // 自动淘汰开关（默认关闭）
  uint8_t predationProb;   // 捕食（抢食）概率 0~100 %
  uint8_t fishCount;       // 鱼的数量（3~鱼群总数上限，默认 8）
  uint8_t fishLimit;       // 鱼群总数上限 6~MAX_FISH（含鱼卵占位，默认 8）
  uint8_t speciesMask;     // 鱼种开关：bit0 霓虹鱼 / bit1 天使鱼 / bit2 彩蛋鱼总开关
  bool autoBreed;          // 自动繁殖开关
  uint16_t hatchTime;      // 鱼卵孵化时间 20~300 秒
  uint8_t brightness;      // 背光亮度 10~100 %
  uint16_t rotation;       // 画面方向 0 / 90 / 180 / 270
  int8_t offsetX;          // 画面位置微调 X -30~30
  int8_t offsetY;          // 画面位置微调 Y -30~30
  uint8_t swimSpeed;       // 游动速度 1~10
  uint8_t fireworkStyle;   // 烟花花式：0 随机 / 1 常规 / 2 心形 / 3 笑脸
  uint8_t fireworkFreq;    // 烟花自动发射频率 1~4（越大越快，默认 2）
  uint8_t tiltAxis;        // 水面左右轴：0 传感器 X 轴 / 1 传感器 Y 轴（前后倾斜不影响水面）
  bool tiltInvert;         // 水面倾斜方向反转
};

extern Settings settings;

// 载入设置（首次上电写入默认值）
void settingsLoad();

// 保存全部设置到 NVS
void settingsSave();

// 恢复默认设置（仅内存，不自动保存）
void settingsDefaults();

// 把设置限制在合法范围内
void settingsClamp();

// 读取 / 保存 WiFi 配网信息（与设置共用 aqua 命名空间，恢复出厂时一并清除）
bool settingsLoadWifi(String& ssid, String& pass);
void settingsSaveWifi(const String& ssid, const String& pass);

// 清除本工程全部 NVS 数据（恢复出厂设置使用）
void settingsEraseAll();
