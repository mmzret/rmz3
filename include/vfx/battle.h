#ifndef __INCLUDE_VFX_BATTLE_H__
#define __INCLUDE_VFX_BATTLE_H__

#include "gba/gba.h"
#include "types.h"

// CreateBattleVFX, CreateScaledBattleVFX の kind
enum BattleVFXKind {
  BATTLE_VFX_OIL = 0,          // 敵のオイル(血)
  BATTLE_VFX_EXPLOSION = 1,    // 爆発
  BATTLE_VFX_EXPLOSION_S = 2,  // 小さな爆発
  BATTLE_VFX_PUFF = 3,         // 小さな煙
  BATTLE_VFX_SPARK = 4,        // 火花
  BATTLE_VFX_5 = 5,            // 使われない, 敵のオイル (小) に見える
  BATTLE_VFX_6 = 6,            // 使われない, BATTLE_VFX_5 と同じ絵
  BATTLE_VFX_7 = 7,            // 使われない, BATTLE_VFX_5 と同じ絵
};

/**
 * @brief 敵や物が壊れたり当たったりしたときの汎用のエフェクトを出し, アニメが終わると消す
 * @param kind BATTLE_VFX_*, see BattleVFXKind
 * @param c 出す位置
 * @return 作った VFX, 空きがなければ NULL
 */
Entity* CreateBattleVFX(u8 kind, Coords32* c);

/**
 * @brief CreateBattleVFX を拡大縮小と左右上下の反転つきで出す
 * @param kind BATTLE_VFX_*, see BattleVFXKind
 * @param c 出す位置
 * @param scale 拡大率 (Q8, Q8(1) が等倍)
 * @param flips 下位 8 ビットが左右反転, 上位 8 ビットが上下反転
 * @return 作った VFX, 空きがなければ NULL
 */
Entity* CreateScaledBattleVFX(u8 kind, Coords32* c, u16 scale, u16 flips);

/**
 * @brief CreateBattleVFX と同じく 1 回流して消える VFX を, 好きなモーションで出す
 * @param m モーション
 * @param c 出す位置
 * @param xflip 左右反転するか
 * @param yflip 上下反転するか
 * @return 作った VFX, 空きがなければ NULL
 */
Entity* CreateBattleVFXWithMotion(MotionID m, Coords32* c, bool8 xflip, bool8 yflip);

#endif  // __INCLUDE_VFX_BATTLE_H__
