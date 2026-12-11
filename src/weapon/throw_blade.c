#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "score.h"
#include "weapon.h"

// ザンエイダン

// props (56bytes, offset: 0xB4..)
typedef struct ThrowBladeProps {
  Weapon* saber;  // 0xB4
  u8 unk_b8[8];   // 0xB8
  u8 element;     // 0xC0
  u8 unk_c1[43];
} ThrowBladeProps;

typedef struct {
  HITBOX_ENTITY_HDR;      // 0x00
  ThrowBladeProps props;  // 0xB4
} ThrowBlade;
static_assert(sizeof(ThrowBlade) == sizeof(Weapon));

static const HitboxDef sThrowBladeHitboxDef_Normal[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 6,
     attr : {atk : {type : ATK_THROW_BLADE, flags : ATKFLAG_SLASH, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_UNK8_11(ELEMENT_NONE)},
     range : {PIXEL(7), PIXEL(1), PIXEL(27), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0xFF,
     remaining : 0,
     range : {PIXEL(7), PIXEL(1), PIXEL(27), PIXEL(17)},
     },
};  // 0x08361630

// アイスチップ装備時
static const HitboxDef sThrowBladeHitboxDef_Ice[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 6,
     attr : {atk : {type : ATK_THROW_BLADE, flags : ATKFLAG_SLASH, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_UNK8_11(ELEMENT_NONE)},
     range : {PIXEL(10), PIXEL(1), PIXEL(35), PIXEL(23)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0xFF,
     remaining : 0,
     range : {PIXEL(10), PIXEL(1), PIXEL(35), PIXEL(23)},
     },
};  // 0x08361660

static void ThrowBlade_Init(ThrowBlade* p);
static void ThrowBlade_Update(ThrowBlade* p);
static void ThrowBlade_Die(ThrowBlade* p);
static void ThrowBlade_OnHit(HitboxBody* body, Coords32* _, Coords32* __);

const WeaponRoutine gThrowBladeRoutine = {
    [ENTITY_INIT] = (void*)ThrowBlade_Init,
    [ENTITY_UPDATE] = (void*)ThrowBlade_Update,
    [ENTITY_DIE] = (void*)ThrowBlade_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void ThrowBlade_MenuExit(ThrowBlade* p) {
  Player* z = (Player*)p->owner;
  ThrowBladeProps* s = &p->props;
  if ((s->element != (ZERO_B4(z)->status).element)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

Weapon* CreateThrowBlade(Player* z, Weapon* saber, bool8 isIce) {
  ThrowBlade* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    ThrowBladeProps* s;

    if (ZERO_B4D(z).mainCopy == WEAPON_SABER) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_ZANEIDAN);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0];
      p->palID = gWeaponPalIDs[0];
      if (isIce) {
        const u8 element = (ZERO_B4(z)->status).element;
        SetWeaponElement(0, element);
      }
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_ZANEIDAN);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1];
      p->palID = gWeaponPalIDs[1];
      if (isIce) {
        const u8 element = (ZERO_B4(z)->status).element;
        SetWeaponElement(1, element);
      }
    }
    p->owner = (Entity*)z;
    s = &p->props;
    s->saber = saber;
    s->element = (ZERO_B4(z)->status).element;
    p->work[0] = isIce, p->work[1] = 0;
  }
  return (Weapon*)p;
}

static void ThrowBlade_Init(ThrowBlade* p) {
  u8 atk;
  Weapon* saber = (&p->props)->saber;
  Player* z = (Player*)p->owner;

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags2 &= ~CHARA;
  p->tileNum = 0, p->palID = 0;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;

  // 氷属性なら画面端まで届く氷の刃, それ以外は短い距離で消える刃
  if (p->work[0]) {
    SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 30));
    ForceEntityPalette(p, 1);
    p->work[2] = 64;
    atk = Zero_CalcSaberBonus(z) + 6;
    INIT_BODY(p, sThrowBladeHitboxDef_Ice, 1, NULL);
    Hitbox_InitWeaponBody(&p->body, sThrowBladeHitboxDef_Ice, atk, ELEMENT_ICE, ATKFLAG_ENCHANTABLE | ATKFLAG_SLASH, -1);
  } else {
    SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 29));
    p->work[2] = 13;
    atk = Zero_CalcSaberBonus(z) + 6;
    INIT_BODY(p, sThrowBladeHitboxDef_Normal, 1, NULL);
    Hitbox_InitWeaponBody(&p->body, sThrowBladeHitboxDef_Normal, atk, ELEMENT_NONE, -1, -1);
  }

  SET_FACING(p, (saber->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    p->pos.x = saber->pos.x + PIXEL(38);
    VELOCITY(p)->x = PIXEL(6);
  } else {
    p->pos.x = saber->pos.x - PIXEL(38);
    VELOCITY(p)->x = -PIXEL(6);
  }
  p->pos.y = saber->pos.y - PIXEL(20);
  HitboxBody_SetOnHit(ThrowBlade_OnHit, &p->body);
  ThrowBlade_Update(p);
}

static void ThrowBlade_Update(ThrowBlade* p) {
  UpdateSpriteAnimation(p);
  if ((p->body).status & BODY_STATUS_BLOCKED) PlaySound(SE_BLOCKED);
  if (--p->work[2] != 0) {
    p->pos.x += VELOCITY(p)->x;
  } else {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    ThrowBlade_Die(p);
  }
}

static void ThrowBlade_Die(ThrowBlade* p) {
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

static void ThrowBlade_OnHit(HitboxBody* body, Coords32* _, Coords32* __) {
  if (body->hitStatus & BODY_STATUS_HIT) IncWeaponUseCount(&gScore, WEAPON_SABER);
}
