#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "quake.h"
#include "score.h"
#include "sound.h"
#include "stagerun.h"
#include "vm.h"
#include "weapon.h"
#include "world.h"

typedef struct RecoilRod {
  HITBOX_ENTITY_HDR;  // 0x00
  // props (56bytes, offset: 0xB4..)
  struct RecoilRodProps {
    Player* z;                  // 0xB4
    u8 element;                 // 0xB8
    u8 atk;                     // 0xB9
    u8 soulLauncherType;        // 0xBA, EXスキル ソウルランチャーで出す弾, 0: 出さない, 1: 炎属性, 2: それ以外, 出したら 0 に戻す
    u8 comboLv;                 // 0xBB
    bool8 canPlayBlockedSound;  // 0xBC, 弾かれた音をまだ鳴らしていない, 1 回鳴らしたら FALSE
    u8 unk_09;                  // 0xBD
    u8 unk_0a;                  // 0xBE
    u8 unk_0b;                  // 0xBF
    u8 unk_0c[8];               // 0xC0
    u8 unk_c8[36];              // 0xC8
  } props;
} RecoilRod;
static_assert(sizeof(RecoilRod) == sizeof(Weapon));

Entity* CreateRodHitBurst(Player* z, u8 n);
Entity* CreateSoulLauncher(Player* z, u8 n, bool8 isFlame);
static void RecoilRod_OnHit(HitboxBody*, Coords32*, Coords32*);
static const u8 sRodElement[4];

Weapon* CreateWeaponRod(Player* z) {
  RecoilRod* p;
  u8 element;

  KillAllWeapons(ZSaber_Delete);
  p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4D(z).mainCopy == WEAPON_ROD) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_RECOIL_ROD);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
      element = sRodElement[(ZERO_B4(z)->status).element];
      SetWeaponElement(0, element);
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_RECOIL_ROD);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
      element = sRodElement[(ZERO_B4(z)->status).element];
      SetWeaponElement(1, element);
    }
    (p->props).z = z;
    p->work[0] = ZERO_B4(z)->rodID, p->work[1] = 0;
  }
  return (void*)p;
}

static const MotionID sRodMotions[22] = {
    MOTION(CM117_ROD_FORWARD_1000, 0),
    MOTION(CM117_ROD_FORWARD_1000, 1),
    MOTION(CM118_ROD_DIAGONAL_UP, 0),
    MOTION(CM118_ROD_DIAGONAL_UP, 1),
    MOTION(CM119_ROD_DIAGONAL_DOWN, 0),
    MOTION(CM119_ROD_DIAGONAL_DOWN, 1),
    MOTION(CM120_ROD_FORWARD, 0),
    MOTION(CM121_ROD_DIAGONAL_UP, 0),
    MOTION(CM122_ROD_DIAGONAL_DOWN, 0),
    MOTION(CM123_UNK, 0),
    MOTION(CM124_UNK, 0),
    MOTION(CM125_UNK, 0),
    MOTION(CM126_UNK, 0),
    MOTION(CM127_UNK, 0),
    MOTION(CM128_UNK, 0),
    MOTION(CM129_UNK, 0),
    MOTION(CM130_UNK, 0),
    MOTION(CM131_UNK, 0),
    MOTION(CM132_UNK, 0),
    MOTION(CM127_UNK, 1),
    MOTION(CM130_UNK, 1),
    MOTION(CM117_ROD_FORWARD_1000, 2),
};  // 0x08360430

static const u8 sRodElement[4] = {0, 1, 2, 3};  // 0x0836045C

// チャージ攻撃 (rodID 11..) ごとに出す RodHitBurst の向き, CreateRodHitBurst の n
static const u8 sRodHitBurstDirs[12] = {0, 1, 2, 0, 1, 2, 3, 0, 2, 2, 0, 0};

static const HitboxDef sRodHitboxDefs[123] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 1}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-24), PIXEL(-14), PIXEL(63), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-24), PIXEL(-14), PIXEL(63), PIXEL(8)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-32), PIXEL(-14), PIXEL(40), PIXEL(8)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-32), PIXEL(-14), PIXEL(40), PIXEL(8)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-28), PIXEL(-14), PIXEL(31), PIXEL(8)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-28), PIXEL(-14), PIXEL(31), PIXEL(8)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-25), PIXEL(-14), PIXEL(20), PIXEL(8)},
           },
    [7] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-25), PIXEL(-14), PIXEL(20), PIXEL(8)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 9,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-8), PIXEL(-15), PIXEL(8), PIXEL(8)},
           },
    [9] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 8,
           range : {PIXEL(-8), PIXEL(-15), PIXEL(8), PIXEL(8)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 7,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-40), PIXEL(-47), PIXEL(8), PIXEL(8)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 6,
           range : {PIXEL(-40), PIXEL(-47), PIXEL(8), PIXEL(8)},
           },
    [12] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 5,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-32), PIXEL(-39), PIXEL(8), PIXEL(8)},
           },
    [13] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 4,
           range : {PIXEL(-32), PIXEL(-39), PIXEL(8), PIXEL(8)},
           },
    [14] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-16), PIXEL(-23), PIXEL(8), PIXEL(8)},
           },
    [15] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(-16), PIXEL(-23), PIXEL(8), PIXEL(8)},
           },
    [16] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-24), PIXEL(-31), PIXEL(8), PIXEL(8)},
           },
    [17] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-24), PIXEL(-31), PIXEL(8), PIXEL(8)},
           },
    [18] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 9,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-8), PIXEL(-15), PIXEL(8), PIXEL(8)},
           },
    [19] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 8,
           range : {PIXEL(-8), PIXEL(-15), PIXEL(8), PIXEL(8)},
           },
    [20] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 7,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-40), PIXEL(16), PIXEL(8), PIXEL(8)},
           },
    [21] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 6,
           range : {PIXEL(-40), PIXEL(16), PIXEL(8), PIXEL(8)},
           },
    [22] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 1}},
           remaining : 5,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-32), PIXEL(8), PIXEL(8), PIXEL(8)},
           },
    [23] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 4,
           range : {PIXEL(-32), PIXEL(8), PIXEL(8), PIXEL(8)},
           },
    [24] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-16), PIXEL(-8), PIXEL(8), PIXEL(8)},
           },
    [25] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(-16), PIXEL(-8), PIXEL(8), PIXEL(8)},
           },
    [26] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-24), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [27] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-24), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [28] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-22), PIXEL(-17), PIXEL(64), PIXEL(8)},
           },
    [29] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-22), PIXEL(-17), PIXEL(64), PIXEL(8)},
           },
    [30] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-32), PIXEL(-17), PIXEL(40), PIXEL(8)},
           },
    [31] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-32), PIXEL(-17), PIXEL(40), PIXEL(8)},
           },
    [32] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-26), PIXEL(-17), PIXEL(31), PIXEL(8)},
           },
    [33] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-26), PIXEL(-17), PIXEL(31), PIXEL(8)},
           },
    [34] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-23), PIXEL(-16), PIXEL(20), PIXEL(8)},
           },
    [35] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-23), PIXEL(-16), PIXEL(20), PIXEL(8)},
           },
    [36] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 9,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-8), PIXEL(-19), PIXEL(8), PIXEL(8)},
           },
    [37] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 8,
           range : {PIXEL(-8), PIXEL(-19), PIXEL(8), PIXEL(8)},
           },
    [38] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 7,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-40), PIXEL(-51), PIXEL(8), PIXEL(8)},
           },
    [39] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 6,
           range : {PIXEL(-40), PIXEL(-51), PIXEL(8), PIXEL(8)},
           },
    [40] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 5,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-32), PIXEL(-43), PIXEL(8), PIXEL(8)},
           },
    [41] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 4,
           range : {PIXEL(-32), PIXEL(-43), PIXEL(8), PIXEL(8)},
           },
    [42] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-16), PIXEL(-27), PIXEL(8), PIXEL(8)},
           },
    [43] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(-16), PIXEL(-27), PIXEL(8), PIXEL(8)},
           },
    [44] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-24), PIXEL(-35), PIXEL(8), PIXEL(8)},
           },
    [45] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-24), PIXEL(-35), PIXEL(8), PIXEL(8)},
           },
    [46] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 9,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-8), PIXEL(-17), PIXEL(8), PIXEL(8)},
           },
    [47] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 8,
           range : {PIXEL(-8), PIXEL(-17), PIXEL(8), PIXEL(8)},
           },
    [48] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 7,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-40), PIXEL(14), PIXEL(8), PIXEL(8)},
           },
    [49] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 6,
           range : {PIXEL(-40), PIXEL(14), PIXEL(8), PIXEL(8)},
           },
    [50] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 5,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-32), PIXEL(6), PIXEL(8), PIXEL(8)},
           },
    [51] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 4,
           range : {PIXEL(-32), PIXEL(6), PIXEL(8), PIXEL(8)},
           },
    [52] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-16), PIXEL(-10), PIXEL(8), PIXEL(8)},
           },
    [53] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(-16), PIXEL(-10), PIXEL(8), PIXEL(8)},
           },
    [54] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-24), PIXEL(-2), PIXEL(8), PIXEL(8)},
           },
    [55] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-24), PIXEL(-2), PIXEL(8), PIXEL(8)},
           },
    [56] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(27), PIXEL(-11), PIXEL(54), PIXEL(8)},
           },
    [57] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(27), PIXEL(-11), PIXEL(54), PIXEL(8)},
           },
    [58] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(24), PIXEL(-14), PIXEL(63), PIXEL(8)},
           },
    [59] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(24), PIXEL(-14), PIXEL(63), PIXEL(8)},
           },
    [60] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(27), PIXEL(-11), PIXEL(31), PIXEL(8)},
           },
    [61] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(27), PIXEL(-11), PIXEL(31), PIXEL(8)},
           },
    [62] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(23), PIXEL(-11), PIXEL(20), PIXEL(8)},
           },
    [63] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(23), PIXEL(-11), PIXEL(20), PIXEL(8)},
           },
    [64] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-22), PIXEL(-11), PIXEL(63), PIXEL(8)},
           },
    [65] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-22), PIXEL(-11), PIXEL(63), PIXEL(8)},
           },
    [66] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-30), PIXEL(-11), PIXEL(40), PIXEL(8)},
           },
    [67] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-30), PIXEL(-11), PIXEL(40), PIXEL(8)},
           },
    [68] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-26), PIXEL(-11), PIXEL(31), PIXEL(8)},
           },
    [69] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-26), PIXEL(-11), PIXEL(31), PIXEL(8)},
           },
    [70] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           attr : {atk : {type : ATK_ROD, comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-23), PIXEL(-11), PIXEL(20), PIXEL(8)},
           },
    [71] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-23), PIXEL(-11), PIXEL(20), PIXEL(8)},
           },
    [72] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-23), PIXEL(-14), PIXEL(34), PIXEL(9)},
           },
    [73] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-23), PIXEL(-14), PIXEL(34), PIXEL(9)},
           },
    [74] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-39), PIXEL(-15), PIXEL(20), PIXEL(44)},
           },
    [75] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(-39), PIXEL(-15), PIXEL(20), PIXEL(44)},
           },
    [76] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-44), PIXEL(-14), PIXEL(56), PIXEL(13)},
           },
    [77] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-44), PIXEL(-14), PIXEL(56), PIXEL(13)},
           },
    [78] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-10), PIXEL(-37), PIXEL(9), PIXEL(34)},
           },
    [79] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-10), PIXEL(-37), PIXEL(9), PIXEL(34)},
           },
    [80] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-10), PIXEL(-51), PIXEL(44), PIXEL(20)},
           },
    [81] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(-10), PIXEL(-51), PIXEL(44), PIXEL(20)},
           },
    [82] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-10), PIXEL(-57), PIXEL(13), PIXEL(56)},
           },
    [83] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-10), PIXEL(-57), PIXEL(13), PIXEL(56)},
           },
    [84] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(4), PIXEL(-10), PIXEL(8), PIXEL(39)},
           },
    [85] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(4), PIXEL(-10), PIXEL(8), PIXEL(39)},
           },
    [86] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(3), PIXEL(7), PIXEL(34), PIXEL(14)},
           },
    [87] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(3), PIXEL(7), PIXEL(34), PIXEL(14)},
           },
    [88] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(4), PIXEL(13), PIXEL(14), PIXEL(53)},
           },
    [89] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(4), PIXEL(13), PIXEL(14), PIXEL(53)},
           },
    [90] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-22), PIXEL(-17), PIXEL(34), PIXEL(9)},
           },
    [91] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-22), PIXEL(-17), PIXEL(34), PIXEL(9)},
           },
    [92] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-38), PIXEL(-18), PIXEL(20), PIXEL(44)},
           },
    [93] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(-38), PIXEL(-18), PIXEL(20), PIXEL(44)},
           },
    [94] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-43), PIXEL(-17), PIXEL(56), PIXEL(13)},
           },
    [95] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-43), PIXEL(-17), PIXEL(56), PIXEL(13)},
           },
    [96] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-9), PIXEL(-37), PIXEL(9), PIXEL(34)},
           },
    [97] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-9), PIXEL(-37), PIXEL(9), PIXEL(34)},
           },
    [98] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-9), PIXEL(-51), PIXEL(44), PIXEL(20)},
           },
    [99] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(-9), PIXEL(-51), PIXEL(44), PIXEL(20)},
           },
    [100] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-9), PIXEL(-57), PIXEL(13), PIXEL(56)},
           },
    [101] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-9), PIXEL(-57), PIXEL(13), PIXEL(56)},
           },
    [102] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(4), PIXEL(-12), PIXEL(8), PIXEL(39)},
           },
    [103] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(4), PIXEL(-12), PIXEL(8), PIXEL(39)},
           },
    [104] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_RECOIL), comboLv : 0x01}},
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(3), PIXEL(5), PIXEL(34), PIXEL(14)},
           },
    [105] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(3), PIXEL(5), PIXEL(34), PIXEL(14)},
           },
    [106] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_RECOIL | ATKFLAG_ENCHANTABLE), comboLv : 1}},
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(4), PIXEL(11), PIXEL(14), PIXEL(53)},
           },
    [107] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(4), PIXEL(11), PIXEL(14), PIXEL(53)},
           },
    [108] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_RECOIL | ATKFLAG_ENCHANTABLE), comboLv : 1}},
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(17), PIXEL(-13), PIXEL(33), PIXEL(10)},
           },
    [109] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(17), PIXEL(-13), PIXEL(33), PIXEL(10)},
           },
    [110] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_RECOIL | ATKFLAG_ENCHANTABLE), comboLv : 1}},
           remaining : 3,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(32), PIXEL(-14), PIXEL(20), PIXEL(44)},
           },
    [111] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(32), PIXEL(-14), PIXEL(20), PIXEL(44)},
           },
    [112] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_RECOIL | ATKFLAG_ENCHANTABLE), comboLv : 1}},
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(38), PIXEL(-13), PIXEL(56), PIXEL(13)},
           },
    [113] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(38), PIXEL(-13), PIXEL(56), PIXEL(13)},
           },
    [114] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_RECOIL | ATKFLAG_ENCHANTABLE), comboLv : 1}},
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-14), PIXEL(-11), PIXEL(34), PIXEL(9)},
           },
    [115] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-14), PIXEL(-11), PIXEL(34), PIXEL(9)},
           },
    [116] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_RECOIL | ATKFLAG_ENCHANTABLE), comboLv : 1}},
           remaining : 3,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-30), PIXEL(-12), PIXEL(20), PIXEL(44)},
           },
    [117] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 2,
           range : {PIXEL(-30), PIXEL(-12), PIXEL(20), PIXEL(44)},
           },
    [118] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, flags : (ATKFLAG_RECOIL | ATKFLAG_ENCHANTABLE), comboLv : 1}},
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-35), PIXEL(-11), PIXEL(56), PIXEL(13)},
           },
    [119] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-35), PIXEL(-11), PIXEL(56), PIXEL(13)},
           },
    [120] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 12,
           attr : {atk : {type : ATK_ROD, comboLv : 0x04}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_ROD, ELEMENT_NONE)},
           range : {PIXEL(-34), PIXEL(-19), PIXEL(70), PIXEL(33)},
           },
    [121] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(-34), PIXEL(-19), PIXEL(70), PIXEL(33)},
           },
    [122] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {atk : {type : ATK_SABER}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
};  // 0x0836046C

const HitboxDef* const PTR_ARRAY_08360ff4[6] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[0],
    &sRodHitboxDefs[2],
    &sRodHitboxDefs[4],
    &sRodHitboxDefs[6],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_0836100c[6] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[8],
    &sRodHitboxDefs[10],
    &sRodHitboxDefs[12],
    &sRodHitboxDefs[14],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_08361024[6] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[18],
    &sRodHitboxDefs[20],
    &sRodHitboxDefs[22],
    &sRodHitboxDefs[24],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_0836103c[6] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[28],
    &sRodHitboxDefs[30],
    &sRodHitboxDefs[32],
    &sRodHitboxDefs[34],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_08361054[6] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[36],
    &sRodHitboxDefs[38],
    &sRodHitboxDefs[40],
    &sRodHitboxDefs[42],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_0836106c[6] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[46],
    &sRodHitboxDefs[48],
    &sRodHitboxDefs[50],
    &sRodHitboxDefs[52],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_08361084[6] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[56],
    &sRodHitboxDefs[58],
    &sRodHitboxDefs[60],
    &sRodHitboxDefs[62],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_0836109c[6] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[64],
    &sRodHitboxDefs[66],
    &sRodHitboxDefs[68],
    &sRodHitboxDefs[70],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_083610b4[9] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[72],
    &sRodHitboxDefs[76],
    &sRodHitboxDefs[74],
    &sRodHitboxDefs[74],
    &sRodHitboxDefs[72],
    &sRodHitboxDefs[72],
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_083610d8[9] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[78],
    &sRodHitboxDefs[82],
    &sRodHitboxDefs[80],
    &sRodHitboxDefs[80],
    &sRodHitboxDefs[78],
    &sRodHitboxDefs[78],
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_083610fc[9] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[84],
    &sRodHitboxDefs[88],
    &sRodHitboxDefs[86],
    &sRodHitboxDefs[86],
    &sRodHitboxDefs[84],
    &sRodHitboxDefs[84],
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_08361120[9] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[90],
    &sRodHitboxDefs[94],
    &sRodHitboxDefs[92],
    &sRodHitboxDefs[92],
    &sRodHitboxDefs[90],
    &sRodHitboxDefs[90],
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_08361144[9] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[96],
    &sRodHitboxDefs[100],
    &sRodHitboxDefs[98],
    &sRodHitboxDefs[98],
    &sRodHitboxDefs[96],
    &sRodHitboxDefs[96],
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_08361168[9] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[102],
    &sRodHitboxDefs[106],
    &sRodHitboxDefs[104],
    &sRodHitboxDefs[104],
    &sRodHitboxDefs[102],
    &sRodHitboxDefs[102],
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_0836118c[9] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[108],
    &sRodHitboxDefs[112],
    &sRodHitboxDefs[110],
    &sRodHitboxDefs[110],
    &sRodHitboxDefs[108],
    &sRodHitboxDefs[108],
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_083611b0[9] = {
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[114],
    &sRodHitboxDefs[118],
    &sRodHitboxDefs[116],
    &sRodHitboxDefs[116],
    &sRodHitboxDefs[114],
    &sRodHitboxDefs[114],
    &sRodHitboxDefs[122],
    &sRodHitboxDefs[122],
};

const HitboxDef* const PTR_ARRAY_083611d4[8] = {
    &sRodHitboxDefs[120],
    &sRodHitboxDefs[120],
    &sRodHitboxDefs[120],
    &sRodHitboxDefs[120],
    &sRodHitboxDefs[120],
    &sRodHitboxDefs[120],
    &sRodHitboxDefs[120],
    &sRodHitboxDefs[120],
};

// clang-format off
const HitboxDef *const *const gRodHitboxes[22] = {
    PTR_ARRAY_08360ff4,
    PTR_ARRAY_08360ff4,
    PTR_ARRAY_0836100c,
    PTR_ARRAY_0836100c,
    PTR_ARRAY_08361024,
    PTR_ARRAY_08361024,
    PTR_ARRAY_0836103c,
    PTR_ARRAY_08361054,
    PTR_ARRAY_0836106c,
    PTR_ARRAY_08361084,
    PTR_ARRAY_0836109c,
    PTR_ARRAY_083610b4,
    PTR_ARRAY_083610d8,
    PTR_ARRAY_083610fc,
    PTR_ARRAY_08361120,
    PTR_ARRAY_08361144,
    PTR_ARRAY_08361168,
    PTR_ARRAY_0836118c,
    PTR_ARRAY_083611b0,
    PTR_ARRAY_083610fc,
    PTR_ARRAY_08361168,
    PTR_ARRAY_083611d4,
}; // 0x083611F4
// clang-format on

static void RecoilRod_Init(RecoilRod* p);
static void RecoilRod_Update(RecoilRod* p);
static void RecoilRod_Die(RecoilRod* p);

const WeaponRoutine gRodRoutine = {
    [ENTITY_INIT] = (void*)RecoilRod_Init,
    [ENTITY_UPDATE] = (void*)RecoilRod_Update,
    [ENTITY_DIE] = (void*)RecoilRod_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static const u8 sRodThousandComboLvs[12] = {1, 2, 2, 3, 3, 4, 4, 4, 4, 0, 0, 0};  // 0x08361260

static void RecoilRod_Init(RecoilRod* p) {
  const HitboxDef* collisions;
  Player* z = (&p->props)->z;

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, sRodMotions[p->work[0]]);

  collisions = gRodHitboxes[p->work[0]][0];
  INIT_BODY(p, collisions, 1, NULL);

  if (p->work[0] == ROD_ID_THOUSAND_SLASH) {
    PlaySound(SE_THOUSAND);
  } else if (p->work[0] < ROD_ID_IDLE_CHARGE_HORIZONTAL) {
    PlaySound(SE_RECOIL_ROD);
  } else {
    PlaySound(SE_CHARGE_RECOIL);
  }

  (&p->props)->comboLv = 1;
  if (gRodHitboxes[p->work[0]][1]->attr.atk.flags & ATKFLAG_ENCHANTABLE) {
    (&p->props)->element = sRodElement[(ZERO_B4(z)->status).element];
    (&p->props)->atk = 8;
  } else {
    (&p->props)->element = sRodElement[0];
    (&p->props)->atk = 8;
    if (sRodMotions[p->work[0]] & 1) (&p->props)->comboLv = 2;
  }
  if (p->work[0] == ROD_ID_THOUSAND_SLASH) (&p->props)->atk = 6;
  (&p->props)->atk += Zero_CalcRodBonus(z);

  if ((&p->props)->comboLv != 0) {
    Hitbox_InitWeaponBody(&p->body, collisions, (&p->props)->atk, (&p->props)->element, -1, (&p->props)->comboLv);
  } else {
    Hitbox_InitWeaponBody(&p->body, collisions, (&p->props)->atk, (&p->props)->element, -1, -1);
  }
  (&p->props)->soulLauncherType = 0;
  if (((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_ID_SOUL)) && (p->work[0] == ROD_ID_IDLE_CHARGE_UP || p->work[0] == ROD_ID_AIR_CHARGE_UP)) {
    if ((ZERO_B4(z)->status).element == ELEMENT_FLAME) {
      (&p->props)->soulLauncherType = 1;
    } else {
      (&p->props)->soulLauncherType = 2;
    }
  }
  (&p->props)->canPlayBlockedSound = TRUE;
  HitboxBody_SetOnHit(RecoilRod_OnHit, &p->body);
  RecoilRod_Update(p);
}

// ゼロに追従させ, 当たり判定の更新, ソウルランチャーの発射, 下向きチャージで地面を突いたかの判定を行う
static void RecoilRod_Update(RecoilRod* p) {
  Player* z = (&p->props)->z;

  if (ZERO_B4(z)->rodID == ROD_ID_NONE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if ((&p->props)->canPlayBlockedSound && ((p->body).status & BODY_STATUS_BLOCKED)) {
    PlaySound(SE_BLOCKED);
    (&p->props)->canPlayBlockedSound = FALSE;
  }

  if ((&p->props)->soulLauncherType && (p->motion.cmdIdx > 1)) {
    if (((ZERO_B4(z)->status).weapons[0] == WEAPON_ROD || (ZERO_B4(z)->status).weapons[1] == WEAPON_ROD) && ((&p->props)->element == (ZERO_B4(z)->status).element)) {
      if ((&p->props)->soulLauncherType == 1) {
        CreateSoulLauncher(z, 0, 1);
        CreateSoulLauncher(z, 1, 1);
        CreateSoulLauncher(z, 2, 1);
        CreateSoulLauncher(z, 3, 1);
      } else {
        CreateSoulLauncher(z, 0, 0);
        CreateSoulLauncher(z, 1, 0);
        CreateSoulLauncher(z, 2, 0);
        CreateSoulLauncher(z, 3, 0);
      }
    }
    (&p->props)->soulLauncherType = 0;
  }

  if ((p->work[0] == ROD_ID_IDLE_CHARGE_DOWN) && (p->motion.cmdIdx == 2)) {
    if (p->flags & X_FLIP) {
      if (Collision_GetAttrAt(p->pos.x + PIXEL(2), p->pos.y + PIXEL(8)) || Collision_GetAttrAt(p->pos.x - PIXEL(9), p->pos.y + PIXEL(8))) {
        p->work[0] = ROD_ID_RECOIL_JUMP;
        ZERO_B4(z)->recoilJumpState = RECOIL_JUMP_HIT;
      }
    } else {
      if (Collision_GetAttrAt(p->pos.x - PIXEL(2), p->pos.y + PIXEL(8)) || Collision_GetAttrAt(p->pos.x + PIXEL(9), p->pos.y + PIXEL(8))) {
        p->work[0] = ROD_ID_RECOIL_JUMP;
        ZERO_B4(z)->recoilJumpState = RECOIL_JUMP_HIT;
      }
    }
  }

  p->pos.x = z->pos.x;
  p->pos.y = z->pos.y;
  if (p->work[0] != ZERO_B4(z)->rodID) {
    p->work[0] = ZERO_B4(z)->rodID;
    GotoSpriteAnimation(p, sRodMotions[p->work[0]], p->motion.cmdIdx, p->motion.duration);
  }

  SET_FACING(p, (z->flags & X_FLIP) != 0);

  UpdateSpriteAnimation(p);
  if (p->work[0] == ROD_ID_THOUSAND_SLASH) {
    Hitbox_InitWeaponBody(&p->body, gRodHitboxes[p->work[0]][p->motion.cmdIdx], (&p->props)->atk, (&p->props)->element, -1, sRodThousandComboLvs[p->motion.cmdIdx]);
  } else if ((&p->props)->comboLv != 0) {
    Hitbox_InitWeaponBody(&p->body, gRodHitboxes[p->work[0]][p->motion.cmdIdx], (&p->props)->atk, (&p->props)->element, -1, (&p->props)->comboLv);
  } else {
    Hitbox_InitWeaponBody(&p->body, gRodHitboxes[p->work[0]][p->motion.cmdIdx], (&p->props)->atk, (&p->props)->element, -1, -1);
  }

  if (IsSpriteAnimEnd(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
}

static void RecoilRod_Die(RecoilRod* p) {
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

// 0x08039960
static void RecoilRod_OnHit(HitboxBody* body, Coords32* _, Coords32* __) {
  RecoilRod* p = (RecoilRod*)body->owner;
  HitboxEntity* q = (HitboxEntity*)body->opponent->owner;
  Player* z = (p->props).z;
  if (body->hitStatus & BODY_STATUS_HIT) {
    IncWeaponUseCount(&gScore, WEAPON_ROD);

    if (body->hitStatus & BODY_STATUS_HIT) {
      if ((p->work[0] >= ROD_ID_IDLE_CHARGE_HORIZONTAL) && (p->work[0] < ROD_ID_THOUSAND_SLASH)) {
        p = (RecoilRod*)body->owner;
        CreateRodHitBurst((p->props).z, sRodHitBurstDirs[p->work[0] - ROD_ID_IDLE_CHARGE_HORIZONTAL]);
      }
      if ((p->work[0] == ROD_ID_IDLE_CHARGE_DOWN) && (p->pos.y < q->pos.y)) {
        p->work[0] = ROD_ID_RECOIL_JUMP;
        ZERO_B4(z)->recoilJumpState = RECOIL_JUMP_HIT;
      }
      if ((p->work[0] == ROD_ID_AIR_CHARGE_DOWN) && (p->pos.y < q->pos.y)) {
        p->work[0] = ROD_ID_AIR_RECOIL_JUMP;
        ZERO_B4(z)->recoilJumpState = RECOIL_JUMP_HIT;
      }
    }
  }
}
