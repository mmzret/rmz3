#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "solid.h"
#include "world.h"

// AreaX2 と WeilLabo の(縦にだけ)動く足場

static void Solid25_Init(Solid* p);
static void Solid25_Update(Solid* p);
static void Solid25_Die(Solid* _);

const SolidRoutine gAreaX2WeilLaboPlatformRoutine = {
    [ENTITY_INIT] = (void*)Solid25_Init,
    [ENTITY_UPDATE] = (void*)Solid25_Update,
    [ENTITY_DIE] = (void*)Solid25_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Solid25_Init(Solid* p) {
  static const Rect size = {PIXEL(0), PIXEL(24), PIXEL(32), PIXEL(48)};

  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  p->flags |= FLIPABLE;
  p->flags2 |= ENTI_PHYSICS;
  p->size = (Rect*)&size;
  p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
  p->pos.x += PIXEL(8);
  UNK_COORD(p)->y = p->pos.y - PIXEL(8);
  if (p->work[1] == 0) {
    SetSpriteAnimation(p, MOTION(OM124_AREA_X2_PLATFORM, 1));  // AreaX2
  } else {
    SetSpriteAnimation(p, MOTION(OM125_WEILLABO_PLATFORM, 0));  // WeilLabo
  }
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Solid25_Update(p);
}

static void Solid25_Update(Solid* p) {
  u16 val;
  u32 tmp = p->work[0] * 64;
  if (((gWorld.map.id & 0x7F) == ST_AREA_X2) || ((gWorld.map.id & 0x7F) == ST_WEILS_LABO)) {
    tmp += gWorld.work.areaX2.unk_008;
  }

  // 足場を上下に動かす
  val = tmp;
  val &= 0xFF;
  if (val < 0x80) {
    s32 y = (val * 0xC0) - PIXEL(48);
    p->pos.y = UNK_COORD(p)->y + y;
  } else {
    s32 y = ((val - 0x80) * 0xC0) - PIXEL(48);
    p->pos.y = UNK_COORD(p)->y - y;
  }
  UpdateSpriteAnimation(p);
}

static void Solid25_Die(Solid* _) {}
