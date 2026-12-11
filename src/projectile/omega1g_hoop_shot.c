#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "random.h"
#include "tile.h"
#include "vfx/battle.h"

// オメガ第一形態に関係
typedef struct Omega1gHoopShot {
  HITBOX_ENTITY_HDR;
  // props (16bytes, offset: 0xB4..)
  u8 unk_b4[4];  // 0xB4
  u32 speed;     // 0xB8, 飛ぶ速さ
  u32 delay;     // 0xBC, 飛び出すまでの待ち時間
  u8 pad_c0[4];  // 0xC0
} Omega1gHoopShot;
static_assert(sizeof(Omega1gHoopShot) == sizeof(Projectile));

typedef void (*Omega1gHoopShotFunc)(Omega1gHoopShot*);
static const Omega1gHoopShotFunc sOmega1gHoopShotModes[4];
static const HitboxDef sOmega1gHoopShotHitboxDefs[5];
static const s32* const sOmega1gRubbleVelocitySets[4];

static void Omega1gHoopShot_Init(Omega1gHoopShot* p);
static void Omega1gHoopShot_Update(Omega1gHoopShot* p);
static void Omega1gHoopShot_Die(Omega1gHoopShot* p);

const ProjectileRoutine gOmega1gHoopShotRoutine = {
    [ENTITY_INIT] = (void*)Omega1gHoopShot_Init,
    [ENTITY_UPDATE] = (void*)Omega1gHoopShot_Update,
    [ENTITY_DIE] = (void*)Omega1gHoopShot_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateOmega1gHoopShot(Coords32* c, s32 speed, s32 delay, Entity* e) {
  Omega1gHoopShot* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_34);
    p->pos = *c;
    p->work[0] = 0, p->work[1] = 0;
    p->speed = speed, p->delay = delay;
    p->owner = (void*)e;
  }
  return (void*)p;
}

Entity* CreateOmega1gHoopShotSideways(Coords32* c, s32 speed, s32 delay, Entity* e) {
  Omega1gHoopShot* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_34);
    p->pos = *c;
    p->work[0] = 1, p->work[1] = 0;
    p->speed = speed, p->delay = delay;
    p->owner = (void*)e;
  }
  return (void*)p;
}

Entity* CreateOmega1gHoopShotIntangible(Coords32* c, s32 speed, s32 delay, Entity* e) {
  Omega1gHoopShot* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_34);
    p->pos = *c;
    p->work[0] = 0, p->work[1] = 1;
    p->speed = speed, p->delay = delay;
    p->owner = (void*)e;
  }
  return (void*)p;
}

Entity* CreateOmega1gHoopShotSidewaysIntangible(Coords32* c, s32 speed, s32 delay, Entity* e) {
  Omega1gHoopShot* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_34);
    p->pos = *c;
    p->work[0] = 1, p->work[1] = 1;
    p->speed = speed, p->delay = delay;
    p->owner = (void*)e;
  }
  return (void*)p;
}

Entity* CreateOmega1gRubble(Coords32* c, s32 speed, s32 delay, Entity* e) {
  Omega1gHoopShot* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_34);
    p->pos = *c;
    p->work[0] = 2;
    p->speed = speed, p->delay = delay;
    p->owner = (void*)e;
  }
  return (void*)p;
}

static void Omega1gHoopShot_Init(Omega1gHoopShot* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 2) {
    INIT_BODY(p, &sOmega1gHoopShotHitboxDefs[0], 4, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[1] == 0) {
    INIT_BODY(p, &sOmega1gHoopShotHitboxDefs[0], 1, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    INIT_BODY(p, &sOmega1gHoopShotHitboxDefs[0], 1, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
  }
  Omega1gHoopShot_Update(p);
}

static void Omega1gHoopShot_Update(Omega1gHoopShot* p) { (sOmega1gHoopShotModes[p->mode[1]])(p); }

static void Omega1gHoopShot_Die(Omega1gHoopShot* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// 現れて待ち時間が過ぎたら飛ぶ段階へ, Omega が倒れたら煙を出して消える
static void Omega1gHoopShot_Mode0(Omega1gHoopShot* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 0));
      } else {
        SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 3));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if ((p->delay == 0) || (--p->delay == 0)) {
    p->work[2] = 127;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

// 輪を飛ばす, work[0] が 0 なら下へ, それ以外なら左へまっすぐ進む
static void Omega1gHoopShot_Mode1(Omega1gHoopShot* p) {
  if (p->owner->mode[0] >= ENTITY_DIE) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if (--p->work[2] == 0) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 1));
        Hitbox_SetDefs(&p->body, &sOmega1gHoopShotHitboxDefs[1]);
        VELOCITY(p)->y = p->speed;
        VELOCITY(p)->x = 0;
      } else {
        SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 4));
        Hitbox_SetDefs(&p->body, &sOmega1gHoopShotHitboxDefs[2]);
        VELOCITY(p)->x = -p->speed;
        VELOCITY(p)->y = 0;
      }
      p->work[3] = RANDOM(gRng) & 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->flags |= DISPLAY;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 瓦礫, 表から選んだ速さで放物線を描いて煙を引き, 地形に当たるか時間切れで煙を散らして消える
static void Omega1gHoopShot_Mode2(Omega1gHoopShot* p) {
  Coords32 c;
  if ((p->body).status & BODY_STATUS_DEAD) {
    EXIT_BODY(p);
    goto shatter;
  }
  if ((p->mode[2] != 0) && (VELOCITY(p)->y > 0)) {
    TileAttr attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
    if ((attr != 0) && !(attr & TATTR_SOFT_PLATFORM)) {
      goto shatter;
    }
  }
  switch (p->mode[2]) {
    case 0: {
      const s32* v = sOmega1gRubbleVelocitySets[p->speed & 3];
      VELOCITY(p)->y = v[1] - (RANDOM(gRng) & 31);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = v[0] + ((RANDOM(gRng) & 63) - 32);
      SetSpriteAnimation(p, MOTION(OM012_OMEGA_RUBBLE, 1));
      Hitbox_SetDefs(&p->body, &sOmega1gHoopShotHitboxDefs[3]);
      p->work[2] = 120;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] % 6 == 0) {
        CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
      }
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        goto shatter;
      }
      break;
    }
  }
  return;

shatter:
  c.x = p->pos.x - PIXEL(9);
  c.y = p->pos.y + PIXEL(9);
  CreateBattleVFX(BATTLE_VFX_PUFF, &c);
  c.x = p->pos.x + PIXEL(9);
  c.y = p->pos.y + PIXEL(9);
  CreateBattleVFX(BATTLE_VFX_PUFF, &c);
  // IDIOM(plus-minus-n)
  c.x = p->pos.x + (JITTER(gRng, 6));
  c.y = p->pos.y - PIXEL(9);
  CreateBattleVFX(BATTLE_VFX_PUFF, &c);
  SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
}

// 当たり判定のないまま現れて待ち, それから輪を飛ばす
static void Omega1gHoopShot_Mode3(Omega1gHoopShot* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 0));
      } else {
        SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 3));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->delay == 0) || (--p->delay == 0)) {
        p->work[2] = 127;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 1));
        Hitbox_SetDefs(&p->body, &sOmega1gHoopShotHitboxDefs[1]);
        VELOCITY(p)->y = p->speed;
        VELOCITY(p)->x = 0;
      } else {
        SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 4));
        Hitbox_SetDefs(&p->body, &sOmega1gHoopShotHitboxDefs[2]);
        VELOCITY(p)->x = -p->speed;
        VELOCITY(p)->y = 0;
      }
      p->work[3] = RANDOM(gRng) & 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->flags |= DISPLAY;
        p->work[2] = 255;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void Omega1gHoopShot_Mode0(Omega1gHoopShot* p);
static void Omega1gHoopShot_Mode1(Omega1gHoopShot* p);
static void Omega1gHoopShot_Mode2(Omega1gHoopShot* p);
static void Omega1gHoopShot_Mode3(Omega1gHoopShot* p);

static const Omega1gHoopShotFunc sOmega1gHoopShotModes[4] = {
    Omega1gHoopShot_Mode0,
    Omega1gHoopShot_Mode1,
    Omega1gHoopShot_Mode2,
    Omega1gHoopShot_Mode3,
};

static const HitboxDef sOmega1gHoopShotHitboxDefs[5] = {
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
     damage : 5,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(48), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(48)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(2), PIXEL(26), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), PIXEL(2), PIXEL(26), PIXEL(20)},
     },
};

static const s32 sOmega1gRubbleVelocities[32] = {
    0x00000180, -0x00000340, -0x00000220, -0x00000260, -0x00000220, -0x00000300, 0x000002C0,  -0x00000260, -0x00000180, -0x00000340, -0x00000200, -0x00000280, 0x00000160, -0x000001F0, 0x00000260,  -0x00000280,
    0x00000200, -0x00000440, 0x00000120,  -0x000002A0, 0x00000120,  -0x00000340, -0x000000B0, -0x000002A0, -0x00000200, -0x00000440, 0x00000120,  -0x000002A0, 0x00000120, -0x00000340, -0x000000B0, -0x000002A0,
};

static const s32* const sOmega1gRubbleVelocitySets[4] = {
    &sOmega1gRubbleVelocities[0],
    &sOmega1gRubbleVelocities[8],
    &sOmega1gRubbleVelocities[16],
    &sOmega1gRubbleVelocities[24],
};
