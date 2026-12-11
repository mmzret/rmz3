#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "sound.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"

// パンテオンアクアの出すエフェクト(泡 や やられた時の破片)
typedef struct PAquaVFX {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  MotionID m_74;  // 0x74
  u32 speedIdx;   // 0x78, 破片の初速を sPAquaDebrisSpeedRows の行の 4 つから選ぶ
  s32 scale;      // 0x7C, spr.mag の x と y に入れる拡大率, 泡は膨らみながら昇る
  u16 xflip;      // 0x80, 吹き出した敵の X_FLIP, 立っていると泡を左へ飛ばす
} PAquaVFX;       // 132 bytes
static_assert(sizeof(PAquaVFX) == sizeof(VFX));

typedef void (*PAquaVFXFunc)(PAquaVFX*);

// Entity.work[1]
enum {
  PAQUA_BODY = 0,      // やられた時に残る頭のない胴体, 歩いた後に PAQUA_DEBRIS をばらまく (EnemyPAqua_Die)
  PAQUA_DEBRIS,        // やられた時の破片, モーションは呼び出し側が渡す (EnemyPAqua_Die, PAQUA_BODY)
  PAQUA_BUBBLE_SPRAY,  // 速度を与えて飛ばす泡 (EnemyPAqua_SprayBubbles)
  PAQUA_BUBBLE_3,      // 泡 (EnemyPAqua_Mode2)
  PAQUA_BUBBLE_4,      // 泡 (EnemyPAqua_Mode2)
  PAQUA_BUBBLE_5,      // 泡 (PantheonAquaModObj_Mode9, PAquaHarpoon_Fly)
  PAQUA_BUBBLE_POP,    // はじける泡 (EnemyPAqua_Die, PantheonAquaModObj_Mode0, PAQUA_BODY)
  PAQUA_UNUSED_7,      // 呼び出し元なし
};

static void PAquaVFX_Init(PAquaVFX*);
static void PAquaVFX_Update(PAquaVFX*);
static void PAquaVFX_Die(PAquaVFX*);

const VFXRoutine gPAquaVFXRoutine = {
    [ENTITY_INIT] = (void*)PAquaVFX_Init,
    [ENTITY_UPDATE] = (void*)PAquaVFX_Update,
    [ENTITY_DIE] = (void*)PAquaVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

PAquaVFX* CreatePAquaVFXBody(Coords32* c, u8 n) {
  PAquaVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_P_AQUA);
    p->work[0] = n, p->work[1] = PAQUA_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreatePAquaVFXDebris(Coords32* c, bool8 isRight, MotionID m, u32 speedIdx) {
  PAquaVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_P_AQUA);
    p->work[0] = isRight, p->work[1] = PAQUA_DEBRIS;
    p->pos.x = c->x, p->pos.y = c->y;
    p->m_74 = m, p->speedIdx = speedIdx;
  }
  return (void*)p;
}

PAquaVFX* CreatePAquaVFXBubbleSpray(Coords32* c, Coords32* d, u8 n) {
  PAquaVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_P_AQUA);
    p->work[0] = n, p->work[1] = PAQUA_BUBBLE_SPRAY;
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = d->x;
    VELOCITY(p)->y = d->y;
  }
  return p;
}

PAquaVFX* CreatePAquaVFXBubble3(Coords32* c, u8 n) {
  PAquaVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_P_AQUA);
    p->work[0] = n, p->work[1] = PAQUA_BUBBLE_3;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreatePAquaVFXBubble4(Coords32* c, u8 n, u8 xflip) {
  PAquaVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_P_AQUA);
    p->work[0] = n, p->work[1] = PAQUA_BUBBLE_4;
    p->xflip = xflip;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return (void*)p;
}

PAquaVFX* CreatePAquaVFXBubble5(Coords32* c) {
  PAquaVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_P_AQUA);
    p->work[0] = 0, p->work[1] = PAQUA_BUBBLE_5;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

PAquaVFX* CreatePAquaVFXBubblePop(Coords32* c, u8 n) {
  PAquaVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_P_AQUA);
    p->work[0] = n, p->work[1] = PAQUA_BUBBLE_POP;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

PAquaVFX* Unused_CreatePAquaVFX7(Coords32* c, u8 n) {
  PAquaVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_P_AQUA);
    p->work[0] = n, p->work[1] = PAQUA_UNUSED_7;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

static void PAquaVFX_InitKind0(PAquaVFX*);
static void PAquaVFX_InitKind1(PAquaVFX*);
static void PAquaVFX_InitKind2(PAquaVFX*);
static void PAquaVFX_InitKind3(PAquaVFX*);
static void PAquaVFX_InitKind4(PAquaVFX*);
static void PAquaVFX_InitKind5(PAquaVFX*);
static void PAquaVFX_InitKind6(PAquaVFX*);
static void PAquaVFX_InitKind7(PAquaVFX*);

static void PAquaVFX_Init(PAquaVFX* p) {
  static const PAquaVFXFunc sPAquaVFXInits[8] = {
      [PAQUA_BODY] = PAquaVFX_InitKind0,
      [PAQUA_DEBRIS] = PAquaVFX_InitKind1,
      [PAQUA_BUBBLE_SPRAY] = PAquaVFX_InitKind2,
      [PAQUA_BUBBLE_3] = PAquaVFX_InitKind3,
      [PAQUA_BUBBLE_4] = PAquaVFX_InitKind4,
      [PAQUA_BUBBLE_5] = PAquaVFX_InitKind5,
      [PAQUA_BUBBLE_POP] = PAquaVFX_InitKind6,
      [PAQUA_UNUSED_7] = PAquaVFX_InitKind7,
  };
  p->work[2] = 0xFF;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  (sPAquaVFXInits[p->work[1]])(p);
  PAquaVFX_Update(p);
}

static void PAquaVFX_InitKind0(PAquaVFX* p) {
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
    VELOCITY(p)->x = PIXEL(3) / 8;  // 右
  } else {
    SET_FACING(p, TRUE);
    VELOCITY(p)->x = -PIXEL(3) / 8;  // 左
  }
  VELOCITY(p)->y = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
}

static void PAquaVFX_InitKind1(PAquaVFX* p) {
  EnableSpriteAnimation_Normal(p);
  VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;
  p->work[2] = (RANDOM(gRng) & 7) + 0x7F;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
}

static void PAquaVFX_InitKind2(PAquaVFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->scale = Q8(1);
  (p->spr).mag.x = Q8(1);
  (p->spr).mag.y = p->scale;
  p->angle = RANDOM(gRng);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
}

static void PAquaVFX_InitKind3(PAquaVFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->scale = Q8(1);
  (p->spr).mag.x = Q8(1);
  (p->spr).mag.y = p->scale;
  p->angle = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
}

// 残差は mode[1] に入れる 4 のレジスタ (原典 r1, こちら r0) と置き場所だけ, InitKind3/5 は同じ形で一致する
// 原典は movs r1, #4 を表の 2 回目の読み出し (ldr r0, [r0, #4]) の前に置く, Kind3/5 は同じ C で値の movs が onUpdate の str の後に来て一致するので, 値が 4 (オフセットと同じ値) なことが効いていると見ている
// Tier C は試済 (static inline で mode を設定, mode[2]/mode[3] の連鎖代入), 未: Tier D
NON_MATCH static void PAquaVFX_InitKind4(PAquaVFX* p) {
#ifdef NONMATCHING_C
  EnableSpriteAnimation_Affine(p);
  p->scale = Q8(1);
  (p->spr).mag.x = Q8(1);
  (p->spr).mag.y = p->scale;
  p->angle = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 4, p->mode[2] = 0, p->mode[3] = 0;
#else
  INCFUNC("asm/func/PAquaVFX_InitKind4.inc");
#endif
}

static void PAquaVFX_InitKind5(PAquaVFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->scale = Q8(1);
  (p->spr).mag.x = Q8(1);
  (p->spr).mag.y = p->scale;
  p->angle = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 5, p->mode[2] = 0, p->mode[3] = 0;
}

static void PAquaVFX_InitKind6(PAquaVFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->scale = Q8(1);
  (p->spr).mag.x = Q8(1);
  (p->spr).mag.y = p->scale;
  p->angle = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 6, p->mode[2] = 0, p->mode[3] = 0;
}

static void PAquaVFX_InitKind7(PAquaVFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->scale = Q8(1);
  (p->spr).mag.x = Q8(1);
  (p->spr).mag.y = p->scale;
  p->angle = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 7, p->mode[2] = 0, p->mode[3] = 0;
}

static void PAquaVFX_UpdateBody(PAquaVFX*);
static void PAquaVFX_UpdateDebris(PAquaVFX*);
static void PAquaVFX_UpdateBubbleSpray(PAquaVFX*);
static void PAquaVFX_UpdateBubble3(PAquaVFX*);
static void PAquaVFX_UpdateBubble4(PAquaVFX*);
static void PAquaVFX_UpdateBubble5(PAquaVFX*);
static void PAquaVFX_UpdateBubblePop(PAquaVFX*);
static void PAquaVFX_Mode7(PAquaVFX*);

static const Coords32* const sPAquaDebrisSpeeds[6];

static void PAquaVFX_Update(PAquaVFX* p) {
  static const PAquaVFXFunc sPAquaVFXModes[8] = {
      PAquaVFX_UpdateBody,
      PAquaVFX_UpdateDebris,
      PAquaVFX_UpdateBubbleSpray,
      PAquaVFX_UpdateBubble3,
      PAquaVFX_UpdateBubble4,
      PAquaVFX_UpdateBubble5,
      PAquaVFX_UpdateBubblePop,
      PAquaVFX_Mode7,
  };  // 0x0836EC44
  if (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    PAquaVFX_Die(p);
    return;
  }
  (sPAquaVFXModes[p->mode[1]])(p);
}

static void PAquaVFX_Die(PAquaVFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 落ちながら 20 フレームごとに泡を出し, 地形に着くか 60 フレーム経つと煙と破片になって消える
static void PAquaVFX_UpdateBody(PAquaVFX* p) {
  TileAttr attr;
  if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    {
      u32 n = RANDOM(gRng) & 3;
      Coords32 c;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 16), n);
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 17), n);
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 18), n);
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 19), n);
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 20), n);
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 21), n);
    }
    PlaySound(SE_UNK_31);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM)) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    PlaySound(SE_UNK_31);
    {
      u32 n = RANDOM(gRng) & 3;
      Coords32 c;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 16), n);
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 17), n);
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 18), n);
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 19), n);
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 20), n);
      CreatePAquaVFXDebris(&c, p->work[0], MOTION(OM039_PANTHEON_AQUA, 21), n);
    }
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      VELOCITY(p)->y = 0;
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 10));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 8;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (p->work[2] % 20 == 0) {
        Coords32 c = p->pos;
        c.y -= RANDOM(gRng) & 0x7FF;
        // IDIOM(plus-minus-n)
        c.x += (RANDOM(gRng) & 0x7FF) - PIXEL(4);
        CreatePAquaVFXBubblePop(&c, 0);
        CreatePAquaVFXBubblePop(&c, 1);
      }
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// モーションと speedIdx で決まる向きへ点滅しながら飛び, 床に着くか時間切れで煙になって消える
static void PAquaVFX_UpdateDebris(PAquaVFX* p) {
  TileAttr attr;
  if (--p->work[2] == 0 || ((attr = Collision_GetAttrAt(p->pos.x, p->pos.y)) != 0 && !(attr & TATTR_SOFT_PLATFORM) && VELOCITY(p)->y > 0)) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sPAquaDebrisSpeeds[p->m_74 % 6];
      VELOCITY(p)->y = speeds[p->speedIdx].y + (RANDOM(gRng) & 0x1F);
      VELOCITY(p)->x = speeds[p->speedIdx].x - (RANDOM(gRng) & 0x3F);
      SetSpriteAnimation(p, p->m_74);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (++p->work[3] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 膨らみながら毎フレーム向きを乱数で変え, 与えられた速さを少しずつ落として漂う
static void PAquaVFX_UpdateBubbleSpray(PAquaVFX* p) {
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 0) {
        p->work[2] = RANDOM(gRng) % 10 + 26;
        SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 12));
      } else {
        p->work[2] = (RANDOM(gRng) & 7) + 20;
        SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 13));
        p->renderPrio = 25;
      }
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (++p->work[3] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->scale += Q8_MUL_FLOOR(Q8(1.5) - p->scale, Q8(0.16));
      (p->spr).mag.x = p->scale;
      (p->spr).mag.y = p->scale;
      p->angle = RANDOM(gRng);
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.071));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.071));
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 1.5 倍まで膨らみながら点滅して昇り, 10 から 17 フレームで消える
static void PAquaVFX_UpdateBubble3(PAquaVFX* p) {
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      p->work[2] = (RANDOM(gRng) & 7) + 10;
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 12));
      } else {
        SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 13));
        p->renderPrio = 25;
      }
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (++p->work[3] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->scale += Q8_MUL_FLOOR(Q8(1.5) - p->scale, Q8(0.16));
      (p->spr).mag.x = p->scale;
      (p->spr).mag.y = p->scale;
      VELOCITY(p)->y += Q8_MUL_FLOOR(-PIXEL(1) - VELOCITY(p)->y, Q8(0.063));
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 膨らみながら横へ勢いよく飛び出し, 減速しつつ上か下へ流れていく
static void PAquaVFX_UpdateBubble4(PAquaVFX* p) {
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      p->work[2] = RANDOM(gRng) % 12 + 20;
      p->work[3] = RANDOM(gRng) % 12;
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 12));
      if (p->xflip == 0) {
        VELOCITY(p)->x = (RANDOM(gRng) & 0x7F) + PIXEL(1.75);
      } else {
        VELOCITY(p)->x = -PIXEL(1.75) - (RANDOM(gRng) & 0x7F);
      }
      if (p->work[0] == 0) {
        UNK_COORD(p)->y = (RANDOM(gRng) & 0xFF) + PIXEL(0.125);
      } else {
        UNK_COORD(p)->y = -PIXEL(0.125) - (RANDOM(gRng) & 0xFF);
      }
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y = 0;
      p->work[3] = 0;
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] == 0 || --p->work[3] == 0) {
        p->flags |= DISPLAY;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->work[3]++;
      p->scale += Q8_MUL_FLOOR(Q8(1.5) - p->scale, Q8(0.16));
      (p->spr).mag.x = p->scale;
      (p->spr).mag.y = p->scale;
      p->angle = RANDOM(gRng);
      VELOCITY(p)->y += Q8_MUL_FLOOR(UNK_COORD(p)->y - VELOCITY(p)->y, Q8(0.063));
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.024));
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 点滅しながら上向きに 1 ピクセルの速さへ近づいて昇り, 18 から 23 フレームで消える
static void PAquaVFX_UpdateBubble5(PAquaVFX* p) {
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      p->work[2] = RANDOM(gRng) % 6 + 18;
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 12));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (++p->work[3] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      VELOCITY(p)->y += Q8_MUL_FLOOR(-PIXEL(1) - VELOCITY(p)->y, Q8(0.063));
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 膨らみつつ乱数で決めた横向きの速さへ流されながら昇り, 30 から 35 フレームで消える
static void PAquaVFX_UpdateBubblePop(PAquaVFX* p) {
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      p->work[2] = RANDOM(gRng) % 6 + 30;
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 14));
      } else {
        SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 15));
      }
      // IDIOM(plus-minus-n)
      UNK_COORD(p)->x = (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (++p->work[3] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->scale += Q8_MUL_FLOOR(Q8(1.5) - p->scale, Q8(0.16));
      (p->spr).mag.x = p->scale;
      (p->spr).mag.y = p->scale;
      VELOCITY(p)->y += Q8_MUL_FLOOR(-PIXEL(1) - VELOCITY(p)->y, Q8(0.063));
      VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.063));
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void PAquaVFX_Mode7(PAquaVFX* p) {
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 12));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 破片の初速, モーションごとに 4 通りあり, CreatePAquaVFXDebris の speedIdx で選ぶ
// clang-format off
static const Coords32 sPAquaDebrisSpeedRows[6][4] = {
    {{PIXEL(1.125), -PIXEL(2)}, {-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)}, {PIXEL(1.125), -PIXEL(1.375)}},
    {{-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)}, {PIXEL(1.125), -PIXEL(1.375)}, {PIXEL(1.125), -PIXEL(2)}},
    {{-PIXEL(0.6875), -PIXEL(2)}, {PIXEL(1.125), -PIXEL(1.375)}, {PIXEL(1.125), -PIXEL(2)}, {-PIXEL(0.6875), -PIXEL(1.375)}},
    {{-PIXEL(0.375), -PIXEL(1.375)}, {PIXEL(0.375), -PIXEL(2)}, {PIXEL(0.625), -PIXEL(1.375)}, {-PIXEL(0.625), -PIXEL(2)}},
    {{-PIXEL(0.625), -PIXEL(1.375)}, {PIXEL(0.375), -PIXEL(2)}, {-PIXEL(0.375), -PIXEL(1.375)}, {PIXEL(0.625), -PIXEL(2)}},
    {{PIXEL(0.625), -PIXEL(2)}, {-PIXEL(0.625), -PIXEL(1.375)}, {PIXEL(0.375), -PIXEL(2)}, {-PIXEL(0.375), -PIXEL(1.375)}},
};
// clang-format on

static const Coords32* const sPAquaDebrisSpeeds[6] = {
    sPAquaDebrisSpeedRows[0],
    sPAquaDebrisSpeedRows[1],
    sPAquaDebrisSpeedRows[2],
    sPAquaDebrisSpeedRows[3],
    sPAquaDebrisSpeedRows[4],
    sPAquaDebrisSpeedRows[5],
};  // 0x0836ED24
