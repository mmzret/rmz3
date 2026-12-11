#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "quake.h"
#include "solid.h"
#include "stage/anatre_forest.h"
#include "stagerun.h"

// アナトレーの森で, リコイルロッドの先にある壊せるブロックを壊す見えない判定 (kind 0) と, 壊れたブロックが落ちていく破片 (kind 1)

static void BlockBreaker_Init(Solid* p);
static void BlockBreaker_Update(Solid* p);
static void BlockBreaker_Die(Solid* p);

const SolidRoutine gBlockBreakerRoutine = {
    [ENTITY_INIT] = (void*)BlockBreaker_Init,
    [ENTITY_UPDATE] = (void*)BlockBreaker_Update,
    [ENTITY_DIE] = (void*)BlockBreaker_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Solid* CreateBlockBreaker(u8 n) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_BLOCK_BREAKER);
    p->work[0] = n, p->work[1] = 0;
  }
  return p;
}

void CreateFallingBlock(u8 n, s32 x, s32 y) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_BLOCK_BREAKER);
    p->pos.x = x + PIXEL(24);
    p->pos.y = y;
    p->work[0] = n, p->work[1] = 1;
    p->flags |= DISPLAY;
    EnableSpriteAnimation_Normal(p);
    SetSpriteAnimation(p, MOTION(OM112_ANATRE_CUBE, 15));
    UpdateSpriteAnimation(p);
    AppendQuake(5, &p->pos);
  }
}

static void BlockBreaker_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

static void BlockBreaker_Init(Solid* p) {
  static const HitboxDef sBlockBreakerHitboxDef = {
    kind : HITBOX_HURT,
    faction : FACTION_ENEMY,
    damage : 0,
    // リコイルロッドの攻撃 (属性はどれでも) にだけ反応する, リコイルロッドで押せる
    attr : {hurtMask : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_THUNDER) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_FLAME) | ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_ICE)},
    hitzone : 0xFF,
    remaining : 0,
    range : {PIXEL(0), PIXEL(0), -PIXEL(1), -PIXEL(96)},
  };

  p->flags |= FLIPABLE;
  if (p->work[1] == 0) {
    INIT_BODY(p, &sBlockBreakerHitboxDef, 0, BlockBreaker_OnHit);
    p->flags2 &= ~WHITE_PAINTABLE;
    p->invincibleID = p->uniqueID;
    SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
    BlockBreaker_Update(p);
  } else {
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    BlockBreaker_Die(p);
  }
}

static void BlockBreaker_Update(Solid* p) {
  Entity* player = (Entity*)pZero2;
  p->pos.x = player->pos.x;
  p->pos.y = player->pos.y;
}

static void BlockBreaker_Die(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->mode[1]++;
      break;
    }
    case 1: {
      s32 y;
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

// リコイルロッドの攻撃範囲の中央と四隅のうち最初に見つかった壊せるブロックを壊す, 決まった x の範囲ではロッドの攻撃でも壊さない
static void BlockBreaker_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  HitboxBody* opponent = body->opponent;
  const HitboxDef* def = opponent->hitDef;
  Coords32* c = opponent->coord;
  const Rect* range = &def->range;
  s32 x, y, hw, hh;
  if ((c->x >= PIXEL(7200)) && (c->x < PIXEL(7440))) {
    return;
  }
  if (!(opponent->owner->flags & X_FLIP)) {
    x = c->x + range->x;
  } else {
    x = c->x - range->x;
  }
  y = c->y + range->y;
  hw = (u16)range->w >> 1;
  hh = (u16)range->h >> 1;
  if (AnatreForest_IsBreakableBlock(x, y)) {
    AnatreForest_BreakBlock(x, y);
  } else if (AnatreForest_IsBreakableBlock(x + hw, y + hh)) {
    AnatreForest_BreakBlock(x + hw, y + hh);
  } else if (AnatreForest_IsBreakableBlock(x + hw, y - hh)) {
    AnatreForest_BreakBlock(x + hw, y - hh);
  } else if (AnatreForest_IsBreakableBlock(x - hw, y + hh)) {
    AnatreForest_BreakBlock(x - hw, y + hh);
  } else if (AnatreForest_IsBreakableBlock(x - hw, y - hh)) {
    AnatreForest_BreakBlock(x - hw, y - hh);
  } else {
    body->status &= ~BODY_STATUS_WHITE;
  }
}
