#ifndef __INCLUDE_VFX_BROKEN_PART_H__
#define __INCLUDE_VFX_BROKEN_PART_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "vfx.h"

// BrokenPartDef.flags
#define BROKEN_PART_DIE_PUFF (1 << 0)           // 消えるときに小さな煙 (BATTLE_VFX_PUFF) を出す
#define BROKEN_PART_DIE_EXPLOSION_S (1 << 1)    // 消えるときに小さな爆発 (BATTLE_VFX_EXPLOSION_S) を出す
#define BROKEN_PART_DIE_EXPLOSION (1 << 2)      // 消えるときに大きな爆発 (BATTLE_VFX_EXPLOSION) を出して SE_ENEMY_EXPLODE を鳴らす
#define BROKEN_PART_DIE_EXPLOSION_ALT (1 << 3)  // 消えるときに大きな爆発 (BATTLE_VFX_EXPLOSION) を出して SE_UNK_35 を鳴らす
#define BROKEN_PART_BLINK (1 << 4)              // 飛んでいる間, 点滅する
#define BROKEN_PART_THROUGH_WALLS (1 << 5)      // 壁を調べない
#define BROKEN_PART_IGNORE_METTAUR (1 << 6)     // メットール化していても出す

// 敵や物が壊れたときに飛ばす部品 1 つの飛び方, x の値は CreateBrokenPart の dir で反転する
typedef struct BrokenPartDef {
  MotionID m;                 // 0x00
  u8 lifetime;                // 0x02, 飛んでいる時間 (フレーム), 0xFF まで減ると消える
  u8 flags;                   // 0x03, BROKEN_PART_*
  Coords16 offset;            // 0x04, 出す位置のずれ
  Coords16 velocity;          // 0x08, 初速
  Coords16 velocityRandMask;  // 0x0C, 乱数にかけて初速に足す
  Coords16 accel;             // 0x10, 加速度, y は重力
  u16 wallCheckDist[2];       // 0x14, 壁を調べる位置の座標からの距離 (x, y)
  u8 _[4];                    // 0x18
} BrokenPartDef;
static_assert(sizeof(BrokenPartDef) == 28);

/**
 * @brief 敵や物が壊れたときの部品を 1 つ, def の飛び方で飛ばす
 * @param c 出す位置, def->offset はここからのずれ
 * @param def 飛び方
 * @param kind Entity.work[0] に入るが使われない (呼び出しはどれも 0)
 * @param dir bit 4 (X_FLIP) は絵を左右反転して def->offset.x を逆に取る, bit 0 は速度と加速度の x を反転して左へ飛ばす
 * @return 作った VFX, 空きがなければ NULL
 */
VFX* CreateBrokenPart(Coords32* c, const BrokenPartDef* def, u8 kind, u8 dir);

#endif  // __INCLUDE_VFX_BROKEN_PART_H__
