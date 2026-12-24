// ================= 赛博鱼缸 主程序 =================
// 硬件：ESP32-C3 SuperMini / ProMini + 1.54 寸 ST7789V2 240x240 IPS 屏
//       + MPU6050 姿态传感器 + 轻触功能按键 + 25.4mm 分光棱镜
// 功能：鱼缸 / 烟花两种场景；敲击 / 晃动或网页手动喂鱼；鱼群生长繁殖；
//       网页控制台（配网热点 120 秒）；画面方向/位置/背光调节；设置自动保存。

#include <esp_random.h>
#include <esp_system.h>
#include "app.h"
#include "display.h"
#include "settings.h"
#include "button.h"
#include "motion.h"
#include "net.h"

/**
 * 把 ESP 复位原因转换为可读文本，便于通过串口区分断电/欠压复位与程序崩溃
 */
static const char* resetReasonText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "POWERON";
    case ESP_RST_BROWNOUT: return "BROWNOUT(欠压)";
    case ESP_RST_TASK_WDT: return "TASK_WDT";
    case ESP_RST_INT_WDT: return "INT_WDT";
    case ESP_RST_WDT: return "WDT";
    case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_SW: return "SOFTWARE";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    default: return "UNKNOWN";
  }
}

/**
 * 上电初始化：读取设置 -> 初始化屏幕与各模块
 */
void setup() {
  Serial.begin(115200);
  delay(150);
  Serial.println();
  Serial.println("=== CyberAquarium boot ===");
  Serial.printf("reset=%s minHeap=%u\n", resetReasonText(esp_reset_reason()),
                ESP.getMinFreeHeap());
  Serial.printf("chip=%s cpu=%uMHz flash=%uKB heap=%u\n", ESP.getChipModel(),
                getCpuFrequencyMhz(), ESP.getFlashChipSize() / 1024, ESP.getFreeHeap());

  randomSeed(micros() ^ esp_random());
  settingsLoad();
  Serial.println("[boot] settings loaded");

  // 初始化屏幕与离屏画布
  displayInit();
  Serial.println("[boot] display init done");

  // 启动画面
  gfxClear(RGB565(2, 8, 16));
  drawTextCentered(SCREEN_W / 2, 90, "CYBER", 3, RGB565(0, 235, 255));
  drawTextCentered(SCREEN_W / 2, 128, "AQUARIUM", 3, RGB565(244, 114, 182));
  drawTextCentered(SCREEN_W / 2, 172, "BOOTING...", 1, RGB565(120, 170, 190));
  displayPresent(0, 0);

  buttonInit();
  motionInit();
  Serial.printf("[boot] motion init done, sensor=%d\n", motionSensorOk() ? 1 : 0);
  appInit();
  Serial.println("[boot] app init done");
  netInit();
  Serial.printf("[boot] net init done, heap=%u\n", ESP.getFreeHeap());
  if (ESP.getFreeHeap() < 30000) {
    Serial.println("[boot] WARNING: free heap below 30KB");
  }
  rt.sensorOk = motionSensorOk();

  // 将 USB CDC 串口写超时设为 0：主机未及时读取串口数据时 write 立即返回，
  // 避免运行期任何日志输出阻塞主循环或推屏，导致画面卡顿
  Serial.setTxTimeoutMs(0);
}

/**
 * 主循环：按键 / 震动输入 -> 网络与网页 -> 场景更新与渲染（全部非阻塞）
 */
void loop() {
  uint32_t now = millis();

  // ---- 1. 功能键：单击切场景 / 双击开热点 / 长按 5 秒恢复出厂 ----
  BtnEvent ev = buttonPoll(now);
  if (ev == BTN_CLICK) {
    nextScene();
  } else if (ev == BTN_DOUBLE) {
    netStartApHotspot();
  } else if (ev == BTN_LONG) {
    factoryReset();
  }

  // ---- 2. MPU6050 敲击 / 晃动 -> 投食 ----
  if (motionUpdate(now) > 0) {
    doFeed();
  }
  rt.sensorOk = motionSensorOk();

  // ---- 3. 网络状态机、网页请求 ----
  netLoop(now);

  // ---- 4. 场景逻辑与渲染 ----
  appUpdate(now);
  appRender(now);

  // 让出 1ms 给 WiFi 协议栈与系统任务
  delay(1);
}
