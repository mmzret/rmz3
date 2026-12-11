#include "enemy/minigame/leviathan.h"

#include "enemy.h"
#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "random.h"
#include "text.h"
#include "trig.h"
#include "vfx/battle.h"
#include "world.h"

// レヴィアタンのミニゲーム (さかなツクツク) に出てくる敵と, 増えた秒数を出す文字

static char sLeviathanMinigameMissLabel[] = "MISS";
static char sLeviathanMinigameSecLabel[] = "SEC";
static char sLeviathanMinigameComboLabel[] = "COMBO";
static char sLeviathanMinigamePlusSecLabel[] = "+  SEC";

void FUN_080b822c(Enemy*, Coords32*, MotionID*, u8, u8);

// 画面の左端から出てきた (work[2] が 0) なら toRight, 右端からなら toLeft を d.x にする
#define SET_DX_BY_SIDE(p, toRight, toLeft)                           \
  {                                                                  \
    s32 __dx__ = (toRight);                                          \
    VELOCITY(p)->x = __dx__ - (p)->work[2] * ((toRight) - (toLeft)); \
  }

// 左向きの速さ, slowest から乱数で最大 0.5 ピクセル速くする
static inline s32 RandomLeftSpeed(s32 slowest) { return slowest - (RANDOM(gRng) & 0x7F); }

// 0x34 (spr) は種類で使い方が違う, LVMG_TIME_POPUP は USE_COMMON_OAM_RENDERER を落として描画タスク (RenderData) として使い, ほかは Sprite
// LVMG_TIME_POPUP も Init ではほかの種類と同じく Sprite として初期化され, 最初の更新 (Mode6) で描画タスクに切り替わる
// 同じ型に両方があるので ENTITY_RENDER_TASK にはしていない (保留)
typedef struct LeviathanMinigameEnemy {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
} LeviathanMinigameEnemy;
static_assert(sizeof(LeviathanMinigameEnemy) == sizeof(Enemy));

typedef void (*LeviathanMinigameEnemyFunc)(LeviathanMinigameEnemy*);

static void LeviathanMinigameEnemy_Init(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Update(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Die(LeviathanMinigameEnemy* p);

const EnemyRoutine gLeviathanMinigameEnemyRoutine = {
    [ENTITY_INIT] = (void*)LeviathanMinigameEnemy_Init,
    [ENTITY_UPDATE] = (void*)LeviathanMinigameEnemy_Update,
    [ENTITY_DIE] = (void*)LeviathanMinigameEnemy_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void nop_0809a1ec(LeviathanMinigameEnemy* p);

static const LeviathanMinigameEnemyFunc sLeviathanMinigameEnemyUpdates1[7] = {
    nop_0809a1ec,
    nop_0809a1ec,
    nop_0809a1ec,
    nop_0809a1ec,
    nop_0809a1ec,
    nop_0809a1ec,
    nop_0809a1ec,
};

static void LeviathanMinigameEnemy_Mode0(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Mode1(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Mode2(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Mode3(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Mode4(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Mode5(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Mode6(LeviathanMinigameEnemy* p);

static const LeviathanMinigameEnemyFunc sLeviathanMinigameEnemyUpdates2[7] = {
    LeviathanMinigameEnemy_Mode0,
    LeviathanMinigameEnemy_Mode1,
    LeviathanMinigameEnemy_Mode2,
    LeviathanMinigameEnemy_Mode3,
    LeviathanMinigameEnemy_Mode4,
    LeviathanMinigameEnemy_Mode5,
    LeviathanMinigameEnemy_Mode6,
};

static void LeviathanMinigameEnemy_Death0(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Death1(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Death2(LeviathanMinigameEnemy* p);
static void LeviathanMinigameEnemy_Death3(LeviathanMinigameEnemy* p);

static const LeviathanMinigameEnemyFunc sLeviathanMinigameEnemyDeads[4] = {
    LeviathanMinigameEnemy_Death0,
    LeviathanMinigameEnemy_Death1,
    LeviathanMinigameEnemy_Death2,
    LeviathanMinigameEnemy_Death3,
};

static const HitboxDef sLeviathanMinigameEnemyHitboxDefs[6] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(6), PIXEL(1), PIXEL(20), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(1), -PIXEL(8), PIXEL(12), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(4), PIXEL(1), PIXEL(33), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(11), PIXEL(11)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(2), -PIXEL(2), PIXEL(18), PIXEL(16)},
     },
};  // 0x0836A6D4

static const u8 sLeviathanMinigameEnemyDeathKinds[6] = {0, 1, 2, 2, 3, 3};

static const u8 sLeviathanMinigameEnemyInitModes[8] = {0, 1, 2, 3, 4, 5, 6, 0};

static const MotionID sLeviathanMinigameEnemyMotions[12] = {
    MOTION(OM024_SHARKSEAL_X, 0),
    MOTION(OM053_SHELLUNO, 1),
    MOTION(OM240_SEA_BREAM, 0),
    MOTION(OM239_ANGEL_FISH, 0),
    MOTION(OM241_CRAB, 1),
    MOTION(OM242_FISH_SCHOOL, 0),
    MOTION(OM024_SHARKSEAL_X, 4),
    MOTION(OM024_SHARKSEAL_X, 5),
    MOTION(OM024_SHARKSEAL_X, 5),
    MOTION(OM053_SHELLUNO, 6),
    MOTION(OM053_SHELLUNO, 7),
    MOTION(OM053_SHELLUNO, 8),
};  // 0x0836A772

// 倒した位置に, 増減した秒数とコンボ数 (combo が -1 なら MISS) を出す
static void CreateLeviathanMinigameTimePopup(s32 x, s32 y, s32 combo, s32 sec) {
  LeviathanMinigameEnemy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_LEVIATHAN_MG);
    p->work[0] = LVMG_TIME_POPUP;
    p->pos.x = x, p->pos.y = y;
    UNK_COORD(p)->y = combo;
    VELOCITY(p)->x = sec;
  }
}

// 画面の左端 (side が 0) か右端 (1) から kind の敵を出す
void CreateLeviathanMinigameEnemy(LeviathanMinigameState* s, s32 y, u8 side, u8 kind) {
  LeviathanMinigameEnemy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_LEVIATHAN_MG);
    p->work[0] = kind;
    p->pos.x = side * PIXEL(304) + PIXEL(208), p->pos.y = y;
    p->work[2] = side;
    p->owner = (Entity*)s;
  }
}

// 海底の左か右 (side) にカニを出す
Entity* CreateLeviathanMinigameCrab(LeviathanMinigameState* s, u8 side) {
  LeviathanMinigameEnemy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_LEVIATHAN_MG);
    p->work[0] = LVMG_CRAB;
    p->pos.x = PIXEL(360), p->pos.y = PIXEL(1040);
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    // IDIOM(plus-minus-n)
    p->pos.x += -PIXEL(152) + side * PIXEL(304);
    p->work[2] = side;
    p->owner = (Entity*)s;
  }
  return (Entity*)p;
}

static void LeviathanMinigameEnemy_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// 突かれたら, 全体の動きを少し止めて, 種類ごとの倒れ方で Die を呼ぶ
static bool8 LeviathanMinigameEnemy_TryKill(LeviathanMinigameEnemy* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    ((LeviathanMinigameState*)p->owner)->hitStop = 10;
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = sLeviathanMinigameEnemyDeathKinds[p->work[0]];
    LeviathanMinigameEnemy_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void LeviathanMinigameEnemy_Init(LeviathanMinigameEnemy* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sLeviathanMinigameEnemyInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] != LVMG_TIME_POPUP) {
    SetSpriteAnimation(p, sLeviathanMinigameEnemyMotions[p->work[0]]);
  }
  UpdateSpriteAnimation(p);
  INIT_BODY(p, sLeviathanMinigameEnemyHitboxDefs, 1, LeviathanMinigameEnemy_OnHit);
  LeviathanMinigameEnemy_Update(p);
}

static void LeviathanMinigameEnemy_Update(LeviathanMinigameEnemy* p) {
  if (!LeviathanMinigameEnemy_TryKill(p)) {
    (sLeviathanMinigameEnemyUpdates1[p->mode[1]])(p);
    (sLeviathanMinigameEnemyUpdates2[p->mode[1]])(p);
  }
}

static void LeviathanMinigameEnemy_Die(LeviathanMinigameEnemy* p) { (sLeviathanMinigameEnemyDeads[p->mode[1]])(p); }

static void nop_0809a1ec(LeviathanMinigameEnemy* _) { return; }

// シャークシールX, 出てきた側から反対側へ上下に揺れながら泳ぎ, 逃がしたらコンボを切って消える
static void LeviathanMinigameEnemy_Mode0(LeviathanMinigameEnemy* p) {
  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  if (s->hitStop != 0) {
    Hitbox_SetDefs(&p->body, &sLeviathanMinigameEnemyHitboxDefs[0]);
    return;
  }
  Hitbox_SetDefs(&p->body, &sLeviathanMinigameEnemyHitboxDefs[1]);
  switch (p->mode[2]) {
    case 0: {
      p->palID = 1;
      SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 0));
      SET_FACING(p, p->work[2] ^ 1);
      SET_DX_BY_SIDE(p, PIXEL(1.375), -PIXEL(1.375));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += SIN(p->work[3]) / 2;
      p->work[3] += 4;
      UpdateSpriteAnimation(p);
      if ((p->pos.x < PIXEL(208)) || (p->pos.x > PIXEL(512))) {
        s->combo = 0;
        s->shellCombo = 0;
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// メカ貝, 海底を跳ねながら出てきた側から反対側へ進み, 逃がしたらコンボを切って消える
static void LeviathanMinigameEnemy_Mode1(LeviathanMinigameEnemy* p) {
  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  if (s->hitStop != 0) {
    Hitbox_SetDefs(&p->body, &sLeviathanMinigameEnemyHitboxDefs[0]);
    return;
  }
  Hitbox_SetDefs(&p->body, &sLeviathanMinigameEnemyHitboxDefs[2]);
  switch (p->mode[2]) {
    case 0: {
      p->palID = 1;
      SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 1));
      SET_FACING(p, p->work[2]);
      SET_DX_BY_SIDE(p, PIXEL(2), -PIXEL(1));
      VELOCITY(p)->y = -PIXEL(1.25);
      p->work[3] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      if (--p->work[3] == 0) {
        p->work[3] = RANDOM(gRng) % 30 + 30;
        SetSpriteAnimation(p, MOTION(OM053_SHELLUNO, 1));
      }
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.993));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy < 0) {
        p->pos.y += dy;
      }
      VELOCITY(p)->y += PIXEL(0.0625);
      UpdateSpriteAnimation(p);
      // 跳ねるコマに来たら, また跳ねる
      if ((p->motion).cmdIdx == 2) {
        VELOCITY(p)->y = -PIXEL(1.25);
        SET_DX_BY_SIDE(p, PIXEL(2), -PIXEL(1));
      }
      if ((p->pos.x < PIXEL(208)) || (p->pos.x > PIXEL(512))) {
        s->combo = 0;
        s->shellCombo = 0;
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// タイ, 出てきた側から反対側へ上下に揺れながら泳ぎ, 画面の外に出たら消える
static void LeviathanMinigameEnemy_Mode2(LeviathanMinigameEnemy* p) {
  if (((LeviathanMinigameState*)p->owner)->hitStop != 0) {
    Hitbox_SetDefs(&p->body, &sLeviathanMinigameEnemyHitboxDefs[0]);
    return;
  }
  Hitbox_SetDefs(&p->body, &sLeviathanMinigameEnemyHitboxDefs[3]);
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM240_SEA_BREAM, 0));
      SET_FACING(p, p->work[2] ^ 1);
      SET_DX_BY_SIDE(p, PIXEL(1.375), -PIXEL(1.375));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += SIN(p->work[3]) / 2;
      p->work[3] += 3;
      UpdateSpriteAnimation(p);
      if ((p->pos.x < PIXEL(208)) || (p->pos.x > PIXEL(512))) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// エンゼルフィッシュ, 出てきた側から反対側へ上下に揺れながら泳ぎ, 画面の外に出たら消える
static void LeviathanMinigameEnemy_Mode3(LeviathanMinigameEnemy* p) {
  if (((LeviathanMinigameState*)p->owner)->hitStop != 0) {
    Hitbox_SetDefs(&p->body, &sLeviathanMinigameEnemyHitboxDefs[0]);
    return;
  }
  Hitbox_SetDefs(&p->body, &sLeviathanMinigameEnemyHitboxDefs[4]);
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM239_ANGEL_FISH, 0));
      SET_FACING(p, p->work[2] ^ 1);
      SET_DX_BY_SIDE(p, PIXEL(0.875), -PIXEL(0.875));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += SIN(p->work[3]) / 4;
      p->work[3] += 3;
      UpdateSpriteAnimation(p);
      if ((p->pos.x < PIXEL(208)) || (p->pos.x > PIXEL(512))) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// カニ, 海底で立ち止まっては左右どちらかへ歩くのを繰り返し, 画面の外に出たら消える
static void LeviathanMinigameEnemy_Mode4(LeviathanMinigameEnemy* p) {
  if (((LeviathanMinigameState*)p->owner)->hitStop != 0) {
    Hitbox_SetDefs(&p->body, &sLeviathanMinigameEnemyHitboxDefs[0]);
    return;
  }
  Hitbox_SetDefs(&p->body, &sLeviathanMinigameEnemyHitboxDefs[5]);
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM241_CRAB, 0));
      p->work[2] = 30;
      p->work[2] = RANDOM(gRng) % 30 + 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 30;
      p->work[2] = RANDOM(gRng) % 30 + 30;
      // たまに速く歩く
      if ((RANDOM(gRng) & 0x1F) == 0) {
        // IDIOM(plus-minus-n)
        VELOCITY(p)->x = (RANDOM(gRng) & 1) * PIXEL(4) - PIXEL(2);
      } else {
        VELOCITY(p)->x = RandomLeftSpeed(-PIXEL(0.5)) * (1 - (RANDOM(gRng) & 1) * 2);
      }
      SET_FACING(p, VELOCITY(p)->x > 0);
      SetSpriteAnimation(p, MOTION(OM241_CRAB, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      if (--p->work[2] == 0) {
        p->mode[2] = 0;
      }
      if ((p->pos.x < PIXEL(208)) || (p->pos.x > PIXEL(512))) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 魚の群れ, 出てきた側から反対側へまっすぐ泳ぎ, 画面の外に出たら消える
static void LeviathanMinigameEnemy_Mode5(LeviathanMinigameEnemy* p) {
  if (((LeviathanMinigameState*)p->owner)->hitStop == 0) {
    switch (p->mode[2]) {
      case 0: {
        p->renderPrio = 25;
        VELOCITY(p)->x = RandomLeftSpeed(-PIXEL(0.5)) * (1 - (p->work[2] ^ 1) * 2);
        SET_FACING(p, VELOCITY(p)->x > 0);
        SetSpriteAnimation(p, MOTION(OM242_FISH_SCHOOL, 0));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        p->pos.x += VELOCITY(p)->x;
        if ((p->pos.x < PIXEL(208)) || (p->pos.x > PIXEL(512))) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
        }
        UpdateSpriteAnimation(p);
        break;
      }
    }
  }
}

// 敵の位置の近くに MISS と減った秒数を出す
static void RenderTask_LeviathanMinigameMiss(Sprite* s, Viewport* vp) {
  LeviathanMinigameEnemy* p = (LeviathanMinigameEnemy*)s->sprites;
  s32 x = (p->pos.x - (vp->topLeft).x) >> 8;
  s32 y = (p->pos.y - (vp->topLeft).y) >> 8;
  x -= 16;
  x /= 8;
  if (x < 0) {
    x = 0;
  } else if (x + 4 > 30) {
    x = 26;
  }
  y += 16;
  y /= 8;
  if (y < 1) {
    y = 1;
  } else if (y > 17) {
    y = 17;
  }
  TextPrinter_PrintJIS(sLeviathanMinigameMissLabel, x, y);
  TextPrinter_PrintJIS(sLeviathanMinigameSecLabel, x + 2, y + 1);
  TextPrinter_PrintMinigameScore(VELOCITY(p)->x, x, y + 1);
}

// 倒した敵の位置の近くに, 2 以上ならコンボ数と, 増えた秒数を出す
static void RenderTask_LeviathanMinigameBonus(Sprite* s, Viewport* vp) {
  LeviathanMinigameEnemy* p = (LeviathanMinigameEnemy*)s->sprites;
  s32 x = (p->pos.x - (vp->topLeft).x) >> 8;
  s32 y = (p->pos.y - (vp->topLeft).y) >> 8;
  x -= 16;
  x /= 8;
  if (x - p->work[3] + 1 < 0) {
    x = p->work[3] - 1;
  } else if (x + 7 > 30) {
    x = 23;
  }
  y += 16;
  y /= 8;
  if (y < 1) {
    y = 1;
  } else if (y > 17) {
    y = 17;
  }
  if (UNK_COORD(p)->y > 1) {
    TextPrinter_PrintMinigameScore(UNK_COORD(p)->y, x, y);
    TextPrinter_PrintJIS(sLeviathanMinigameComboLabel, x + 2, y);
  }
  TextPrinter_PrintJIS(sLeviathanMinigamePlusSecLabel, x, y + 1);
  TextPrinter_PrintMinigameScore(VELOCITY(p)->x, x + 1, y + 1);
}

// 増えた秒数 (combo が -1 なら MISS) を 30 フレーム出したあと, 点滅させてから消える
static void LeviathanMinigameEnemy_Mode6(LeviathanMinigameEnemy* p) {
  switch (p->mode[2]) {
    case 0: {
      if (UNK_COORD(p)->y == -1) {
        SetTaskCallback((void*)&p->spr, RenderTask_LeviathanMinigameMiss);
        (p->spr).sprites = (void*)p;
        p->flags &= ~USE_COMMON_OAM_RENDERER;
      } else {
        s32 n;
        SetTaskCallback((void*)&p->spr, RenderTask_LeviathanMinigameBonus);
        (p->spr).sprites = (void*)p;
        p->flags &= ~USE_COMMON_OAM_RENDERER;
        // コンボ数の桁数
        p->work[3] = 0;
        n = UNK_COORD(p)->y;
        while (n != 0) {
          n /= 10;
          p->work[3]++;
        }
      }
      UNK_COORD(p)->x = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--UNK_COORD(p)->x == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UNK_COORD(p)->x = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--UNK_COORD(p)->x & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (UNK_COORD(p)->x == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// メカニロイドを倒したら, 1 秒とコンボを増やして得点を足し, 煙と破片を出して消える
static void LeviathanMinigameEnemy_Death0(LeviathanMinigameEnemy* p) {
  Coords32 c;
  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  if (!s->timeUp) {
    s32 n;
    s->timeLeft += 60;
    s->streak++;
    s->combo++;
    s->shellCombo++;
    CreateLeviathanMinigameTimePopup(p->pos.x, p->pos.y, s->combo, 1);
    // コンボに応じて得点を 4 倍まで増やす
    n = s->combo;
    n++;
    if (n > 4) {
      n = 4;
    }
    s->score += s->streak * n;
  }
  EXIT_BODY(p);
  c.x = p->pos.x;
  c.y = p->pos.y;
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_UNK_31);
  FUN_080b822c((Enemy*)p, &c, (MotionID*)&sLeviathanMinigameEnemyMotions[6], 3, 1);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// メカ貝を倒したら, 5 秒とコンボを増やして得点を足し, 煙と破片を出して消える
static void LeviathanMinigameEnemy_Death1(LeviathanMinigameEnemy* p) {
  Coords32 c;
  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  if (!s->timeUp) {
    s->timeLeft += 300;
    s->streak++;
    s->combo++;
    s->shellCombo++;
    CreateLeviathanMinigameTimePopup(p->pos.x, p->pos.y, s->combo, 5);
    s->score += s->streak * 5;
  }
  EXIT_BODY(p);
  c.x = p->pos.x;
  c.y = p->pos.y;
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_UNK_31);
  FUN_080b822c((Enemy*)p, &c, (MotionID*)&sLeviathanMinigameEnemyMotions[9], 3, 1);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 泳ぐ生き物を突いたら, コンボを切って 5 秒減らし, 点滅しながら沈んでから消える
static void LeviathanMinigameEnemy_Death2(LeviathanMinigameEnemy* p) {
  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      if (!s->timeUp) {
        s->streak = 0;
        s->combo = 0;
        s->shellCombo = 0;
        CreateLeviathanMinigameTimePopup(p->pos.x, p->pos.y, -1, -5);
        s->timeLeft -= 300;
      }
      EXIT_BODY(p);
      VELOCITY(p)->y = 0;
      p->work[2] = 24;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      if (p->work[3] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (s->hitStop == 0) {
        if (--p->work[2] == 0) {
          SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        }
        p->pos.x += VELOCITY(p)->x;
        VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.97));
        p->pos.y += VELOCITY(p)->y;
        VELOCITY(p)->y += PIXEL(0.0625);
      }
      break;
    }
  }
}

// 生き物を突いたら, コンボを切って 5 秒減らし, 点滅してから消える
static void LeviathanMinigameEnemy_Death3(LeviathanMinigameEnemy* p) {
  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      if (!s->timeUp) {
        s->streak = 0;
        s->combo = 0;
        s->shellCombo = 0;
        CreateLeviathanMinigameTimePopup(p->pos.x, p->pos.y, -1, -5);
        s->timeLeft -= 300;
      }
      EXIT_BODY(p);
      p->work[2] = 24;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      if (p->work[3] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (s->hitStop == 0) {
        if (--p->work[2] == 0) {
          SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        }
      }
      break;
    }
  }
}
