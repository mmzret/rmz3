#include "intr.h"

#include "global.h"

InterruptManager gIntrManager;  // 0x03001590

// DmaSet と同じ手順で書くが, レジスタごとのアドレスに書く (DmaSet は先頭のアドレスからのずれで書くので命令が変わる)
#define DmaSetRegs(dmaNum, src, dest, control) \
  {                                            \
    REG_DMA##dmaNum##SAD = (src);              \
    REG_DMA##dmaNum##DAD = (dest);             \
    REG_DMA##dmaNum##CNT = (control);          \
    REG_DMA##dmaNum##CNT;                      \
  }

extern u16 INTR_CHECK;

void Timer3Intr(void);
void SerialCB(void);
static void Intr_HBlankRaster0(void);
static void Intr_HBlankRaster1(void);
static void Intr_HBlankRasterBoth(void);

static void Intr_Dummy(void);
static void Intr_VBlank(void);
static void Intr_VCount(void);

extern void IntrMain(void);  // src/crt0.s, gIntrManager.main に写して IWRAM から実行する割り込みの入り口

static VoidFunc sIntrTableTemplate[INTR_COUNT] = {
    [INTR_VBLANK] = Intr_VBlank,
    [INTR_HBLANK] = Intr_Dummy,
    [INTR_VCOUNT] = Intr_VCount,
    [INTR_TIMER0] = Intr_Dummy,
    [INTR_TIMER1] = Intr_Dummy,
    [INTR_TIMER2] = Intr_Dummy,
    [INTR_TIMER3] = Timer3Intr,
    [INTR_SERIAL] = SerialCB,
    [INTR_DMA0] = Intr_Dummy,
    [INTR_DMA1] = Intr_Dummy,
    [INTR_DMA2] = Intr_Dummy,
    [INTR_DMA3] = Intr_Dummy,
    [INTR_KEYPAD] = Intr_Dummy,
    [INTR_GAMEPAK] = Intr_Dummy,
};  // 0x080FEC74

// CPU で写すラスター転送のビット, Intr_StartRasterCopy が足し合わせて sHBlankIntrs を引く
#define RASTER_COPY_0 (1 << 0)  // rasterTransfers[0] を写す
#define RASTER_COPY_1 (1 << 1)  // rasterTransfers[1] を写す

// HBlank 割り込みの関数, 使うラスター転送の組み合わせ (RASTER_COPY_*) で引く
static const VoidFunc sHBlankIntrs[4] = {
    [0] = NULL,
    [RASTER_COPY_0] = Intr_HBlankRaster0,
    [RASTER_COPY_1] = Intr_HBlankRaster1,
    [RASTER_COPY_0 | RASTER_COPY_1] = Intr_HBlankRasterBoth,
};  // 0x08338C90

static void Intr_CopyRasterLine(RasterTransfer* t);

// 割り込みを使えるようにする, 割り込み表を写し, 割り込みの入り口 (IntrMain) を IWRAM に写して BIOS から呼ばれるようにする
void Intr_Init(void) {
  s32 i;
  for (i = 0; i < INTR_COUNT; i++) {
    gIntrManager.table[i] = sIntrTableTemplate[i];
  }
  DmaCopy32(3, IntrMain, gIntrManager.main, sizeof(gIntrManager.main));
  INTR_VECTOR_PTR = gIntrManager.main;

  gIntrManager.vblankCallback = NULL;
  gIntrManager.hblankCallback = NULL;
  gIntrManager.lyc = 0;
  REG_IME = 1;
  REG_IE = INTR_FLAG_GAMEPAK | INTR_FLAG_VCOUNT | INTR_FLAG_VBLANK;
  REG_DISPSTAT = DISPSTAT_VCOUNT_INTR | DISPSTAT_VBLANK_INTR;
  gIntrManager.vblanksPerFrame = 1;
  gIntrManager.vblankCount = 0;
  gIntrManager.frame = 0;
  gIntrManager.intrLock = 0;
  gIntrManager.rasterDma.cnt = gIntrManager.nextRasterDma.cnt = 0;
  gIntrManager.rasterTransfers[0].curCnt = gIntrManager.rasterTransfers[0].nextCnt = 0;
  gIntrManager.rasterTransfers[1].curCnt = gIntrManager.rasterTransfers[1].nextCnt = 0;
}

// 割り込み全体を有効にする
static void UNUSED Intr_Enable(void) { REG_IME = 1; }

// 次のフレーム用に予約されたラスター転送を今のフレームのものにして, DMA0 と CPU での転送を始める, 毎フレーム呼ばれる
void Intr_FlushRaster(void) {
  RasterTransfer* tr = gIntrManager.rasterTransfers;
  if (gIntrManager.nextRasterDma.cnt) {
    gIntrManager.rasterDma.src = gIntrManager.nextRasterDma.src;
    gIntrManager.rasterDma.dst = gIntrManager.nextRasterDma.dst;
    gIntrManager.rasterDma.cnt = gIntrManager.nextRasterDma.cnt;
    gIntrManager.nextRasterDma.cnt = 0;
  } else if (tr->nextCnt) {
    gIntrManager.rasterDma.src = (u32)tr->nextSrc;
    gIntrManager.rasterDma.dst = (u32)tr->nextDst;
    gIntrManager.rasterDma.cnt = tr->nextCnt;
    tr->nextCnt = 0;
  } else {
    gIntrManager.rasterDma.cnt = 0;
  }
  Intr_StartRasterDma();

  tr->curSrc = tr->nextSrc;
  tr->curDst = tr->nextDst;
  tr->curCnt = tr->nextCnt;
  tr->nextCnt = 0;

  tr = &tr[1];
  tr->curSrc = tr->nextSrc;
  tr->curDst = tr->nextDst;
  tr->curCnt = tr->nextCnt;
  tr->nextCnt = 0;
  Intr_StartRasterCopy();
}

// 使わない割り込みに入れておく空の処理
static void Intr_Dummy(void) { return; }

// VBlank 割り込み, ゲーム速度用のフレームを数え, vblankCallback を呼んでから今のフレームのラスター転送を始め直す
static void Intr_VBlank(void) {
  if ((gIntrManager.intrLock & INTR_FLAG_VBLANK) == 0) {
    gIntrManager.intrLock |= INTR_FLAG_VBLANK;
    INTR_CHECK = 1;
    gIntrManager.vblankCount++;
    if (gIntrManager.vblankCallback != NULL) {
      gIntrManager.vblankCallback();
    }
    Intr_StartRasterDma();
    Intr_StartRasterCopy();
    gIntrManager.intrLock ^= INTR_FLAG_VBLANK;
  }
}

// VCount 割り込み, 画面の先頭の行でフレームを数え, lyc の行で hblankCallback を呼ぶ
static void Intr_VCount(void) {
  vu16 y = REG_VCOUNT;
  if ((gIntrManager.intrLock & INTR_FLAG_HBLANK) == 0) {
    gIntrManager.intrLock |= INTR_FLAG_HBLANK;
    if (y == 0) {
      gIntrManager.frame++;
    }
    if ((y == gIntrManager.lyc) && (gIntrManager.hblankCallback != NULL)) {
      gIntrManager.hblankCallback();
    }
    if (y < gIntrManager.lyc) {
      REG_DISPSTAT_H = gIntrManager.lyc;
    } else {
      REG_DISPSTAT_H = 0;
    }
    gIntrManager.intrLock ^= INTR_FLAG_HBLANK;
  }
}

// 今のフレームのラスターエフェクト用の HBlank DMA (gIntrManager.rasterDma) を DMA0 で始め直す
void Intr_StartRasterDma(void) {
  u32 cnt;
  REG_DMA0CNT = 0;
  cnt = gIntrManager.rasterDma.cnt;
  if (cnt != 0) {
    u32 src = gIntrManager.rasterDma.src;
    u32 dst = gIntrManager.rasterDma.dst;
    u32 size;

    DmaSetRegs(0, src, dst, cnt & ~((DMA_START_MASK | DMA_REPEAT) << 16));  // 最初の 1 ライン分は繰り返しなしで今すぐ転送する

    // 転送したぶん, 転送元と転送先を進める
    size = cnt & 0xFFFF;
    if (cnt & (DMA_32BIT << 16)) {
      size *= sizeof(u32);
    } else {
      size *= sizeof(u16);
    }
    if ((cnt & (DMA_DEST_RELOAD << 16)) == (DMA_DEST_INC << 16)) dst += size;
    if ((cnt & (DMA_DEST_RELOAD << 16)) == (DMA_DEST_DEC << 16)) dst -= size;
    if ((cnt & ((DMA_SRC_DEC | DMA_SRC_FIXED) << 16)) == (DMA_SRC_INC << 16)) src += size;
    if ((cnt & ((DMA_SRC_DEC | DMA_SRC_FIXED) << 16)) == (DMA_SRC_DEC << 16)) src -= size;

    // 最初の 1 ライン分の転送が終わるのを待ってから, 残りを HBlank ごとの転送として設定し直す
#if MODERN
    // 原典の待ち (#else の側) は modern の gcc の出力では抜けられなくなるので, 本来見るはずの DMA0CNT で待つ
    DmaWait(0);
#else
    // 原典のバグ: DMA0CNT ではなく書き込み専用の DMA0SAD を読んでいて, 値はオープンバスなので抜けるかどうかはこのループの命令の並びで決まる
    // agbcc の出力では 2 つ先が lsls (0x0609) なのですぐ抜けるが, modern の gcc はループを ldr, cmp, blt に詰めるので 2 つ先が blt (0xDBFC) 自身になり抜けられない
    // VBlank 割り込みの中で 161 行目が過ぎてしまうと, Process_System が REG_VCOUNT == 161 を見つけられずにゲーム全体が止まる (ラスターの DMA を使い始めるタイトル画面で真っ白になって止まった)
    // DMA0CNT のつもりで DMA0SAD を指した書き間違いと思われる, 即時転送の DMA は終わるまで CPU を止めるので待ち自体が元々要らず, agbcc の並びではすぐ抜けたので誰も気づかなかったのだろう
    while (*(vu32*)REG_ADDR_DMA0 & (DMA_ENABLE << 16));
#endif
    DmaSetRegs(0, src, dst, cnt);
  }
}

// CPU で行うラスター転送の 1 行目を写し, 残りの行を写す HBlank 割り込みを有効にする
void Intr_StartRasterCopy(void) {
  s16 i = 0;
  RasterTransfer* tr = &gIntrManager.rasterTransfers[0];
  if (tr->curCnt) {
    tr->src = tr->curSrc;
    if (tr->curCnt & (DMA_SRC_FIXED << 16)) {
      tr->srcStep = 0;
    } else {
      tr->srcStep = 1;
    }
    tr->dstStep = 1;
    tr->countPerLine = tr->curCnt & 0xFFFF;
    Intr_CopyRasterLine(tr);
    i += RASTER_COPY_0;
  }

  tr = &tr[1];
  if (tr->curCnt) {
    tr->src = tr->curSrc;
    if (tr->curCnt & (DMA_SRC_FIXED << 16)) {
      tr->srcStep = 0;
    } else {
      tr->srcStep = 1;
    }
    tr->dstStep = 1;
    tr->countPerLine = tr->curCnt & 0xFFFF;
    Intr_CopyRasterLine(tr);
    i += RASTER_COPY_1;
  }

  if (i != 0) {
    REG_DISPSTAT |= DISPSTAT_HBLANK_INTR;
    REG_DISPSTAT;

    gIntrManager.table[INTR_HBLANK] = sHBlankIntrs[i];

    REG_IE |= INTR_FLAG_HBLANK;
    REG_IE;
  }
}

// rasterTransfers[0] だけを使うときの HBlank 割り込み, 1 行ごとに写し, 画面の下端まで来たら HBlank 割り込みを止める
static void Intr_HBlankRaster0(void) {
  vu16 y = REG_VCOUNT;
  if ((y <= DISPLAY_HEIGHT) && (Intr_CopyRasterLine(&gIntrManager.rasterTransfers[0]), y == DISPLAY_HEIGHT)) {
    REG_DISPSTAT &= ~DISPSTAT_HBLANK_INTR;
    REG_DISPSTAT;

    gIntrManager.table[INTR_HBLANK] = Intr_Dummy;

    REG_IE &= ~INTR_FLAG_HBLANK;
    REG_IE;
  }
}

// rasterTransfers[1] だけを使うときの HBlank 割り込み, 1 行ごとに写し, 画面の下端まで来たら HBlank 割り込みを止める
static void Intr_HBlankRaster1(void) {
  vu16 y = REG_VCOUNT;
  if ((y <= DISPLAY_HEIGHT) && (Intr_CopyRasterLine(&gIntrManager.rasterTransfers[1]), y == DISPLAY_HEIGHT)) {
    REG_DISPSTAT &= ~DISPSTAT_HBLANK_INTR;
    REG_DISPSTAT;

    gIntrManager.table[INTR_HBLANK] = Intr_Dummy;

    REG_IE &= ~INTR_FLAG_HBLANK;
    REG_IE;
  }
}

// rasterTransfers の両方を使うときの HBlank 割り込み, 1 行ごとに写し, 画面の下端まで来たら HBlank 割り込みを止める
static void Intr_HBlankRasterBoth(void) {
  vu16 y = REG_VCOUNT;
  if (y <= DISPLAY_HEIGHT) {
    RasterTransfer* t = &gIntrManager.rasterTransfers[0];
    Intr_CopyRasterLine(t);
    t = &gIntrManager.rasterTransfers[1];
    Intr_CopyRasterLine(t);

    if (y == DISPLAY_HEIGHT) {
      REG_DISPSTAT &= ~DISPSTAT_HBLANK_INTR;
      REG_DISPSTAT;
      gIntrManager.table[INTR_HBLANK] = Intr_Dummy;
      REG_IE &= ~INTR_FLAG_HBLANK;
      REG_IE;
    }
  }
}

// ラスター転送の 1 行分を写し, 転送元を次の行へ進める
static void Intr_CopyRasterLine(RasterTransfer* t) {
  u16 i;
  u16* src = t->src;
  u16* dst = t->curDst;
  for (i = t->countPerLine; i > 0; i--) {
    *dst = *src;
    dst = dst + t->dstStep;
    src = src + t->srcStep;
  }
  t->src = src;
}
