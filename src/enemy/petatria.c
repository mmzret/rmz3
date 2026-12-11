#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "random.h"
#include "score.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Petatria {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 dist;           // 0xB4, unk_coord までの残りの距離
  bool8 onRightWall;  // 0xB8, 右にある壁に張り付いているか (work[0] == 0)
  u8 crawlCount;      // 0xB9, 這う動きを 1 周した回数, 4 周するたびに撃つかを決める
  u8 unk_ba[6];       // 0xBA
  void* enti_c0;      // 0xC0, Entity*
} Petatria;
static_assert(sizeof(Petatria) == sizeof(Enemy));

typedef void (*PetatriaFunc)(Petatria*);
typedef bool32 (*PetatriaBoolFunc)(Petatria*);

Petatria* Unused_CreatePetatria(Coords32* c, u8 mode) {
  Petatria* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_PETATRIA);
    p->pos = *c;
    p->work[0] = mode;
  }
  return p;
}

static const PetatriaBoolFunc sPetatriaUpdates1[10];
static const PetatriaFunc sPetatriaUpdates2[10];
static const HitboxDef sPetatriaHitboxDefs[12];
static const s32 sPetatriaShootChances[16];
static const MotionID sPetatriaFloorCrawlMotions[6];
static const s32 sPetatriaFloorLeftSteps[6];
static const s32 sPetatriaFloorRightSteps[6];
static const MotionID sPetatriaWallCrawlMotions[6];
static const s32 sPetatriaWallDownSteps[6];
static const s32 sPetatriaWallUpSteps[6];
bool8 true_08091188(Petatria* p);
void Petatria_Update(Petatria* p);
void Petatria_Die(Petatria* p);
void Petatria_FireLemon(Petatria* p, Coords32* c);
Entity* CreatePetatriaDebrisParts(Coords32*, u8, MotionID, u32);
void nop_0809127c(Petatria* p);

// work[0] に応じて床か左右の壁に置き, ゼロのいる方へ動く向きを決めて最初の更新をする
void Petatria_Init(Petatria* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  HitboxBody_SetOnHit(nop_0809127c, &p->body);
  p->enti_c0 = NULL;
  p->crawlCount = 0;
  if (p->work[0] == 2) {
    if (p->pos.x > pZero2->pos.x) {
      VELOCITY(p)->x = -PIXEL(0.8);
    } else {
      VELOCITY(p)->x = PIXEL(0.8);
    }
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->onRightWall = FALSE;
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    if (p->work[0] == 0) {
      p->onRightWall = TRUE;
      p->pos.x = Collision_FindRightWallX(p->pos.x - PIXEL(10), p->pos.y) - PIXEL(32);
    } else {
      p->onRightWall = FALSE;
      SET_FACING(p, TRUE);
      p->pos.x = Collision_FindLeftWallX(p->pos.x + PIXEL(10), p->pos.y) + PIXEL(32);
    }
    if (p->pos.y > pZero2->pos.y) {
      VELOCITY(p)->y = -PIXEL(0.8);
    } else {
      VELOCITY(p)->y = PIXEL(0.8);
    }
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  }
  if (IsFrozen(p)) {
    if (p->work[0] == 2) {
      INIT_BODY(p, &sPetatriaHitboxDefs[0], 6, NULL);
    } else {
      INIT_BODY(p, &sPetatriaHitboxDefs[2], 6, NULL);
    }
    if (p->work[0] == 2) {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 0));
    } else {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 6));
    }
    UpdateSpriteAnimation(p);
  } else {
    if (p->work[0] == 2) {
      INIT_BODY(p, &sPetatriaHitboxDefs[0], 6, NULL);
    } else {
      INIT_BODY(p, &sPetatriaHitboxDefs[2], 6, NULL);
    }
  }
  Petatria_Update(p);
}

void Petatria_Update(Petatria* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Petatria_Die(p);
    return;
  }
  (sPetatriaUpdates1[p->mode[1]])(p);
  true_08091188(p);
  if (IsFrozen(p)) {
    return;
  }
  if (p->enti_c0 != NULL) {
    if (!Element_IsEffectDone(p->enti_c0)) {
      return;
    }
    p->enti_c0 = NULL;
  }
  (sPetatriaUpdates2[p->mode[1]])(p);
}

// 倒されたら煙と残骸を出して消える
void Petatria_Die(Petatria* p) {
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
      p->mode[2] = 10;
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      FALLTHROUGH;
    }
    case 1:
    case 10: {
      p->mode[2]++;
      break;
    }
    case 11: {
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      PlaySound(SE_ENEMY_EXPLODE);
      TryDropItem(4, &p->pos);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y - PIXEL(12);
        CreatePetatriaDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM126_PETATRIA, 26), n);
        CreatePetatriaDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM126_PETATRIA, 27), n);
        CreatePetatriaDebrisParts(&c2, (p->flags >> 4) & 1, MOTION(OM126_PETATRIA, 28), n);
      }
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

// 床にいるときにダメージの通らない攻撃を受けたら Mode4 へ
bool32 Petatria_CheckBlockedOnFloor(Petatria* p) {
  if ((p->body).status & BODY_STATUS_HIT_NO_DAMAGE) {
    p->mode[1] = 4, p->mode[2] = 0;
  }
  return TRUE;
}

// 床を左右に這い, 這い終わるたびに撃つかを決め, 壁に当たったら Mode1 に移る
void Petatria_Mode0(Petatria* p) {
  s32 dx, floorY;
  switch (p->mode[2]) {
    case 0: {
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      Hitbox_SetDefs(&p->body, &sPetatriaHitboxDefs[0]);
      UNK_COORD(p)->x = p->pos.x;
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 0));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (VELOCITY(p)->x > 0) {
        p->mode[2] = 2;
      } else {
        p->mode[2] = 20;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (IsSpriteAnimEnd(p)) {
        if (++p->work[3] > 5) {
          p->crawlCount++;
          p->work[3] = 0;
        }
        UNK_COORD(p)->x += sPetatriaFloorRightSteps[p->work[3]];
        SetSpriteAnimation(p, sPetatriaFloorCrawlMotions[p->work[3]]);
      }
      UpdateSpriteAnimation(p);
      p->pos.x = UNK_COORD(p)->x;
      if (p->crawlCount > 3) {
        p->crawlCount = 0;
        if (sPetatriaShootChances[RANDOM(gRng) & 0xF]) p->mode[1] = 2, p->mode[2] = 0;
      }
      if (p->mode[1] == 2) break;
      dx = Collision_PushOutLeft(p->pos.x + PIXEL(32), p->pos.y);
      if (dx != 0) {
        p->pos.x += dx;
        p->mode[2]++;
      }
      floorY = Collision_FindFloorY(p->pos.x + PIXEL(16), p->pos.y);
      if (floorY != p->pos.y) {
        VELOCITY(p)->x = -PIXEL(0.8);
        p->mode[2] = 1;
      }
      break;
    }
    case 3: {
      if (MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 0) || MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 1) || MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 5)) {
        p->mode[2]++;
        break;
      }
      if (IsSpriteAnimEnd(p)) {
        if (++p->work[3] > 5) p->work[3] = 0;
        SetSpriteAnimation(p, sPetatriaFloorCrawlMotions[p->work[3]]);
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 12));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->onRightWall = TRUE;
        VELOCITY(p)->y = -PIXEL(0.8);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
    case 20: {
      if (IsSpriteAnimEnd(p)) {
        if (p->work[3] != 0) {
          p->work[3]--;
        } else {
          p->crawlCount++;
          p->work[3] = 5;
        }
        UNK_COORD(p)->x -= sPetatriaFloorLeftSteps[p->work[3]];
        SetSpriteAnimation(p, sPetatriaFloorCrawlMotions[p->work[3]]);
      }
      UpdateSpriteAnimation(p);
      p->pos.x = UNK_COORD(p)->x;
      if (p->crawlCount > 3) {
        p->crawlCount = 0;
        if (sPetatriaShootChances[RANDOM(gRng) & 0xF]) p->mode[1] = 2, p->mode[2] = 0;
      }
      if (p->mode[1] == 2) break;
      dx = Collision_PushOutRight(p->pos.x - PIXEL(32), p->pos.y);
      if (dx != 0) {
        p->pos.x += dx;
        p->mode[2]++;
      }
      floorY = Collision_FindFloorY(p->pos.x - PIXEL(16), p->pos.y);
      if (floorY != p->pos.y) {
        VELOCITY(p)->x = PIXEL(0.8);
        p->mode[2] = 1;
      }
      break;
    }
    case 21: {
      if (MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 0) || MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 1) || MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 5)) {
        p->mode[2]++;
        break;
      }
      if (IsSpriteAnimEnd(p)) {
        if (p->work[3] != 0) {
          p->work[3]--;
        } else {
          p->work[3] = 5;
        }
        SetSpriteAnimation(p, sPetatriaFloorCrawlMotions[p->work[3]]);
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 22: {
      SET_FACING(p, TRUE);
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 12));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->onRightWall = FALSE;
        VELOCITY(p)->y = -PIXEL(0.8);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 壁にいるときにダメージの通らない攻撃を受けたら Mode5 へ
bool32 Petatria_CheckBlockedOnWall(Petatria* p) {
  if ((p->body).status & BODY_STATUS_HIT_NO_DAMAGE) {
    p->mode[1] = 5, p->mode[2] = 0;
  }
  return TRUE;
}

// 壁を上下に這い, 這い終わるたびに撃つかを決め, 床に着いたら Mode0 に移る
void Petatria_Mode1(Petatria* p) {
  s32 dy, wallX;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPetatriaHitboxDefs[2]);
      p->work[3] = 0;
      UNK_COORD(p)->y = p->pos.y;
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (VELOCITY(p)->y > 0) {
        p->mode[2] = 2;
      } else {
        p->mode[2] = 20;
      }
      UpdateSpriteAnimation(p);
      FALLTHROUGH;
    }
    case 2: {
      if (IsSpriteAnimEnd(p)) {
        if (p->work[3] != 0) {
          p->work[3]--;
        } else {
          p->crawlCount++;
          p->work[3] = 5;
        }
        UNK_COORD(p)->y -= sPetatriaWallDownSteps[p->work[3]];
        SetSpriteAnimation(p, sPetatriaWallCrawlMotions[p->work[3]]);
      }
      UpdateSpriteAnimation(p);
      p->pos.y = UNK_COORD(p)->y;
      if (p->crawlCount > 3) {
        p->crawlCount = 0;
        if (sPetatriaShootChances[RANDOM(gRng) & 0xF]) p->mode[1] = 3, p->mode[2] = 0;
      }
      if (p->mode[1] == 3) break;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy != 0) {
        p->pos.y += dy;
        p->mode[2]++;
      }
      if (p->onRightWall == TRUE) {
        wallX = Collision_FindRightWallX(p->pos.x, p->pos.y);
        if (wallX != p->pos.x + PIXEL(32)) {
          VELOCITY(p)->y = -PIXEL(0.8);
          p->mode[2] = 1;
        }
      } else {
        wallX = Collision_FindLeftWallX(p->pos.x, p->pos.y);
        if (wallX != p->pos.x - PIXEL(32)) {
          VELOCITY(p)->y = -PIXEL(0.8);
          p->mode[2] = 1;
        }
      }
      break;
    }
    case 3: {
      if (MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 6) || MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 7) || MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 11)) {
        p->mode[2]++;
        break;
      }
      if (IsSpriteAnimEnd(p)) {
        if (p->onRightWall == TRUE) {
          if (p->work[3] != 0) {
            p->work[3]--;
          } else {
            p->work[3] = 5;
          }
        } else {
          if (p->work[3] != 0) {
            p->work[3]--;
          } else {
            p->work[3] = 5;
          }
        }
        SetSpriteAnimation(p, sPetatriaWallCrawlMotions[p->work[3]]);
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 13));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->onRightWall == TRUE) {
          VELOCITY(p)->x = -PIXEL(0.8);
        } else {
          VELOCITY(p)->x = PIXEL(0.8);
        }
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
    case 20: {
      if (IsSpriteAnimEnd(p)) {
        if (++p->work[3] > 5) {
          p->crawlCount++;
          p->work[3] = 0;
        }
        UNK_COORD(p)->y += sPetatriaWallUpSteps[p->work[3]];
        SetSpriteAnimation(p, sPetatriaWallCrawlMotions[p->work[3]]);
      }
      UpdateSpriteAnimation(p);
      p->pos.y = UNK_COORD(p)->y;
      if (p->crawlCount > 3) {
        p->crawlCount = 0;
        if (sPetatriaShootChances[RANDOM(gRng) & 0xF]) p->mode[1] = 3, p->mode[2] = 0;
      }
      if (p->mode[1] == 3) break;
      dy = Collision_PushOutDown(p->pos.x, p->pos.y - PIXEL(96));
      if (dy != 0) {
        VELOCITY(p)->y = PIXEL(0.8);
        p->mode[2] = 1;
      }
      if (p->onRightWall == TRUE) {
        wallX = Collision_FindRightWallX(p->pos.x, p->pos.y - PIXEL(48));
        if (wallX != p->pos.x + PIXEL(32)) {
          VELOCITY(p)->y = PIXEL(0.8);
          p->mode[2] = 1;
        }
      } else {
        wallX = Collision_FindLeftWallX(p->pos.x, p->pos.y - PIXEL(48));
        if (wallX != p->pos.x - PIXEL(32)) {
          VELOCITY(p)->y = PIXEL(0.8);
          p->mode[2] = 1;
        }
      }
      break;
    }
    case 21: {
      if (MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 6) || MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 7) || MOTION_VALUE(p) == MOTION(OM126_PETATRIA, 11)) {
        p->mode[2]++;
        break;
      }
      if (IsSpriteAnimEnd(p)) {
        if (p->onRightWall == TRUE) {
          if (++p->work[3] > 5) p->work[3] = 0;
        } else {
          if (++p->work[3] > 5) p->work[3] = 0;
        }
        SetSpriteAnimation(p, sPetatriaWallCrawlMotions[p->work[3]]);
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 22: {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 13));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->onRightWall == TRUE) {
          VELOCITY(p)->x = -PIXEL(0.8);
        } else {
          VELOCITY(p)->x = PIXEL(0.8);
        }
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 true_08090b20(Petatria* p) { return TRUE; }

// 床にいるとき, 少し溜めてからゼロへレモンを 1 発撃ち, Mode0 に戻る
void Petatria_Mode2(Petatria* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPetatriaHitboxDefs[4]);
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 14));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 30;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 3: {
      Coords32 c;
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 15));
      c.x = p->pos.x, c.y = p->pos.y - PIXEL(28);
      Petatria_FireLemon(p, &c);
      PlaySound(SE_ENEMY_SHOT);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 5: {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 16));
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      if (--p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 7: {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 17));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_08090c60(Petatria* p) { return TRUE; }

// 壁にいるとき, 少し溜めてからゼロへレモンを 1 発撃ち, Mode1 に戻る
void Petatria_Mode3(Petatria* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPetatriaHitboxDefs[7]);
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 18));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 30;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      Coords32 c;
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 19));
      if (p->onRightWall == TRUE) {
        c.x = p->pos.x + PIXEL(4);
      } else {
        c.x = p->pos.x - PIXEL(4);
      }
      c.y = p->pos.y - PIXEL(25);
      Petatria_FireLemon(p, &c);
      PlaySound(SE_ENEMY_SHOT);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 5: {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 20));
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2:
    case 6: {
      if (--p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 7: {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 21));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_08090da4(Petatria* p) { return TRUE; }

// ダメージの通らない攻撃を受けたあと, 身を守る動きをしてから Mode0 に戻る
void Petatria_Mode4(Petatria* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPetatriaHitboxDefs[11]);
      p->work[2] = 4;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sPetatriaHitboxDefs[10]);
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 22));
      p->work[2] = 96;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]--;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 24));
      p->work[2] = RANDOM(gRng) % 20 + 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 25));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_08090edc(Petatria* p) { return TRUE; }

// 壁にいるときにダメージの通らない攻撃を受けたら床まで落ち, 身を守る動きをしてから Mode0 に移る
void Petatria_Mode5(Petatria* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPetatriaHitboxDefs[11]);
      p->work[2] = 4;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sPetatriaHitboxDefs[10]);
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 23));
      p->work[2] = 96;
      if (p->onRightWall == TRUE) {
        VELOCITY(p)->x = -PIXEL(0.8);
      } else {
        VELOCITY(p)->x = PIXEL(0.8);
      }
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy != 0) {
        p->pos.y += dy;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      p->work[2]--;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 5: {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 24));
      p->work[2] = RANDOM(gRng) % 20 + 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 7: {
      SetSpriteAnimation(p, MOTION(OM126_PETATRIA, 25));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_08091068(Petatria* p) { return TRUE; }

// unk_coord へ毎フレーム 2 ピクセルずつまっすぐ飛ぶ
void Petatria_Mode6(Petatria* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx, dy, len;
      VELOCITY(p)->x = dx = UNK_COORD(p)->x - p->pos.x;
      VELOCITY(p)->y = dy = UNK_COORD(p)->y - p->pos.y;
      len = Sqrt((dx >> 2) * (dx >> 2) + (dy >> 2) * (dy >> 2)) << 2;
      if (len != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(2));
      VELOCITY(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, PIXEL(2));
      p->dist = len;
      if (VELOCITY(p)->x > 0) {
        SET_FACING(p, TRUE);
      } else {
        SET_FACING(p, FALSE);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      p->dist -= PIXEL(2);
      break;
    }
  }
}

bool32 true_08091150(Petatria* p) { return TRUE; }

void Petatria_Mode7(Petatria* p) {
  if (p->mode[2] == 0) p->mode[2] = 1;
}

bool32 true_08091168(Petatria* p) { return TRUE; }

void Petatria_Mode8(Petatria* p) {}

bool32 true_08091170(Petatria* p) { return TRUE; }

void Petatria_Mode9(Petatria* p) {
  if (p->mode[2] == 0) p->mode[2] = 1;
}

bool8 true_08091188(Petatria* p) { return TRUE; }

// c からゼロへ向けてレモンを撃つ, 向きは c の 16 ピクセル下から測る
void Petatria_FireLemon(Petatria* p, Coords32* c) {
  Coords32 v;
  s32 len, y;
  u8 angle;
  Entity* lemon;
  v.x = pZero2->pos.x - c->x;
  y = c->y + PIXEL(16);
  v.y = pZero2->pos.y - y;
  len = Sqrt((v.x >> 2) * (v.x >> 2) + (v.y >> 2) * (v.y >> 2)) << 2;
  if (len != 0) {
    v.x = (v.x << 8) / len;
    v.y = (v.y << 8) / len;
  }
  if (v.x > 0) {
    if (v.y > 0) {
      if (SIN(v.y) > 0) {
        angle = 0x7E - SIN(v.y);
      } else {
        angle = 0x7E + SIN(v.y);
      }
    } else {
      if (SIN(v.y) > 0) {
        angle = 0x7F + SIN(v.y);
      } else {
        angle = -SIN(v.y) + 0x7F;
      }
    }
  } else {
    if (v.y > 0) {
      angle = -COS(v.y);
    } else {
      angle = COS(v.y);
    }
  }
  lemon = CreateLemon(c, PIXEL(2), angle);
  if (lemon != NULL) {
    VELOCITY(lemon)->x = Q8_MUL_FLOOR(v.x, PIXEL(2));
    VELOCITY(lemon)->y = Q8_MUL_FLOOR(v.y, PIXEL(2));
  }
}

void nop_0809127c(Petatria* p) {}

void Petatria_Init(Petatria* p);
void Petatria_Update(Petatria* p);
void Petatria_Update(Petatria* p);
void Petatria_Die(Petatria* p);
void Petatria_FireLemon(Petatria* p, Coords32* c);
Entity* CreatePetatriaDebrisParts(Coords32*, u8, MotionID, u32);
void nop_0809127c(Petatria* p);

const EnemyRoutine gPetatriaRoutine = {
    [ENTITY_INIT] = (void*)Petatria_Init,
    [ENTITY_UPDATE] = (void*)Petatria_Update,
    [ENTITY_DIE] = (void*)Petatria_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static const PetatriaBoolFunc sPetatriaUpdates1[10] = {
    Petatria_CheckBlockedOnFloor,
    Petatria_CheckBlockedOnWall,
    true_08090b20,
    true_08090c60,
    true_08090da4,
    true_08090edc,
    true_08091068,
    true_08091150,
    true_08091168,
    true_08091170,
};

void Petatria_Mode0(Petatria* p);
void Petatria_Mode1(Petatria* p);
void Petatria_Mode2(Petatria* p);
void Petatria_Mode3(Petatria* p);
void Petatria_Mode4(Petatria* p);
void Petatria_Mode5(Petatria* p);
void Petatria_Mode6(Petatria* p);

static const PetatriaFunc sPetatriaUpdates2[10] = {
    Petatria_Mode0,
    Petatria_Mode1,
    Petatria_Mode2,
    Petatria_Mode3,
    Petatria_Mode4,
    Petatria_Mode5,
    Petatria_Mode6,
    Petatria_Mode7,
    Petatria_Mode8,
    Petatria_Mode9,
};

static const HitboxDef sPetatriaHitboxDefs[12] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(16), PIXEL(26), PIXEL(26)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(16), PIXEL(26), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(17), -PIXEL(25), PIXEL(26), PIXEL(26)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(17), -PIXEL(25), PIXEL(26), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(16), PIXEL(26), PIXEL(26)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 1,
     range : {PIXEL(0), -PIXEL(29), PIXEL(10), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(10), PIXEL(26), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(17), -PIXEL(25), PIXEL(26), PIXEL(26)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 1,
     range : {PIXEL(3), -PIXEL(25), PIXEL(10), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(22), -PIXEL(25), PIXEL(14), PIXEL(26)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(16), PIXEL(26), PIXEL(26)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(16), PIXEL(26), PIXEL(26)},
     },
};  // 0x08369608

// 這う動きを 4 周したあと撃つか (半分の確率)
static const s32 sPetatriaShootChances[16] = {1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0};

static const MotionID sPetatriaFloorCrawlMotions[6] = {
    MOTION(OM126_PETATRIA, 0),
    MOTION(OM126_PETATRIA, 1),
    MOTION(OM126_PETATRIA, 2),
    MOTION(OM126_PETATRIA, 3),
    MOTION(OM126_PETATRIA, 4),
    MOTION(OM126_PETATRIA, 5),
};  // 0x08369768

static const s32 sPetatriaFloorLeftSteps[6] = {
    PIXEL(1),
    PIXEL(2),
    PIXEL(5),
    PIXEL(5),
    PIXEL(2),
    PIXEL(1),
};
static const s32 sPetatriaFloorRightSteps[6] = {
    PIXEL(1),
    PIXEL(1),
    PIXEL(2),
    PIXEL(5),
    PIXEL(5),
    PIXEL(2),
};

static const MotionID sPetatriaWallCrawlMotions[6] = {
    MOTION(OM126_PETATRIA, 6),
    MOTION(OM126_PETATRIA, 7),
    MOTION(OM126_PETATRIA, 8),
    MOTION(OM126_PETATRIA, 9),
    MOTION(OM126_PETATRIA, 10),
    MOTION(OM126_PETATRIA, 11),
};

static const s32 sPetatriaWallDownSteps[6] = {
    -PIXEL(1),
    -PIXEL(2),
    -PIXEL(5),
    -PIXEL(5),
    -PIXEL(2),
    -PIXEL(1),
};
static const s32 sPetatriaWallUpSteps[6] = {
    -PIXEL(1),
    -PIXEL(1),
    -PIXEL(2),
    -PIXEL(5),
    -PIXEL(5),
    -PIXEL(2),
};
