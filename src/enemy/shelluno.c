#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "score.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/bubble.h"
#include "world.h"

typedef struct Shelluno {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[4];       // 0xB4
  u8 frozenMode;      // 0xB8, 凍ったときの mode[1]
  bool8 lunging;      // 0xB9, ゼロへ突進しているか, はじき飛ばされている間も立つ, 立っている間はロッドで叩かれると死ぬ
  u8 hitSide;         // 0xBA, シールドブーメランなどで倒されたときの攻撃の来た側, 0xFF: 右, 0xFE: 左, それ以外はゼロのいる側とみなす
  u8 unk_bb;          // 0xBB
  Entity* elfx;       // 0xBC, 属性エフェクト
  u8 chaseTimer;      // 0xC0, Shelluno_Mode1 でゼロを追い続けるフレーム数, 0 になったらゼロがこちらを向いた時点でやめる
  u8 waitTimer;       // 0xC1, 0 になるまで次の行動に移らない
  u8 outOfWater;      // 0xC2, 海面より上に出て落ちている間 1
  u8 unk_c3;          // 0xC3
} Shelluno;
static_assert(sizeof(Shelluno) == sizeof(Enemy));

// x の位置で体 (足元から 24 ピクセル上まで) が天井か床にめり込んでいたら, 近い方の外へ押し出す
#define PUSH_OUT_OF_GAP(p, x)                                                                    \
  {                                                                                              \
    s32 ceil = Collision_PushOutDownTilesOnly(x, ((p)->pos).y - PIXEL(24));                      \
    s32 floor = Collision_PushOutUpTilesOnly(x, ((p)->pos).y - 16);                              \
    if (ceil != 0 || floor != 0) {                                                               \
      s32 toCeil;                                                                                \
      floor = Collision_FindFloorYTilesOnly(x, ((p)->pos).y - PIXEL(8));                         \
      ceil = Collision_FindCeilingY(x, ((p)->pos).y - PIXEL(24));                                \
      toCeil = (((p)->pos).y - ceil > 0) ? ((p)->pos).y - ceil : ceil - ((p)->pos).y;            \
      if (toCeil < ((((p)->pos).y - floor > 0) ? ((p)->pos).y - floor : floor - ((p)->pos).y)) { \
        ((p)->pos).y = ceil + PIXEL(24);                                                         \
      } else if (((p)->pos).y > floor - PIXEL(12)) {                                             \
        ((p)->pos).y = floor - PIXEL(12);                                                        \
      }                                                                                          \
    }                                                                                            \
  }

typedef void (*ShellunoFunc)(Shelluno*);
typedef bool32 (*ShellunoBoolFunc)(Shelluno*);

void Shelluno_Init(Shelluno* p);
void Shelluno_Update(Shelluno* p);
void Shelluno_Die(Shelluno* p);
u32 Shelluno_ApplyElementHit(Shelluno* p);
bool32 FUN_0807a3e8(Shelluno* p);
u32 Shelluno_StayUnderwater(Shelluno* p);
static void Shelluno_OnHit(HitboxBody* body, Coords32* c1, Coords32* _);
Entity* CreateShellunoDebrisBody(Coords32* c, u8 kind);
Entity* CreateShellunoDebrisParts(Coords32* c, u8 kind, MotionID m, u32 val);

const EnemyRoutine gShellunoRoutine = {
    [ENTITY_INIT] = (void*)Shelluno_Init,
    [ENTITY_UPDATE] = (void*)Shelluno_Update,
    [ENTITY_DIE] = (void*)Shelluno_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

bool32 nop_0807939c(Shelluno* p);
bool32 FUN_080795b8(Shelluno* p);
bool32 FUN_0807a018(Shelluno* p);
bool32 FUN_0807a064(Shelluno* p);
bool32 FUN_0807a06c(Shelluno* p);
bool32 FUN_0807a0fc(Shelluno* p);

static const ShellunoBoolFunc sShellunoUpdates1[6] = {
    nop_0807939c,
    FUN_080795b8,
    FUN_0807a018,
    FUN_0807a064,
    FUN_0807a06c,
    FUN_0807a0fc,
};

void Shelluno_Mode0(Shelluno* p);
void Shelluno_Mode1(Shelluno* p);
void Shelluno_Mode2(Shelluno* p);
void Shelluno_Mode3(Shelluno* p);
void Shelluno_Mode4(Shelluno* p);
void Shelluno_Mode5(Shelluno* p);

static const ShellunoFunc sShellunoUpdates2[6] = {
    Shelluno_Mode0,
    Shelluno_Mode1,
    Shelluno_Mode2,
    Shelluno_Mode3,
    Shelluno_Mode4,
    Shelluno_Mode5,
};

static const HitboxDef sShellunoHitboxDefs[6] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(7), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(7), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(7), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(7), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(10), PIXEL(18), PIXEL(25)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(10), PIXEL(18), PIXEL(25)},
     },
};

static const Coords32 sShellunoElementCoord = {PIXEL(0), -PIXEL(9)};

Shelluno* CreateShelluno(Coords32* c, u8 n) {
  Shelluno* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_SHELLUNO);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

void Shelluno_Init(Shelluno* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (FLAG(gSystemSaveData.flags, MOD_SHELLUNO) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, &sShellunoHitboxDefs[0], 9, NULL);
  } else {
    INIT_BODY(p, &sShellunoHitboxDefs[0], 5, NULL);
  }
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }
  p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
  p->lunging = FALSE;
  HitboxBody_SetOnHit(Shelluno_OnHit, &p->body);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  UNK_COORD(p)->x = UNK_COORD(p)->y = 0;
  p->elfx = NULL;
  p->chaseTimer = 0;
  p->waitTimer = 0;
  p->outOfWater = FALSE;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 0));
    UpdateSpriteAnimation(p);
  }
  p->hitSide = 0;
  Shelluno_Update(p);
}

// 海面より上に出ていれば落ち, 水中にいる間だけ行動する, 凍っている間は止まる
void Shelluno_Update(Shelluno* p) {
  s32 sea;
  if (((p->body).status & BODY_STATUS_DEAD) || !FUN_0807a3e8(p)) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Shelluno_Die(p);
    return;
  }
  (sShellunoUpdates1[p->mode[1]])(p);
  Shelluno_ApplyElementHit(p);
  if (p->mode[1] != 2 && p->mode[1] != 4 && IsFrozen(p)) {
    p->frozenMode = p->mode[1];
    return;
  }
  sea = gWorld.sea;
  if (sea > p->pos.y - PIXEL(4)) {
    if (p->outOfWater == 0) VELOCITY(p)->y = 0;
    p->outOfWater = 1;
    VELOCITY(p)->y += 32;
    if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
    p->pos.y += VELOCITY(p)->y;
    return;
  }
  if (p->outOfWater == 1) {
    p->mode[1] = 0, p->mode[2] = 0;
  }
  p->outOfWater = 0;
  (sShellunoUpdates2[p->mode[1]])(p);
}

// 倒されたとき, 斬られていれば殻が飛んで沈んでから, そうでなければその場で, 煙と破片を出して消える
void Shelluno_Die(Shelluno* p) {
  Coords32 c;
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 4));
      if ((p->body).status & BODY_STATUS_DEAD) {
        if ((p->body).status & BODY_STATUS_SLASHED) {
          p->mode[2] = 1;
        } else {
          p->mode[2] = 10;
        }
      } else {
        p->mode[2] = 10;
      }
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      FALLTHROUGH;
    }
    case 1:
    case 10: {
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      break;
    }
    case 2: {
      VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y;
      if (!(p->flags & X_FLIP)) {
        c.x -= PIXEL(8);
        c.y += PIXEL(8);
      } else {
        c.x += PIXEL(8);
        c.y += PIXEL(8);
      }
      if (p->hitSide == 0xFF) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else if (p->hitSide == 0xFE) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      } else if (pZero2->pos.x > p->pos.x) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      }
      c.y -= PIXEL(8);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 0);
      TryDropItem(2, &p->pos);
      p->work[2] = 1;
      p->mode[2]++;
      break;
    }
    case 3: {
      c = p->pos;
      c.y -= RANDOM(gRng) & 0x7FF;
      c.x -= PIXEL(4);
      c.x += RANDOM(gRng) & 0x7FF;
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.016));
      p->pos.x += VELOCITY(p)->x;
      if (p->work[2] != 0 && --p->work[2] != 0 && Collision_GetAttrAt(p->pos.x, p->pos.y) == 0) return;
      CreateShellunoDebrisBody(&p->pos, (p->flags >> 4) & 1);
      EnableSpriteAnimation_Affine(p);
      SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 4));
      (p->spr).mag.x = 0x100;
      (p->spr).mag.y = 0x100;
      p->mode[3] = 0;
      p->angle = 0;
      UpdateSpriteAnimation(p);
      p->work[2] = 68;
      p->mode[2]++;
      break;
    }
    case 4: {
      p->work[3]++;
      UpdateSpriteAnimation(p);
      if (p->work[2] % 3 == 0) p->angle = --p->mode[3];
      if (p->work[3] % 10 == 0) {
        c = p->pos;
        c.y -= RANDOM(gRng) & 0x7FF;
        c.x -= PIXEL(4);
        c.x += RANDOM(gRng) & 0x7FF;
      }
      VELOCITY(p)->y += 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.016));
      p->pos.x += VELOCITY(p)->x;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        {
          u32 n = RANDOM(gRng) & 3;
          Coords32 c2;
          c2.x = p->pos.x;
          c2.y = p->pos.y;
          CreateShellunoDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM053_SHELLUNO, 6), n);
          CreateShellunoDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM053_SHELLUNO, 7), n);
          CreateShellunoDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM053_SHELLUNO, 8), n);
        }
        PlaySound(SE_UNK_31);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        return;
      }
      if (p->work[2] == 0 || --p->work[2] != 0) return;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreateShellunoDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM053_SHELLUNO, 6), n);
        CreateShellunoDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM053_SHELLUNO, 7), n);
        CreateShellunoDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM053_SHELLUNO, 8), n);
      }
      PlaySound(SE_UNK_31);
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
    case 11: {
      VELOCITY(p)->y = 0;
      p->work[2] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 12: {
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      VELOCITY(p)->y += 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->work[2] % 10 == 0) {
        c = p->pos;
        c.y -= RANDOM(gRng) & 0x7FF;
        c.x -= PIXEL(4);
        c.x += RANDOM(gRng) & 0x7FF;
      }
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      return;
    }
    case 13: {
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      PlaySound(SE_UNK_31);
      TryDropItem(2, &p->pos);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreateShellunoDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM053_SHELLUNO, 6), n);
        CreateShellunoDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM053_SHELLUNO, 7), n);
        CreateShellunoDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM053_SHELLUNO, 8), n);
      }
      c.y -= PIXEL(8);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 0);
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
  }
}

bool32 nop_0807939c(Shelluno* p) { return TRUE; }

// 海の底で止まって待ち, ゼロが背を向けたときか, ときどきランダムに Shelluno_Mode1 に移る
void Shelluno_Mode0(Shelluno* p) {
  switch (p->mode[2]) {
    case 0: {
      p->chaseTimer = 0;
      p->lunging = FALSE;
      SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 0));
      Hitbox_SetDefs(&p->body, &sShellunoHitboxDefs[0]);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 x, y, dx;
      s32 dy[3];
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.063));
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      x = p->pos.x;
      y = p->pos.y - PIXEL(12);
      if (VELOCITY(p)->x < 0) {
        x -= PIXEL(12);
        dx = Collision_PushOutRightTilesOnly(x, y);
      } else {
        x += PIXEL(12);
        dx = Collision_PushOutLeftTilesOnly(x, y);
      }
      p->pos.x += dx;
      y = p->pos.y;
      x = p->pos.x;
      dy[0] = Collision_PushOutUpTilesOnly(x, y);
      dy[1] = Collision_PushOutUpTilesOnly(x + PIXEL(12), y);
      dy[2] = Collision_PushOutUpTilesOnly(x - PIXEL(12), y);
      if (dy[0] != 0 || dy[1] != 0 || dy[2] != 0) {
        s32 min;
        if (dy[0] < dy[1]) {
          min = dy[2];
          if (dy[0] < dy[2]) min = dy[0];
        } else {
          min = dy[2];
          if (dy[1] < dy[2]) min = dy[1];
        }
        VELOCITY(p)->y = VELOCITY(p)->x = 0;
        p->pos.y += min;
      }
      Shelluno_StayUnderwater(p);
      UpdateSpriteAnimation(p);
      if (p->waitTimer != 0 && --p->waitTimer != 0) return;

      if (gWorld.sea < p->pos.y - PIXEL(12)) {
        if (p->pos.x < pZero2->pos.x) {
          if (pZero2->flags & X_FLIP) p->mode[1] = 1, p->mode[2] = 0;
        } else if (p->pos.x > pZero2->pos.x) {
          if (!(pZero2->flags & X_FLIP)) p->mode[1] = 1, p->mode[2] = 0;
        }
        if (VELOCITY(p)->x == 0) {
          if (((pZero2->pos.x - p->pos.x > 0) ? pZero2->pos.x - p->pos.x : p->pos.x - pZero2->pos.x) < PIXEL(80)) {
            if (RANDOM(gRng) % 100 == 0) {
              p->chaseTimer = 60;
              p->mode[1] = 1, p->mode[2] = 0;
            }
          } else {
            if (RANDOM(gRng) % 200 == 0) {
              p->chaseTimer = 50;
              p->mode[1] = 1, p->mode[2] = 0;
            }
          }
        }
      } else {
        p->waitTimer = 60;
      }
      break;
    }
  }
}

// 浮き上がって頭 (12 ピクセル上) が海面より上に出たら, 60 フレームの待ちを入れて Shelluno_Mode0 に戻る
bool32 FUN_080795b8(Shelluno* p) {
  if (gWorld.sea > p->pos.y - PIXEL(12)) {
    p->waitTimer = 60;
    VELOCITY(p)->y = 0;
    p->mode[1] = 0, p->mode[2] = 0;
  }
  return TRUE;
}

// 残差は 2 命令, 壁の判定の x を r1 に作ってから r0 へ写す 2 か所 (原典は x が r0 を避ける), case 2 の向きは Coords32 v と y で受けると (Batring_Mode2 と同じ形) 写しが消える
// 試済: 関数スコープで宣言, x を変数に出す / 出さずに引数に直接書く / 押し出しの引数にも x を使い回す, 頭の y を変数に出す, 隙間の押し出しを static inline にする (定数の再利用が崩れる), 条件を >= 0 にする (腕の並びが逆になる)
NON_MATCH void Shelluno_Mode1(Shelluno* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      p->lunging = TRUE;
      Hitbox_SetDefs(&p->body, &sShellunoHitboxDefs[2]);
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      UNK_COORD(p)->y = p->pos.y - PIXEL(16);
      p->work[2] = 8;
      p->work[3] = 20;
      SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.125));
      dy = Collision_PushOutDownTilesOnly(p->pos.x, p->pos.y - PIXEL(24));
      if (dy != 0) p->pos.y += dy;
      if ((p->motion).cmdIdx <= 0 || ((p->motion).cmdIdx == 1 && (p->motion).duration <= 4)) UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      Coords32 v;
      s32 y;
      v.x = pZero2->pos.x - p->pos.x;
      y = p->pos.y - PIXEL(16);
      v.y = pZero2->pos.y - y;
      if ((v.x != 0) || (v.y != 0)) {
        u16 len = Sqrt(v.x * v.x + v.y * v.y);
        v.x = (v.x << 8) / len;
        v.y = (v.y << 8) / len;
      } else {
        v.x = PIXEL(1);
      }
      UNK_COORD(p)->x = Q8_MUL_FLOOR(v.x, PIXEL(2));
      UNK_COORD(p)->y = Q8_MUL_FLOOR(v.y, PIXEL(2));
      if (p->lunging == TRUE) {
        VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.063));
        VELOCITY(p)->y += Q8_MUL_FLOOR(UNK_COORD(p)->y - VELOCITY(p)->y, Q8(0.063));
        p->work[2]++;
        if (p->work[2] % 20 == 0 || p->work[2] % 30 == 0) {
          VELOCITY(p)->y -= PIXEL(1.125);
        } else if (p->work[2] % 70 == 0 || p->work[2] % 90 == 0) {
          VELOCITY(p)->y += PIXEL(1);
        }
      } else {
        VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.063));
        VELOCITY(p)->y += 16;
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      }

      {
        s32 y = p->pos.y - PIXEL(12);
        s32 x;
        TileAttr attr;
        p->pos.x += VELOCITY(p)->x;
        x = (VELOCITY(p)->x < 0) ? p->pos.x - PIXEL(12) : p->pos.x + PIXEL(12);
        attr = Collision_GetAttrAtTilesOnly(x, y);
        if ((attr & 0xF) == SHAPE_BLOCK) {
          s32 push;
          if (VELOCITY(p)->x < 0) {
            push = Collision_PushOutRightTilesOnly(p->pos.x - PIXEL(12), y);
          } else {
            push = Collision_PushOutLeftTilesOnly(p->pos.x + PIXEL(12), y);
          }
          if (push != 0) p->pos.x += push;
          if (VELOCITY(p)->x < 0) {
            VELOCITY(p)->x = PIXEL(1.5) - RANDOM(gRng) % 96;
          } else {
            VELOCITY(p)->x = RANDOM(gRng) % 96 - PIXEL(1.5);
          }
        }
      }

      {
        s32 floors[3];
        s32 floor;
        floors[0] = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y - PIXEL(8));
        floors[1] = Collision_FindFloorYTilesOnly(p->pos.x + PIXEL(12), p->pos.y - PIXEL(8));
        floors[2] = Collision_FindFloorYTilesOnly(p->pos.x - PIXEL(12), p->pos.y - PIXEL(8));
        floor = 0;
        if (floors[0] != 0 || floors[1] != 0 || floors[2] != 0) {
          if (floors[0] < floors[1]) {
            floor = floors[2];
            if (floors[0] < floors[2]) floor = floors[0];
          } else {
            floor = floors[2];
            if (floors[1] < floors[2]) floor = floors[1];
          }
        }
        if (floor - p->pos.y > PIXEL(7)) {
          if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
          p->pos.y += VELOCITY(p)->y;
          if (p->pos.y > floor - PIXEL(12)) p->pos.y = floor - PIXEL(12);
        } else {
          p->pos.y = floor - PIXEL(12);
        }
      }

      PUSH_OUT_OF_GAP(p, p->pos.x);
      PUSH_OUT_OF_GAP(p, p->pos.x + PIXEL(12));
      PUSH_OUT_OF_GAP(p, p->pos.x - PIXEL(12));

      {
        s32 y = p->pos.y;
        s32 x = (VELOCITY(p)->x < 0) ? p->pos.x - PIXEL(12) : p->pos.x + PIXEL(12);
        TileAttr attr = Collision_GetAttrAtTilesOnly(x, y);
        if ((attr & 0xF) == SHAPE_BLOCK) {
          s32 push;
          if (VELOCITY(p)->x < 0) {
            push = Collision_PushOutRightTilesOnly(p->pos.x - PIXEL(12), y);
          } else {
            push = Collision_PushOutLeftTilesOnly(p->pos.x + PIXEL(12), y);
          }
          if (push != 0) p->pos.x += push;
        }
      }

      if (p->pos.x > pZero2->pos.x) {
        SET_FACING(p, FALSE);
      } else {
        SET_FACING(p, TRUE);
      }

      if (p->lunging == FALSE) {
        if (--p->work[3] == 0) {
          p->lunging = TRUE;
          Hitbox_SetDefs(&p->body, &sShellunoHitboxDefs[2]);
          if (((pZero2->pos.x - p->pos.x > 0) ? pZero2->pos.x - p->pos.x : p->pos.x - pZero2->pos.x) < PIXEL(60)) {
            SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 1));
          } else {
            SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 10));
          }
        }
        UpdateSpriteAnimation(p);
      } else if (p->lunging == TRUE) {
        if (MOTION_VALUE(p) == MOTION(OM053_SHELLUNO, 1) && ((p->motion).cmdIdx <= 0 || ((p->motion).cmdIdx == 1 && (p->motion).duration <= 4))) {
          UpdateSpriteAnimation(p);
        } else if (MOTION_VALUE(p) == MOTION(OM053_SHELLUNO, 10) && ((p->motion).cmdIdx <= 0 || ((p->motion).cmdIdx == 1 && (p->motion).duration <= 2))) {
          UpdateSpriteAnimation(p);
        } else if (((pZero2->pos.x - p->pos.x > 0) ? pZero2->pos.x - p->pos.x : p->pos.x - pZero2->pos.x) < PIXEL(60)) {
          if (RANDOM(gRng) % 18 == 0) {
            p->lunging = FALSE;
            p->work[3] = 14;
          }
        } else {
          if ((RANDOM(gRng) & 7) == 0) {
            p->lunging = FALSE;
            p->work[3] = 11;
          }
        }
      } else {
        UpdateSpriteAnimation(p);
      }

      Shelluno_StayUnderwater(p);
      if (p->chaseTimer != 0 && --p->chaseTimer != 0) return;
      if (p->pos.x < pZero2->pos.x) {
        if (!(pZero2->flags & X_FLIP)) {
          VELOCITY(p)->y = 0;
          p->mode[2]++;
        }
      } else if (p->pos.x > pZero2->pos.x) {
        if (pZero2->flags & X_FLIP) {
          VELOCITY(p)->y = 0;
          p->mode[2]++;
        }
      }
      break;
    }
    case 3: {
      p->lunging = TRUE;
      Hitbox_SetDefs(&p->body, &sShellunoHitboxDefs[2]);
      p->work[2] = 16;
      SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      s32 x, y, dx;
      s32 dy[3];
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.063));
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      x = p->pos.x;
      y = p->pos.y - PIXEL(12);
      if (VELOCITY(p)->x < 0) {
        x -= PIXEL(12);
        dx = Collision_PushOutRightTilesOnly(x, y);
      } else {
        x += PIXEL(12);
        dx = Collision_PushOutLeftTilesOnly(x, y);
      }
      if (dx != 0) p->pos.x += dx;
      y = p->pos.y;
      x = p->pos.x;
      dy[0] = Collision_PushOutUpTilesOnly(x, y);
      dy[1] = Collision_PushOutUpTilesOnly(x + PIXEL(12), y);
      dy[2] = Collision_PushOutUpTilesOnly(x - PIXEL(12), y);
      if (dy[0] != 0 || dy[1] != 0 || dy[2] != 0) {
        s32 min;
        if (dy[0] < dy[1]) {
          min = dy[2];
          if (dy[0] < dy[2]) min = dy[0];
        } else {
          min = dy[2];
          if (dy[1] < dy[2]) min = dy[1];
        }
        VELOCITY(p)->y = VELOCITY(p)->x = 0;
        p->pos.y += min;
      }
      Shelluno_StayUnderwater(p);
      PUSH_OUT_OF_GAP(p, p->pos.x);
      PUSH_OUT_OF_GAP(p, p->pos.x + PIXEL(12));
      PUSH_OUT_OF_GAP(p, p->pos.x - PIXEL(12));
      if ((p->motion).cmdIdx <= 2) UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        VELOCITY(p)->y = 0;
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Shelluno_Mode1.inc");
#endif
}

bool32 FUN_0807a018(Shelluno* p) { return TRUE; }

// 属性エフェクトがかかっている間は止まり, 消えたら当たり判定を戻して Shelluno_Mode0 に戻る
void Shelluno_Mode2(Shelluno* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sShellunoHitboxDefs[3]);
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->elfx)) {
    Hitbox_SetDefs(&p->body, &sShellunoHitboxDefs[2]);
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

bool32 FUN_0807a064(Shelluno* p) { return TRUE; }

void Shelluno_Mode3(Shelluno* p) {}

bool32 FUN_0807a06c(Shelluno* p) { return TRUE; }

// 床まで落ちて, 属性エフェクトが消えたら Shelluno_Mode0 に戻る
void Shelluno_Mode4(Shelluno* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sShellunoHitboxDefs[3]);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Collision_GetAttrAtTilesOnly(p->pos.x, p->pos.y + VELOCITY(p)->y)) {
        VELOCITY(p)->y = 0;
        p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
      } else {
        p->pos.y += VELOCITY(p)->y;
      }
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    Hitbox_SetDefs(&p->body, &sShellunoHitboxDefs[2]);
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

bool32 FUN_0807a0fc(Shelluno* p) { return TRUE; }

// ゼロの向いている方へはじき飛ばされ, 減速して止まったら Shelluno_Mode0 に戻る
void Shelluno_Mode5(Shelluno* p) {
  switch (p->mode[2]) {
    case 0: {
      p->lunging = TRUE;
      p->work[2] = 32;
      SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 9));
      Hitbox_SetDefs(&p->body, &sShellunoHitboxDefs[4]);
      p->mode[3] = (pZero2->flags >> 4) & 1;
      if (p->mode[3] == 0) {
        VELOCITY(p)->x = -PIXEL(2.5);
        UNK_COORD(p)->x = PIXEL(1);
      } else {
        VELOCITY(p)->x = PIXEL(2.5);
        UNK_COORD(p)->x = -PIXEL(1);
      }
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      TileAttr attr = Collision_GetAttrAtTilesOnly(p->pos.x + VELOCITY(p)->x, p->pos.y + VELOCITY(p)->y);
      if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        return;
      }
      {
        s32 y;
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.032));
        y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y - PIXEL(32));
        if (y - p->pos.y <= 64) p->pos.y = y;
      }
      Shelluno_StayUnderwater(p);
      if (p->mode[3] == 0) {
        if (VELOCITY(p)->x >= 0) p->mode[1] = 0, p->mode[2] = 0;
      } else {
        if (VELOCITY(p)->x <= 0) p->mode[1] = 0, p->mode[2] = 0;
      }
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->lunging = FALSE;
        SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 0));
        Hitbox_SetDefs(&p->body, &sShellunoHitboxDefs[0]);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 属性攻撃を受けたら, 炎は泡になって効かず, 雷なら Shelluno_Mode2, 氷なら Shelluno_Mode4 に移る
u32 Shelluno_ApplyElementHit(Shelluno* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if ((p->body).hitElement == ELEMENT_FLAME) {
      Coords32 c = p->pos;
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 0);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 0);
      return TRUE;
    }
    p->elfx = Element_ApplyEffect(0, (void*)p, &sShellunoElementCoord);
    if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        p->mode[1] = 2, p->mode[2] = 0;
      } else if ((p->body).hitElement == ELEMENT_ICE) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
    }
  }
  return TRUE;
}

bool32 FUN_0807a3e8(Shelluno* p) { return TRUE; }

// シールドブーメランなどで倒されたら吹き飛ぶ向きを決め, ロッドで叩かれたら (条件付きで) 死ぬ
static void Shelluno_OnHit(HitboxBody* body, Coords32* c1, Coords32* _) {
  const HitboxDef* def = (body->opponent)->hitDef;
  if ((def->attr.atk.type == ATK_SHIELD_BOOMERANG) || (def->attr.atk.type == ATK_UNK14) || (def->attr.atk.type == ATK_UNK15)) {
    Shelluno* p = (Shelluno*)body->owner;
    if ((p->body).status & BODY_STATUS_DEAD) {
      if (p->pos.x < c1->x) {
        p->hitSide = 0xFF;
      } else {
        p->hitSide = 0xFE;
      }
    }
  }
  // type == ATK_ROD かつ flags に ATKFLAG_ENCHANTABLE (ゼロのリコイルロッド) を 1 ワードで見る
  if ((def->attr.hurtMask & (0xFF | (ATKFLAG_ENCHANTABLE << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16))) {
    Shelluno* p = (Shelluno*)body->owner;
    if ((p->mode[1] != 5) && p->lunging) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    }
  }
}

// 頭が海面から出ていて足が床に着いていなければ, 頭が海面の高さに来るまで沈めて 30 フレーム待たせる
u32 Shelluno_StayUnderwater(Shelluno* p) {
  s32 sea = gWorld.sea;
  if (sea > p->pos.y - PIXEL(12)) {
    if (Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y) != p->pos.y) {
      p->waitTimer = 30;
      p->pos.y = sea + PIXEL(12);
    }
    if (Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y) != p->pos.y && VELOCITY(p)->x != 0 && pZero2->pos.y < p->pos.y) {
      p->waitTimer = 30;
      p->pos.y = sea + PIXEL(12);
    }
  }
}
