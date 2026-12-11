#ifndef __INCLUDE_PROJECTILE_BLAZIN_H__
#define __INCLUDE_PROJECTILE_BLAZIN_H__

#include "entity.h"
#include "gba/gba.h"
#include "projectile.h"

typedef struct BlazinProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 angle_b4;        // 0xB4
  u8 unk_b5[3];       // 0xB5
  s32 speed;          // 0xB8, 飛ぶ速さ, d の向きにこれを掛けて進む
  s32 delay;          // 0xBC, EX スキルの火の玉が動き出すまでのフレーム数, チェーンバーナーの炎では拡大率, フリルブーメランでは戻るまでの残りの距離
  u8 unk_c0[4];       // 0xC0
} BlazinProjectile;
static_assert(sizeof(BlazinProjectile) == sizeof(Projectile));

BlazinProjectile* CreateBlazinChainBurnerFlame(Entity* e, Coords32* c, Coords32* d);
BlazinProjectile* CreateBlazinTailFlameBall(Entity* e, Coords32* c, Coords32* c2);
BlazinProjectile* CreateBlazinEXFireBall(Entity* e, Coords32* c, Coords32* d, u8 angle);
BlazinProjectile* CreateBlazinFrillBoomerang(Entity* e, Coords32* c, Coords32* d);

#endif  // __INCLUDE_PROJECTILE_BLAZIN_H__
