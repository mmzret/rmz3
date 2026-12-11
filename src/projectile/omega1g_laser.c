#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "random.h"
#include "sound.h"
#include "trig.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Omega1gLaser {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 dir;             // 0xB4, 撃つ向き
  bool8 canBounce;    // 0xB5, まだ床で跳ね返れるか
  u8 unk_b6[2];       // 0xB6
  u32 speed;          // 0xB8, 撃つ速さ
  u32 delay;          // 0xBC
  u8 unk_c0[4];       // 0xC0
} Omega1gLaser;
static_assert(sizeof(Omega1gLaser) == sizeof(Projectile));

typedef void (*Omega1gLaserFunc)(Omega1gLaser*);
static const Omega1gLaserFunc sOmega1gLaserModes[3];
static const HitboxDef sOmega1gLaserHitboxDefs[4];
static const s32* const sOmega1gLaserRubbleVelocitySets[4];
void* CreateOmega1gRing(Coords32*, u8);
static void Omega1gLaser_Update(Omega1gLaser* p);

Entity* CreateOmega1gLaser(s32 speed, u8 dir, s32 delay, Entity* omega) {
  Omega1gLaser* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_33);
    p->work[0] = 0;
    p->dir = dir;
    p->speed = speed;
    p->delay = delay;
    p->owner = omega;
  }
  return (Entity*)p;
}

static Entity* CreateOmega1gLaserRubble(Coords32* c, u8 n, u16 delay) {
  Omega1gLaser* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_33);
    p->work[0] = 1;
    p->pos.x = c->x;
    p->pos.y = c->y;
    p->work[1] = n;
    p->delay = delay;
  }
  return (Entity*)p;
}

static void Omega1gLaser_Init(Omega1gLaser* p) {
  if (p->work[0] == 0) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sOmega1gLaserHitboxDefs[2], 1, NULL);
    p->renderPrio = 0;
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sOmega1gLaserHitboxDefs[0], 4, NULL);
    VELOCITY(p)->y = -PIXEL(1);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[2] = 255;
  Omega1gLaser_Update(p);
}

static void Omega1gLaser_Update(Omega1gLaser* p) { (sOmega1gLaserModes[p->mode[1]])(p); }

static void Omega1gLaser_Die(Omega1gLaser* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void Omega1gLaser_Mode0(Omega1gLaser* p) {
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
static void Omega1gLaser_Mode1(Omega1gLaser* p) {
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
      Hitbox_SetDefs(&p->body, &sOmega1gLaserHitboxDefs[3]);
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
        CreateOmega1gRing(&p->pos, 0);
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

// 瓦礫, 表から選んだ速さで放物線を描いて落ち, 少ししてから当たり判定を付ける
static void Omega1gLaser_Mode2(Omega1gLaser* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    EXIT_BODY(p);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      const s32* v = sOmega1gLaserRubbleVelocitySets[p->work[1] % 4];
      VELOCITY(p)->y = v[1] - (RANDOM(gRng) & 31);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = v[0] + ((RANDOM(gRng) & 63) - 32);
      SetSpriteAnimation(p, MOTION(OM012_OMEGA_RUBBLE, 1));
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 50) {
        Hitbox_SetDefs(&p->body, &sOmega1gLaserHitboxDefs[2]);
      }
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void Omega1gLaser_Init(Omega1gLaser* p);
static void Omega1gLaser_Update(Omega1gLaser* p);
static void Omega1gLaser_Die(Omega1gLaser* p);

const ProjectileRoutine gOmega1gLaserRoutine = {
    [ENTITY_INIT] = (void*)Omega1gLaser_Init,
    [ENTITY_UPDATE] = (void*)Omega1gLaser_Update,
    [ENTITY_DIE] = (void*)Omega1gLaser_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Omega1gLaser_Mode0(Omega1gLaser* p);
static void Omega1gLaser_Mode1(Omega1gLaser* p);
static void Omega1gLaser_Mode2(Omega1gLaser* p);

static const Omega1gLaserFunc sOmega1gLaserModes[3] = {
    Omega1gLaser_Mode0,
    Omega1gLaser_Mode1,
    Omega1gLaser_Mode2,
};

static const HitboxDef sOmega1gLaserHitboxDefs[4] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 1,
     range : {PIXEL(0), PIXEL(2), PIXEL(26), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(2), PIXEL(26), PIXEL(20)},
     },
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
     damage : 4,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
};

static const s32 sOmega1gLaserRubbleVelocities[32] = {
    0x00000180, -0x00000300, -0x00000220, -0x00000260, -0x00000220, -0x00000300, 0x000002C0,  -0x00000260, -0x00000180, -0x00000300, -0x00000200, -0x00000280, 0x00000160, -0x000001F0, 0x00000260,  -0x00000280,
    0x00000200, -0x00000400, 0x00000120,  -0x000002A0, 0x00000120,  -0x00000340, -0x000000B0, -0x000002A0, -0x00000200, -0x00000400, 0x00000120,  -0x000002A0, 0x00000120, -0x00000340, -0x000000B0, -0x000002A0,
};

static const s32* const sOmega1gLaserRubbleVelocitySets[4] = {
    &sOmega1gLaserRubbleVelocities[0],
    &sOmega1gLaserRubbleVelocities[8],
    &sOmega1gLaserRubbleVelocities[16],
    &sOmega1gLaserRubbleVelocities[24],
};
