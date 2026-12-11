#include "camera.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "quake.h"
#include "solid.h"
#include "stagerun.h"
#include "world.h"

static const Rect sGiantElevatorPierSize;

static void GiantElevatorPier_Init(Solid* p);
static void GiantElevatorPier_Update(Solid* p);
static void GiantElevatorPier_Die(Solid* p);

const SolidRoutine gGiantElevatorPierRoutine = {
    [ENTITY_INIT] = GiantElevatorPier_Init,
    [ENTITY_UPDATE] = GiantElevatorPier_Update,
    [ENTITY_DIE] = GiantElevatorPier_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static void GiantElevatorPier_Init(Solid* p) {
  if (gWorld.state[0] != 0) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM154_GIANT_ELEVATOR_PIER, 0));
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sGiantElevatorPierSize;
  p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->pos.x -= PIXEL(8);
  p->pos.y = Collision_FindFloorY(p->pos.x - PIXEL(72), p->pos.y) + PIXEL(1) + 1;
  LOAD_OBJECT_GRAPHIC(OM154_GIANT_ELEVATOR_PIER);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  GiantElevatorPier_Update(p);
}

// gWorld.state[0] が立つと揺れて左へ離れていき, 動き出して少ししたら state[0] を 2 にする
static void GiantElevatorPier_Update(Solid* p) {
  UpdateSpriteAnimation(p);
  if (gWorld.state[0] != 0) {
    if (p->mode[1] == 0) {
      AppendQuake(1, &p->pos);
      SetSpriteAnimation(p, MOTION(OM154_GIANT_ELEVATOR_PIER, 0));
      p->work[2] = 10;
      p->mode[1]++;
    }
    if (VELOCITY(p)->x < 256) {
      VELOCITY(p)->x += 8;
    }
    p->pos.x -= VELOCITY(p)->x;
    if ((p->work[2] != 0) && (--p->work[2] == 0)) {
      gWorld.state[0] = 2;
    }
    if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
      SET_SOLID_ROUTINE(p, ENTITY_DIE);
      GiantElevatorPier_Die(p);
    }
  }
}

static void GiantElevatorPier_Die(Solid* p) {
  p->flags &= ~DISPLAY;
  p->flags2 &= ~ENTI_PHYSICS;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static const Rect sGiantElevatorPierSize = {PIXEL(0), PIXEL(7), PIXEL(128), PIXEL(16)};
