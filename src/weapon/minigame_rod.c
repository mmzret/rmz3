#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "weapon.h"

// ゼロのミニゲーム (ZeroMini) で振るリコイルロッド

static void MinigameRod_Init(Weapon* p);
static void MinigameRod_Update(Weapon* p);
static void MinigameRod_Die(Weapon* p);
static const MotionID sMinigameRodMotions[9];
static const HitboxDef* const sMinigameRodHitboxes[9];

const WeaponRoutine gMinigameRodRoutine = {
    [ENTITY_INIT] = (void*)MinigameRod_Init,
    [ENTITY_UPDATE] = (void*)MinigameRod_Update,
    [ENTITY_DIE] = (void*)MinigameRod_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// kind は ZeroMini が決めた攻撃の種類 (sMinigameRodMotions の添字), xflip はゼロの向き
Weapon* CreateWeaponMinigameRod(Entity* z, u8 kind, bool8 xflip) {
  Weapon* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_MINIGAME_ROD);
    p->flags2 &= ~ENTITY_FLAGS2_B6;
    p->renderPrio = 16;
    p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
    p->work[0] = xflip, p->work[1] = kind;
    p->owner = z;
  }
  return p;
}

static void MinigameRod_Init(Weapon* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == FALSE) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }
  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  MinigameRod_Update(p);
}

static void MinigameRod_Swing(Weapon* p);

static void MinigameRod_Update(Weapon* p) {
  static const WeaponFunc sMinigameRodUpdates[1] = {
      MinigameRod_Swing,
  };
  (sMinigameRodUpdates[p->mode[1]])(p);
}

static void MinigameRod_Die(Weapon* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

// 0x0803CF84, ロッドを振り, 決まったコマの間だけ当たり判定を出す
static void MinigameRod_Swing(Weapon* p) {
  switch (p->mode[2]) {
    case 0:
      SetSpriteAnimation(p, sMinigameRodMotions[p->work[1]]);
      EXIT_BODY(p);
      p->work[2] = 0;
      p->mode[2]++;
    case 1:
      p->pos.x = p->owner->pos.x;
      p->pos.y = p->owner->pos.y;
      UpdateSpriteAnimation(p);

      // 振っている途中のコマでだけ当たり判定を出す
      if (p->work[1] <= 5) {
        if ((p->motion.cmdIdx == 1) && (p->work[2] == 0)) {
          p->work[2]++;
          INIT_BODY(p, sMinigameRodHitboxes[p->work[1]], 1, NULL);
        }
      } else if ((p->motion.cmdIdx == 2) && (p->work[2] == 0)) {
        p->work[2]++;
        INIT_BODY(p, sMinigameRodHitboxes[p->work[1]], 1, NULL);
      }

      if (p->work[1] <= 5) {
        if ((p->motion.cmdIdx == 4) && (p->work[2] == 1)) {
          p->work[2]++;
          EXIT_BODY(p);
        }
      } else if ((p->motion.cmdIdx == 5) && (p->work[2] == 1)) {
        p->work[2]++;
        EXIT_BODY(p);
      }

      if (IsSpriteAnimEnd(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
      break;
  }
}

static const HitboxDef sMinigameRodHitboxDefs[15] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD}},
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-26), PIXEL(-13), PIXEL(56), PIXEL(13)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-41), PIXEL(-47), PIXEL(16), PIXEL(16)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD}},
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-29), PIXEL(-37), PIXEL(16), PIXEL(16)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-18), PIXEL(-25), PIXEL(16), PIXEL(16)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD}},
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-7), PIXEL(-14), PIXEL(16), PIXEL(16)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-41), PIXEL(15), PIXEL(16), PIXEL(16)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD}},
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-30), PIXEL(5), PIXEL(16), PIXEL(16)},
           },
    [7] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-19), PIXEL(-7), PIXEL(16), PIXEL(16)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD}},
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-8), PIXEL(-18), PIXEL(16), PIXEL(16)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD, flags : ATKFLAG_ENCHANTABLE}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-37), PIXEL(-14), PIXEL(80), PIXEL(21)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD, flags : ATKFLAG_ENCHANTABLE}},
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-39), PIXEL(-14), PIXEL(19), PIXEL(50)},
           },
    [11] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD, flags : ATKFLAG_ENCHANTABLE}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-11), PIXEL(-52), PIXEL(21), PIXEL(80)},
           },
    [12] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD, flags : ATKFLAG_ENCHANTABLE}},
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-11), PIXEL(-52), PIXEL(42), PIXEL(22)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD, flags : ATKFLAG_ENCHANTABLE}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(4), PIXEL(16), PIXEL(21), PIXEL(70)},
           },
    [14] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_ROD, flags : ATKFLAG_ENCHANTABLE}},
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(3), PIXEL(7), PIXEL(42), PIXEL(22)},
           },
};  // 0x08361780

static const MotionID sMinigameRodMotions[9] = {
    MOTION(CM117_ROD_FORWARD_1000, 0),
    MOTION(CM117_ROD_FORWARD_1000, 1),
    MOTION(CM118_ROD_DIAGONAL_UP, 0),
    MOTION(CM118_ROD_DIAGONAL_UP, 1),
    MOTION(CM119_ROD_DIAGONAL_DOWN, 0),
    MOTION(CM119_ROD_DIAGONAL_DOWN, 1),
    MOTION(CM125_UNK, 0),
    MOTION(CM126_UNK, 0),
    MOTION(CM127_UNK, 1),
};  // 0x083618E8

static const HitboxDef* const sMinigameRodHitboxes[9] = {
    &sMinigameRodHitboxDefs[0],
    &sMinigameRodHitboxDefs[0],
    &sMinigameRodHitboxDefs[1],
    &sMinigameRodHitboxDefs[1],
    &sMinigameRodHitboxDefs[5],
    &sMinigameRodHitboxDefs[5],
    &sMinigameRodHitboxDefs[9],
    &sMinigameRodHitboxDefs[11],
    &sMinigameRodHitboxDefs[13],
};  // 0x083618FC
