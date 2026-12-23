// ================= 持久化设置实现 =================
#include "settings.h"
#include "fish.h"
#include <Preferences.h>

static const char* kNamespace = "aqua";
Settings settings;

/**
 * 恢复默认设置（仅写内存）
 */
void settingsDefaults() {
  settings.scene = 0;
  settings.autoCarousel = false;
  settings.feedAmount = 3;
  settings.tapSensitivity = 5;
  settings.growthSpeed = 5;
  settings.maxSize = 6;
  settings.waterMonitor = true;
  settings.autoCull = false;
  settings.predationProb = 65;
  settings.fishCount = 8;
  settings.fishLimit = 8;  // 鱼群总数上限默认 8 条（可调 6~12）
  // 默认勾选两种普通鱼，彩蛋鱼开关默认关闭
  settings.speciesMask = (1u << FISH_NEON) | (1u << FISH_ANGEL);
  settings.autoBreed = true;
  settings.hatchTime = 60;
  settings.brightness = 80;
  settings.rotation = 0;
  settings.offsetX = 0;
  settings.offsetY = 0;
  settings.swimSpeed = 5;
  settings.fireworkStyle = 0;  // 默认随机（常规 / 心形 / 笑脸之间随机）
  settings.fireworkFreq = 2;   // 烟花频率默认 2 档（约 0.7~1.9 秒一发）
  settings.tiltAxis = 0;       // 默认传感器 X 轴为现实左右方向
  settings.tiltInvert = false; // 默认不反转水面倾斜方向
}

/**
 * 把设置限制在合法范围内，防止越界值导致异常
 */
void settingsClamp() {
  if (settings.scene > 2) settings.scene = 0;
  if (settings.feedAmount < 1) settings.feedAmount = 1;
  if (settings.feedAmount > 8) settings.feedAmount = 8;
  if (settings.tapSensitivity < 1) settings.tapSensitivity = 1;
  if (settings.tapSensitivity > 10) settings.tapSensitivity = 10;
  if (settings.growthSpeed < 1) settings.growthSpeed = 1;
  if (settings.growthSpeed > 10) settings.growthSpeed = 10;
  if (settings.maxSize < 1) settings.maxSize = 1;
  if (settings.maxSize > 10) settings.maxSize = 10;
  if (settings.predationProb > 100) settings.predationProb = 100;
  if (settings.fishLimit < 6) settings.fishLimit = 6;
  if (settings.fishLimit > MAX_FISH) settings.fishLimit = MAX_FISH;
  if (settings.fishCount < 3) settings.fishCount = 3;
  if (settings.fishCount > MAX_FISH) settings.fishCount = MAX_FISH;
  if (settings.fishCount > settings.fishLimit) settings.fishCount = settings.fishLimit;
  // 鱼种开关只保留 bit0~bit2；至少保留一种普通鱼
  settings.speciesMask &= (FISH_MASK_NORMAL | FISH_MASK_BONUS);
  if ((settings.speciesMask & FISH_MASK_NORMAL) == 0) {
    settings.speciesMask |= (1u << FISH_NEON);
  }
  if (settings.hatchTime < 20) settings.hatchTime = 20;
  if (settings.hatchTime > 300) settings.hatchTime = 300;
  if (settings.brightness < 10) settings.brightness = 10;
  if (settings.brightness > 100) settings.brightness = 100;
  // 画面方向只允许四个值
  settings.rotation = (uint16_t)((settings.rotation / 90 % 4) * 90);
  if (settings.offsetX < -30) settings.offsetX = -30;
  if (settings.offsetX > 30) settings.offsetX = 30;
  if (settings.offsetY < -30) settings.offsetY = -30;
  if (settings.offsetY > 30) settings.offsetY = 30;
  if (settings.swimSpeed < 1) settings.swimSpeed = 1;
  if (settings.swimSpeed > 10) settings.swimSpeed = 10;
  // 烟花花式：0 随机 / 1 常规 / 2 心形 / 3 笑脸；非法值回落到随机
  if (settings.fireworkStyle > 3) settings.fireworkStyle = 0;
  if (settings.fireworkFreq < 1) settings.fireworkFreq = 1;
  if (settings.fireworkFreq > 4) settings.fireworkFreq = 4;
  // 水面左右轴只允许 X / Y 两种
  if (settings.tiltAxis > 1) settings.tiltAxis = 0;
}

/**
 * 从 NVS 载入设置，首次启动时写入默认设置
 */
void settingsLoad() {
  settingsDefaults();
  Preferences prefs;
  if (!prefs.begin(kNamespace, true)) {
    settingsClamp();
    return;
  }
  bool inited = prefs.getBool("init", false);
  if (!inited) {
    prefs.end();
    settingsSave();
    return;
  }
  settings.scene = prefs.getUChar("scene", settings.scene);
  settings.autoCarousel = prefs.getBool("carousel", settings.autoCarousel);
  settings.feedAmount = prefs.getUChar("feed", settings.feedAmount);
  settings.tapSensitivity = prefs.getUChar("tap", settings.tapSensitivity);
  settings.growthSpeed = prefs.getUChar("grow", settings.growthSpeed);
  settings.maxSize = prefs.getUChar("maxsz", settings.maxSize);
  settings.waterMonitor = prefs.getBool("wmon", settings.waterMonitor);
  settings.autoCull = prefs.getBool("cull", settings.autoCull);
  settings.predationProb = prefs.getUChar("pred", settings.predationProb);
  settings.fishCount = prefs.getUChar("fnum", settings.fishCount);
  settings.fishLimit = prefs.getUChar("flim", settings.fishLimit);
  // 兼容旧版位掩码：旧位2~4（三种稀有鱼各自勾选）合并为彩蛋鱼总开关 bit2
  uint8_t rawMask = prefs.getUChar("spsm", settings.speciesMask);
  bool legacyBonus = (rawMask & 0x1Cu) != 0;  // 旧 bit2/3/4
  settings.speciesMask = (uint8_t)((rawMask & FISH_MASK_NORMAL) | (legacyBonus ? FISH_MASK_BONUS : 0));
  settings.autoBreed = prefs.getBool("abreed", settings.autoBreed);
  settings.hatchTime = prefs.getUShort("hatch", settings.hatchTime);
  settings.brightness = prefs.getUChar("bl", settings.brightness);
  settings.rotation = prefs.getUShort("rot", settings.rotation);
  settings.offsetX = (int8_t)prefs.getChar("ox", (char)settings.offsetX);
  settings.offsetY = (int8_t)prefs.getChar("oy", (char)settings.offsetY);
  settings.swimSpeed = prefs.getUChar("swim", settings.swimSpeed);
  settings.fireworkStyle = prefs.getUChar("fws", settings.fireworkStyle);
  settings.fireworkFreq = prefs.getUChar("fwfr", settings.fireworkFreq);
  settings.tiltAxis = prefs.getUChar("taxis", settings.tiltAxis);
  settings.tiltInvert = prefs.getBool("tinvert", settings.tiltInvert);
  prefs.end();
  settingsClamp();
}

/**
 * 保存全部设置到 NVS
 */
void settingsSave() {
  settingsClamp();
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return;
  prefs.putBool("init", true);
  prefs.putUChar("scene", settings.scene);
  prefs.putBool("carousel", settings.autoCarousel);
  prefs.putUChar("feed", settings.feedAmount);
  prefs.putUChar("tap", settings.tapSensitivity);
  prefs.putUChar("grow", settings.growthSpeed);
  prefs.putUChar("maxsz", settings.maxSize);
  prefs.putBool("wmon", settings.waterMonitor);
  prefs.putBool("cull", settings.autoCull);
  prefs.putUChar("pred", settings.predationProb);
  prefs.putUChar("fnum", settings.fishCount);
  prefs.putUChar("flim", settings.fishLimit);
  prefs.putUChar("spsm", settings.speciesMask);
  prefs.putBool("abreed", settings.autoBreed);
  prefs.putUShort("hatch", settings.hatchTime);
  prefs.putUChar("bl", settings.brightness);
  prefs.putUShort("rot", settings.rotation);
  prefs.putChar("ox", (char)settings.offsetX);
  prefs.putChar("oy", (char)settings.offsetY);
  prefs.putUChar("swim", settings.swimSpeed);
  prefs.putUChar("fws", settings.fireworkStyle);
  prefs.putUChar("fwfr", settings.fireworkFreq);
  prefs.putUChar("taxis", settings.tiltAxis);
  prefs.putBool("tinvert", settings.tiltInvert);
  prefs.end();
}

/**
 * 读取 WiFi 配网信息，返回是否存在已保存的配置
 */
bool settingsLoadWifi(String& ssid, String& pass) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, true)) return false;
  ssid = prefs.getString("wssid", "");
  pass = prefs.getString("wpass", "");
  prefs.end();
  return ssid.length() > 0;
}

/**
 * 保存 WiFi 配网信息
 */
void settingsSaveWifi(const String& ssid, const String& pass) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return;
  prefs.putString("wssid", ssid);
  prefs.putString("wpass", pass);
  prefs.end();
}

/**
 * 清除本工程全部 NVS 数据（恢复出厂设置）
 */
void settingsEraseAll() {
  Preferences prefs;
  if (prefs.begin(kNamespace, false)) {
    prefs.clear();
    prefs.end();
  }
}
