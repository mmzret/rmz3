#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// ファントムの煙と, 偽物の分身が倒されたときに散る爆発のエフェクト

// work[0], 種類
#define PHANTOM_BURST_SMOKE 0  // ファントムが消えたり現れたりするときの煙
#define PHANTOM_BURST_BLAST 1  // 偽物の分身が倒されたときに散る爆発, 当たり判定 (CreatePhantomBlastHitbox) を引き連れる

void* CreatePhantomBlastHitbox(VFX*);

// なぜか gPhantomBurstRoutine より前に配置されてる

static void PhantomBurst_InitSmoke(VFX*);
static void PhantomBurst_InitBlast(VFX*);

static const VFXFunc sPhantomBurstInitializers[] = {
    PhantomBurst_InitSmoke,
    PhantomBurst_InitBlast,
};  // 0x0836F6BC

static void PhantomBurst_Smoke(VFX*);
static void PhantomBurst_Blast(VFX*);

static const VFXFunc sPhantomBurstUpdates[] = {
    PhantomBurst_Smoke,
    PhantomBurst_Blast,
};  // 0x0836F6C4

static void PhantomBurst_Init(VFX*);
static void PhantomBurst_Update(VFX*);
static void PhantomBurst_Die(VFX*);

const VFXRoutine gPhantomBurstRoutine = {
    [ENTITY_INIT] = (void*)PhantomBurst_Init,
    [ENTITY_UPDATE] = (void*)PhantomBurst_Update,
    [ENTITY_DIE] = (void*)PhantomBurst_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreatePhantomSmoke(s32 x, s32 y) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_PHANTOM_BURST);
    p->work[0] = PHANTOM_BURST_SMOKE;
    p->pos.x = x, p->pos.y = y;
  }
}

void CreatePhantomBlast(s32 x, s32 y, s32 speed, u8 angle) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_PHANTOM_BURST);
    p->work[0] = PHANTOM_BURST_BLAST;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = Q8_MUL(COS(angle), speed);
    VELOCITY(p)->y = Q8_MUL(SIN(angle), speed);
    p->link = CreatePhantomBlastHitbox(p);
  }
}

static void PhantomBurst_Init(VFX* p) {
  (sPhantomBurstInitializers[p->work[0]])(p);
  PhantomBurst_Update(p);
}

static void PhantomBurst_Update(VFX* p) { (sPhantomBurstUpdates[p->work[0]])(p); }

static void PhantomBurst_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  p->flags &= ~FLIPABLE;
  SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
}

static void PhantomBurst_InitSmoke(VFX* p) {
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
}

static void PhantomBurst_Smoke(VFX* p) {
  switch (p->mode[1]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM135_UNK, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static void PhantomBurst_InitBlast(VFX* p) {
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
}

static void PhantomBurst_Blast(VFX* p) {
  Entity* q = (Entity*)(p->link);
  switch (p->mode[1]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM135_UNK, 1));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      q->pos.x = p->pos.x;
      q->pos.y = p->pos.y;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}
