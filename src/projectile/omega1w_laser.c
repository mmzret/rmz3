#include "projectile/omega1w_laser.h"

#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "random.h"
#include "sound.h"
#include "trig.h"
#include "vfx/battle.h"
#include "world.h"

// オメガ第一形態(白)の攻撃オブジェクト
typedef struct Omega1wLaser {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 dir;             // 0xB4, 撃つ向き
  bool8 canBounce;    // 0xB5, まだ床で跳ね返れるか
  u8 unk_b6[2];       // 0xB6
  u32 speed;          // 0xB8, 撃つ速さ
  s32 delay;          // 0xBC, 撃つまでの待ち時間
  u32 unk_c0;         // 0xC0
} Omega1wLaser;
static_assert(sizeof(Omega1wLaser) == sizeof(Projectile));

typedef void (*Omega1wLaserFunc)(Omega1wLaser*);

static const HitboxDef sOmega1wLaserHitboxDefs[2];
void* CreateOmega1wRing(Coords32*, u8);

static void Omega1wLaser_Init(Omega1wLaser* p);
static void Omega1wLaser_Update(Omega1wLaser* p);
static void Omega1wLaser_Die(Omega1wLaser* p);

const ProjectileRoutine gOmega1wLaserRoutine = {
    [ENTITY_INIT] = (void*)Omega1wLaser_Init,
    [ENTITY_UPDATE] = (void*)Omega1wLaser_Update,
    [ENTITY_DIE] = (void*)Omega1wLaser_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateOmega1wLaser(s32 speed, u8 dir, s32 delay, Entity* omega) {
  Omega1wLaser* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_4);
    p->work[0] = 0;
    p->dir = dir;
    p->speed = speed;
    p->delay = delay;
    p->owner = omega;
  }
  return (void*)p;
}

Entity* CreateOmega1wLaserAt(s32 x, s32 y, u8 dir) {
  Omega1wLaser* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_4);
    p->work[0] = 1;
    p->pos.x = x, p->pos.y = y;
    p->dir = dir;
    p->speed = PIXEL(4);
    p->delay = 1;
    p->owner = NULL;
  }
  return (void*)p;
}

static void Omega1wLaser_Init(Omega1wLaser* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    INIT_BODY(p, &sOmega1wLaserHitboxDefs[0], 1, NULL);
    p->renderPrio = 0;
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    INIT_BODY(p, &sOmega1wLaserHitboxDefs[0], 1, NULL);
    p->renderPrio = 0;
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[2] = 255;
  Omega1wLaser_Update(p);
}

static void Omega1wLaser_Mode0(Omega1wLaser* p);
static void Omega1wLaser_Mode1(Omega1wLaser* p);
static void Omega1wLaser_Mode2(Omega1wLaser* p);

static void Omega1wLaser_Update(Omega1wLaser* p) {
  static const Omega1wLaserFunc sOmega1wLaserModes[3] = {
      Omega1wLaser_Mode0,
      Omega1wLaser_Mode1,
      Omega1wLaser_Mode2,
  };
  (sOmega1wLaserModes[p->mode[1]])(p);
}

static void Omega1wLaser_Die(Omega1wLaser* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void Omega1wLaser_Mode0(Omega1wLaser* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = (p->owner->pos).x;
      p->pos.y = (p->owner->pos).y - PIXEL(102);
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if ((p->delay == 0) || (--p->delay == 0)) {
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

// レーザー弾, 向きへ飛びながら 2 フレームごとに輪を残し, 床で 1 回だけ跳ね返る
static void Omega1wLaser_Mode1(Omega1wLaser* p) {
  if ((p->owner->mode[0] >= ENTITY_DIE) || (--p->work[2] == 0)) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->speed = Q8_MUL_FLOOR(p->speed, Q8(1.25));
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 7));
      Hitbox_SetDefs(&p->body, &sOmega1wLaserHitboxDefs[1]);
      VELOCITY(p)->x = -Q8_MUL_FLOOR(SIN(p->dir), p->speed);
      VELOCITY(p)->y = Q8_MUL_FLOOR(COS(p->dir), p->speed);
      p->canBounce = TRUE;
      PlaySound(SE_OMEGA1_LASER);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      if (p->work[3]++ % 2 == 0) {
        CreateOmega1wRing(&p->pos, 0);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if ((dy != 0) && p->canBounce) {
        p->canBounce = FALSE;
        p->pos.y += dy;
        VELOCITY(p)->y = -VELOCITY(p)->y;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// その場ですぐに撃つレーザー弾, 待たずに Omega1wLaser_Mode1 と同じように飛ぶ
static void Omega1wLaser_Mode2(Omega1wLaser* p) {
  if (--p->work[2] == 0) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 7));
      Hitbox_SetDefs(&p->body, &sOmega1wLaserHitboxDefs[1]);
      VELOCITY(p)->x = -Q8_MUL_FLOOR(p->speed, SIN(p->dir));
      VELOCITY(p)->y = Q8_MUL_FLOOR(p->speed, COS(p->dir));
      p->canBounce = TRUE;
      PlaySound(SE_OMEGA1_LASER);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      if (p->work[3]++ % 2 == 0) {
        CreateOmega1wRing(&p->pos, 0);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if ((dy != 0) && p->canBounce) {
        p->canBounce = FALSE;
        p->pos.y += dy;
        VELOCITY(p)->y = -VELOCITY(p)->y;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sOmega1wLaserHitboxDefs[2] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
};
