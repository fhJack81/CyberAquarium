#pragma once
// ================= MPU6050 敲击 / 晃动检测模块 =================
// 直接通过 I2C 读取 MPU6050 加速度寄存器（不依赖第三方库），
// 用加速度矢量的模长与 1g 的偏差判断敲击 / 晃动，因此不受鱼缸摆放角度影响
// （横放、竖放、倾斜都能触发）。轻敲一下或晃动鱼缸即可触发一次投食。

#include <Arduino.h>

// 初始化 I2C 总线与 MPU6050（未检测到传感器时自动标记离线，不影响其他功能）
void motionInit();

// 单次采样并检测敲击/晃动（可在推屏等耗时操作中插入调用，提高捕获率，结果会累积待取）
void motionSample(uint32_t nowMs);

// 周期调用（内部限速采样），返回自上次调用以来检测到的投食次数（0~3）
uint8_t motionUpdate(uint32_t nowMs);

// 传感器当前是否在线
bool motionSensorOk();

// 获取屏幕平面内的重力方向（单位 g，gx 指向屏幕右、gy 指向屏幕下），
// 经低通滤波平滑，用于鱼缸水面随倾斜倾斜；传感器离线时返回 false
bool motionGetTilt(float* gx, float* gy);
