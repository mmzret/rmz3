#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "progress.h"
#include "solid.h"
#include "stagerun.h"
#include "world.h"

// 多分巨大エレベータで雑魚ラッシュ中に上にある二つの台

static const Rect sGiantElevatorPlatformSize;

static void GiantElevatorPlatform_Init(Solid* p);
static void GiantElevatorPlatform_Update(Solid* p);
static void GiantElevatorPlatform_Die(Solid* p);

const SolidRoutine gGiantElevatorPlatformRoutine = {
    [ENTITY_INIT] = GiantElevatorPlatform_Init,
    [ENTITY_UPDATE] = GiantElevatorPlatform_Update,
    [ENTITY_DIE] = GiantElevatorPlatform_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

Solid* CreateGiantElevatorPlatform(u8 isRight) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_GE_PLATFORM);
    p->work[0] = isRight;
    if (isRight == 0) {
      p->pos.x = PIXEL(3696);
    } else {
      p->pos.x = PIXEL(3984);
    }
    p->pos.y = PIXEL(1712);
  }
  return p;
}

static void GiantElevatorPlatform_Init(Solid* p) {
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM155_GIANT_ELEVATOR_PLATFORM, 0));
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sGiantElevatorPlatformSize;
  p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
  VELOCITY(p)->x = PIXEL(0);
  VELOCITY(p)->y = PIXEL(2);
  if (p->work[0] == 0) {
    LOAD_OBJECT_GRAPHIC(OM155_GIANT_ELEVATOR_PLATFORM);
  }
  p->work[1] = (IS_METTAUR != 0);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  GiantElevatorPlatform_Update(p);
}

// gWorld.state[0] の進みに合わせて2回降りてきては上へ去る, IS_METTAUR が切り替わったら絵を読み直す
static void GiantElevatorPlatform_Update(Solid* p) {
  s16 dy;
  UpdateSpriteAnimation(p);
  if (p->work[1] != (IS_METTAUR != 0)) {
    p->work[1] = (IS_METTAUR != 0);
    LOAD_OBJECT_GRAPHIC(OM155_GIANT_ELEVATOR_PLATFORM);
  }
  switch (p->mode[1]) {
    case 0: {
      dy = (PIXEL(1792) - p->pos.y) >> 5;
      if (dy < VELOCITY(p)->y) {
        VELOCITY(p)->y = dy;
      }
      p->pos.y += VELOCITY(p)->y;
      if (dy > 32) {
        break;
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (gWorld.state[0] <= 4) {
        break;
      }
      VELOCITY(p)->y = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 2: {
      VELOCITY(p)->y += 4;
      p->pos.y -= VELOCITY(p)->y;
      if (p->pos.y < CAM->pos.y - PIXEL(128)) {
        p->flags2 &= ~ENTI_PHYSICS;
        VELOCITY(p)->y = PIXEL(2);
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      if (gWorld.state[0] <= 6) {
        break;
      }
      p->flags2 |= ENTI_PHYSICS;
      p->size = &sGiantElevatorPlatformSize;
      p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 4: {
      dy = (PIXEL(1792) - p->pos.y) >> 5;
      if (dy < VELOCITY(p)->y) {
        VELOCITY(p)->y = dy;
      }
      p->pos.y += VELOCITY(p)->y;
      if (dy > 32) {
        break;
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 5: {
      if (gWorld.state[0] <= 8) {
        break;
      }
      VELOCITY(p)->y = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 6: {
      VELOCITY(p)->y += 4;
      p->pos.y -= VELOCITY(p)->y;
      if (p->pos.y < CAM->pos.y - PIXEL(128)) {
        SET_SOLID_ROUTINE(p, ENTITY_DIE);
        GiantElevatorPlatform_Die(p);
      }
      break;
    }
  }
}

static void GiantElevatorPlatform_Die(Solid* p) {
  p->flags &= ~DISPLAY;
  p->flags2 &= ~ENTI_PHYSICS;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static const Rect sGiantElevatorPlatformSize = {PIXEL(0), PIXEL(8), PIXEL(64), PIXEL(16)};  // 0x083717C0
