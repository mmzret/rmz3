#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "quake.h"
#include "solid.h"
#include "stage/old_residential.h"
#include "stagerun.h"

static void Solid11_Init(Solid* p);
static void Solid11_Update(Solid* p);
static void Solid11_Die(Solid* p);

const SolidRoutine gSolid11Routine = {
    [ENTITY_INIT] = (void*)Solid11_Init,
    [ENTITY_UPDATE] = (void*)Solid11_Update,
    [ENTITY_DIE] = (void*)Solid11_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Solid11_Init(Solid* p) {
  static const HitboxDef sSolid11HitboxDef = {
    kind : HITBOX_HURT,
    faction : FACTION_ENEMY,
    // リコイルロッドの攻撃 (属性はどれでも) にだけ反応する, リコイルロッドで押せる
    attr : {hurtMask : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_THUNDER) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_FLAME) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_ICE)},
    hitzone : 0xFF,
    remaining : 0,
    range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
  };

  const TileAttr attr = GetTileAttr(p->pos.x, p->pos.y);
  if (attr == 0) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  INIT_BODY(p, &sSolid11HitboxDef, 0, NULL);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->pos.x += PIXEL(8);
  p->pos.y += PIXEL(8);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Solid11_Update(p);
}

static void Solid11_Update(Solid* p) {
  if ((p->body).status & BODY_STATUS_WHITE) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      EXIT_BODY(p);
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM072_UNK, 0));
      SET_SOLID_ROUTINE(p, ENTITY_DIE);
      Solid11_Die(p);
    }
  }
}

static void Solid11_Die(Solid* p) {
  s32 y;

  switch (p->mode[1]) {
    case 0: {
      FUN_0800e370(&p->pos);
      AppendQuake(4, &p->pos);
      PlaySound(SE_UNK_11d);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y < PIXEL(7)) {
        VELOCITY(p)->y += PIXEL(0.125);
      }
      y = p->pos.y + VELOCITY(p)->y;
      p->pos.y = y;
      UNK_COORD(p)->y = y;
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(48)) {
        p->flags &= ~DISPLAY;
        SET_SOLID_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}
