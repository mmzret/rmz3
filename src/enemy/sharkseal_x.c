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
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/bubble.h"
#include "world.h"

typedef struct SharksealX {
  HITBOX_ENTITY_HDR;
  // props (16bytes, offset: 0xB4..)
  s32 x_b4;        // 0xB4
  s32 unk_b8;      // 0xB8
  u8 xflip_bc;     // 0xBC
  bool8 inAir;     // 0xBD, 水面から跳び出しているか
  u8 frozenMode;   // 0xBE, 凍ったときの mode[1]
  u8 unk_bf;       // 0xBF
  Entity* unk_c0;  // 0xC0
} SharksealX;
static_assert(sizeof(SharksealX) == sizeof(Enemy));

typedef bool32 (*SharksealXBoolFunc)(SharksealX*);
typedef void (*SharksealXFunc)(SharksealX*);

static const HitboxDef sSharksealXHitboxDefs[];
static const Coords32 sSharksealXElementCoord;
static const SharksealXBoolFunc sSharksealXUpdates1[8];
static const SharksealXFunc sSharksealXUpdates2[8];
bool32 nop_080711d4(SharksealX*);
void* CreateSharksealXDebrisBody(Coords32* c, u8 kind);
Entity* CreateSharksealXDebrisParts(Coords32* c, u8 kind, MotionID m, u32 val);

static bool32 SharksealX_ApplyElementHit(SharksealX* p);
SharksealX* SharksealX_ForceWaterLanding(SharksealX* p);

static void SharksealX_Init(SharksealX* p);
void SharksealX_Update(SharksealX* p);
void SharksealX_Die(SharksealX* p);

const EnemyRoutine gSharksealXRoutine = {
    [ENTITY_INIT] = (void*)SharksealX_Init,
    [ENTITY_UPDATE] = (void*)SharksealX_Update,
    [ENTITY_DIE] = (void*)SharksealX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x08070028
static SharksealX* Unused_CreateSharksealX(Coords32* c, u8 kind) {
  SharksealX* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_SHARKSEAL_X);
    p->pos = *c, p->work[0] = kind;
  }
  return p;
}

static void SharksealX_OnHit(HitboxBody* body, Coords32* c1, Coords32* _);

static void SharksealX_Init(SharksealX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (FLAG(gSystemSaveData.flags, MOD_121) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sSharksealXHitboxDefs, 10, NULL);
  } else {
    INIT_BODY(p, sSharksealXHitboxDefs, 6, NULL);
  }
  HitboxBody_SetOnHit(SharksealX_OnHit, &p->body);

  if (gWorld.sea > p->pos.y) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->x_b4 = p->pos.x;
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->unk_c0 = NULL;
  p->inAir = 0;
  p->x_b4 = p->pos.x;
  UNK_COORD(p)->y = p->pos.y;
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->xflip_bc = FALSE;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 0));
    UpdateSpriteAnimation(p);
  }
  p->unk_bf = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  SharksealX_Update(p);
}

// 倒されたら ENTITY_DIE, 凍ったらモードを覚えて止まり, 水面より上に跳び出している間は落ちて, 水に戻ったら mode 1 からやり直す
void SharksealX_Update(SharksealX* p) {
  s32 sea;
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    SharksealX_Die(p);
    return;
  }
  nop_080711d4(p);
  (sSharksealXUpdates1[p->mode[1]])(p);
  SharksealX_ApplyElementHit(p);
  if (p->mode[1] != 5 && p->mode[1] != 7 && IsFrozen(p)) {
    p->frozenMode = p->mode[1];
    return;
  }
  sea = gWorld.sea;
  if (sea > p->pos.y + PIXEL(8)) {
    if (!p->inAir) {
      SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 0));
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y = 0;
    }
    p->inAir = TRUE;
    VELOCITY(p)->y += 32;
    if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
    p->pos.y += VELOCITY(p)->y;
    return;
  }
  if (p->inAir == TRUE) p->mode[1] = 1, p->mode[2] = 0;
  p->inAir = FALSE;
  (sSharksealXUpdates2[p->mode[1]])(p);
}

// 倒されたとき, 斬られていれば体を落として泡を出し, 水底に着くか 60 フレームたつと爆発する, そうでなければすぐ爆発して泡と破片を出す
void SharksealX_Die(SharksealX* p) {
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
      SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 3));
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
      p->mode[2]++;
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 3));
      UpdateSpriteAnimation(p);
      p->work[3] = 0;
      VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateSharksealXDebrisBody(&c, p->xflip_bc);
      if (p->unk_bf == 0xFF) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else if (p->unk_bf == 0xFE) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      } else if (pZero2->pos.x > p->pos.x) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      }
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 15) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 15) - 8);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 15) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 15) - 8);
      CreateBubble(c.x, c.y, 0);
      TryDropItem(3, &p->pos);
      p->work[2] = 60;
      p->mode[2]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 8;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(8);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        {
          Coords32 c2;
          u32 n = RANDOM(gRng) & 3;
          c2.x = p->pos.x, c2.y = p->pos.y;
          CreateSharksealXDebrisParts(&c2, p->xflip_bc, MOTION(OM024_SHARKSEAL_X, 4), n);
          CreateSharksealXDebrisParts(&c2, p->xflip_bc, MOTION(OM024_SHARKSEAL_X, 5), n);
          CreateSharksealXDebrisParts(&c2, p->xflip_bc, MOTION(OM024_SHARKSEAL_X, 5), n);
        }
        PlaySound(SE_UNK_31);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        PlaySound(SE_UNK_31);
        {
          Coords32 c2;
          u32 n = RANDOM(gRng) & 3;
          c2.x = p->pos.x, c2.y = p->pos.y;
          CreateSharksealXDebrisParts(&c2, p->xflip_bc, MOTION(OM024_SHARKSEAL_X, 4), n);
          CreateSharksealXDebrisParts(&c2, p->xflip_bc, MOTION(OM024_SHARKSEAL_X, 5), n);
          CreateSharksealXDebrisParts(&c2, p->xflip_bc, MOTION(OM024_SHARKSEAL_X, 5), n);
        }
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
    case 11: {
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(8);
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      PlaySound(SE_UNK_31);
      TryDropItem(3, &p->pos);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 15) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 15) - 8);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 15) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 15) - 8);
      CreateBubble(c.x, c.y, 0);
      {
        Coords32 c2;
        u32 n = RANDOM(gRng) & 3;
        c2.x = p->pos.x, c2.y = p->pos.y;
        CreateSharksealXDebrisParts(&c2, p->xflip_bc, MOTION(OM024_SHARKSEAL_X, 4), n);
        CreateSharksealXDebrisParts(&c2, p->xflip_bc, MOTION(OM024_SHARKSEAL_X, 5), n);
        CreateSharksealXDebrisParts(&c2, p->xflip_bc, MOTION(OM024_SHARKSEAL_X, 5), n);
      }
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

bool32 FUN_080707d0(SharksealX* p) { return TRUE; }

void SharksealX_Mode0(SharksealX* p) {}

bool32 FUN_080707d8(SharksealX* p) { return TRUE; }

// 水面でゼロの方を向いて上下に揺れながら浮かび, ゼロが前 128px 以内に来たら mode 2 に移る
// 保留: 命令は一致, p と mode[2] の値のレジスタ (原典は p が r5, mode[2] が r4) が入れ替わるだけ, 向きを三項 / 比較の式 / 比較の左右入れ替え, 0 の代入をカンマでつなぐのは試済
NON_MATCH void SharksealX_Mode1(SharksealX* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 0));
      if (p->pos.x > pZero2->pos.x) {
        p->xflip_bc = FALSE;
      } else {
        p->xflip_bc = TRUE;
      }
      SET_FACING(p, p->xflip_bc);
      p->unk_b8 = 0;
      p->work[2] = 0;
      VELOCITY(p)->y = p->pos.y;
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2] += 2;
      p->pos.y = VELOCITY(p)->y + SIN(p->work[2]) * 8;
      SharksealX_ForceWaterLanding(p);
      if (((p->xflip_bc == FALSE) ? p->pos.x - pZero2->pos.x : pZero2->pos.x - p->pos.x) < PIXEL(128)) {
        VELOCITY(p)->y = 0;
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/SharksealX_Mode1.inc");
#endif
}

bool32 FUN_080708dc(SharksealX* p) { return TRUE; }

void SharksealX_Mode2(SharksealX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 0));
      Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[0]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      SET_FACING(p, p->xflip_bc);
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += PIXEL(0.125);
      if (VELOCITY(p)->y > PIXEL(1)) VELOCITY(p)->y = PIXEL(1);
      p->pos.y += VELOCITY(p)->y;
      SharksealX_ForceWaterLanding(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_08070990(SharksealX* p) { return TRUE; }

// ゼロの高さへ寄りながら向いている方へ泳ぎ, ゼロを追い越すか 288px 進んだら止まり, 噛みつく構えを 2 回くり返して向きを変える
void SharksealX_Mode3(SharksealX* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 0));
      Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[0]);
      SET_FACING(p, p->xflip_bc);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->pos.y > pZero2->pos.y - PIXEL(20)) {
        if (VELOCITY(p)->y < 0) VELOCITY(p)->y = 0;
        VELOCITY(p)->y += Q8_MUL_FLOOR(PIXEL(1) - VELOCITY(p)->y, Q8(0.16));
        p->pos.y -= VELOCITY(p)->y;
      } else {
        if (VELOCITY(p)->y > 0) VELOCITY(p)->y = 0;
        VELOCITY(p)->y += Q8_MUL_FLOOR(-PIXEL(1) - VELOCITY(p)->y, Q8(0.16));
        p->pos.y -= VELOCITY(p)->y;
      }
      if (!p->xflip_bc) {
        VELOCITY(p)->x -= PIXEL(2);
        if (VELOCITY(p)->x < -PIXEL(2)) VELOCITY(p)->x = -PIXEL(2);
      } else {
        VELOCITY(p)->x += PIXEL(2);
        if (VELOCITY(p)->x > PIXEL(2)) VELOCITY(p)->x = PIXEL(2);
      }
      p->pos.x += VELOCITY(p)->x;
      p->unk_b8 += VELOCITY(p)->x;
      SharksealX_ForceWaterLanding(p);
      if (!p->xflip_bc) {
        if (pZero2->pos.x > p->pos.x) p->mode[2]++;
      } else {
        if (pZero2->pos.x < p->pos.x) p->mode[2]++;
      }
      if (abs(p->unk_b8) > PIXEL(288)) p->mode[1] = 4, p->mode[2] = 0;
      break;
    }
    case 2: {
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.063));
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.043));
      p->pos.x += VELOCITY(p)->x;
      if (p->pos.y > pZero2->pos.y - PIXEL(20)) {
        p->pos.y -= VELOCITY(p)->y;
      } else {
        p->pos.y -= VELOCITY(p)->y;
      }
      SharksealX_ForceWaterLanding(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 1));
      Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[2]);
      p->work[2] = 12;
      p->work[3] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.063));
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.043));
      p->pos.x += VELOCITY(p)->x;
      if (p->pos.y > pZero2->pos.y - PIXEL(20)) {
        p->pos.y -= VELOCITY(p)->y;
      } else {
        p->pos.y -= VELOCITY(p)->y;
      }
      SharksealX_ForceWaterLanding(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->work[2] = 12;
        if (p->work[3] != 0) {
          if (--p->work[3] == 0) {
            p->mode[2] = 0;
            break;
          }
          p->xflip_bc ^= 1;
          SET_FACING(p, p->xflip_bc);
          Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[0]);
          SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 6));
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 FUN_08070c68(SharksealX* p) { return TRUE; }

// 置かれた x (x_b4) へ泳いで戻る, 戻る向きとずれていれば噛みつく構えをしてから向きを変え, 戻る途中でゼロが前 128px 以内に来たら mode 2 に移る
void SharksealX_Mode4(SharksealX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 0));
      Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[0]);
      VELOCITY(p)->y = 0;
      VELOCITY(p)->x = 0;
      if (p->x_b4 < p->pos.x) {
        UNK_COORD(p)->x = -32;
        if (p->xflip_bc == TRUE) {
          p->mode[3] = TRUE;
        } else {
          p->mode[3] = FALSE;
        }
      } else {
        VELOCITY(p)->x = 0;
        UNK_COORD(p)->x = 32;
        if (p->xflip_bc == FALSE) {
          p->mode[3] = TRUE;
        } else {
          p->mode[3] = FALSE;
        }
      }
      VELOCITY(p)->y = p->pos.y;
      p->work[2] = 40;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 sy = SIN(p->work[3]) * 6;
      p->work[3] += 4;
      p->pos.y = VELOCITY(p)->y + sy;
      SharksealX_ForceWaterLanding(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        if (p->mode[3] == TRUE) {
          p->mode[2] += 2;
        } else {
          p->mode[2]++;
        }
      }
      break;
    }
    case 2: {
      SET_FACING(p, p->xflip_bc);
      p->mode[2] = 10;
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 1));
      Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[2]);
      p->work[2] = 12;
      p->work[3] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      SharksealX_ForceWaterLanding(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->work[2] = 12;
        if (p->work[3] != 0) {
          if (--p->work[3] == 0) {
            p->mode[2] = 10;
            break;
          }
          p->xflip_bc ^= 1;
          SET_FACING(p, p->xflip_bc);
          Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[0]);
          SetSpriteAnimation(p, MOTION(OM024_SHARKSEAL_X, 6));
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 10: {
      s32 speed;
      VELOCITY(p)->x += UNK_COORD(p)->x;
      if (VELOCITY(p)->x > PIXEL(2)) {
        VELOCITY(p)->x = PIXEL(2);
      } else if (VELOCITY(p)->x < -PIXEL(2)) {
        VELOCITY(p)->x = -PIXEL(2);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += (p->pos.y > UNK_COORD(p)->y) ? -PIXEL(1) : PIXEL(1);
      SharksealX_ForceWaterLanding(p);
      speed = abs(VELOCITY(p)->x);
      if (((p->pos.x - p->x_b4 > 0) ? p->pos.x - p->x_b4 : p->x_b4 - p->pos.x) <= speed) {
        p->mode[1] = 1, p->mode[2] = 0;
      } else if (((p->pos.x - p->x_b4 > 0) ? p->pos.x - p->x_b4 : p->x_b4 - p->pos.x) <= PIXEL(160)) {
        s32 dz = (p->xflip_bc == FALSE) ? p->pos.x - pZero2->pos.x : pZero2->pos.x - p->pos.x;
        if (dz < PIXEL(128)) {
          p->unk_b8 = (p->pos.x - p->x_b4 > 0) ? p->pos.x - p->x_b4 : p->x_b4 - p->pos.x;
          p->mode[1] = 2, p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 FUN_08070f3c(SharksealX* p) { return TRUE; }

void SharksealX_Mode5(SharksealX* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[4]);
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->unk_c0)) {
    Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[0]);
    p->unk_c0 = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

bool32 FUN_08070f8c(SharksealX* p) { return TRUE; }

void SharksealX_Mode6(SharksealX* p) {}

bool32 FUN_08070f94(SharksealX* p) { return TRUE; }

bool32 FUN_080707d0(SharksealX* p);
bool32 FUN_080707d8(SharksealX* p);
bool32 FUN_080708dc(SharksealX* p);
bool32 FUN_08070990(SharksealX* p);
bool32 FUN_08070c68(SharksealX* p);
bool32 FUN_08070f3c(SharksealX* p);
bool32 FUN_08070f8c(SharksealX* p);
bool32 FUN_08070f94(SharksealX* p);

static const SharksealXBoolFunc sSharksealXUpdates1[8] = {
    FUN_080707d0,
    FUN_080707d8,
    FUN_080708dc,
    FUN_08070990,
    FUN_08070c68,
    FUN_08070f3c,
    FUN_08070f8c,
    FUN_08070f94,
};  // 0x08366A04

void SharksealX_Mode0(SharksealX* p);
void SharksealX_Mode1(SharksealX* p);
void SharksealX_Mode2(SharksealX* p);
void SharksealX_Mode3(SharksealX* p);
void SharksealX_Mode4(SharksealX* p);
void SharksealX_Mode5(SharksealX* p);
void SharksealX_Mode6(SharksealX* p);
void SharksealX_Mode7(SharksealX* p);

static const SharksealXFunc sSharksealXUpdates2[8] = {
    SharksealX_Mode0,
    SharksealX_Mode1,
    SharksealX_Mode2,
    SharksealX_Mode3,
    SharksealX_Mode4,
    SharksealX_Mode5,
    SharksealX_Mode6,
    SharksealX_Mode7,
};  // 0x08366A24

// 属性エフェクトが付いている間は落ちて床から 16px 上に止まり, エフェクトが消えたら mode 1 に戻る
void SharksealX_Mode7(SharksealX* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[4]);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y + VELOCITY(p)->y + PIXEL(16))) {
        VELOCITY(p)->y = 0;
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(16);
      } else {
        p->pos.y += VELOCITY(p)->y;
      }
    }
  }
  if (Element_IsEffectDone(p->unk_c0)) {
    Hitbox_SetDefs(&p->body, &sSharksealXHitboxDefs[0]);
    p->unk_c0 = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

// 攻撃を受けたら, 炎なら泡を 5 つ出すだけ, それ以外は属性エフェクトを付けて雷なら mode 5, 氷なら mode 7 に移る
static bool32 SharksealX_ApplyElementHit(SharksealX* p) {
  if (p->unk_c0 == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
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
    } else {
      p->unk_c0 = (void*)Element_ApplyEffect(0, (HitboxEntity*)p, &sSharksealXElementCoord);
      if (p->unk_c0 != NULL) {
        if ((p->body).hitElement == ELEMENT_THUNDER) {
          p->mode[1] = 5, p->mode[2] = 0;
        } else if ((p->body).hitElement == ELEMENT_ICE) {
          p->mode[1] = 7, p->mode[2] = 0;
        }
      }
    }
  }
  return TRUE;
}

bool32 nop_080711d4(SharksealX* _) { return TRUE; }

// 0x080711D8
static void SharksealX_OnHit(HitboxBody* body, Coords32* c1, Coords32* _) {
  const u8 atktype = (body->opponent)->hitDef->attr.atk.type;
  if ((atktype == ATK_SHIELD_BOOMERANG) || (atktype == ATK_UNK14) || (atktype == ATK_UNK15)) {
    SharksealX* p = (SharksealX*)body->owner;
    if ((p->body).status & BODY_STATUS_DEAD) {
      if (p->pos.x < c1->x) {
        p->unk_bf = 0xFF;
      } else {
        p->unk_bf = 0xFE;
      }
    }
  }
}

// 0x08071220
SharksealX* SharksealX_ForceWaterLanding(SharksealX* p) {
  if (gWorld.sea > p->pos.y) {
    p->pos.y = gWorld.sea;
  }
}

static const HitboxDef sSharksealXHitboxDefs[5] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(5), PIXEL(0), PIXEL(30), PIXEL(9)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(5), PIXEL(0), PIXEL(32), PIXEL(11)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(4), PIXEL(1), PIXEL(18), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {-PIXEL(5), PIXEL(1), PIXEL(18), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(5), PIXEL(0), PIXEL(32), PIXEL(11)},
     },
};  // 0x08366A44

static const Coords32 sSharksealXElementCoord = {PIXEL(0), PIXEL(0)};  // 0x08366ABC
