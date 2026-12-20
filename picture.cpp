// ================= 图片静态显示模块实现 =================
// 单张 240x240 静态图片：网页端解码并转成 RGB565（大端字节序，与画布内存一致）后流式上传，
// 设备端直接写入默认分区表中的 "spiffs" 数据分区（原始 flash 读写，不依赖文件系统），
// 显示时整帧读入画布后静态展示，不做图片解码，内存占用极小。

#include "picture.h"
#include "display.h"
#include <esp_partition.h>

static const char* kMagic = "CAPIC001";                    // 图片头部标识（8 字节）
static const uint32_t kPicBytes = SCREEN_W * SCREEN_H * 2; // 一帧 240x240 RGB565 = 115200 字节
static const size_t kHeaderSize = 32;                      // 分区起始处保留 32 字节头
static const size_t kFlashOffset = kHeaderSize;            // 图片数据起始偏移
static const size_t kEraseBytes = ((kHeaderSize + kPicBytes + 4095) / 4096) * 4096; // 擦除长度（扇区对齐）

static const esp_partition_t* s_part = nullptr; // 数据分区
static bool s_hasImage = false;                 // 是否存在有效图片
static bool s_dirty = true;                     // 图片场景是否需要重新读入画布

static bool s_upOpen = false;      // 是否正在上传
static uint32_t s_upBytes = 0;     // 本次上传已接收的有效字节数
static uint32_t s_written = 0;     // 已提交到 flash 的数据字节数（始终 4 字节对齐）
static uint8_t s_wbuf[256] __attribute__((aligned(4))); // 4 字节对齐的写入中转缓冲
static size_t s_wlen = 0;          // 中转缓冲内字节数
static uint8_t s_hdr[kHeaderSize] __attribute__((aligned(4))); // 头部读写缓冲（4 字节对齐）

/**
 * 把写入缓冲中的整块数据提交到 flash（数据区偏移始终 4 字节对齐）
 */
static bool writeBlock(const uint8_t* data, size_t len) {
  if (s_part == nullptr) return false;
  if (len == 0) return true;
  if (esp_partition_write(s_part, kFlashOffset + s_written, data, len) != ESP_OK) return false;
  s_written += (uint32_t)len;
  return true;
}

/**
 * 使当前图片失效：把分区头前 4 字节写 0（破坏 magic，无需整区擦除）
 */
static void invalidateHeader() {
  if (s_part == nullptr) return;
  static const uint8_t zero4[4] __attribute__((aligned(4))) = {0, 0, 0, 0};
  esp_partition_write(s_part, 0, zero4, 4);
}

/**
 * 检查分区头部是否保存着有效图片
 */
static bool checkHeader() {
  if (s_part == nullptr) return false;
  if (esp_partition_read(s_part, 0, s_hdr, kHeaderSize) != ESP_OK) return false;
  if (memcmp(s_hdr, kMagic, 8) != 0) return false;
  uint32_t sz = 0;
  memcpy(&sz, s_hdr + 8, 4);
  return sz == kPicBytes;
}

/**
 * 初始化图片模块：定位数据分区并检查是否已有有效图片
 */
void pictureInit() {
  s_part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
  s_dirty = true;
  s_hasImage = checkHeader();
  Serial.printf("[pic] partition=%s hasImage=%d\n", s_part ? "spiffs" : "none", (int)s_hasImage);
}

/**
 * 设备上是否已保存有效图片
 */
bool pictureExists() {
  return s_part != nullptr && s_hasImage;
}

/**
 * 开始上传图片：擦除数据区并写入头部，准备流式接收
 */
bool pictureUploadBegin() {
  s_upOpen = false;
  s_upBytes = 0;
  s_written = 0;
  s_wlen = 0;
  if (s_part == nullptr) return false;
  // 擦除头部 + 一帧图片所需的扇区
  if (esp_partition_erase_range(s_part, 0, kEraseBytes) != ESP_OK) return false;
  // 写入头部：magic + 图片字节数
  memset(s_hdr, 0, kHeaderSize);
  memcpy(s_hdr, kMagic, 8);
  memcpy(s_hdr + 8, &kPicBytes, 4);
  if (esp_partition_write(s_part, 0, s_hdr, kHeaderSize) != ESP_OK) {
    invalidateHeader();
    return false;
  }
  s_upOpen = true;
  return true;
}

/**
 * 写入一个上传数据块：先经 4 字节对齐的中转缓冲，再提交到 flash
 */
void pictureUploadWrite(const uint8_t* data, size_t len) {
  if (!s_upOpen || data == nullptr || len == 0) return;
  if (s_upBytes + len > kPicBytes) {
    // 超出预期大小：标记失败，由结束阶段清理
    s_upBytes = kPicBytes + 1;
    return;
  }
  s_upBytes += (uint32_t)len;
  while (len > 0) {
    size_t room = sizeof(s_wbuf) - s_wlen;
    size_t n = (len < room) ? len : room;
    memcpy(s_wbuf + s_wlen, data, n);
    s_wlen += n;
    data += n;
    len -= n;
    if (s_wlen == sizeof(s_wbuf)) {
      if (!writeBlock(s_wbuf, s_wlen)) {
        s_upBytes = kPicBytes + 1;
        s_wlen = 0;
        return;
      }
      s_wlen = 0;
    }
  }
}

/**
 * 结束上传：刷出缓冲、校验大小，失败则使头部失效
 */
bool pictureUploadEnd() {
  if (!s_upOpen) return false;
  s_upOpen = false;
  bool ok = (s_upBytes == kPicBytes);
  if (ok) {
    if (s_wlen > 0) {
      // 补齐到 4 字节边界后写入（尾部补 0 不影响有效数据）
      size_t pad = (4 - (s_wlen % 4)) % 4;
      memset(s_wbuf + s_wlen, 0, pad);
      ok = writeBlock(s_wbuf, s_wlen + pad);
    }
    if (s_written != kPicBytes) ok = false;
  }
  s_wlen = 0;
  if (!ok) {
    invalidateHeader();
    s_upBytes = 0;
    return false;
  }
  s_hasImage = true;
  s_dirty = true;
  return true;
}

/**
 * 中止上传：使头部失效并清理上传状态
 */
void pictureUploadAbort() {
  s_upOpen = false;
  s_upBytes = 0;
  s_wlen = 0;
  invalidateHeader();
}

/**
 * 删除已保存的图片：擦除包含头部的第一个扇区
 */
void pictureDelete() {
  if (s_part != nullptr) {
    esp_partition_erase_range(s_part, 0, 4096);
  }
  s_hasImage = false;
  s_dirty = true;
}

/**
 * 标记图片场景需要重绘（切换场景或图片变化后调用）
 */
void pictureMarkDirty() {
  s_dirty = true;
}

/**
 * 渲染图片场景：只在需要时从 flash 整帧读入画布，之后保持静态展示
 */
void pictureRender(uint32_t nowMs) {
  (void)nowMs;
  if (fb == nullptr) return;
  if (!s_dirty) return;
  s_dirty = false;

  if (s_part != nullptr && s_hasImage) {
    // 经 256 字节对齐缓冲分块读入画布，避免 flash 读取的对齐限制
    uint8_t* dst = (uint8_t*)fb;
    uint32_t done = 0;
    bool ok = true;
    while (done < kPicBytes) {
      size_t n = sizeof(s_wbuf);
      if (kPicBytes - done < n) n = (size_t)(kPicBytes - done);
      if (esp_partition_read(s_part, kFlashOffset + done, s_wbuf, n) != ESP_OK) {
        ok = false;
        break;
      }
      memcpy(dst + done, s_wbuf, n);
      done += (uint32_t)n;
    }
    if (ok) return;
  }

  // 没有图片：显示提示画面
  gfxClear(RGB565(4, 6, 12));
  drawTextCentered(SCREEN_W / 2, 100, "NO IMAGE", 2, RGB565(0, 220, 255));
  drawTextCentered(SCREEN_W / 2, 128, "UPLOAD VIA WEB", 1, RGB565(120, 140, 160));
}
