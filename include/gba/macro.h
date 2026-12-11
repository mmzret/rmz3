#ifndef GUARD_GBA_MACRO_H
#define GUARD_GBA_MACRO_H

#define CPU_FILL(value, dest, size, bit)                                                                 \
  {                                                                                                      \
    vu##bit tmp = (vu##bit)(value);                                                                      \
    CpuSet((void*)&tmp, dest, CPU_SET_##bit##BIT | CPU_SET_SRC_FIXED | ((size) / (bit / 8) & 0x1FFFFF)); \
  }

#define CpuFill16(value, dest, size) CPU_FILL(value, dest, size, 16)
#define CpuFill32(value, dest, size) CPU_FILL(value, dest, size, 32)

#define CPU_COPY(src, dest, bytesize, bit) CpuSet(src, dest, CPU_SET_##bit##BIT | ((bytesize) / (bit / 8) & 0x1FFFFF))

#define CpuCopy16(src, dest, bytesize) CPU_COPY(src, dest, bytesize, 16)
#define CpuCopy32(src, dest, bytesize) CPU_COPY(src, dest, bytesize, 32)

// CpuFastFill に見えるのに使わないスタックが 4 バイト余分にあるときは, 原典は MemFill32 かもしれない
// 大きさが 32 の倍数だと MemFill32 の CpuFill32 の側は消えるが, その中の tmp の場所だけがスタックに残る
#define CpuFastFill(value, dest, bytesize)                                                      \
  {                                                                                             \
    vu32 tmp = (vu32)(value);                                                                   \
    CpuFastSet((void*)&tmp, dest, CPU_FAST_SET_SRC_FIXED | ((bytesize) / (32 / 8) & 0x1FFFFF)); \
  }

#define CpuFastFill16(value, dest, bytesize) CpuFastFill(((value) << 16) | (value), (dest), (bytesize))
#define CpuFastFill8(value, dest, bytesize) CpuFastFill(((value) << 24) | ((value) << 16) | ((value) << 8) | (value), (dest), (bytesize))

// CpuFastCopy で書くとレジスタの割り当てだけがずれる (例: 読んだ値を別のレジスタへ写す adds rX, rY, #0 が 1 つ多い) ときは, 原典は MemCopy32 かもしれない
// おそらく MemCopy32 の一時変数で周りの割り当てが変わるため (TextPrinter_LoadGlyphTiles はこれで一致した)
#define CpuFastCopy(src, dest, bytesize) CpuFastSet(src, dest, ((bytesize) / (32 / 8) & 0x1FFFFF))

// 32バイト単位のコピーは CpuFastCopy, あまりがあれば CpuCopy32 で行うマクロ
#define MemCopy32(src, dest, bytesize)                                              \
  {                                                                                 \
    void* tmpsrc = (void*)(src);                                                    \
    void* tmpdest = (dest);                                                         \
    u32 tmpsize = (bytesize);                                                       \
    u32 fastsize = tmpsize & ~0x1F;                                                 \
    u32 rest;                                                                       \
    CpuFastCopy(tmpsrc, tmpdest, fastsize);                                         \
    rest = tmpsize & 0x1F;                                                          \
    if (rest) CpuCopy32(((u8*)tmpsrc) + fastsize, ((u8*)tmpdest) + fastsize, rest); \
  }

// 32バイト単位のfillは CpuFastFill, あまりがあれば CpuFill32 で行うマクロ
#define MemFill32(value, dest, bytesize)                                              \
  {                                                                                   \
    u32 tmpval = (value);                                                             \
    void* tmpdest = (dest);                                                           \
    u32 tmpsize = (bytesize);                                                         \
    u32 fastsize = tmpsize & ~0x1F;                                                   \
    CpuFastFill(tmpval, tmpdest, fastsize);                                           \
    if (tmpsize & 0x1F) CpuFill32(tmpval, ((u8*)tmpdest) + fastsize, tmpsize & 0x1F); \
  }

#define DmaSet(dmaNum, src, dest, control)       \
  {                                              \
    vu32* dmaRegs = (vu32*)REG_ADDR_DMA##dmaNum; \
    dmaRegs[0] = (vu32)(src);                    \
    dmaRegs[1] = (vu32)(dest);                   \
    dmaRegs[2] = (vu32)(control);                \
    dmaRegs[2];                                  \
  }

#define DMA_FILL(dmaNum, value, dest, size, bit)                                                                                           \
  {                                                                                                                                        \
    vu##bit tmp = (vu##bit)(value);                                                                                                        \
    DmaSet(dmaNum, &tmp, dest, (DMA_ENABLE | DMA_START_NOW | DMA_##bit##BIT | DMA_SRC_FIXED | DMA_DEST_INC) << 16 | ((size) / (bit / 8))); \
  }

#define DmaFill16(dmaNum, value, dest, size) DMA_FILL(dmaNum, value, dest, size, 16)
#define DmaFill32(dmaNum, value, dest, size) DMA_FILL(dmaNum, value, dest, size, 32)

#define DMA_CLEAR(dmaNum, dest, size, bit) \
  {                                        \
    vu##bit* _dest = (vu##bit*)(dest);     \
    u32 _size = size;                      \
    DmaFill##bit(dmaNum, 0, _dest, _size); \
  }

#define DmaClear16(dmaNum, dest, size) DMA_CLEAR(dmaNum, dest, size, 16)
#define DmaClear32(dmaNum, dest, size) DMA_CLEAR(dmaNum, dest, size, 32)

#define DMA_COPY(dmaNum, src, dest, size, bit) DmaSet(dmaNum, src, dest, (DMA_ENABLE | DMA_START_NOW | DMA_##bit##BIT | DMA_SRC_INC | DMA_DEST_INC) << 16 | ((size) / (bit / 8)))

#define DmaCopy16(dmaNum, src, dest, size) DMA_COPY(dmaNum, src, dest, size, 16)
#define DmaCopy32(dmaNum, src, dest, size) DMA_COPY(dmaNum, src, dest, size, 32)

// Wait for DMA to end
#define DmaWait(dmaNum)                           \
  {                                               \
    vu32*(dmaRegs) = (vu32*)REG_ADDR_DMA##dmaNum; \
    while (dmaRegs[2] & DMA_ENABLE);              \
  }

#endif  // GUARD_GBA_MACRO_H
