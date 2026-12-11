#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "player/zero.h"
#include "score.h"
#include "sound.h"
#include "weapon.h"
#include "world.h"

typedef struct {
  HITBOX_ENTITY_HDR;               // 0x00
  struct WeaponCommonProps props;  // 0xB4
} ShieldFly;
static_assert(sizeof(ShieldFly) == sizeof(Weapon));

typedef void (*ShieldFlyFunc)(ShieldFly*);

static const u8 sShieldFlyElements[4];
static const MotionID sShieldFlyMotions[3][4];
static const ShieldFlyFunc sShieldFlyUpdates[5];

bool32 shield_0803a5fc(ShieldFly* p);
s32 ShieldFly_CalcAngle(s32 x, s32 y);
s32 ShieldFly_ApproachAngle(s32 target, s32 angle, u32 speed);
static void ShieldFly_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static void ShieldFly_Init(ShieldFly* p);
static void ShieldFly_Update(ShieldFly* p);
static void ShieldFly_Die(ShieldFly* p);

// 0x080399FC
void ShieldFly_Delete(HitboxEntity* p) {
  if (p->id == WEAPON_MOVE_SHIELD_FLY) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

void ShieldFly_MenuExit(ShieldFly* p) {
  struct WeaponCommonProps* s = &p->props;
  Player* z = s->z;
  // エルフが動いているとき (elfMotion), 属性を変えたときか, シールドを持ち替えたときは消える
  if (ZERO_B4(z)->elfMotion != 0) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (((ZERO_B4(z)->status).element != s->props[1][1]) || (ZERO_B4(z)->unequippedWeapons & (1 << WEAPON_SHIELD))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// kind は投げ方 (0: 普通に投げる, 1: クロールシールド, 2: サーキュラシールド)
Entity* CreateWeaponShieldFly(Player* z, u8 kind) {
  ShieldFly* p;

  KillAllWeapons(ZSaber_Delete);
  p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    u8 element;

    if (ZERO_B4D(z).mainCopy == WEAPON_SHIELD) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SHIELD_FLY);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
      element = sShieldFlyElements[(ZERO_B4(z)->status).element];
      SetWeaponElement(0, element);

    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SHIELD_FLY);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
      element = sShieldFlyElements[(ZERO_B4(z)->status).element];
      SetWeaponElement(1, element);
    }

    (p->props).z = z;
    p->work[0] = ZERO_B4(z)->shieldThrowID, p->work[1] = kind;
    (&p->props)->props[1][1] = (ZERO_B4(z)->status).element;
  }
  return (void*)p;
}

static void ShieldFly_Init(ShieldFly* p) {
  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, sShieldFlyMotions[p->work[1]][p->work[0]]);
  PlaySound(SE_CHARGE_SHIELD_VOICE);
  (&p->props)->props[1][2] = 1;
  ShieldFly_Update(p);
}

static void ShieldFly_Update(ShieldFly* p) {
  struct WeaponCommonProps* b4 = &p->props;
  Player* z = (p->props).z;
  if (ZERO_B4(z)->elfMotion != 0) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if (((z->body).status & BODY_STATUS_DEAD) || ((z->body).hp == 0)) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if ((b4->props[1][2] != 0) && ((p->body).status & BODY_STATUS_BLOCKED)) {
    PlaySound(SE_BLOCKED);
    b4->props[1][2] = 0;
  }

  if (ZERO_B4(z)->status.weapons[0] == WEAPON_SHIELD) {
    ZERO_B4(z)->mainAttacking = TRUE;
  } else {
    ZERO_B4(z)->subAttacking = TRUE;
  }
  (sShieldFlyUpdates[p->mode[1]])(p);
  UpdateSpriteAnimation(p);

  if ((p->mode[1] == 2) && shield_0803a5fc(p)) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
  }
}

static void ShieldFly_Die(ShieldFly* p) {
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

static void ShieldFly_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_HIT) IncWeaponUseCount(&gScore, WEAPON_SHIELD);
}

static const MotionID sShieldFlyMotions[3][4] = {
    {
     MOTION(CM109_UNK, 0),
     MOTION(CM112_UNK, 0),
     MOTION(CM114_UNK, 0),
     MOTION(CM116_UNK, 0),
     },
    {
     MOTION(CM109_UNK,                3),
     MOTION(CM112_UNK, 1),
     MOTION(CM114_UNK, 1),
     MOTION(CM116_UNK, 1),
     },
    {
     MOTION(CM109_UNK, 3),
     MOTION(CM112_UNK,                1),
     MOTION(CM114_UNK, 1),
     MOTION(CM116_UNK, 1),
     },
};  // 0x0836126C

static const u8 sShieldFlyElements[4] = {0, 1, 2, 3};  // 0x08361284

// 普通に投げたシールドが前へ飛ぶフレーム数 (使うのは [2] だけ)
const u8 sShieldFlyThrowFrames[4] = {5, 8, 11, 0};  // 0x08361288

// 普通に投げたときの出す位置 (ゼロからの x, y), 添字は投げたときの構え (shieldThrowID)
const s8_8 sShieldFlyThrowOffsets[4][2] = {
    {PIXEL(28), -PIXEL(19)},
    {PIXEL(26), -PIXEL(21)},
    {PIXEL(24), -PIXEL(20)},
    {PIXEL(26), -PIXEL(16)}
};  // 0x0836128C

// クロールシールドとサーキュラシールドで出す位置 (x を使う), 添字は投げたときの構え
static const s8_8 sShieldFlyRollOffsets[4][2] = {
    {PIXEL(28), -PIXEL(18)},
    {PIXEL(28), -PIXEL(21)},
    {PIXEL(22), -PIXEL(20)},
    {PIXEL(27), -PIXEL(15)}
};  // 0x0836129C

const HitboxDef sShieldFlyThrowHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SHIELD_BOOMERANG, flags : (ATKFLAG_SLASH | ATKFLAG_ENCHANTABLE), comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SHIELD_BOOMERANG, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(38), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0xFF,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(38), PIXEL(16)},
     },
};

const HitboxDef sShieldFlyRollHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SHIELD_BOOMERANG, flags : (ATKFLAG_SLASH | ATKFLAG_ENCHANTABLE), comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SHIELD_BOOMERANG, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(34), PIXEL(34)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0xFF,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(34), PIXEL(34)},
     },
};

void ShieldFly_Mode0(ShieldFly* p);
void ShieldFly_Mode1(ShieldFly* p);
void ShieldFly_Mode2(ShieldFly* p);
void ShieldFly_Mode3(ShieldFly* p);
void ShieldFly_Mode4(ShieldFly* p);

static const ShieldFlyFunc sShieldFlyUpdates[5] = {
    ShieldFly_Mode0,
    ShieldFly_Mode1,
    ShieldFly_Mode2,
    ShieldFly_Mode3,
    ShieldFly_Mode4,
};

const WeaponRoutine gShieldFlyRoutine = {
    [ENTITY_INIT] = (void*)ShieldFly_Init,
    [ENTITY_UPDATE] = (void*)ShieldFly_Update,
    [ENTITY_DIE] = (void*)ShieldFly_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 投げ終わったあと, 投げ方 (work[1]) ごとに進む mode[1]
static const u8 sShieldFlyKindModes[4] = {1, 3, 4, 0};  // 0x08361334

// 投げる動作の間はゼロの位置に付いていき, 終わったら投げ方ごとの動きに移る
void ShieldFly_Mode0(ShieldFly* p) {
  Player* z = (p->props).z;

  if (ZERO_B4(z)->shieldThrowID == SHIELD_THROW_NONE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if (p->work[0] != ZERO_B4(z)->shieldThrowID) {
    p->work[0] = ZERO_B4(z)->shieldThrowID;
    GotoSpriteAnimation(p, sShieldFlyMotions[p->work[1]][p->work[0]], p->motion.cmdIdx, p->motion.duration);
  }
  p->pos.x = z->pos.x;
  p->pos.y = z->pos.y;
  SET_FACING(p, (z->flags & X_FLIP) != 0);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = sShieldFlyKindModes[p->work[1]];
    p->mode[2] = 0;
  }
}

// 普通に投げたシールドが前へ飛ぶ, 決まったフレーム数で手元に戻る (Mode2) へ移る
void ShieldFly_Mode1(ShieldFly* p) {
  Coords32 prev;
  s32 dx;
  Player* z = (p->props).z;

  if (p->mode[2] == 0) {
    INIT_BODY(p, sShieldFlyThrowHitboxDefs, 1, NULL);
    Hitbox_InitWeaponBody(&p->body, sShieldFlyThrowHitboxDefs, (u8)(Zero_CalcShieldBonus(z) + 12), sShieldFlyElements[((&p->props)->props)[1][1]], -1, -1);
    HitboxBody_SetOnHit(ShieldFly_OnHit, &p->body);
    SetSpriteAnimation(p, MOTION(CM109_UNK, 1));
    if (p->work[0] == SHIELD_THROW_WALL) {
      SET_FACING(p, (p->flags & X_FLIP) == 0);
    }
    if (p->flags & X_FLIP) {
      p->pos.x += sShieldFlyThrowOffsets[p->work[0]][0];
      ((&p->props)->props)[1][0] = 0;
    } else {
      p->pos.x -= sShieldFlyThrowOffsets[p->work[0]][0];
      ((&p->props)->props)[1][0] = 0x80;
    }
    p->pos.y += sShieldFlyThrowOffsets[p->work[0]][1];
    p->work[2] = sShieldFlyThrowFrames[2];
    p->mode[2]++;
  }

  // 前へ飛ばし, 壁に当たったら押し出して向きを反転する
  prev = p->pos;
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(6);
    dx = Collision_PushOutLeft(p->pos.x, p->pos.y);
    if (dx != 0) {
      p->pos.x += dx;
      ((&p->props)->props)[1][0] = 0x80;
    }
  } else {
    p->pos.x -= PIXEL(6);
    dx = Collision_PushOutRight(p->pos.x, p->pos.y);
    if (dx != 0) {
      p->pos.x += dx;
      ((&p->props)->props)[1][0] = 0;
    }
  }

  // ガード判定に当たったら, 元の位置に戻って引き返す
  if ((p->body).status & BODY_STATUS_HIT_GUARD) {
    p->pos = prev;
    ((&p->props)->props)[1][0] += 0x80;
    p->work[2] = 1;
  }
  if (--p->work[2] == 0) {
    p->mode[1]++;
    p->mode[2] = 0;
  }
}

// 投げたシールドがゼロの手元へ向きを変えながら戻ってくる
// 残差は 2 つ, &z->bodyShape を分岐の両方で計算して合流後も使うところ (PRE で共有, §10 の定数プール番号の影響ではないことは前の関数をすべて C にし, 手前の定数の数を 1〜12 個変えても変わらないことで確認済), 速度の 0x360 * sin を原典は muls で掛ける (定数を変数に置くと muls は残るが定数を置く位置がずれる)
// Tier A (tx/ty の更新, 範囲の型), Tier B (target を u32, angle を s32), Tier C (掛け算の左右) は試済
NON_MATCH void ShieldFly_Mode2(ShieldFly* p) {
#ifdef NONMATCHING_C
  s32 tx, ty, speed, angle;
  u32 target;
  Player* z = (p->props).z;
  s32 x = p->pos.x;
  s32 y = p->pos.y;

  // ゼロの手元に向かう角度
  if (z->flags & X_FLIP) {
    tx = z->pos.x - gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].x;
  } else {
    tx = z->pos.x + gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].x;
  }
  ty = z->pos.y + gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].y;
  tx -= x;
  ty -= y;
  target = ShieldFly_CalcAngle(tx, ty);

  // 戻り始めは大きく回り込み, それ以降は少しずつ手元に向ける
  angle = ((&p->props)->props)[1][0];
  if ((((angle - target + 4) & 0xFF) > 8) && (p->mode[2] == 0)) {
    if (angle != 0) {
      angle += 4;
    } else {
      angle -= 4;
    }
    angle &= 0xFF;
  } else {
    angle = ShieldFly_ApproachAngle(target, angle, 4);
  }
  ((&p->props)->props)[1][0] = angle;

  speed = Q8(3.375) * SIN(angle & 0x7F);
  speed = PIXEL(6) - (speed >> 8);
  VELOCITY(p)->x = Q8_MUL_FLOOR(speed, COS(angle));
  VELOCITY(p)->y = Q8_MUL_FLOOR(speed, SIN(angle));
  x += VELOCITY(p)->x;
  y += VELOCITY(p)->y;
  p->pos.x = x;
  p->pos.y = y;
  p->mode[2] = 1;
#else
  INCFUNC("asm/func/ShieldFly_Mode2.inc");
#endif
}

// クロールシールド, 床を転がって進み, 壁かガードに当たるか時間切れで手元に戻る (Mode2) へ移る
void ShieldFly_Mode3(ShieldFly* p) {
  s32 floor, y;
  Player* z = (p->props).z;

  if (p->mode[2] == 0) {
    INIT_BODY(p, sShieldFlyRollHitboxDefs, 1, NULL);
    Hitbox_InitWeaponBody(&p->body, sShieldFlyRollHitboxDefs, (u8)(Zero_CalcShieldBonus(z) + 12), sShieldFlyElements[((&p->props)->props)[1][1]], -1, -1);
    HitboxBody_SetOnHit(ShieldFly_OnHit, &p->body);
    SetSpriteAnimation(p, MOTION(CM142_SHIELD_ORBIT, 0));
    if (p->work[0] == SHIELD_THROW_WALL) {
      SET_FACING(p, (p->flags & X_FLIP) == 0);
    }
    if (p->flags & X_FLIP) {
      p->pos.x += sShieldFlyRollOffsets[p->work[0]][0];
      VELOCITY(p)->x = PIXEL(3);
    } else {
      p->pos.x -= sShieldFlyRollOffsets[p->work[0]][0];
      VELOCITY(p)->x = -PIXEL(3);
    }
    UNK_COORD(p)->x = 0x40;
    p->pos.y += sShieldFlyThrowOffsets[p->work[0]][1];
    VELOCITY(p)->y = 0;
    p->work[2] = 32;
    p->work[3] = 0;
    CreateShieldSweep((p->props).z, (Entity*)p, 0);
    p->mode[2]++;
  }

  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += 0x40;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if (p->flags & X_FLIP) {
    VELOCITY(p)->x += UNK_COORD(p)->x;
    if (VELOCITY(p)->x > PIXEL(5)) VELOCITY(p)->x = PIXEL(5);
  } else {
    VELOCITY(p)->x -= UNK_COORD(p)->x;
    if (VELOCITY(p)->x < -PIXEL(5)) VELOCITY(p)->x = -PIXEL(5);
  }

  // 床に沿って転がり, 雷属性なら 4 フレームごとに床に電撃を出す
  floor = Collision_FindFloorY(p->pos.x, p->pos.y + PIXEL(13));
  y = floor - PIXEL(13);
  if (y < p->pos.y) {
    VELOCITY(p)->y = 0;
    if (p->pos.y - y > PIXEL(15)) {
      p->work[3] = TRUE;  // 段差が高すぎる
    } else {
      p->pos.y = y;
    }
    if (((ZERO_B4(z)->status).element == ELEMENT_THUNDER) && ((p->work[2] & 3) == 0)) {
      if ((p->pos.y - y >= 0) ? (p->pos.y - y < PIXEL(16)) : (y - p->pos.y < PIXEL(16))) {
        CreateShieldSweepElec(z, p->pos.x, y + PIXEL(13));
      }
    }
  } else if (y - p->pos.y < PIXEL(8)) {
    VELOCITY(p)->y = 0;
    p->pos.y = y;
    if (((ZERO_B4(z)->status).element == ELEMENT_THUNDER) && ((p->work[2] & 3) == 0)) {
      CreateShieldSweepElec(z, p->pos.x, floor);
    }
  }

  // 壁かガード判定に当たるか, 時間切れで手元に戻る
  if (p->flags & X_FLIP) {
    if (Collision_PushOutLeft(p->pos.x + PIXEL(13), p->pos.y) != 0) p->work[3] = TRUE;
  } else {
    if (Collision_PushOutRight(p->pos.x - PIXEL(13), p->pos.y) != 0) p->work[3] = TRUE;
  }
  if ((p->body).status & BODY_STATUS_HIT_GUARD) p->work[3] = TRUE;
  if ((--p->work[2] == 0xFF) || (p->work[3] != 0)) {
    ((&p->props)->props)[1][0] = 0xC0;
    p->mode[1] = 2;
    p->mode[2] = 0;
  }
}

// サーキュラシールド, ゼロの周りを回り, 時間が来たら手元に戻る (Mode2) へ移る
void ShieldFly_Mode4(ShieldFly* p) {
  s32 dy;
  Player* z = (p->props).z;

  if (p->mode[2] == 0) {
    INIT_BODY(p, sShieldFlyRollHitboxDefs, 1, ShieldFly_OnHit);
    Hitbox_InitWeaponBody(&p->body, sShieldFlyRollHitboxDefs, (u8)(Zero_CalcShieldBonus(z) + 12), sShieldFlyElements[((&p->props)->props)[1][1]], -1, 0);
    HitboxBody_SetOnHit(ShieldFly_OnHit, &p->body);
    SetSpriteAnimation(p, MOTION(CM142_SHIELD_ORBIT, 0));
    if (p->work[0] == SHIELD_THROW_WALL) {
      SET_FACING(p, (p->flags & X_FLIP) == 0);
    }
    if (p->flags & X_FLIP) {
      p->pos.x += sShieldFlyRollOffsets[p->work[0]][0];
      p->work[3] = 0;
    } else {
      p->pos.x -= sShieldFlyRollOffsets[p->work[0]][0];
      p->work[3] = 0x80;
    }
    p->pos.y += sShieldFlyThrowOffsets[p->work[0]][1];
    if ((ZERO_B4(z)->status).element == ELEMENT_ICE) {
      p->work[2] = 0xC0;
    } else {
      p->work[2] = 0x80;
    }
    p->mode[2]++;
  }

  // ゼロの周りを半径 32 ピクセルで回る
  if (p->flags & X_FLIP) {
    p->work[3] -= 8;
  } else {
    p->work[3] += 8;
  }
  p->pos.x = z->pos.x + COS(p->work[3]) * 32;
  dy = SIN(p->work[3]) * 32 - PIXEL(16);
  p->pos.y = z->pos.y + dy;
  if (--p->work[2] == 0xFF) {
    if (p->pos.x > z->pos.x) {
      ((&p->props)->props)[1][0] = 0x80;
    } else {
      ((&p->props)->props)[1][0] = 0;
    }
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

// math.c の CalcAngle と同じ, (x, y) の向きを 8bit 角度で返す
s32 ShieldFly_CalcAngle(s32 x, s32 y) {
  u16 angle;
  s32 tmp;
  while (TRUE) {
    if (abs(x) < 0x8000) {
      if (abs(y) < 0x8000) {
        break;
      }
    }

    // 16 で割って ArcTan2 に渡せる大きさにする
    tmp = x;
    if (tmp < 0) {
      tmp += 0xF;
    }
    x = (tmp >> 4);

    tmp = y;
    if (tmp < 0) {
      tmp += 0xF;
    }
    y = (tmp >> 4);
  }

  angle = ArcTan2(x, y);
  return (((s32)(angle) + 0x80) >> 8) & 0xFF;
}

// math.c の ApproachAngle と同じ, angle を target に向けて近い方へ最大 speed だけ回す
s32 ShieldFly_ApproachAngle(s32 target, s32 angle, u32 speed) {
  s32 diff = target - angle;
  if (((diff + speed) & 0xFF) <= speed * 2) {
    angle = target;
  } else {
    s32 dir;
    if ((diff & 0xFF) < 0x80) {
      dir = 1;
    } else {
      dir = -1;
    }
    angle = (angle + speed * dir) & 0xFF;
  }
  return angle;
}

bool32 shield_0803a5fc(ShieldFly* p) {
  s32 dx, dy;
  Player* z = (p->props).z;

  if (z->flags & X_FLIP) {
    dx = z->pos.x - gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].x;
  } else {
    dx = z->pos.x + gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].x;
  }
  dy = z->pos.y + gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].y;
  dx -= p->pos.x;
  dy -= p->pos.y;
  if (((dx >= -PIXEL(16)) && (dx <= PIXEL(16))) && ((dy >= -PIXEL(16)) && (dy <= PIXEL(16))) && (dx * dx + dy * dy <= PIXEL(16) * PIXEL(16))) {
    return TRUE;
  }
  return FALSE;
}
