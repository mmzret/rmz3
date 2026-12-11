#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "random.h"
#include "solid.h"
#include "stage/snowy_plains.h"
#include "stagerun.h"
#include "vfx/battle.h"
#include "world_collision.h"

// 雪原の崩れる雪の足場, プレイヤーが乗るか両脇の地面がなくなると崩れて落ちる

static void CrumblingSnow_Init(Solid*);
static void CrumblingSnow_Update(Solid*);
static void CrumblingSnow_Die(Solid*);

const SolidRoutine gCrumblingSnowRoutine = {
    [ENTITY_INIT] = (void*)CrumblingSnow_Init,
    [ENTITY_UPDATE] = (void*)CrumblingSnow_Update,
    [ENTITY_DIE] = (void*)CrumblingSnow_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void CrumblingSnow_Init(Solid* p) {
  static const HitboxDef sCrumblingSnowHitboxDefs[2] = {
      {
       kind : HITBOX_ATTACK,
       faction : FACTION_ENEMY,
       damage : 255,
       remaining : 0,
       layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
       range : {PIXEL(0), PIXEL(8), PIXEL(34), PIXEL(18)},
       },
      {
       kind : HITBOX_HURT,
       faction : FACTION_ENEMY,
       damage : 255,
       attr : {hurtMask : 0xFFFFFFFF},
       hitzone : 0x00,
       remaining : 0,
       range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
       },
  };

  if (p->work[0] == 0) {
    TileAttr attr = GetTileAttr(p->pos.x, p->pos.y);
    if (attr == 0) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    } else {
      INIT_BODY(p, sCrumblingSnowHitboxDefs, 0, NULL);
      p->pos.x += PIXEL(8);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
      CrumblingSnow_Update(p);
    }
  } else {
    p->flags |= FLIPABLE;
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    CrumblingSnow_Die(p);
  }
}

static void CrumblingSnow_Update(Solid* p) {
  // clang-format off
  if (
    (((p->body).status & BODY_STATUS_HIT) && (BODY(pZero2) != BODY_CHIP_LIGHT)) || 
    (GetTileAttr(p->pos.x + PIXEL(17), p->pos.y + 1) == 0) || 
    (GetTileAttr(p->pos.x - PIXEL(17), p->pos.y + 1) == 0)
  ) {
    // clang-format on
    Solid* q = AllocEntityLast(gSolidHeaderPtr);
    if (q != NULL) {
      INIT_SOLID_ROUTINE(q, SOLID_CRUMBLING_SNOW);
      q->work[0] = 1, q->work[1] = 0;
      q->pos.x = p->pos.x + PIXEL(8);
      q->pos.y = p->pos.y;
    }
    p->pos.x -= PIXEL(8);
    EXIT_BODY(p);
    p->flags |= FLIPABLE;
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    CrumblingSnow_Die(p);
  }
}

// 煙と雪のかけらを 1 秒ほど出したあと, 地形の雪を消して落ちていく, かけら (work[1]) はすぐに落ちる
static void CrumblingSnow_Die(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      if (p->work[1] != 0) {
        p->flags |= DISPLAY;
        EnableSpriteAnimation_Normal(p);
        p->spr.oam.priority = 3;
        SetSpriteAnimation(p, MOTION(OM157_SMOKE, (RANDOM(gRng) & 1) + 1));
        p->mode[1] = 2;
        break;
      }
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if ((p->work[2] & 7) == 0) {
        Coords32 c;
        c.y = p->pos.y + (RANDOM(gRng) & 0xFFF);
        if (p->work[2] & 8) {
          c.x = p->pos.x + PIXEL(9);
        } else {
          c.x = p->pos.x - PIXEL(9);
        }
        // IDIOM(plus-minus-n)
        c.x += (RANDOM(gRng) & 0x7FF) - PIXEL(4);
        CreateBattleVFXWithMotion(MOTION(OM157_SMOKE, 3), &c, RANDOM(gRng) & 1, RANDOM(gRng) & 1);
        if (gSolidHeaderPtr->remaining > 8) {
          Solid* q = AllocEntityLast(gSolidHeaderPtr);
          if (q != NULL) {
            INIT_SOLID_ROUTINE(q, SOLID_CRUMBLING_SNOW);
            q->work[0] = 1, q->work[1] = 1;
            q->pos.x = c.x;
            q->pos.y = c.y = p->pos.y;
          }
        }
      }
      if (p->work[2] < 60) {
        break;
      }
      if (p->work[0] == 0) {
        SnowyPlains_RemoveCrumblingSnow(&p->pos);
      }
      p->flags |= DISPLAY;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM157_SMOKE, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y < PIXEL(7)) {
        VELOCITY(p)->y += PIXEL(0.125);
      }
      UNK_COORD(p)->y = p->pos.y += VELOCITY(p)->y;
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(10)) {
        p->flags &= ~DISPLAY;
        EXIT_BODY(p);
        p->flags2 &= ~ENTI_PHYSICS;
        SET_SOLID_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}
