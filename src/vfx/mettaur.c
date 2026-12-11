#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "vfx/battle.h"

// ヘリメットールのプロペラが壊れたときに飛び散る 3 つの破片 (羽根 2 枚と軸)

static void MettaurPropellerDebris_Init(VFX*);
static void MettaurPropellerDebris_Update(VFX*);
static void MettaurPropellerDebris_Die(VFX*);

const VFXRoutine gMettaurPropellerDebrisRoutine = {
    [ENTITY_INIT] = (void*)MettaurPropellerDebris_Init,
    [ENTITY_UPDATE] = (void*)MettaurPropellerDebris_Update,
    [ENTITY_DIE] = (void*)MettaurPropellerDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateMettaurPropellerDebris(Entity* e, Coords32* c) {
  s32 i;
  for (i = 0; i < 3; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_METTAUR_PROPELLER_DEBRIS);
      p->work[0] = 0, p->work[1] = i;
      p->owner = e;
      p->pos.x = c->x, p->pos.y = c->y;
    }
  }
}

static void MettaurPropellerDebris_InitPart(VFX*);

static void MettaurPropellerDebris_Init(VFX* p) {
  static const VFXFunc sMettaurPropellerDebrisInits[1] = {
      MettaurPropellerDebris_InitPart,
  };
  (sMettaurPropellerDebrisInits[p->work[0]])(p);
}

static void MettaurPropellerDebris_UpdatePart(VFX*);

static void MettaurPropellerDebris_Update(VFX* p) {
  static const VFXFunc sMettaurPropellerDebrisUpdates[1] = {
      MettaurPropellerDebris_UpdatePart,
  };
  (sMettaurPropellerDebrisUpdates[p->work[0]])(p);
}

static void MettaurPropellerDebris_Die(VFX* p) {
  (p->flags) &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 羽根, 羽根, 軸
static const MotionID sMettaurPropellerDebrisMotions[3] = {
    MOTION(OM221_METTAUR, 16),
    MOTION(OM221_METTAUR, 16),
    MOTION(OM221_METTAUR, 17),
};  // 0x0836F4B8

// 0x080C3574
// メットールの向きに合わせて左右に散らす, work[1] が 1 の羽根だけは常に反転する
static void MettaurPropellerDebris_InitPart(VFX* p) {
  bool8 xflip = ((p->owner)->flags & X_FLIP) != 0;
  u32 idx = p->work[1];
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SET_FACING(p, xflip);
  if (idx == 1) SET_FACING(p, TRUE);
  SetSpriteAnimation(p, sMettaurPropellerDebrisMotions[idx]);
  if (xflip) idx = 2 - idx;
  // IDIOM(plus-minus-n)
  VELOCITY(p)->x = (idx - 1) * PIXEL(0.5) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
  VELOCITY(p)->y = -(RANDOM(gRng) & 0x1FF) - PIXEL(2);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  MettaurPropellerDebris_Update(p);
}

// 0x080C3678
// 落ちていき, 地形に当たったら煙を出して消える
static void MettaurPropellerDebris_UpdatePart(VFX* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  UpdateSpriteAnimation(p);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}
