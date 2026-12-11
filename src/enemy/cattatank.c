#include "camera.h"
#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Cattatank {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[4];       // 0xB4
  u8 xflip;           // 0xB8, 向き (X_FLIP の写し)
  u8 unk_b9;          // 0xB9
  u8 hitSide;         // 0xBA, 倒されたときに投げたシールドブーメランが当たった側, 0xFF: 右, 0xFE: 左
  u8 landCount;       // 0xBB, 着地した回数, work[1] == 1 のときは 2 回着地するまでゼロに反応しない
  Entity* elfx;       // 0xBC, 属性攻撃を受けたときのエフェクト
  u8 hitElement;      // 0xC0, エフェクトの出ている属性, 1: 雷, 2: 氷
  u8 unk_c1[3];       // 0xC1
} Cattatank;
static_assert(sizeof(Cattatank) == sizeof(Enemy));

typedef bool32 (*CattatankBoolFunc)(Cattatank*);
typedef void (*CattatankFunc)(Cattatank*);

static void Cattatank_Init(Cattatank* p);
static void Cattatank_Update(Cattatank* p);
static void Cattatank_Die(Cattatank* p);

const EnemyRoutine gCattatankRoutine = {
    [ENTITY_INIT] = (void*)Cattatank_Init,
    [ENTITY_UPDATE] = (void*)Cattatank_Update,
    [ENTITY_DIE] = (void*)Cattatank_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Cattatank* CreateCattatank(const Coords32* c, u8 kind) {
  Cattatank* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CATTATANK);
    p->pos = *c;
    p->work[0] = kind, p->work[1] = 1;
  }
  return p;
}

static void Cattatank_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);
Entity* CreateCattatankDebrisParts(Coords32* c, u8 n, MotionID m, u32 val);
Entity* CreateCattatankDebrisBody(Coords32* c, u8 n);
static const HitboxDef sCattatankHitboxDefs[18];
static const Coords32 sCattatankElementCoord;

// work[0] で向きを決め, work[1] == 1 ならゼロの方を向いて Mode0 から, そうでなければ Mode1 から動かす
static void Cattatank_Init(Cattatank* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sCattatankHitboxDefs[1], 8, Cattatank_OnHit);
  p->xflip = 0;
  p->elfx = NULL;
  if (p->work[0] == 0) {
    SET_FACING(p, TRUE);
    p->xflip = 1;
  } else {
    SET_FACING(p, FALSE);
    p->xflip = 0;
  }
  if (p->work[1] == 1) {
    if (pZero2->pos.x < p->pos.x) {
      SET_FACING(p, FALSE);
      p->xflip = 0;
    } else {
      SET_FACING(p, TRUE);
      p->xflip = 1;
    }
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  }
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->landCount = 0;
  VELOCITY(p)->x = 0;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 3));
    UpdateSpriteAnimation(p);
  }
  p->hitElement = 0;
  p->hitSide = 0;
  Cattatank_Update(p);
}

bool32 Cattatank_ApplyElementHit(Cattatank* p);

bool32 nop_08099090(Cattatank* p);
bool32 nop_080990d4(Cattatank* p);
bool32 nop_0809925c(Cattatank* p);
bool32 nop_080994e8(Cattatank* p);
bool32 nop_0809973c(Cattatank* p);
bool32 nop_08099950(Cattatank* p);
bool32 nop_08099a94(Cattatank* p);
bool32 nop_08099ce0(Cattatank* p);
bool32 nop_08099d7c(Cattatank* p);
bool32 nop_08099d84(Cattatank* p);

void Cattatank_Mode0(Cattatank* p);
void Cattatank_Mode1(Cattatank* p);
void Cattatank_Mode2(Cattatank* p);
void Cattatank_Mode3(Cattatank* p);
void Cattatank_Mode4(Cattatank* p);
void Cattatank_Mode5(Cattatank* p);
void Cattatank_Mode6(Cattatank* p);
void Cattatank_Mode7(Cattatank* p);
void Cattatank_Mode8(Cattatank* p);
void Cattatank_Mode9(Cattatank* p);

static void Cattatank_Update(Cattatank* p) {
  static const CattatankBoolFunc sCattatankUpdates1[10] = {
      nop_08099090,
      nop_080990d4,
      nop_0809925c,
      nop_080994e8,
      nop_0809973c,
      nop_08099950,
      nop_08099a94,
      nop_08099ce0,
      nop_08099d7c,
      nop_08099d84,
  };

  static const CattatankFunc sCattatankUpdates2[10] = {
      Cattatank_Mode0,
      Cattatank_Mode1,
      Cattatank_Mode2,
      Cattatank_Mode3,
      Cattatank_Mode4,
      Cattatank_Mode5,
      Cattatank_Mode6,
      Cattatank_Mode7,
      Cattatank_Mode8,
      Cattatank_Mode9,
  };

  if ((p->body).status & BODY_STATUS_DEAD) {
    if (p->mode[1] != 6 || IsFrozen(p)) {
      p->mode[3] = 0;
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      Cattatank_Die(p);
      return;
    }
  } else if (Camera_GetDistance(CAM, &p->pos) > 0x3000 && CAM->pos.y + 0x4FFF < p->pos.y + 0x2000 && p->work[1] == 1) {
    p->mode[3] = 1;
    PlaySound(SE_ENEMY_EXPLODE);
    TryDropItem(1, &p->pos);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    p->flags &= ~DISPLAY;
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
    return;
  }
  (sCattatankUpdates1[p->mode[1]])(p);
  Cattatank_ApplyElementHit(p);
  if (p->mode[1] != 6 && p->mode[1] != 7 && p->mode[1] != 9 && IsFrozen(p)) {
    return;
  }
  (sCattatankUpdates2[p->mode[1]])(p);
}

// 画面の下へ外れたら残骸を出して消え, そうでなければ斬られたかで倒れ方を分けて爆発する
// target は画面外判定の y + 0x2000 の定数を sl に残し, 画面外ブロックの X_FLIP 側の x + PIXEL(32) に使う (そのぶん case 11 との cross-jump が減って 4 命令多い), 向きの if の順, n を関数先頭に置く, c2 と n の宣言順は試済
NON_MATCH static void Cattatank_Die(Cattatank* p) {
#ifdef NONMATCHING_C
  Coords32 c;
  if (IS_METTAUR && p->work[1] != 1) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (Camera_GetDistance(CAM, &p->pos) > 0x3000 && CAM->pos.y + 0x4FFF < p->pos.y + 0x2000) {
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    PlaySound(SE_ENEMY_EXPLODE);
    TryDropItem(1, &p->pos);
    if (p->mode[3] == 0) {
      u32 n = RANDOM(gRng) & 3;
      Coords32 c2;
      c2.x = p->pos.x;
      c2.y = p->pos.y;
      CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 15), n);
      CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 14), n);
      CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 16), n);
      CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 14), n);
      if (!(p->flags & X_FLIP)) {
        c2.x = p->pos.x - PIXEL(32);
        c2.y = p->pos.y;
      } else {
        c2.x = p->pos.x + PIXEL(32);
        c2.y = p->pos.y;
      }
      CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 13), n);
    }
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    p->flags &= ~DISPLAY;
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 5));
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
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 5));
      UpdateSpriteAnimation(p);
      p->work[3] = 0;
      VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y;
      if (p->mode[3] == 0) CreateCattatankDebrisBody(&c, p->xflip);
      if (p->xflip == 0) {
        c.x -= PIXEL(8);
        c.y += PIXEL(8);
        VELOCITY(p)->x = PIXEL(0.5);
      } else {
        c.x += PIXEL(8);
        c.y += PIXEL(8);
        VELOCITY(p)->x = -PIXEL(0.5);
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
      TryDropItem(1, &p->pos);
      if (p->mode[3] == 0) {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 15), n);
        CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 16), n);
      }
      VELOCITY(p)->y = -PIXEL(2);
      p->work[2] = 30;
      p->mode[2]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.016));
      p->pos.x += VELOCITY(p)->x;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0 && VELOCITY(p)->y > 0 && Element_IsEffectDone(p->elfx)) {
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      if (p->work[2] == 0 || --p->work[2] == 0) {
        if (Element_IsEffectDone(p->elfx)) {
          c.x = p->pos.x;
          c.y = p->pos.y;
          CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
          PlaySound(SE_ENEMY_EXPLODE);
          if (gScore.enemyCount < 9999) gScore.enemyCount++;
          DropEnemyDisk(p, &p->pos);
          p->flags &= ~DISPLAY;
          SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        }
      }
      break;
    }
    case 11: {
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.016));
      p->pos.x += VELOCITY(p)->x;
      if (Element_IsEffectDone(p->elfx)) {
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        TryDropItem(1, &p->pos);
        if (p->mode[3] == 0) {
          u32 n = RANDOM(gRng) & 3;
          Coords32 c2;
          c2.x = p->pos.x;
          c2.y = p->pos.y;
          CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 15), n);
          CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 14), n);
          CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 16), n);
          CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 14), n);
          if (!(p->flags & X_FLIP)) {
            c2.x = p->pos.x - PIXEL(32);
            c2.y = p->pos.y;
          } else {
            c2.x = p->pos.x + PIXEL(32);
            c2.y = p->pos.y;
          }
          CreateCattatankDebrisParts(&c2, p->xflip, MOTION(OM213_CATTATANK, 13), n);
        }
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Cattatank_Die.inc");
#endif
}

bool32 nop_08099090(Cattatank* _) { return TRUE; }

void Cattatank_Mode0(Cattatank* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      p->work[2] = 50;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0) {
        if (--p->work[2] != 0) break;
      }
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

bool32 nop_080990d4(Cattatank* _) { return TRUE; }

// ゼロの方を向いて落ち, 着地したら少し待って Mode2 に移る
void Cattatank_Mode1(Cattatank* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 3));
      Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[1]);
      if (pZero2->pos.x < p->pos.x) {
        SET_FACING(p, FALSE);
        p->xflip = 0;
      } else {
        SET_FACING(p, TRUE);
        p->xflip = 1;
      }
      VELOCITY(p)->x >>= 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        dy = Collision_PushOutUp(p->pos.x - PIXEL(8), p->pos.y);
      } else {
        dy = Collision_PushOutUp(p->pos.x + PIXEL(8), p->pos.y);
      }
      if (dy != 0) {
        VELOCITY(p)->y = 0;
        p->pos.y += dy;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->landCount++;
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 0));
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

bool32 nop_0809925c(Cattatank* _) { return TRUE; }

// 後ずさりし, ゼロが前に回れば振り返り, ゼロが近ければ Mode4 で攻撃し, 足場がなくなれば Mode1 で落ちる
void Cattatank_Mode2(Cattatank* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 1));
      Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[1]);
      VELOCITY(p)->y = 0;
      if (!(p->flags & X_FLIP)) {
        VELOCITY(p)->x = -PIXEL(0.75);
      } else {
        VELOCITY(p)->x = PIXEL(0.75);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 v;
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        v = Collision_PushOutLeft(p->pos.x + PIXEL(10), p->pos.y);
      } else {
        v = Collision_PushOutRight(p->pos.x - PIXEL(10), p->pos.y);
      }
      if (v != 0) p->pos.x += v;
      if (p->work[1] == 1) {
        if (p->landCount > 1 && p->pos.y >= pZero2->pos.y) {
          if (VELOCITY(p)->x > 0) {
            if (pZero2->pos.x < p->pos.x) p->mode[2] = 10;
          } else {
            if (pZero2->pos.x > p->pos.x) p->mode[2] = 10;
          }
        }
      } else {
        if (VELOCITY(p)->x > 0) {
          if (pZero2->pos.x < p->pos.x) p->mode[2] = 10;
        } else {
          if (pZero2->pos.x > p->pos.x) p->mode[2] = 10;
        }
      }
      if (p->mode[2] != 10) {
        if (p->work[1] == 1) {
          if (p->landCount > 1 && p->pos.y >= pZero2->pos.y) {
            if (((pZero2->pos.x - p->pos.x > 0) ? pZero2->pos.x - p->pos.x : p->pos.x - pZero2->pos.x) < PIXEL(60)) {
              p->mode[1] = 4, p->mode[2] = 0;
            }
          }
        } else {
          if (((pZero2->pos.x - p->pos.x > 0) ? pZero2->pos.x - p->pos.x : p->pos.x - pZero2->pos.x) < PIXEL(60)) {
            p->mode[1] = 4, p->mode[2] = 0;
          }
        }
      }
      if (VELOCITY(p)->x > 0) {
        v = Collision_FindFloorY(p->pos.x - PIXEL(10), p->pos.y);
        if (v != p->pos.y) {
          v = Collision_FindFloorY(p->pos.x + PIXEL(10), p->pos.y);
          if (v != p->pos.y) {
            VELOCITY(p)->y = 0;
            p->mode[1] = 1, p->mode[2] = 0;
          }
        }
      } else {
        v = Collision_FindFloorY(p->pos.x + PIXEL(10), p->pos.y);
        if (v != p->pos.y) {
          v = Collision_FindFloorY(p->pos.x - PIXEL(10), p->pos.y);
          if (v != p->pos.y) {
            VELOCITY(p)->y = 0;
            p->mode[1] = 1, p->mode[2] = 0;
          }
        }
      }
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 17));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 12: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 18));
      if (!(p->flags & X_FLIP)) {
        SET_FACING(p, TRUE);
      } else {
        SET_FACING(p, FALSE);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2] = 0;
      break;
    }
  }
}

bool32 nop_080994e8(Cattatank* _) { return TRUE; }

// 前へ少し歩き, ゼロが前にいれば振り返り, 24 ピクセル歩いたら止まって Mode2 に移る
void Cattatank_Mode3(Cattatank* p) {
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 2));
      Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[1]);
      if (!(p->flags & X_FLIP)) {
        VELOCITY(p)->x = PIXEL(1);
      } else {
        VELOCITY(p)->x = -PIXEL(1);
      }
      VELOCITY(p)->y = 0;
      UNK_COORD(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      s32 dx;
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      UNK_COORD(p)->x += PIXEL(1);
      if (VELOCITY(p)->x > 0) {
        dx = Collision_PushOutLeft(p->pos.x + PIXEL(10), p->pos.y);
      } else {
        dx = Collision_PushOutRight(p->pos.x - PIXEL(10), p->pos.y);
      }
      if (dx != 0) p->pos.x += dx;
      dx = Collision_FindFloorY(VELOCITY(p)->x > 0 ? p->pos.x + PIXEL(10) : p->pos.x - PIXEL(10), p->pos.y);
      if (dx != p->pos.y) p->pos.x -= VELOCITY(p)->x;
      if (p->work[1] == 1) {
        if (p->landCount > 1 && p->pos.y >= pZero2->pos.y) {
          if (VELOCITY(p)->x > 0) {
            if (pZero2->pos.x > p->pos.x) p->mode[2] = 10;
          } else {
            if (pZero2->pos.x < p->pos.x) p->mode[2] = 10;
          }
        }
      } else {
        if (VELOCITY(p)->x > 0) {
          if (pZero2->pos.x > p->pos.x) p->mode[2] = 10;
        } else {
          if (pZero2->pos.x < p->pos.x) p->mode[2] = 10;
        }
      }
      if (UNK_COORD(p)->x > PIXEL(24)) p->mode[2] = 3;
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 0));
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 17));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 12: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 18));
      if (!(p->flags & X_FLIP)) {
        SET_FACING(p, TRUE);
      } else {
        SET_FACING(p, FALSE);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2] = 1;
      break;
    }
  }
}

bool32 nop_0809973c(Cattatank* _) { return TRUE; }

// 動きのコマに合わせて攻撃判定を切り替える攻撃をし, 終わったらゼロが近ければ Mode3, 遠ければ Mode2 に移る
void Cattatank_Mode4(Cattatank* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 7));
      Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[1]);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 8));
      Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[4]);
      p->work[2] = 50;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (((p->body).status & BODY_STATUS_HIT) && !((p->body).prevStatus & BODY_STATUS_HIT)) PlaySound(SE_HANU_REFLECT);
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx == 4 && p->work[3] == 0) {
        p->work[3]++;
        Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[7]);
      }
      if ((p->motion).cmdIdx == 5 && p->work[3] == 1) {
        p->work[3]++;
        Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[10]);
      }
      if ((p->motion).cmdIdx == 6 && p->work[3] == 2) {
        p->work[3]++;
        Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[13]);
      }
      if (IsSpriteAnimEnd(p) && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 9));
      Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[10]);
      p->work[2] = 8;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (((p->body).status & BODY_STATUS_HIT) && !((p->body).prevStatus & BODY_STATUS_HIT)) PlaySound(SE_HANU_REFLECT);
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx == 1 && p->work[3] == 0) {
        p->work[3]++;
        Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[7]);
      }
      if ((p->motion).cmdIdx == 2 && p->work[3] == 1) {
        p->work[3]++;
        Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[4]);
      }
      if (IsSpriteAnimEnd(p) && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 6: {
      if (((pZero2->pos.x - p->pos.x > 0) ? pZero2->pos.x - p->pos.x : p->pos.x - pZero2->pos.x) < PIXEL(58)) {
        p->mode[1] = 3, p->mode[2] = 0;
      } else {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 nop_08099950(Cattatank* _) { return TRUE; }

// 盾で攻撃を防いだら少し押し戻され, ゼロの方を向いてから Mode1 に戻る
void Cattatank_Mode5(Cattatank* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 12));
      Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[1]);
      p->work[2] = 24;
      if (pZero2->pos.x < p->pos.x) {
        VELOCITY(p)->x = PIXEL(0.375);
      } else {
        VELOCITY(p)->x = -PIXEL(0.375);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.063));
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->x > 0) {
        dy = Collision_PushOutUp(p->pos.x - PIXEL(10), p->pos.y);
      } else {
        dy = Collision_PushOutUp(p->pos.x + PIXEL(10), p->pos.y);
      }
      if (dy != 0) {
        p->landCount++;
        p->pos.y += dy;
        VELOCITY(p)->y = 0;
      }
      if (!(p->flags & X_FLIP)) {
        if (pZero2->pos.x > p->pos.x) {
          SET_FACING(p, TRUE);
          p->xflip = 1;
        }
      } else {
        if (pZero2->pos.x < p->pos.x) {
          SET_FACING(p, FALSE);
          p->xflip = 0;
        }
      }
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

bool32 nop_08099a94(Cattatank* _) { return TRUE; }

// リコイルロッドで突かれてゼロと反対へ飛ばされ, 着地したら体力が残っていれば属性に応じた Mode へ, 残っていなければ倒れる
// case 1 だけ target は --work[2] の直後に movs r5, #0 を置いて PushOutUp のあとの d.y = 0 に使う, 1 回の呼び出し+三項演算子 / work[2]-- を分ける / dy を各 case に置くのは試済
NON_MATCH void Cattatank_Mode6(Cattatank* p) {
#ifdef NONMATCHING_C
  s32 dy;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 10));
      Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[16]);
      if (pZero2->pos.x > p->pos.x) {
        VELOCITY(p)->x = -PIXEL(6);
        UNK_COORD(p)->x = -PIXEL(0.75);
      } else {
        VELOCITY(p)->x = PIXEL(6);
        UNK_COORD(p)->x = PIXEL(0.75);
      }
      VELOCITY(p)->y = 0;
      p->work[2] = 26;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.11));
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      if (VELOCITY(p)->x > 0) {
        dy = Collision_PushOutUp(p->pos.x - PIXEL(10), p->pos.y);
      } else {
        dy = Collision_PushOutUp(p->pos.x + PIXEL(10), p->pos.y);
      }
      if (dy != 0) {
        p->landCount++;
        p->pos.y += dy;
        VELOCITY(p)->y = 0;
      }
      if (Element_IsEffectDone(p->elfx)) {
        p->hitElement = 0;
        p->elfx = NULL;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM213_CATTATANK, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.11));
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->x > 0) {
        dy = Collision_PushOutUp(p->pos.x - PIXEL(10), p->pos.y);
      } else {
        dy = Collision_PushOutUp(p->pos.x + PIXEL(10), p->pos.y);
      }
      if (dy != 0) {
        p->landCount++;
        p->pos.y += dy;
        VELOCITY(p)->y = 0;
      }
      if (Element_IsEffectDone(p->elfx)) {
        p->hitElement = 0;
        p->elfx = NULL;
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->elfx != NULL) {
          if (p->hitElement == 1) {
            if ((p->body).hp <= 1) {
              p->mode[3] = 0;
              SET_ENEMY_ROUTINE(p, ENTITY_DIE);
            } else {
              p->mode[1] = 7, p->mode[2] = 0;
            }
          } else if (p->hitElement == 2) {
            if ((p->body).hp <= 1) {
              p->mode[3] = 0;
              SET_ENEMY_ROUTINE(p, ENTITY_DIE);
            } else {
              p->mode[1] = 9, p->mode[2] = 0;
            }
          } else {
            if ((p->body).hp <= 1) {
              p->mode[3] = 0;
              SET_ENEMY_ROUTINE(p, ENTITY_DIE);
            } else {
              p->mode[1] = 1, p->mode[2] = 0;
            }
          }
        } else {
          if ((p->body).hp <= 1) {
            p->mode[3] = 0;
            SET_ENEMY_ROUTINE(p, ENTITY_DIE);
          } else {
            p->mode[1] = 1, p->mode[2] = 0;
          }
        }
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Cattatank_Mode6.inc");
#endif
}

bool32 nop_08099ce0(Cattatank* _) { return TRUE; }

// 電撃でしびれている間は落ちて着地し, エフェクトが消えたら Mode1 に戻る
void Cattatank_Mode7(Cattatank* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[6]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x - PIXEL(10), p->pos.y);
      if (dy == 0) dy = Collision_PushOutUp(p->pos.x + PIXEL(10), p->pos.y);
      if (dy != 0) {
        p->pos.y += dy;
        VELOCITY(p)->y = 0;
      }
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->hitElement = 0;
    p->elfx = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

bool32 nop_08099d7c(Cattatank* _) { return TRUE; }

void Cattatank_Mode8(Cattatank* p) {}

bool32 nop_08099d84(Cattatank* _) { return TRUE; }

// 凍っている間は落ちて着地し, エフェクトが消えたら Mode1 に戻る
void Cattatank_Mode9(Cattatank* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sCattatankHitboxDefs[6]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x - PIXEL(10), p->pos.y);
      if (dy == 0) dy = Collision_PushOutUp(p->pos.x + PIXEL(10), p->pos.y);
      if (dy != 0) {
        p->pos.y += dy;
        VELOCITY(p)->y = 0;
      }
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->hitElement = 0;
    p->elfx = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

// 属性攻撃を受けたらエフェクトを出し, 雷なら Mode7, 氷なら Mode9 に移る (Mode6 の間は属性だけ覚える)
bool32 Cattatank_ApplyElementHit(Cattatank* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sCattatankElementCoord);
    if (p->mode[1] != 6) {
      if (p->elfx != NULL) {
        if ((p->body).hitElement == ELEMENT_THUNDER) {
          p->hitElement = 1;
          p->mode[1] = 7, p->mode[2] = 0;
        } else if ((p->body).hitElement == ELEMENT_ICE) {
          p->hitElement = 2;
          p->mode[1] = 9, p->mode[2] = 0;
        }
      }
    } else if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        p->hitElement = 1;
      } else if ((p->body).hitElement == ELEMENT_ICE) {
        p->hitElement = 2;
      }
    }
  }
  return TRUE;
}

// シールドブーメランで倒されたら当たった側を覚え, リコイルロッドで突かれたら Mode6, 盾で攻撃を防いだら Mode5 に移る
static void Cattatank_OnHit(HitboxBody* body, Coords32* c1, Coords32* _) {
  const HitboxDef* def = (body->opponent)->hitDef;
  Cattatank* p;
  if ((def->attr.atk.type == ATK_SHIELD_BOOMERANG) || (def->attr.atk.type == ATK_UNK14) || (def->attr.atk.type == ATK_UNK15)) {
    p = (Cattatank*)body->owner;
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
    p = (Cattatank*)body->owner;
    if (p->mode[1] != 6) {
      if ((p->body).status & BODY_STATUS_DEAD) IsFrozen(p);
      p->mode[1] = 6, p->mode[2] = 0;
    }
  } else {
    p = (Cattatank*)body->owner;
    if (body->hitDef->kind == HITBOX_GUARD && def->attr.atk.flags != ATKFLAG_CANCEL && !IsFrozen(p)) {
      p->mode[1] = 5, p->mode[2] = 0;
    }
  }
}

static const HitboxDef sCattatankHitboxDefs[18] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(11), PIXEL(30), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 1,
     layer : {noDamage : 0xFFFFFFFF},
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_GUARD,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(12), -PIXEL(21), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     remaining : 0,
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(16), -PIXEL(21), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     remaining : 0,
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(37), -PIXEL(21), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     remaining : 0,
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(49), -PIXEL(21), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
     remaining : 0,
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {-PIXEL(3), -PIXEL(19), PIXEL(27), PIXEL(40)},
     },
};  // 0x0836A4C0

static const Coords32 sCattatankElementCoord = {PIXEL(0), -PIXEL(18)};  // 0x0836A670
