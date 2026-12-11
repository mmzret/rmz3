#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "score.h"
#include "weapon.h"

// A firework of Burst shot

static const HitboxDef sBurstShotHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ALLY,
  role : ROLE_PLAYER,
  damage : 2,
  attr : {atk : {type : ATK_BURST_SHOT, flags : ATKFLAG_ENCHANTABLE, comboLv : 2}},
  layer : {atk : ATK_LAYER_BURST_SHOT},
  range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
};  // 0x083615AC

static void BurstShot_Init(Weapon* p);
static void BurstShot_Update(Weapon* p);
static void BurstShot_Die(Weapon* p);

const WeaponRoutine gBurstShotRoutine = {
    [ENTITY_INIT] = (void*)BurstShot_Init,
    [ENTITY_UPDATE] = (void*)BurstShot_Update,
    [ENTITY_DIE] = (void*)BurstShot_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void MenuExit_BurstShot(Weapon* p) {
  Player* z = (Player*)p->owner;
  if ((ZERO_B4(z)->status).element != ELEMENT_FLAME || (ZERO_B4(z)->unequippedWeapons & (1 << WEAPON_BUSTER))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

Weapon* CreateBurstShot(Player* z, Weapon* q, u8 n, s32 x, s32 y) {
  Weapon* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4(z)->mainCopy == WEAPON_BUSTER) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_BURST_SHOT);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_BURST_SHOT);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
    }
    p->owner = (Entity*)z;
    p->link = (void*)q;
    p->pos = q->pos;
    p->work[0] = n, p->work[1] = 0;
    p->pos.x += x;
    p->pos.y += y;
  }
  return p;
}

static const MotionID sBurstShotAnimations[3];
static void BurstShot_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static void BurstShot_Init(Weapon* p) {
  HitboxBody* body;
  Player* z = (Player*)p->owner;
  Entity* parent = (Entity*)p->link;

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, sBurstShotAnimations[p->work[0]]);
  INIT_BODY(p, &sBurstShotHitboxDef, 1, NULL);
  body = &p->body;
  Hitbox_InitWeaponBody(body, &sBurstShotHitboxDef, (u8)(Zero_CalcBusterBonus(z) + 2), ELEMENT_FLAME, 2, (parent->work[3] >> 2) + 2);
  body->onHit = BurstShot_OnHit;
  BurstShot_Update(p);
}

static void BurstShot_Update(Weapon* p) {
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    BurstShot_Die(p);
  }
}

static void BurstShot_Die(Weapon* p) {
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

// 0x0803B73C
static void BurstShot_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_HIT) IncWeaponUseCount(&gScore, WEAPON_BUSTER);
}

static const MotionID sBurstShotAnimations[3] = {
    MOTION(CM083_BURST_SHOT_FIREWORK, 0),
    MOTION(CM083_BURST_SHOT_FIREWORK, 1),
    MOTION(CM083_BURST_SHOT_FIREWORK, 2),
};  // 0x083615D8
