#ifndef __INCLUDE_INTR_H__
#define __INCLUDE_INTR_H__

#include "gba/gba.h"
#include "types.h"

// 割り込みの番号, IE / IF のビット番号と同じ (INTR_FLAG_X == 1 << INTR_X), InterruptManager.table の添字
enum IntrIndex {
  INTR_VBLANK,
  INTR_HBLANK,
  INTR_VCOUNT,
  INTR_TIMER0,
  INTR_TIMER1,
  INTR_TIMER2,
  INTR_TIMER3,
  INTR_SERIAL,
  INTR_DMA0,
  INTR_DMA1,
  INTR_DMA2,
  INTR_DMA3,
  INTR_KEYPAD,
  INTR_GAMEPAK,
  INTR_COUNT,
};

// DMA の転送元, 転送先, 制御値 (DMAnCNT) の組, レジスタにそのまま書く値なのでアドレスも u32 で持つ
typedef struct DmaParams {
  u32 src;  // 0x00
  u32 dst;  // 0x04
  u32 cnt;  // 0x08
} DmaParams;
static_assert(sizeof(DmaParams) == 12);

// ラスターエフェクト用の転送, HBlank ごとに CPU で curDst へ countPerLine 個ずつコピーする (HBlank DMA を CPU で真似たもの)
typedef struct RasterTransfer {
  void* curSrc;      // 0x00, 今のフレームの転送元, VBlank で nextSrc を写す
  u16* curDst;       // 0x04, 今のフレームの転送先, VBlank で nextDst を写す
  u32 curCnt;        // 0x08, 今のフレームの制御値 (DMAnCNT と同じ形), VBlank で nextCnt を写す, 0 なら転送しない
  u16* src;          // 0x0C, コピー中の転送元, HBlank ごとに進む
  void* nextSrc;     // 0x10, 次のフレームの転送元
  void* nextDst;     // 0x14, 次のフレームの転送先
  u32 nextCnt;       // 0x18, 次のフレームの制御値, 0 なら要求なし
  s16 srcStep;       // 0x1C, 1 個ごとに転送元を進める量, curCnt が転送元固定なら 0
  s16 dstStep;       // 0x1E, 1 個ごとに転送先を進める量
  u16 countPerLine;  // 0x20, 1 行あたりのコピー数
  u16 _;             // 0x22, padding
} RasterTransfer;
static_assert(sizeof(RasterTransfer) == 36);

typedef struct InterruptManager {
  VoidFunc table[INTR_COUNT];         // 0x000, 割り込みごとの処理, 添字は enum IntrIndex, Intr_Init が sIntrTableTemplate を写す
  u32 main[72];                       // 0x038, IntrMain(0x080001bc) が ここにコピーされる
  void (*vblankCallback)(void);       // 0x158
  void (*hblankCallback)(void);       // 0x15C
  u32 frame;                          // 0x160, ゲーム開始時から経過したフレーム数
  vu8 vblankCount;                    // 0x164, 前のゲームフレームから数えた VBlank の回数, Process_System はこれが vblanksPerFrame に届くまで待って 0 に戻す
  vu8 vblanksPerFrame;                // 0x165, 1 フレームに使う VBlank の数, x にするとゲームスピードが 1/x になる
  u8 lyc;                             // 0x166, hblankCallback を呼ぶ行 (VCount 割り込みの比較値)
  u8 intrLock;                        // 0x167, 処理中の割り込み (INTR_FLAG_*), 同じ割り込みが重ねて走らないようにする
  DmaParams rasterDma;                // 0x168, 今のフレームのラスターエフェクト用の HBlank DMA (DMA0)
  DmaParams nextRasterDma;            // 0x174, 次のフレームのラスターエフェクト用の HBlank DMA の要求
  RasterTransfer rasterTransfers[2];  // 0x180, [0] は nextRasterDma が空なら DMA0 で, 空いていなければ CPU で転送する, [1] は常に CPU で転送する
} InterruptManager;
static_assert(sizeof(InterruptManager) == 456);

extern InterruptManager gIntrManager;  // 0x03001590

void Intr_Init(void);
void Intr_StartRasterCopy(void);
void Intr_FlushRaster(void);
void Intr_StartRasterDma(void);

#define Intr_RequestRaster16(srcAddr, destAddr, bytesize)                                                                                      \
  {                                                                                                                                            \
    gIntrManager.nextRasterDma.src = ((u32)((void*)(srcAddr)));                                                                                \
    gIntrManager.nextRasterDma.dst = (destAddr);                                                                                               \
    gIntrManager.nextRasterDma.cnt = (((DMA_ENABLE | DMA_START_HBLANK | DMA_REPEAT | DMA_DEST_RELOAD | DMA_16BIT) << 16) | ((bytesize) >> 1)); \
    gIntrManager.nextRasterDma.cnt;                                                                                                            \
  }

#define Intr_RequestRaster32(srcAddr, destAddr, bytesize)                                                                                      \
  {                                                                                                                                            \
    gIntrManager.nextRasterDma.src = ((u32)((void*)(srcAddr)));                                                                                \
    gIntrManager.nextRasterDma.dst = (destAddr);                                                                                               \
    gIntrManager.nextRasterDma.cnt = (((DMA_ENABLE | DMA_START_HBLANK | DMA_REPEAT | DMA_DEST_RELOAD | DMA_32BIT) << 16) | ((bytesize) >> 2)); \
    gIntrManager.nextRasterDma.cnt;                                                                                                            \
  }

#endif  // __INCLUDE_INTR_H__
