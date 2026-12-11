#ifndef __INCLUDE_VFX_BUBBLE_H__
#define __INCLUDE_VFX_BUBBLE_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "vfx.h"

// Bubble in the water
typedef struct BubbleVFX {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  s32 baseX;      // 0x74, 左右に揺れる中心の x
  s32 life;       // 0x78, 消えるまでの残りフレーム, 32 を切ると点滅する
  u8 unk_8[8];    // 0x7C
} BubbleVFX;
static_assert(sizeof(BubbleVFX) == sizeof(VFX));

void CreateBubble(s32 x, s32 y, u8 kind);

#endif  // __INCLUDE_VFX_BUBBLE_H__
