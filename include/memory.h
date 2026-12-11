#ifndef __INCLUDE_MEMORY_H__
#define __INCLUDE_MEMORY_H__

#include "gba/gba.h"

// Malloc(0x08001b14)で確保される汎用メモリ領域
typedef struct SystemBuffer {
  u32 buf[2][576];  // 0x0000, フレームごとにダブルバッファリングされる
  u16 ofs;          // 0x1200, buf[.idx]で空の領域の先頭を指す
  u16 idx;          // 0x1202, buf0とbuf1のどっちを使っているか
} SystemBuffer;
static_assert(sizeof(SystemBuffer) == 4612);

extern SystemBuffer gSystemBuffer;

void ClearMemory(void);
void* Malloc(u32 bytesize);
void FillMemory(u16 fillval, u16* dst, u32 bytesize);
void CopyMemory(void* src, void* dst, u32 bytesize);

#endif  // __INCLUDE_MEMORY_H__
