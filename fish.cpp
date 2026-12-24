// ================= 鱼缸场景与鱼群模拟实现 =================
#include "fish.h"
#include "app.h"
#include "display.h"
#include "motion.h"
#include <math.h>

// ---------------- 内部常量 ----------------
#define MAX_PELLETS 7   // 同屏鱼食上限
#define MAX_EGGS 3       // 同屏鱼卵上限
#define BUBBLE_COUNT 12  // 气泡数量（C3 性能有限，控制粒子数量）

#define FISH_MIN_LEN 8.0f       // 刚孵化幼鱼体长（像素）
#define FISH_MIN_BODY 15.0f     // 体型上限最小基准
#define GROW_FULL_SEC 4800.0f    // 生长速度=5 时从幼鱼长到上限所需秒数
#define BREED_INTERVAL_SEC 90.0f // 自动繁殖间隔（秒）
#define BONUS_HATCH_CHANCE 20    // 普通鱼卵成为彩蛋鱼卵的概率（20%）
#define STURGEON_INIT_SCALE 1.2f // 中华鲟初始体型放大系数（比其他鱼稍大一点）
#define JACKPOT_DURATION 2.0f    // 彩蛋鱼中奖动画时长（秒）

// ---- 水母（独立环境生物，不占鱼群名额、不参与抢食/繁殖）----
#define MAX_JELLYFISH 1          // 画面中常驻 1 只
#define JELLY_MIN_X 28.0f        // 左侧活动边界（伞盖中心最小 X）
#define JELLY_MAX_X (SCREEN_W - 28.0f) // 右侧活动边界（伞盖中心最大 X）
#define JELLY_TOP_Y 58.0f        // 靠近水面时停止向上喷水推进
#define JELLY_BOTTOM_Y 172.0f    // 靠近沙底时停止继续下沉
#define JELLY_GRID_W 36          // 水母紧凑包围盒网格宽（格，含 1 格留白边界）
#define JELLY_GRID_H 50          // 水母紧凑包围盒网格高（格，含留白边界）
#define JELLY_GRID_OX 17         // 局部 bx=0 在网格中的列偏移
#define JELLY_GRID_OY 14         // 局部 by=0 在网格中的行偏移

// 鱼的配色色相（HSV 的 H，0~359）：紫、粉、橙金、蓝、青、紫红等，橙色系渲染为天使鱼造型
static const uint16_t kFishHues[8] = {280, 330, 38, 195, 48, 305, 175, 25};

// 单条鱼运行期数据
struct Fish {
  bool active;
  uint16_t id;
  float x, y;          // 中心坐标
  float vx, vy;        // 速度（像素/秒）
  float size;          // 体长（像素）
  int8_t dir;          // 当前朝向：1 向右，-1 向左（由 scaleX 符号决定）
  int8_t wantDir;      // 期望朝向（转身动画的目标方向）
  float scaleX;        // 转身横向压缩系数：+1 右侧 / 0 正对或背对 / -1 左侧
  float pitch;         // 俯仰角（弧度）：上下游动时鱼头抬头或低头
  float homeY;         // 固定的垂直活动带中心，错开鱼群分布
  uint8_t species;     // 鱼种（FishSpecies）
  uint16_t hue;        // 主色相（原有两种鱼用于配色/造型，固定配色鱼种不使用）
  float fullness;      // 饱食度 0~100
  float phase;         // 尾巴摆动相位
  float targetX, targetY; // 随机游动目标
  float retargetIn;    // 距离重新选目标的时间
  int8_t seekPellet;   // 正在抢的鱼食下标，-1 表示无
};

static Fish s_fish[MAX_FISH];

// 鱼食
struct Pellet {
  bool active;
  float x, y, vx, vy;
  float age;
  bool settled;      // 是否已沉底
  float settleAge;   // 沉底后经过的时间
};
static Pellet s_pellets[MAX_PELLETS];

// 鱼卵
struct Egg {
  bool active;
  bool bonus;      // 是否为彩蛋鱼卵（孵化时从三种彩蛋鱼中 1/3 随机）
  float x, y;
  float remain;  // 剩余孵化秒数
  float total;   // 总孵化时间（用于显示进度）
  uint8_t species; // 普通鱼卵继承的亲鱼鱼种
};
static Egg s_eggs[MAX_EGGS];

// 气泡
struct Bubble {
  float x, y, r, speed, phase;
};
static Bubble s_bubbles[BUBBLE_COUNT];

// 水母（独立环境生物）
struct Jellyfish {
  bool active;
  uint8_t color;       // 0 冰蓝发光 / 1 紫粉发光
  float x, y;          // 伞盖中心
  float tilt;          // 伞盖倾斜角（弧度，限制在 ±0.8 内，始终不会头朝下）
  float tiltPhase;     // 倾斜缓慢摆动相位
  float driftPhase;    // 横向水流轻微起伏相位
  float vdriftPhase;   // 纵向水流起伏相位
  float driftSpeed;    // 横向被动漂流速度（px/s，带方向）
  float verticalDrift; // 纵向水流起伏速度幅度（px/s，带方向感，随时间变化）
  float sinkSpeed;     // 自然下沉速度（px/s）
  float thrustSpeed;   // 伞盖收缩喷水上升推进峰值速度（px/s）
  float pulsePhase;    // 伞盖收缩相位
  float contract;      // 当前收缩强度 0~1
  float scale;         // 体型缩放（绘制时再乘 0.6）
};
static Jellyfish s_jelly[MAX_JELLYFISH];

static float s_water = 100.0f;   // 水质 0~100
static float s_time = 0.0f;      // 场景累计时间
static float s_breedTimer = 0.0f;
static float s_cullTimer = 0.0f;
static uint16_t s_nextId = 1;

// 彩蛋鱼中奖动画状态
static bool s_jackpotActive = false;
static uint8_t s_jackpotSpecies = FISH_STURGEON;
static float s_jackpotTime = 0.0f;

// 水草预计算相关（在 fishInit 中构建一次，渲染时不再做 sinf 与随机数计算）
static void initSinLut();
static void buildPlants();
static void spawnJelly();

// 区间随机浮点数
static inline float frand(float lo, float hi) {
  return lo + (hi - lo) * ((float)random(10000) / 10000.0f);
}

// 快速四舍五入取整（避免逐像素调用 lroundf 库函数）
static inline int iround(float v) {
  return (int)(v + (v >= 0.0f ? 0.5f : -0.5f));
}

// 归一化色相到 0~359
static inline uint16_t normHue(int h) {
  h %= 360;
  if (h < 0) h += 360;
  return (uint16_t)h;
}

/**
 * 当前体型上限（像素）：maxSize 1~8 -> 约 16~28 像素
 */
uint8_t fishMaxBodyPx() { return (uint8_t)(FISH_MIN_BODY + settings.maxSize * (13.0f / 8.0f)); }

/**
 * 初始化一个气泡
 */
static void initBubble(Bubble& b, bool anywhere) {
  b.x = frand(8, SCREEN_W - 8);
  b.y = anywhere ? frand(20, 210) : (float)(SCREEN_H + random(0, 10));
  b.r = frand(1.8f, 5.0f);
  b.speed = frand(8.0f, 22.0f);
  b.phase = frand(0.0f, 6.28f);
}

/**
 * 是否为彩蛋鱼（中华鲟 / 小丑鱼 / 河豚）
 */
static bool isBonusSpecies(uint8_t species) {
  return species == FISH_STURGEON || species == FISH_CLOWN || species == FISH_PUFFER;
}

/**
 * 统计当前活着的彩蛋鱼数量（三种合计）
 */
static uint8_t bonusFishCount() {
  uint8_t n = 0;
  for (int i = 0; i < MAX_FISH; i++) {
    if (s_fish[i].active && isBonusSpecies(s_fish[i].species)) n++;
  }
  return n;
}

/**
 * 统计当前等待/孵化中的彩蛋鱼卵数量
 */
static uint8_t bonusEggCount() {
  uint8_t n = 0;
  for (int i = 0; i < MAX_EGGS; i++) {
    if (s_eggs[i].active && s_eggs[i].bonus) n++;
  }
  return n;
}

/**
 * 从勾选的普通鱼种（霓虹鱼 / 天使鱼）中随机挑一个可出生的鱼种；
 * 彩蛋鱼不直接生成，只能通过彩蛋鱼卵孵化出现
 */
static int pickSpawnSpecies() {
  uint8_t mask = settings.speciesMask & FISH_MASK_NORMAL;
  int cand[2];
  int n = 0;
  if (mask & (1u << FISH_NEON)) cand[n++] = FISH_NEON;
  if (mask & (1u << FISH_ANGEL)) cand[n++] = FISH_ANGEL;
  if (n == 0) return -1;
  return cand[random(0, n)];
}

/**
 * 按鱼种生成色相：
 * 原有两种鱼保持色相绑定造型（霓虹鱼取非橙色系，天使鱼取橙色系）；
 * 固定配色鱼种不使用色相，返回 0
 */
static uint16_t pickHueForSpecies(uint8_t species) {
  if (species == FISH_NEON) {
    static const uint16_t bases[5] = {280, 330, 195, 305, 175};
    return normHue((int)bases[random(0, 5)] + (int)random(-12, 13));
  }
  if (species == FISH_ANGEL) {
    static const uint16_t bases[3] = {38, 48, 25};
    int h = (int)bases[random(0, 3)] + (int)random(-12, 13);
    if (h < 18) h = 18;
    if (h > 62) h = 62;
    return normHue(h);
  }
  return 0;
}

/**
 * 在指定位置生成一条指定鱼种的鱼（找一个空闲槽位）；
 * 彩蛋鱼（中华鲟 / 小丑鱼 / 河豚）合计全场最多 1 条，已有彩蛋活鱼时返回 false
 */
static bool spawnFishAt(float x, float y, float size, uint8_t species) {
  if (isBonusSpecies(species) && bonusFishCount() >= MAX_BONUS_FISH) return false;
  // 中华鲟初始体型稍大，同时不超过当前体型上限
  if (species == FISH_STURGEON) {
    size *= STURGEON_INIT_SCALE;
    float maxLen = (float)fishMaxBodyPx();
    if (size > maxLen) size = maxLen;
  }
  for (int i = 0; i < MAX_FISH; i++) {
    Fish& f = s_fish[i];
    if (f.active) continue;
    memset(&f, 0, sizeof(f));
    f.active = true;
    f.id = s_nextId++;
    f.species = species;
    f.x = x;
    f.y = y;
    f.vx = frand(-12, 12);
    f.vy = frand(-6, 6);
    f.size = size;
    int8_t d0 = (random(0, 2) == 0) ? 1 : -1;
    f.dir = d0;
    f.wantDir = d0;
    f.scaleX = (float)d0;
    f.pitch = 0.0f;
    f.homeY = 36.0f + (float)((i * 53) % 142);  // 每条鱼固定在不同高度带活动
    f.hue = pickHueForSpecies(species);
    f.fullness = frand(55, 85);
    f.phase = frand(0, 6.28f);
    f.targetX = frand(30, SCREEN_W - 30);
    f.targetY = frand(40, 180);
    f.retargetIn = frand(1.0f, 3.5f);
    f.seekPellet = -1;
    return true;
  }
  return false;
}

/**
 * 判断鱼是否成年（体长达到上限的 68%）
 */
static bool fishIsMature(const Fish& f) {
  return f.size >= (float)fishMaxBodyPx() * 0.68f;
}

/**
 * 统计当前活跃鱼数量
 */
uint8_t fishCount() {
  uint8_t n = 0;
  for (int i = 0; i < MAX_FISH; i++) {
    if (s_fish[i].active) n++;
  }
  return n;
}

/**
 * 统计成年鱼数量
 */
uint8_t fishMatureCount() {
  uint8_t n = 0;
  for (int i = 0; i < MAX_FISH; i++) {
    if (s_fish[i].active && fishIsMature(s_fish[i])) n++;
  }
  return n;
}

/**
 * 统计鱼卵数量
 */
uint8_t fishEggCount() {
  uint8_t n = 0;
  for (int i = 0; i < MAX_EGGS; i++) {
    if (s_eggs[i].active) n++;
  }
  return n;
}

/**
 * 最近一枚鱼卵的剩余孵化秒数
 */
uint16_t fishEggNextRemainSec() {
  float best = -1.0f;
  for (int i = 0; i < MAX_EGGS; i++) {
    if (!s_eggs[i].active) continue;
    if (best < 0 || s_eggs[i].remain < best) best = s_eggs[i].remain;
  }
  if (best < 0) return 0;
  return (uint16_t)(best + 0.5f);
}

/**
 * 当前水质 0~100
 */
uint8_t fishWaterQuality() {
  int q = (int)(s_water + 0.5f);
  if (q < 0) q = 0;
  if (q > 100) q = 100;
  return (uint8_t)q;
}

/**
 * 初始化鱼群与场景装饰
 */
void fishInit() {
  memset(s_fish, 0, sizeof(s_fish));
  memset(s_pellets, 0, sizeof(s_pellets));
  memset(s_eggs, 0, sizeof(s_eggs));
  memset(s_jelly, 0, sizeof(s_jelly));
  spawnJelly();  // 水母常驻画面中，固定冰蓝色
  s_water = 100.0f;
  s_time = 0.0f;
  s_breedTimer = 0.0f;
  s_cullTimer = 0.0f;
  s_nextId = 1;
  s_jackpotActive = false;
  s_jackpotTime = 0.0f;
  for (int i = 0; i < BUBBLE_COUNT; i++) initBubble(s_bubbles[i], true);
  initSinLut();
  buildPlants();
  for (int i = 0; i < settings.fishCount; i++) {
    int sp = pickSpawnSpecies();
    if (sp < 0) break;
    float x = frand(34, SCREEN_W - 34);
    float y = frand(46, 176);
    // 初始鱼有大有小，更有层次感（整体尺寸随体型上限同步减半）
    float sz = frand(12.0f, 19.0f);
    spawnFishAt(x, y, sz, (uint8_t)sp);
  }
}

/**
 * 重置鱼群：按当前设置重建
 */
void fishReset() {
  fishInit();
  // 重置后气泡铺满全屏高度，看起来更自然
}

/**
 * 数量少于目标时补鱼，多于目标时移除多余的鱼
 */
void fishAdjustCount(uint8_t target) {
  if (target > settings.fishLimit) target = settings.fishLimit;
  int pop = fishCount();
  while (pop > target) {
    // 从后往前移除
    for (int i = MAX_FISH - 1; i >= 0; i--) {
      if (s_fish[i].active) {
        s_fish[i].active = false;
        break;
      }
    }
    pop--;
  }
  while (pop < target) {
    int sp = pickSpawnSpecies();
    if (sp < 0) break;
    if (!spawnFishAt(frand(34, SCREEN_W - 34), frand(46, 176), frand(10.0f, 15.0f), (uint8_t)sp)) break;
    pop++;
  }
}

/**
 * 鱼群总数上限调小时，移除超出上限的鱼和鱼卵
 * 先淘汰多余的鱼，仍超出时再清除多余的鱼卵，保证 鱼+鱼卵 <= settings.fishLimit
 */
void fishTrimToLimit() {
  while (fishCount() > settings.fishLimit) {
    bool removed = false;
    for (int i = MAX_FISH - 1; i >= 0; i--) {
      if (s_fish[i].active) {
        s_fish[i].active = false;
        removed = true;
        break;
      }
    }
    if (!removed) break;
  }
  while ((int)fishCount() + (int)fishEggCount() > (int)settings.fishLimit) {
    bool removed = false;
    for (int i = MAX_EGGS - 1; i >= 0; i--) {
      if (s_eggs[i].active) {
        s_eggs[i].active = false;
        removed = true;
        break;
      }
    }
    if (!removed) break;
  }
}

/**
 * 撒鱼食：最多同时存在 MAX_PELLETS 颗
 */
void fishFeed(uint8_t pellets) {
  for (uint8_t n = 0; n < pellets; n++) {
    bool placed = false;
    for (int i = 0; i < MAX_PELLETS; i++) {
      Pellet& p = s_pellets[i];
      if (p.active) continue;
      p.active = true;
      p.x = frand(18, SCREEN_W - 18);
      p.y = 4.0f;
      p.vx = frand(-4.0f, 4.0f);
      p.vy = frand(10.0f, 22.0f);
      p.age = 0.0f;
      p.settled = false;
      p.settleAge = 0.0f;
      placed = true;
      break;
    }
    if (!placed) break;
  }
}

/**
 * 换水：水质恢复到 100%
 */
void fishWaterChange() { s_water = 100.0f; }

/**
 * 在鱼群附近产下一枚鱼卵，返回是否成功
 */
static bool layEgg() {
  // 先找一个空闲鱼卵槽
  Egg* egg = nullptr;
  for (int i = 0; i < MAX_EGGS; i++) {
    if (!s_eggs[i].active) {
      egg = &s_eggs[i];
      break;
    }
  }
  if (egg == nullptr) return false;

  // 从成年鱼里随机挑一条作为产卵位置参考与种类来源；
  // 彩蛋亲鱼仅在彩蛋鱼开关开启且当前没有等待彩蛋卵时允许产卵（全场最多 1 枚彩蛋卵）
  bool bonusEnabled = (settings.speciesMask & FISH_MASK_BONUS) != 0;
  int matureIdx[MAX_FISH];
  int matureN = 0;
  for (int i = 0; i < MAX_FISH; i++) {
    if (!s_fish[i].active || !fishIsMature(s_fish[i])) continue;
    uint8_t sp = s_fish[i].species;
    if (isBonusSpecies(sp) && (!bonusEnabled || bonusEggCount() >= 1)) continue;
    matureIdx[matureN++] = i;
  }
  if (matureN == 0) return false;
  const Fish& parent = s_fish[matureIdx[random(0, matureN)]];

  egg->active = true;
  egg->bonus = false;
  egg->species = parent.species;
  if (isBonusSpecies(parent.species)) {
    // 彩蛋亲鱼产下的卵为彩蛋鱼卵，需要等亲鱼被淘汰后才孵化
    egg->bonus = true;
  } else if (bonusEnabled && bonusFishCount() == 0 && bonusEggCount() == 0 &&
             random(0, 100) < BONUS_HATCH_CHANCE) {
    // 普通鱼卵有 20% 概率成为彩蛋鱼卵（需开启彩蛋鱼且当前没有彩蛋占位）
    egg->bonus = true;
  }
  egg->x = parent.x + frand(-22, 22);
  egg->y = parent.y + frand(-12, 12);
  if (egg->x < 16) egg->x = 16;
  if (egg->x > SCREEN_W - 16) egg->x = SCREEN_W - 16;
  if (egg->y < 24) egg->y = 24;
  if (egg->y > 190) egg->y = 190;
  egg->total = (float)settings.hatchTime;
  egg->remain = egg->total;
  return true;
}

/**
 * 立即产卵（网页按钮）
 */
bool fishBreedNow() {
  if (fishMatureCount() < 1) return false;
  if ((int)fishCount() + (int)fishEggCount() >= (int)settings.fishLimit) return false;
  return layEgg();
}

/**
 * 在鱼食中找距离 (x, y) 最近且未被其他鱼锁定的鱼食，减少多条鱼扎堆抢同一颗
 */
static int findNearestPellet(float x, float y, float maxDist, int selfIdx) {
  int best = -1;
  float bestD2 = maxDist * maxDist;
  for (int i = 0; i < MAX_PELLETS; i++) {
    if (!s_pellets[i].active) continue;
    // 已被其他鱼锁定的鱼食不重复抢
    bool claimed = false;
    for (int j = 0; j < MAX_FISH; j++) {
      if (j != selfIdx && s_fish[j].active && s_fish[j].seekPellet == i) {
        claimed = true;
        break;
      }
    }
    if (claimed) continue;
    float dx = s_pellets[i].x - x;
    float dy = s_pellets[i].y - y;
    float d2 = dx * dx + dy * dy;
    if (d2 < bestD2) {
      bestD2 = d2;
      best = i;
    }
  }
  return best;
}

/**
 * 为鱼挑选一个新的随机游动目标：
 * 围绕自身固定活动带取 4 个候选点，选离其他鱼最远的一个，避免鱼群聚集重叠
 */
static void pickWanderTarget(Fish& f) {
  if (f.homeY <= 0.0f) f.homeY = 100.0f;
  float bestX = f.targetX, bestY = f.targetY, bestScore = -1.0f;
  for (int cand = 0; cand < 4; cand++) {
    float cx = frand(24.0f, SCREEN_W - 24.0f);
    float cy = f.homeY + frand(-28.0f, 28.0f);
    if (cy < 32.0f) cy = 32.0f;
    if (cy > 190.0f) cy = 190.0f;
    float score = 99999.0f;
    for (int n = 0; n < MAX_FISH; n++) {
      const Fish& o = s_fish[n];
      if (!o.active || &o == &f) continue;
      float ddx = o.x - cx;
      float ddy = o.y - cy;
      float dd = ddx * ddx + ddy * ddy;
      if (dd < score) score = dd;
    }
    score += frand(0.0f, 400.0f);
    if (score > bestScore) {
      bestScore = score;
      bestX = cx;
      bestY = cy;
    }
  }
  f.targetX = bestX;
  f.targetY = bestY;
  f.retargetIn = frand(1.6f, 4.0f);
}

/**
 * 平滑转向：让速度向期望速度靠拢（responsiveness 越大越灵活）
 */
static void steerTo(Fish& f, float desVx, float desVy, float dt, float responsiveness) {
  float k = responsiveness * dt;
  if (k > 1.0f) k = 1.0f;
  f.vx += (desVx - f.vx) * k;
  f.vy += (desVy - f.vy) * k;
}

/**
 * 初始化水母：常驻画面中，固定冰蓝色，在鱼缸内缓慢漂游
 */
static void spawnJelly() {
  memset(s_jelly, 0, sizeof(s_jelly));
  Jellyfish& j = s_jelly[0];
  j.active = true;
  j.color = 0;  // 固定冰蓝发光
  j.x = frand(72.0f, SCREEN_W - 72.0f);
  j.y = frand(92.0f, 150.0f);
  j.tiltPhase = frand(0.0f, 6.28f);
  j.driftPhase = frand(0.0f, 6.28f);
  j.vdriftPhase = frand(0.0f, 6.28f);
  bool toRight = (random(0, 2) == 0);
  j.driftSpeed = (toRight ? 1.0f : -1.0f) * frand(3.5f, 5.2f);
  j.verticalDrift = frand(1.8f, 2.8f);  // 纵向水流起伏
  j.sinkSpeed = frand(2.8f, 3.6f);      // 舒张时自然下沉
  j.thrustSpeed = frand(13.0f, 17.0f);  // 收缩喷水推进
  j.pulsePhase = frand(0.0f, 6.28f);
  j.contract = 0.0f;
  j.scale = frand(0.92f, 1.08f);
  j.tilt = 0.0f;
}

/**
 * 推进水母模拟：头始终朝上不低头；可斜向游动，常驻画面不消失
 * 横向靠被动漂流，下沉靠自然重力，向上靠伞盖节律收缩喷水；到达左右边界后缓慢折返
 */
static void updateJellyfish(float dt) {
  if (!s_jelly[0].active) spawnJelly();
  Jellyfish& j = s_jelly[0];

  // 伞盖收缩节律：快速收缩、缓慢舒张；立方使喷水峰值更短，多数时间处于舒张下沉/漂游
  j.pulsePhase += dt * 2.1f;
  float s = sinf(j.pulsePhase);
  if (s < 0.0f) s = 0.0f;
  j.contract = s * s * s;

  // 倾斜：朝漂流方向一侧缓慢摆动（0~0.75 rad ≈ 0~43°），始终头朝上、不会头朝下
  j.tiltPhase += dt * 0.32f;
  float dirSign = (j.driftSpeed >= 0.0f) ? 1.0f : -1.0f;
  float targetTilt = dirSign * (0.35f + 0.40f * sinf(j.tiltPhase));
  if (targetTilt > 0.80f) targetTilt = 0.80f;
  if (targetTilt < -0.80f) targetTilt = -0.80f;
  // 平滑转向，折返时伞盖不会瞬间跳变
  float tk = dt * 1.6f;
  if (tk > 1.0f) tk = 1.0f;
  j.tilt += (targetTilt - j.tilt) * tk;
  float hx = sinf(j.tilt);
  float hy = -cosf(j.tilt);

  // 横向：被动漂流（带轻微水流起伏）+ 伞盖倾斜喷水的水平分量（形成斜向游动）
  j.driftPhase += dt * 0.45f;
  float drift = j.driftSpeed * (1.0f + 0.22f * sinf(j.driftPhase));
  float thrustX = 0.0f;
  if (j.y > JELLY_TOP_Y) thrustX = j.thrustSpeed * j.contract * hx;
  j.x += (drift + thrustX) * dt;

  // 纵向：自然下沉 + 缓慢纵向水流起伏；伞盖收缩时沿倾斜方向向上喷水推进
  j.vdriftPhase += dt * 0.35f;
  float vy = j.sinkSpeed + j.verticalDrift * sinf(j.vdriftPhase);
  if (j.y > JELLY_TOP_Y) {
    vy += j.thrustSpeed * j.contract * hy;  // hy 为负，向上推进
  }
  if (j.y >= JELLY_BOTTOM_Y) {
    vy = fminf(vy, 0.0f);
  }
  j.y += vy * dt;
  if (j.y < JELLY_TOP_Y - 14.0f) j.y = JELLY_TOP_Y - 14.0f;
  if (j.y > JELLY_BOTTOM_Y) j.y = JELLY_BOTTOM_Y;

  // 左右边界内折返，保持常驻画面中
  if (j.x < JELLY_MIN_X) {
    j.x = JELLY_MIN_X;
    j.driftSpeed = fabsf(j.driftSpeed);
  } else if (j.x > JELLY_MAX_X) {
    j.x = JELLY_MAX_X;
    j.driftSpeed = -fabsf(j.driftSpeed);
  }
}

/**
 * 推进鱼缸模拟（dt 秒）
 */
void fishUpdate(float dt) {
  if (dt <= 0.0f) return;
  if (dt > 0.1f) dt = 0.1f;
  s_time += dt;
  // 彩蛋鱼中奖动画计时
  if (s_jackpotActive) {
    s_jackpotTime += dt;
    if (s_jackpotTime >= JACKPOT_DURATION) {
      s_jackpotActive = false;
      s_jackpotTime = JACKPOT_DURATION;
    }
  }

  float maxLen = (float)fishMaxBodyPx();

  // ---- 1. 水质变化：开启监测时约 4 天从 100% 降到 0% ----
  if (settings.waterMonitor) {
    s_water -= dt * 100.0f / (4.0f * 86400.0f);
    if (s_water < 0.0f) s_water = 0.0f;
  }

  // ---- 2. 自动淘汰：默认关闭；开启后水质很差时每隔一段时间淘汰最弱的鱼 ----
  if (settings.autoCull) {
    if (s_water < 15.0f && fishCount() > 1) {
      s_cullTimer += dt;
      if (s_cullTimer >= 40.0f) {
        s_cullTimer = 0.0f;
        // 找出体长最小的鱼淘汰
        int weakest = -1;
        for (int i = 0; i < MAX_FISH; i++) {
          if (!s_fish[i].active) continue;
          if (weakest < 0 || s_fish[i].size < s_fish[weakest].size) weakest = i;
        }
        if (weakest >= 0) {
          s_fish[weakest].active = false;
          showToast("WATER DIRTY CULL 1", 1800);
        }
      }
    } else {
      s_cullTimer = 0.0f;
    }
  } else {
    s_cullTimer = 0.0f;
  }

  // ---- 3. 鱼食运动 ----
  for (int i = 0; i < MAX_PELLETS; i++) {
    Pellet& p = s_pellets[i];
    if (!p.active) continue;
    p.age += dt;
    if (!p.settled) {
      p.vy += 18.0f * dt;
      if (p.vy > 46.0f) p.vy = 46.0f;
      // 轻微左右漂动，模拟水流
      p.vx += sinf(s_time * 3.0f + p.y * 0.09f) * 4.0f * dt;
      p.x += p.vx * dt;
      p.y += p.vy * dt;
      if (p.x < 8.0f) { p.x = 8.0f; p.vx = fabsf(p.vx); }
      if (p.x > SCREEN_W - 8.0f) { p.x = SCREEN_W - 8.0f; p.vx = -fabsf(p.vx); }
      if (p.y >= 212.0f) {
        p.y = 212.0f;
        p.settled = true;
        p.settleAge = 0.0f;
      }
    } else {
      p.settleAge += dt;
    }
    // 过期：漂浮太久或沉底太久后消失
    if (p.age > 18.0f || p.settleAge > 6.0f) p.active = false;
  }

  // ---- 4. 鱼卵孵化 ----
  for (int i = 0; i < MAX_EGGS; i++) {
    Egg& e = s_eggs[i];
    if (!e.active) continue;
    e.remain -= dt;
    if (e.remain <= 0.0f) {
      uint8_t hatchSpecies = e.species;
      // 彩蛋鱼开关未开启时，由普通鱼卵转化来的彩蛋卵不再触发彩蛋，按原亲鱼种类普通孵化
      bool bonusHatch = e.bonus;
      if (bonusHatch && !isBonusSpecies(e.species) &&
          (settings.speciesMask & FISH_MASK_BONUS) == 0) {
        bonusHatch = false;
      }
      if (bonusHatch) {
        // 彩蛋鱼卵：三种彩蛋鱼合计全场最多 1 条。
        // 已有彩蛋活鱼（如亲鱼仍在或其它来源）时保持等待，被淘汰后再孵化
        if (bonusFishCount() >= MAX_BONUS_FISH) {
          e.remain = 0.0f;
          continue;
        }
        static const uint8_t kBonus[3] = {FISH_STURGEON, FISH_CLOWN, FISH_PUFFER};
        hatchSpecies = kBonus[random(0, 3)];  // 三种彩蛋鱼各 1/3 概率
      }
      e.active = false;
      // 达到鱼群总数上限时鱼卵自然失效
      if ((int)fishCount() + (int)fishEggCount() < (int)settings.fishLimit) {
        if (spawnFishAt(e.x, e.y, FISH_MIN_LEN, hatchSpecies) && bonusHatch) {
          // 彩蛋鱼成功孵化：触发屏幕中央中奖动画
          s_jackpotActive = true;
          s_jackpotTime = 0.0f;
          s_jackpotSpecies = hatchSpecies;
        }
      }
    }
  }

  // ---- 5. 自动繁殖：成熟鱼达到 2 条且有空位时，定时产卵 ----
  if (settings.autoBreed) {
    int pop = fishCount();
    int eggs = fishEggCount();
    if (fishMatureCount() >= 2 && (pop + eggs) < (int)settings.fishLimit) {
      s_breedTimer += dt;
      if (s_breedTimer >= BREED_INTERVAL_SEC) {
        s_breedTimer = 0.0f;
        layEgg();
      }
    } else {
      s_breedTimer = 0.0f;
    }
  } else {
    s_breedTimer = 0.0f;
  }

  // ---- 6. 鱼群行为 ----
  float speedBase = 10.0f + settings.swimSpeed * 3.5f;
  float growthMult = (float)settings.growthSpeed / 5.0f;
  float growPerSec = (maxLen - FISH_MIN_LEN) / GROW_FULL_SEC * growthMult;

  for (int i = 0; i < MAX_FISH; i++) {
    Fish& f = s_fish[i];
    if (!f.active) continue;

    // 体型上限约束（调小体型上限后逐步收敛）
    if (f.size > maxLen) f.size = maxLen;

    // 饱食度随时间下降
    f.fullness -= dt * 0.55f;
    if (f.fullness < 0.0f) f.fullness = 0.0f;

    // 生长：吃饱时更快，水质太差时变慢
    if (f.size < maxLen) {
      float g = growPerSec;
      if (f.fullness > 60.0f) g *= 1.5f;
      if (s_water < 25.0f) g *= 0.5f;
      f.size += g * dt;
      if (f.size > maxLen) f.size = maxLen;
    }

    // 体型越大游得略慢一点，增加层次感
    float spd = speedBase * (0.80f + 0.40f * (f.size / maxLen));
    bool handled = false;

    // 分离力：与附近同伴保持距离，越近推力越强，减少聚集重叠
    float sepX = 0.0f, sepY = 0.0f;
    for (int m = 0; m < MAX_FISH; m++) {
      if (m == i || !s_fish[m].active) continue;
      const Fish& o = s_fish[m];
      float sdx = f.x - o.x;
      float sdy = f.y - o.y;
      float minSep = (f.size + o.size) * 0.55f + 12.0f;
      float sd2 = sdx * sdx + sdy * sdy;
      if (sd2 < minSep * minSep) {
        float sd = sqrtf(sd2) + 0.01f;
        float push = (minSep - sd) / minSep;
        sepX += sdx / sd * push;
        sepY += sdy / sd * push;
      }
    }

    // 已锁定鱼食：冲向鱼食并吃掉
    if (f.seekPellet >= 0) {
      Pellet& p = s_pellets[f.seekPellet];
      if (!p.active) {
        f.seekPellet = -1;
      } else {
        float dx = p.x - f.x;
        float dy = p.y - f.y;
        float d = sqrtf(dx * dx + dy * dy) + 0.001f;
        float eatDist = 5.0f + f.size * 0.12f;
        if (d <= eatDist) {
          // 吃掉鱼食
          p.active = false;
          f.seekPellet = -1;
          f.fullness += 38.0f;
          if (f.fullness > 100.0f) f.fullness = 100.0f;
          handled = true;  // 本帧不再转向
        } else {
          float s2 = spd * 1.85f;
          // 抢食时也带少量分离力，避免多条鱼叠在同一位置
          steerTo(f, dx / d * s2 + sepX * spd * 0.5f, dy / d * s2 + sepY * spd * 0.5f, dt, 5.0f);
          f.phase += dt * (7.0f + spd * 0.18f);  // 抢食时摆尾更快
          handled = true;
        }
      }
    }

    if (!handled) {
      // 尝试锁定一颗鱼食：概率由「捕食概率」和饥饿程度决定
      bool locked = false;
      if (settings.predationProb > 0 && f.fullness < 92.0f) {
        float chancePerSec = (settings.predationProb / 100.0f) * 2.2f *
                             (1.0f + (100.0f - f.fullness) / 120.0f);
        if (frand(0.0f, 1.0f) < chancePerSec * dt) {
          int idx = findNearestPellet(f.x, f.y, 230.0f, i);
          if (idx >= 0) {
            f.seekPellet = (int8_t)idx;
            Pellet& p = s_pellets[idx];
            float dx = p.x - f.x;
            float dy = p.y - f.y;
            float d = sqrtf(dx * dx + dy * dy) + 0.001f;
            float s2 = spd * 1.85f;
            steerTo(f, dx / d * s2 + sepX * spd * 0.5f, dy / d * s2 + sepY * spd * 0.5f, dt, 5.0f);
            locked = true;
          }
        }
      }

      if (!locked) {
        // 随机游动
        f.retargetIn -= dt;
        float dx = f.targetX - f.x;
        float dy = f.targetY - f.y;
        if (f.retargetIn <= 0.0f || (dx * dx + dy * dy) < 100.0f) {
          pickWanderTarget(f);
          dx = f.targetX - f.x;
          dy = f.targetY - f.y;
        }
        float d = sqrtf(dx * dx + dy * dy) + 0.001f;
        // 叠加轻微上下摆动与同伴分离力，看起来更自然且不易扎堆
        float desVy = dy / d * spd + sinf(s_time * 1.3f + f.phase) * 4.0f + sepY * spd * 1.3f;
        steerTo(f, dx / d * spd + sepX * spd * 1.3f, desVy, dt, 2.2f);
      }
      f.phase += dt * (6.0f + spd * 0.15f);  // 摆尾节奏加快，游动更灵动
    }

    // 积分位置
    f.x += f.vx * dt;
    f.y += f.vy * dt;

    // 硬性防重叠：身体中心距离过近时直接把两条鱼推开
    for (int m2 = 0; m2 < MAX_FISH; m2++) {
      if (m2 == i || !s_fish[m2].active) continue;
      const Fish& o2 = s_fish[m2];
      float rx = f.x - o2.x;
      float ry = f.y - o2.y;
      float minC = (f.size + o2.size) * 0.38f + 5.0f;
      float r2 = rx * rx + ry * ry;
      if (r2 < minC * minC) {
        float rd = sqrtf(r2) + 0.01f;
        float overlap = (minC - rd) * 0.5f;
        f.x += rx / rd * overlap;
        f.y += ry / rd * overlap;
      }
    }

    // 边界反弹
    const float margin = 12.0f;
    if (f.x < margin) { f.x = margin; f.vx = fabsf(f.vx); }
    if (f.x > SCREEN_W - margin) { f.x = SCREEN_W - margin; f.vx = -fabsf(f.vx); }
    if (f.y < 22.0f) { f.y = 22.0f; f.vy = fabsf(f.vy); }
    if (f.y > 194.0f) { f.y = 194.0f; f.vy = -fabsf(f.vy); }

    // 期望朝向随水平速度改变；转身用横向压缩动画平滑过渡（scaleX 从 +1 经 0 到 -1）
    if (f.vx > 2.0f) f.wantDir = 1;
    else if (f.vx < -2.0f) f.wantDir = -1;
    float turnStep = dt * 5.5f;
    if (f.scaleX < (float)f.wantDir) f.scaleX = fminf((float)f.wantDir, f.scaleX + turnStep);
    else if (f.scaleX > (float)f.wantDir) f.scaleX = fmaxf((float)f.wantDir, f.scaleX - turnStep);
    int headingDir = (f.scaleX >= 0.0f) ? 1 : -1;
    // 俯仰角：根据游动方向轻微抬头/低头（上下游动时鱼头朝上/朝下）
    float targetPitch = 0.0f;
    if (fabsf(f.vx) + fabsf(f.vy) > 4.0f) {
      targetPitch = atan2f(f.vy, f.vx) - (headingDir < 0 ? 3.14159265f : 0.0f);
      while (targetPitch > 3.14159265f) targetPitch -= 6.2831853f;
      while (targetPitch < -3.14159265f) targetPitch += 6.2831853f;
      if (targetPitch > 0.6f) targetPitch = 0.6f;
      if (targetPitch < -0.6f) targetPitch = -0.6f;
      targetPitch *= fminf(1.0f, fabsf(f.scaleX));  // 转身时逐渐回正
    }
    f.pitch += (targetPitch - f.pitch) * fminf(1.0f, dt * 7.0f);
    f.dir = (int8_t)headingDir;
  }

  // ---- 6.5 水母（独立环境生物，偶尔出现）----
  updateJellyfish(dt);

  // ---- 7. 气泡上升 ----
  for (int i = 0; i < BUBBLE_COUNT; i++) {
    Bubble& b = s_bubbles[i];
    b.y -= b.speed * dt;
    b.x += sinf(s_time * 2.0f + b.phase) * 5.0f * dt;
    if (b.y < -4.0f) initBubble(b, false);
    if (b.x < 4.0f) b.x = 4.0f;
    if (b.x > SCREEN_W - 4.0f) b.x = SCREEN_W - 4.0f;
  }
}

/**
 * 导出鱼群盘点信息（网页列表用）
 */
uint8_t fishGetBriefs(FishBrief* out, uint8_t maxN) {
  uint8_t n = 0;
  float maxLen = (float)fishMaxBodyPx();
  for (int i = 0; i < MAX_FISH && n < maxN; i++) {
    const Fish& f = s_fish[i];
    if (!f.active) continue;
    FishBrief& b = out[n++];
    b.id = f.id;
    b.species = f.species;
    float ratio = f.size / maxLen;
    if (ratio < 0.5f) b.stage = 0;
    else if (ratio < 0.68f) b.stage = 1;
    else b.stage = 2;
    b.lenPx = (uint8_t)(f.size + 0.5f);
    int fl = (int)(f.fullness + 0.5f);
    b.fullness = (uint8_t)(fl < 0 ? 0 : (fl > 100 ? 100 : fl));
    b.state = (f.seekPellet >= 0) ? 1 : 0;
  }
  return n;
}

// ================= 绘制部分 =================

// 用已交换字节序的颜色快速填充一行像素
static inline void fillRowRaw(int y, uint16_t rawColor, int x0, int x1) {
  if (y < 0 || y >= SCREEN_H) return;
  if (x0 < 0) x0 = 0;
  if (x1 >= SCREEN_W) x1 = SCREEN_W - 1;
  if (x0 > x1) return;
  uint16_t* row = fb + y * SCREEN_W;
  for (int x = x0; x <= x1; x++) row[x] = rawColor;
}

// 以 s×s 像素方块写入画布（颜色为正常 RGB565），用于像素风绘制
static inline void putBlock(int x, int y, int s, uint16_t color) {
  if (x < 0 || y < 0 || x + s > SCREEN_W || y + s > SCREEN_H) return;
  uint16_t raw = SWAP565(color);
  for (int yy = 0; yy < s; yy++) {
    uint16_t* row = fb + (y + yy) * SCREEN_W + x;
    for (int xx = 0; xx < s; xx++) row[xx] = raw;
  }
}

// 以 2x2 像素块写入画布（颜色已交换字节序），高频绘制路径使用
static inline void putBlockRaw(int x, int y, uint16_t raw) {
  if (x < 0 || y < 0 || x + 1 >= SCREEN_W || y + 1 >= SCREEN_H) return;
  uint16_t* r0 = fb + y * SCREEN_W + x;
  uint16_t* r1 = r0 + SCREEN_W;
  r0[0] = raw; r0[1] = raw;
  r1[0] = raw; r1[1] = raw;
}

// 以 2x2 像素块半透明写入画布（颜色为正常 RGB565，alpha 为 0~255 不透明度）
// 优化：直接用位移混合（>>8），不再每像素调用带除法的 mix565
static inline void putBlockAlpha(int x, int y, uint16_t color, uint8_t alpha) {
  if (x < 0 || y < 0 || x + 1 >= SCREEN_W || y + 1 >= SCREEN_H) return;
  uint16_t* rows[2] = {fb + y * SCREEN_W + x, fb + (y + 1) * SCREEN_W + x};
  uint16_t sr = (color >> 11) & 0x1F;
  uint16_t sg = (color >> 5) & 0x3F;
  uint16_t sb = color & 0x1F;
  uint16_t ia = (uint16_t)(255 - alpha);
  for (int ry = 0; ry < 2; ry++) {
    for (int rx = 0; rx < 2; rx++) {
      uint16_t d = SWAP565(rows[ry][rx]);  // 画布内为大端，先转回正常 RGB565
      uint16_t dr = (d >> 11) & 0x1F;
      uint16_t dg = (d >> 5) & 0x3F;
      uint16_t db = d & 0x1F;
      uint16_t r = (uint16_t)((dr * ia + sr * alpha) >> 8);
      uint16_t g = (uint16_t)((dg * ia + sg * alpha) >> 8);
      uint16_t b = (uint16_t)((db * ia + sb * alpha) >> 8);
      rows[ry][rx] = SWAP565((uint16_t)((r << 11) | (g << 5) | b));
    }
  }
}

/**
 * 像素风沙底：浅灰蓝颗粒噪点 + 顶部亮线 + 扁椭圆鹅卵石
 * 优化：颜色提前转成原始字节序，逐像素直接写入，避免每像素重复交换与函数调用
 */
static void drawSand(uint8_t murk, uint16_t murkC) {
  uint16_t lightC = RGB565(205, 214, 228);
  uint16_t midC = RGB565(158, 170, 192);
  uint16_t darkC = RGB565(112, 126, 154);
  uint16_t whiteC = RGB565(238, 244, 250);
  uint16_t pebC = RGB565(86, 104, 144);
  uint16_t pebHi = RGB565(126, 146, 186);
  uint16_t pebLo = RGB565(58, 74, 112);
  if (murk > 0) {
    uint8_t k = murk / 2;
    lightC = mix565(lightC, murkC, k);
    midC = mix565(midC, murkC, k);
    darkC = mix565(darkC, murkC, k);
    whiteC = mix565(whiteC, murkC, k);
    pebC = mix565(pebC, murkC, k);
    pebHi = mix565(pebHi, murkC, k);
    pebLo = mix565(pebLo, murkC, k);
  }
  uint16_t rLight = SWAP565(lightC), rMid = SWAP565(midC);
  uint16_t rDark = SWAP565(darkC), rWhite = SWAP565(whiteC);
  for (int y = 216; y < SCREEN_H; y++) {
    uint16_t* row = fb + y * SCREEN_W;
    uint16_t base = (y < 220) ? rLight : ((y > 232) ? rDark : rMid);
    for (int x = 0; x < SCREEN_W; x++) {
      uint32_t n = (uint32_t)(x * 37 + y * 91 + x * y * 7);
      n = (n ^ (n >> 5)) & 31;
      uint16_t c = base;
      if (n < 4) c = rWhite;
      else if (n < 12) c = rDark;
      else if (n > 25) c = rLight;
      row[x] = c;
    }
  }
  fillRowRaw(216, SWAP565(RGB565(230, 238, 246)), 0, SCREEN_W - 1);

  // 鹅卵石：蓝灰色扁椭圆，顶部带高光
  static const int16_t peb[][3] = {
      {30, 228, 7}, {64, 233, 4}, {110, 226, 8}, {150, 231, 5},
      {196, 227, 7}, {224, 234, 4}, {86, 236, 3},
  };
  uint16_t rPeb = SWAP565(pebC), rPebHi = SWAP565(pebHi), rPebLo = SWAP565(pebLo);
  for (unsigned i = 0; i < sizeof(peb) / sizeof(peb[0]); i++) {
    int cx = peb[i][0], cy = peb[i][1], rx = peb[i][2];
    int ry = (rx + 1) / 2;
    for (int dy = -ry; dy <= ry; dy++) {
      float q = 1.0f - (float)(dy * dy) / (float)(ry * ry + 1);
      if (q < 0.0f) q = 0.0f;
      int half = (int)((float)rx * sqrtf(q));
      int x0 = cx - half, x1 = cx + half;
      if (x0 < 0) x0 = 0;
      if (x1 >= SCREEN_W) x1 = SCREEN_W - 1;
      if (x0 > x1) continue;
      uint16_t c = (dy < 0) ? rPebHi : ((dy == ry) ? rPebLo : rPeb);
      uint16_t* row = fb + (cy + dy) * SCREEN_W;
      for (int x = x0; x <= x1; x++) row[x] = c;
    }
  }
}

// 确定性伪随机（同一 seed 每次得到相同布局，保证水草形态稳定不闪烁）
static inline float rnd(uint32_t n) {
  n = (n ^ 61u) ^ (n >> 16);
  n = n + (n << 3);
  n = n ^ (n >> 4);
  n = n * 0x27d4eb2du;
  n = n ^ (n >> 15);
  return (float)n * (1.0f / 4294967296.0f);
}

// ================= 水草预计算与渲染（性能优化版） =================
// 水草形态在 fishInit 中一次性算好：每根茎的摆动参数、虚线/宽度/叶片/步进决策全部预存，
// 渲染时只做查表与少量乘加，不再调用 sinf 和随机数，显著降低 C3 的每帧开销。

#define MAX_STRANDS 112
#define STRAND_MAX_ROWS 40
#define ANG_LUT_SCALE 40.743665f  // 弧度 -> 256 项正弦表下标

struct Strand {
  int16_t x0;
  uint8_t h;
  uint8_t pal;
  uint8_t startYY;
  uint8_t rows;
  float invH;
  float amp, lean, phaseI, freqI, phase2I, freq2I;
  uint8_t bits[25];  // 每行 5 位决策：跳过/宽3/叶片/叶片方向/步进3，最多 40 行
};

static Strand s_strands[MAX_STRANDS];
static uint8_t s_strandCount = 0;
static int16_t s_sinLut[256];

// 5 套水草配色：[主色, 顶部亮色, 底部暗色]（正常 RGB565）
static const uint16_t kPlantPal[5][3] = {
    {RGB565(40, 200, 232), RGB565(96, 232, 248), RGB565(24, 120, 184)},   // 0 亮青
    {RGB565(40, 216, 176), RGB565(96, 244, 204), RGB565(16, 122, 120)},   // 1 青绿
    {RGB565(48, 224, 144), RGB565(104, 248, 188), RGB565(16, 122, 80)},   // 2 翠绿
    {RGB565(30, 122, 156), RGB565(46, 156, 188), RGB565(18, 74, 104)},    // 3 后层暗青
    {RGB565(30, 138, 134), RGB565(48, 168, 160), RGB565(14, 78, 82)},     // 4 后层暗青绿
};

/**
 * 初始化 256 项正弦查找表（值域 -1024~1024）
 */
static void initSinLut() {
  for (int i = 0; i < 256; i++) {
    s_sinLut[i] = (int16_t)(sinf((float)i * 6.2831853f / 256.0f) * 1024.0f);
  }
}

// 位流写入：第 k 行 5 位决策
static inline void setDec(uint8_t* bits, int k, uint8_t v) {
  int bitPos = k * 5;
  int byteIdx = bitPos >> 3;
  int shift = bitPos & 7;
  uint16_t cur = bits[byteIdx];
  if (byteIdx + 1 < 25) cur |= (uint16_t)bits[byteIdx + 1] << 8;
  cur &= (uint16_t)~(0x1Fu << shift);
  cur |= (uint16_t)(v & 0x1F) << shift;
  bits[byteIdx] = (uint8_t)cur;
  if (byteIdx + 1 < 25) bits[byteIdx + 1] = (uint8_t)(cur >> 8);
}

// 位流读取：第 k 行 5 位决策
static inline uint8_t getDec(const uint8_t* bits, int k) {
  int bitPos = k * 5;
  int byteIdx = bitPos >> 3;
  int shift = bitPos & 7;
  uint16_t cur = bits[byteIdx];
  if (byteIdx + 1 < 25) cur |= (uint16_t)bits[byteIdx + 1] << 8;
  return (uint8_t)((cur >> shift) & 0x1F);
}

/**
 * 把一根水草茎的形态与逐行决策预计算进 s_strands
 */
static void addStrand(int x0, int h, uint8_t pal, uint32_t seed, float leanK, float wave,
                      float gap, float leaf) {
  if (h < 4 || s_strandCount >= MAX_STRANDS) return;
  if (h > 80) h = 80;
  Strand& st = s_strands[s_strandCount++];
  float phase = rnd(seed) * 6.2831853f;
  float freq = 2.0f + rnd(seed + 3u) * 2.4f;
  st.x0 = (int16_t)x0;
  st.h = (uint8_t)h;
  st.pal = pal;
  st.invH = 1.0f / (float)h;
  st.lean = (rnd(seed + 1u) - 0.5f) * leanK;
  st.amp = (1.6f + rnd(seed + 2u) * 3.6f) * wave;
  st.phaseI = phase * ANG_LUT_SCALE;
  st.freqI = freq * ANG_LUT_SCALE;
  st.phase2I = phase * 1.7f * ANG_LUT_SCALE;
  st.freq2I = freq * 2.1f * ANG_LUT_SCALE;
  st.startYY = (uint8_t)(rnd(seed + 4u) * 3.0f);
  memset(st.bits, 0, sizeof(st.bits));
  int yy = st.startYY;
  int k = 0;
  while (yy < h && k < STRAND_MAX_ROWS) {
    uint8_t b = 0;
    if (rnd(seed + 100u + (uint32_t)k * 7u) < gap) b |= 0x01;
    if (rnd(seed + 200u + (uint32_t)k * 5u) < 0.25f) b |= 0x02;
    if (rnd(seed + 300u + (uint32_t)k * 3u) < leaf) b |= 0x04;
    if (rnd(seed + 400u + (uint32_t)k) < 0.5f) b |= 0x08;
    if (rnd(seed + 500u + (uint32_t)k * 11u) < 0.35f) b |= 0x10;
    setDec(st.bits, k, b);
    yy += 2 + ((b & 0x10) ? 1 : 0);
    k++;
  }
  st.rows = (uint8_t)k;
}

// 一丛水草的定义
struct PlantCluster {
  int16_t x;
  uint8_t w;
  uint8_t h;
  uint8_t n;
  uint8_t pal;
};

/**
 * 把一丛水草的茎加入预计算列表（底部矮草丛由 3 根减为 2 根以节省性能）
 */
static void addCluster(const PlantCluster& cl, uint32_t seedBase, float leanK, float wave,
                       float gap, float leaf) {
  for (int s = 0; s < cl.n; s++) {
    uint32_t seed = (uint32_t)cl.x * 131u + (uint32_t)s * 977u + seedBase;
    float frac = ((float)s + 0.15f + rnd(seed) * 0.7f) / (float)cl.n;
    float x0 = (float)cl.x - (float)cl.w * 0.5f + frac * (float)cl.w;
    float edge = 1.0f - fabsf(frac - 0.5f) * 1.15f;
    if (edge < 0.06f) edge = 0.06f;
    float h = (float)cl.h * (0.26f + 0.74f * edge) * (0.50f + 0.70f * rnd(seed + 5u));
    addStrand((int)(x0 + 0.5f), (int)(h + 0.5f), cl.pal, seed, leanK, wave, gap, leaf);
  }
  for (int g = 0; g < 2; g++) {
    uint32_t seed = (uint32_t)cl.x * 733u + (uint32_t)g * 431u + seedBase;
    float gx = (float)cl.x - (float)cl.w * 0.5f + rnd(seed) * (float)cl.w;
    float gh = 6.0f + rnd(seed + 1u) * 11.0f;
    addStrand((int)(gx + 0.5f), (int)(gh + 0.5f), cl.pal, seed, leanK, wave, 0.08f, 0.0f);
  }
}

/**
 * 构建双层景深水草（水草方案 2）：后层暗色矮草 + 前层亮色高草
 */
static void buildPlants() {
  s_strandCount = 0;
  static const PlantCluster kBack[] = {
      {36, 32, 38, 8, 3}, {98, 36, 44, 9, 4}, {162, 32, 34, 8, 3}, {218, 30, 42, 8, 4},
  };
  for (unsigned i = 0; i < sizeof(kBack) / sizeof(kBack[0]); i++) {
    addCluster(kBack[i], 37, 0.7f, 0.9f, 0.22f, 0.10f);
  }
  static const PlantCluster kFront[] = {
      {18, 24, 66, 9, 0}, {58, 16, 30, 5, 1}, {102, 22, 78, 9, 2}, {136, 14, 24, 4, 0},
      {176, 26, 58, 9, 1}, {210, 18, 70, 8, 2}, {232, 10, 20, 3, 0},
  };
  for (unsigned i = 0; i < sizeof(kFront) / sizeof(kFront[0]); i++) {
    addCluster(kFront[i], 11, 1.0f, 1.0f, 0.15f, 0.18f);
  }
}

/**
 * 画 1 像素高的水平短线段（原始字节序颜色），用于水草虚线
 */
static inline void putSeg(int x, int y, int w, uint16_t raw) {
  if (y < 0 || y >= SCREEN_H) return;
  if (x < 0) { w += x; x = 0; }
  if (x + w > SCREEN_W) w = SCREEN_W - x;
  if (w <= 0) return;
  uint16_t* p = fb + y * SCREEN_W + x;
  if (w >= 3) { p[0] = raw; p[1] = raw; p[2] = raw; }
  else if (w == 2) { p[0] = raw; p[1] = raw; }
  else p[0] = raw;
}

/**
 * 渲染一根预计算好的水草茎
 */
static void drawStrandFrame(const Strand& st, const uint16_t palRaw[5][3], float timeI1, float timeI2) {
  const uint16_t* p = palRaw[st.pal];
  float invH = st.invH;
  float leanH = st.lean * (float)st.h * 0.22f;
  int yy = st.startYY;
  int rows = st.rows;
  for (int k = 0; k < rows; k++) {
    uint8_t d = getDec(st.bits, k);
    float t = (float)yy * invH;
    int idx1 = (int)((float)yy * st.freqI * invH + st.phaseI + timeI1) & 255;
    int idx2 = (int)((float)yy * st.freq2I * invH + st.phase2I + timeI2) & 255;
    float bend = t * (0.55f + 0.45f * t);
    float sway = ((float)s_sinLut[idx1] * st.amp + (float)s_sinLut[idx2] * 1.1f) * (1.0f / 1024.0f) * bend + leanH * t;
    int px = st.x0 + (int)(sway + (sway >= 0.0f ? 0.5f : -0.5f));
    int py = 215 - yy;
    if (!(d & 0x01)) {
      uint16_t c = (t > 0.75f) ? p[1] : ((t > 0.30f) ? p[0] : p[2]);
      int w = (d & 0x02) ? 3 : 2;
      putSeg(px - 1, py, w, c);
      if (d & 0x04) {
        int dir = (d & 0x08) ? 1 : -1;
        putSeg(px + dir * w, py - 2, 2, (t > 0.5f) ? p[1] : p[0]);
      }
    }
    yy += 2 + ((d & 0x10) ? 1 : 0);
  }
  // 顶部亮尖
  int idx1 = (int)(st.freqI + st.phaseI + timeI1) & 255;
  int idx2 = (int)(st.freq2I + st.phase2I + timeI2) & 255;
  float tipSway = ((float)s_sinLut[idx1] * st.amp + (float)s_sinLut[idx2] * 1.1f) * (1.0f / 1024.0f) + leanH;
  putSeg(st.x0 + (int)(tipSway + (tipSway >= 0.0f ? 0.5f : -0.5f)), 215 - st.h, 1, p[1]);
}

/**
 * 每帧绘制全部水草（使用预计算数据 + 正弦查表）
 */
static void drawPlants(uint8_t murk, uint16_t murkC) {
  uint16_t palRaw[5][3];
  for (int i = 0; i < 5; i++) {
    for (int j = 0; j < 3; j++) {
      uint16_t c = kPlantPal[i][j];
      if (murk > 0) c = mix565(c, murkC, murk / 2);
      palRaw[i][j] = SWAP565(c);
    }
  }
  float timeI1 = s_time * 1.25f * ANG_LUT_SCALE;
  float timeI2 = s_time * 1.7f * ANG_LUT_SCALE;
  for (int i = 0; i < s_strandCount; i++) {
    drawStrandFrame(s_strands[i], palRaw, timeI1, timeI2);
  }
}

/**
 * 亮青色空心圆环气泡
 */
static void drawBubbles() {
  for (int i = 0; i < BUBBLE_COUNT; i++) {
    const Bubble& b = s_bubbles[i];
    int cx = (int)b.x, cy = (int)b.y;
    int r = (int)(b.r + 0.5f);
    if (r < 2) r = 2;
    gfxCircle(cx, cy, r, RGB565(64, 208, 250));
    if (r >= 3) gfxCircle(cx, cy, r - 1, RGB565(24, 136, 196));
    gfxPixel(cx - r / 2, cy - r / 2, RGB565(210, 246, 255));
  }
}

/**
 * 绘制鱼缸顶部水面：暗色水面上方区域 + 发光水面线 + 波光
 * 水面始终垂直于重力方向：读取 MPU6050 在屏幕平面内的重力分量计算倾斜斜率，
 * 再叠加两层动态正弦波浪；传感器离线或数据异常时保持水平
 */
static void drawWaterSurface() {
  const int baseY = 26;  // 水面基准高度（屏幕 y）

  // 屏幕平面内重力方向（向右/向下为正），斜率 = -gx/gy（水面垂直于重力）
  float gx = 0.0f, gy = 1.0f;
  if (!motionGetTilt(&gx, &gy) || fabsf(gy) < 0.35f) {
    gx = 0.0f;
    gy = 1.0f;
  }
  float slope = gx / gy;
  if (slope > 0.40f) slope = 0.40f;    // 限制最大倾斜约 ±22°
  if (slope < -0.40f) slope = -0.40f;

  // 颜色预转换为画布字节序
  const uint16_t airRaw = SWAP565(RGB565(2, 5, 12));        // 水面上方暗色空气层
  const uint16_t lineRaw = SWAP565(RGB565(116, 220, 246));  // 水面线
  const uint16_t crestRaw = SWAP565(RGB565(210, 246, 255)); // 波峰高光
  const uint16_t glowRaw = SWAP565(RGB565(42, 132, 182));   // 水面下沿波光
  const uint16_t glow2Raw = SWAP565(RGB565(16, 64, 102));   // 更深一层的波光

  int cx = SCREEN_W / 2;
  int t1 = (int)(s_time * 2.2f * ANG_LUT_SCALE);
  int t2 = (int)(s_time * 3.3f * ANG_LUT_SCALE);

  for (int x = 0; x < SCREEN_W; x++) {
    // 倾斜偏移：水面线斜率 = -slope，左中右随倾斜升降
    float tiltY = -slope * (float)(x - cx);
    // 波浪：两条不同频率的正弦叠加（复用正弦查找表）
    int i1 = (x * 3 + t1) & 255;
    int i2 = (x * 5 + t2) & 255;
    float wave = (float)(s_sinLut[i1] + s_sinLut[i2]) * (1.5f / 1024.0f);
    float fy = (float)baseY + tiltY + wave;
    int sy = (int)(fy + (fy >= 0.0f ? 0.5f : -0.5f));
    if (sy < 2) sy = 2;
    if (sy > 70) sy = 70;

    // 水面上方：暗色空气区
    for (int y = 0; y < sy; y++) {
      fb[y * SCREEN_W + x] = airRaw;
    }
    // 水面线（波峰处更亮）
    fb[sy * SCREEN_W + x] = (wave > 1.0f) ? crestRaw : lineRaw;
    // 水面下沿两行波光
    if (sy + 1 < SCREEN_H) fb[(sy + 1) * SCREEN_W + x] = glowRaw;
    if (sy + 2 < SCREEN_H) fb[(sy + 2) * SCREEN_W + x] = glow2Raw;
  }
}

// 鱼身区域网格缓存（96x96 足够覆盖最大体型），每帧每条鱼只算一次区域，避免四邻域重复计算
#define FISH_GRID_W 96
static int8_t s_fishGrid[FISH_GRID_W * FISH_GRID_W];
static int8_t s_colTop[FISH_GRID_W];  // 每列鱼身区域最上/最下格（供骨板、分色定位）
static int8_t s_colBot[FISH_GRID_W];
static float s_colSway[FISH_GRID_W]; // 中华鲟每列身体摆动偏移（单位：方块）
// 水母旋转后的逐列 / 逐行像素偏移预计算（避免逐格重复三角函数与乘法）
static float s_jellyColX[JELLY_GRID_W];
static float s_jellyColY[JELLY_GRID_W];
static float s_jellyRowX[JELLY_GRID_H];
static float s_jellyRowY[JELLY_GRID_H];

/**
 * 转身正视图/后视图：横向压缩到接近 0 时，用正对/背对镜头的鱼身保持厚度感
 * front=true 正视图（面向观众，有两只眼睛）；front=false 后视图（背对观众，身后展开扇形尾鳍，无眼睛）
 */
static void drawFishTurnView(float cx, float cy, float A, float B,
                             uint16_t mainC, uint16_t lightC, uint16_t stripeC, bool front) {
  (void)A;
  const int BLK = 2;
  float hw = B * 0.62f;   // 鱼身半宽（方块）
  if (hw < 2.0f) hw = 2.0f;
  float hh = B * 1.05f;   // 鱼身半高（方块）
  if (hh < 3.0f) hh = 3.0f;
  int rangeX = (int)ceilf(hw * 1.7f) + 1;
  int rangeY = (int)ceilf(hh * 1.5f) + 1;
  float invHw = 1.0f / hw, invHh = 1.0f / hh;

  // 部位判定：0 外部 / 1 身体 / 2 尾鳍（仅后视图） / 3 鳍
  auto region = [&](int bx, int by) -> uint8_t {
    float ex = (float)bx * invHw, ey = (float)by * invHh;
    if (ex * ex + ey * ey <= 1.0f) return 1;
    // 顶部背鳍小冠
    if (fabsf((float)bx) <= hw * 0.55f && (float)by < -hh * 0.72f && (float)by >= -hh * 1.28f) return 3;
    // 左右对称胸鳍/腹鳍
    if ((float)by >= -hh * 0.1f && (float)by <= hh * 0.5f) {
      float finW = hw * (1.0f + 0.55f * (1.0f - ((float)by + hh * 0.1f) / (hh * 0.6f)));
      if (fabsf((float)bx) > hw * 0.72f && fabsf((float)bx) <= finW) return 3;
    }
    if (!front) {
      // 后视图：身体后方展开的扇形尾鳍
      float tw = hw * 1.25f * (1.0f - fabsf((float)by) / (hh * 1.18f));
      if (tw > 0.0f && fabsf((float)bx) <= tw) return 2;
    }
    return 0;
  };

  // 局部方块坐标 -> 屏幕像素（对齐到偶数像素）
  auto place = [&](int bx, int by, int& px, int& py) {
    px = iround(cx + (float)bx * BLK) & ~1;
    py = iround(cy + (float)by * BLK) & ~1;
  };

  // 后视图先画尾巴，再画身体与鳍覆盖其上
  for (int pass = 0; pass < 2; pass++) {
    for (int by = -rangeY; by <= rangeY; by++) {
      for (int bx = -rangeX; bx <= rangeX; bx++) {
        uint8_t reg = region(bx, by);
        if (reg == 0) continue;
        if (pass == 0 && (front || reg != 2)) continue;
        if (pass == 1 && reg == 2) continue;
        bool edge = region(bx + 1, by) == 0 || region(bx - 1, by) == 0 ||
                    region(bx, by + 1) == 0 || region(bx, by - 1) == 0;
        int px, py;
        place(bx, by, px, py);
        if (pass == 0) {
          // 后视图尾巴：半透明 + 明暗条纹 + 霓虹描边
          if (edge) putBlockRaw(px, py, SWAP565(mainC));
          else {
            uint16_t c = (((bx + by) & 1) == 0) ? stripeC : mainC;
            putBlockAlpha(px, py, c, 85);
          }
        } else if (edge) {
          uint16_t ec = (((bx + by) & 3) == 0) ? lightC : mainC;
          putBlockRaw(px, py, SWAP565(ec));
        } else if (reg == 1) {
          float ey = (float)by * invHh;
          uint16_t c;
          uint8_t alpha;
          if (ey < -0.25f) { c = lightC; alpha = 80; }
          else if (ey > 0.35f) { c = stripeC; alpha = 100; }
          else { c = mainC; alpha = 82; }
          if (fabsf((float)bx) <= 0.5f && fabsf(ey) < 0.7f) { c = lightC; alpha = 125; }
          putBlockAlpha(px, py, c, alpha);
        } else {
          putBlockAlpha(px, py, stripeC, 65);
        }
      }
    }
  }

  if (front) {
    // 正视图：左右对称两只眼睛（2x2 白色眼白 + 1 像素深色瞳孔）
    int exB = iround(hw * 0.42f);
    if (exB < 1) exB = 1;
    int eyB = iround(-hh * 0.32f);
    uint16_t whiteC = RGB565(248, 251, 255);
    uint16_t pupilC = RGB565(10, 12, 20);
    for (int side = -1; side <= 1; side += 2) {
      int px, py;
      place(side * exB, eyB, px, py);
      putBlockRaw(px, py, SWAP565(whiteC));
      int ppx = px + (side > 0 ? 0 : 1);
      int ppy = py + 1;
      if ((unsigned)ppx < (unsigned)SCREEN_W && (unsigned)ppy < (unsigned)SCREEN_H) {
        fb[ppy * SCREEN_W + ppx] = SWAP565(pupilC);
      }
    }
    // 小嘴：中央下方一条短横线
    int mpx, mpy;
    place(0, iround(hh * 0.5f), mpx, mpy);
    for (int xx = mpx - 1; xx <= mpx + 1; xx++) {
      if ((unsigned)xx < (unsigned)SCREEN_W && (unsigned)mpy < (unsigned)SCREEN_H) {
        fb[mpy * SCREEN_W + xx] = SWAP565(mainC);
      }
    }
  }
}

/**
 * 计算尾鳍摆动在局部 y 方向的偏移（单位：方块），u=0 尾根、u=1 尾尖
 * 与原有霓虹鱼一致：正弦查表 + 随距离平方放大摆幅，尾巴越靠尖摆得越明显
 */
static inline float fishTailSway(float phase, float u, float amp) {
  int idx = ((int)((phase - u * 2.6f) * ANG_LUT_SCALE)) & 255;
  return (float)s_sinLut[idx] * (1.0f / 1024.0f) * amp * u * u;
}

/**
 * 判断点 (px, py) 是否落在胶囊形（带圆头、由粗到细的线段）内，
 * 用于中华鲟尾鳍：让尾柄和上下尾叶都有足够厚度，末端圆润不尖细
 */
static inline bool inCapsule(float px, float py, float ax, float ay, float bx, float by,
                             float r0, float r1) {
  float dx = bx - ax, dy = by - ay;
  float len2 = dx * dx + dy * dy;
  float t = 0.0f;
  if (len2 > 0.0001f) {
    t = ((px - ax) * dx + (py - ay) * dy) / len2;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
  }
  float cx = ax + dx * t, cy = ay + dy * t;
  float dist2 = (px - cx) * (px - cx) + (py - cy) * (py - cy);
  float r = r0 + (r1 - r0) * t;
  return dist2 <= r * r;
}

/**
 * 判断点 (px, py) 是否落在三角形内（用于新鱼种的尾鳍/鳍片区域判定）
 */
static inline bool inTri(float px, float py,
                         float ax, float ay, float bx, float by, float cx, float cy) {
  float d1 = (px - bx) * (ay - by) - (ax - bx) * (py - by);
  float d2 = (px - cx) * (by - cy) - (bx - cx) * (py - cy);
  float d3 = (px - ax) * (cy - ay) - (cx - ax) * (py - ay);
  bool hasNeg = (d1 < 0.0f) || (d2 < 0.0f) || (d3 < 0.0f);
  bool hasPos = (d1 > 0.0f) || (d2 > 0.0f) || (d3 > 0.0f);
  return !(hasNeg && hasPos);
}

/**
 * 绘制中华鲟（固定灰橄榄配色）：长楔形吻、背部/体侧/腹部浅色骨板、
 * 上叶细长的歪尾、大胸鳍与靠近尾部的小背鳍，吻下两条短须
 * 区域网格与其他鱼一致：1 鱼身/吻部，2 尾鳍，3 鳍/须
 */
static void drawSturgeon(const Fish& f) {
  const int BLK = 2;
  float sx = f.scaleX;
  int dir = (sx >= 0.0f) ? 1 : -1;
  float widthScale = fabsf(sx);
  if (widthScale < 0.12f) widthScale = 0.12f;
  float cx = f.x;
  float cy = f.y + sinf(f.phase) * 0.7f;
  float cosP = cosf(f.pitch), sinP = sinf(f.pitch);

  float A = f.size / (2.0f * BLK);
  if (A < 4.0f) A = 4.0f;
  float B = A * 0.28f;
  if (B < 2.0f) B = 2.0f;
  // 横向拉长系数：保持粗细不变，让中华鲟身体更修长
  float L = A * 1.22f;
  // 仅拉长中段身体：鱼身椭圆加长，头/尾整体向外平移保持各自形状不变
  float bodyRx = 0.98f * L;
  float endShift = bodyRx - 0.78f * L;

  // 固定配色（正常 RGB565，写入前统一转字节序）
  static const uint16_t rawOutMain = SWAP565(RGB565(185, 189, 156));
  static const uint16_t rawOutLight = SWAP565(RGB565(242, 238, 212));
  static const uint16_t rawBodyTop = SWAP565(RGB565(100, 104, 69));
  static const uint16_t rawBodyMid = SWAP565(RGB565(63, 75, 59));
  static const uint16_t rawBodyBelly = SWAP565(RGB565(139, 143, 118));
  static const uint16_t rawBodyBand = SWAP565(RGB565(88, 98, 74));
  static const uint16_t rawScuteD = SWAP565(RGB565(239, 233, 207));
  static const uint16_t rawScuteL = SWAP565(RGB565(214, 214, 184));
  static const uint16_t rawScuteV = SWAP565(RGB565(154, 163, 131));
  static const uint16_t rawTailA = SWAP565(RGB565(58, 69, 54));
  static const uint16_t rawTailB = SWAP565(RGB565(42, 53, 41));
  static const uint16_t rawFinA = SWAP565(RGB565(54, 66, 49));
  static const uint16_t rawFinB = SWAP565(RGB565(40, 51, 39));
  static const uint16_t rawWhite = SWAP565(RGB565(248, 251, 255));
  static const uint16_t rawPupil = SWAP565(RGB565(10, 12, 20));

  // 转身到接近正对/背对镜头时复用通用正视图，避免鱼身变成一条细线
  if (widthScale < 0.35f) {
    uint16_t mainC = RGB565(100, 104, 69);
    uint16_t lightC = RGB565(220, 218, 190);
    uint16_t stripeC = RGB565(139, 143, 118);
    drawFishTurnView(cx, cy, A, B, mainC, lightC, stripeC, f.wantDir < 0);
    return;
  }

  auto place = [&](int bx, int by, int& px, int& py) {
    float lx = (float)bx * BLK * widthScale;
    float ly = (float)by * BLK;
    px = iround(cx + lx * cosP - ly * sinP) & ~1;
    py = iround(cy + lx * sinP + ly * cosP) & ~1;
  };

  int range = (int)ceilf(A * 2.15f) + 2;
  if (range > 44) range = 44;
  int off = range + 1;
  int gsize = 2 * range + 3;
  for (int gy = 0; gy < gsize; gy++) {
    memset(&s_fishGrid[gy * FISH_GRID_W], 0, (size_t)gsize);
  }

  // 尾鳍摆动幅度（方块）：中华鲟尾巴较长，摆幅稍大
  float tailAmp = 1.8f + A * 0.20f;
  // 身体轻微扭动幅度（方块）：头部几乎不摆，向躯干后段逐渐增大
  float bodyAmp = 0.45f + A * 0.05f;

  // 仅遍历鱼体实际占用的紧凑矩形区域（含尾鳍摆动范围），大幅减少逐格判断开销
  int byLim = (int)ceilf(0.76f * A + tailAmp + bodyAmp * 1.3f) + 1;
  if (byLim > range) byLim = range;
  int bxLo, bxHi;
  if (dir > 0) {
    bxLo = (int)floorf(-1.64f * L);
    bxHi = (int)ceilf(1.62f * L);
  } else {
    bxLo = (int)floorf(-1.62f * L);
    bxHi = (int)ceilf(1.64f * L);
  }
  if (bxLo < -range) bxLo = -range;
  if (bxHi > range) bxHi = range;
  for (int bx = -range; bx <= range; bx++) {
    s_colTop[off + bx] = -1;
    s_colBot[off + bx] = -1;
  }

  // 预计算每列的身体摆动偏移（只依赖列 bx，避免逐格重复查表）：
  // 沿鱼身从吻尖到尾柄形成轻微的游动波浪，头部几乎不动，躯干越靠后摆幅越大
  float headX = 1.38f * L + endShift;
  float tailRootX = -0.92f * L - endShift;
  float bodyLen = headX - tailRootX;
  if (bodyLen < 0.01f) bodyLen = 0.01f;
  for (int bx = -range; bx <= range; bx++) {
    float xr = (float)bx * (float)dir;
    float s = (headX - xr) / bodyLen;
    if (s < 0.0f) s = 0.0f;
    if (s > 1.12f) s = 1.12f;
    int idx = ((int)((f.phase - s * 2.6f) * ANG_LUT_SCALE)) & 255;
    s_colSway[off + bx] = (float)s_sinLut[idx] * (1.0f / 1024.0f) * bodyAmp * s * s;
  }

  // 区域网格：鱼身椭圆 + 长楔形吻 + 歪尾两叶 + 背鳍/胸鳍/腹鳍（横向按 L 拉长）
  for (int by = -byLim; by <= byLim; by++) {
    int rowIdx = (by + off) * FISH_GRID_W + off;
    float y = (float)by;
    for (int bx = bxLo; bx <= bxHi; bx++) {
      float xr = (float)bx * (float)dir;
      // 身体整体沿预计算的波浪做轻微上下偏移（头部几乎为 0）
      float ys = y - s_colSway[off + bx];
      uint8_t reg = 0;
      // 身体粗细按参考图调整：靠头部/背部更粗，越靠近尾部越细；
      // 背部（ys<0）比腹部更厚一些，形成背部较宽的流线体型
      float ex = (xr + 0.05f * L) / bodyRx;
      bool inBody = false;
      if (ex > -1.0f && ex < 1.0f) {
        float shape = sqrtf(1.0f - ex * ex);
        float frontBias = 1.0f + 0.32f * ex;  // ex>0 靠头更粗，ex<0 靠尾更细
        float half = (ys < 0.0f) ? (B * shape * 1.12f * frontBias)
                                 : (B * shape * 0.90f * frontBias);
        if (fabsf(ys) <= half) inBody = true;
      }
      if (inBody) {
        reg = 1;
      } else {
        // 头部（长吻）整体向右平移 endShift，形状不变
        float hx = xr - endShift;
        if (hx >= 0.50f * L && hx <= 1.38f * L) {
          float t = (hx - 0.50f * L) / (0.88f * L);
          float yc = -0.45f * B * t;
          float hh = B * (0.80f - 0.55f * t);
          if (fabsf(ys - yc) <= hh) reg = 1;
        }
      }
      if (reg == 0) {
        // 尾部整体向左平移 endShift，形状不变；尾鳍在身体摆动之上再随相位摆动
        float tx = xr + endShift;
        // 只有落在尾部横向范围内的格子才做摆动和胶囊判断
        if (tx <= -0.45f * L && tx >= -1.64f * L) {
          float yt = ys;
          float ut = (-tx - 0.45f * L) / (0.90f * L);
          if (ut > 1.0f) ut = 1.0f;
          yt -= fishTailSway(f.phase, ut, tailAmp);
          bool inTail =
              inCapsule(tx, yt, -0.62f * L, -0.06f * A, -1.30f * L, -0.62f * A, 0.22f * A, 0.095f * A) ||
              inCapsule(tx, yt, -0.60f * L, 0.10f * A, -1.10f * L, 0.38f * A, 0.18f * A, 0.08f * A) ||
              inCapsule(tx, yt, -0.55f * L, 0.00f, -0.92f * L, -0.02f * A, 0.21f * A, 0.145f * A);
          if (inTail) reg = 2;  // 尾鳍（尾柄与上下尾叶）
        }
        if (reg == 0) {
          if (xr >= -0.72f * L && xr <= -0.28f * L &&
              inTri(xr, ys, -0.72f * L, -0.80f * B, -0.60f * L, -2.30f * B, -0.28f * L, -0.75f * B)) {
            reg = 3;  // 背鳍（略微向头部方向前移）
          } else if (xr >= -0.14f * L && xr <= 0.35f * L &&
                     inTri(xr, ys, 0.35f * L, 0.55f * B, -0.14f * L, 2.50f * B, -0.10f * L, 0.50f * B)) {
            reg = 3;  // 大胸鳍
          } else if (xr >= -0.60f * L && xr <= -0.30f * L &&
                     inTri(xr, ys, -0.60f * L, 0.75f * B, -0.45f * L, 2.00f * B, -0.30f * L, 0.80f * B)) {
            reg = 3;  // 腹鳍
          }
        }
      }
      if (reg) {
        s_fishGrid[rowIdx + bx] = (int8_t)reg;
        if (reg == 1) {  // 边填充边记录每列鱼身上下边界，省去额外扫描
          if (s_colTop[off + bx] < 0) s_colTop[off + bx] = (int8_t)by;
          s_colBot[off + bx] = (int8_t)by;
        }
      }
    }
  }
  const int barbelCols[2] = {iround(0.97f * L + endShift), iround(1.15f * L + endShift)};
  for (int k = 0; k < 2; k++) {
    int bx = barbelCols[k] * dir;
    if (bx < -range || bx > range) continue;
    int b = s_colBot[off + bx];
    if (b >= 0 && b + 1 <= range) {
      int idx = (b + 1 + off) * FISH_GRID_W + off + bx;
      if (s_fishGrid[idx] == 0) s_fishGrid[idx] = 3;
    }
  }

  // 渲染：描边 + 骨板 + 背暗腹浅鱼身 + 暖灰尾鳍/鳍片
  for (int by = -byLim; by <= byLim; by++) {
    int rowIdx = (by + off) * FISH_GRID_W + off;
    for (int bx = bxLo; bx <= bxHi; bx++) {
      int idx = rowIdx + bx;
      uint8_t reg = (uint8_t)s_fishGrid[idx];
      if (reg == 0) continue;
      bool edge = (s_fishGrid[idx - 1] == 0) || (s_fishGrid[idx + 1] == 0) ||
                  (s_fishGrid[idx - FISH_GRID_W] == 0) || (s_fishGrid[idx + FISH_GRID_W] == 0);
      int px, py;
      place(bx, by, px, py);
      int key = bx * dir + 256;
      uint16_t raw;
      if (edge) {
        raw = ((key + by) & 3) == 0 ? rawOutLight : rawOutMain;
      } else if (reg == 1) {
        int ty = s_colTop[off + bx], bot = s_colBot[off + bx];
        float mid = (ty + bot) * 0.5f;
        float half = (bot - ty) * 0.5f;
        if (half < 1.0f) half = 1.0f;
        float ey = ((float)by - mid) / half;
        float xrB = (float)(bx * dir);
        bool scuteZone = (xrB >= (-0.05f * L - bodyRx + 0.06f * L) && xrB <= (0.50f * L + endShift));
        if (scuteZone && by == ty + 1 && (key & 1) == 0) {
          raw = rawScuteD;
        } else if (scuteZone && by == iround(mid) && by > ty + 1 && by < bot && (key & 1) == 0) {
          raw = rawScuteL;
        } else if (scuteZone && by == bot - 1 && by > ty + 1 && by < iround(mid) && (key % 3) == 0) {
          raw = rawScuteV;
        } else {
          if (ey < -0.28f) raw = rawBodyTop;
          else if (ey > 0.42f) raw = rawBodyBelly;
          else raw = rawBodyMid;
          if ((key % 4) == 1 && fabsf(ey) < 0.72f) raw = rawBodyBand;
        }
      } else if (reg == 2) {
        raw = ((key + by) % 3) == 0 ? rawTailA : rawTailB;
      } else {
        raw = ((key + by) & 1) == 0 ? rawFinA : rawFinB;
      }
      putBlockRaw(px, py, raw);
    }
  }

  // 眼睛：靠近吻基部，2x2 白色眼白 + 深色瞳孔
  int eBase = iround(L * 0.55f + endShift) * dir;
  int eyeBy = iround(-B * 0.35f);
  int ex[4], ey2[4];
  place(eBase, eyeBy, ex[0], ey2[0]);
  place(eBase + dir, eyeBy, ex[1], ey2[1]);
  place(eBase, eyeBy + 1, ex[2], ey2[2]);
  place(eBase + dir, eyeBy + 1, ex[3], ey2[3]);
  putBlockRaw(ex[0], ey2[0], rawWhite);
  putBlockRaw(ex[1], ey2[1], rawWhite);
  putBlockRaw(ex[2], ey2[2], rawWhite);
  putBlockRaw(ex[3], ey2[3], rawPupil);
}

/**
 * 绘制小丑鱼（固定橙底白环纹配色）：圆润椭圆鱼身、三条带深色边的白环纹、
 * 扇形圆尾、圆顶背鳍与小腹鳍
 * 区域网格：1 鱼身，2 尾鳍，3 鳍
 */
static void drawClown(const Fish& f) {
  const int BLK = 2;
  float sx = f.scaleX;
  int dir = (sx >= 0.0f) ? 1 : -1;
  float widthScale = fabsf(sx);
  if (widthScale < 0.12f) widthScale = 0.12f;
  float cx = f.x;
  float cy = f.y + sinf(f.phase) * 0.7f;
  float cosP = cosf(f.pitch), sinP = sinf(f.pitch);

  float A = f.size / (2.0f * BLK);
  if (A < 4.0f) A = 4.0f;
  float B = A * 0.52f;
  if (B < 2.0f) B = 2.0f;

  static const uint16_t rawOutMain = SWAP565(RGB565(255, 227, 176));
  static const uint16_t rawOutLight = SWAP565(RGB565(255, 248, 230));
  static const uint16_t rawBodyTop = SWAP565(RGB565(255, 122, 31));
  static const uint16_t rawBodyMid = SWAP565(RGB565(255, 140, 42));
  static const uint16_t rawBodyBelly = SWAP565(RGB565(255, 178, 92));
  static const uint16_t rawBodyStripe = SWAP565(RGB565(255, 157, 60));
  static const uint16_t rawBandWhite = SWAP565(RGB565(247, 243, 230));
  static const uint16_t rawBandBorder = SWAP565(RGB565(42, 26, 18));
  static const uint16_t rawTailA = SWAP565(RGB565(224, 106, 28));
  static const uint16_t rawTailB = SWAP565(RGB565(255, 143, 51));
  static const uint16_t rawFinA = SWAP565(RGB565(217, 95, 24));
  static const uint16_t rawFinB = SWAP565(RGB565(255, 132, 38));
  static const uint16_t rawWhite = SWAP565(RGB565(248, 251, 255));
  static const uint16_t rawPupil = SWAP565(RGB565(10, 12, 20));

  if (widthScale < 0.35f) {
    uint16_t mainC = RGB565(255, 140, 42);
    uint16_t lightC = RGB565(255, 248, 230);
    uint16_t stripeC = RGB565(224, 106, 28);
    drawFishTurnView(cx, cy, A, B, mainC, lightC, stripeC, f.wantDir < 0);
    return;
  }

  auto place = [&](int bx, int by, int& px, int& py) {
    float lx = (float)bx * BLK * widthScale;
    float ly = (float)by * BLK;
    px = iround(cx + lx * cosP - ly * sinP) & ~1;
    py = iround(cy + lx * sinP + ly * cosP) & ~1;
  };

  int range = (int)ceilf(A * 1.78f) + 1;
  if (range > 44) range = 44;
  int off = range + 1;
  int gsize = 2 * range + 3;
  for (int gy = 0; gy < gsize; gy++) {
    memset(&s_fishGrid[gy * FISH_GRID_W], 0, (size_t)gsize);
  }

  // 尾鳍摆动幅度（方块）
  float tailAmp = 1.4f + A * 0.16f;

  // 仅遍历鱼体实际占用的紧凑矩形区域（含尾鳍摆动范围），减少逐格判断开销
  float yNeed = 0.54f * A + tailAmp;
  if (yNeed < 0.96f * A) yNeed = 0.96f * A;
  int byLim = (int)ceilf(yNeed) + 1;
  if (byLim > range) byLim = range;
  int bxLo, bxHi;
  if (dir > 0) {
    bxLo = (int)floorf(-1.72f * A);
    bxHi = (int)ceilf(1.04f * A);
  } else {
    bxLo = (int)floorf(-1.04f * A);
    bxHi = (int)ceilf(1.72f * A);
  }
  if (bxLo < -range) bxLo = -range;
  if (bxHi > range) bxHi = range;

  // 区域网格：椭圆鱼身 + 圆扇形小尾鳍 + 背鳍 + 腹鳍
  for (int by = -byLim; by <= byLim; by++) {
    int rowIdx = (by + off) * FISH_GRID_W + off;
    float y = (float)by;
    for (int bx = bxLo; bx <= bxHi; bx++) {
      float xr = (float)bx * (float)dir;
      uint8_t reg = 0;
      float ex = xr / A;
      float ey = y / B;
      if (ex * ex + ey * ey <= 1.0f) {
        reg = 1;
      } else if (xr >= -1.70f * A && xr <= -0.80f * A) {
        float u = (-xr - 0.80f * A) / (0.90f * A);
        if (u < 0.0f) u = 0.0f;
        if (u > 1.0f) u = 1.0f;
        // 只缩小尾巴尺寸，保持原有圆扇形比例（整体约缩为原来的 0.72 倍）
        float halfH = A * (0.32f + 0.22f * (1.0f - fabsf(u * 2.0f - 1.0f)));
        // 尾巴随游动相位左右摆动
        float wy = y - fishTailSway(f.phase, u, tailAmp);
        if (fabsf(wy) <= halfH) reg = 2;
      }
      if (reg == 0 && xr > -0.74f * A && xr < 0.68f * A) {
        float q = (xr - 0.02f * A) / (0.68f * A);
        if (fabsf(q) < 1.0f) {
          float extra = 0.42f * A * (1.0f - q * q);
          if (y < -B * 0.55f && y >= -(B + extra)) reg = 3;  // 圆顶背鳍
        }
      }
      if (reg == 0 && xr >= -0.50f * A && xr <= -0.06f * A &&
          inTri(xr, y, -0.48f * A, 0.75f * B, -0.30f * A, 1.55f * B, -0.08f * A, 0.85f * B)) {
        reg = 3;  // 腹鳍
      }
      if (reg) s_fishGrid[rowIdx + bx] = (int8_t)reg;
    }
  }

  // 渲染：奶油色描边 + 三条带深色边的白环纹 + 橙色渐变鱼身
  const float bandC[3] = {0.50f * A, -0.26f * A, -0.92f * A};
  float hw = A * 0.13f;
  if (hw < 0.55f) hw = 0.55f;
  float hb = A * 0.24f;
  if (hb < 1.05f) hb = 1.05f;
  for (int by = -byLim; by <= byLim; by++) {
    int rowIdx = (by + off) * FISH_GRID_W + off;
    for (int bx = bxLo; bx <= bxHi; bx++) {
      int idx = rowIdx + bx;
      uint8_t reg = (uint8_t)s_fishGrid[idx];
      if (reg == 0) continue;
      bool edge = (s_fishGrid[idx - 1] == 0) || (s_fishGrid[idx + 1] == 0) ||
                  (s_fishGrid[idx - FISH_GRID_W] == 0) || (s_fishGrid[idx + FISH_GRID_W] == 0);
      int px, py;
      place(bx, by, px, py);
      int key = bx * dir + 256;
      uint16_t raw;
      if (edge) {
        raw = ((key + by) & 3) == 0 ? rawOutLight : rawOutMain;
      } else if (reg == 1) {
        float ey = (float)by / B;
        float xb = (float)(bx * dir) + (float)by * 0.16f;
        bool white = false, border = false;
        for (int c = 0; c < 3; c++) {
          float d = fabsf(xb - bandC[c]);
          if (d <= hw) { white = true; break; }
          if (d <= hb) border = true;
        }
        if (white) raw = rawBandWhite;
        else if (border) raw = rawBandBorder;
        else {
          if (ey < -0.30f) raw = rawBodyTop;
          else if (ey > 0.42f) raw = rawBodyBelly;
          else raw = rawBodyMid;
          if ((key % 5) == 0 && fabsf(ey) < 0.60f) raw = rawBodyStripe;
        }
      } else if (reg == 2) {
        raw = ((key + by) % 3) == 0 ? rawTailA : rawTailB;
      } else {
        raw = ((key + by) & 1) == 0 ? rawFinA : rawFinB;
      }
      putBlockRaw(px, py, raw);
    }
  }

  // 眼睛：位于头部白环纹前方
  int eBase = iround(A * 0.76f) * dir;
  int eyeBy = iround(-B * 0.32f);
  int ex[4], ey2[4];
  place(eBase, eyeBy, ex[0], ey2[0]);
  place(eBase + dir, eyeBy, ex[1], ey2[1]);
  place(eBase, eyeBy + 1, ex[2], ey2[2]);
  place(eBase + dir, eyeBy + 1, ex[3], ey2[3]);
  putBlockRaw(ex[0], ey2[0], rawWhite);
  putBlockRaw(ex[1], ey2[1], rawWhite);
  putBlockRaw(ex[2], ey2[2], rawWhite);
  putBlockRaw(ex[3], ey2[3], rawPupil);
}

/**
 * 绘制河豚（固定黄褐配色）：接近圆形的鼓胀鱼身、浅色腹部、背腹小刺、
 * 小尾鳍与大眼小嘴；区域网格：1 鱼身，2 尾鳍，3 鳍，4 小刺
 */
static void drawPuffer(const Fish& f) {
  const int BLK = 2;
  float sx = f.scaleX;
  int dir = (sx >= 0.0f) ? 1 : -1;
  float widthScale = fabsf(sx);
  if (widthScale < 0.12f) widthScale = 0.12f;
  float cx = f.x;
  float cy = f.y + sinf(f.phase) * 0.7f;
  float cosP = cosf(f.pitch), sinP = sinf(f.pitch);

  float A = f.size / (2.0f * BLK);
  if (A < 4.0f) A = 4.0f;
  float Rx = A * 0.92f;
  float Ry = A * 0.84f;

  static const uint16_t rawOutMain = SWAP565(RGB565(232, 210, 154));
  static const uint16_t rawOutLight = SWAP565(RGB565(255, 246, 216));
  static const uint16_t rawTop = SWAP565(RGB565(199, 165, 90));
  static const uint16_t rawTopSpot = SWAP565(RGB565(125, 102, 54));
  static const uint16_t rawMid = SWAP565(RGB565(181, 148, 78));
  static const uint16_t rawMidSpot = SWAP565(RGB565(138, 112, 56));
  static const uint16_t rawBelly = SWAP565(RGB565(236, 220, 178));
  static const uint16_t rawBellyShade = SWAP565(RGB565(223, 205, 162));
  static const uint16_t rawTailA = SWAP565(RGB565(169, 122, 52));
  static const uint16_t rawTailB = SWAP565(RGB565(211, 160, 82));
  static const uint16_t rawFinA = SWAP565(RGB565(201, 149, 70));
  static const uint16_t rawFinB = SWAP565(RGB565(179, 136, 62));
  static const uint16_t rawSpike = SWAP565(RGB565(248, 239, 214));
  static const uint16_t rawWhite = SWAP565(RGB565(248, 251, 255));
  static const uint16_t rawPupil = SWAP565(RGB565(10, 12, 20));
  static const uint16_t rawMouth1 = SWAP565(RGB565(74, 58, 32));
  static const uint16_t rawMouth2 = SWAP565(RGB565(44, 34, 19));

  if (widthScale < 0.35f) {
    uint16_t mainC = RGB565(197, 165, 90);
    uint16_t lightC = RGB565(255, 246, 216);
    uint16_t stripeC = RGB565(181, 148, 78);
    drawFishTurnView(cx, cy, A, Ry, mainC, lightC, stripeC, f.wantDir < 0);
    return;
  }

  auto place = [&](int bx, int by, int& px, int& py) {
    float lx = (float)bx * BLK * widthScale;
    float ly = (float)by * BLK;
    px = iround(cx + lx * cosP - ly * sinP) & ~1;
    py = iround(cy + lx * sinP + ly * cosP) & ~1;
  };

  int range = (int)ceilf(A * 1.62f) + 2;
  if (range > 44) range = 44;
  int off = range + 1;
  int gsize = 2 * range + 3;
  for (int gy = 0; gy < gsize; gy++) {
    memset(&s_fishGrid[gy * FISH_GRID_W], 0, (size_t)gsize);
  }

  // 尾鳍摆动幅度（方块）
  float tailAmp = 1.2f + A * 0.14f;

  // 仅遍历鱼体实际占用的紧凑矩形区域（含上下鳍与小刺），减少逐格判断开销
  int byLim = (int)ceilf(1.30f * Ry) + 2;
  if (byLim > range) byLim = range;
  int bxLo, bxHi;
  if (dir > 0) {
    bxLo = (int)floorf(-1.55f * A);
    bxHi = (int)ceilf(0.96f * A);
  } else {
    bxLo = (int)floorf(-0.96f * A);
    bxHi = (int)ceilf(1.55f * A);
  }
  if (bxLo < -range) bxLo = -range;
  if (bxHi > range) bxHi = range;
  for (int bx = -range; bx <= range; bx++) {
    s_colTop[off + bx] = -1;
    s_colBot[off + bx] = -1;
  }

  // 区域网格：圆形鱼身 + 小尾鳍 + 背鳍/臀鳍 + 体侧胸鳍
  for (int by = -byLim; by <= byLim; by++) {
    int rowIdx = (by + off) * FISH_GRID_W + off;
    float y = (float)by;
    for (int bx = bxLo; bx <= bxHi; bx++) {
      float xr = (float)bx * (float)dir;
      uint8_t reg = 0;
      float ex = xr / Rx;
      float ey = y / Ry;
      if (ex * ex + ey * ey <= 1.0f) {
        reg = 1;
        float px2 = (xr - 0.32f * Rx) / (0.26f * Rx);
        float py2 = (y - 0.25f * Ry) / (0.42f * Ry);
        if (px2 * px2 + py2 * py2 <= 1.0f) reg = 3;  // 体侧胸鳍
      } else if (xr >= -1.65f * Rx && xr <= -0.80f * Rx) {
        float u = (-xr - 0.80f * Rx) / (0.85f * Rx);
        if (u < 0.0f) u = 0.0f;
        if (u > 1.0f) u = 1.0f;
        float halfH = Ry * (0.28f + 0.16f * (1.0f - fabsf(u * 2.0f - 1.0f)));
        // 小尾鳍随游动相位摆动
        float wy = y - fishTailSway(f.phase, u, tailAmp);
        if (fabsf(wy) <= halfH) reg = 2;
      }
      if (reg == 0) {
        if (xr >= -0.74f * Rx && xr <= -0.10f * Rx &&
            inTri(xr, y, -0.72f * Rx, -0.72f * Ry, -0.48f * Rx, -1.30f * Ry, -0.12f * Rx, -0.78f * Ry)) {
          reg = 3;  // 背鳍
        } else if (xr >= -0.67f * Rx && xr <= -0.08f * Rx &&
                   inTri(xr, y, -0.65f * Rx, 0.75f * Ry, -0.42f * Rx, 1.30f * Ry, -0.10f * Rx, 0.82f * Ry)) {
          reg = 3;  // 臀鳍
        }
      }
      if (reg) {
        s_fishGrid[rowIdx + bx] = (int8_t)reg;
        if (reg == 1) {  // 边填充边记录每列鱼身上下边界，供鱼刺定位
          if (s_colTop[off + bx] < 0) s_colTop[off + bx] = (int8_t)by;
          s_colBot[off + bx] = (int8_t)by;
        }
      }
    }
  }
  static const float kSpikeTop[4] = {-0.62f, -0.22f, 0.18f, 0.58f};
  static const float kSpikeBot[4] = {-0.42f, -0.02f, 0.38f, 0.72f};
  for (int k = 0; k < 4; k++) {
    int bxT = iround(kSpikeTop[k] * Rx) * dir;
    if (bxT >= -range && bxT <= range) {
      int t = s_colTop[off + bxT];
      if (t > -range) {
        int idx = (t - 1 + off) * FISH_GRID_W + off + bxT;
        if (s_fishGrid[idx] == 0) s_fishGrid[idx] = 4;
      }
    }
    int bxB = iround(kSpikeBot[k] * Rx) * dir;
    if (bxB >= -range && bxB <= range) {
      int b = s_colBot[off + bxB];
      if (b >= 0 && b < range) {
        int idx = (b + 1 + off) * FISH_GRID_W + off + bxB;
        if (s_fishGrid[idx] == 0) s_fishGrid[idx] = 4;
      }
    }
  }

  // 渲染：暖奶油描边 + 背部黄褐/腹部浅米渐变与斑点 + 小刺
  for (int by = -byLim; by <= byLim; by++) {
    int rowIdx = (by + off) * FISH_GRID_W + off;
    for (int bx = bxLo; bx <= bxHi; bx++) {
      int idx = rowIdx + bx;
      uint8_t reg = (uint8_t)s_fishGrid[idx];
      if (reg == 0) continue;
      int px, py;
      place(bx, by, px, py);
      int key = bx * dir + 256;
      uint16_t raw;
      if (reg == 4) {
        raw = rawSpike;
      } else {
        bool edge = (s_fishGrid[idx - 1] == 0) || (s_fishGrid[idx + 1] == 0) ||
                    (s_fishGrid[idx - FISH_GRID_W] == 0) || (s_fishGrid[idx + FISH_GRID_W] == 0);
        if (edge) {
          raw = ((key + by) & 3) == 0 ? rawOutLight : rawOutMain;
        } else if (reg == 1) {
          float ey = (float)by / Ry;
          if (ey < -0.18f) {
            raw = ((key + 2 * by + 256) % 6) == 0 ? rawTopSpot : rawTop;
          } else if (ey > 0.36f) {
            raw = ((key + by + 256) % 4) == 0 ? rawBellyShade : rawBelly;
          } else {
            raw = ((key + 2 * by + 256) % 7) == 0 ? rawMidSpot : rawMid;
          }
        } else if (reg == 2) {
          raw = ((key + by + 256) & 1) == 0 ? rawTailA : rawTailB;
        } else {
          raw = ((key + by + 256) & 1) == 0 ? rawFinA : rawFinB;
        }
      }
      putBlockRaw(px, py, raw);
    }
  }

  // 眼睛：2x2 白色眼白 + 深色瞳孔
  int eBase = iround(0.52f * Rx) * dir;
  int eyeBy = iround(-0.42f * Ry);
  int ex[4], ey2[4];
  place(eBase, eyeBy, ex[0], ey2[0]);
  place(eBase + dir, eyeBy, ex[1], ey2[1]);
  place(eBase, eyeBy + 1, ex[2], ey2[2]);
  place(eBase + dir, eyeBy + 1, ex[3], ey2[3]);
  putBlockRaw(ex[0], ey2[0], rawWhite);
  putBlockRaw(ex[1], ey2[1], rawWhite);
  putBlockRaw(ex[2], ey2[2], rawWhite);
  putBlockRaw(ex[3], ey2[3], rawPupil);

  // 小嘴：头部右下两个深色方块
  int mouthX = iround(0.80f * Rx) * dir;
  int mouthY = iround(0.18f * Ry);
  int mx, my;
  place(mouthX, mouthY, mx, my);
  putBlockRaw(mx, my, rawMouth1);
  place(mouthX + dir, mouthY, mx, my);
  putBlockRaw(mx, my, rawMouth2);
}

/**
 * 绘制一条霓虹描边 + 半透明鱼身的像素鱼（性能优化版）：
 * 支持转身横向压缩动画、正视图/后视图切换、上下游动俯仰、尾巴行波摆动
 * 优化：先按行计算区域网格（预计算倒数避免除法），再用网格判断轮廓
 */
static void drawFish(const Fish& f) {
  // 新鱼种使用各自的固定配色造型分支，原有两种仍沿用色相绑定造型
  if (f.species == FISH_STURGEON) { drawSturgeon(f); return; }
  if (f.species == FISH_CLOWN) { drawClown(f); return; }
  if (f.species == FISH_PUFFER) { drawPuffer(f); return; }

  const int BLK = 2;
  float sx = f.scaleX;
  int dir = (sx >= 0.0f) ? 1 : -1;        // 当前朝向（转身经过 0 时翻转）
  float widthScale = fabsf(sx);
  if (widthScale < 0.12f) widthScale = 0.12f;
  float cx = f.x;
  float cy = f.y + sinf(f.phase) * 0.7f;  // 轻微上下起伏
  float cosP = cosf(f.pitch), sinP = sinf(f.pitch);

  float A = f.size / (2.0f * BLK);
  if (A < 4.0f) A = 4.0f;
  bool angel = (f.hue >= 18 && f.hue <= 62);
  float B = angel ? A * 0.50f : A * 0.40f;
  if (B < 2.0f) B = 2.0f;

  uint16_t mainC = hsv565(f.hue, 235, 255);
  uint16_t lightC = hsv565(normHue((int)f.hue - 6), 90, 255);
  uint16_t stripeC = hsv565(f.hue, 225, 200);
  uint16_t mainRaw = SWAP565(mainC), lightRaw = SWAP565(lightC);

  // 转身到接近正对/背对镜头时，切换为正视图/后视图，避免鱼身变成一条细线
  if (widthScale < 0.35f) {
    drawFishTurnView(cx, cy, A, B, mainC, lightC, stripeC, f.wantDir < 0);
    return;
  }

  // 把局部方块坐标映射到屏幕：先横向压缩（转身），再按俯仰角旋转，并对齐到偶数像素
  auto place = [&](int bx, int by, int& px, int& py) {
    float lx = (float)bx * BLK * widthScale;
    float ly = (float)by * BLK;
    px = iround(cx + lx * cosP - ly * sinP) & ~1;
    py = iround(cy + lx * sinP + ly * cosP) & ~1;
  };

  float waveAmp = 2.2f + A * 0.12f;  // 尾巴行波摆幅（方块）

  // 预计算形状常量（倒数避免逐格除法）
  float invB = 1.0f / B;
  float tx0 = -A * 1.62f, tx1 = -A * 0.72f;
  float invTail = 1.0f / (tx1 - tx0);
  float halfW = A * 0.62f, invHalfW = 1.0f / halfW;
  float fx0 = -A * 0.45f, invFinRange = 1.0f / (A * 0.90f);

  int range = (int)ceilf(A * 1.85f) + 1;
  if (range > 46) range = 46;
  int off = range + 1;

  // 1. 计算区域网格（含 1 格外扩用于轮廓判断）
  // 优化：先清零网格，再按身体/尾巴/鳍各自的包围范围填充，避免遍历整个方形网格
  int gsize = 2 * range + 3;
  for (int gy = 0; gy < gsize; gy++) {
    memset(&s_fishGrid[gy * FISH_GRID_W], 0, (size_t)gsize);
  }

  // 1.1 身体椭圆：逐行用 sqrt 求半宽后直接填充整行
  for (int by = -range; by <= range; by++) {
    float ey = (float)by * invB;
    if (fabsf(ey) > 1.0f) continue;
    float hx = A * 0.98f * sqrtf(1.0f - ey * ey);
    int xmax = (int)hx;
    if (xmax > range) xmax = range;
    int rowIdx = (by + off) * FISH_GRID_W + off;
    for (int bx = -xmax; bx <= xmax; bx++) s_fishGrid[rowIdx + bx] = 1;
  }

  // 1.2 尾巴：仅遍历尾鳍包围范围，行波改用正弦查表（不再逐格调用 sinf）
  int tailRows = (int)ceilf(B * 1.3f + waveAmp) + 1;
  if (tailRows > range + 1) tailRows = range + 1;
  int bxA = (int)floorf(fminf(tx0 * (float)dir, tx1 * (float)dir)) - 1;
  int bxB = (int)ceilf(fmaxf(tx0 * (float)dir, tx1 * (float)dir)) + 1;
  if (bxA < -range - 1) bxA = -range - 1;
  if (bxB > range + 1) bxB = range + 1;
  for (int by = -tailRows; by <= tailRows; by++) {
    int rowIdx = (by + off) * FISH_GRID_W + off;
    float yf = (float)by;
    for (int bx = bxA; bx <= bxB; bx++) {
      if (s_fishGrid[rowIdx + bx] != 0) continue;
      float xr = (float)bx * (float)dir;
      if (xr > tx1 || xr < tx0) continue;
      float u = (tx1 - xr) * invTail;
      // 三角形尾鳍，尾尖浅凹形成轻微分叉；沿尾巴传播正弦波（尾根不动、尾尖摆幅最大）
      float halfH = B * (0.30f + 0.95f * u);
      int idx = ((int)((f.phase - u * 2.6f) * ANG_LUT_SCALE)) & 255;
      float wave = (float)s_sinLut[idx] * (1.0f / 1024.0f) * waveAmp * u * u;
      float ayt = fabsf(yf - wave);
      float notch = B * (u - 0.62f);
      if (ayt <= halfH && (notch <= 0.0f || ayt >= notch)) s_fishGrid[rowIdx + bx] = 2;
    }
  }

  // 1.3 背鳍/腹鳍：同样只在鳍的包围范围内计算
  int finY = (int)ceilf(B * 2.3f);
  if (finY > range) finY = range;
  if (angel) {
    int finX = (int)ceilf(halfW);
    if (finX > range) finX = range;
    for (int by = -finY; by <= finY; by++) {
      int rowIdx = (by + off) * FISH_GRID_W + off;
      float yf = (float)by;
      for (int bx = -finX; bx <= finX; bx++) {
        if (s_fishGrid[rowIdx + bx] != 0) continue;
        float xr = (float)bx * (float)dir;
        float edge = 1.0f - fabsf(xr) * invHalfW;
        if (yf < -B * 0.45f && yf >= -B * (0.55f + 1.55f * edge)) s_fishGrid[rowIdx + bx] = 3;
        else if (yf > B * 0.45f && yf <= B * (0.55f + 1.45f * edge)) s_fishGrid[rowIdx + bx] = 3;
      }
    }
  } else {
    int bxLo = (int)floorf(fminf(fx0 * (float)dir, -fx0 * (float)dir)) - 1;
    int bxHi = (int)ceilf(fmaxf(fx0 * (float)dir, -fx0 * (float)dir)) + 1;
    if (bxLo < -range) bxLo = -range;
    if (bxHi > range) bxHi = range;
    for (int by = -finY; by <= 0; by++) {
      int rowIdx = (by + off) * FISH_GRID_W + off;
      float yf = (float)by;
      for (int bx = bxLo; bx <= bxHi; bx++) {
        if (s_fishGrid[rowIdx + bx] != 0) continue;
        float xr = (float)bx * (float)dir;
        if (xr < fx0 || xr > -fx0) continue;
        float u = (xr - fx0) * invFinRange;
        float peak = 1.0f - fabsf(u - 0.35f) * (1.0f / 0.65f);
        if (peak > 0.0f && yf < -B * 0.55f && yf >= -B * (0.65f + 1.05f * peak)) s_fishGrid[rowIdx + bx] = 3;
      }
    }
  }

  // 2. 按网格绘制像素块（霓虹描边 + 半透明鱼身）
  for (int by = -range; by <= range; by++) {
    int rowIdx = (by + off) * FISH_GRID_W + off;
    for (int bx = -range; bx <= range; bx++) {
      int idx = rowIdx + bx;
      uint8_t reg = (uint8_t)s_fishGrid[idx];
      if (reg == 0) continue;
      bool edge = (s_fishGrid[idx - 1] == 0) || (s_fishGrid[idx + 1] == 0) ||
                  (s_fishGrid[idx - FISH_GRID_W] == 0) || (s_fishGrid[idx + FISH_GRID_W] == 0);
      int px, py;
      place(bx, by, px, py);
      if (edge) {
        // 霓虹描边：每 4 格一处高亮
        uint16_t ec = (((bx * dir + by) & 3) == 0) ? lightRaw : mainRaw;
        putBlockRaw(px, py, ec);
      } else if (reg == 1) {
        // 半透明鱼身：背部偏亮、腹部偏暗，带竖向浅色花斑
        float ey = (float)by * invB;
        uint16_t c;
        uint8_t alpha;
        if (ey < -0.25f) { c = lightC; alpha = 70; }
        else if (ey > 0.35f) { c = stripeC; alpha = 95; }
        else { c = mainC; alpha = 78; }
        int band = (int)floorf(((float)(bx * dir) + A) * 0.5f);
        if ((band & 3) == 1 && fabsf(ey) < 0.72f) { c = lightC; alpha = 120; }
        putBlockAlpha(px, py, c, alpha);
      } else if (reg == 2) {
        // 半透明尾鳍，带少量条纹
        uint16_t tc = mainC;
        uint8_t ta = 70;
        if (((bx * dir + by * 2) & 3) == 0) { tc = stripeC; ta = 105; }
        putBlockAlpha(px, py, tc, ta);
      } else {
        // 半透明背鳍/腹鳍
        putBlockAlpha(px, py, stripeC, 60);
      }
    }
  }

  // 眼睛：2x2 方块白色眼白 + 深色瞳孔
  int eBase = iround(A * 0.55f) * dir;
  int eyeBy = iround(-B * 0.25f);
  uint16_t whiteRaw = SWAP565(RGB565(248, 251, 255));
  uint16_t pupilRaw = SWAP565(RGB565(10, 12, 20));
  int ex1, ey1, ex2, ey2, ex3, ey3, ex4, ey4;
  place(eBase, eyeBy, ex1, ey1);
  place(eBase + dir, eyeBy, ex2, ey2);
  place(eBase, eyeBy + 1, ex3, ey3);
  place(eBase + dir, eyeBy + 1, ex4, ey4);
  putBlockRaw(ex1, ey1, whiteRaw);
  putBlockRaw(ex2, ey2, whiteRaw);
  putBlockRaw(ex3, ey3, whiteRaw);
  putBlockRaw(ex4, ey4, pupilRaw);
}

// 水母配色表（0 冰蓝发光 / 1 紫粉发光）
enum JellyColorIdx {
  JCOL_BELL_TOP, JCOL_BELL_BODY, JCOL_BELL_LOWER, JCOL_BELL_EDGE, JCOL_BELL_RIM, JCOL_BELL_HI,
  JCOL_CORE, JCOL_CORE_HI, JCOL_CORE_RING, JCOL_TENT_INNER, JCOL_TENT_FOLD, JCOL_TENT_FAINT,
  JCOL_COUNT
};
static const uint16_t kJellyCol[2][JCOL_COUNT] = {
  // 冰蓝发光
  {
    RGB565(27, 111, 140), RGB565(63, 192, 220), RGB565(127, 233, 248),
    RGB565(232, 253, 255), RGB565(191, 246, 255), RGB565(255, 255, 255),
    RGB565(223, 252, 255), RGB565(255, 255, 255), RGB565(143, 243, 255),
    RGB565(143, 240, 255), RGB565(63, 169, 200), RGB565(79, 212, 236)
  },
  // 紫粉发光
  {
    RGB565(74, 58, 134), RGB565(143, 110, 224), RGB565(198, 168, 255),
    RGB565(246, 236, 255), RGB565(226, 204, 255), RGB565(255, 255, 255),
    RGB565(232, 252, 255), RGB565(255, 255, 255), RGB565(159, 233, 255),
    RGB565(214, 188, 255), RGB565(122, 91, 184), RGB565(154, 127, 208)
  }
};

/**
 * 绘制一只水母（参考图风格）：大发光伞盖 + 双波浪口腕 + 细丝触手
 * 性能优化：
 *  - 只清理/遍历水母紧凑包围盒网格（36x50），复用 s_fishGrid 前 36 列，不做整张 96x96 清理
 *  - 按列/按行预计算旋转后的像素偏移，逐格写入时只做加法与 2px 对齐
 *  - 触手摆动用 256 项正弦查表按行推进，伞盖轮廓按列预计算上下边界
 */
static void drawJellyfish(const Jellyfish& j) {
  const int BLK = 2;
  const float sc = j.scale * 0.6f;  // 整体尺寸为原设计的 0.6 倍（相对缩小一半后放大 1.2 倍）
  // 伞盖收缩：横向收窄、纵向略鼓（缩半后仍保持明显的一缩一缩节奏）
  float A = 12.0f * (1.0f - 0.22f * j.contract) * sc;
  float Bh = 10.0f * (1.0f + 0.15f * j.contract) * sc;
  // 水母可斜向游动：按倾斜角旋转，倾斜角限制在 ±0.8rad 内，不会头朝下
  float cosR = cosf(j.tilt), sinR = sinf(j.tilt);
  float cx = j.x, cy = j.y;
  float spread = 1.0f - 0.14f * j.contract;
  float swayScale = 1.0f - 0.28f * j.contract;
  int pal = j.color ? 1 : 0;

  // ---- 1. 清理紧凑包围盒网格（只清 36x50）----
  for (int gy = 0; gy < JELLY_GRID_H; gy++) {
    memset(&s_fishGrid[gy * FISH_GRID_W], 0, JELLY_GRID_W);
  }

  // ---- 2. 预计算逐列 / 逐行旋转像素偏移 ----
  for (int gx = 0; gx < JELLY_GRID_W; gx++) {
    float lx = (float)(gx - JELLY_GRID_OX) * BLK;
    s_jellyColX[gx] = lx * cosR;
    s_jellyColY[gx] = lx * sinR;
  }
  for (int gy = 0; gy < JELLY_GRID_H; gy++) {
    float ly = (float)(gy - JELLY_GRID_OY) * BLK;
    s_jellyRowX[gy] = -ly * sinR;
    s_jellyRowY[gy] = ly * cosR;
  }

  // 局部格坐标写入紧凑网格（带边界保护）
  auto setCell = [&](int bx, int by, int8_t v) {
    int gx = bx + JELLY_GRID_OX;
    int gy = by + JELLY_GRID_OY;
    if (gx < 1 || gx >= JELLY_GRID_W - 1 || gy < 1 || gy >= JELLY_GRID_H - 1) return;
    s_fishGrid[gy * FISH_GRID_W + gx] = v;
  };

  // ---- 3. 细丝触手（区域 3）：按行查表摆动 ----
  struct FaintDef { float x; int len; float amp; float phase; };
  static const FaintDef kFaint[4] = {
    { -10.0f, 20, 2.0f, 0.5f }, { -7.0f, 25, 2.2f, 1.8f },
    {   7.0f, 24, 2.0f, 2.2f }, { 10.0f, 21, 2.2f, 1.1f }
  };
  int timeIFaint = (int)(s_time * 1.7f * ANG_LUT_SCALE);
  for (int k = 0; k < 4; k++) {
    const FaintDef& t = kFaint[k];
    float rx = t.x * sc;
    int len = (int)(t.len * sc);
    for (int i = 0; i < len; i++) {
      float u = (float)i / (float)len;
      int idx = (int)((i * 0.30f + t.phase) * ANG_LUT_SCALE) - timeIFaint;
      idx &= 255;
      float sway = (float)s_sinLut[idx] * (1.0f / 1024.0f) * t.amp * sc * swayScale *
                   fminf(1.0f, u * 1.5f);
      float fan = (t.x < 0.0f ? -1.0f : 1.0f) * u * 1.8f * sc * spread;
      int bx = iround(rx + sway + fan);
      setCell(bx, 1 + i, 3);
    }
  }

  // ---- 4. 双波浪口腕（区域 2）：按行查表摆动，宽度随向下渐细 ----
  struct ArmDef { float x; int len; float amp; float phase; };
  static const ArmDef kArms[2] = {
    { -3.0f, 27, 3.0f, 0.2f }, { 3.0f, 29, 3.2f, 2.3f }
  };
  int timeIArm = (int)(s_time * 2.3f * ANG_LUT_SCALE);
  for (int a = 0; a < 2; a++) {
    const ArmDef& arm = kArms[a];
    float rx = arm.x * sc;
    int len = (int)(arm.len * sc);
    for (int i = 0; i < len; i++) {
      float u = (float)i / (float)len;
      int idx = (int)((i * 0.30f + arm.phase) * ANG_LUT_SCALE) - timeIArm;
      idx &= 255;
      float sway = (float)s_sinLut[idx] * (1.0f / 1024.0f) * arm.amp * sc * swayScale *
                   fminf(1.0f, u * 1.25f);
      int bx = iround(rx + sway);
      int by = 1 + i;
      int width = (u < 0.40f) ? 2 : 1;  // 口腕整体收细：根部 2 格，其余 1 格
      int half = (width - 1) / 2;
      for (int k = 0; k < width; k++) {
        setCell(bx + k - half, by, 2);
      }
      // 飘带侧边褶皱
      if ((i % 3) == 1 && u > 0.12f && u < 0.85f) {
        setCell(bx + (((i & 1) == 0) ? -2 : width), by, 2);
      }
    }
  }

  // ---- 5. 伞盖（区域 1 鱼身 / 4 内层弧线 / 5 左上高光）：按列预计算上下边界 ----
  int bxMax = (int)ceilf(A);
  for (int bx = -bxMax; bx <= bxMax; bx++) {
    float ex = (float)bx / A;
    float ex2 = ex * ex;
    if (ex2 > 1.0f) continue;
    float maxEy = sqrtf(1.0f - ex2);
    float rimBottom = 0.10f + 0.12f * cosf(ex * 3.14159265f * 4.0f);
    int topBy = -(int)ceilf(Bh * maxEy);
    float botEy = maxEy;
    if (rimBottom > 0.0f) {
      if (botEy > rimBottom) botEy = rimBottom;
    } else {
      botEy = 0.0f;  // 荷叶边凹处只保留到伞盖中线
    }
    int botBy = (int)floorf(Bh * botEy + 0.001f);
    if (botBy < topBy) continue;
    for (int by = topBy; by <= botBy; by++) {
      float ey = (float)by / Bh;
      float r2 = ex2 + ey * ey;
      int8_t code = 1;
      if (r2 > 0.4624f && r2 < 0.64f && ey < 0.02f) code = 4;
      else if (r2 > 0.7396f && r2 < 0.9216f && ey < -0.25f && ex < 0.0f) code = 5;
      setCell(bx, by, code);
    }
  }

  // ---- 6. 遍历紧凑网格绘制 ----
  uint16_t rimRaw = SWAP565(kJellyCol[pal][JCOL_BELL_RIM]);
  uint16_t edgeRaw = SWAP565(kJellyCol[pal][JCOL_BELL_EDGE]);
  auto isBell = [&](int gx, int gy) -> bool {
    int8_t v = s_fishGrid[gy * FISH_GRID_W + gx];
    return v == 1 || v == 4 || v == 5;
  };
  for (int gy = 1; gy < JELLY_GRID_H - 1; gy++) {
    int rowIdx = gy * FISH_GRID_W;
    int by = gy - JELLY_GRID_OY;
    for (int gx = 1; gx < JELLY_GRID_W - 1; gx++) {
      uint8_t code = (uint8_t)s_fishGrid[rowIdx + gx];
      if (code == 0) continue;
      int px = iround(cx + s_jellyColX[gx] + s_jellyRowX[gy]) & ~1;
      int py = iround(cy + s_jellyColY[gx] + s_jellyRowY[gy]) & ~1;
      int bx = gx - JELLY_GRID_OX;
      if (code == 3) {
        // 细丝触手：低透明度，向下渐隐
        int a = 82 - (by - 1) * 2;
        if (a < 26) a = 26;
        putBlockAlpha(px, py, kJellyCol[pal][JCOL_TENT_FAINT], (uint8_t)a);
      } else if (code == 2) {
        // 口腕：向下渐隐 + 每隔几行加深褶皱
        int a = 235 - (by - 1) * 5;
        if (a < 110) a = 110;
        bool fold = ((by % 4) == 3);
        if (fold) putBlockAlpha(px, py, kJellyCol[pal][JCOL_TENT_FOLD], 115);
        else putBlockAlpha(px, py, kJellyCol[pal][JCOL_TENT_INNER], (uint8_t)a);
      } else {
        bool edge = !isBell(gx - 1, gy) || !isBell(gx + 1, gy) ||
                    !isBell(gx, gy - 1) || !isBell(gx, gy + 1);
        if (edge) {
          putBlockRaw(px, py, (by > 0) ? rimRaw : edgeRaw);
        } else if (code == 4) {
          putBlockAlpha(px, py, kJellyCol[pal][JCOL_BELL_RIM], 140);
        } else if (code == 5) {
          putBlockAlpha(px, py, kJellyCol[pal][JCOL_BELL_HI], 217);
        } else {
          float ey = (float)by / Bh;
          uint16_t c = kJellyCol[pal][JCOL_BELL_BODY];
          uint8_t a = 143;
          if (ey < -0.45f) { c = kJellyCol[pal][JCOL_BELL_TOP]; a = 133; }
          else if (ey > -0.10f) { c = kJellyCol[pal][JCOL_BELL_LOWER]; a = 168; }
          // 竖向光带，增强半透明通透感
          int abx = abs(bx);
          if ((abx <= 1 || abx == 5) && ey > -0.75f && ey < 0.05f) {
            c = kJellyCol[pal][JCOL_BELL_LOWER];
            a = (uint8_t)(a + 26 > 255 ? 255 : a + 26);
          }
          putBlockAlpha(px, py, c, a);
        }
      }
    }
  }

  // ---- 7. 中心发光核心（伞下亮斑 + 光晕，收缩时略微收亮）----
  float corePulse = 1.0f - 0.07f * j.contract;
  float coreSx = 3.2f * corePulse * sc;
  float coreSy = 2.6f * corePulse * sc;
  for (int by = -6; by <= 2; by++) {
    for (int bx = -5; bx <= 5; bx++) {
      float dx = (float)bx / coreSx;
      float dy = (float)(by + 1) / coreSy;
      float r = sqrtf(dx * dx + dy * dy);
      if (r > 1.0f) continue;
      int gx = bx + JELLY_GRID_OX;
      int gy = by + JELLY_GRID_OY;
      int px = iround(cx + s_jellyColX[gx] + s_jellyRowX[gy]) & ~1;
      int py = iround(cy + s_jellyColY[gx] + s_jellyRowY[gy]) & ~1;
      if (r <= 0.42f) putBlockAlpha(px, py, kJellyCol[pal][JCOL_CORE_HI], 242);
      else if (r <= 0.78f) putBlockAlpha(px, py, kJellyCol[pal][JCOL_CORE], 204);
      else putBlockAlpha(px, py, kJellyCol[pal][JCOL_CORE_RING], 140);
    }
  }
}

/**
 * 彩蛋鱼中奖动画：屏幕中央金色光芒 + 放大的彩蛋鱼 + 顶部 BONUS! 字样
 * 约 2 秒，只画几何线条/少量像素块和一个放大鱼图，开销较小
 */
static void drawJackpotOverlay() {
  if (!s_jackpotActive || fb == nullptr) return;
  // 内部节奏按原 3.2 秒设计，这里按比例压缩到 JACKPOT_DURATION（2 秒）
  float t = s_jackpotTime * (3.2f / JACKPOT_DURATION);
  // 压暗强度：0.3s 渐入，2.6s 后渐出
  float dimF = 1.0f;
  if (t < 0.3f) dimF = t / 0.3f;
  else if (t > 2.6f) dimF = 1.0f - (t - 2.6f) / 0.5f;
  if (dimF < 0.0f) dimF = 0.0f;
  if (dimF > 1.0f) dimF = 1.0f;
  if (dimF > 0.01f) {
    gfxBlendRect(0, 0, SCREEN_W, SCREEN_H, RGB565(2, 8, 18), (uint8_t)(158.0f * dimF));
  }
  const int cx = 120, cy = 116;
  const uint16_t gold = RGB565(255, 210, 80);
  const float kGlow = 0.75f;  // 发光效果整体缩小 1/4（中间鱼大小不变）
  // 中心旋转光芒
  if (t > 0.15f && t < 2.9f) {
    uint16_t rayCol = dim565(gold, (uint8_t)(62.0f * dimF));
    float rot = t * 0.85f;
    for (int k = 0; k < 12; k++) {
      float a = rot + (float)k * 0.5235988f;
      float R = 78.0f * kGlow;
      gfxLine(cx, cy, cx + (int)(cosf(a) * R), cy + (int)(sinf(a) * R), rayCol);
    }
  }
  // 金环爆闪
  if (t < 0.7f) {
    float p = t / 0.55f;
    if (p > 1.0f) p = 1.0f;
    uint8_t s1 = (uint8_t)((1.0f - p) * 235.0f * dimF);
    gfxCircle(cx, cy, 6 + (int)(p * 68.0f * kGlow), dim565(gold, s1));
    gfxCircle(cx, cy, 3 + (int)(p * 46.0f * kGlow), dim565(RGB565(255, 245, 200), s1));
  }
  // 彩蛋鱼弹跳入场（居中，缩小版）
  if (t > 0.25f && t < 3.05f) {
    float ut = (t - 0.25f) / 0.5f;
    if (ut > 1.0f) ut = 1.0f;
    float c1 = 1.70158f, c3 = c1 + 1.0f;
    float u = ut - 1.0f;
    float sc = 1.0f + c3 * u * u * u + c1 * u * u;  // easeOutBack：0 → 1 带轻微回弹
    if (ut >= 1.0f) sc = 1.0f;
    sc = 0.25f + 0.75f * sc;
    float baseSize = (s_jackpotSpecies == FISH_STURGEON) ? 40.0f : 46.0f;
    float bob = (ut >= 1.0f) ? sinf(t * 4.5f) * 1.8f : 0.0f;
    Fish jf;
    memset(&jf, 0, sizeof(jf));
    jf.active = true;
    jf.species = s_jackpotSpecies;
    jf.x = (float)cx;
    jf.y = (float)cy + bob;
    jf.size = baseSize * sc;
    jf.scaleX = 1.0f;
    jf.dir = 1;
    jf.wantDir = 1;
    jf.phase = t * 5.0f;
    drawFish(jf);
  }
  // 星光 / 彩屑
  if (t > 0.2f && t < 2.9f) {
    float av = 1.0f;
    if (t < 0.6f) av = (t - 0.2f) / 0.4f;
    else if (t > 2.5f) av = 1.0f - (t - 2.5f) / 0.4f;
    if (av < 0.0f) av = 0.0f;
    uint16_t cols[3] = {RGB565(255, 231, 160), RGB565(255, 211, 77), RGB565(155, 232, 255)};
    for (int i = 0; i < 22; i++) {
      int sx0 = 26 + (i * 71) % 190;
      int sy0 = 42 + (i * 47) % 155;
      int sx = cx + (int)((float)(sx0 - cx) * kGlow);
      int sy = cy + (int)((float)(sy0 - cy) * kGlow);
      float tw = 0.45f + 0.55f * fabsf(sinf(t * 4.2f + (float)i * 1.7f));
      uint8_t sc = (uint8_t)(255.0f * av * tw * (0.5f + 0.5f * dimF));
      int off = (int)(sinf(t * 2.0f + (float)i * 1.7f) * 3.0f * kGlow);
      int sz = (i % 4 == 0) ? 3 : 2;
      gfxFillRect(sx, sy + off, sz, sz, dim565(cols[i % 3], sc));
    }
  }
  // 顶部 BONUS!（5x7 点阵字库，字号不变，位置整体下移）
  if (t > 0.4f && t < 3.0f) {
    float ta = 1.0f;
    if (t < 0.62f) ta = (t - 0.4f) / 0.22f;
    else if (t > 2.6f) ta = 1.0f - (t - 2.6f) / 0.35f;
    if (ta < 0.0f) ta = 0.0f;
    if (ta > 0.1f) {
      drawTextCentered(cx + 1, 51, "BONUS!", 2, dim565(RGB565(90, 45, 0), (uint8_t)(240.0f * ta)));
      drawTextCentered(cx, 50, "BONUS!", 2, dim565(RGB565(255, 211, 77), (uint8_t)(255.0f * ta)));
    }
  }
  // 结尾渐暗淡出，避免鱼和文字突然消失
  if (t > 2.6f) {
    float f = (t - 2.6f) / 0.5f;
    if (f > 1.0f) f = 1.0f;
    gfxBlendRect(0, 0, SCREEN_W, SCREEN_H, RGB565(2, 8, 18), (uint8_t)(210.0f * f));
  }
}

/**
 * 绘制鱼缸画面到画布（像素风，性能优化版）
 * 背景按水质缓存行颜色，沙底/水草/鱼群全部使用原始字节序直接写入
 */
void fishRender(uint32_t nowMs) {
  (void)nowMs;
  if (fb == nullptr) return;

  // ---- 1. 背景：深海蓝渐变，水质差时混入浑浊黄绿色（按水质缓存）----
  static uint16_t s_bgRaw[SCREEN_H];
  static uint8_t s_bgMurk = 255;
  uint16_t murkC = RGB565(58, 62, 26);
  uint8_t murk = (uint8_t)((100.0f - s_water) * 0.55f);
  if (murk != s_bgMurk) {
    uint16_t topC = RGB565(3, 6, 16);
    uint16_t botC = RGB565(8, 26, 58);
    for (int y = 0; y < SCREEN_H; y++) {
      uint8_t t = (uint8_t)(y * 255 / (SCREEN_H - 1));
      uint16_t c = mix565(topC, botC, t);
      if (murk > 0) c = mix565(c, murkC, murk);
      s_bgRaw[y] = SWAP565(c);
    }
    s_bgMurk = murk;
  }
  for (int y = 0; y < SCREEN_H; y++) {
    uint32_t v = ((uint32_t)s_bgRaw[y] << 16) | s_bgRaw[y];
    uint32_t* p = (uint32_t*)(fb + y * SCREEN_W);
    for (int x = 0; x < SCREEN_W / 2; x++) p[x] = v;
  }

  // ---- 2. 水草（预计算 + 查表摆动）----
  drawPlants(murk, murkC);

  // ---- 3. 沙底（像素噪点 + 鹅卵石）----
  drawSand(murk, murkC);

  // ---- 4. 气泡：亮青色空心圆环 ----
  drawBubbles();

  // ---- 5. 鱼食：橙色像素颗粒 ----
  for (int i = 0; i < MAX_PELLETS; i++) {
    const Pellet& p = s_pellets[i];
    if (!p.active) continue;
    uint16_t c = SWAP565(p.settled ? RGB565(150, 100, 46) : RGB565(255, 168, 58));
    int px = ((int)p.x) & ~1;
    int py = ((int)p.y) & ~1;
    putBlockRaw(px - 1, py - 1, c);
    if (!p.settled) putBlockRaw(px - 1, py - 3, SWAP565(RGB565(255, 220, 140)));
  }

  // ---- 6. 鱼卵：像素风粉色菱形，呼吸式闪烁 ----
  for (int i = 0; i < MAX_EGGS; i++) {
    const Egg& e = s_eggs[i];
    if (!e.active) continue;
    float pulse = 0.5f + 0.5f * sinf(s_time * 5.0f + e.x * 0.1f);
    int r = 3 + (int)(pulse * 2.0f + 0.5f);
    uint16_t cEdge = SWAP565(RGB565(196, 76, 138));
    uint16_t cBody = SWAP565(RGB565(255, 150, 205));
    uint16_t cCore = SWAP565(RGB565(255, 228, 242));
    int cx = ((int)e.x) & ~1;
    int cy = ((int)e.y) & ~1;
    for (int dy = -r; dy <= r; dy += 2) {
      int half = r - abs(dy);
      for (int dx = -half; dx <= half; dx += 2) {
        uint16_t c = cBody;
        if (abs(dx) == half || abs(dy) == r) c = cEdge;
        if (dx == 0 && dy == 0) c = cCore;
        putBlockRaw(cx + dx, cy + dy, c);
      }
    }
  }

  // ---- 7. 鱼群 ----
  for (int i = 0; i < MAX_FISH; i++) {
    if (s_fish[i].active) drawFish(s_fish[i]);
  }

  // ---- 7.5 水母（独立环境生物，不占鱼群名额，绘制在鱼群之后、水面之前）----
  for (int i = 0; i < MAX_JELLYFISH; i++) {
    if (s_jelly[i].active) drawJellyfish(s_jelly[i]);
  }

  // ---- 8. 顶部水面（最后绘制，遮住鱼/鱼食/气泡越过水面的部分，随重力倾斜 + 动态波浪）----
  drawWaterSurface();

  // ---- 9. 彩蛋鱼中奖动画（屏幕中央叠加）----
  drawJackpotOverlay();
}
