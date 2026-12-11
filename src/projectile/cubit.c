#include "boss/cubit.h"

#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"
#include "random.h"
#include "sound.h"
#include "trig.h"
#include "world.h"

typedef struct CubitProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 flameNum;        // 0xB4, 移動する炎では何番目か, ワープの炎では出口に向かう炎のうち集まっている数
  u8 slot;            // 0xB5, 何番目か (炎の雨の落ちる位置, ワープの出口など), 鬼火の親では一斉に動かす合図の数
  bool8 xflip;        // 0xB6, 左右反転して始めるか
  bool8 high;         // 0xB7, 炎の輪の中心を高い方に置くか
  s32 magnitude;      // 0xB8, 向きに掛ける大きさ (鬼火と移動する炎では速さ, 炎の輪では半径)
  s32 param;          // 0xBC, 炎の輪の親では次の炎の角度, 炎の輪の炎では角度から残り時間, 移動する炎では残りの距離から渦の角度
  s32 rotation;       // 0xC0, 炎の輪で回る角度 (8.8 固定小数)
} CubitProjectile;
static_assert(sizeof(CubitProjectile) == sizeof(Projectile));

Entity* CreateCubitFlame(Coords32*, Coords32*, u8, u8);

typedef void (*CubitProjectileFunc)(CubitProjectile*);
static const CubitProjectileFunc* const sCubitProjUpdates[4];
static const HitboxDef sCubitProjHitboxDefs[16];
static void CubitProj_Update(CubitProjectile* p);
static const Coords32 sCubitWarpFlameOffsets[5];
static const Coords32 sCubitWarpPoints[5];
static const Coords32 sCubitOnibiOffsets[9];
static const Coords32 Coords32_ARRAY_0836bdbc[2];
static const Coords32 sCubitFlameWheelOffsets[9];
static const s32 sCubitFlameWheelWaits[9];

CubitProjectile* CreateCubitWarpFlames(Entity* parent, u8 exitIdx) {
  CubitProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_22);
    p->work[0] = 0;
    p->owner = parent;
    p->xflip = FALSE;
    p->slot = exitIdx;
  }
  return p;
}

static CubitProjectile* CreateCubitTravelingFlame(Entity* parent, Coords32* c, u8 num, u8 exitIdx) {
  CubitProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_22);
    p->work[0] = 5;
    p->pos = *c;
    p->flameNum = num;
    p->slot = exitIdx;
    p->xflip = FALSE;
    p->owner = parent;
  }
  return p;
}

CubitProjectile* CreateCubitOnibi(Entity* parent) {
  CubitProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_22);
    p->work[0] = 1;
    p->xflip = FALSE;
    p->owner = parent;
  }
  return p;
}

static CubitProjectile* CreateCubitOnibiFlame(Entity* parent, Coords32* c, bool8 xflip, u8 idx) {
  CubitProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_22);
    p->work[0] = 4;
    p->pos = *c;
    p->slot = idx;
    p->xflip = xflip;
    p->owner = parent;
  }
  return p;
}

CubitProjectile* CreateCubitFlameWheel(Entity* parent) {
  CubitProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_22);
    p->work[0] = 2;
    p->xflip = FALSE;
    p->owner = parent;
  }
  return p;
}

static CubitProjectile* CreateCubitFlameWheelFlame(Entity* parent, Coords32* c, bool8 xflip, u8 idx) {
  CubitProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_22);
    p->work[0] = 6;
    p->pos = *c;
    p->slot = idx;
    p->xflip = xflip;
    p->owner = parent;
  }
  return p;
}

CubitProjectile* CreateCubitFlameRain1(Entity* parent, Coords32* c, s32 idx) {
  CubitProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_22);
    p->work[0] = 3, p->work[1] = 0;
    p->pos = *c;
    p->slot = idx;
    p->xflip = FALSE;
    p->owner = parent;
  }
  return p;
}

CubitProjectile* CreateCubitFlameRain2(Entity* parent, Coords32* c, s32 idx) {
  CubitProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_22);
    p->work[0] = 3, p->work[1] = 1;
    p->pos = *c;
    p->slot = idx;
    p->xflip = FALSE;
    p->owner = parent;
  }
  return p;
}

// 種類ごとに当たり判定を付け, 4..6 は 0..2 の最初の段階を飛ばした形で始める
static void CubitProj_Init(CubitProjectile* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);
  if (p->work[0] == 0) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == 5) {
    p->work[0] = 0;
    INIT_BODY(p, &sCubitProjHitboxDefs[11], 64, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == 1) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == 4) {
    p->work[0] = 1;
    INIT_BODY(p, &sCubitProjHitboxDefs[0], 6, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == 2) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == 6) {
    p->work[0] = 2;
    INIT_BODY(p, &sCubitProjHitboxDefs[14], 1, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[0] == 3) {
    INIT_BODY(p, &sCubitProjHitboxDefs[12], 1, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[2] = 255;
  CubitProj_Update(p);
}

static void CubitProj_Update(CubitProjectile* p) { ((sCubitProjUpdates[p->work[0]])[p->mode[1]])(p); }

static void CubitProj_Die(CubitProjectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// ワープの炎, 燃え上がって消え, 移動する炎を 5 つ出して全部が出口に着いたら, Cubit の位置でもう一度燃え上がって消える
static void CubitProj_WarpFlames(CubitProjectile* p) {
  Cubit* q = (Cubit*)p->owner;
  if ((q->mode[0] >= ENTITY_DIE) || (q->elfx != NULL) || (q->mode[1] == 11)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      INIT_BODY(p, &sCubitProjHitboxDefs[5], 64, NULL);
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 3));
      SET_FACING(p, p->xflip);
      p->pos.x = (p->owner->pos).x;
      p->pos.y = (p->owner->pos).y;
      p->work[3] = 5;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      UpdateSpriteAnimation(p);
      if (((p->motion).cmdIdx == 1 || (p->motion).cmdIdx == 5 || (p->motion).cmdIdx == 9 || (p->motion).cmdIdx == 13 || (p->motion).cmdIdx == 17) && ((p->motion).duration == 1 || (p->motion).duration == 2)) {
        Hitbox_SetDefs(&p->body, &sCubitProjHitboxDefs[p->work[3] + 5]);
        p->work[3]--;
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 4));
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      s32 i;
      Coords32 c;
      p->flags &= ~DISPLAY;
      p->work[2] = 255;
      Hitbox_SetDefs(&p->body, &sCubitProjHitboxDefs[5]);
      c.x = p->pos.x;
      c.y = p->pos.y;
      for (i = 0; i < 5; i++) {
        // FAKEMATCH(staged-store)
        c.x = p->pos.x;
        c.y = p->pos.y;
        c.x += sCubitWarpFlameOffsets[i].x;
        c.y += sCubitWarpFlameOffsets[i].y;
        CreateCubitTravelingFlame((Entity*)p, &c, i, p->slot);
      }
      p->flameNum = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->flameNum != 0) {
        p->work[3] = 0;
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      if ((p->work[3] == 0) && (p->flameNum == 5)) {
        p->work[3] = 1;
        PlaySound(SE_CUBIT_WARP);
      }
      if (p->flameNum == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 7: {
      p->flags |= DISPLAY;
      p->pos.x = (p->owner->pos).x;
      p->pos.y = (p->owner->pos).y;
      p->work[3] = 5;
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      UpdateSpriteAnimation(p);
      if (((p->motion).cmdIdx == 1 || (p->motion).cmdIdx == 5 || (p->motion).cmdIdx == 9 || (p->motion).cmdIdx == 13 || (p->motion).cmdIdx == 17) && ((p->motion).duration == 1 || (p->motion).duration == 2)) {
        PlaySound(SE_UNK_cb);
      }
      if (((p->motion).cmdIdx == 1 || (p->motion).cmdIdx == 5 || (p->motion).cmdIdx == 9 || (p->motion).cmdIdx == 13 || (p->motion).cmdIdx == 17) && ((p->motion).duration == 1 || (p->motion).duration == 2)) {
        Hitbox_SetDefs(&p->body, &sCubitProjHitboxDefs[p->work[3] + 5]);
        p->work[3]--;
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 9: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 5));
      p->work[2] = 48;
      p->work[3] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      UpdateSpriteAnimation(p);
      if (((p->motion).cmdIdx == 1 || (p->motion).cmdIdx == 5 || (p->motion).cmdIdx == 9 || (p->motion).cmdIdx == 13 || (p->motion).cmdIdx == 17) && ((p->motion).duration == 1 || (p->motion).duration == 2)) {
        Hitbox_SetDefs(&p->body, &sCubitProjHitboxDefs[p->work[3] + 5]);
        if (p->work[3] < 5) {
          if (p->work[3] != 0) {
            p->work[3]++;
          }
        } else {
          p->work[3] = 0;
        }
      }
      if (IsSpriteAnimEnd(p)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    case 11: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 12: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// ワープで移動する炎 1 つ, 隊列の位置に集まって渦を巻き, 出口へ飛んで他の炎がそろうのを待ってから消える
// 残差は p が r5 に乗り全体のレジスタがずれる (144 hunk), 原典は case 0 の壁と床の座標をスタックに置き case 10 はレジスタに置く
// 試済: 構造体初期化子, c を関数スコープに, ポインタを取る static inline, x/y/len を関数スコープに, 未: case 0 だけ座標がメモリに置かれる書き方
NON_MATCH static void CubitProj_TravelingFlame(CubitProjectile* p) {
#ifdef NONMATCHING_C
  if (((p->owner->mode[0] >= ENTITY_DIE) || (p->owner->mode[1] == 11)) && (p->mode[2] < 20)) {
    p->mode[2] = 20;
  }
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      s32 len;
      Hitbox_SetDefs(&p->body, &sCubitProjHitboxDefs[11]);
      p->magnitude = PIXEL(3);
      c.x = Collision_FindLeftWallX(p->pos.x, p->pos.y);
      c.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(124);
      VELOCITY(p)->x = sCubitWarpPoints[p->flameNum].x + c.x - p->pos.x;
      VELOCITY(p)->y = sCubitWarpPoints[p->flameNum].y + c.y - p->pos.y;
      len = Sqrt((VELOCITY(p)->x >> 2) * (VELOCITY(p)->x >> 2) + (VELOCITY(p)->y >> 2) * (VELOCITY(p)->y >> 2)) << 2;
      if (len != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
      }
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->magnitude);
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->magnitude);
      p->param = len;
      if (abs(UNK_COORD(p)->x) > 256) {
        if (UNK_COORD(p)->x > 0) {
          SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 8));
          p->work[3] = 2;
        } else {
          SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 7));
          p->work[3] = 1;
        }
      } else {
        SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 6));
        p->work[3] = 0;
      }
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2]++ % 5 == 0) {
        CreateCubitFlame(&p->pos, UNK_COORD(p), (p->flags & X_FLIP) != 0, p->work[3]);
      }
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      p->param -= p->magnitude;
      if (p->param <= 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      ((CubitProjectile*)p->owner)->flameNum++;
      p->work[3] = 30;
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (((CubitProjectile*)p->owner)->flameNum == 5) {
        if ((p->work[3] == 0) || (--p->work[3] == 0)) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 4: {
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      p->param = 0;
      if (p->flameNum == 2) {
        if (p->pos.x < pZero2->pos.x) {
          p->work[3] = 0;
        } else {
          p->work[3] = 1;
        }
      }
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->flameNum == 0) {
        p->param += 3;
      } else if (p->flameNum == 1) {
        p->param -= 3;
      } else if (p->flameNum == 3) {
        p->param += 3;
      } else if (p->flameNum == 4) {
        p->param -= 3;
      } else if (p->work[3] == 0) {
        p->param += 3;
      } else {
        p->param -= 3;
      }
      VELOCITY(p)->x = UNK_COORD(p)->x + (Q8_MUL_FLOOR(SIN(p->param), 640) << 4);
      VELOCITY(p)->y = UNK_COORD(p)->y + (Q8_MUL_FLOOR(COS(p->param), 1024) << 4);
      p->pos.x += Q8_MUL_FLOOR(VELOCITY(p)->x - p->pos.x, Q8(0.16));
      p->pos.y += Q8_MUL_FLOOR(VELOCITY(p)->y - p->pos.y, Q8(0.16));
      if (p->flameNum == 0) {
        if (p->param > 318) {
          p->mode[2]++;
        }
      } else if (p->flameNum == 1) {
        if (p->param < -318) {
          p->mode[2]++;
        }
      } else if (p->flameNum == 3) {
        if (p->param > 318) {
          p->mode[2]++;
        }
      } else if (p->flameNum == 4) {
        if (p->param < -318) {
          p->mode[2]++;
        }
      } else if (p->work[3] == 0) {
        if (p->param > 318) {
          p->mode[2]++;
        }
      } else {
        if (p->param < -318) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (p->flameNum == 0) {
        p->param += 1;
      } else if (p->flameNum == 1) {
        p->param -= 1;
      } else if (p->flameNum == 3) {
        p->param += 1;
      } else if (p->flameNum == 4) {
        p->param -= 1;
      } else if (p->work[3] == 0) {
        p->param += 1;
      } else {
        p->param -= 1;
      }
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.063));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.063));
      if (p->flameNum == 0) {
        if (p->param > 382) {
          p->mode[2] = 10;
        }
      } else if (p->flameNum == 1) {
        if (p->param < -382) {
          p->mode[2] = 10;
        }
      } else if (p->flameNum == 3) {
        if (p->param > 382) {
          p->mode[2] = 10;
        }
      } else if (p->flameNum == 4) {
        if (p->param < -382) {
          p->mode[2] = 10;
        }
      } else if (p->work[3] == 0) {
        if (p->param > 382) {
          p->mode[2] = 10;
        }
      } else {
        if (p->param < -382) {
          p->mode[2] = 10;
        }
      }
      break;
    }
    case 10: {
      s32 x, y, len;
      p->magnitude = PIXEL(3);
      x = Collision_FindLeftWallX(p->pos.x, p->pos.y);
      y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(124);
      VELOCITY(p)->x = sCubitWarpPoints[p->slot].x + x - p->pos.x;
      VELOCITY(p)->y = sCubitWarpPoints[p->slot].y + y - p->pos.y;
      len = Sqrt((VELOCITY(p)->x >> 2) * (VELOCITY(p)->x >> 2) + (VELOCITY(p)->y >> 2) * (VELOCITY(p)->y >> 2)) << 2;
      if (len != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
      }
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->magnitude);
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->magnitude);
      p->param = len;
      if (abs(UNK_COORD(p)->x) > 256) {
        if (UNK_COORD(p)->x > 0) {
          SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 8));
          p->work[3] = 2;
        } else {
          SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 7));
          p->work[3] = 1;
        }
      } else {
        SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 6));
        p->work[3] = 0;
      }
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      if (p->work[2]++ % 5 == 0) {
        CreateCubitFlame(&p->pos, UNK_COORD(p), (p->flags & X_FLIP) != 0, p->work[3]);
      }
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      p->param -= p->magnitude;
      if (p->param <= 0) {
        p->mode[2]++;
      }
      break;
    }
    case 12: {
      ((CubitProjectile*)p->owner)->flameNum--;
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      if (((CubitProjectile*)p->owner)->flameNum == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 14: {
      p->renderPrio = 25;
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 15: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/CubitProj_TravelingFlame.inc");
#endif
}

// Cubit の周りに鬼火を 1 つずつ 9 つ並べ, 間を置いてから一斉に動かす合図を数える
static void CubitProj_OnibiSpawner(CubitProjectile* p) {
  Cubit* q = (Cubit*)p->owner;
  if ((q->mode[0] >= ENTITY_DIE) || (q->elfx != NULL) || (q->mode[1] == 11)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      p->work[2] = 9;
      p->work[3] = 1;
      p->slot = 0xFF;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[3] == 0) || (--p->work[3] == 0)) {
        s32 n = 9 - p->work[2];
        Coords32 c;
        c.x = (p->owner->pos).x;
        c.y = (p->owner->pos).y;
        if (!(p->owner->flags & X_FLIP)) {
          c.x += sCubitOnibiOffsets[n].x;
          c.y += sCubitOnibiOffsets[n].y;
        } else {
          c.x += sCubitOnibiOffsets[8 - n].x;
          c.y += sCubitOnibiOffsets[8 - n].y;
        }
        CreateCubitOnibiFlame((Entity*)p, &c, (p->owner->flags & X_FLIP) != 0, n);
        p->work[3] = 1;
        if ((p->work[2] == 0) || (--p->work[2] == 0)) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 2: {
      p->work[2] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      p->work[2] = 32;
      p->work[3] = 32;
      p->slot = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if ((p->work[3] == 0) || (--p->work[3] == 0)) {
        p->slot++;
        p->work[3] = p->work[2];
        if ((p->work[2] == 0) || (--p->work[2] == 0)) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 6: {
      p->work[2] = 120;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// 鬼火 1 つ, Cubit の周りで合図を待ち, 合図が来たらゼロの方へ飛ぶ, 斬られると斜めに弾かれる
// 残差はアニメを進める共通の後始末の置き場所と, 距離を求める muls の並びだけ (19 hunk), 原典は共通部分を case 20 の前に置き case 0 と case 4 の mode[2]++ を別々に持つ
// 試済: case の並べ替え 4 通り, switch の後ろに共通部分, 座標を局所変数に, 未: 共通部分への入り方の書き分け
NON_MATCH void CubitProj_Onibi(CubitProjectile* p) {
#ifdef NONMATCHING_C
  if ((p->owner->mode[0] >= ENTITY_DIE) && (p->mode[2] < 20)) {
    p->mode[2] = 20;
  }
  if (--p->work[2] == 0) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 25;
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 0));
      SET_FACING(p, p->xflip);
      p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2] = 255;
      UpdateSpriteAnimation(p);
      if (p->slot == ((CubitProjectile*)p->owner)->slot) {
        p->mode[2]++;
      }
      return;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      break;
    }
    case 6: {
      Entity* c;
      s32 x, y, len;
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 12));
      p->renderPrio = 8;
      Hitbox_SetDefs(&p->body, &sCubitProjHitboxDefs[1]);
      c = p->owner->owner;
      x = c->pos.x;
      y = c->pos.y;
      p->pos.x = Coords32_ARRAY_0836bdbc[(p->flags & X_FLIP) ? 1 : 0].x + x;
      p->pos.y = Coords32_ARRAY_0836bdbc[(p->flags & X_FLIP) ? 1 : 0].y + y;
      p->magnitude = PIXEL(3);
      VELOCITY(p)->x = pZero2->pos.x - p->pos.x;
      y = p->pos.y + PIXEL(16);
      VELOCITY(p)->y = pZero2->pos.y - y;
      len = Sqrt((VELOCITY(p)->x >> 2) * (VELOCITY(p)->x >> 2) + (VELOCITY(p)->y >> 2) * (VELOCITY(p)->y >> 2)) << 2;
      if (len != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
      }
      if (abs(VELOCITY(p)->y) > 128) {
        if (VELOCITY(p)->y > 0) {
          VELOCITY(p)->y = 128;
        } else {
          VELOCITY(p)->y = -128;
        }
        if (!(p->flags & X_FLIP)) {
          VELOCITY(p)->x = -221;
        } else {
          VELOCITY(p)->x = 221;
        }
      }
      if (!(p->owner->owner->flags & X_FLIP)) {
        if (VELOCITY(p)->x > 0) {
          VELOCITY(p)->x = -VELOCITY(p)->x;
        }
      } else {
        if (VELOCITY(p)->x < 0) {
          VELOCITY(p)->x = -VELOCITY(p)->x;
        }
      }
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->magnitude);
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->magnitude);
      PlaySound(SE_CUBIT_ONIBI);
      p->work[2] = 120;
      p->mode[2]++;
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      break;
    }
    case 8: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 13));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_DEAD) {
        p->mode[2]++;
      }
      return;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 15));
      Hitbox_SetDefs(&p->body, &sCubitProjHitboxDefs[3]);
      if (VELOCITY(p)->x > 0) {
        VELOCITY(p)->x = 181;
      } else {
        VELOCITY(p)->x = -181;
      }
      if (RANDOM(gRng) & 1) {
        VELOCITY(p)->y = 181;
        SET_YFLIP(p, TRUE);
      } else {
        VELOCITY(p)->y = -181;
      }
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, p->magnitude);
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, p->magnitude);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7:
    case 11: {
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      break;
    }
    case 1: {
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      return;
    }
    default: {
      return;
    }
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[2]++;
  }
#else
  INCFUNC("asm/func/CubitProj_Onibi.inc");
#endif
}

// Cubit の周りに炎を 1 つずつ 9 つ並べ, 掛け声と同時に回し始める合図を出し, しばらくして消える
static void CubitProj_FlameWheelSpawner(CubitProjectile* p) {
  Cubit* q = (Cubit*)p->owner;
  if ((q->mode[0] >= ENTITY_DIE) || (q->elfx != NULL) || (q->mode[1] == 11)) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      p->work[2] = 9;
      p->work[3] = 4;
      if (!(p->owner->flags & X_FLIP)) {
        p->param = 0xE8;
      } else {
        p->param = 0x18;
      }
      p->slot = 0xFF;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[3] == 0) || (--p->work[3] == 0)) {
        CubitProjectile* child;
        s32 n = 9 - p->work[2];
        s32 dy;
        Coords32 c;
        c.x = (p->owner->pos).x;
        c.y = (p->owner->pos).y;
        if (!(p->owner->flags & X_FLIP)) {
          c.x += sCubitFlameWheelOffsets[n].x;
          c.y += sCubitFlameWheelOffsets[n].y;
        } else {
          c.x += sCubitFlameWheelOffsets[8 - n].x;
          c.y += sCubitFlameWheelOffsets[8 - n].y;
        }
        p->magnitude = PIXEL(36);
        c.x = (p->owner->pos).x + Q8_MUL_FLOOR(SIN(p->param), p->magnitude);
        dy = Q8_MUL_FLOOR(COS(p->param), p->magnitude) - PIXEL(24);
        c.y = (p->owner->pos).y + dy;
        child = CreateCubitFlameWheelFlame((Entity*)p, &c, (p->owner->flags & X_FLIP) != 0, n);
        if (child != NULL) {
          child->param = p->param;
        }
        p->work[3] = 4;
        if (!(p->owner->flags & X_FLIP)) {
          p->param = (p->param - 26) & 0xFF;
        } else {
          p->param = (p->param + 26) & 0xFF;
        }
        if ((p->work[2] == 0) || (--p->work[2] == 0)) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 2: {
      p->work[2] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      PlaySound(SE_CUBIT_KAEN_GURUMA);
      p->work[2] = 32;
      p->work[3] = 32;
      p->slot = 9;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      p->work[2] = 129;
      p->work[3] = 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->work[2] = 196;
        if ((p->work[3] == 0) || (--p->work[3] == 0)) {
          SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        }
      }
      break;
    }
  }
}

// 炎の輪の炎 1 つ, 順番が来たら燃え上がり, 壁際の点を中心に回りながら輪を広げ, 最後は縮んで消える
static void CubitProj_FlameWheel(CubitProjectile* p) {
  if (((p->owner->mode[0] >= ENTITY_DIE) || (p->owner->mode[1] == 11)) && (p->mode[2] < 20)) {
    p->mode[2] = 20;
  }
  if (--p->work[2] == 0) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 25;
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 0));
      SET_FACING(p, p->xflip);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 1));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2] = 255;
      UpdateSpriteAnimation(p);
      p->work[3]++;
      if (p->work[3] >= sCubitFlameWheelWaits[p->slot]) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 20));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 21));
      p->renderPrio = 8;
      Hitbox_SetDefs(&p->body, &sCubitProjHitboxDefs[15]);
      p->work[3] = p->param;
      p->rotation = p->param << 8;
      p->magnitude = PIXEL(36);
      UNK_COORD(p)->x = Collision_FindLeftWallX((p->owner->owner->pos).x, (p->owner->owner->pos).y);
      if (Collision_FindFloorY((p->owner->owner->pos).x, (p->owner->owner->pos).y) - PIXEL(94) > (p->owner->owner->pos).y) {
        p->high = TRUE;
        UNK_COORD(p)->x += PIXEL(124);
      } else {
        p->high = FALSE;
        UNK_COORD(p)->x += PIXEL(104);
      }
      UNK_COORD(p)->y = (p->owner->owner->pos).y - PIXEL(24);
      VELOCITY(p)->x = (p->owner->owner->pos).x;
      VELOCITY(p)->y = (p->owner->owner->pos).y - PIXEL(24);
      p->param = 0x1C000;
      p->work[2] = 255;
      if (p->slot == 0 || p->slot == 3 || p->slot == 6) {
        PlaySound(SE_UNK_cb);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (!(p->flags & X_FLIP)) {
        p->rotation -= 0x1C0;
        if (((p->rotation >> 8) & 0xFF) > 0xE8) {
          p->mode[2]++;
        }
      } else {
        p->rotation += 0x1C0;
        if (((p->rotation >> 8) & 0xFF) < 0x18) {
          p->mode[2]++;
        }
      }
      if (p->high == TRUE) {
        p->magnitude += Q8_MUL_FLOOR(PIXEL(124) - p->magnitude, Q8(0.01));
      } else {
        p->magnitude += Q8_MUL_FLOOR(PIXEL(104) - p->magnitude, Q8(0.01));
      }
      VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.01));
      VELOCITY(p)->y += Q8_MUL_FLOOR(UNK_COORD(p)->y - VELOCITY(p)->y, Q8(0.01));
      p->pos.x = VELOCITY(p)->x + Q8_MUL_FLOOR(SIN(p->rotation >> 8), p->magnitude);
      p->pos.y = VELOCITY(p)->y + Q8_MUL_FLOOR(COS(p->rotation >> 8), p->magnitude);
      UpdateSpriteAnimation(p);
      p->work[2] = 255;
      break;
    }
    case 8: {
      if (!(p->flags & X_FLIP)) {
        p->rotation -= 0x1C0;
      } else {
        p->rotation += 0x1C0;
      }
      if (p->high == TRUE) {
        p->magnitude += Q8_MUL_FLOOR(PIXEL(124) - p->magnitude, Q8(0.032));
      } else {
        p->magnitude += Q8_MUL_FLOOR(PIXEL(104) - p->magnitude, Q8(0.032));
      }
      VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.032));
      VELOCITY(p)->y += Q8_MUL_FLOOR(UNK_COORD(p)->y - VELOCITY(p)->y, Q8(0.032));
      p->pos.x = VELOCITY(p)->x + Q8_MUL_FLOOR(SIN(p->rotation >> 8), p->magnitude);
      p->pos.y = VELOCITY(p)->y + Q8_MUL_FLOOR(COS(p->rotation >> 8), p->magnitude);
      UpdateSpriteAnimation(p);
      p->param -= 0x1C0;
      if (p->param <= 0) {
        p->mode[2]++;
      }
      p->work[2] = 255;
      break;
    }
    case 9: {
      if (!(p->flags & X_FLIP)) {
        p->rotation -= 0x300;
      } else {
        p->rotation += 0x300;
      }
      p->magnitude += Q8_MUL_FLOOR(0 - p->magnitude, Q8(0.094));
      VELOCITY(p)->x += Q8_MUL_FLOOR((p->owner->owner->pos).x - VELOCITY(p)->x, Q8(0.094));
      VELOCITY(p)->y += Q8_MUL_FLOOR((p->owner->owner->pos).y - PIXEL(24) - VELOCITY(p)->y, Q8(0.094));
      p->pos.x = VELOCITY(p)->x + Q8_MUL_FLOOR(SIN(p->rotation >> 8), p->magnitude);
      p->pos.y = VELOCITY(p)->y + Q8_MUL_FLOOR(COS(p->rotation >> 8), p->magnitude);
      UpdateSpriteAnimation(p);
      if (p->magnitude < PIXEL(8)) {
        p->mode[2]++;
      }
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 22));
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      if (!(p->flags & X_FLIP)) {
        p->rotation -= 0x300;
      } else {
        p->rotation += 0x300;
      }
      p->magnitude += Q8_MUL_FLOOR(0 - p->magnitude, Q8(0.094));
      VELOCITY(p)->x += Q8_MUL_FLOOR((p->owner->owner->pos).x - VELOCITY(p)->x, Q8(0.094));
      VELOCITY(p)->y += Q8_MUL_FLOOR((p->owner->owner->pos).y - PIXEL(24) - VELOCITY(p)->y, Q8(0.094));
      p->pos.x = VELOCITY(p)->x + Q8_MUL_FLOOR(SIN(p->rotation >> 8), p->magnitude);
      p->pos.y = VELOCITY(p)->y + Q8_MUL_FLOOR(COS(p->rotation >> 8), p->magnitude);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 2));
      p->work[2] = 10;
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if ((p->work[2] == 0) || (--p->work[2] == 0)) {
          SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
        }
      }
      break;
    }
  }
}

static void CubitProj_FlameRainMode0(CubitProjectile* p) {
  p->mode[1] = 1;
  p->mode[2] = 0;
}

// 部屋の決まった位置へ放物線を描いて落ちる炎, 落ち始めると火柱になって当たり判定を出す
static void CubitProj_FlameRain(CubitProjectile* p) {
  Cubit* q = (Cubit*)p->owner;
  if (q->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if ((q->elfx != NULL) && (p->mode[2] != 3)) {
    p->mode[2] = 3;
  }
  if ((p->owner->mode[1] == 11) && (p->mode[2] != 3)) {
    p->mode[2] = 3;
  }
  switch (p->mode[2]) {
    case 0: {
      s32 tx, h;
      if (p->work[1] == 0) {
        tx = Collision_FindLeftWallX(p->pos.x, p->pos.y);
        if (p->slot == 0) {
          tx += PIXEL(12);
        } else if (p->slot == 1) {
          tx += PIXEL(76);
        } else if (p->slot == 2) {
          tx += PIXEL(140);
        } else if (p->slot == 3) {
          tx += PIXEL(204);
        }
      } else {
        tx = Collision_FindLeftWallX(p->pos.x, p->pos.y);
        if (p->slot == 0) {
          tx += PIXEL(44);
        } else if (p->slot == 1) {
          tx += PIXEL(172);
        }
      }
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 16));
      p->work[2] = 50;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      h = 64 * p->work[2] * p->work[2] / 2;
      VELOCITY(p)->y = -((h - (Collision_FindFloorY(p->pos.x, p->pos.y) - p->pos.y)) / p->work[2]);
      p->work[2]--;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) {
        if (p->work[3] == 0) {
          p->work[3]++;
          SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 17));
        }
        if ((p->work[3] == 1) && IsSpriteAnimEnd(p)) {
          p->work[3]++;
          Hitbox_SetDefs(&p->body, &sCubitProjHitboxDefs[13]);
          SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 18));
        }
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->work[2] = 40;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(CM177_CUBIT_FLAME, 19));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void CubitProj_Init(CubitProjectile* p);
static void CubitProj_Update(CubitProjectile* p);
static void CubitProj_Die(CubitProjectile* p);

const ProjectileRoutine gCubitProjectileRoutine = {
    [ENTITY_INIT] = (void*)CubitProj_Init,
    [ENTITY_UPDATE] = (void*)CubitProj_Update,
    [ENTITY_DIE] = (void*)CubitProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void CubitProj_WarpFlames(CubitProjectile* p);
void CubitProj_TravelingFlame(CubitProjectile* p);
static void CubitProj_OnibiSpawner(CubitProjectile* p);
void CubitProj_Onibi(CubitProjectile* p);
static void CubitProj_FlameWheelSpawner(CubitProjectile* p);
static void CubitProj_FlameWheel(CubitProjectile* p);
static void CubitProj_FlameRainMode0(CubitProjectile* p);
static void CubitProj_FlameRain(CubitProjectile* p);

// clang-format off
static const CubitProjectileFunc sCubitProjModes[4][2] = {
    {CubitProj_WarpFlames, CubitProj_TravelingFlame},
    {CubitProj_OnibiSpawner,   CubitProj_Onibi},
    {CubitProj_FlameWheelSpawner, CubitProj_FlameWheel},
    {CubitProj_FlameRainMode0,   CubitProj_FlameRain},
};
// clang-format on

static const CubitProjectileFunc* const sCubitProjUpdates[4] = {
    sCubitProjModes[0],
    sCubitProjModes[1],
    sCubitProjModes[2],
    sCubitProjModes[3],
};

static const HitboxDef sCubitProjHitboxDefs[16] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 1,
     range : {PIXEL(3), PIXEL(0), PIXEL(14), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(3), PIXEL(0), PIXEL(14), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 1,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(3), PIXEL(0), PIXEL(14), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(3), PIXEL(0), PIXEL(14), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(2), -PIXEL(51), PIXEL(36), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {-PIXEL(11), -PIXEL(41), PIXEL(36), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(10), -PIXEL(27), PIXEL(36), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {-PIXEL(10), -PIXEL(20), PIXEL(36), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(0), -PIXEL(8), PIXEL(36), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(0), -PIXEL(9), PIXEL(30), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 5,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 5,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(0), -PIXEL(6), PIXEL(16), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(0), -PIXEL(5), PIXEL(12), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {atk : {element : ELEMENT_FLAME, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_FLAME)},
     range : {PIXEL(0), -PIXEL(6), PIXEL(16), PIXEL(22)},
     },
};  // 0x0836BBA4

// clang-format off
static const Coords32 sCubitWarpFlameOffsets[5] = {
    {PIXEL(0), PIXEL(0)},
    {-PIXEL(13), -PIXEL(9)},
    {PIXEL(11), -PIXEL(17)},
    {-PIXEL(12), -PIXEL(28)},
    {PIXEL(0), -PIXEL(38)},
};

static const Coords32 sCubitWarpPoints[5] = {
    {PIXEL(20), PIXEL(60)},
    {PIXEL(49), PIXEL(94)},
    {PIXEL(102), PIXEL(28)},
    {PIXEL(155), PIXEL(94)},
    {PIXEL(184), PIXEL(60)},
};

static const Coords32 sCubitOnibiOffsets[9] = {
    {-PIXEL(16), -PIXEL(10)},
    {-PIXEL(25), -PIXEL(21)},
    {-PIXEL(22), -PIXEL(34)},
    {-PIXEL(12), -PIXEL(44)},
    {PIXEL(0), -PIXEL(48)},
    {PIXEL(12), -PIXEL(44)},
    {PIXEL(22), -PIXEL(34)},
    {PIXEL(25), -PIXEL(21)},
    {PIXEL(16), -PIXEL(10)},
};

static const Coords32 Coords32_ARRAY_0836bdbc[2] = {
    {-PIXEL(26), -PIXEL(36)},
    {PIXEL(26), -PIXEL(36)},
};

static const Coords32 sCubitFlameWheelOffsets[9] = {
    {-PIXEL(16), -PIXEL(10)},
    {-PIXEL(25), -PIXEL(21)},
    {-PIXEL(22), -PIXEL(34)},
    {-PIXEL(12), -PIXEL(44)},
    {PIXEL(0), -PIXEL(48)},
    {PIXEL(12), -PIXEL(44)},
    {PIXEL(22), -PIXEL(34)},
    {PIXEL(25), -PIXEL(21)},
    {PIXEL(16), -PIXEL(10)},
};
// clang-format on

static const s32 sCubitFlameWheelWaits[9] = {
    123,
    122,
    121,
    63,
    62,
    61,
    3,
    2,
    1,
};
