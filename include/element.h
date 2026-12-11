#ifndef __INCLUDE_ELEMENT_H__
#define __INCLUDE_ELEMENT_H__

#include "gba/types.h"
#include "types.h"
struct Coord;

// エレメント攻撃のエフェクトの種類
typedef enum {
  ELFX_NONE = 0,
  ELFX_THUNDER = 1,
  ELFX_FIRE = 2,
  ELFX_ICE = 3,
} ElemFX;

// エレメント攻撃のエフェクトのグラフィックの読み込みの状態 (ElFx = Element Effect)
typedef struct ElFxManager {
  u8 current;    // 0x00, 今 VRAM に読み込んでいるエフェクト (ElemFX)
  u8 requested;  // 0x01, 次に読み込むエフェクト (ElemFX)
  u8 delay;      // 0x02, 0 でない間は読み込みを待つ, 毎フレーム 1 減る
  u8 _;          // 0x03, padding
} ElFxManager;
static_assert(sizeof(ElFxManager) == 4);

extern ElFxManager gElFxManager;

void Element_Init(void);
void Element_Update(void);
void Element_RequestGraphic(ElemFX elem_fx);
void Element_ReloadGraphic(void);
Entity* Element_ApplyEffect(u8 idx, HitboxEntity* p, const struct Coord* c);
bool32 Element_IsEffectDone(Entity* p);

#endif  // __INCLUDE_ELEMENT_H__
