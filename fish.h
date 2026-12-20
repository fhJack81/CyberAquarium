#pragma once
// ================= 鱼缸场景与鱼群模拟 =================
// 负责鱼群游动、生长、繁殖（鱼卵孵化）、抢食、水质变化、换水、自动淘汰，
// 以及鱼缸画面的绘制。所有运行期状态放在 RAM，设置项读取 settings。

#include <Arduino.h>

// 网页「鱼群盘点」使用的简要信息
struct FishBrief {
  uint16_t id;       // 鱼的编号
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

// 调整鱼群数量到 target（增减鱼，受 MAX_FISH 上限约束）
void fishAdjustCount(uint8_t target);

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
