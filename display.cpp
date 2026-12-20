// ================= 显示与画布模块实现 =================
// 内置精简 ST7789 驱动：通过 Arduino SPI 发送命令与像素数据，不依赖 TFT_eSPI
#include "display.h"
#include "font5x7.h"
#include "motion.h"
#include <SPI.h>

#define LCD_SPI_FREQ 40000000UL  // SPI 时钟 40MHz（若杜邦线较长不稳定可降到 27000000UL）

// 静态画布缓冲：240x240x2 = 112.5KB，4 字节对齐以便按 32 位批量填充
static uint16_t s_fbBuf[SCREEN_W * SCREEN_H] __attribute__((aligned(4)));
uint16_t* fb = nullptr;

// 画布字节序交换：正常 RGB565 <-> 画布内部存储格式（交换后内存字节序即 ST7789 要求的大端）
static inline uint16_t toRaw(uint16_t c) { return (uint16_t)((c >> 8) | (c << 8)); }
static inline uint16_t fromRaw(uint16_t c) { return (uint16_t)((c >> 8) | (c << 8)); }

static uint8_t s_rotation = 0;

/**
 * 发送单个命令字节（CS 片选、DC 命令模式）
 */
static void lcdWriteCmd(uint8_t cmd) {
  SPI.beginTransaction(SPISettings(LCD_SPI_FREQ, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_TFT_DC, LOW);
  digitalWrite(PIN_TFT_CS, LOW);
  SPI.transfer(cmd);
  digitalWrite(PIN_TFT_CS, HIGH);
  SPI.endTransaction();
}

/**
 * 发送命令 + 若干参数字节
 */
static void lcdWriteCmdData(uint8_t cmd, const uint8_t* data, size_t len) {
  SPI.beginTransaction(SPISettings(LCD_SPI_FREQ, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_TFT_DC, LOW);
  digitalWrite(PIN_TFT_CS, LOW);
  SPI.transfer(cmd);
  if (len > 0) {
    digitalWrite(PIN_TFT_DC, HIGH);
    SPI.writeBytes((uint8_t*)data, len);
  }
  digitalWrite(PIN_TFT_CS, HIGH);
  SPI.endTransaction();
}

/**
 * 设置 ST7789 显示窗口
 */
static void lcdSetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  uint8_t caset[4] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
  uint8_t raset[4] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1};
  lcdWriteCmdData(0x2A, caset, 4);  // CASET
  lcdWriteCmdData(0x2B, raset, 4);  // RASET
}

/**
 * 根据方向编号（0~3）写入 MADCTL 寄存器
 * 在标准旋转值基础上翻转 MX 位（水平镜像），修正屏幕左右反了的问题：
 * 0:0x40  90°:0x20  180°:0x80  270°:0xE0
 */
static void lcdApplyRotation() {
  static const uint8_t kMadctl[4] = {0x40, 0x20, 0x80, 0xE0};
  uint8_t m = kMadctl[s_rotation & 0x03];
  lcdWriteCmdData(0x36, &m, 1);
}

/**
 * 硬件复位并初始化 ST7789（240x240 IPS，16 位色）
 */
static void lcdInit() {
  pinMode(PIN_TFT_CS, OUTPUT);
  digitalWrite(PIN_TFT_CS, HIGH);
  pinMode(PIN_TFT_DC, OUTPUT);
  digitalWrite(PIN_TFT_DC, HIGH);
  pinMode(PIN_TFT_RST, OUTPUT);

  SPI.begin(PIN_TFT_SCLK, -1, PIN_TFT_MOSI, -1);
  SPI.setFrequency(LCD_SPI_FREQ);

  // 硬件复位
  digitalWrite(PIN_TFT_RST, HIGH);
  delay(10);
  digitalWrite(PIN_TFT_RST, LOW);
  delay(20);
  digitalWrite(PIN_TFT_RST, HIGH);
  delay(120);

  lcdWriteCmd(0x01);  // SWRESET 软件复位
  delay(150);
  lcdWriteCmd(0x11);  // SLPOUT 退出睡眠
  delay(120);
  uint8_t colmod = 0x55;  // 16 位 RGB565
  lcdWriteCmdData(0x3A, &colmod, 1);  // COLMOD
  lcdApplyRotation();
  lcdWriteCmd(0x21);  // INVON：IPS 屏反显开启
  lcdWriteCmd(0x13);  // NORON 正常显示模式
  lcdWriteCmd(0x29);  // DISPON 开显示
  delay(20);
  lcdSetWindow(0, 0, SCREEN_W - 1, SCREEN_H - 1);
}

/**
 * 初始化屏幕、背光 PWM 与离屏画布
 * 失败时（内存不足）保持黑屏并输出日志
 */
void displayInit() {
  Serial.printf("[display] init start: SCLK=%d MOSI=%d CS=%d DC=%d RST=%d BL=%d heap=%u\n",
                PIN_TFT_SCLK, PIN_TFT_MOSI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST, PIN_TFT_BL, ESP.getFreeHeap());

  // 先初始化背光 PWM，避免上电黑屏等待
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_TFT_BL, BACKLIGHT_PWM_FREQ, BACKLIGHT_PWM_BITS);
#else
  ledcSetup(0, BACKLIGHT_PWM_FREQ, BACKLIGHT_PWM_BITS);
  ledcAttachPin(PIN_TFT_BL, 0);
#endif
  displaySetBrightness(80);

  lcdInit();
  Serial.println("[display] st7789 init done");

  fb = s_fbBuf;
  Serial.printf("[display] fb=%p heap=%u\n", fb, ESP.getFreeHeap());
}

/**
 * 设置背光亮度百分比（10 ~ 100）
 * 通过 LEDC PWM 占空比控制，若 BL 接 3.3V 常亮则本设置无效果但不影响使用
 */
void displaySetBrightness(uint8_t percent) {
  if (percent < 10) percent = 10;
  if (percent > 100) percent = 100;
  uint32_t maxDuty = (1u << BACKLIGHT_PWM_BITS) - 1;
  uint32_t duty = (uint32_t)percent * maxDuty / 100;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_TFT_BL, duty);
#else
  ledcWrite(0, duty);
#endif
}

/**
 * 设置画面方向（0 / 90 / 180 / 270 度）
 */
void displaySetRotation(uint16_t deg) {
  s_rotation = (uint8_t)((deg / 90) & 0x03);
  lcdApplyRotation();
}

/**
 * 标记下一帧推送前需要清屏（整帧推送下无需额外清屏，保留接口兼容调用）
 */
void displayInvalidate() {}

/**
 * 把画布推送到屏幕（整帧推送，offsetX/offsetY 为画面位置微调，露出边缘补黑色）
 * 优化：窗口设置、RAMWR 与整帧数据放在同一次 SPI 事务中；无偏移时一次发送 112.5KB
 */
void displayPresent(int16_t offsetX, int16_t offsetY) {
  if (fb == nullptr) return;
  static const uint8_t kBlack[64] = {0};

  uint8_t caset[4] = {0, 0, (uint8_t)((SCREEN_W - 1) >> 8), (uint8_t)(SCREEN_W - 1)};
  uint8_t raset[4] = {0, 0, (uint8_t)((SCREEN_H - 1) >> 8), (uint8_t)(SCREEN_H - 1)};

  SPI.beginTransaction(SPISettings(LCD_SPI_FREQ, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_TFT_CS, LOW);
  digitalWrite(PIN_TFT_DC, LOW);
  SPI.transfer(0x2A);  // CASET
  digitalWrite(PIN_TFT_DC, HIGH);
  SPI.writeBytes(caset, 4);
  digitalWrite(PIN_TFT_DC, LOW);
  SPI.transfer(0x2B);  // RASET
  digitalWrite(PIN_TFT_DC, HIGH);
  SPI.writeBytes(raset, 4);
  digitalWrite(PIN_TFT_DC, LOW);
  SPI.transfer(0x2C);  // RAMWR 开始写显存
  digitalWrite(PIN_TFT_DC, HIGH);

  if (offsetX == 0 && offsetY == 0) {
    // 快速路径：整帧分块写出，块间插入震动采样，避免推屏的 20 多毫秒里漏掉敲击/晃动
    const int kChunkRows = 30;
    for (int y = 0; y < SCREEN_H; y += kChunkRows) {
      int rows = SCREEN_H - y;
      if (rows > kChunkRows) rows = kChunkRows;
      SPI.writeBytes((uint8_t*)(fb + y * SCREEN_W), rows * SCREEN_W * 2);
      motionSample(millis());
    }
  } else {
    for (int sy = 0; sy < SCREEN_H; sy++) {
      if ((sy & 31) == 0) motionSample(millis());  // 分块采样，减少震动漏检
      int srcY = sy - offsetY;
      if (srcY < 0 || srcY >= SCREEN_H) {
        // 该行完全在画面外：补一整行黑色
        int remain = SCREEN_W * 2;
        while (remain > 0) {
          int chunk = remain > 64 ? 64 : remain;
          SPI.writeBytes((uint8_t*)kBlack, chunk);
          remain -= chunk;
        }
        continue;
      }
      const uint16_t* row = fb + srcY * SCREEN_W;
      if (offsetX > 0) {
        // 左侧补黑，再发送画布前 (SCREEN_W - offsetX) 列
        int remain = offsetX * 2;
        while (remain > 0) {
          int chunk = remain > 64 ? 64 : remain;
          SPI.writeBytes((uint8_t*)kBlack, chunk);
          remain -= chunk;
        }
        int n = SCREEN_W - offsetX;
        if (n > 0) SPI.writeBytes((uint8_t*)row, n * 2);
      } else if (offsetX < 0) {
        // 从画布第 (-offsetX) 列开始发送，右侧补黑
        int start = -offsetX;
        int n = SCREEN_W - start;
        if (n > 0) SPI.writeBytes((uint8_t*)(row + start), n * 2);
        int remain = start * 2;
        while (remain > 0) {
          int chunk = remain > 64 ? 64 : remain;
          SPI.writeBytes((uint8_t*)kBlack, chunk);
          remain -= chunk;
        }
      } else {
        SPI.writeBytes((uint8_t*)row, SCREEN_W * 2);
      }
    }
  }

  digitalWrite(PIN_TFT_CS, HIGH);
  SPI.endTransaction();

  // 首次推屏成功后输出一条日志，便于排查启动流程
  static bool firstPresentLogged = false;
  if (!firstPresentLogged) {
    firstPresentLogged = true;
    Serial.println("[display] first frame pushed");
  }
}

/**
 * HSV 转 RGB565
 * h: 0~359, s: 0~255, v: 0~255
 */
uint16_t hsv565(uint16_t h, uint8_t s, uint8_t v) {
  h %= 360;
  uint8_t region = (uint8_t)(h / 60);
  uint16_t rem = (uint16_t)((h - region * 60) * 255 / 60);
  uint8_t p = (uint8_t)((uint16_t)v * (255 - s) / 255);
  uint8_t q = (uint8_t)((uint16_t)v * (255 - (uint16_t)s * rem / 255) / 255);
  uint8_t t = (uint8_t)((uint16_t)v * (255 - (uint16_t)s * (255 - rem) / 255) / 255);
  uint8_t r, g, b;
  switch (region) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
  }
  return RGB565(r, g, b);
}

/**
 * 颜色按比例变暗（scale: 0~255）
 */
uint16_t dim565(uint16_t c, uint8_t scale) {
  uint16_t r = (uint16_t)(((c >> 11) & 0x1F) * scale / 255) << 11;
  uint16_t g = (uint16_t)(((c >> 5) & 0x3F) * scale / 255) << 5;
  uint16_t b = (uint16_t)((c & 0x1F) * scale / 255);
  return (uint16_t)(r | g | b);
}

/**
 * 两个颜色线性混合（t: 0 返回 a，255 返回 b）
 */
uint16_t mix565(uint16_t a, uint16_t b, uint8_t t) {
  uint16_t ar = (a >> 11) & 0x1F, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
  uint16_t br = (b >> 11) & 0x1F, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
  uint16_t r = (uint16_t)(ar + (int16_t)(br - ar) * t / 255);
  uint16_t g = (uint16_t)(ag + (int16_t)(bg - ag) * t / 255);
  uint16_t bl = (uint16_t)(ab + (int16_t)(bb - ab) * t / 255);
  return (uint16_t)((r << 11) | (g << 5) | bl);
}

/**
 * 整屏清空为指定颜色（只写内存缓冲，速度快）
 */
void gfxClear(uint16_t c) {
  if (fb == nullptr) return;
  uint16_t raw = toRaw(c);
  uint32_t* p = (uint32_t*)fb;
  uint32_t v = ((uint32_t)raw << 16) | raw;
  for (uint32_t i = 0; i < (SCREEN_W * SCREEN_H) / 2; i++) p[i] = v;
}

/**
 * 填充矩形（自动裁剪到屏幕范围）
 */
void gfxFillRect(int x, int y, int w, int h, uint16_t c) {
  if (fb == nullptr) return;
  int x0 = x < 0 ? 0 : x;
  int y0 = y < 0 ? 0 : y;
  int x1 = x + w;
  int y1 = y + h;
  if (x1 > SCREEN_W) x1 = SCREEN_W;
  if (y1 > SCREEN_H) y1 = SCREEN_H;
  if (x0 >= x1 || y0 >= y1) return;
  uint16_t raw = toRaw(c);
  uint32_t v = ((uint32_t)raw << 16) | raw;
  for (int yy = y0; yy < y1; yy++) {
    uint16_t* row16 = fb + yy * SCREEN_W;
    int xx = x0;
    // 起始列为奇数时先写一个像素，保证后续 32 位写入地址对齐（RISC-V 上更快）
    if (xx & 1) {
      row16[xx] = raw;
      xx++;
    }
    int pairs = (x1 - xx) >> 1;
    if (pairs > 0) {
      uint32_t* row32 = (uint32_t*)(row16 + xx);
      for (int i = 0; i < pairs; i++) row32[i] = v;
      xx += pairs * 2;
    }
    if (xx < x1) row16[xx] = raw;
  }
}

/**
 * 半透明填充矩形（alpha: 0~255 为不透明度）
 */
void gfxBlendRect(int x, int y, int w, int h, uint16_t c, uint8_t alpha) {
  if (fb == nullptr || alpha == 0) return;
  int x0 = x < 0 ? 0 : x;
  int y0 = y < 0 ? 0 : y;
  int x1 = x + w;
  int y1 = y + h;
  if (x1 > SCREEN_W) x1 = SCREEN_W;
  if (y1 > SCREEN_H) y1 = SCREEN_H;
  if (x0 >= x1 || y0 >= y1) return;
  for (int yy = y0; yy < y1; yy++) {
    for (int xx = x0; xx < x1; xx++) gfxBlendPixel(xx, yy, c, alpha);
  }
}

/**
 * 写单个像素
 */
void gfxPixel(int x, int y, uint16_t c) {
  if ((unsigned)x < (unsigned)SCREEN_W && (unsigned)y < (unsigned)SCREEN_H) {
    fb[y * SCREEN_W + x] = toRaw(c);
  }
}

/**
 * 半透明混合写单个像素（alpha: 0~255）
 */
void gfxBlendPixel(int x, int y, uint16_t c, uint8_t alpha) {
  if ((unsigned)x >= (unsigned)SCREEN_W || (unsigned)y >= (unsigned)SCREEN_H) return;
  int idx = y * SCREEN_W + x;
  uint16_t dst = fromRaw(fb[idx]);
  fb[idx] = toRaw(mix565(dst, c, alpha));
}

/**
 * 读取像素（返回正常 RGB565）
 */
uint16_t gfxGetPixel(int x, int y) {
  if ((unsigned)x >= (unsigned)SCREEN_W || (unsigned)y >= (unsigned)SCREEN_H) return 0;
  return fromRaw(fb[y * SCREEN_W + x]);
}

/**
 * 画直线（Bresenham 算法）
 */
void gfxLine(int x0, int y0, int x1, int y1, uint16_t c) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  while (true) {
    gfxPixel(x0, y0, c);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

/**
 * 画圆轮廓（中点圆算法）
 */
void gfxCircle(int cx, int cy, int r, uint16_t c) {
  if (r <= 0) return;
  int x = r, y = 0, err = 1 - r;
  while (x >= y) {
    gfxPixel(cx + x, cy + y, c);
    gfxPixel(cx + y, cy + x, c);
    gfxPixel(cx - y, cy + x, c);
    gfxPixel(cx - x, cy + y, c);
    gfxPixel(cx - x, cy - y, c);
    gfxPixel(cx - y, cy - x, c);
    gfxPixel(cx + y, cy - x, c);
    gfxPixel(cx + x, cy - y, c);
    y++;
    if (err < 0) err += 2 * y + 1;
    else { x--; err += 2 * (y - x) + 1; }
  }
}

/**
 * 填充实心圆（逐行扫描线）
 */
void gfxFillCircle(int cx, int cy, int r, uint16_t c) {
  if (r <= 0) return;
  int r2 = r * r;
  int x0 = cx - r, x1 = cx + r;
  if (x1 < 0 || x0 >= SCREEN_W) return;
  for (int dy = -r; dy <= r; dy++) {
    int y = cy + dy;
    if (y < 0 || y >= SCREEN_H) continue;
    int maxDx = (int)sqrtf((float)(r2 - dy * dy));
    int xs = cx - maxDx, xe = cx + maxDx;
    if (xe < 0 || xs >= SCREEN_W) continue;
    if (xs < 0) xs = 0;
    if (xe >= SCREEN_W) xe = SCREEN_W - 1;
    uint16_t raw = toRaw(c);
    uint16_t* row = fb + y * SCREEN_W;
    for (int xx = xs; xx <= xe; xx++) row[xx] = raw;
  }
}

/**
 * 计算文本像素宽度（不含尾部间距）
 */
int textWidth(const char* s, uint8_t scale) {
  int n = (int)strlen(s);
  if (n <= 0) return 0;
  return (n * 6 - 1) * scale;
}

/**
 * 在 (x, y) 处以左上角为基准绘制 5x7 点阵文本
 */
void drawText(int x, int y, const char* s, uint8_t scale, uint16_t color) {
  if (scale == 0) scale = 1;
  int cx = x;
  for (const char* p = s; *p; p++) {
    const uint8_t* glyph = font5x7Get(*p);
    for (int col = 0; col < 5; col++) {
      uint8_t bits = glyph[col];
      for (int row = 0; row < 7; row++) {
        if (bits & (1 << row)) {
          gfxFillRect(cx + col * scale, y + row * scale, scale, scale, color);
        }
      }
    }
    cx += 6 * scale;
  }
}

/**
 * 以 cx 为水平中心绘制文本
 */
void drawTextCentered(int cx, int y, const char* s, uint8_t scale, uint16_t color) {
  int w = textWidth(s, scale);
  drawText(cx - w / 2, y, s, scale, color);
}
