#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "progress.h"
#include "quake.h"
#include "solid.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world_collision.h"

static const HitboxDef sSeaLevelButtonHitboxDefs[2];
static const Rect sSizes[2];
static const u16 sSeaLevelButtonFlags[4];

static void SeaLevelButton_Init(Solid*);
static void SeaLevelButton_Update(Solid*);
static void SeaLevelButton_Die(Solid*);

const SolidRoutine gSeaLevelButtonRoutine = {
    [ENTITY_INIT] = SeaLevelButton_Init,
    [ENTITY_UPDATE] = SeaLevelButton_Update,
    [ENTITY_DIE] = SeaLevelButton_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

Solid* CreateSeaLevelButton(u8 idx, Coords32* c) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_SEA_LV_BTN);
    p->pos.x = c->x;
    p->pos.y = c->y;
    p->work[0] = idx;
  }
  return p;
}

static void SeaLevelButton_Init(Solid* p) {
  p->flags |= FLIPABLE;
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  if (IS_MISSION) {
    INIT_BODY(p, &sSeaLevelButtonHitboxDefs[0], 0, NULL);
    SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  } else {
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
  }
}

// ゼロが 30 フレーム乗り続けると押されてフラグを立て, 攻撃で壊されると煙を出して残骸 (ENTITY_DIE) になる
static void SeaLevelButton_Update(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(16)) {
        break;
      }
      p->work[2] = FLAG(gRunProgress.progress.flags, sSeaLevelButtonFlags[p->work[0]]) != 0;
      LOAD_OBJECT_GRAPHIC(OM181_SEA_LEVEL_BUTTON);
      p->flags |= DISPLAY;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, p->work[2] ? MOTION(OM181_SEA_LEVEL_BUTTON, 1) : MOTION(OM181_SEA_LEVEL_BUTTON, 0));
      p->flags2 |= ENTI_PHYSICS;
      p->size = (Rect*)&sSizes[FLAG(gRunProgress.progress.flags, sSeaLevelButtonFlags[p->work[0]]) != 0];
      p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_HIT) {
        if (++p->work[3] >= 30) {
          SET_FLAG(gRunProgress.progress.flags, sSeaLevelButtonFlags[p->work[0]]);
        }
      } else {
        p->work[3] = 0;
      }
      if (FLAG(gRunProgress.progress.flags, sSeaLevelButtonFlags[p->work[0]]) && !p->work[2]) {
        p->work[2] = TRUE;
        AppendQuake(4, &p->pos);
        PlaySound(SE_UNK_91);
        SetSpriteAnimation(p, MOTION(OM181_SEA_LEVEL_BUTTON, 1));
        p->flags2 |= ENTI_PHYSICS;
        p->size = (Rect*)&sSizes[1];
        p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(16)) {
        p->flags &= ~DISPLAY;
        p->flags2 &= ~ENTI_PHYSICS;
        p->mode[1] = 0;
      }
      break;
    }
  }
  if ((p->body).status & BODY_STATUS_WHITE) {
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    p->flags2 &= ~ENTI_PHYSICS;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    PlaySound(SE_UNK_31);
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    SeaLevelButton_Die(p);
  }
}

static void SeaLevelButton_Die(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(16)) {
        return;
      }
      LOAD_OBJECT_GRAPHIC(OM181_SEA_LEVEL_BUTTON);
      p->flags |= DISPLAY;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM181_SEA_LEVEL_BUTTON, 2));
      p->flags2 |= ENTI_PHYSICS;
      p->size = &sSizes[1];
      p->physicsAttr = (TATTR_CONVEYOR1 | SHAPE_BLOCK);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(16)) {
        p->flags &= ~DISPLAY;
        p->flags2 &= ~ENTI_PHYSICS;
        p->mode[1] = 0;
      }
      break;
    }
  }
}

static const HitboxDef sSeaLevelButtonHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-8), PIXEL(30), PIXEL(6)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     layer : {noDamage : 0xFFCEF7BD},
     range : {PIXEL(0), PIXEL(0), PIXEL(64), PIXEL(64)},
     },
};

static const Rect sSizes[2] = {
    {0, 0,     0x2000, 0x1400},
    {0, 0x400, 0x2000, 0x1400},
};

// ボタン (work[0]) ごとの押されたことを覚えておくフラグ
static const u16 sSeaLevelButtonFlags[4] = {FLAG_OCEAN_BTN_1, FLAG_OCEAN_BTN_2, FLAG_OCEAN_BTN_3, FLAG_OCEAN_BTN_4};  // 0x083719B4
