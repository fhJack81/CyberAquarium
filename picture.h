#pragma once
// ================= 图片静态显示模块 =================
// 单张 240x240 静态图片：网页端把任意图片解码、裁剪缩放并转成 RGB565 原始数据后上传，
// 设备端流式写入 LittleFS，显示时整帧读入画布后静态展示（不做图片解码，零额外解码开销）。

#include <Arduino.h>

// 初始化图片模块（挂载 LittleFS，首次自动格式化）并检查已有图片
void pictureInit();

// 设备上是否已保存有效图片
bool pictureExists();

// 开始上传图片（打开临时文件准备流式写入）
bool pictureUploadBegin();

// 写入一个上传数据块
void pictureUploadWrite(const uint8_t* data, size_t len);

// 结束上传：校验大小并替换正式图片文件，成功返回 true
bool pictureUploadEnd();

// 中止上传：关闭并删除临时文件
void pictureUploadAbort();

// 删除已保存的图片
void pictureDelete();

// 标记图片场景需要重绘（切换场景或图片变化后调用）
void pictureMarkDirty();

// 渲染图片场景：需要时从闪存整帧读入画布，之后保持静态展示
void pictureRender(uint32_t nowMs);
