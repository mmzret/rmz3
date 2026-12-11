#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "score.h"
#include "weapon.h"

// Saber wave by cyberelf, Cottus
typedef struct SaberWave {
  HITBOX_ENTITY_HDR;
  struct SaberWaveProps {
    Weapon* saber;  // 0xB4, projectile -> saber (if saber, this is null)
    Player* z;      // 0xB8
    u8 props[4];    // 0xBC
    u8 element;     // 0xC0
    u8 atk;         // 0xC1
    u8 flags;       // 0xC2
    bool8 unk;      // 0xC3
    u8 unk_c4[40];  // 0xC4
  } props;          // props (56bytes, offset: 0xB4..)
} SaberWave;
static_assert(sizeof(SaberWave) == sizeof(Weapon));

static const HitboxDef sWeapon5HitboxDefs[16] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(16), PIXEL(0), PIXEL(32), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(16), PIXEL(0), PIXEL(32), PIXEL(8)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(15), PIXEL(0), PIXEL(30), PIXEL(8)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(15), PIXEL(0), PIXEL(30), PIXEL(8)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(14), PIXEL(0), PIXEL(28), PIXEL(12)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(14), PIXEL(0), PIXEL(28), PIXEL(12)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(13), PIXEL(0), PIXEL(26), PIXEL(16)},
           },
    [7] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(13), PIXEL(0), PIXEL(26), PIXEL(16)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(12), PIXEL(0), PIXEL(24), PIXEL(20)},
           },
    [9] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(12), PIXEL(0), PIXEL(24), PIXEL(20)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(11), PIXEL(0), PIXEL(22), PIXEL(24)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(11), PIXEL(0), PIXEL(22), PIXEL(24)},
           },
    [12] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(10), PIXEL(0), PIXEL(20), PIXEL(28)},
           },
    [13] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(10), PIXEL(0), PIXEL(20), PIXEL(28)},
           },
    [14] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(7), PIXEL(0), PIXEL(16), PIXEL(32)},
           },
    [15] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(7), PIXEL(0), PIXEL(16), PIXEL(32)},
           },
};  // 0x08361338

static void SaberWave_Init(SaberWave* p);
static void SaberWave_Update(SaberWave* p);
static void SaberWave_Die(SaberWave* p);
static void SaberWave_OnHit(HitboxBody* body, Coords32* _, Coords32* __);

const WeaponRoutine gSaberWaveRoutine = {
    [ENTITY_INIT] = (void*)SaberWave_Init,
    [ENTITY_UPDATE] = (void*)SaberWave_Update,
    [ENTITY_DIE] = (void*)SaberWave_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateSaberWave(Player* z, Weapon* saber, bool8 isProjectile) {
  SaberWave* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4(z)->mainCopy == WEAPON_SABER) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SABER_WAVE);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SABER_WAVE);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
    }
    (&p->props)->saber = saber;
    (&p->props)->z = z;
    p->work[0] = isProjectile, p->work[1] = 0;
    if (!isProjectile) CreateSaberWave(z, (void*)p, TRUE);
  }
  return (Entity*)p;
}

static void SaberWave_Init(SaberWave* p) {
  Player* z = (&p->props)->z;
  Weapon* saber = (&p->props)->saber;

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Affine(p);
  p->flags2 &= ~CHARA;
  p->tileNum = 0, p->palID = 0;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 28));
  SET_FACING(p, (saber->flags & X_FLIP) != 0);
  SET_YFLIP(p, p->work[0]);

  // 撃ち出した方は当たり判定を持たず, 元の波に付いていくだけ
  if (p->work[0] == FALSE) {
    INIT_BODY(p, sWeapon5HitboxDefs, 1, NULL);
    Hitbox_InitWeaponBody(&p->body, sWeapon5HitboxDefs, (u8)(Zero_CalcSaberBonus(z) + 8), -1, -1, -1);
    if (p->flags & X_FLIP) {
      p->pos.x = saber->pos.x + PIXEL(34);
      VELOCITY(p)->x = PIXEL(4);
      UNK_COORD(p)->x = -0x55;
    } else {
      p->pos.x = saber->pos.x - PIXEL(34);
      VELOCITY(p)->x = -PIXEL(4);
      UNK_COORD(p)->x = 0x55;
    }
    p->pos.y = saber->pos.y - PIXEL(20);
    p->work[2] = 18;
    HitboxBody_SetOnHit(SaberWave_OnHit, &p->body);
  }
  SaberWave_Update(p);
}

// 飛ぶにつれて横に伸びて縦に潰れ, 大きさに合わせて当たり判定を選ぶ, 撃ち出した方は元の波に付いていく
// 残差は拡大率の計算だけ, 原典は (12 - work[2]) << 8 を r7 と r4 の 2 つに持ち, 割り算の結果に + Q8(1) を別の命令で足す
// 伸び stretch を変数に取って sx = stretch / 12 + Q8(1), sy = -stretch / 12 + Q8(1) (162 命令) / Q8(1) + .., Q8(1) - .. (152 命令), sx = sy = .. / sx = ..; sy = sx; の 2 文 (今と同じ) は試済
// Tier A (タイマーの u8 ローカル化, 消える処理の合流), Tier B (sx/sy を s16), Tier C (連鎖代入の向き, 逐次代入) は試済
NON_MATCH static void SaberWave_Update(SaberWave* p) {
#ifdef NONMATCHING_C
  Weapon* saber = (&p->props)->saber;
  Player* z = (&p->props)->z;

  // 元のセイバーが消えたら一緒に消える
  if (saber->mode[0] > ENTITY_UPDATE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  UpdateSpriteAnimation(p);
  if (p->work[0] == FALSE) {
    s32 sx, sy, size;
    u8 atk, timer;

    if ((p->body).status & BODY_STATUS_BLOCKED) PlaySound(SE_BLOCKED);
    timer = --p->work[2];
    if (timer != 0) {
      p->pos.x += VELOCITY(p)->x;

      // 飛ぶにつれて横に伸び, 縦に潰れていく
      if (timer <= 11) {
        VELOCITY(p)->x += UNK_COORD(p)->x;
        sy = sx = (12 - p->work[2]) << 8;
        sx = sy / 12;
        sx += Q8(1);
        sy = -sy / 12;
        sy += Q8(1);
      } else {
        sx = sy = Q8(1);
      }
      p->spr.mag.x = sx;
      p->spr.mag.y = sy;

      // 縦の大きさに合った当たり判定にする
      size = (sy + 16) / 32;
      if (size == 0) return;
      atk = Zero_CalcSaberBonus(z) + 8;
      if (size > 7) size = 7;
      Hitbox_InitWeaponBody(&p->body, &sWeapon5HitboxDefs[size * 2], atk, -1, -1, -1);
      return;
    }
  } else if (saber->mode[0] <= ENTITY_UPDATE) {
    // 撃ち出した方はセイバー側の位置と大きさに合わせる
    p->pos.x = saber->pos.x;
    p->pos.y = saber->pos.y;
    p->spr.mag.x = saber->spr.mag.x;
    p->spr.mag.y = saber->spr.mag.y;
    return;
  }
  SET_WEAPON_ROUTINE(p, ENTITY_DIE);
  SaberWave_Die(p);
#else
  INCFUNC("asm/func/SaberWave_Update.inc");
#endif
}

static void SaberWave_Die(SaberWave* p) {
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

static void SaberWave_OnHit(HitboxBody* body, Coords32* _, Coords32* __) {
  if (body->hitStatus & BODY_STATUS_HIT) IncWeaponUseCount(&gScore, WEAPON_SABER);
}
