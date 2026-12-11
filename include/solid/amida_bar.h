#ifndef __INCLUDE_SOLID_AMIDA_BAR_H__
#define __INCLUDE_SOLID_AMIDA_BAR_H__

#include "game.h"
#include "gba/gba.h"

// あみだくじの部品の種類, Solid.work[0]
enum AmidaBarKind {
  AMIDA_BAR_COVER,   // 横棒の無い所を塞ぐ蓋, work[1] は bars の添字
  AMIDA_BAR_CURSOR,  // 横棒を選ぶカーソル
};

void CreateAmidaBar(GameState* g, u8 kind, u8 idx);

#endif  // __INCLUDE_SOLID_AMIDA_BAR_H__
