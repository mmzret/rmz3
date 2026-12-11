#ifndef __INCLUDE_VFX_ENEMY_DEBRIS_H__
#define __INCLUDE_VFX_ENEMY_DEBRIS_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "vfx.h"

// 敵ごとの撃破時の残骸 (崩れる本体と, 飛び散る破片) の VFX が共通で使う型
typedef struct EnemyDebris {
  ENTITY_HDR;           // 0x00
  ENTITY_SPRITE;        // 0x28
  MotionID partMotion;  // 0x74, 破片のモーション, 番号を 3 で割った余りで速さの表の行も選ぶ
  u32 speedIdx;         // 0x78, 速さの表の列
  u8 unk_7c;            // 0x7C, 作る関数によって意味が違う (床にいるか, 左右反転)
  u8 pad_7d[3];         // 0x7D
  u16 unk_80;           // 0x80
} EnemyDebris;
static_assert(sizeof(EnemyDebris) == sizeof(VFX));

typedef void (*EnemyDebrisFunc)(EnemyDebris*);

#endif  // __INCLUDE_VFX_ENEMY_DEBRIS_H__
