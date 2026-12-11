#ifndef __INCLUDE_VFX_MINIGAME_H__
#define __INCLUDE_VFX_MINIGAME_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "vfx.h"

// MGVFX_ELEMENT で使う, コピーエックスのミニゲームの属性アイコン
typedef struct MinigameVFXElement {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  u8 turn;        // 0x74, 属性を切り替えたときにプレイヤーが立てる回す向き (L ボタンなら 2, R ボタンなら 1), 回し終わると 0 に戻す
  u8 unk_75[15];  // 0x75
} MinigameVFXElement;
static_assert(sizeof(MinigameVFXElement) == sizeof(VFX));

VFX* CreateMinigameVFXCharge(Entity* e, Coords32* c, bool8 particles);

#endif  // __INCLUDE_VFX_MINIGAME_H__
