#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "weapon.h"

// ファーブニルのミニゲームでファーブニルが撃つ火の玉

static void MinigameFireball_Init(Weapon* w);
static void MinigameFireball_Update(Weapon* w);
static void MinigameFireball_Die(Weapon* w);

const WeaponRoutine gMinigameFireballRoutine = {
    [ENTITY_INIT] = (WeaponFunc)MinigameFireball_Init,
    [ENTITY_UPDATE] = (WeaponFunc)MinigameFireball_Update,
    [ENTITY_DIE] = (WeaponFunc)MinigameFireball_Die,
    [ENTITY_DISAPPEAR] = (WeaponFunc)DeleteWeapon,
    [ENTITY_EXIT] = (WeaponFunc)DeleteEntity,
};

void CreateMinigameFireball(s32 x, s32 y) {
  Weapon* p = AllocEntityFirst(gWeaponHeaderPtr);
  if (p != NULL) {
    INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_MINIGAME_FIREBALL);
    p->flags2 &= ~ENTITY_FLAGS2_B6;
    p->renderPrio = 16;
    p->tileNum = gWeaponTileNum[0];
    p->palID = gWeaponPalIDs[0];
    p->pos.x = x;
    p->pos.y = y;
    p->work[0] = 0;
  }
}

// 0x0803AAEC
static void MinigameFireball_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) { return; }

static const HitboxDef sMinigameFireballHitboxDef;
static const u8 sMinigameFireballInitModes[];

static void MinigameFireball_Init(Weapon* p) {
  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sMinigameFireballInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  INIT_BODY(p, &sMinigameFireballHitboxDef, 1, MinigameFireball_OnHit);
  MinigameFireball_Update(p);
}

static void nop_0803abf4(Weapon* _);
static void MinigameFireball_Fly(Weapon* w);

static void MinigameFireball_Update(Weapon* p) {
  static const WeaponFunc sMinigameFireballUpdates1[1] = {
      nop_0803abf4,
  };
  static const WeaponFunc sMinigameFireballUpdates2[1] = {
      MinigameFireball_Fly,
  };
  if ((p->body).status & BODY_STATUS_HIT) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    MinigameFireball_Die(p);
    return;
  }
  (sMinigameFireballUpdates1[p->mode[1]])(p);
  (sMinigameFireballUpdates2[p->mode[1]])(p);
}

static void MinigameFireball_Die(Weapon* p) {
  EXIT_BODY(p);
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

static void nop_0803abf4(Weapon* _) { return; }

static void MinigameFireball_Fly(Weapon* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Rotatable(p);
      p->flags2 &= ~CHARA;
      p->tileNum = 0, p->palID = 0;
      SetSpriteAnimation(p, MOTION(OM033_FEFNIR_FIREBALL, 0));
      p->angle = 64;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y -= PIXEL(4);
      // 決まった範囲 (x: 9808〜10112, y: 432〜656 ピクセル) から出たら消える
      if (((p->pos.x < PIXEL(9808)) || (p->pos.x > PIXEL(10112))) || ((p->pos.y < PIXEL(432)) || (p->pos.y > PIXEL(656)))) {
        SET_WEAPON_ROUTINE(p, ENTITY_DIE);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sMinigameFireballHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ALLY,
  role : ROLE_PLAYER,
  damage : 1,
  remaining : 0,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(14)},
};

static const u8 sMinigameFireballInitModes[4] = {0, 0, 0, 0};
