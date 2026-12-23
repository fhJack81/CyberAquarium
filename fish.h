#pragma once
// ================= 鱼缸场景与鱼群模拟 =================
// 负责鱼群游动、生长、繁殖（鱼卵孵化）、抢食、水质变化、换水、自动淘汰，
// 以及鱼缸画面的绘制。所有运行期状态放在 RAM，设置项读取 settings。

#include <Arduino.h>

// 鱼种编号：鱼种决定造型与配色，与网页鱼种多选位掩码的 bit 位一一对应
enum FishSpecies : uint8_t {
  FISH_NEON = 0,        // 普通霓虹鱼（原有：椭圆鱼身 + 分叉尾，色相随机且不落在天使鱼区间）
  FISH_ANGEL = 1,       // 天使鱼（原有：高身长鳍，绑定橙色系色相）
  FISH_STURGEON = 2,    // 中华鲟（彩蛋鱼，固定灰橄榄配色）
  FISH_CLOWN = 3,       // 小丑鱼（彩蛋鱼，固定橙底白环纹配色）
  FISH_PUFFER = 4,      // 河豚（彩蛋鱼，固定黄褐圆身带刺配色）
  FISH_SPECIES_COUNT = 5
};

#define FISH_SPECIES_MASK_ALL 0x1Fu   // 全部鱼种位掩码（历史兼容用）
#define FISH_MASK_NORMAL 0x03u        // 普通鱼开关：bit0 霓虹鱼 / bit1 天使鱼
#define FISH_MASK_BONUS  0x04u        // 彩蛋鱼总开关：bit2
#define MAX_BONUS_FISH 1              // 彩蛋鱼（中华鲟 / 小丑鱼 / 河豚）全场最多 1 条

// 网页「鱼群盘点」使用的简要信息
struct FishBrief {
  uint16_t id;       // 鱼的编号
  uint8_t species;   // 鱼种（FishSpecies）
  uint8_t stage;     // 0 幼鱼 / 1 成长 / 2 成年
  uint8_t lenPx;     // 当前体长（像素）
  uint8_t fullness;  // 饱食度 0~100
  uint8_t state;     // 0 游动 / 1 抢食
};

// 初始化鱼群（按设置中的鱼的数量生成）
void fishInit();

// 推进模拟（dt 秒），仅在鱼缸场景激活时调用
void fishUpdate(float dt);

// 把鱼缸画面绘制到画布（nowMs 用于动画节拍）
void fishRender(uint32_t nowMs);

// 撒下 N 颗鱼食（敲击 / 晃动 / 网页手动喂食共用）
void fishFeed(uint8_t pellets);

// 换水：水质恢复到 100%
void fishWaterChange();

// 重置鱼群：按设置中的鱼的数量重建鱼群、清空鱼食/鱼卵、水质恢复 100%
void fishReset();

// 调整鱼群数量到 target（增减鱼，受鱼群总数上限 settings.fishLimit 约束）
void fishAdjustCount(uint8_t target);

// 鱼群总数上限调小时，移除超出上限的鱼和鱼卵
void fishTrimToLimit();

// 立即产卵，返回是否成功（需要至少 1 条成年鱼且鱼群/鱼卵未满）
bool fishBreedNow();

// 当前鱼的数量
uint8_t fishCount();

// 当前鱼卵数量
uint8_t fishEggCount();

// 鱼卵中最近的一枚剩余孵化秒数（无鱼卵返回 0）
uint16_t fishEggNextRemainSec();

// 当前水质 0~100
uint8_t fishWaterQuality();

// 当前体型上限（像素）
uint8_t fishMaxBodyPx();

// 成年鱼数量
uint8_t fishMatureCount();

// 导出鱼群盘点信息，返回实际条数
uint8_t fishGetBriefs(FishBrief* out, uint8_t maxN);
