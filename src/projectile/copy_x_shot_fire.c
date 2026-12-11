#include "boss/copy_x.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "sound.h"
#include "tile.h"

// CopyX (Fire Shot)
typedef struct CopyXFireShot {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 origin;    // 0xB4, 撃ち出した位置, 後に続く火の玉はここから出る
  s16 gravity;        // 0xBC, 毎フレーム d.y に足す
  u8 unk_be[2];       // 0xBE
  s16 se;             // 0xC0, 鳴らしている音, 鳴らしていなければ -1
  u8 unk_c2[2];       // 0xC2
} CopyXFireShot;
static_assert(sizeof(CopyXFireShot) == sizeof(Projectile));

typedef void (*CopyXFireShotFunc)(CopyXFireShot*);

static void CopyXFireShot_Init(CopyXFireShot* p);
static void CopyXFireShot_Update(CopyXFireShot* p);
static void CopyXFireShot_Die(CopyXFireShot* p);
static const CopyXFireShotFunc sCopyXFireShotInits[6];
static const CopyXFireShotFunc sCopyXFireShotUpdates[6];
static const HitboxDef sCopyXFireShotHitboxDefs[4];
static const s16 sCopyXFireBurstSpeedsX[8];

const ProjectileRoutine gCopyXFireShotRoutine = {
    [ENTITY_INIT] = (void*)CopyXFireShot_Init,
    [ENTITY_UPDATE] = (void*)CopyXFireShot_Update,
    [ENTITY_DIE] = (void*)CopyXFireShot_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateCopyXFireShot(Entity* q, u8 param_2, u8 param_3) {
  CopyXFireShot* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_26);
    p->work[0] = param_2, p->work[1] = param_3;
    p->owner = (void*)q;
    (p->pos) = q->pos;
  }
}

static void CreateCopyXFireShotChild(Entity* q, u8 param_2, u8 param_3) {
  CopyXFireShot* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_26);
    p->work[0] = param_2, p->work[1] = param_3;
    p->owner = (void*)q;
    (p->pos) = q->pos;
  }
}

static void CopyXFireShot_Init(CopyXFireShot* p) { (sCopyXFireShotInits[p->work[0]])(p); }

static void CopyXFireShot_Update(CopyXFireShot* p) {
  (sCopyXFireShotUpdates[p->work[0]])(p);
  UpdateSpriteAnimation(p);
}

// 親の火の玉は少し待ってから消え, 最後の 1 つなら音を止める
static void CopyXFireShot_Die(CopyXFireShot* p) {
  BossCopyX* q = (BossCopyX*)p->owner;
  if (p->work[0] < 2) {
    p->work[2]--;
    if (p->work[2] == 0xFF) {
      EXIT_BODY(p);
      SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
      if (--q->fireShotCount == 0) {
        StopSound(p->se);
      }
    }
  } else {
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
    StopSound(p->se);
  }
}

static void CopyXFireShot_InitKind0(CopyXFireShot* p) {
  BossCopyX* q = (BossCopyX*)p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM091_COPYX_FIRE_SHOT, 1));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->se = -1;
  p->se = PlaySound(SE_COPYX_FIRESHOT);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = PIXEL(3.5);
  } else {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = -PIXEL(3.5);
  }
  p->pos.y -= PIXEL(24);
  VELOCITY(p)->y = 0;
  p->gravity = -16;
  (p->origin).x = p->pos.x, (p->origin).y = p->pos.y;
  q->fireShotCount++;
  INIT_BODY(p, &sCopyXFireShotHitboxDefs[0], 64, NULL);
  p->work[2] = 2;
  CopyXFireShot_Update(p);
}

static void CopyXFireShot_InitKind1(CopyXFireShot* p) {
  BossCopyX* q = (BossCopyX*)p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM091_COPYX_FIRE_SHOT, 1));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->se = -1;
  p->se = PlaySound(SE_COPYX_FIRESHOT);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = PIXEL(3.5);
    VELOCITY(p)->y = PIXEL(3.5);
  } else {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = -PIXEL(3.5);
    VELOCITY(p)->y = PIXEL(3.5);
  }
  p->pos.y -= PIXEL(18);
  p->gravity = -24;
  q->fireShotCount++;
  (p->origin).x = p->pos.x, (p->origin).y = p->pos.y;
  INIT_BODY(p, &sCopyXFireShotHitboxDefs[0], 64, NULL);
  p->work[2] = 2;
  CopyXFireShot_Update(p);
}

static void CopyXFireShot_InitKind2(CopyXFireShot* p) {
  CopyXFireShot* q = (CopyXFireShot*)p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM091_COPYX_FIRE_SHOT, 0));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->se = -1;
  p->pos.x = (q->origin).x, p->pos.y = (q->origin).y;
  (p->origin).x = p->pos.x, (p->origin).y = p->pos.y;
  if (p->work[0] == 2) {
    VELOCITY(p)->x = VELOCITY(q)->x;
    VELOCITY(p)->y = 0;
    p->gravity = -16;
  } else {
    VELOCITY(p)->x = VELOCITY(q)->x;
    VELOCITY(p)->y = PIXEL(3.5);
    p->gravity = -24;
  }
  INIT_BODY(p, &sCopyXFireShotHitboxDefs[0], 64, NULL);
  p->work[2] = 2;
  CopyXFireShot_Update(p);
}

static void CopyXFireShot_InitKind4(CopyXFireShot* p) {
  Entity* q = (Entity*)p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM091_COPYX_FIRE_SHOT, 1));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->se = -1;
  if (p->flags & X_FLIP) {
    p->pos.x -= PIXEL(5);
  } else {
    p->pos.x += PIXEL(5);
  }
  p->pos.y -= PIXEL(40);
  VELOCITY(p)->x = sCopyXFireBurstSpeedsX[p->work[1]];
  VELOCITY(p)->y = -PIXEL(6);
  INIT_BODY(p, &sCopyXFireShotHitboxDefs[0], 64, NULL);
  CopyXFireShot_Update(p);
}

static void CopyXFireShot_InitKind5(CopyXFireShot* p) {
  Entity* q = (Entity*)p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM091_COPYX_FIRE_SHOT, 2));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  p->se = -1;
  INIT_BODY(p, &sCopyXFireShotHitboxDefs[2], 64, NULL);
  p->work[2] = 0;
  CopyXFireShot_Update(p);
}

static void CopyXFireShot_UpdateKind0(CopyXFireShot* p) {
  if ((p->mode[1] == 0) && (--p->work[2] == 0xFF)) {
    if (p->work[1] != 1) {
      if (p->work[0] & 1) {
        CreateCopyXFireShotChild((Entity*)p, 3, p->work[1] - 1);
      } else {
        CreateCopyXFireShotChild((Entity*)p, 2, p->work[1] - 1);
      }
    }
    p->mode[1]++;
  }
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += p->gravity;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    p->work[2] = 16;
  }
}

static void CopyXFireShot_UpdateKind4(CopyXFireShot* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    CreateCopyXFireShotChild((Entity*)p, 5, 0);
  }
}

static void CopyXFireShot_UpdateKind5(CopyXFireShot* p) {
  if (++p->work[2] == 36) {
    EXIT_BODY(p);
  }
  if ((p->motion).state == ANIM_NEXT_GOTO) {
    p->flags &= ~DISPLAY;
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void CopyXFireShot_InitKind0(CopyXFireShot* p);
static void CopyXFireShot_InitKind1(CopyXFireShot* p);
static void CopyXFireShot_InitKind2(CopyXFireShot* p);
static void CopyXFireShot_InitKind4(CopyXFireShot* p);
static void CopyXFireShot_InitKind5(CopyXFireShot* p);

static const CopyXFireShotFunc sCopyXFireShotInits[6] = {
    CopyXFireShot_InitKind0,
    CopyXFireShot_InitKind1,
    CopyXFireShot_InitKind2,
    CopyXFireShot_InitKind2,
    CopyXFireShot_InitKind4,
    CopyXFireShot_InitKind5,
};

static void CopyXFireShot_UpdateKind0(CopyXFireShot* p);
static void CopyXFireShot_UpdateKind4(CopyXFireShot* p);
static void CopyXFireShot_UpdateKind5(CopyXFireShot* p);

static const CopyXFireShotFunc sCopyXFireShotUpdates[6] = {
    CopyXFireShot_UpdateKind0,
    CopyXFireShot_UpdateKind0,
    CopyXFireShot_UpdateKind0,
    CopyXFireShot_UpdateKind0,
    CopyXFireShot_UpdateKind4,
    CopyXFireShot_UpdateKind5,
};

static const HitboxDef sCopyXFireShotHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};

static const s16 sCopyXFireBurstSpeedsX[8] = {
    -PIXEL(1),
    PIXEL(1),
    -PIXEL(2),
    PIXEL(2),
    -PIXEL(3),
    PIXEL(3),
    -PIXEL(4),
    PIXEL(4),
};
