#include "entity_pool.h"
#include "global.h"
#include "score.h"
#include "weapon.h"

// クロールシールドの電気びりびり

static const HitboxDef sElecShieldSweepHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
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
};  // 0x08361724

static void ElecShieldSweep_Init(Weapon* p);
static void ElecShieldSweep_Update(Weapon* p);
static void ElecShieldSweep_Die(Weapon* p);

const WeaponRoutine gElecShieldSweepRoutine = {
    [ENTITY_INIT] = (void*)ElecShieldSweep_Init,
    [ENTITY_UPDATE] = (void*)ElecShieldSweep_Update,
    [ENTITY_DIE] = (void*)ElecShieldSweep_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void MenuExit_ShieldSweepElec(Weapon* p) {
  Player* z = (Player*)p->owner;
  if ((ZERO_B4(z)->status).element != ELEMENT_THUNDER || (ZERO_B4(z)->unequippedWeapons & (1 << WEAPON_SHIELD))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

Weapon* CreateShieldSweepElec(Player* z, s32 x, s32 y) {
  Weapon* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4(z)->mainCopy == WEAPON_SABER) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SHIELD_SWEEP_ELEC);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SHIELD_SWEEP_ELEC);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
    }
    p->owner = (void*)z;
    p->pos.x = x, p->pos.y = y;
    p->work[0] = 0, p->work[1] = 0;
  }
  return p;
}

static void ElecShieldSweep_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static void ElecShieldSweep_Init(Weapon* p) {
  Player* z = (Player*)p->owner;

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags2 &= ~CHARA;
  p->tileNum = 0, p->palID = 0;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM026_THUNDER_EFFECT, 6));
  INIT_BODY(p, sElecShieldSweepHitboxDefs, 1, NULL);
  Hitbox_InitWeaponBody(&p->body, sElecShieldSweepHitboxDefs, (u8)(Zero_CalcShieldBonus(z) + 4), -1, -1, -1);
  SET_FACING(p, p->work[0]);
  p->work[2] = 32;
  HitboxBody_SetOnHit(ElecShieldSweep_OnHit, &p->body);
  ElecShieldSweep_Update(p);
}

static void ElecShieldSweep_Update(Weapon* p) {
  UpdateSpriteAnimation(p);
  if (p->work[2] < 16) {
    if (p->work[2] & 1) {
      p->flags &= ~DISPLAY;
    } else {
      p->flags |= DISPLAY;
    }
  }
  if (((--p->work[2]) == 0xFF) || p->work[1]) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    ElecShieldSweep_Die(p);
  }
}

static void ElecShieldSweep_Die(Weapon* p) {
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

// 0x0803CE10
static void ElecShieldSweep_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_HIT) {
    Entity* p = body->owner;
    IncWeaponUseCount(&gScore, WEAPON_SHIELD);
    p->work[1] = 1;
  }
}
