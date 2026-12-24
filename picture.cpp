// ================= 图片显示模块实现（静态图 + GIF 动画）=================
// 统一固定头 32 字节：magic(8) + totalBytes(4, 大端) + 保留(20)
//   静态图：magic = "CAIM001S"，后接 240x240x2 字节 RGB565（大端，与画布内存一致）
//   动画：  magic = "CAIM002A"，后接：
//           偏移 32  : uint16 paletteCount (256, 大端)
//           偏移 34  : uint16 frameCount (大端)
//           偏移 36  : 调色板 256 项 × uint16 RGB565（大端），共 512 字节
//           偏移 548 : 帧表 frameCount × 8 字节 {uint32 offset(大端), uint16 size(大端), uint16 delayMs(大端)}
//           帧数据区 : 各帧 PackBits 风格 RLE 数据
// 另兼容旧版 "CAPIC001"（magic + 小端 uint32 尺寸 + 32 字节头后 115200 字节 RGB565）。
// 动画解码采用流式读取，不额外占用整帧缓冲；只保留调色板与帧表等小结构。

#include "picture.h"
#include "display.h"
#include "settings.h"
#include <esp_partition.h>

#define PIC_MAGIC_STATIC "CAIM001S"
#define PIC_MAGIC_ANIM   "CAIM002A"
#define PIC_MAGIC_LEGACY "CAPIC001"

#define ANIM_META_OFFSET     PIC_HDR_SIZE                              // 32
#define ANIM_PALETTE_OFFSET  (ANIM_META_OFFSET + 4)                    // 36
#define ANIM_PALETTE_BYTES   (256 * 2)                                 // 512
#define ANIM_TABLE_OFFSET    (ANIM_PALETTE_OFFSET + ANIM_PALETTE_BYTES) // 548
#define ANIM_MAX_FRAMES      120

// 动画帧描述：帧数据在分区内的绝对偏移、RLE 字节数、显示延时
struct AnimFrameDesc {
  uint32_t offset;
  uint16_t size;
  uint16_t delayMs;
};

static const esp_partition_t* s_part = nullptr; // spiffs 数据分区
static uint32_t s_partSize = 0;                 // 分区总容量

static bool s_hasImage = false;   // 是否存在有效图片
static bool s_isAnimated = false; // 是否为动画
static uint16_t s_frames = 0;     // 动画帧数
static uint32_t s_durationMs = 0; // 动画总时长
static uint32_t s_totalBytes = 0; // 数据总大小（含头）
static bool s_dirty = true;       // 是否需要重新读入画布

// 动画播放状态
static uint16_t s_curFrame = 0;      // 下一帧要显示的帧号
static uint32_t s_nextFrameAtMs = 0; // 下一帧应显示的时间点
static uint16_t s_paletteCount = 0;  // 调色板有效色数
static uint16_t s_palette[256];      // 调色板（已交换为画布内部大端序）
static AnimFrameDesc s_frameDesc[ANIM_MAX_FRAMES];

uint8_t pictureAnimAutoPresent = 0; // 动画自行推屏标记（供 app.cpp 检测）

// 上传状态
static bool s_upOpen = false;
static uint32_t s_upBytes = 0;         // 本次上传已接收的字节数
static uint32_t s_upTotalExpected = 0; // 本次上传预期总字节数
static uint32_t s_written = 0;         // 已提交到 flash 的字节数
static uint8_t s_wbuf[256] __attribute__((aligned(4))); // 4 字节对齐写入中转缓冲
static size_t s_wlen = 0;                               // 中转缓冲内字节数
static uint8_t s_hdr[PIC_HDR_SIZE] __attribute__((aligned(4))); // 头部读写缓冲

// 解析头部用的临时缓冲（放静态区避免占栈）
static uint8_t s_tmpPal[ANIM_PALETTE_BYTES] __attribute__((aligned(4)));
static uint8_t s_tmpTbl[ANIM_MAX_FRAMES * 8] __attribute__((aligned(4)));

/**
 * 大端序读取 16 位整数
 */
static inline uint16_t be16(const uint8_t* p) {
  return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

/**
 * 大端序读取 32 位整数
 */
static inline uint32_t be32(const uint8_t* p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

/**
 * 从 flash 读取一段数据（封装 esp_partition_read）
 */
static bool flashRead(uint32_t off, uint8_t* out, uint32_t len) {
  if (s_part == nullptr) return false;
  return esp_partition_read(s_part, off, out, len) == ESP_OK;
}

/**
 * 使当前图片失效：擦除包含固定头的第一个 4KB 扇区
 */
static void invalidateHeader() {
  if (s_part != nullptr) esp_partition_erase_range(s_part, 0, 4096);
  s_hasImage = false;
  s_isAnimated = false;
  s_frames = 0;
  s_durationMs = 0;
  s_totalBytes = 0;
}

/**
 * 解析分区固定头并填充模块状态，返回是否存在有效图片。
 * 支持新版静态/动画格式以及旧版 CAPIC001 静态格式。
 */
static bool parseHeader() {
  if (s_part == nullptr) return false;
  if (!flashRead(0, s_hdr, PIC_HDR_SIZE)) return false;

  // 新版静态图
  if (memcmp(s_hdr, PIC_MAGIC_STATIC, 8) == 0) {
    uint32_t total = be32(s_hdr + 8);
    if (total < (uint32_t)PIC_HDR_SIZE + PIC_STATIC_BYTES || total > s_partSize) return false;
    s_isAnimated = false;
    s_frames = 1;
    s_durationMs = 0;
    s_totalBytes = total;
    s_paletteCount = 0;
    s_hasImage = true;
    return true;
  }

  // 新版动画
  if (memcmp(s_hdr, PIC_MAGIC_ANIM, 8) == 0) {
    uint32_t total = be32(s_hdr + 8);
    if (total < ANIM_TABLE_OFFSET || total > s_partSize) return false;

    // 读调色板色数与帧数（均为 uint16 大端）
    if (!flashRead(ANIM_META_OFFSET, s_tmpTbl, 4)) return false;
    uint16_t palCount = be16(s_tmpTbl);
    uint16_t frames = be16(s_tmpTbl + 2);
    if (palCount == 0 || palCount > 256 || frames == 0 || frames > ANIM_MAX_FRAMES) return false;
    uint32_t tableEnd = (uint32_t)ANIM_TABLE_OFFSET + (uint32_t)frames * 8;
    if (total < tableEnd) return false;

    // 读调色板，并预交换为画布内部大端序，解码时可直接写入 fb
    if (!flashRead(ANIM_PALETTE_OFFSET, s_tmpPal, ANIM_PALETTE_BYTES)) return false;
    for (int i = 0; i < 256; i++) {
      uint16_t c = be16(s_tmpPal + i * 2);
      s_palette[i] = (uint16_t)((c >> 8) | (c << 8));
    }

    // 读帧表并校验每帧范围
    if (!flashRead(ANIM_TABLE_OFFSET, s_tmpTbl, (uint32_t)frames * 8)) return false;
    uint32_t dur = 0;
    for (uint16_t i = 0; i < frames; i++) {
      const uint8_t* fe = s_tmpTbl + i * 8;
      uint32_t off = be32(fe);
      uint16_t sz = be16(fe + 4);
      uint16_t dl = be16(fe + 6);
      if (sz == 0 || off < tableEnd || off + (uint32_t)sz > total) return false;
      s_frameDesc[i].offset = off;
      s_frameDesc[i].size = sz;
      s_frameDesc[i].delayMs = (dl == 0) ? 80 : dl;
      dur += s_frameDesc[i].delayMs;
    }

    s_paletteCount = palCount;
    s_frames = frames;
    s_durationMs = dur;
    s_totalBytes = total;
    s_isAnimated = true;
    s_curFrame = 0;
    s_nextFrameAtMs = 0;
    s_hasImage = true;
    return true;
  }

  // 旧版静态图（magic + 小端 uint32 尺寸）
  if (memcmp(s_hdr, PIC_MAGIC_LEGACY, 8) == 0) {
    uint32_t sz = (uint32_t)s_hdr[8] | ((uint32_t)s_hdr[9] << 8) |
                  ((uint32_t)s_hdr[10] << 16) | ((uint32_t)s_hdr[11] << 24);
    if (sz != PIC_STATIC_BYTES) return false;
    s_isAnimated = false;
    s_frames = 1;
    s_durationMs = 0;
    s_totalBytes = (uint32_t)PIC_HDR_SIZE + PIC_STATIC_BYTES;
    s_paletteCount = 0;
    s_hasImage = true;
    return true;
  }

  return false;
}

/**
 * 初始化图片模块：定位 spiffs 分区，解析头部获取图片类型与动画元数据
 */
void pictureInit() {
  s_part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
  s_partSize = (s_part != nullptr) ? s_part->size : 0;
  s_dirty = true;
  s_hasImage = false;
  s_isAnimated = false;
  s_frames = 0;
  s_durationMs = 0;
  s_totalBytes = 0;
  if (s_part != nullptr) parseHeader();
  Serial.printf("[pic] partition=%s size=%u hasImage=%d anim=%d frames=%u\n",
                s_part ? "spiffs" : "none", (unsigned)s_partSize,
                (int)s_hasImage, (int)s_isAnimated, (unsigned)s_frames);
}

/**
 * 设备上是否已保存有效图片
 */
bool pictureExists() {
  return s_part != nullptr && s_hasImage;
}

/**
 * 查询数据分区总容量（字节）
 */
uint32_t picturePartitionSize() {
  return s_partSize;
}

/**
 * 查询当前已保存图片的元数据
 */
PictureMeta pictureGetMeta() {
  PictureMeta m;
  memset(&m, 0, sizeof(m));
  m.valid = s_hasImage;
  m.animated = s_isAnimated;
  m.frames = s_frames;
  m.durationMs = s_durationMs;
  m.totalBytes = s_totalBytes;
  return m;
}

/**
 * 当前图片是否为 GIF 动画（无图片或静态图返回 false）
 */
bool pictureIsAnimated() { return s_hasImage && s_isAnimated; }

/**
 * 顺序写入 flash：从当前 s_written 偏移开始写
 */
static bool writeBlock(const uint8_t* data, size_t len) {
  if (s_part == nullptr) return false;
  if (len == 0) return true;
  if (esp_partition_write(s_part, s_written, data, len) != ESP_OK) return false;
  s_written += (uint32_t)len;
  return true;
}

/**
 * 开始上传：按 totalBytes 计算需擦除的扇区并擦除，重置写入状态
 */
bool pictureUploadBegin(uint32_t totalBytes) {
  s_upOpen = false;
  s_upBytes = 0;
  s_written = 0;
  s_wlen = 0;
  if (s_part == nullptr || totalBytes < PIC_HDR_SIZE || totalBytes > s_partSize) return false;
  uint32_t eraseBytes = ((totalBytes + 4095) / 4096) * 4096;
  if (eraseBytes < 4096) eraseBytes = 4096;
  if (eraseBytes > s_partSize) eraseBytes = s_partSize;
  if (esp_partition_erase_range(s_part, 0, eraseBytes) != ESP_OK) return false;
  s_upTotalExpected = totalBytes;
  s_upOpen = true;
  return true;
}

/**
 * 写入一个上传数据块：经 256 字节中转缓冲凑满后提交 flash
 */
void pictureUploadWrite(const uint8_t* data, size_t len) {
  if (!s_upOpen || data == nullptr || len == 0) return;
  if (s_upBytes + len > s_upTotalExpected) {
    // 超出预期大小：标记失败，由结束阶段清理
    s_upBytes = s_upTotalExpected + 1;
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
        s_upBytes = s_upTotalExpected + 1;
        s_wlen = 0;
        return;
      }
      s_wlen = 0;
    }
  }
}

/**
 * 结束上传：刷出尾部缓冲（补齐 4 字节对齐）、校验长度并解析头部
 */
bool pictureUploadEnd() {
  if (!s_upOpen) return false;
  s_upOpen = false;
  bool ok = (s_upBytes == s_upTotalExpected);
  if (ok && s_wlen > 0) {
    size_t pad = (4 - (s_wlen % 4)) % 4;
    memset(s_wbuf + s_wlen, 0, pad);
    ok = writeBlock(s_wbuf, s_wlen + pad);
  }
  s_wlen = 0;
  if (!ok || s_written < s_upTotalExpected) {
    invalidateHeader();
    s_upBytes = 0;
    return false;
  }
  if (!parseHeader()) {
    invalidateHeader();
    return false;
  }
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
 * 删除已保存的图片：擦除头部所在扇区即可
 */
void pictureDelete() {
  invalidateHeader();
  s_dirty = true;
}

/**
 * 标记图片场景需要重绘
 */
void pictureMarkDirty() {
  s_dirty = true;
}

/**
 * flash 流式读取器：每次读一小块，供 RLE 解码逐字节消费。
 * 读取缓冲为全局 4 字节对齐数组，且帧数据在网页端已按 4 字节补齐，
 * 因此每次 esp_partition_read 的地址与长度均 4 字节对齐，走对齐快速路径
 * （非对齐读取在 ESP-IDF 中会走内部临时缓冲分配，堆紧张时可能失败导致 FRAME ERR）。
 */
struct FlashStream {
  uint32_t addr;   // 下一个待读 flash 地址
  uint32_t remain; // 剩余未读字节数
  uint16_t pos;    // 缓冲内当前位置
  uint16_t len;    // 缓冲有效长度
};

static uint8_t s_streamBuf[256] __attribute__((aligned(4))); // 流式读取缓冲（全局对齐）

/**
 * 读取一段 4 字节对齐的 flash 数据，失败时重试一次
 */
static bool flashReadAligned(uint32_t addr, uint8_t* out, uint32_t len) {
  for (int attempt = 0; attempt < 2; attempt++) {
    if (esp_partition_read(s_part, addr, out, len) == ESP_OK) return true;
  }
  return false;
}

/**
 * 填满流式读取器缓冲，返回是否读到数据
 */
static bool streamFill(FlashStream& st) {
  if (st.remain == 0) return false;
  uint32_t n = (st.remain < sizeof(s_streamBuf)) ? st.remain : (uint32_t)sizeof(s_streamBuf);

  if ((st.addr & 3u) == 0) {
    uint32_t alignedN = n & ~3u;
    if (alignedN > 0) {
      if (!flashReadAligned(st.addr, s_streamBuf, alignedN)) return false;
      st.addr += alignedN;
      st.remain -= alignedN;
      st.pos = 0;
      st.len = (uint16_t)alignedN;
      return true;
    }
    // 剩余不足 4 字节（兼容未补齐的旧数据）：对齐读 4 字节后取前 n 字节
    uint8_t tmp[4] __attribute__((aligned(4)));
    if (!flashReadAligned(st.addr, tmp, 4)) return false;
    for (uint32_t i = 0; i < n; i++) s_streamBuf[i] = tmp[i];
    st.addr += n;
    st.remain -= n;
    st.pos = 0;
    st.len = (uint16_t)n;
    return true;
  }

  // 兜底：非对齐偏移（新格式不会出现），通过对齐读取逐字节拼出
  for (uint32_t i = 0; i < n; i++) {
    uint32_t a = st.addr + i;
    uint8_t tmp[4] __attribute__((aligned(4)));
    if (!flashReadAligned(a & ~3u, tmp, 4)) return false;
    s_streamBuf[i] = tmp[a & 3u];
  }
  st.addr += n;
  st.remain -= n;
  st.pos = 0;
  st.len = (uint16_t)n;
  return true;
}

/**
 * 从流中取下一个字节，流结束返回 -1
 */
static int streamNext(FlashStream& st) {
  if (st.pos >= st.len) {
    if (!streamFill(st)) return -1;
  }
  return s_streamBuf[st.pos++];
}

/**
 * 把指定帧的 RLE 数据流式解码并直接写入画布 fb（调色板已预交换为大端序）
 * RLE 规则：控制字节 c
 *   c < 128  : 后续 c+1 个字节为字面量像素索引（各 1 像素）
 *   c >= 128 : 后续 1 个字节为像素索引，重复 (c - 128 + 2) 次
 */
static bool decodeFrameToFb(uint16_t frameIdx) {
  if (frameIdx >= s_frames || fb == nullptr) return false;
  const AnimFrameDesc& fd = s_frameDesc[frameIdx];
  FlashStream st;
  st.addr = fd.offset;
  st.remain = fd.size;
  st.pos = 0;
  st.len = 0;

  const uint32_t totalPixels = (uint32_t)PIC_STATIC_BYTES / 2; // 240*240 = 57600
  uint32_t out = 0;
  uint16_t* dst = fb;

  while (out < totalPixels) {
    int c = streamNext(st);
    if (c < 0) break;
    if (c < 128) {
      uint32_t n = (uint32_t)c + 1;
      for (uint32_t i = 0; i < n && out < totalPixels; i++) {
        int b = streamNext(st);
        if (b < 0) return false;
        dst[out++] = s_palette[(uint8_t)b];
      }
    } else {
      int b = streamNext(st);
      if (b < 0) return false;
      uint32_t n = (uint32_t)(c - 128 + 2);
      uint16_t col = s_palette[(uint8_t)b];
      for (uint32_t i = 0; i < n && out < totalPixels; i++) dst[out++] = col;
    }
  }
  return out == totalPixels;
}

/**
 * 渲染图片场景：
 * - 静态图：dirty 时整帧读入画布，由 appRender 统一推屏；
 * - 动画：按帧延时循环播放，解码到画布后自行推屏并置 pictureAnimAutoPresent=1；
 * - 无图片：显示提示画面。
 */
void pictureRender(uint32_t nowMs) {
  if (fb == nullptr) return;

  if (s_part != nullptr && s_hasImage) {
    if (!s_isAnimated) {
      // 静态图：仅在 dirty 时读一次，之后由 appRender 统一推屏
      if (!s_dirty) return;
      uint8_t* dst = (uint8_t*)fb;
      uint32_t done = 0;
      bool ok = true;
      while (done < PIC_STATIC_BYTES) {
        size_t n = sizeof(s_wbuf);
        if (PIC_STATIC_BYTES - done < n) n = (size_t)(PIC_STATIC_BYTES - done);
        if (!flashRead(PIC_HDR_SIZE + done, s_wbuf, n)) { ok = false; break; }
        memcpy(dst + done, s_wbuf, n);
        done += (uint32_t)n;
      }
      s_dirty = false;
      if (ok) return;
    } else {
      // 动画：到达下一帧时间点（或刚切换/上传）则解码并推屏
      if (s_dirty || (int32_t)(nowMs - s_nextFrameAtMs) >= 0) {
        uint16_t curIdx = s_curFrame;
        uint16_t delayMs = s_frameDesc[curIdx].delayMs;
        // 解码失败时重试一次，仍失败才显示错误提示（避免偶发读取失败直接闪错）
        if (!decodeFrameToFb(curIdx) && !decodeFrameToFb(curIdx)) {
          gfxClear(RGB565(24, 4, 8));
          drawTextCentered(SCREEN_W / 2, 120, "FRAME ERR", 2, RGB565(255, 80, 80));
        }
        s_curFrame = (uint16_t)((curIdx + 1) % s_frames);
        s_nextFrameAtMs = nowMs + delayMs;
        s_dirty = false;
        pictureAnimAutoPresent = 1;
        displayPresent(settings.offsetX, settings.offsetY);
      }
      return;
    }
  }

  // 没有图片：显示提示画面
  gfxClear(RGB565(4, 6, 12));
  drawTextCentered(SCREEN_W / 2, 96, "NO IMAGE", 2, RGB565(0, 220, 255));
  drawTextCentered(SCREEN_W / 2, 124, "UPLOAD VIA WEB", 1, RGB565(120, 140, 160));
  drawTextCentered(SCREEN_W / 2, 148, "STATIC OR GIF", 1, RGB565(120, 140, 160));
}
