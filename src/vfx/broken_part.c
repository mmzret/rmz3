#include "vfx/broken_part.h"

#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "random.h"
#include "vfx.h"
#include "vfx/battle.h"

typedef struct BrokenPart {
  ENTITY_HDR;                // 0x00
  ENTITY_SPRITE;             // 0x28
  s16 wallCheckDist[2];      // 0x74, 壁を調べる位置の座標からの距離 (x, y)
  bool8 flip;                // 0x78
  bool8 flyLeft;             // 0x79, 速度と加速度の x を反転する
  u16 unk_7a;                // 0x7A
  const BrokenPartDef* def;  // 0x7C
  u8 unk_80[4];              // 0x80
} BrokenPart;
static_assert(sizeof(BrokenPart) == sizeof(VFX));

typedef void (*BrokenPartFunc)(BrokenPart*);

static void BrokenPart_Init(BrokenPart*);
static void BrokenPart_Update(BrokenPart*);
static void BrokenPart_Die(BrokenPart*);

const VFXRoutine gBrokenPartRoutine = {
    [ENTITY_INIT] = (void*)BrokenPart_Init,
    [ENTITY_UPDATE] = (void*)BrokenPart_Update,
    [ENTITY_DIE] = (void*)BrokenPart_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

VFX* CreateBrokenPart(Coords32* c, const BrokenPartDef* def, u8 kind, u8 dir) {
  BrokenPart* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BROKEN_PART);
    p->pos = *c;
    p->work[0] = kind, p->work[1] = 0;
    p->flip = (dir >> 4) & 1;
    p->flyLeft = dir & 1;
    p->def = def;
  }
  return (VFX*)p;
}

static void BrokenPart_Init(BrokenPart* p) {
  const BrokenPartDef* def = p->def;
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, def->m);
  UpdateSpriteAnimation(p);
  SET_FACING(p, p->flip);
  if (p->flip) {
    p->pos.x -= (def->offset).x;
  } else {
    p->pos.x += (def->offset).x;
  }
  if (p->flyLeft != 0) {
    VELOCITY(p)->x = -(def->velocity).x - (RANDOM(gRng) & (def->velocityRandMask).x);
    UNK_COORD(p)->x = -(def->accel).x;
  } else {
    VELOCITY(p)->x = (def->velocity).x + (RANDOM(gRng) & (def->velocityRandMask).x);
    UNK_COORD(p)->x = (def->accel).x;
  }
  p->pos.y += (def->offset).y;
  VELOCITY(p)->y = (def->velocity).y + (RANDOM(gRng) & (def->velocityRandMask).y);
  UNK_COORD(p)->y = (def->accel).y;
  p->wallCheckDist[0] = def->wallCheckDist[0], p->wallCheckDist[1] = def->wallCheckDist[1];
  p->work[2] = def->lifetime;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  BrokenPart_Update(p);
}

static void BrokenPart_Fly(BrokenPart*);
static void FUN_080b6834(BrokenPart*);

static void BrokenPart_Update(BrokenPart* p) {
  static const BrokenPartFunc sBrokenPartUpdates[] = {
      BrokenPart_Fly,
      FUN_080b6834,
  };
  if ((((p->def)->flags & BROKEN_PART_IGNORE_METTAUR) == 0) && IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sBrokenPartUpdates[p->work[1]])(p);
}

static void BrokenPart_Die(BrokenPart* p) {
  const BrokenPartDef* def = p->def;
  if (def->flags & BROKEN_PART_DIE_PUFF) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
  }
  if (def->flags & BROKEN_PART_DIE_EXPLOSION_S) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
  }
  if (def->flags & BROKEN_PART_DIE_EXPLOSION) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    PlaySound(SE_ENEMY_EXPLODE);
  }
  if (def->flags & BROKEN_PART_DIE_EXPLOSION_ALT) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    PlaySound(SE_UNK_35);
  }
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 壊れた敵や物の部品を速さと加速で飛ばし, 壁に当たるか寿命が尽きると消す
// 残差 (110 対 114 命令) は 2 つ
//   1. 原典は flags & BROKEN_PART_THROUGH_WALLS を u8 の変数に取り (ands / lsls 24 / lsrs 24) r5 に残す, 1 つ目の壁判定の work[2] = 0 はその r5 (= 0) を strb する, 2 つ目は movs r0, #0 で作る
//      変数を work[2] に入れる (p->work[2] = flag) と命令が一致するが不自然なので採らない, = 0 のままだと変数は比較に畳まれて消える
//   2. 壁との距離: 原典は分岐の前に y = pos.y の写し (adds r1, r3, #0) を作り, then は adds r1, r1, r0, else は subs r1, r3, r0 (写しでなく座標から), x も同じ形
// 試済: 三項演算子 2 通り (111 命令), y = 座標; y += / y -= (else のレジスタが r1 / r2 になる), then だけ += で else は座標から引く (同じ), x を元の形に戻す
// 変数を y と x の 2 回の判定に使う形 (y を動かして判定, x を動かして判定) は x の移動が 1 か所にまとまって 106 命令, 原典は x の移動を両方の腕に持つ
// 未: flags をビットフィールドにする, Tier C の残り
NON_MATCH static void BrokenPart_Fly(BrokenPart* p) {
#ifdef NONMATCHING_C
  const BrokenPartDef* def = p->def;
  UpdateSpriteAnimation(p);
  if (def->flags & BROKEN_PART_BLINK) {
    if (p->work[2] & (1 << 0)) {
      p->flags |= DISPLAY;
    } else {
      p->flags &= ~DISPLAY;
    }
  }
  VELOCITY(p)->y += UNK_COORD(p)->y;
  p->pos.y += VELOCITY(p)->y;
  if (!(def->flags & BROKEN_PART_THROUGH_WALLS)) {
    s32 x, y;
    if (VELOCITY(p)->y > 0) {
      y = p->pos.y + p->wallCheckDist[1];
    } else {
      y = p->pos.y - p->wallCheckDist[1];
    }
    if (Collision_GetAttrAt(p->pos.x, y)) p->work[2] = 0;
    VELOCITY(p)->x += UNK_COORD(p)->x;
    p->pos.x += VELOCITY(p)->x;
    if (VELOCITY(p)->x > 0) {
      x = p->pos.x + p->wallCheckDist[0];
    } else {
      x = p->pos.x - p->wallCheckDist[0];
    }
    if (Collision_GetAttrAt(x, p->pos.y)) p->work[2] = 0;
  } else {
    VELOCITY(p)->x += UNK_COORD(p)->x;
    p->pos.x += VELOCITY(p)->x;
  }
  if (--p->work[2] == 0xFF) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    BrokenPart_Die(p);
  }
#else
  INCFUNC("asm/func/BrokenPart_Fly.inc");
#endif
}

static void FUN_080b6834(BrokenPart* _) {}
