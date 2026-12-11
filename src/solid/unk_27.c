#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "solid.h"
#include "world.h"

// 水没した図書館などで感電させる見えない当たり判定
// kind 0 はプレイヤーの真下の水面, kind 1 はプレイヤーのいる場所の左右の壁と天井と床 (work[1] で選ぶ)

static void ElectricField_Init(Solid* p);
static void ElectricField_Update(Solid* p);
static void ElectricField_Die(Solid* _);

const SolidRoutine gElectricFieldRoutine = {
    [ENTITY_INIT] = (void*)ElectricField_Init,
    [ENTITY_UPDATE] = (void*)ElectricField_Update,
    [ENTITY_DIE] = (void*)ElectricField_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Solid* CreateElectricWater(void) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_ELECTRIC_FIELD);
    p->work[0] = 0;
  }
  return p;
}

Solid* CreateElectricWall(u8 side) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_ELECTRIC_FIELD);
    p->work[0] = 1, p->work[1] = side;
  }
  return p;
}

void ElectricField_Enable(Solid* p) {
  if (p != NULL) p->work[3] = 1;
}

void ElectricField_Disable(Solid* p) {
  if (p != NULL) p->work[3] = 0;
}

static const HitboxDef sElectricFieldHitboxDefs[];

static void ElectricField_Init(Solid* p) {
  p->work[2] = p->work[3] = 0;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    INIT_BODY(p, &sElectricFieldHitboxDefs[0], 0, NULL);
  } else {
    INIT_BODY(p, &sElectricFieldHitboxDefs[1 + p->work[1]], 0, NULL);
  }
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  ElectricField_Update(p);
}

// 水面の判定は ElectricField_Enable / Disable に合わせて出し入れし, それぞれプレイヤーに合わせて水面や壁に張り付く
static void ElectricField_Update(Solid* p) {
  if (p->work[0] == 0) {
    if (p->work[3] != p->work[2]) {
      p->work[2] = p->work[3];
      if (p->work[3]) {
        INIT_BODY(p, &sElectricFieldHitboxDefs[0], 0, NULL);
      } else {
        EXIT_BODY(p);
      }
    }
    p->pos.x = pZero2->pos.x;
    p->pos.y = gWorld.sea;
  } else {
    p->pos.x = pZero2->pos.x;
    p->pos.y = pZero2->pos.y;
    if (p->work[1] == 0) {
      p->pos.x = Collision_FindLeftWallX(p->pos.x, p->pos.y);
      if ((gWorld.map.id & 0x7F) == ST_SUNKEN_LIBRARY) {
        if (p->pos.y > PIXEL(1208)) {
          p->pos.y = PIXEL(1208);
        } else if (p->pos.y < PIXEL(1064)) {
          p->pos.y = PIXEL(1064);
        }
      }
    } else if (p->work[1] == 1) {
      p->pos.x = Collision_FindRightWallX(p->pos.x, p->pos.y);
    } else if (p->work[1] == 2) {
      p->pos.y = Collision_FindCeilingY(p->pos.x, p->pos.y);
    } else {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    }
  }
}

static void ElectricField_Die(Solid* _) {}

static const HitboxDef sElectricFieldHitboxDefs[5] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 6,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(80), PIXEL(8), PIXEL(-98)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 6,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(-6), PIXEL(-16), PIXEL(16), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 6,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(6), PIXEL(-16), PIXEL(16), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 6,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-6), PIXEL(8), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 6,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(6), PIXEL(8), PIXEL(16)},
     },
};  // 0x083710F4
