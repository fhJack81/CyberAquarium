#pragma once
// ================= 烟花场景 =================
// 夜空烟花特效，支持三种花式：常规（含大烟花）/ 心形 / 笑脸，可设置固定花式或随机切换。
// 粒子数量受 ESP32-C3 性能限制，做了上限约束。

#include <Arduino.h>

// 初始化烟花场景（清空粒子并预热星空）
void fireworksInit();

// 推进烟花模拟（dt 秒）
void fireworksUpdate(float dt);

// 绘制烟花画面到画布
void fireworksRender(uint32_t nowMs);

// 发射一发烟花；manual=true 表示网页「立即发射」手动触发；
// 返回是否成功发射（粒子槽位/火箭槽位不足时返回 false）
bool fireworksLaunch(bool manual);
