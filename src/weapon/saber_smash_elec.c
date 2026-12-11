#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "score.h"
#include "stagerun.h"
#include "weapon.h"
#include "world_collision.h"

// ラクサイガ雷が地面につくる電撃
typedef struct {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[56];      // 0xB4
} SmashElec;
static_assert(sizeof(SmashElec) == sizeof(Weapon));

static void SmashElec_OnHit(HitboxBody*, Coords32*, Coords32*);

static const HitboxDef sSaberSmashElecHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {element : ELEMENT_THUNDER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_NORMAL, ELEMENT_THUNDER)},
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0xFF,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
};  // 0x083616E0

static void SmashElec_Init(SmashElec* p);
static void SmashElec_Update(SmashElec* p);
static void SmashElec_Die(SmashElec* p);
static void SmashElec_Disappear(SmashElec* p);

const WeaponRoutine gSmashElecRoutine = {
    [ENTITY_INIT] = (void*)SmashElec_Init,
    [ENTITY_UPDATE] = (void*)SmashElec_Update,
    [ENTITY_DIE] = (void*)SmashElec_Die,
    [ENTITY_DISAPPEAR] = (void*)SmashElec_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void SmashElec_MenuExit(SmashElec* p) {
  Player* z = (Player*)p->owner;
  if ((ZERO_B4(z)->status).element != ELEMENT_THUNDER || (ZERO_B4(z)->unequippedWeapons & (1 << WEAPON_SABER))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

Entity* CreateSmashElec(Player* z, Coords32* c, u8 leftOrRight) {
  SmashElec* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4(z)->mainCopy == WEAPON_SABER) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_RAKUSAIGA);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_RAKUSAIGA);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
    }
    p->owner = (void*)z;
    (p->pos) = *c;
    p->work[0] = leftOrRight, p->work[1] = 0;
    ZERO_B4(z)->saberSmashElecCount++;
  }
  return (Entity*)p;
}

static void SmashElec_Init(SmashElec* p) {
  s32 y;
  Player* z = (Player*)p->owner;

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags2 &= ~CHARA;
  p->tileNum = 0, p->palID = 0;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM026_THUNDER_EFFECT, 6));
  INIT_BODY(p, sSaberSmashElecHitboxDefs, 1, NULL);
  Hitbox_InitWeaponBody(&p->body, sSaberSmashElecHitboxDefs, (u8)(Zero_CalcSaberBonus(z) + 8), -1, -1, -1);
  SET_FACING(p, p->work[0]);
  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = PIXEL(4);
  } else {
    VELOCITY(p)->x = -PIXEL(4);
  }

  // 出す場所の床が遠すぎたら出さない
  y = Collision_FindFloorY(p->pos.x, p->pos.y);
  if ((y - p->pos.y >= 0) ? (y - p->pos.y > PIXEL(15)) : (p->pos.y - y > PIXEL(15))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->pos.y = y;
  p->work[2] = 0xFF;
  HitboxBody_SetOnHit(SmashElec_OnHit, &p->body);
  SmashElec_Update(p);
}

static void SmashElec_Update(SmashElec* p) {
  s32 y;

  UpdateSpriteAnimation(p);

  // 敵に当たったら消える
  if (p->work[1] != 0) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    SmashElec_Die(p);
    return;
  }

  // 床に沿って這わせ, 段差が大きすぎるか時間切れで消える
  p->work[2]--;
  p->pos.x += VELOCITY(p)->x;
  y = Collision_FindFloorY(p->pos.x, p->pos.y);
  if ((y - p->pos.y >= 0) ? (y - p->pos.y > PIXEL(15)) : (p->pos.y - y > PIXEL(15))) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    SmashElec_Die(p);
    return;
  }
  p->pos.y = y;
  if (--p->work[2] == 0xFF) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    SmashElec_Die(p);
    return;
  }

  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(48)) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    SmashElec_Die(p);
  }
}

static void SmashElec_Die(SmashElec* p) {
  Player* z = (Player*)(p->owner);
  if (ZERO_B4(z)->saberSmashElecCount != 0) ZERO_B4(z)->saberSmashElecCount--;
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

static void SmashElec_Disappear(SmashElec* p) {
  Player* z = (Player*)(p->owner);
  if (ZERO_B4(z)->saberSmashElecCount != 0) ZERO_B4(z)->saberSmashElecCount--;
  p->flags &= ~DISPLAY;
  DeleteWeapon((Entity*)p);
}

// 0x0803CB64
static void SmashElec_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_HIT) {
    Entity* p = (Entity*)body->owner;
    IncWeaponUseCount(&gScore, WEAPON_SABER);
    p->work[1] = 1;
  }
}
