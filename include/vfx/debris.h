#ifndef __INCLUDE_VFX_DEBRIS_H__
#define __INCLUDE_VFX_DEBRIS_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "vfx.h"

/*
  敵や物が壊れたときに飛び散る破片 (部品の絵は呼び出し側がモーションの配列で渡す)
  雑魚敵が切断死した際の、切断された方の片方にも使う
*/
typedef struct Debris {
  ENTITY_HDR;        // 0x00
  ENTITY_SPRITE;     // 0x28
  MotionID* anim74;  // 0x74
  u8 unk_78;         // 0x78
  u8 unk_79;         // 0x79
  u8 unk_7a[10];     // 0x7A
} Debris;
static_assert(sizeof(Debris) == sizeof(VFX));

void FUN_080b834c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void FUN_080b8454(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame, u8 renderPrio);

#endif  // __INCLUDE_VFX_DEBRIS_H__
