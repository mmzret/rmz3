#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "solid.h"
#include "vfx.h"
#include "world.h"

// Missile Factory's platform

static const Rect sMissileFactoryPlatformSize;

static void MissileFactoryPlatform_Init(Solid* p);
static void MissileFactoryPlatform_Update(Solid* p);
static void MissileFactoryPlatform_Die(Solid* _);

const SolidRoutine gMissileFactoryPlatformRoutine = {
    [ENTITY_INIT] = (void*)MissileFactoryPlatform_Init,
    [ENTITY_UPDATE] = (void*)MissileFactoryPlatform_Update,
    [ENTITY_DIE] = (void*)MissileFactoryPlatform_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void MissileFactoryPlatform_Init(Solid* p) {
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  p->flags |= FLIPABLE;
  UNK_COORD(p)->y = p->pos.y - PIXEL(8);
  SetSpriteAnimation(p, MOTION(OM151_MISSILE_PLATFORM, 1));
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  MissileFactoryPlatform_Update(p);
}

// ステージの経過フレームに合わせて上下に往復し, プレイヤーより下にあるときだけ足場になる
// 残差は先頭の work[0] * 3 と gWorld の番地のレジスタ入れ替えだけ, ofs を枝ごとに宣言すると上り側の足す順は一致
// Tier A-B は試済 (u16 / u32 の t, 剰余を分けた代入, ofs の s32 / u32, 足し算の左右)
NON_MATCH static void MissileFactoryPlatform_Update(Solid* p) {
#ifdef NONMATCHING_C
  u32 t = (u16)(p->work[0] * 96 + gWorld.work.missile.frame) % 384;
  if (t < 192) {
    // IDIOM(plus-minus-n)
    s32 ofs = t * PIXEL(160) / 192 - PIXEL(80);
    p->pos.y = UNK_COORD(p)->y + ofs;
  } else {
    // IDIOM(plus-minus-n)
    s32 ofs = (t - 192) * PIXEL(160) / 192 - PIXEL(80);
    p->pos.y = UNK_COORD(p)->y - ofs;
  }
  if (p->pos.y > pZero2->pos.y - PIXEL(12)) {
    p->flags2 |= ENTI_PHYSICS;
    p->size = (Rect*)&sMissileFactoryPlatformSize;
    p->physicsAttr = TATTR_SOFT_PLATFORM | TATTR_CONVEYOR1 | SHAPE_BLOCK;
  } else {
    p->flags2 &= ~ENTI_PHYSICS;
  }
  UpdateSpriteAnimation(p);
#else
  INCFUNC("asm/func/MissileFactoryPlatform_Update.inc");
#endif
}

static void MissileFactoryPlatform_Die(Solid* _) {}

static const Rect sMissileFactoryPlatformSize = {PIXEL(0), PIXEL(8), PIXEL(48), PIXEL(16)};
