#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"
#include "sound.h"
#include "tile.h"
#include "vfx/battle.h"

static void BeetankShot_Init(Projectile* p);
static void BeetankShot_Update(Projectile* p);
static void BeetankShot_Die(Projectile* p);

const ProjectileRoutine gBeetankShotRoutine = {
    [ENTITY_INIT] = (void*)BeetankShot_Init,
    [ENTITY_UPDATE] = (void*)BeetankShot_Update,
    [ENTITY_DIE] = (void*)BeetankShot_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Projectile* CreateBeetankShot(Coords32* c1, Coords32* c2, bool8 isDirRight) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_16);
    p->work[0] = isDirRight;
    p->pos.x = c1->x, p->pos.y = c1->y;
    UNK_COORD(p)->x = c2->x, UNK_COORD(p)->y = c2->y;
  }
  return p;
}

static const HitboxDef sBeetankShotHitboxDefs[];

static void BeetankShot_Init(Projectile* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sBeetankShotHitboxDefs[0], 2, NULL);
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }
  p->work[2] = 0xFF;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  BeetankShot_Update(p);
}

static void BeetankShot_Fly(Projectile* p);
static void BeetankShot_Explode(Projectile* p);

static void BeetankShot_Update(Projectile* p) {
  // 0x0836B350
  static const ProjectileFunc sBeetankShotModes[2] = {
      BeetankShot_Fly,
      BeetankShot_Explode,
  };

  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  (sBeetankShotModes[p->mode[1]])(p);
}

static void BeetankShot_Die(Projectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// 前方へ放物線を描いて飛び, 地形に当たったら爆発に移る, 撃たれたら消える
static void BeetankShot_Fly(Projectile* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    EXIT_BODY(p);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if ((p->body).status & BODY_STATUS_HIT) {
    EXIT_BODY(p);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    PlaySound(SE_UNK_35);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else {
    switch (p->mode[2]) {
      case 0: {
        s32 x;
        SetSpriteAnimation(p, MOTION(OM062_BEETANK, 3));
        if (!(p->flags & X_FLIP)) {
          x = p->pos.x - PIXEL(96);
        } else {
          x = p->pos.x + PIXEL(96);
        }
        UNK_COORD(p)->x = 30;
        VELOCITY(p)->x = (x - p->pos.x) / UNK_COORD(p)->x;
        VELOCITY(p)->y = -(UNK_COORD(p)->x / 2) * PIXEL(0.25);
        UNK_COORD(p)->x--;
        p->work[3] = 0;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        VELOCITY(p)->y += PIXEL(0.25);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        UpdateSpriteAnimation(p);
        if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
          p->mode[1] = 1;
          p->mode[2] = 0;
        }
        break;
      }
    }
  }
}

// 着弾して爆発し, 爆風の当たり判定を 20 フレーム残す
static void BeetankShot_Explode(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      p->flags &= ~DISPLAY;
      p->work[2] = 20;
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(8);
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      PlaySound(SE_UNK_35);
      Hitbox_SetDefs(&p->body, &sBeetankShotHitboxDefs[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const HitboxDef sBeetankShotHitboxDefs[3] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(8), PIXEL(24), PIXEL(24)},
     },
};  // 0x0836B358
