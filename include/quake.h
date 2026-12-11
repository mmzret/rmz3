#ifndef __INCLUDE_QUAKE_H__
#define __INCLUDE_QUAKE_H__

#include "gba/gba.h"
#include "types.h"

typedef struct {
  u32 power;   // 0x00
  Coords32 c;  // 0x04
} Quake;
static_assert(sizeof(Quake) == 12);

typedef struct QuakeManager {
  u32 rng;  // 0x00
  Quake quakes[17];
  Quake unk_0d0[17];
  u16 length;  // 020300f4 の有効な配列の長さ
  u16 frame;   // 揺れ始めから経過したフレーム
  s32 power;
  u16 unk_1a4;
  u16 unk_1a6;
} QuakeManager;  // 424 bytes
static_assert(sizeof(QuakeManager) == 424);

extern QuakeManager gQuakeManager;  // 0x020300F0

void ClearQuakeManager(void);
void AppendQuake(u8 power, Coords32* c);
void CalcQuake(Coords32* _, Coords32* ofs);
s32 quake_0801acdc(Coords32* _);

#endif  // __INCLUDE_QUAKE_H__
