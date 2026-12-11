#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"

// Omega (1st white) hoop shot?
typedef struct Omega1wHoopShot {
  HITBOX_ENTITY_HDR;
  // props (16bytes, offset: 0xB4..)
  u8 unk_b4[4];  // 0xB4
  s32 unk_b8;    // 0xB8
  s32 lifetime;  // 0xBC
  u32 unk_c0;    // 0xC0
} Omega1wHoopShot;
static_assert(sizeof(Omega1wHoopShot) == sizeof(Projectile));

typedef void (*Omega1wHoopShotFunc)(Omega1wHoopShot*);

static const ProjectileFunc sOmega1wHoopShotModes[2];
static const HitboxDef sOmega1wHoopShotHitboxDefs[];

static void Omega1wHoopShot_Init(Omega1wHoopShot* p);
static void Omega1wHoopShot_Update(Omega1wHoopShot* p);
static void Omega1wHoopShot_Die(Omega1wHoopShot* p);

const ProjectileRoutine gOmega1wHoopShotRoutine = {
    [ENTITY_INIT] = (void*)Omega1wHoopShot_Init,
    [ENTITY_UPDATE] = (void*)Omega1wHoopShot_Update,
    [ENTITY_DIE] = (void*)Omega1wHoopShot_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateOmega1wHoopShotHorizontal(Coords32* c, s32 unk_b8, s32 lifetime, Entity* q) {
  Omega1wHoopShot* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_5);
    p->pos = *c;
    p->work[0] = 0;
    p->unk_b8 = unk_b8, p->lifetime = lifetime;
    p->owner = q;
  }
  return (void*)p;
}

Entity* CreateOmega1wHoopShotVertical(Coords32* c, s32 unk_b8, s32 lifetime, Entity* q) {
  Omega1wHoopShot* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_5);
    p->pos = *c;
    p->work[0] = 1;
    p->unk_b8 = unk_b8, p->lifetime = lifetime;
    p->owner = q;
  }
  return (void*)p;
}

static void Omega1wHoopShot_Init(Omega1wHoopShot* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, sOmega1wHoopShotHitboxDefs, 1, NULL);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  Omega1wHoopShot_Update(p);
}

static void Omega1wHoopShot_Mode0(Omega1wHoopShot* p);
static void Omega1wHoopShot_Mode1(Omega1wHoopShot* p);

static void Omega1wHoopShot_Update(Omega1wHoopShot* p) {
  static const Omega1wHoopShotFunc sOmega1wHoopShotModes[2] = {
      Omega1wHoopShot_Mode0,
      Omega1wHoopShot_Mode1,
  };  // 0x0836AB84
  (sOmega1wHoopShotModes[(p->mode[1])])(p);
}

static void Omega1wHoopShot_Die(Omega1wHoopShot* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void Omega1wHoopShot_Mode0(Omega1wHoopShot* p) {
  if ((p->owner)->mode[0] >= ENTITY_DIE) {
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
      FALLTHROUGH;
    }
    default: {
      if (p->lifetime == 0 || (--p->lifetime) == 0) {
        p->work[2] = 127;
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

static void Omega1wHoopShot_Mode1(Omega1wHoopShot* p) {
  if ((p->owner)->mode[0] > 1) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if (--p->work[2] == 0) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else {
    s32 m = p->mode[2];
    switch (m) {
      case 0: {
        if (p->work[0] == 0) {
          SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 1));
          Hitbox_SetDefs(&p->body, &sOmega1wHoopShotHitboxDefs[1]);
          VELOCITY(p)->y = p->unk_b8;
          VELOCITY(p)->x = 0;
        } else {
          SetSpriteAnimation(p, MOTION(OM010_OMEGA_RING, 4));
          Hitbox_SetDefs(&p->body, &sOmega1wHoopShotHitboxDefs[2]);
          VELOCITY(p)->x = -p->unk_b8;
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
}

static const HitboxDef sOmega1wHoopShotHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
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
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(48), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(48)},
     },
};  // 0x0836AB8C
