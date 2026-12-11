#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "mod.h"
#include "motion.h"
#include "random.h"
#include "solid.h"
#include "stagerun.h"
#include "system_data.h"

typedef struct Seagulls {
  HITBOX_ENTITY_HDR;
  s32 homeX;     // 0xB4, 生成役のいる x, 降りてくるカモメはこの近くに降りる
  s32 targetX;   // 0xB8, 降りてくるカモメ (Kind1) が降りる x
  u8 unk_bc[8];  // 0xBC
} Seagulls;
static_assert(sizeof(Seagulls) == sizeof(Solid));

static void Seagulls_Init(Seagulls* p);
static void Seagulls_Update(Seagulls* p);
static void Seagulls_Die(Seagulls* p);

const SolidRoutine gSeagullsRoutine = {
    [ENTITY_INIT] = (void*)Seagulls_Init,
    [ENTITY_UPDATE] = (void*)Seagulls_Update,
    [ENTITY_DIE] = (void*)Seagulls_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Seagulls* CreateSeagulls(Entity* q, u8 t, u8 param_3) {
  Seagulls* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_SEAGULLS);
    p->owner = (void*)q;
    p->pos = q->pos;
    p->work[0] = t, p->work[1] = param_3;
  }
  return p;
}

static void Seagulls_InitKind0(Seagulls* p);
static void Seagulls_InitKind1(Seagulls* p);
static void Seagulls_InitKind2(Seagulls* p);

static void Seagulls_Init(Seagulls* p) {
  switch (p->work[0]) {
    case 0: {
      Seagulls_InitKind0(p);
      break;
    }
    case 1: {
      Seagulls_InitKind1(p);
      break;
    }
    case 2: {
      Seagulls_InitKind2(p);
      break;
    }
  }
}

static void Seagulls_UpdateKind0(Seagulls* p);
static void Seagulls_UpdateKind1(Seagulls* p);
static void Seagulls_UpdateKind2(Seagulls* p);

static void Seagulls_Update(Seagulls* p) {
  switch (p->work[0]) {
    case 0: {
      Seagulls_UpdateKind0(p);
      break;
    }
    case 1: {
      Seagulls_UpdateKind1(p);
      break;
    }
    case 2: {
      Seagulls_UpdateKind2(p);
      break;
    }
  }
}

static void Seagulls_DieKind0(Seagulls* p);
static void Seagulls_DieKind1(Seagulls* p);
static void Seagulls_DieKind2(Seagulls* p);

static void Seagulls_Die(Seagulls* p) {
  switch (p->work[0]) {
    case 0: {
      Seagulls_DieKind0(p);
      break;
    }
    case 1: {
      Seagulls_DieKind1(p);
      break;
    }
    case 2: {
      Seagulls_DieKind2(p);
      break;
    }
  }
}

static void Seagulls_InitKind0(Seagulls* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  if (!FLAG(gSystemSaveData.flags, MOD_SEAGULLS)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->link = (void*)CreateSeagulls((void*)p, 1, 0);
  p->homeX = p->pos.x;
  p->work[2] = 0, p->work[3] = 0;
  Seagulls_Update(p);
}

// 画面の左端の外から出てきて, 生成役の右の少し離れたところに降りる準備をする
// 残差は降りる x のずらし量で, 目標は (乱数 << 8) + PIXEL(32) を先に作ってから homeX に足す
//   原典は左右どちらも (r << 8) と PIXEL(32) を別々に足してから homeX に足す / homeX から引く (adds 0x2000 が残る), こちらは fold が PIXEL(r + 32) や (homeX + C) にまとめる
//   一致済みの Seagulls_InitKind2 は d.x = (r & 0x7F) + PIXEL(0.5), pos.y += PIXEL(32 - r) と書いていて, homeX に足す形の手本はない
// Tier A は試済 (homeX + (PIXEL(r) + PIXEL(32)), 局所変数 dx, 足す順の入れ替え, PIXEL(r + 32)), dx = PIXEL(r) + PIXEL(32) を別の文にすると式の形は合うが, 原典は &p->targetX を乱数より前に作る (代入を 1 文で書いた並び) のでそこがずれる
//   左右それぞれ 5 通りのずらし量 × 足す向き 2 通りを総当たり: 足す側は (PIXEL(r) + PIXEL(32)) + p->homeX で 2 か所差まで縮むが乱数と homeX の読む順が残り, 引く側はどれも (r + 32) << 8 に畳まれる
// PIXEL(n) は n * 256 なので PIXEL(r) + PIXEL(32) は (r + 32) * 256 にまとめられる, ((r) << 8) + PIXEL(32) にすると命令数は合う (121) が, 32px が homeX 側へ寄せ直される (homeX の前後どちらに書いても同じ)
// 未: ずらし量を返す static inline, Tier C
NON_MATCH static void Seagulls_InitKind1(Seagulls* p) {
#ifdef NONMATCHING_C
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM218_SEAGULL, 0));
  p->spr.oam.priority = 3;
  p->renderPrio = 29;
  p->homeX = p->pos.x;
  SET_FACING(p, TRUE);
  if (p->flags & X_FLIP) {
    p->pos.x = CAM->pos.x - PIXEL(136);
    p->targetX = p->homeX + PIXEL((RANDOM(gRng) & 0x3F) + 32);
    VELOCITY(p)->x = 0;
  } else {
    p->pos.x = CAM->pos.x + PIXEL(136) - 1;
    p->targetX = p->homeX - PIXEL((RANDOM(gRng) & 0x3F) + 32);
    VELOCITY(p)->x = 0;
  }
  p->work[2] = 0;
  Seagulls_Update(p);
#else
  INCFUNC("asm/func/Seagulls_InitKind1.inc");
#endif
}

// 画面の左右どちらかの外から, 少しずらした高さで横切りはじめる
static void Seagulls_InitKind2(Seagulls* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM218_SEAGULL, 2));
  p->spr.oam.priority = 3;
  p->renderPrio = 30;
  p->homeX = p->pos.x;
  SET_FACING(p, RANDOM(gRng) & 1);
  if (p->flags & X_FLIP) {
    p->pos.x = CAM->pos.x - PIXEL(136);
    VELOCITY(p)->x = (RANDOM(gRng) & 0x7F) + PIXEL(0.5);
  } else {
    p->pos.x = CAM->pos.x + PIXEL(136) - 1;
    VELOCITY(p)->x = -PIXEL(0.5) - (RANDOM(gRng) & 0x7F);
  }
  p->pos.y += PIXEL(32 - (RANDOM(gRng) & 0x3F));
  Seagulls_Update(p);
}

// 降りてくるカモメ (Kind1) を1羽ずつ出し直し, 横切るカモメ (Kind2) をときどき出す
static void Seagulls_UpdateKind0(Seagulls* p) {
  if (p->pos.x < CAM->pos.x - PIXEL(660)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->link != NULL) {
    if (((Entity*)p->link)->mode[0] >= ENTITY_DIE) {
      p->link = NULL;
      p->work[3] = RANDOM(gRng) & 0x3F;
    }
  } else if (p->work[3]++ > 120) {
    p->link = (void*)CreateSeagulls((Entity*)p, 1, 0);
  }
  if (p->work[2]++ > 240) {
    CreateSeagulls((Entity*)p, 2, 0);
    p->work[2] = RANDOM(gRng) & 0x3F;
  }
}

// 生成役の近くまで飛んできて折り返し, また戻る, を繰り返し, 生成役が消えたら画面外へ飛び去る
// 残差は Seagulls_InitKind1 と同じ降りる x のずらし量で, 目標は (乱数 << 8) + PIXEL(32) を先に作ってから homeX に足す
// Tier A は試済 (homeX + (PIXEL(r) + PIXEL(32)), 局所変数, 足す順の入れ替え, s32 / u32 キャスト, * 256 の直書き)
NON_MATCH static void Seagulls_UpdateKind1(Seagulls* p) {
#ifdef NONMATCHING_C
  if (p->mode[2] == 0) {
    if (((Entity*)p->owner)->mode[0] >= ENTITY_DIE) {
      p->mode[2]++;
    }
  } else {
    p->work[2] = 15;
  }
  UpdateSpriteAnimation(p);
  switch (p->mode[1]) {
    case 0: {
      p->pos.x += VELOCITY(p)->x;
      if (p->flags & X_FLIP) {
        if (VELOCITY(p)->x < PIXEL(1.75)) {
          VELOCITY(p)->x += 4;
        } else if (p->motion.cmdIdx == 3) {
          GotoSpriteAnimation(p, MOTION(OM218_SEAGULL, 0), 3, 4);
        }
        if ((p->work[2] != 15) && (p->targetX < p->pos.x)) {
          UNK_COORD(p)->x = VELOCITY(p)->x / 24;
          p->mode[1]++;
        }
      } else {
        if (VELOCITY(p)->x > -PIXEL(1.75)) {
          VELOCITY(p)->x -= 4;
        } else if (p->motion.cmdIdx == 3) {
          GotoSpriteAnimation(p, MOTION(OM218_SEAGULL, 0), 3, 4);
        }
        if ((p->work[2] != 15) && (p->targetX > p->pos.x)) {
          UNK_COORD(p)->x = VELOCITY(p)->x / 24;
          p->mode[1]++;
        }
      }
      if (p->work[2] == 15) {
        if (p->flags & X_FLIP) {
          if ((p->pos.x > PIXEL(1104)) || (p->pos.x > CAM->pos.x + PIXEL(152) - 1)) {
            SET_SOLID_ROUTINE(p, ENTITY_DIE);
          }
        } else if (p->pos.x < CAM->pos.x - PIXEL(152)) {
          SET_SOLID_ROUTINE(p, ENTITY_DIE);
        }
      }
      break;
    }
    case 1: {
      SetSpriteAnimation(p, MOTION(OM218_SEAGULL, 1));
      SET_FACING(p, !(p->flags & X_FLIP));
      UpdateSpriteAnimation(p);
      p->work[2]++;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 2: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x -= UNK_COORD(p)->x;
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM218_SEAGULL, 0));
        UpdateSpriteAnimation(p);
        if (p->flags & X_FLIP) {
          p->targetX = p->homeX + PIXEL((RANDOM(gRng) & 0x3F) + 32);
        } else {
          p->targetX = p->homeX - PIXEL((RANDOM(gRng) & 0x3F) + 32);
        }
        p->mode[1] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Seagulls_UpdateKind1.inc");
#endif
}

// 横に飛んでいき, 画面の外かマップの右端を越えたら消える
static void Seagulls_UpdateKind2(Seagulls* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  if (p->flags & X_FLIP) {
    if (p->pos.x > PIXEL(1104)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    } else if (p->pos.x > CAM->pos.x + PIXEL(152) - 1) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    }
  } else if (p->pos.x < CAM->pos.x - PIXEL(152)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

static void Seagulls_DieKind0(Seagulls* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }

static void Seagulls_DieKind1(Seagulls* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }

static void Seagulls_DieKind2(Seagulls* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }
