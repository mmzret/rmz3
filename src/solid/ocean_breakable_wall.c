#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "quake.h"
#include "random.h"
#include "solid.h"
#include "sound.h"
#include "stage/ocean.h"
#include "stagerun.h"
#include "vfx/bubble.h"
#include "world.h"

// Wall that can be destroyed by Charge Recoil Rod in Ocean highway ruins.

static const HitboxDef sOceanBreakableWallHitboxDef;

static void OceanBreakableWall_Init(Solid* p);
static void OceanBreakableWall_Update(Solid* p);
static void OceanBreakableWall_Die(Solid* p);

const SolidRoutine gOceanBreakableWallRoutine = {
    [ENTITY_INIT] = OceanBreakableWall_Init,
    [ENTITY_UPDATE] = OceanBreakableWall_Update,
    [ENTITY_DIE] = OceanBreakableWall_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static void OceanBreakableWall_Init(Solid* p) {
  if (GetTileAttr(p->pos.x, p->pos.y) == 0) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  INIT_BODY(p, &sOceanBreakableWallHitboxDef, 0, NULL);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->pos.x += PIXEL(8);
  p->pos.y += PIXEL(8);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  OceanBreakableWall_Update(p);
}

static void OceanBreakableWall_Update(Solid* p) {
  if ((p->body).status & BODY_STATUS_WHITE) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      EXIT_BODY(p);
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM182_OCEAN_BREAKABLE_WALL, 1));
      SET_SOLID_ROUTINE(p, ENTITY_DIE);
      OceanBreakableWall_Die(p);
    }
  }
}

// 壊れたら泡を出しながら落ちていき, 画面から離れたら消える
static void OceanBreakableWall_Die(Solid* p) {
  s32 y;
  s32 i;

  switch (p->mode[1]) {
    case 0: {
      Ocean_RemoveBreakableWall(&p->pos);
      AppendQuake(4, &p->pos);
      PlaySound(SE_UNK_e2);
      for (i = 0; i < 16; i++) {
        // IDIOM(plus-minus-n)
        s32 bx = p->pos.x - PIXEL(16) + (RANDOM(gRng) & 0x1FFF);
        // IDIOM(plus-minus-n)
        s32 by = p->pos.y - PIXEL(16) + (RANDOM(gRng) & 0x1FFF);
        CreateBubble(bx, by, RANDOM(gRng) & 3);
      }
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

static const HitboxDef sOceanBreakableWallHitboxDef = {
  kind : HITBOX_HURT,
  faction : FACTION_ENEMY,
  // リコイルロッドの攻撃 (属性はどれでも) にだけ反応する, リコイルロッドで押せる
  attr : {hurtMask : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_THUNDER) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_FLAME) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_ICE)},
  hitzone : 0xFF,
  remaining : 0,
  range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
};
