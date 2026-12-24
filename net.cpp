// ================= 网络与网页控制台模块实现 =================
#include "net.h"
#include "app.h"
#include "fish.h"
#include "fireworks.h"
#include "picture.h"
#include "settings.h"
#include "web_ui.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ArduinoJson.h>

// 本工程使用 ArduinoJson 7.x 语法（JsonDocument / to<JsonObject>() / add<JsonObject>()），
// 如果安装的是 6.x 会在编译期直接给出明确提示，而不是一堆难懂的模板报错。
#if !defined(ARDUINOJSON_VERSION_MAJOR) || ARDUINOJSON_VERSION_MAJOR < 7
#error "本工程需要 ArduinoJson 7.x，请在 Arduino 库管理器安装/升级 ArduinoJson 到 7.x"
#endif

#define FW_VERSION "1.0.0"
#define AP_WINDOW_MS (120UL * 1000UL)  // 配网热点时长 120 秒
#define STA_TIMEOUT_MS (12UL * 1000UL) // 连接路由器超时 12 秒
#define STA_RETRY_MS (30UL * 1000UL)   // 连接失败后的重试间隔

static WebServer s_server(80);
static DNSServer s_dns;

static bool s_serverStarted = false;
static bool s_apOn = false;            // 热点是否正在广播
static uint32_t s_apDeadlineMs = 0;    // 热点关闭时间点
static String s_wifiSsid, s_wifiPass;  // 已保存的路由器 WiFi
static bool s_haveCreds = false;
static bool s_staConnecting = false;   // 正在尝试连接路由器
static uint32_t s_staAttemptStartMs = 0;
static uint32_t s_staRetryAtMs = 0;
static bool s_firstStaFail = true;     // 首次失败时自动打开配网热点

// 前向声明
static void startApWindow();
static void startStaConnect();
static void ensureServer();

/**
 * 把当前设置与运行状态序列化为 JSON 字符串
 */
static String buildStateJson() {
  JsonDocument doc;

  // ---- settings ----
  JsonObject s = doc["settings"].to<JsonObject>();
  s["scene"] = settings.scene;
  s["autoCarousel"] = settings.autoCarousel;
  s["feedAmount"] = settings.feedAmount;
  s["tapSensitivity"] = settings.tapSensitivity;
  s["growthSpeed"] = settings.growthSpeed;
  s["maxSize"] = settings.maxSize;
  s["waterMonitor"] = settings.waterMonitor;
  s["autoCull"] = settings.autoCull;
  s["predationProb"] = settings.predationProb;
  s["fishCount"] = settings.fishCount;
  s["fishLimit"] = settings.fishLimit;
  s["speciesMask"] = settings.speciesMask;
  s["autoBreed"] = settings.autoBreed;
  s["hatchTime"] = settings.hatchTime;
  s["brightness"] = settings.brightness;
  s["rotation"] = settings.rotation;
  s["offsetX"] = settings.offsetX;
  s["offsetY"] = settings.offsetY;
  s["swimSpeed"] = settings.swimSpeed;
  s["fireworkStyle"] = settings.fireworkStyle;
  s["fireworkFreq"] = settings.fireworkFreq;
  s["tiltAxis"] = settings.tiltAxis;
  s["tiltInvert"] = settings.tiltInvert;

  // ---- status ----
  JsonObject st = doc["status"].to<JsonObject>();
  st["fishCount"] = fishCount();
  st["maxFish"] = settings.fishLimit;
  st["maxBodyPx"] = fishMaxBodyPx();
  st["waterQuality"] = fishWaterQuality();
  st["fedCount"] = rt.fedCount;
  st["eggCount"] = fishEggCount();
  st["eggRemainSec"] = fishEggNextRemainSec();
  st["matureCount"] = fishMatureCount();
  st["sensorOk"] = rt.sensorOk;
  st["apActive"] = rt.apActive;
  st["apSsid"] = rt.apSsid;
  st["apRemainSec"] = rt.apRemainSec;
  st["apIp"] = s_apOn ? WiFi.softAPIP().toString() : String("192.168.4.1");
  st["staConnected"] = rt.staConnected;
  st["staSsid"] = rt.staSsid;
  st["staIp"] = rt.staIp;
  st["heap"] = ESP.getFreeHeap();
  st["fw"] = FW_VERSION;
  // 图片/动画元数据与数据分区容量（网页端上传 GIF 前据此估算体积）
  PictureMeta pmeta = pictureGetMeta();
  st["hasImage"] = pmeta.valid;
  st["picAnimated"] = pmeta.animated;
  st["picFrames"] = pmeta.frames;
  st["picDurationMs"] = pmeta.durationMs;
  st["picBytes"] = pmeta.totalBytes;
  st["partitionSize"] = picturePartitionSize();

  // ---- fish 盘点 ----
  FishBrief briefs[MAX_FISH];
  uint8_t n = fishGetBriefs(briefs, MAX_FISH);
  JsonArray fa = doc["fish"].to<JsonArray>();
  for (uint8_t i = 0; i < n; i++) {
    JsonObject f = fa.add<JsonObject>();
    f["id"] = briefs[i].id;
    f["species"] = briefs[i].species;
    f["stage"] = briefs[i].stage;
    f["len"] = briefs[i].lenPx;
    f["fullness"] = briefs[i].fullness;
    f["state"] = briefs[i].state;
  }

  String out;
  out.reserve(1024 + n * 64);
  serializeJson(doc, out);
  return out;
}

// ================= HTTP 处理函数 =================

/**
 * GET / ：返回内嵌的控制台页面
 */
static void handleRoot() {
  s_server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

/**
 * GET /api/state ：返回设置 + 运行状态 + 鱼群盘点
 */
static void handleGetState() {
  String out = buildStateJson();
  s_server.send(200, "application/json; charset=utf-8", out);
}

/**
 * POST /api/settings ：局部更新设置并保存
 */
static void handlePostSettings() {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, s_server.arg("plain"));
  if (err) {
    s_server.send(400, "application/json; charset=utf-8", "{\"ok\":false,\"msg\":\"bad json\"}");
    return;
  }
  JsonObject o = doc.as<JsonObject>();
  uint8_t oldFishCount = settings.fishCount;
  uint8_t oldFishLimit = settings.fishLimit;

  // 逐项读取存在的字段
  if (o["scene"].is<int>()) {
    uint8_t sc = (uint8_t)o["scene"].as<int>();
    if (sc > 2) sc = 0;
    if (sc != settings.scene) {
      setScene(sc);
    }
  }
  if (o["autoCarousel"].is<bool>()) settings.autoCarousel = o["autoCarousel"].as<bool>();
  if (o["feedAmount"].is<int>()) settings.feedAmount = (uint8_t)o["feedAmount"].as<int>();
  if (o["tapSensitivity"].is<int>()) settings.tapSensitivity = (uint8_t)o["tapSensitivity"].as<int>();
  if (o["growthSpeed"].is<int>()) settings.growthSpeed = (uint8_t)o["growthSpeed"].as<int>();
  if (o["maxSize"].is<int>()) settings.maxSize = (uint8_t)o["maxSize"].as<int>();
  if (o["waterMonitor"].is<bool>()) settings.waterMonitor = o["waterMonitor"].as<bool>();
  if (o["autoCull"].is<bool>()) settings.autoCull = o["autoCull"].as<bool>();
  if (o["predationProb"].is<int>()) settings.predationProb = (uint8_t)o["predationProb"].as<int>();
  if (o["fishCount"].is<int>()) settings.fishCount = (uint8_t)o["fishCount"].as<int>();
  if (o["fishLimit"].is<int>()) settings.fishLimit = (uint8_t)o["fishLimit"].as<int>();
  if (o["speciesMask"].is<int>()) settings.speciesMask = (uint8_t)o["speciesMask"].as<int>();
  if (o["autoBreed"].is<bool>()) settings.autoBreed = o["autoBreed"].as<bool>();
  if (o["hatchTime"].is<int>()) settings.hatchTime = (uint16_t)o["hatchTime"].as<int>();
  if (o["brightness"].is<int>()) settings.brightness = (uint8_t)o["brightness"].as<int>();
  if (o["rotation"].is<int>()) settings.rotation = (uint16_t)o["rotation"].as<int>();
  if (o["offsetX"].is<int>()) settings.offsetX = (int8_t)o["offsetX"].as<int>();
  if (o["offsetY"].is<int>()) settings.offsetY = (int8_t)o["offsetY"].as<int>();
  if (o["swimSpeed"].is<int>()) settings.swimSpeed = (uint8_t)o["swimSpeed"].as<int>();
  if (o["fireworkStyle"].is<int>()) settings.fireworkStyle = (uint8_t)o["fireworkStyle"].as<int>();
  if (o["fireworkFreq"].is<int>()) settings.fireworkFreq = (uint8_t)o["fireworkFreq"].as<int>();
  if (o["tiltAxis"].is<int>()) settings.tiltAxis = (uint8_t)o["tiltAxis"].as<int>();
  if (o["tiltInvert"].is<bool>()) settings.tiltInvert = o["tiltInvert"].as<bool>();

  settingsClamp();
  settingsSave();
  applyOutputSettings();

  // 鱼群总数上限调小时立即移除超出上限的鱼/鱼卵
  if (settings.fishLimit != oldFishLimit) {
    fishTrimToLimit();
  }
  // 鱼的数量变化时立即增减鱼群
  if (settings.fishCount != oldFishCount) {
    fishAdjustCount(settings.fishCount);
  }

  s_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
}

/**
 * POST /api/action ：执行玩法动作
 */
static void handlePostAction() {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, s_server.arg("plain"));
  if (err) {
    s_server.send(400, "application/json; charset=utf-8", "{\"ok\":false,\"msg\":\"bad json\"}");
    return;
  }
  String act = doc["action"] | "";

  if (act == "feed") {
    doFeed();
    s_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
  } else if (act == "water") {
    doWaterChange();
    s_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
  } else if (act == "resetFish") {
    doResetFish();
    s_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
  } else if (act == "breedNow") {
    bool ok = doBreedNow();
    s_server.send(200, "application/json; charset=utf-8",
                  ok ? "{\"ok\":true,\"msg\":\"已产下鱼卵\"}"
                     : "{\"ok\":false,\"msg\":\"暂不能产卵：需要成年鱼且鱼群未满\"}");
  } else if (act == "launchFirework") {
    forceLaunchFirework();
    s_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
  } else if (act == "nextScene") {
    nextScene();
    s_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
  } else if (act == "setScene") {
    setScene((uint8_t)(doc["value"] | 0));
    s_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
  } else if (act == "deleteImage") {
    pictureDelete();
    if (settings.scene == 2) setScene(0);
    s_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
  } else if (act == "factoryReset") {
    s_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
    delay(150);
    factoryReset();
  } else {
    s_server.send(400, "application/json; charset=utf-8", "{\"ok\":false,\"msg\":\"unknown action\"}");
  }
}

/**
 * POST /api/wifi ：保存路由器 WiFi 并开始连接
 */
static void handlePostWifi() {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, s_server.arg("plain"));
  if (err) {
    s_server.send(400, "application/json; charset=utf-8", "{\"ok\":false}");
    return;
  }
  String ssid = doc["ssid"] | "";
  String pass = doc["pass"] | "";
  ssid.trim();
  if (ssid.length() == 0 || ssid.length() > 32 || pass.length() > 64) {
    s_server.send(400, "application/json; charset=utf-8", "{\"ok\":false,\"msg\":\"WiFi 名称或密码不正确\"}");
    return;
  }
  s_wifiSsid = ssid;
  s_wifiPass = pass;
  s_haveCreds = true;
  settingsSaveWifi(s_wifiSsid, s_wifiPass);
  s_firstStaFail = false;

  // 如果上一次连接还在尝试，先中断再重新开始
  if (s_staConnecting) {
    WiFi.disconnect(false, false);
    s_staConnecting = false;
  }
  startStaConnect();
  s_server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
}

// 本次图片上传是否成功（由分块回调与结束处理共用）
static bool s_imgUploadOk = false;

/**
 * POST /api/image 的最终处理：上传成功则标记重绘并切到图片场景
 */
static void handlePostImage() {
  bool ok = s_imgUploadOk;
  s_imgUploadOk = false;
  if (ok) {
    setScene(2);
    PictureMeta pmeta = pictureGetMeta();
    char buf[160];
    if (pmeta.animated) {
      snprintf(buf, sizeof(buf),
               "{\"ok\":true,\"animated\":true,\"frames\":%u,\"durationMs\":%lu}",
               (unsigned)pmeta.frames, (unsigned long)pmeta.durationMs);
    } else {
      snprintf(buf, sizeof(buf), "{\"ok\":true,\"animated\":false,\"frames\":1,\"durationMs\":0}");
    }
    s_server.send(200, "application/json; charset=utf-8", buf);
  } else {
    s_server.send(400, "application/json; charset=utf-8",
                  "{\"ok\":false,\"msg\":\"图片数据无效或超出存储容量\"}");
  }
}

/**
 * POST /api/image 的分块上传回调：边收边写入 flash，避免整图占用内存。
 * URL 参数 size 为本次上传的预期总字节数（静态图/动画均由网页端计算好）。
 */
static void handleImageUpload() {
  HTTPUpload& up = s_server.upload();
  if (up.status == UPLOAD_FILE_START) {
    uint32_t totalBytes = (uint32_t)s_server.arg("size").toInt();
    if (totalBytes == 0) totalBytes = (uint32_t)PIC_HDR_SIZE + PIC_STATIC_BYTES;
    s_imgUploadOk = pictureUploadBegin(totalBytes);
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (s_imgUploadOk) pictureUploadWrite(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END) {
    if (s_imgUploadOk) s_imgUploadOk = pictureUploadEnd();
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    pictureUploadAbort();
    s_imgUploadOk = false;
  }
}

/**
 * 未匹配路径：配网热点模式下重定向到控制台首页（实现 captive portal）
 */
static void handleNotFound() {
  if (s_apOn) {
    s_server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    s_server.send(302, "text/plain", "");
  } else {
    s_server.send(404, "text/plain", "not found");
  }
}

/**
 * 注册路由并启动 WebServer（路由只注册一次）
 */
static bool s_routesBound = false;
static void ensureServer() {
  if (!s_routesBound) {
    s_server.on("/", HTTP_GET, handleRoot);
    s_server.on("/api/state", HTTP_GET, handleGetState);
    s_server.on("/api/settings", HTTP_POST, handlePostSettings);
    s_server.on("/api/action", HTTP_POST, handlePostAction);
    s_server.on("/api/image", HTTP_POST, handlePostImage, handleImageUpload);
    s_server.on("/api/wifi", HTTP_POST, handlePostWifi);
    s_server.onNotFound(handleNotFound);
    s_routesBound = true;
  }
  if (!s_serverStarted) {
    s_server.begin();
    s_serverStarted = true;
  }
}

/**
 * 重启 WebServer 监听（网络模式切换后调用，避免端口残留异常）
 * WebServer::begin() 内部会先 close()，这里不再手动 stop()，避免重复关闭活动连接
 */
static void restartServer() {
  s_serverStarted = false;
  ensureServer();
}

/**
 * 降低 WiFi 发射功率：减小射频瞬时电流尖峰与长时间运行发热，降低弱供电下欠压重启概率
 */
static void applyWifiTxPower() {
  WiFi.setTxPower(WIFI_POWER_11dBm);
}

/**
 * 开始连接路由器 WiFi
 */
static void startStaConnect() {
  if (s_wifiSsid.length() == 0) return;
  if (s_apOn) {
    WiFi.mode(WIFI_AP_STA);
  } else {
    WiFi.mode(WIFI_STA);
  }
  applyWifiTxPower();
  WiFi.begin(s_wifiSsid.c_str(), s_wifiPass.c_str());
  s_staConnecting = true;
  s_staAttemptStartMs = millis();
  snprintf(rt.staSsid, sizeof(rt.staSsid), "%s", s_wifiSsid.c_str());
}

/**
 * 路由器连接成功后的处理
 */
static void onStaConnected() {
  s_staConnecting = false;
  rt.staConnected = true;
  snprintf(rt.staSsid, sizeof(rt.staSsid), "%s", s_wifiSsid.c_str());
  snprintf(rt.staIp, sizeof(rt.staIp), "%s", WiFi.localIP().toString().c_str());
  if (!s_apOn) restartServer();
  showToast("WIFI CONNECTED", 1800);
}

/**
 * 开启配网热点窗口（默认 120 秒，重复调用会重新计时）
 */
static void startApWindow() {
  // 热点名称：CyberAquarium-XXXX（取 MAC 地址末 4 位十六进制，避免重名）
  uint64_t mac = ESP.getEfuseMac();
  snprintf(rt.apSsid, sizeof(rt.apSsid), "CyberAquarium-%04X", (unsigned)(mac & 0xFFFF));

  if (!s_apOn) {
    if (rt.staConnected || s_staConnecting) WiFi.mode(WIFI_AP_STA);
    else WiFi.mode(WIFI_AP);
    applyWifiTxPower();
    WiFi.softAP(rt.apSsid, nullptr, 1, 0, 4);  // 开放热点，最多 4 台设备
    delay(80);
    IPAddress ip = WiFi.softAPIP();
    s_dns.start(53, "*", ip);  // DNS 劫持：手机连接热点后自动弹出控制台
    s_apOn = true;
    // 网络模式切换后重建监听端口，避免热点关闭再重新开启后网页打不开
    restartServer();
  }
  s_apDeadlineMs = millis() + AP_WINDOW_MS;
  rt.apActive = true;
  rt.apRemainSec = AP_WINDOW_MS / 1000;
  showToast("AP HOTSPOT 120S", 2000);
}

/**
 * 重新开启配网热点 120 秒（双击功能键）
 */
void netStartApHotspot() { startApWindow(); }

/**
 * 初始化网络
 */
void netInit() {
  rt.apActive = false;
  rt.staConnected = false;
  rt.staSsid[0] = '\0';
  rt.staIp[0] = '\0';
  rt.apSsid[0] = '\0';
  rt.apRemainSec = 0;

  // 路由在 ensureServer() 中统一注册，网络就绪后由它启动 WebServer

  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setHostname("cyber-aquarium");

  s_haveCreds = settingsLoadWifi(s_wifiSsid, s_wifiPass);
  memset(rt.staSsid, 0, sizeof(rt.staSsid));
  if (s_haveCreds && s_wifiSsid.length() > 0) {
    // 有配网信息：先尝试连接路由器
    startStaConnect();
  } else {
    // 首次使用：直接开启 120 秒配网热点
    startApWindow();
  }
}

/**
 * 周期处理网络状态机与网页请求
 */
void netLoop(uint32_t nowMs) {
  // ---- 1. 路由器连接状态检查 ----
  // 后台自动重连成功时（未处于主动连接流程）也要及时同步状态
  if (!rt.staConnected && !s_staConnecting && s_haveCreds &&
      WiFi.status() == WL_CONNECTED) {
    onStaConnected();
  }
  if (s_staConnecting) {
    if (WiFi.status() == WL_CONNECTED) {
      onStaConnected();
    } else if (nowMs - s_staAttemptStartMs > STA_TIMEOUT_MS) {
      // 连接超时
      s_staConnecting = false;
      WiFi.disconnect(false, false);
      if (s_apOn) {
        // 保持热点，稍后后台重试
        WiFi.mode(WIFI_AP_STA);
        s_staRetryAtMs = nowMs + STA_RETRY_MS;
      } else {
        WiFi.mode(WIFI_OFF);
        s_staRetryAtMs = nowMs + STA_RETRY_MS;
        if (s_firstStaFail) {
          // 首次连不上：自动打开配网热点，方便重新配置
          s_firstStaFail = false;
          startApWindow();
        }
      }
      rt.staConnected = false;
    }
  } else if (rt.staConnected) {
    // 运行中掉线：标记断开并稍后重连
    if (WiFi.status() != WL_CONNECTED) {
      rt.staConnected = false;
      rt.staIp[0] = '\0';
      WiFi.disconnect(false, false);
      s_staRetryAtMs = nowMs + 3000;
    }
  } else if (s_haveCreds && s_wifiSsid.length() > 0 && !s_apOn && nowMs >= s_staRetryAtMs) {
    startStaConnect();
  }

  // ---- 2. 配网热点倒计时 ----
  if (s_apOn) {
    // 有设备连着热点时自动续期，避免配网中途热点关闭
    if (WiFi.softAPgetStationNum() > 0) {
      s_apDeadlineMs = nowMs + AP_WINDOW_MS;
    }
    int32_t remain = (int32_t)(s_apDeadlineMs - nowMs);
    if (remain <= 0) {
      // 热点窗口结束：关闭热点与 DNS
      s_dns.stop();
      WiFi.softAPdisconnect(true);
      s_apOn = false;
      rt.apActive = false;
      rt.apRemainSec = 0;
      if (rt.staConnected) {
        WiFi.mode(WIFI_STA);
        restartServer();
      } else {
        WiFi.mode(WIFI_OFF);
        if (s_haveCreds && s_wifiSsid.length() > 0) s_staRetryAtMs = nowMs + 5000;
      }
      showToast("AP HOTSPOT OFF", 1500);
    } else {
      rt.apRemainSec = (uint32_t)(remain / 1000);
    }
    s_dns.processNextRequest();
  }

  // ---- 3. 处理网页请求 ----
  if (s_serverStarted) s_server.handleClient();
}
