#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"
#include "sound.h"
#include "tile.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct ShotcounterBullet {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[8];       // 0xB4
  bool8 xflip;        // 0xBC
  u8 unk_bd[7];       // 0xBD
} ShotcounterBullet;
static_assert(sizeof(ShotcounterBullet) == sizeof(Projectile));

typedef void (*ShotcounterBulletFunc)(ShotcounterBullet*);

static const HitboxDef sShotcounterBulletHitboxDefs[2];

static void ShotcounterBullet_Init(ShotcounterBullet* p);
static void ShotcounterBullet_Update(ShotcounterBullet* p);
static void ShotcounterBullet_Die(ShotcounterBullet* p);

const ProjectileRoutine gShotcounterBulletRoutine = {
    [ENTITY_INIT] = (void*)ShotcounterBullet_Init,
    [ENTITY_UPDATE] = (void*)ShotcounterBullet_Update,
    [ENTITY_DIE] = (void*)ShotcounterBullet_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

ShotcounterBullet* CreateShotcounterBullet(Coords32* c, Coords32* d, bool8 xflip, u8 collides) {
  ShotcounterBullet* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_SHOTCOUNTER_BULLET);
    p->work[0] = xflip;
    p->work[1] = collides;
    p->pos.x = c->x;
    p->pos.y = c->y;
    VELOCITY(p)->x = d->x;
    VELOCITY(p)->y = d->y;
  }
  return p;
}

static void ShotcounterBullet_Init(ShotcounterBullet* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sShotcounterBulletHitboxDefs[0], 1, NULL);
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
    p->xflip = FALSE;
  } else {
    SET_FACING(p, TRUE);
    p->xflip = TRUE;
  }
  p->work[2] = 255;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1;
  p->mode[2] = 0;
  p->mode[3] = 0;
  ShotcounterBullet_Update(p);
}

static void ShotcounterBullet_Mode0(ShotcounterBullet* p);
static void ShotcounterBullet_Mode1(ShotcounterBullet* p);
static void ShotcounterBullet_Mode2(ShotcounterBullet* p);

static void ShotcounterBullet_Update(ShotcounterBullet* p) {
  static const ShotcounterBulletFunc sShotcounterBulletModes[] = {
      ShotcounterBullet_Mode0,
      ShotcounterBullet_Mode1,
      ShotcounterBullet_Mode2,
  };
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    ShotcounterBullet_Die(p);
    return;
  }
  (sShotcounterBulletModes[p->mode[1]])(p);
}

static void ShotcounterBullet_Die(ShotcounterBullet* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void ShotcounterBullet_Mode0(ShotcounterBullet* p) {}

// 弾をまっすぐ飛ばし, 撃たれるか時間切れか地形に当たると煙を出して消える
static void ShotcounterBullet_Mode1(ShotcounterBullet* p) {
  u32* status = &(p->body).status;
  if (*status & BODY_STATUS_DEAD) {
    EXIT_BODY(p);
    PlaySound(SE_UNK_35);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if (*status & BODY_STATUS_HIT) {
    EXIT_BODY(p);
    PlaySound(SE_UNK_35);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else {
    if (p->work[1] == 1) {
      TileAttr attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
      if ((attr != 0) && !(attr & TATTR_SOFT_PLATFORM)) {
        CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        return;
      }
    }
    switch (p->mode[2]) {
      case 0: {
        SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 8));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        UpdateSpriteAnimation(p);
        break;
      }
    }
  }
}

static void ShotcounterBullet_Mode2(ShotcounterBullet* p) {}

static const HitboxDef sShotcounterBulletHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x01,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
};
