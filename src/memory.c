#include "memory.h"

#include "global.h"

SystemBuffer gSystemBuffer;  // 0x03000380..

#if MODERN
extern u8 __iwram_bss_end[];  // ld_script.ld
#endif

void ClearMemory(void) {
  REG_WAITCNT = WAITCNT_PREFETCH_ENABLE | (WAITCNT_WS2_S_1 | WAITCNT_WS2_N_3) | (WAITCNT_WS1_S_1 | WAITCNT_WS1_N_3) | (WAITCNT_WS0_S_1 | WAITCNT_WS0_N_3) | WAITCNT_SRAM_8;
#if MODERN
  // modern の gcc は AgbMain に入った時点でスタックに値を置くので, スタックまで消すと戻れなくなる, IWRAM は変数の所だけを 0 にする
  DmaFill32(3, 0, (void*)IWRAM, (u32)__iwram_bss_end - IWRAM);
#else
  DmaFill32(3, 0, (void*)IWRAM, IWRAM_SIZE - 512);  // 0x03000000..03007E00 までを0クリア
#endif
  DmaFill32(3, 0, (void*)EWRAM, EWRAM_SIZE);
  gSystemBuffer.idx = 0;
  gSystemBuffer.ofs = 0;
}

void* Malloc(u32 byteSize) {
  void* d = (void*)&gSystemBuffer.buf[gSystemBuffer.idx][gSystemBuffer.ofs];

  const u32 actual = (576 - gSystemBuffer.ofs);
  const u32 wordsize = (byteSize + 3) / 4;
  if (actual >= wordsize) {
    gSystemBuffer.ofs += wordsize;
    return d;
  }
  return NULL;
}

// サイズに応じた高速な memfill
void FillMemory(u16 fillval, u16* dst, u32 bytesize) {
  bytesize &= ~1;
  if (bytesize) {
    dst = (u16*)(((u32)dst) & ~1);
    if (((u32)dst) & 2) {
      *dst = fillval;
      bytesize -= 2;
      if (bytesize == 0) return;
      dst++;
    }

    if (bytesize > 32) {
      CpuFastFill16(fillval, dst, bytesize & ~31);
      dst += (bytesize & ~31) / 2;
      bytesize &= 31;
      if (bytesize == 0) return;
    }
    CpuFill16(fillval, dst, bytesize);
  }
}

// サイズに応じた高速なメモリコピー
void CopyMemory(void* src, void* dst, u32 bytesize) {
  bytesize &= ~1;
  if (bytesize) {
    src = (void*)(((u32)src) & ~1);
    dst = (void*)(((u32)dst) & ~1);
    if ((((u32)src) & 2) || (((u32)dst) & 2)) {
      CpuCopy16(src, dst, bytesize);
      return;
    }

    if (bytesize > 31) {
      CpuFastCopy(src, dst, bytesize & 0xFFFFFFE0);
      if ((bytesize & 0x1F) == 0) return;
    }
    src += (bytesize & ~0x1F);
    dst += (bytesize & ~0x1F);
    CpuCopy16(src, dst, bytesize & 0x1F);
  }
}
