#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "solid.h"
#include "world.h"

// グラフィックはバイル研究所の動く足場だけど、水にぷかぷか浮いてゼロが乗ると少し沈む足場
// 見たところ使われていない、前作の流氷のコードの残骸？

static const HitboxDef sSolid33HitboxDefs[2];
static const Rect sSolid33Size;

static void Solid33_Init(Solid* p);
static void Solid33_Update(Solid* p);
static void Solid33_Die(Solid* _);

const SolidRoutine gSolid33Routine = {
    [ENTITY_INIT] = (void*)Solid33_Init,
    [ENTITY_UPDATE] = (void*)Solid33_Update,
    [ENTITY_DIE] = (void*)Solid33_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Solid33_Init(Solid* p) {
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM125_WEILLABO_PLATFORM, 0));
  UpdateSpriteAnimation(p);
  INIT_BODY(p, &sSolid33HitboxDefs[0], 0, NULL);
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sSolid33Size;
  p->physicsAttr = (TATTR_CONVEYOR1 | SHAPE_BLOCK);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->pos.x += PIXEL(8);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Solid33_Update(p);
}

static void Solid33_Update(Solid* p) {
  s32 y = gWorld.sea - PIXEL(10);
  if (((p->body).status & BODY_STATUS_HIT) && (p->pos.y + PIXEL(8) > pZero2->pos.y)) {
    y = gWorld.sea - PIXEL(8);
  }
  p->pos.y = ((p->pos.y * 7) + y) >> 3;
}

static void Solid33_Die(Solid* _) {}

static const HitboxDef sSolid33HitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(8), PIXEL(66), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(36), PIXEL(60), PIXEL(8)},
     },
};

static const Rect sSolid33Size = {PIXEL(0), PIXEL(8), PIXEL(64), PIXEL(16)};
