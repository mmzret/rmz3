#ifndef __INCLUDE_VFX_PLAYER_H__
#define __INCLUDE_VFX_PLAYER_H__

#include "gba/gba.h"
#include "types.h"

// CreatePlayerVFX の kind
enum PlayerVFXKind {
  PLAYER_VFX_DASH_START = 0,          // ダッシュを始めたときの土埃
  PLAYER_VFX_DASH_DUST = 1,           // ダッシュ中の土埃
  PLAYER_VFX_WALL_SLIDE_DUST = 2,     // 壁ずりの土煙
  PLAYER_VFX_CHARGE_SABER_SMOKE = 3,  // チャージセイバーの煙
  PLAYER_VFX_ROCK = 4,                // チャージセイバーの石ころ
  PLAYER_VFX_ROCK_S = 5,              // チャージセイバーの石ころ (小)
  PLAYER_VFX_RICOCHET = 6,            // 弾が弾かれたときの火花
  PLAYER_VFX_WALL_HIT = 7,            // 壁に当たったときの土埃
  PLAYER_VFX_8 = 8,                   // 使われない
  PLAYER_VFX_DASH_BUBBLE = 9,         // 水中のダッシュの泡
  PLAYER_VFX_WALL_SLIDE_BUBBLE = 10,  // 水中の壁ずりの泡
};

/**
 * @brief プレイヤーの動作や武器に付くエフェクトを出す
 * @param c 出す位置
 * @param kind PLAYER_VFX_*,  see PlayerVFXKind
 * @param isRight 右向きか
 */
void CreatePlayerVFX(Coords32* c, u8 kind, bool8 isRight);

/**
 * @brief チャージセイバーを振り下ろした前の地面に, 煙 2 つと石ころ 4 つを出す
 * @param base 振った位置
 * @param isRight 右向きか
 */
void CreateChargeSaberImpact(Coords32* base, bool8 isRight);

/**
 * @brief 壁を蹴ったとき, 蹴った側に壁があればそこに土埃を出す
 * @param base 蹴った位置
 * @param isRight 右向きか
 */
void CreateWallKickDust(Coords32* base, bool8 isRight);

/**
 * @brief ダッシュ中の土埃を出す, 水中なら泡にする
 * @param c 出す位置
 * @param isRight 右向きか
 */
void CreateDashDust(Coords32* c, bool8 isRight);

/**
 * @brief 壁ずりの土煙を出す, 水中なら泡にする
 * @param c 出す位置
 * @param isRight 右向きか
 */
void CreateWallSlideDust(Coords32* c, bool8 isRight);

#endif  // __INCLUDE_VFX_PLAYER_H__
