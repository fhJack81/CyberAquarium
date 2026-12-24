// ================= 烟花场景实现 =================
#include "fireworks.h"
#include "app.h"
#include "display.h"
#include <math.h>

// ---------------- 内部常量 ----------------
#define MAX_PARTICLES 240  // 粒子上限（兼顾 ESP32-C3 帧率）
#define MAX_ROCKETS 4      // 同时在飞的烟花弹上限
#define STAR_COUNT 44      // 背景星星数量

// 单个粒子
struct Particle {
  bool active;
  float x, y;       // 当前位置
  float px, py;     // 上一帧位置（画拖尾用）
  float vx, vy;     // 速度
  float life;       // 剩余寿命
  float maxLife;    // 总寿命
  float gravity;    // 重力加速度
  float drag;       // 空气阻力系数（每秒）
  uint16_t color;   // 颜色
  uint8_t big;      // 是否属于大烟花（绘制时用更大的亮块，效果更醒目）
};

// 烟花弹（升空阶段）
struct Rocket {
  bool active;
  bool big;       // 常规烟花中的大烟花（爆炸范围更大、下落时间更长）
  float x, y, vx, vy;
  float targetY;
  float trailTimer;
  uint16_t hue;
  uint8_t style;  // 实际花式：1 常规 / 2 心形 / 3 笑脸
};

static Particle s_parts[MAX_PARTICLES];
static Rocket s_rockets[MAX_ROCKETS];

// 背景星星
struct Star {
  uint8_t x, y;
  uint8_t phase;
  uint8_t bright;
};
static Star s_stars[STAR_COUNT];

static float s_time = 0.0f;
static float s_nextLaunchIn = 0.3f;
static bool s_seeded = false;

/**
 * 区间随机浮点数
 */
static inline float frand(float lo, float hi) {
  return lo + (hi - lo) * ((float)random(10000) / 10000.0f);
}

/**
 * 根据烟花频率档位（1~5，越大越快）计算自动发射间隔下限（秒）
 * 默认 2 档对应原有的 0.70~1.90 秒一发
 */
static float fireworkGapMin() {
  float v = 0.70f + (float)(2 - (int)settings.fireworkFreq) * 0.20f;
  if (v < 0.18f) v = 0.18f;
  return v;
}

/**
 * 根据烟花频率档位（1~5，越大越快）计算自动发射间隔上限（秒）
 */
static float fireworkGapMax() {
  float v = 1.90f + (float)(2 - (int)settings.fireworkFreq) * 0.40f;
  if (v < 0.50f) v = 0.50f;
  return v;
}

/**
 * 取模归一化色相到 0~359
 */
static inline uint16_t normHue(int h) {
  h %= 360;
  if (h < 0) h += 360;
  return (uint16_t)h;
}

/**
 * 申请一个空闲粒子槽位并激活，满了返回 nullptr
 */
static Particle* allocParticle() {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    if (!s_parts[i].active) {
      memset(&s_parts[i], 0, sizeof(Particle));
      s_parts[i].active = true;  // 清零后必须重新激活，否则粒子不会被更新和绘制
      return &s_parts[i];
    }
  }
  return nullptr;
}

/**
 * 申请一个空闲烟花弹槽位，满了返回 nullptr
 */
static Rocket* allocRocket() {
  for (int i = 0; i < MAX_ROCKETS; i++) {
    if (!s_rockets[i].active) {
      memset(&s_rockets[i], 0, sizeof(Rocket));
      return &s_rockets[i];
    }
  }
  return nullptr;
}

/**
 * 统计当前空闲的粒子槽位数量
 */
static int freeParticleSlots() {
  int n = 0;
  for (int i = 0; i < MAX_PARTICLES; i++) {
    if (!s_parts[i].active) n++;
  }
  return n;
}

/**
 * 花式爆裂需要占用的粒子数量（需与各 burst 函数一一对应）
 */
static uint8_t burstParticleNeed(uint8_t style, bool big) {
  if (style == 2) return 84;  // 心形
  if (style == 3) return 60;  // 笑脸：圆脸 40 + 眼 6 + 嘴 14
  return big ? 92 : 72;       // 常规大烟花 / 常规烟花
}

/**
 * 某枚火箭爆裂需要占用的粒子数量
 */
static uint8_t rocketBurstParticles(const Rocket& r) {
  return burstParticleNeed(r.style, r.big);
}

/**
 * 统计所有已升空火箭爆裂所需的预留粒子总数
 */
static int reservedParticleSlots() {
  int n = 0;
  for (int i = 0; i < MAX_ROCKETS; i++) {
    if (s_rockets[i].active) n += (int)rocketBurstParticles(s_rockets[i]);
  }
  return n;
}

/**
 * 回收剩余寿命最短的旧粒子，腾出至少 need 个空闲槽位（手动发射时使用）
 */
static void ensureFreeParticles(int need) {
  int freeN = freeParticleSlots();
  while (freeN < need) {
    int victim = -1;
    float minLife = 1e9f;
    for (int i = 0; i < MAX_PARTICLES; i++) {
      if (s_parts[i].active && s_parts[i].life < minLife) {
        minLife = s_parts[i].life;
        victim = i;
      }
    }
    if (victim < 0) break;
    s_parts[victim].active = false;
    freeN++;
  }
}

/**
 * 初始化烟花场景
 */
void fireworksInit() {
  memset(s_parts, 0, sizeof(s_parts));
  memset(s_rockets, 0, sizeof(s_rockets));
  if (!s_seeded) {
    s_seeded = true;
    for (int i = 0; i < STAR_COUNT; i++) {
      s_stars[i].x = (uint8_t)random(0, SCREEN_W);
      s_stars[i].y = (uint8_t)random(0, 190);
      s_stars[i].phase = (uint8_t)random(0, 256);
      s_stars[i].bright = (uint8_t)random(120, 256);
    }
  }
  s_time = 0.0f;
  s_nextLaunchIn = 0.2f;
}

// ================= 生成两种花式 =================

/**
 * 常规球形爆裂
 */
static void burstClassic(float cx, float cy, uint16_t baseHue) {
  const int N = 72;
  uint16_t hue2 = normHue((int)baseHue + 50);
  for (int i = 0; i < N; i++) {
    Particle* p = allocParticle();
    if (p == nullptr) break;
    float ang = frand(0.0f, 6.2831853f);
    float spd = frand(42.0f, 108.0f);
    p->x = p->px = cx;
    p->y = p->py = cy;
    p->vx = cosf(ang) * spd;
    p->vy = sinf(ang) * spd;
    // 保持初速与阻力不变（炸开范围基本不变），加大重力让炸开一段时间后下坠更明显
    p->gravity = 75.0f;
    p->drag = 1.6f;
    p->life = p->maxLife = frand(1.2f, 2.1f);
    uint16_t h = (i & 1) ? hue2 : baseHue;
    p->color = hsv565(normHue((int)h + (int)random(-16, 17)), 185, 255);
  }
}

/**
 * 常规大烟花爆裂：双层结构，外圈范围大、重力小阻力小，炸开后下落持续时间更长
 * 大烟花炸开固定为黄色系（外圈金黄 + 内圈亮黄白），升空尾焰颜色仍随机
 */
static void burstClassicBig(float cx, float cy, uint16_t baseHue) {
  (void)baseHue;
  const int N = 92;
  const uint16_t kOuterA = 48;  // 金黄
  const uint16_t kOuterB = 55;  // 暖黄
  for (int i = 0; i < N; i++) {
    Particle* p = allocParticle();
    if (p == nullptr) break;
    bool outer = (i < 64);
    float ang = frand(0.0f, 6.2831853f);
    float spd = outer ? frand(78.0f, 116.0f) : frand(34.0f, 62.0f);
    p->x = p->px = cx;
    p->y = p->py = cy;
    p->vx = cosf(ang) * spd;
    p->vy = sinf(ang) * spd;
    // 保持初速与阻力不变（大范围爆炸半径基本不变）；加大重力让炸开后持续下坠更明显
    p->gravity = outer ? 40.0f : 62.0f;
    p->drag = outer ? 1.05f : 1.25f;
    p->life = p->maxLife = outer ? frand(2.6f, 3.8f) : frand(1.6f, 2.4f);
    p->big = 1;
    uint16_t h;
    if (outer) {
      h = (i & 1) ? kOuterB : kOuterA;
    } else {
      h = (i & 1) ? 50 : kOuterB;  // 内圈用亮黄与暖黄填充
    }
    p->color = hsv565(normHue((int)h + (int)random(-10, 11)), 210, 255);
  }
}

/**
 * 笑脸爆裂：圆脸轮廓 + 两只眼睛 + 向下弯的微笑弧线，整体保持形状缓慢下坠
 */
static void burstSmiley(float cx, float cy, uint16_t baseHue) {
  (void)baseHue;
  const int RING = 40;   // 圆脸轮廓粒子数
  const int MOUTH = 14;  // 嘴巴弧线粒子数
  const float k = 6.0f;  // 速度放大系数（配合 drag=1.8 得到约 52px 的最终半径，且更快展开成型）

  // ---- 圆脸轮廓 ----
  for (int i = 0; i < RING; i++) {
    Particle* p = allocParticle();
    if (p == nullptr) return;
    float ang = (float)i / (float)RING * 6.2831853f;
    float ux = cosf(ang) * 15.5f;
    float uy = sinf(ang) * 15.5f;
    float kk = k * frand(0.96f, 1.04f);
    p->x = p->px = cx;
    p->y = p->py = cy;
    p->vx = ux * kk;
    p->vy = uy * kk;
    p->gravity = 4.0f;
    p->drag = 1.8f;
    p->life = p->maxLife = frand(2.0f, 2.6f);
    p->color = hsv565(normHue(46 + (int)random(-8, 9)), 205, 255);
  }

  // ---- 两只眼睛：左右各 3 粒近白色小团 ----
  static const float eyeX[2] = {-5.6f, 5.6f};
  for (int e = 0; e < 2; e++) {
    for (int j = 0; j < 3; j++) {
      Particle* p = allocParticle();
      if (p == nullptr) return;
      float ux = eyeX[e] + frand(-0.9f, 0.9f);
      float uy = -5.2f + frand(-0.9f, 0.9f);
      p->x = p->px = cx;
      p->y = p->py = cy;
      p->vx = ux * k;
      p->vy = uy * k;
      p->gravity = 4.0f;
      p->drag = 1.8f;
      p->life = p->maxLife = frand(2.0f, 2.5f);
      p->color = hsv565(50, 45, 255);
    }
  }

  // ---- 微笑弧线：屏幕坐标 y 向下，sin 为正的部分向下弯 ----
  for (int i = 0; i < MOUTH; i++) {
    Particle* p = allocParticle();
    if (p == nullptr) return;
    float a = (25.0f + 130.0f * (float)i / (float)(MOUTH - 1)) * 0.0174533f;
    float ux = 9.5f * cosf(a);
    float uy = 1.5f + 9.5f * sinf(a);
    p->x = p->px = cx;
    p->y = p->py = cy;
    p->vx = ux * k;
    p->vy = uy * k;
    p->gravity = 4.0f;
    p->drag = 1.8f;
    p->life = p->maxLife = frand(2.0f, 2.6f);
    p->color = hsv565(normHue(40 + (int)random(-6, 7)), 205, 255);
  }
}

/**
 * 心形爆裂
 */
static void burstHeart(float cx, float cy, uint16_t baseHue) {
  const int N = 84;
  for (int i = 0; i < N; i++) {
    Particle* p = allocParticle();
    if (p == nullptr) break;
    float t = (float)i / (float)N * 6.2831853f;
    // 经典心形参数方程
    float hx = 16.0f * sinf(t) * sinf(t) * sinf(t);
    float hy = -(13.0f * cosf(t) - 5.0f * cosf(2.0f * t) - 2.0f * cosf(3.0f * t) - cosf(4.0f * t));
    float k = frand(3.9f, 4.4f);
    p->x = p->px = cx;
    p->y = p->py = cy;
    p->vx = hx * k;
    p->vy = hy * k;
    p->gravity = 14.0f;
    p->drag = 1.2f;
    p->life = p->maxLife = frand(1.4f, 2.0f);
    p->color = hsv565(normHue((int)baseHue + (int)random(-18, 19)), 190, 255);
  }
}

/**
 * 烟花弹到达最高点后爆裂：支持常规（小/大）、心形、笑脸三种花式
 */
static void explodeRocket(Rocket& r) {
  if (r.style == 2) {
    burstHeart(r.x, r.y, 335);
  } else if (r.style == 3) {
    burstSmiley(r.x, r.y, 48);
  } else if (r.big) {
    burstClassicBig(r.x, r.y, r.hue);
    // 大烟花粒子多、持续久，按当前频率档位适当拉开下一发间隔，避免粒子槽位被占满
    float hiGap = fireworkGapMax();
    if (s_nextLaunchIn < hiGap * 0.70f) s_nextLaunchIn = frand(hiGap * 0.75f, hiGap * 1.15f);
  } else {
    burstClassic(r.x, r.y, r.hue);
  }
}

/**
 * 发射一枚烟花弹（升空）
 * manual=true 为网页「立即发射」触发
 */
bool fireworksLaunch(bool manual) {
  // 先确定花式与本次爆裂所需粒子数，保证粒子池能容纳完整形状（不再空中等待）
  uint8_t style = settings.fireworkStyle;
  if (style < 1 || style > 3) {
    int roll = random(0, 100);
    if (roll < 50) style = 1;
    else if (roll < 75) style = 2;
    else style = 3;
  }
  // 常规烟花中约四成升级为大烟花（爆炸范围大、下落持续更久）
  bool big = (style == 1) && (random(0, 100) < 38);
  int need = (int)burstParticleNeed(style, big);
  int required = reservedParticleSlots() + need + 8;  // 额外 8 个留给尾焰
  if (manual) ensureFreeParticles(required);          // 手动发射时回收旧粒子腾位置
  if (freeParticleSlots() < required) return false;
  Rocket* r = allocRocket();
  if (r == nullptr) return false;
  r->active = true;
  r->x = frand(48, SCREEN_W - 48);
  r->y = (float)(SCREEN_H + 2);
  r->vx = frand(-14, 14);
  r->vy = big ? -frand(140, 178) : -frand(155, 200);
  // 爆点高度：心形稍高；笑脸居中；大烟花放低一些让大范围向四周展开
  if (style == 2) r->targetY = frand(62, 108);
  else if (style == 3) r->targetY = frand(78, 112);
  else if (big) r->targetY = frand(100, 122);
  else r->targetY = frand(42, 112);
  r->style = style;
  r->big = big;
  r->hue = (uint16_t)random(0, 360);
  r->trailTimer = 0.0f;
  if (manual) s_nextLaunchIn = frand(fireworkGapMin(), fireworkGapMax());
  return true;
}

// ================= 更新与渲染 =================

/**
 * 推进烟花模拟
 */
void fireworksUpdate(float dt) {
  if (dt <= 0.0f) return;
  if (dt > 0.1f) dt = 0.1f;
  s_time += dt;

  // 自动发射节奏
  s_nextLaunchIn -= dt;
  if (s_nextLaunchIn <= 0.0f) {
    if (fireworksLaunch(false)) {
      s_nextLaunchIn = frand(fireworkGapMin(), fireworkGapMax());
    } else {
      // 当前粒子/火箭槽位不足以完整容纳一朵新烟花：稍后重试，而不是让烟花在空中等待
      s_nextLaunchIn = 0.15f;
    }
  }

  // ---- 烟花弹升空 ----
  for (int i = 0; i < MAX_ROCKETS; i++) {
    Rocket& r = s_rockets[i];
    if (!r.active) continue;
    r.x += r.vx * dt;
    r.y += r.vy * dt;
    // 空气阻力让上升逐渐减速
    r.vy += 42.0f * dt;

    // 到达爆点或速度衰减到接近 0 时立即爆裂（发射时已预留粒子槽位）
    bool atBurst = (r.y <= r.targetY || r.vy > -25.0f);
    if (atBurst) {
      explodeRocket(r);
      r.active = false;
      continue;
    }

    // 尾焰粒子：只在所有在飞火箭的爆裂预留槽位之外分配，防止抢占导致形状残缺
    r.trailTimer -= dt;
    if (r.trailTimer <= 0.0f) {
      r.trailTimer = 0.018f;
      if (freeParticleSlots() > reservedParticleSlots() + 8) {
        Particle* p = allocParticle();
        if (p != nullptr) {
          p->x = p->px = r.x + frand(-1.0f, 1.0f);
          p->y = p->py = r.y + frand(0.0f, 3.0f);
          p->vx = frand(-10, 10);
          p->vy = frand(8, 26);
          p->gravity = 12.0f;
          p->drag = 2.0f;
          p->life = p->maxLife = frand(0.22f, 0.40f);
          p->color = (random(0, 2) == 0) ? RGB565(255, 196, 110) : RGB565(255, 130, 70);
        }
      }
    }
  }

  // ---- 粒子更新 ----
  for (int i = 0; i < MAX_PARTICLES; i++) {
    Particle& p = s_parts[i];
    if (!p.active) continue;
    p.px = p.x;
    p.py = p.y;
    p.life -= dt;
    if (p.life <= 0.0f) {
      p.active = false;
      continue;
    }
    p.vy += p.gravity * dt;
    float d = 1.0f - p.drag * dt;
    if (d < 0.0f) d = 0.0f;
    p.vx *= d;
    p.vy *= d;
    p.x += p.vx * dt;
    p.y += p.vy * dt;
  }
}

/**
 * 绘制烟花画面
 */
void fireworksRender(uint32_t nowMs) {
  (void)nowMs;
  if (fb == nullptr) return;

  // ---- 1. 夜空渐变背景 ----
  uint16_t topC = RGB565(2, 3, 10);
  uint16_t botC = RGB565(10, 6, 24);
  for (int y = 0; y < SCREEN_H; y++) {
    uint8_t t = (uint8_t)(y * 255 / (SCREEN_H - 1));
    uint16_t c = mix565(topC, botC, t);
    uint16_t raw = SWAP565(c);
    uint16_t* row = fb + y * SCREEN_W;
    for (int x = 0; x < SCREEN_W; x++) row[x] = raw;
  }

  // ---- 2. 闪烁的星星 ----
  for (int i = 0; i < STAR_COUNT; i++) {
    const Star& st = s_stars[i];
    float tw = 0.45f + 0.55f * (0.5f + 0.5f * sinf(s_time * 2.2f + st.phase * 0.0245f));
    uint8_t b = (uint8_t)(tw * st.bright);
    gfxPixel(st.x, st.y, dim565(RGB565(205, 222, 255), b));
  }

  // ---- 3. 远处城市剪影 ----
  static const uint8_t bldW[] = {22, 16, 30, 14, 26, 18, 34, 20, 28, 16, 26};
  static const uint8_t bldH[] = {26, 40, 22, 48, 34, 28, 18, 44, 30, 36, 24};
  int bx = 2;
  uint16_t bldC = RGB565(3, 5, 13);
  uint16_t winC = RGB565(120, 96, 36);
  for (unsigned i = 0; i < sizeof(bldW); i++) {
    int w = bldW[i];
    int h = bldH[i];
    gfxFillRect(bx, SCREEN_H - h, w, h, bldC);
    // 稀疏亮窗（部分随星星闪烁）
    for (int wy = SCREEN_H - h + 5; wy < SCREEN_H - 6; wy += 9) {
      for (int wx = bx + 4; wx < bx + w - 4; wx += 8) {
        if (((wx * 7 + wy * 13 + i * 5) % 5) == 0) {
          gfxFillRect(wx, wy, 2, 3, winC);
        }
      }
    }
    bx += w + 2;
  }

  // ---- 4. 烟花弹本体 ----
  for (int i = 0; i < MAX_ROCKETS; i++) {
    const Rocket& r = s_rockets[i];
    if (!r.active) continue;
    gfxFillRect((int)r.x - 1, (int)r.y - 2, 2, 4, RGB565(255, 240, 200));
    gfxFillRect((int)r.x, (int)r.y + 2, 1, 8, dim565(RGB565(255, 170, 90), 150));
  }

  // ---- 5. 爆炸粒子：拖尾 + 亮头 ----
  for (int i = 0; i < MAX_PARTICLES; i++) {
    const Particle& p = s_parts[i];
    if (!p.active) continue;

    // 生命末期渐暗
    float lf = p.life / p.maxLife;
    uint8_t fade = (lf > 0.65f) ? 255 : (uint8_t)(lf / 0.65f * 255.0f);
    uint16_t c = dim565(p.color, fade);
    int xi = (int)p.x;
    int yi = (int)p.y;
    if (xi < -12 || xi > SCREEN_W + 12 || yi < -12 || yi > SCREEN_H + 12) continue;

    gfxLine((int)p.px, (int)p.py, xi, yi, dim565(p.color, (uint8_t)(fade * 0.60f)));
    gfxPixel(xi, yi, c);
    if (p.life > p.maxLife * 0.5f) {
      if (p.big) {
        // 大烟花亮头用 2x2 像素块，黄色效果更醒目
        gfxPixel(xi + 1, yi, c);
        gfxPixel(xi, yi + 1, c);
        gfxPixel(xi + 1, yi + 1, c);
      } else {
        gfxPixel(xi + 1, yi, c);
      }
    }
  }
}
