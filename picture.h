#pragma once
// ================= 图片显示模块（静态图 + GIF 动画）=================
// 静态图：网页端把任意图片解码、裁剪缩放并转成 240x240 RGB565（大端）后上传，
//         设备端直接写入 flash，显示时整帧读入画布。
// GIF 动画：网页端解析 GIF 各帧、裁剪缩放为 240x240、生成全局 256 色调色板、
//         每帧转索引 + RLE 压缩后上传；设备端按帧延时读 flash、流式解压到画布、推屏。
// 两种格式共享同一个 spiffs 数据分区，后上传会覆盖前上传。

#include <Arduino.h>
#include "display.h"

// 固定头大小（分区起始保留的统一头部）
#define PIC_HDR_SIZE 32
// 静态图单帧字节数（240×240×2）
#define PIC_STATIC_BYTES (SCREEN_W * SCREEN_H * 2)

/**
 * 动画元数据（只读，由 pictureGetMeta 填充）
 */
struct PictureMeta {
  bool valid;          // 是否存在有效图片
  bool animated;       // 类型：false 静态 RGB565，true 动画索引帧 + RLE
  uint16_t frames;     // 动画帧数（静态图固定 1）
  uint32_t durationMs; // 动画总时长（静态图固定 0）
  uint32_t totalBytes; // 数据总大小（含固定头）
};

/**
 * 初始化图片模块：定位 spiffs 数据分区并检查已保存的图片类型
 */
void pictureInit();

/**
 * 设备上是否已保存有效图片（静态或动画均算）
 */
bool pictureExists();

/**
 * 查询数据分区总容量（字节），网页端据此估算可上传的 GIF 体积
 */
uint32_t picturePartitionSize();

/**
 * 查询当前已保存图片的元数据（类型、帧数、时长等）
 */
PictureMeta pictureGetMeta();

/**
 * 当前图片是否为 GIF 动画（无图片或静态图返回 false）
 */
bool pictureIsAnimated();

/**
 * 开始上传：擦除从分区起始到 totalBytes 上扇区对齐处的全部 flash，
 * 后续 pictureUploadWrite 从偏移 0 开始顺序写入。
 * 静态图上传时传 totalBytes = PIC_HDR_SIZE + PIC_STATIC_BYTES；
 * 动画上传时由网页端先算好总字节数再传。
 */
bool pictureUploadBegin(uint32_t totalBytes);

/**
 * 写入一个上传数据块（4 字节对齐后提交 flash）
 */
void pictureUploadWrite(const uint8_t* data, size_t len);

/**
 * 结束上传：刷出缓冲、校验长度并解析头部，失败则使头部失效
 */
bool pictureUploadEnd();

/**
 * 中止上传：使头部失效并清理上传状态
 */
void pictureUploadAbort();

/**
 * 删除已保存的图片：擦除头部所在扇区即可
 */
void pictureDelete();

/**
 * 标记图片场景需要重绘（切换场景或上传新图后调用）
 */
void pictureMarkDirty();

/**
 * 渲染图片场景：
 * - 静态图：按需一次性读入画布，由 appRender 统一推屏；
 * - 动画：按帧延时循环播放，本函数自行解压到画布并调用 displayPresent 推屏，
 *   同时把 pictureAnimAutoPresent 置 1 通知 appRender 不要重复推屏；
 * - 无图片：显示提示画面。
 */
void pictureRender(uint32_t nowMs);

/**
 * 动画渲染自行推屏标记：appRender 在调用 pictureRender 前清零，
 * pictureRender 在动画模式下完成一次推屏后置 1；appRender 据此跳过自己的推屏。
 */
extern uint8_t pictureAnimAutoPresent;
