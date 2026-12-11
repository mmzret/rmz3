#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "stagerun.h"
#include "vfx/battle.h"

static const ProjectileFunc sSpearookBoomerangPreUpdates[1];
static const ProjectileFunc sSpearookBoomerangModes[1];
static const HitboxDef sSpearookBoomerangHitboxDef;
static const u8 sSpearookBoomerangInitModes[4];
static void SpearookBoomerang_Update(Projectile* p);

void CreateSpearookBoomerang(s32 x, s32 y, u8 xflip, bool8 low) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    p->renderPrio = 8;
    INIT_PROJECTILE_ROUTINE(p, PROJ_44);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = xflip;
    p->work[3] = low;
  }
}

void SpearookBoomerang_OnHit(HitboxBody* body, Coords32* _, Coords32* __) {}

static void SpearookBoomerang_Init(Projectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sSpearookBoomerangInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sSpearookBoomerangHitboxDef, 1, SpearookBoomerang_OnHit);
  SpearookBoomerang_Update(p);
}

static void SpearookBoomerang_Update(Projectile* p) {
  (sSpearookBoomerangPreUpdates[p->mode[1]])(p);
  (sSpearookBoomerangModes[p->mode[1]])(p);
}

static void SpearookBoomerang_Die(Projectile* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void SpearookBoomerang_PreUpdateNop(Projectile* p) {}

// ブーメラン, 前へ投げ出されて減速し, 折り返して戻り画面外で消える
static void SpearookBoomerang_Mode0(Projectile* p) {
  switch (p->mode[2]) {
    case 0: {
      s16 t;
      s32 vy;
      UNK_COORD(p)->x = PIXEL(0.25);
      t = Sqrt(1280);
      VELOCITY(p)->x = -UNK_COORD(p)->x * t;
      if (p->work[2]) {
        UNK_COORD(p)->x = -UNK_COORD(p)->x;
        VELOCITY(p)->x = -VELOCITY(p)->x;
      }
      UNK_COORD(p)->y = t * 2;
      // FAKEMATCH(plus-minus-n)
      vy = PIXEL(0.625);
      vy -= p->work[3] * PIXEL(1.25);
      VELOCITY(p)->y = vy;
      SetSpriteAnimation(p, MOTION(OM215_SPEAROOK_BOOMERANG, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      if (UNK_COORD(p)->y != 0) {
        UNK_COORD(p)->y--;
        VELOCITY(p)->x += UNK_COORD(p)->x;
      }
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2]) {
        if (p->pos.x < CAM->pos.x - PIXEL(216)) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      } else if (p->pos.x > CAM->pos.x + PIXEL(216) - 1) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

const ProjectileRoutine gSpearookBoomerangRoutine = {
    [ENTITY_INIT] = (void*)SpearookBoomerang_Init,
    [ENTITY_UPDATE] = (void*)SpearookBoomerang_Update,
    [ENTITY_DIE] = (void*)SpearookBoomerang_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static const ProjectileFunc sSpearookBoomerangPreUpdates[1] = {
    SpearookBoomerang_PreUpdateNop,
};

static const ProjectileFunc sSpearookBoomerangModes[1] = {
    SpearookBoomerang_Mode0,
};

static const HitboxDef sSpearookBoomerangHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ENEMY,
  damage : 4,
  remaining : 0,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(13)},
};

static const u8 sSpearookBoomerangInitModes[4] = {0, 0, 0, 0};
