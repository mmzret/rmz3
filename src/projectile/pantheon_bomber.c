#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "projectile.h"
#include "sound.h"
#include "vfx/battle.h"
#include "world.h"

static const ProjectileFunc sPBombUpdates[2];
static const HitboxDef sPBombHitboxDefs[4];
static void PBomb_Init(Projectile* p);
static void PBomb_Update(Projectile* p);
static void PBomb_Die(Projectile* p);
static void PBomb_UpdateBomb(Projectile* p);
static void PBomb_UpdateBlast(Projectile* p);

Projectile* CreatePantheonBomb(Coords32* c, Coords32* d, u8 xflip) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_35);
    p->work[0] = xflip;
    p->work[1] = 0;
    p->pos.x = c->x;
    p->pos.y = c->y;
    UNK_COORD(p)->x = d->x;
    UNK_COORD(p)->y = d->y;
  }
  return p;
}

static Projectile* CreatePantheonBombBlast(Coords32* c, u8 kind) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_35);
    p->work[0] = kind;
    p->work[1] = 1;
    p->pos.x = c->x;
    p->pos.y = c->y;
  }
  return p;
}

static void PBomb_Init(Projectile* p) {
  if (p->work[1] == 0) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sPBombHitboxDefs[0], 4, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[1] == 1) {
    EnableSpriteAnimation_Affine(p);
    (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
    p->angle = 0;
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sPBombHitboxDefs[0], 4, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[2] = 255;
  PBomb_Update(p);
}

static void PBomb_Update(Projectile* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    PBomb_Die(p);
    return;
  }
  (sPBombUpdates[p->mode[1]])(p);
}

static void PBomb_Die(Projectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// 爆弾, 放物線で落ちて転がり, 点滅してから爆発して左右へ爆風を出す
static void PBomb_UpdateBomb(Projectile* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    EXIT_BODY(p);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 11));
      if (p->work[0] == 0) {
        VELOCITY(p)->x = -PIXEL(1.5);
      } else {
        VELOCITY(p)->x = PIXEL(1.5);
      }
      VELOCITY(p)->y = PIXEL(1);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(5));
      if (dy != 0) {
        p->pos.y += dy;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 12));
      p->work[3] = 48;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 13));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if ((p->work[3] == 0) || (--p->work[3] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      p->flags &= ~DISPLAY;
      Hitbox_SetDefs(&p->body, &sPBombHitboxDefs[2]);
      p->work[3] = 20;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
      PlaySound(SE_UNK_35);
      CreatePantheonBombBlast(&p->pos, 0);
      CreatePantheonBombBlast(&p->pos, 1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if ((p->work[3] == 0) || (--p->work[3] == 0)) {
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// 爆風, 左右へ走り, 壁に当たるか時間が来たら縮んで消える
static void PBomb_UpdateBlast(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPBombHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 14));
      if (p->work[0] == 0) {
        VELOCITY(p)->x = -PIXEL(2.5);
        SET_FACING(p, FALSE);
      } else {
        VELOCITY(p)->x = PIXEL(2.5);
        SET_FACING(p, TRUE);
      }
      VELOCITY(p)->y = 256;
      p->work[3] = 36;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 push;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (p->work[3] != 0) {
        p->work[3]--;
      }
      if (p->work[3] <= 9) {
        VELOCITY(p)->y += Q8_MUL_FLOOR(16 - VELOCITY(p)->y, Q8(0.063));
        (p->spr).mag.x = VELOCITY(p)->y;
        (p->spr).mag.y = VELOCITY(p)->y;
      }
      if (p->work[3] == 4) {
        EXIT_BODY(p);
      } else {
        if (VELOCITY(p)->x < 0) {
          push = Collision_PushOutRight(p->pos.x - PIXEL(8), p->pos.y);
        } else {
          push = Collision_PushOutLeft(p->pos.x + PIXEL(8), p->pos.y);
        }
        if (push != 0) {
          if (p->work[3] > 10) {
            p->work[3] = 10;
          }
          p->mode[2]++;
        }
      }
      if (p->work[3] == 0) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    case 2: {
      VELOCITY(p)->y += Q8_MUL_FLOOR(16 - VELOCITY(p)->y, Q8(0.063));
      (p->spr).mag.x = VELOCITY(p)->y;
      (p->spr).mag.y = VELOCITY(p)->y;
      if ((p->work[3] == 0) || (--p->work[3] == 0)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

const ProjectileRoutine gPBombRoutine = {
    [ENTITY_INIT] = (void*)PBomb_Init,
    [ENTITY_UPDATE] = (void*)PBomb_Update,
    [ENTITY_DIE] = (void*)PBomb_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static const ProjectileFunc sPBombUpdates[2] = {
    PBomb_UpdateBomb,
    PBomb_UpdateBlast,
};

static const HitboxDef sPBombHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(28), PIXEL(28)},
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
