#ifndef __INCLUDE_ENEMY_HELL_BOUNCER_H__
#define __INCLUDE_ENEMY_HELL_BOUNCER_H__

#include "enemy.h"
#include "entity.h"
#include "gba/gba.h"

// トレテスタの肩から飛び出す犬 (ヘルバウンサーズ)
typedef struct HellBouncer {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 lastHp;         // 0xB4, 前のフレームの体力
  u8 unk_b8;          // 0xB8
  u8 sync;            // 0xB9, トレテスタ本体との合図, 1: 本体の合図を待っている, 2: 本体が次へ進めと返した, 3: 本体に戻った
  u8 frozenMode;      // 0xBA, 凍ったときの mode[1]
  u8 damage;          // 0xBB, このフレームに受けたダメージ, トレテスタ本体にも与える
  s32 unk_bc;         // 0xBC
  bool8 cuePartner;   // 0xC0, 立つともう 1 体のヘルバウンサーが動き出す
  u8 unk_c1;          // 0xC1
  u8 soundWait;       // 0xC2, 当たった音を次に鳴らせるまでの残り
  u8 unk_c3;          // 0xC3
} HellBouncer;
static_assert(sizeof(HellBouncer) == sizeof(Enemy));

HellBouncer* CreateHellBouncer(Entity* q, Coords32* c, u8 r2, u8 idx);

#endif  // __INCLUDE_ENEMY_HELL_BOUNCER_H__
