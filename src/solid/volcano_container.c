#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "solid.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

// リコイルロッドで押せる棺桶みたいなコンテナ

static const u16 sVolcanoContainerCountIDs[2];

static const HitboxDef sVolcanoContainerHitboxDef;
static const Rect sVolcanoContainerSize;

static void VolcanoContainer_Init(Solid* p);
static void VolcanoContainer_Update(Solid* p);
static void VolcanoContainer_Die(Solid* _);

const SolidRoutine gVolcanoContainerRoutine = {
    [ENTITY_INIT] = (void*)VolcanoContainer_Init,
    [ENTITY_UPDATE] = (void*)VolcanoContainer_Update,
    [ENTITY_DIE] = (void*)VolcanoContainer_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Solid* CreateVolcanoContainer(u8 n, s32 x, s32 y) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_VOLCANO_CONTAINER);
    p->work[0] = n;
    p->pos.x = x;
    UNK_COORD(p)->y = x;
    p->pos.y = y;
  }
  return p;
}

static void VolcanoContainer_Init(Solid* p) {
  s8 px;
  p->flags |= FLIPABLE;
  px = gRunProgress.progress.vars[sVolcanoContainerCountIDs[p->work[0]]];
  p->pos.x += (px * PIXEL(1));
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  p->pos.y -= (PIXEL(32) - 1);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  VolcanoContainer_Update(p);
}

// リコイルロッドで突かれるとプレイヤーと反対へ滑り, 止まった位置を gRunProgress に残して次に来たときもそこに置く
static void VolcanoContainer_Update(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(44)) {
        break;
      }
      p->flags |= DISPLAY;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM153_VOLCANO_COFFIN, 0));
      INIT_BODY(p, &sVolcanoContainerHitboxDef, 0, NULL);
      p->flags2 &= ~WHITE_PAINTABLE;
      p->invincibleID = p->uniqueID;
      p->flags2 |= ENTI_PHYSICS;
      p->size = (Rect*)&sVolcanoContainerSize;
      p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_RECOILED) {
        if (pZero2->pos.x > p->pos.x + PIXEL(42)) {
          VELOCITY(p)->x = -PIXEL(4.25);
          UNK_COORD(p)->x = -PIXEL(42);
          p->work[2] = 0;
          p->mode[1] = 2;
          break;
        }
        if (pZero2->pos.x < p->pos.x - PIXEL(42)) {
          VELOCITY(p)->x = PIXEL(4.25);
          UNK_COORD(p)->x = PIXEL(42);
          p->work[2] = 0;
          p->mode[1] = 2;
          break;
        }
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(44)) {
        p->flags &= ~DISPLAY;
        EXIT_BODY(p);
        p->flags2 &= ~ENTI_PHYSICS;
        p->mode[1] = 0;
      }
      break;
    }
    case 2: {
      bool32 sliding;
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x = (VELOCITY(p)->x * 15) / 16;
      sliding = TRUE;
      if (Collision_PushOutUp(p->pos.x + UNK_COORD(p)->x, p->pos.y + PIXEL(8)) != 0) {
        sliding = FALSE;
        if (UNK_COORD(p)->x < 0) {
          p->pos.x += Collision_PushOutRight(p->pos.x + UNK_COORD(p)->x, p->pos.y + PIXEL(8));
        } else {
          p->pos.x += Collision_PushOutLeft(p->pos.x + UNK_COORD(p)->x, p->pos.y + PIXEL(8));
        }
      }
      p->work[2]++;
      if ((p->work[2] & 1) && sliding) {
        Coords32 c;
        // IDIOM(plus-minus-n)
        c.x = p->pos.x + PIXEL(JITTER(gRng, 35));
        c.y = p->pos.y + PIXEL(36);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
      }
      if ((VELOCITY(p)->x >= -PIXEL(0.25)) && (VELOCITY(p)->x <= PIXEL(0.25))) {
        gRunProgress.progress.vars[sVolcanoContainerCountIDs[p->work[0]]] = (p->pos.x - UNK_COORD(p)->y) >> 8;
        VELOCITY(p)->x = 0;
        p->mode[1] = 1;
      }
      break;
    }
  }
}

static void VolcanoContainer_Die(Solid* _) {}

static const HitboxDef sVolcanoContainerHitboxDef = {
  kind : HITBOX_HURT,
  faction : FACTION_ENEMY,
  damage : 0,
  // リコイルロッドの攻撃 (属性はどれでも) にだけ反応する, リコイルロッドで押せる
  attr : {hurtMask : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_THUNDER) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_FLAME) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_ICE)},
  hitzone : 0xFF,
  remaining : 0,
  range : {PIXEL(0), PIXEL(20), PIXEL(80), PIXEL(40)},
};

static const Rect sVolcanoContainerSize = {PIXEL(0), PIXEL(18), PIXEL(80), PIXEL(36)};

static const u16 sVolcanoContainerCountIDs[2] = {PVAR_VOLCANO_CONTAINER, PVAR_VOLCANO_CONTAINER + 1};
