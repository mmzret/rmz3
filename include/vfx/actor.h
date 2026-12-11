#ifndef __INCLUDE_VFX_ACTOR_H__
#define __INCLUDE_VFX_ACTOR_H__

#include "gba/gba.h"
#include "types.h"

// イベントの Actor (actor.c) が出す演出

// Entity.work[0], CreateActorVFX の kind
typedef enum {
  ACTOR_VFX_NONE = 0,                     // すぐに Die に移る, 呼び出し元はない
  ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD = 1,  // work[1] が 0 なら OM000 anim 16, それ以外は OM186 anim work[1], 着地すると煙を出して消える (Actor_UpdateSpacecraftDebris)
  ACTOR_VFX_BOSS_HUMAN_PARTICLE = 2,      // 緑に光る粒 (OM000 anim 6) (Actor_UpdateBossHuman)
  ACTOR_VFX_DARK_ELF_SPARKLE = 3,         // ダークエルフのきらめき (OM081 anim 3) (Actor_UpdateOceanDarkElf, Actor_UpdateEndingDarkElf, Actor_UpdateMissileFactoryDarkElf)
  ACTOR_VFX_FLOATING_ROCK = 4,            // OM185_OMEGA_ZX_FLOATING_ROCK の岩を乱数で選ぶ (Actor_UpdateRisingFloor)
  ACTOR_VFX_DARK_ELF_HEAL = 5,            // ダークエルフのきらめき (OM081 anim 2) (Actor_UpdateDarkElfHeal)
} ActorVFXKind;

/**
 * @brief イベントの Actor の演出を, 止まった状態で作る
 * @param kind 演出の種類 (ActorVFXKind)
 * @param param 種類ごとの値, ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD では破片の絵 (0 なら OM000 anim 16, それ以外は OM186 anim param), ほかの種類では使わない
 * @param x 出す位置 x, ACTOR_VFX_FLOATING_ROCK では使わない (カメラから決める)
 * @param y 出す位置 y, ACTOR_VFX_FLOATING_ROCK では使わない
 * @return 作った VFX, 空きがなければ NULL
 */
VFX* CreateActorVFX(u8 kind, u8 param, s32 x, s32 y);

/**
 * @brief イベントの Actor の演出を, 速さを付けて作る
 * @param kind 演出の種類 (ActorVFXKind)
 * @param param 種類ごとの値, ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD では破片の絵 (CreateActorVFX と同じ), ACTOR_VFX_BOSS_HUMAN_PARTICLE では飛び出す向き (1 周 256 段階)
 * @param x 出す位置 x
 * @param y 出す位置 y
 * @param dx 最初の x の速さ, ACTOR_VFX_BOSS_HUMAN_PARTICLE では飛び出す強さ
 * @param dy 最初の y の速さ
 * @return 作った VFX, 空きがなければ NULL
 */
VFX* CreateActorVFXWithSpeed(u8 kind, u8 param, s32 x, s32 y, s32 dx, s32 dy);

#endif  // __INCLUDE_VFX_ACTOR_H__
