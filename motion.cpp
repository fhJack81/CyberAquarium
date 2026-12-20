// ================= MPU6050 敲击 / 晃动检测模块实现 =================
#include "motion.h"
#include "pin_config.h"
#include "settings.h"
#include <Wire.h>
#include <math.h>

static uint8_t s_addr = 0x68;         // MPU6050 I2C 地址（AD0 接地为 0x68，接高为 0x69）
static bool s_ok = false;             // 传感器是否在线
static uint32_t s_lastProbeMs = 0;    // 上次探测时间
static uint32_t s_lastSampleMs = 0;   // 上次采样时间
static bool s_armed = true;           // 冲击检测是否已重新武装（回落后才允许下一次触发）
static uint32_t s_lastFeedMs = 0;     // 上次触发投食的时间（冷却用）
static uint8_t s_shakeHits = 0;       // 连续晃动采样计数
static uint8_t s_pendingFeeds = 0;    // 已检测到但尚未被主循环取走的投食次数
static float s_tiltGx = 0.0f;         // 低通滤波后的重力矢量（传感器三轴，单位 g）
static float s_tiltGy = 0.0f;
static float s_tiltGz = 1.0f;
static float s_baseGx = 0.0f;         // 启动水平校准基准重力矢量（传感器三轴，单位 g）
static float s_baseGy = 0.0f;
static float s_baseGz = 1.0f;
static bool s_hasBase = false;        // 是否已完成水平校准
static uint32_t s_lastTiltMs = 0;     // 上次更新倾斜滤波的时刻

// 水面倾斜方向系数：若实测左右倾斜方向与水面倾斜相反，把这里改成 -1.0f 即可
static const float kTiltSign = -1.0f;

// 运行期震动调试日志开关：默认关闭，避免喂食触发瞬间的串口输出干扰显示帧
#define MOTION_DEBUG_LOG 0

#define REG_PWR_MGMT_1   0x6B
#define REG_PWR_MGMT_2   0x6C
#define REG_SMPLRT_DIV   0x19
#define REG_CONFIG       0x1A
#define REG_ACCEL_CONFIG 0x1C
#define REG_ACCEL_XOUT_H 0x3B

#define FEED_COOLDOWN_MS 800UL   // 两次震动触发投食的最小间隔
#define SAMPLE_INTERVAL_MS 2UL   // 采样间隔（更快采样，避免漏掉短促敲击）

// 向 MPU6050 指定寄存器写一个字节
static bool mpuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(s_addr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

// 探测并初始化 MPU6050，返回是否成功
static bool mpuProbeAndInit() {
  // 依次尝试两个可能的地址
  for (uint8_t a = 0; a < 2; a++) {
    uint8_t addr = (a == 0) ? 0x68 : 0x69;
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      s_addr = addr;
      break;
    }
    if (a == 1) return false;
  }
  if (!mpuWrite(REG_PWR_MGMT_1, 0x01)) return false;    // 唤醒，时钟选 PLL(X 陀螺)
  if (!mpuWrite(REG_PWR_MGMT_2, 0x00)) return false;    // 加速度计 X/Y/Z 三轴全部工作
  if (!mpuWrite(REG_CONFIG, 0x01)) return false;        // DLPF 约 184Hz，保留敲击瞬时冲击
  if (!mpuWrite(REG_SMPLRT_DIV, 0x04)) return false;    // 采样率 1kHz/(1+4) = 200Hz
  if (!mpuWrite(REG_ACCEL_CONFIG, 0x08)) return false;  // 量程 ±4g（8192 LSB/g）
  return true;
}

/**
 * 启动水平校准（在启动画面显示期间执行）：
 * 静置约 2 秒连续采样三轴加速度，剔除模长明显异常（受触碰/震动）的样本后取平均，
 * 把当前重力矢量记为“水平”基准；后续以该姿态为 0°，用三维重力夹角计算倾斜角，
 * 因此不依赖 MPU6050 的具体安装朝向
 */
static void calibrateLevel() {
  const int kSamples = 200;  // 200 次 × 10ms ≈ 2 秒，足够覆盖加速度计噪声
  float sumX = 0.0f, sumY = 0.0f, sumZ = 0.0f;
  int n = 0;
  for (int i = 0; i < kSamples; i++) {
    Wire.beginTransmission(s_addr);
    Wire.write(REG_ACCEL_XOUT_H);
    if (Wire.endTransmission(false) == 0 && Wire.requestFrom(s_addr, (uint8_t)6) == 6) {
      int16_t ax = (int16_t)((Wire.read() << 8) | Wire.read());
      int16_t ay = (int16_t)((Wire.read() << 8) | Wire.read());
      int16_t az = (int16_t)((Wire.read() << 8) | Wire.read());
      // 只统计静止重力样本：模长接近 1g 才计入，避免启动瞬间被碰到导致基准偏移
      float g = sqrtf((float)ax * ax + (float)ay * ay + (float)az * az) / 8192.0f;
      if (g > 0.82f && g < 1.18f) {
        sumX += (float)ax / 8192.0f;
        sumY += (float)ay / 8192.0f;
        sumZ += (float)az / 8192.0f;
        n++;
      }
    }
    delay(10);
  }
  if (n > 0) {
    s_baseGx = sumX / (float)n;
    s_baseGy = sumY / (float)n;
    s_baseGz = sumZ / (float)n;
    // 滤波初值直接用校准均值，上电第一帧水面即为水平
    s_tiltGx = s_baseGx;
    s_tiltGy = s_baseGy;
    s_tiltGz = s_baseGz;
    s_hasBase = true;
  }
  Serial.printf("[motion] level calibrated g=(%.2f, %.2f, %.2f) n=%d\n",
                s_baseGx, s_baseGy, s_baseGz, n);
}

/**
 * 初始化 I2C 与 MPU6050，并完成启动水平校准
 * 引脚严格按接线图：SDA=GPIO8，SCL=GPIO9（定义在 pin_config.h）
 */
void motionInit() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);
  s_ok = mpuProbeAndInit();
  Serial.printf("[motion] sensor=%d pins SDA=%d SCL=%d\n", s_ok ? 1 : 0, PIN_I2C_SDA, PIN_I2C_SCL);
  s_lastProbeMs = millis();
  s_lastFeedMs = millis();
  s_armed = true;
  s_shakeHits = 0;
  s_pendingFeeds = 0;
  s_tiltGx = 0.0f;
  s_tiltGy = 0.0f;
  s_tiltGz = 1.0f;
  s_baseGx = 0.0f;
  s_baseGy = 0.0f;
  s_baseGz = 1.0f;
  s_hasBase = false;
  if (s_ok) calibrateLevel();
  s_lastTiltMs = millis();
}

/**
 * 单次采样并判断敲击 / 晃动：
 * 敲击：加速度模长偏差超过阈值一次即触发（需先回落重新武装，并带冷却时间）；
 * 晃动：连续多个采样都超过较低阈值即触发。
 * 可在长时间阻塞操作（如推屏）期间插入调用，提高瞬时冲击的捕获率。
 */
void motionSample(uint32_t nowMs) {
  // 传感器离线时每 3 秒重试一次，接线补好后无需重启
  if (!s_ok) {
    if (nowMs - s_lastProbeMs >= 3000) {
      s_lastProbeMs = nowMs;
      s_ok = mpuProbeAndInit();
    }
    return;
  }

  // 限速采样
  if (nowMs - s_lastSampleMs < SAMPLE_INTERVAL_MS) return;
  s_lastSampleMs = nowMs;

  // 连续读取 6 字节加速度数据
  Wire.beginTransmission(s_addr);
  Wire.write(REG_ACCEL_XOUT_H);
  if (Wire.endTransmission(false) != 0) return;
  if (Wire.requestFrom(s_addr, (uint8_t)6) != 6) return;
  int16_t ax = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t ay = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t az = (int16_t)((Wire.read() << 8) | Wire.read());

  // 加速度矢量模长（单位 g），重力分量恒为 1g，与摆放角度无关
  float g = sqrtf((float)ax * ax + (float)ay * ay + (float)az * az) / 8192.0f;
  float dev = fabsf(g - 1.0f);

  // 三轴重力矢量低通滤波：供鱼缸水面倾斜使用
  // 按实际采样间隔做一阶滤波，时间常数约 0.35 秒，让水面缓慢过渡、不抖动
  {
    float rawX = (float)ax / 8192.0f;
    float rawY = (float)ay / 8192.0f;
    float rawZ = (float)az / 8192.0f;
    if (rawX > 1.5f) rawX = 1.5f;
    if (rawX < -1.5f) rawX = -1.5f;
    if (rawY > 1.5f) rawY = 1.5f;
    if (rawY < -1.5f) rawY = -1.5f;
    if (rawZ > 1.5f) rawZ = 1.5f;
    if (rawZ < -1.5f) rawZ = -1.5f;
    float dtT = (float)(nowMs - s_lastTiltMs) / 1000.0f;
    s_lastTiltMs = nowMs;
    if (dtT > 0.2f) dtT = 0.2f;  // 限制异常长间隔，避免一次跳变过大
    float a = dtT / 0.35f;
    if (a > 1.0f) a = 1.0f;
    if (a > 0.0f) {
      s_tiltGx += (rawX - s_tiltGx) * a;
      s_tiltGy += (rawY - s_tiltGy) * a;
      s_tiltGz += (rawZ - s_tiltGz) * a;
    }
  }

  // 灵敏度 1~10 映射到敲击阈值：1 -> 0.55g 偏差，5 -> 0.37g，10 -> 0.145g（下限 0.12g）
  float th = 0.55f - 0.045f * (float)(settings.tapSensitivity - 1);
  if (th < 0.12f) th = 0.12f;

  bool canFeed = (nowMs - s_lastFeedMs) >= FEED_COOLDOWN_MS;

  // ---- 敲击：单次冲击超过阈值即触发 ----
  if (dev > th) {
    if (s_armed && canFeed) {
      s_armed = false;
      s_lastFeedMs = nowMs;
      if (s_pendingFeeds < 3) s_pendingFeeds++;
      s_shakeHits = 0;
#if MOTION_DEBUG_LOG
      Serial.printf("[motion] tap g=%.2f\n", g);
#endif
    } else if (!s_armed) {
      // 仍处于冲击中，保持未武装
    }
  } else if (dev < th * 0.35f) {
    // 偏差回落：重新武装，允许下一次触发
    s_armed = true;
  }

  // ---- 晃动：连续多次采样都明显偏离 1g 即触发 ----
  float shTh = th * 0.45f;
  if (shTh < 0.10f) shTh = 0.10f;
  if (dev > shTh) {
    if (s_shakeHits < 8) s_shakeHits++;
    if (s_shakeHits >= 4 && canFeed) {
      s_shakeHits = 0;
      s_lastFeedMs = nowMs;
      if (s_pendingFeeds < 3) s_pendingFeeds++;
#if MOTION_DEBUG_LOG
      Serial.printf("[motion] shake g=%.2f\n", g);
#endif
    }
  } else if (dev < shTh * 0.40f) {
    s_shakeHits = 0;  // 完全静止后清零
  } else if (s_shakeHits > 0) {
    s_shakeHits--;    // 缓慢衰减，避免零散噪声累积误触发
  }
}

/**
 * 周期调用：采样并取出自上次调用以来检测到的投食次数（0~3）
 */
uint8_t motionUpdate(uint32_t nowMs) {
  motionSample(nowMs);
  uint8_t n = s_pendingFeeds;
  s_pendingFeeds = 0;
  return n;
}

/**
 * 传感器是否在线
 */
bool motionSensorOk() { return s_ok; }

/**
 * 获取等效重力方向（向右/向下为正），已应用启动水平校准：
 * 根据 settings.tiltAxis 选择传感器 X 或 Y 轴作为现实中的左右方向，
 * 只取重力在该轴上的分量变化计算左右倾斜角：
 * 绕左右轴的前后倾斜不改变该分量，水面保持不变；绕前后轴的左右倾斜会改变该分量，水面随之倾斜。
 * 相对校准姿态的夹角 0°~60° 线性映射到 0~最大斜率；返回 (ox, 1) 形式供水面绘制使用。
 * 传感器离线或未完成校准时返回 false，调用方应保持水面水平
 */
bool motionGetTilt(float* gx, float* gy) {
  if (!s_ok || !s_hasBase) return false;

  const float kMaxSlope = 0.40f;          // 水面最大视觉斜率（约 21.8°，60° 倾斜时达到）
  const float kFullTiltRad = 1.0471976f;  // 物理左右倾斜 60° = π/3，对应水面倾斜最大

  // 归一化基准重力矢量与当前滤波重力矢量，避免加速度幅值波动影响结果
  float bmag = sqrtf(s_baseGx * s_baseGx + s_baseGy * s_baseGy + s_baseGz * s_baseGz);
  float gmag = sqrtf(s_tiltGx * s_tiltGx + s_tiltGy * s_tiltGy + s_tiltGz * s_tiltGz);
  if (bmag < 0.5f || gmag < 0.5f) return false;
  float bx = s_baseGx / bmag, by = s_baseGy / bmag;
  float tx = s_tiltGx / gmag, ty = s_tiltGy / gmag;

  // 取选定左右轴方向的重力分量（X 轴或 Y 轴）
  float curL, baseL;
  if (settings.tiltAxis == 1) {
    curL = ty;
    baseL = by;
  } else {
    curL = tx;
    baseL = bx;
  }
  // 限制在 ±0.999 内，避免 asinf 在 ±1 附近导数过大放大噪声
  if (curL > 0.999f) curL = 0.999f;
  if (curL < -0.999f) curL = -0.999f;
  if (baseL > 0.999f) baseL = 0.999f;
  if (baseL < -0.999f) baseL = -0.999f;

  // 左右倾斜角 = 当前轴分量与校准基准分量的反正弦差（带符号；前后倾斜时该分量不变）
  float theta = asinf(curL) - asinf(baseL);
  // 方向系数：kTiltSign 为安装基准方向，网页开关可再反转
  float dir = kTiltSign * (settings.tiltInvert ? -1.0f : 1.0f);

  // 0°~60° 线性映射到 0~最大斜率；超过 60° 保持最大倾斜不翻转
  float t = theta * dir / kFullTiltRad;
  if (t > 1.0f) t = 1.0f;
  if (t < -1.0f) t = -1.0f;

  // 输出斜率再做一次轻度平滑，保证从水平开始倾斜及左右切换时过渡自然
  static float s_smoothSlope = 0.0f;
  s_smoothSlope += (t * kMaxSlope - s_smoothSlope) * 0.30f;

  if (gx != nullptr) *gx = s_smoothSlope;
  if (gy != nullptr) *gy = 1.0f;
  return true;
}
