#include "vfx/battle.h"

#include "entity_pool.h"
#include "global.h"
#include "motion.h"
#include "vfx.h"

static const MotionIdx sBattleMotionIdxs[];

static void BattleVFX_Init(VFX*);
static void BattleVFX_Update(VFX*);
static void BattleVFX_Die(VFX*);

const VFXRoutine gBattleVFXRoutine = {
    [ENTITY_INIT] = (VFXFunc)BattleVFX_Init,
    [ENTITY_UPDATE] = (VFXFunc)BattleVFX_Update,
    [ENTITY_DIE] = (VFXFunc)BattleVFX_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

Entity* CreateBattleVFX(u8 kind, Coords32* c) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BATTLE);
    p->pos.x = c->x, p->pos.y = c->y;
    EnableSpriteAnimation_Normal(p);
    SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, sBattleMotionIdxs[kind]));
  }
  return (Entity*)p;
}

// CreateBattleVFX に左右と上下の反転を足したもの
static Entity* UNUSED BattleVFX_CreateFlipped(u8 kind, Coords32* c, bool8 xflip, bool8 yflip) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BATTLE);
    p->pos.x = c->x, p->pos.y = c->y;
    EnableSpriteAnimation_Normal(p);
    SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, sBattleMotionIdxs[kind]));
    SET_FACING(p, xflip);
    SET_YFLIP(p, yflip);
  }
  return (Entity*)p;
}

// 拡大縮小できる BattleVFX を出す, scale は Q8 の倍率, flips は下位 8 ビットが xflip で上位 8 ビットが yflip
Entity* CreateScaledBattleVFX(u8 kind, Coords32* c, u16 scale, u16 flips) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BATTLE);
    p->pos.x = c->x, p->pos.y = c->y;
    EnableSpriteAnimation_Affine(p);
    SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, sBattleMotionIdxs[kind]));
    (p->spr).mag.x = scale, (p->spr).mag.y = scale;
    SET_FACING(p, flips);
    SET_YFLIP(p, flips >> 8);
  }
  return (Entity*)p;
}

// BattleVFX と同じく 1 回流して消える VFX を, 好きなモーションで出す
Entity* CreateBattleVFXWithMotion(MotionID m, Coords32* c, bool8 xflip, bool8 yflip) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BATTLE);
    p->pos.x = c->x, p->pos.y = c->y;
    EnableSpriteAnimation_Normal(p);
    SetSpriteAnimation(p, m);
    SET_FACING(p, xflip);
    SET_YFLIP(p, yflip);
  }
  return (Entity*)p;
}

static void BattleVFX_Init(VFX* p) {
  p->flags |= DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  BattleVFX_Update(p);
}

static void BattleVFX_Update(VFX* p) {
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
}

static void BattleVFX_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static const MotionIdx sBattleMotionIdxs[8] = {
    [BATTLE_VFX_OIL] = 0,
    [BATTLE_VFX_EXPLOSION] = 1,
    [BATTLE_VFX_EXPLOSION_S] = 2,
    [BATTLE_VFX_PUFF] = 3,
    [BATTLE_VFX_SPARK] = 9,
    [BATTLE_VFX_5] = 22,
    [BATTLE_VFX_6] = 23,
    [BATTLE_VFX_7] = 24,
};
