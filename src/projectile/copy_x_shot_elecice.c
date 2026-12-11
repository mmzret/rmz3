#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"
#include "sound.h"
#include "tile.h"
#include "trig.h"
#include "world.h"

// CopyX (Elec Shot + Ice Shot)
typedef struct CopyXElecIceShot {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[4];       // 0xB4
  s32 floorY;         // 0xB8, アイスショットを撃った所の床の y, 当たった高さで砕けた破片の散る向きを変える
  s16 accelX;         // 0xBC, エレキショットの x の加速度
  s16 accelY;         // 0xBE, エレキショットの y の加速度
  u8 unk_c0[4];       // 0xC0
} CopyXElecIceShot;
static_assert(sizeof(CopyXElecIceShot) == sizeof(Projectile));

typedef void (*CopyXElecIceShotFunc)(CopyXElecIceShot*);
static const HitboxDef sCopyXElecIceShotHitboxDefs[10];

void CreateCopyXIcePtcl(Entity* e, u8 fall);

static void CopyXElecIceShot_Init(CopyXElecIceShot* p);
static void CopyXElecIceShot_Update(CopyXElecIceShot* p);
static void CopyXElecIceShot_Die(CopyXElecIceShot* p);

const ProjectileRoutine gCopyXElecIceShotRoutine = {
    [ENTITY_INIT] = (void*)CopyXElecIceShot_Init,
    [ENTITY_UPDATE] = (void*)CopyXElecIceShot_Update,
    [ENTITY_DIE] = (void*)CopyXElecIceShot_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateCopyXElecIceShot(Entity* e, u8 param_2, u8 param_3) {
  CopyXElecIceShot* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_27);
    p->work[0] = param_2, p->work[1] = param_3;
    p->owner = (void*)e;
    (p->pos) = e->pos;
  }
}

void CreateCopyXElecIceShotChild(Entity* e, u8 param_2, u8 param_3) {
  CopyXElecIceShot* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_27);
    p->work[0] = param_2, p->work[1] = param_3;
    p->owner = (void*)e;
    (p->pos) = e->pos;
  }
}

static void CopyXElecIceShot_InitKind0(CopyXElecIceShot* p);
static void CopyXElecIceShot_InitKind1(CopyXElecIceShot* p);
static void CopyXElecIceShot_InitKind2(CopyXElecIceShot* p);
static void CopyXElecIceShot_InitKind3(CopyXElecIceShot* p);
static void CopyXElecIceShot_InitKind4(CopyXElecIceShot* p);
static void CopyXElecIceShot_InitKind5(CopyXElecIceShot* p);
static void CopyXElecIceShot_InitKind6(CopyXElecIceShot* p);

static void CopyXElecIceShot_Init(CopyXElecIceShot* p) {
  static const CopyXElecIceShotFunc sCopyXElecIceShotInits[7] = {
      CopyXElecIceShot_InitKind0,
      CopyXElecIceShot_InitKind1,
      CopyXElecIceShot_InitKind2,
      CopyXElecIceShot_InitKind3,
      CopyXElecIceShot_InitKind4,
      CopyXElecIceShot_InitKind5,
      CopyXElecIceShot_InitKind6,
  };  // 0x0836C0D0
  (sCopyXElecIceShotInits[p->work[0]])(p);
}

static void CopyXElecIceShot_UpdateKind0(CopyXElecIceShot* p);
static void CopyXElecIceShot_UpdateKind2(CopyXElecIceShot* p);
static void CopyXElecIceShot_UpdateKind3(CopyXElecIceShot* p);
static void CopyXElecIceShot_UpdateKind5(CopyXElecIceShot* p);
static void CopyXElecIceShot_UpdateKind6(CopyXElecIceShot* p);

static void CopyXElecIceShot_Update(CopyXElecIceShot* p) {
  static const CopyXElecIceShotFunc sCopyXElecIceShotUpdates[7] = {
      CopyXElecIceShot_UpdateKind0,
      CopyXElecIceShot_UpdateKind0,
      CopyXElecIceShot_UpdateKind2,
      CopyXElecIceShot_UpdateKind3,
      CopyXElecIceShot_UpdateKind3,
      CopyXElecIceShot_UpdateKind5,
      CopyXElecIceShot_UpdateKind6,
  };  // 0x0836C0EC
  (sCopyXElecIceShotUpdates[p->work[0]])(p);
}

static void CopyXElecIceShot_Die(CopyXElecIceShot* p) {
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void CopyXElecIceShot_InitKind0(CopyXElecIceShot* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM092_COPYX_ELEC_ICE_SHOT, 0));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = PIXEL(3);
    p->accelX = -32;
  } else {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = -PIXEL(3);
    p->accelX = 32;
  }
  p->accelY = 0;
  p->pos.y -= PIXEL(24);
  VELOCITY(p)->y = 0;
  p->work[2] = 255;
  INIT_BODY(p, &sCopyXElecIceShotHitboxDefs[0], 64, NULL);
  CopyXElecIceShot_Update(p);
}

static void CopyXElecIceShot_InitKind1(CopyXElecIceShot* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM092_COPYX_ELEC_ICE_SHOT, 0));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = PIXEL(3);
    VELOCITY(p)->y = PIXEL(3);
    p->accelX = -32;
  } else {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = -PIXEL(3);
    VELOCITY(p)->y = PIXEL(3);
    p->accelX = 32;
  }
  p->pos.y -= PIXEL(18);
  p->accelY = -32;
  INIT_BODY(p, &sCopyXElecIceShotHitboxDefs[0], 64, NULL);
  p->work[2] = 255;
  CopyXElecIceShot_Update(p);
}

// エレキショット, 減速してからゼロの高さへ寄せながら進み, 点滅して消える
static void CopyXElecIceShot_UpdateKind0(CopyXElecIceShot* p) {
  UpdateSpriteAnimation(p);
  switch (p->mode[1]) {
    case 0: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += p->accelX;
      VELOCITY(p)->y += p->accelY;
      if (abs(VELOCITY(p)->x) <= PIXEL(1)) {
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      s32 y, dy;
      p->pos.x += VELOCITY(p)->x;
      y = p->pos.y;
      dy = y + PIXEL(24);
      dy -= pZero2->pos.y;
      dy >>= 9;
      if (dy > 0) {
        p->pos.y = y - 64;
      } else if (dy < 0) {
        p->pos.y = y + 64;
      }
      if (--p->work[2] == 0xFF) {
        p->mode[1]++;
        p->work[2] = 64;
      }
      break;
    }
    case 2: {
      p->pos.x += VELOCITY(p)->x;
      if ((p->work[2] & 3) > 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (--p->work[2] == 0xFF) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void CopyXElecIceShot_InitKind2(CopyXElecIceShot* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM092_COPYX_ELEC_ICE_SHOT, 1));
  SET_FACING(p, p->work[1]);
  if (p->flags & X_FLIP) {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = -PIXEL(1);
  } else {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = PIXEL(1);
  }
  p->work[2] = 0;
  INIT_BODY(p, &sCopyXElecIceShotHitboxDefs[2], 64, NULL);
  CopyXElecIceShot_Update(p);
}

// 床を走る電撃, アニメが一巡するたびに 32 ドット先へ跳び, 11 フレーム目から当たり判定を大きくする
static void CopyXElecIceShot_UpdateKind2(CopyXElecIceShot* p) {
  if (p->mode[2] != 0) {
    if (p->work[1]) {
      p->pos.x -= PIXEL(32);
    } else {
      p->pos.x += PIXEL(32);
    }
    p->mode[2] = 0;
    INIT_BODY(p, &sCopyXElecIceShotHitboxDefs[2], 64, NULL);
    p->work[2] = 0;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  if (++p->work[2] == 11) {
    INIT_BODY(p, &sCopyXElecIceShotHitboxDefs[4], 64, NULL);
  }
  if ((p->motion).state == ANIM_NEXT_GOTO) {
    p->mode[2]++;
  }
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void CopyXElecIceShot_InitKind3(CopyXElecIceShot* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM092_COPYX_ELEC_ICE_SHOT, 2));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = PIXEL(4);
  } else {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = -PIXEL(4);
  }
  p->angle = 0xC0;
  p->pos.y -= PIXEL(24);
  p->floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
  VELOCITY(p)->y = 0;
  INIT_BODY(p, &sCopyXElecIceShotHitboxDefs[6], 64, NULL);
  CopyXElecIceShot_Update(p);
}

static void CopyXElecIceShot_InitKind4(CopyXElecIceShot* p) {
  Entity* q = p->owner;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM092_COPYX_ELEC_ICE_SHOT, 2));
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(16);
    VELOCITY(p)->x = COS(0x20) << 2, VELOCITY(p)->y = SIN(0x20) << 2;
  } else {
    p->pos.x -= PIXEL(16);
    VELOCITY(p)->x = COS(0x60) << 2, VELOCITY(p)->y = SIN(0x60) << 2;
  }
  p->angle = 0xA0;
  p->pos.y -= PIXEL(18);
  p->floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
  INIT_BODY(p, &sCopyXElecIceShotHitboxDefs[6], 64, NULL);
  CopyXElecIceShot_Update(p);
}

// アイスショット, 冷気を残しながら飛び, 地形に当たると 5 つの破片に砕ける
static void CopyXElecIceShot_UpdateKind3(CopyXElecIceShot* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if ((p->work[2]++ & 7) == 0) {
    CreateCopyXElecIceShotChild((Entity*)p, 6, 1);
  }
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    if (p->floorY <= p->pos.y) {
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0x2B);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0x15);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0x00);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0xEA);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0xD4);
    } else if (p->flags & X_FLIP) {
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0xEB);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0xD5);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0xC0);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0xAB);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0x95);
    } else {
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0x6B);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0x55);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0x40);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0x2B);
      CreateCopyXElecIceShotChild((Entity*)p, 5, 0x15);
    }
    PlaySound(SE_ICE_BREAK);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

// 氷の破片, work[1] の向きへ少し飛んでから地形に当たるまで進む
static void CopyXElecIceShot_InitKind5(CopyXElecIceShot* p) {
  s32 dir;
  u8 angle;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM092_COPYX_ELEC_ICE_SHOT, 3));
  SET_FACING(p, FALSE);
  VELOCITY(p)->x = COS(dir = (angle = p->work[1]) + 0xC0) << 2;
  VELOCITY(p)->y = SIN(dir) << 2;
  p->work[2] = 8;
  p->angle = angle;
  INIT_BODY(p, &sCopyXElecIceShotHitboxDefs[8], 64, NULL);
  CopyXElecIceShot_Update(p);
}

static void CopyXElecIceShot_UpdateKind5(CopyXElecIceShot* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (p->mode[1] == 0) {
    if (--p->work[2] == 0xFF) {
      p->mode[1]++;
    }
  } else if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

static void CopyXElecIceShot_InitKind6(CopyXElecIceShot* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM092_COPYX_ELEC_ICE_SHOT, 4));
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  CopyXElecIceShot_Update(p);
}

static void CopyXElecIceShot_UpdateKind6(CopyXElecIceShot* p) {
  UpdateSpriteAnimation(p);
  CreateCopyXIcePtcl((void*)p, p->work[1]);
  SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
}

static const HitboxDef sCopyXElecIceShotHitboxDefs[10] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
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
     range : {-PIXEL(8), -PIXEL(8), PIXEL(16), PIXEL(16)},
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
     range : {PIXEL(8), -PIXEL(8), PIXEL(16), PIXEL(16)},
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
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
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
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};  // 0x0836C108
