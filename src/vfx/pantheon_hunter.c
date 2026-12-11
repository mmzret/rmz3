#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "vfx.h"
#include "vfx/battle.h"

// パンテオンハンターが斬られたときに飛ぶ下半身, 地形の外なら落ちて, 中なら回りながら飛んで爆発する

// Entity.work[0]
enum {
  PHUNTER_DEBRIS_LEGS = 0,  // 斬られたパンテオンの下半身 (OM019_PANTHEON_HUNTER anim 5) (enemy/pantheon_hunter.c, enemy/phantom_sub.c)
};

typedef struct PHunterDebris {
  ENTITY_HDR;       // 0x00
  ENTITY_SPRITE;    // 0x28
  Coords32 origin;  // 0x74, 出た位置 (の 1 ピクセル下), ここが地形の外になると落ち始める
  bool8 xflip;      // 0x7C
  bool8 isRight;    // 0x7D, 出した側の isRight, xflip と違うと逆に回る
  u16 unk_7e;       // 0x7E
  u8 unk_80[4];     // 0x80
} PHunterDebris;
static_assert(sizeof(PHunterDebris) == sizeof(VFX));

static void PHunterDebris_Init(PHunterDebris*);
static void PHunterDebris_Update(PHunterDebris*);
static void PHunterDebris_Die(PHunterDebris*);

const VFXRoutine gPHunterDebrisRoutine = {
    [ENTITY_INIT] = (VFXFunc)PHunterDebris_Init,
    [ENTITY_UPDATE] = (VFXFunc)PHunterDebris_Update,
    [ENTITY_DIE] = (VFXFunc)PHunterDebris_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

void CreatePHunterDebris(Coords32* c, u8 kind, bool8 xflip, bool8 isRight) {
  PHunterDebris* g = AllocEntityLast(gVFXHeaderPtr);
  if (g != NULL) {
    INIT_VFX_ROUTINE(g, VFX_PHUNTER_DEBRIS);
    g->pos = *c;
    g->work[0] = kind;
    g->work[1] = 0;
    g->xflip = xflip;
    g->isRight = isRight;
  }
}

static void PHunterDebris_Init(PHunterDebris* p) {
  EnableSpriteAnimation_Rotatable(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 5));
  UpdateSpriteAnimation(p);
  SET_FACING((Entity*)p, p->xflip);
  p->renderPrio = 25;
  (p->origin).x = p->pos.x;
  (p->origin).y = p->pos.y + 1;
  p->work[2] = 0;
  p->work[3] = 1;
  VELOCITY(p)->y = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PHunterDebris_Update(p);
}

// 出た位置が地形の外なら落ちて地形に当たると爆発し, 中なら回りながら弧を描いて飛んで爆発する
static void PHunterDebris_Update(PHunterDebris* p) {
  s16 dx;
  u8 next;
  if (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  UpdateSpriteAnimation(p);
  switch (p->mode[1]) {
    case 0: {
      if (Collision_GetAttrAt((p->origin).x, (p->origin).y) == 0) {
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
        PHunterDebris_Die(p);
      }
      return;
    }
  }
  p->work[3] += p->work[2] >> 5;
  next = p->work[2] + p->work[3];
  dx = (COS(next) - COS(p->work[2])) * 8;
  p->pos.y -= (SIN(next) - SIN(p->work[2])) * 8;
  if (p->xflip == p->isRight) {
    p->angle = p->work[2];
    if (p->xflip) {
      p->pos.x += dx;
    } else {
      p->pos.x -= dx;
    }
  } else {
    p->angle = ~p->work[2];
    if (p->xflip) {
      p->pos.x -= dx;
    } else {
      p->pos.x += dx;
    }
  }
  p->work[2] += p->work[3];
  if (p->work[2] > 64) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    PHunterDebris_Die(p);
  }
}

static void PHunterDebris_Die(PHunterDebris* p) {
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
  PlaySound(SE_ENEMY_EXPLODE);
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}
