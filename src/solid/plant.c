#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "solid.h"
#include "system_data.h"
#include "vfx.h"
#include "world_collision.h"

// 改造カードで出現する、鉢植え、花

static void ModPlant_Init(Solid*);
static void ModPlant_Update(Solid*);
static void ModPlant_Die(Solid*);

const SolidRoutine gModPlantRoutine = {
    [ENTITY_INIT] = ModPlant_Init,
    [ENTITY_UPDATE] = ModPlant_Update,
    [ENTITY_DIE] = ModPlant_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static void ModPlant_Init(Solid* p) {
  u8 enabled;
  if (p->work[0] == 0) {
    enabled = FLAG(gSystemSaveData.flags, MOD_PLANT);
  } else {
    enabled = FLAG(gSystemSaveData.flags, MOD_LILIES);
  }
  if (!enabled) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    SetSpriteAnimation(p, MOTION(OM231_PLANT, 0));
  } else {
    SetSpriteAnimation(p, MOTION(OM231_PLANT, 1));
  }
  UpdateSpriteAnimation(p);
  SET_FACING(p, FALSE);
  p->renderPrio = 30;
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  ModPlant_Update(p);
}

static void ModPlant_Update(Solid* p) { UpdateSpriteAnimation(p); }

static void ModPlant_Die(Solid* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }
