#pragma once
// ================= 网络与网页控制台模块 =================
// 负责 WiFi STA 连接、配网热点（默认 120 秒）、DNS 劫持、WebServer 与 JSON 接口。

#include <Arduino.h>

// 初始化网络（读取已保存的 WiFi；没有配网信息时自动开启 120 秒配网热点）
void netInit();

// 周期调用：处理网页请求、热点倒计时与 WiFi 重连
void netLoop(uint32_t nowMs);

// 重新开启配网热点 120 秒（双击功能键触发）
void netStartApHotspot();
