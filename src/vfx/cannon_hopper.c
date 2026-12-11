#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "sound.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world_collision.h"

// キャノンホッパー撃破時に飛び散る部品

// Entity.work[0]
enum {
  DEBRIS_BODY = 0,  // 砲身と胴体がひとかたまりになった上半身 (CannonHopper_Death1)
  DEBRIS_PART,      // 脚や小さな部品, work[1] で gCannonHopperDebrisPartMotions を引く (CannonHopper_Death0, Death2)
};

static void CannonHopperDebris_Init(VFX*);
static void CannonHopperDebris_Update(VFX*);
static void CannonHopperDebris_Die(VFX*);
static const VFXFunc sCannonHopperDebrisInits[2];
static const VFXFunc sCannonHopperDebrisUpdates[2];
extern const MotionID gCannonHopperDebrisPartMotions[3];

const VFXRoutine gCannonHopperDebrisRoutine = {
    [ENTITY_INIT] = CannonHopperDebris_Init,
    [ENTITY_UPDATE] = CannonHopperDebris_Update,
    [ENTITY_DIE] = CannonHopperDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

VFX* CreateCannonHopperDebrisBody(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CANNON_HOPPER_DEBRIS);
    p->work[0] = DEBRIS_BODY;
    p->owner = e;
  }
  return p;
}

void CreateCannonHopperDebrisParts(Entity* e, Coords32* c) {
  s32 i;
  for (i = 0; i < 3; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_CANNON_HOPPER_DEBRIS);
      p->work[0] = DEBRIS_PART, p->work[1] = i;
      p->owner = e;
      p->pos.x = c->x, p->pos.y = c->y;
    }
  }
}

static void CannonHopperDebris_Init(VFX* p) { (sCannonHopperDebrisInits[p->work[0]])(p); }

static void CannonHopperDebris_Update(VFX* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sCannonHopperDebrisUpdates[p->work[0]])(p);
}

static void CannonHopperDebris_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 親の位置, 向き, 勢いを引き継いだ上半身を出す
static void CannonHopperDebris_InitBody(VFX* p) {
  Entity* q = p->owner;
  Coords32* c = &q->pos;
  bool8 xflip = (q->flags & X_FLIP) != 0;
  bool8 yflip = (q->flags & Y_FLIP) != 0;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 6));
  SET_FACING(p, xflip);
  SET_YFLIP(p, yflip);
  p->pos.x = c->x;
  p->pos.y = c->y;
  VELOCITY(p)->x = VELOCITY(q)->x;
  p->work[3] = (q->mode[3] == 1 || q->mode[3] == 2);
  VELOCITY(p)->y = p->work[3] ? VELOCITY(q)->y : 0;
  p->work[2] = 22;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  CannonHopperDebris_Update(p);
}

// 上半身, 滑りながら減速して落ち, 時間が来るか着地すると部品と煙を出して消える
// 残差 (88 対 88 命令, 並びは一致): Y_FLIP で上下 2px ずらす着地判定の y で, 原典は pos.y を r2, ずらした y を r3 に置く (こちらは逆)
//   形の似た一致済みの ShellcrawlerDebris_UpdateBody は判定を pos そのままで行うので, このずらしの部分には手本がない
// 試済: 三項演算子, if/else で += -=, 局所変数の宣言順, Coords32 ポインタ経由, pos.y を局所変数に受けてからずらす (宣言 3 通り, 同じか悪化)
// 判定の y を三項演算子で Collision_GetAttrAt に直接渡す (読み込みが分岐の後へ回る), cyberelf.c と同じく Coords32 c に if/else で組み立てる (89 命令) も試済
// 未: x を変数にしない, Tier C の残り
NON_MATCH void CannonHopperDebris_UpdateBody(VFX* p) {
#ifdef NONMATCHING_C
  p->pos.x += VELOCITY(p)->x;
  VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.96));
  p->pos.y += VELOCITY(p)->y;
  if (p->work[3] != 0) {
    VELOCITY(p)->y += 32;
    if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  }
  UpdateSpriteAnimation(p);
  p->work[2]--;
  if (p->work[3] != 0) {
    s32 x = p->pos.x;
    s32 y = p->pos.y - PIXEL(2);
    if (p->flags & Y_FLIP) {
      y = p->pos.y + PIXEL(2);
    }
    if (Collision_GetAttrAt(x, y)) {
      p->work[2] = 0;
    }
  } else {
    s32 y = Collision_FindFloorY(p->pos.x, p->pos.y);
    if (p->pos.y > y) {
      p->pos.y = y;
    }
  }
  if (p->work[2] == 0) {
    CreateCannonHopperDebrisParts(p->owner, &p->pos);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
#else
  INCFUNC("asm/func/CannonHopperDebris_UpdateBody.inc");
#endif
}

// 部品を出す, 番号 0, 1, 2 を左, 真上, 右に割り当てて跳ね上げる (親が左右反転していれば左右も入れ替える)
static void CannonHopperDebris_InitPart(VFX* p) {
  Entity* q = p->owner;
  bool8 flip = (q->flags & X_FLIP) != 0;
  u32 partIdx = p->work[1];
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SET_FACING(p, flip ^ (partIdx == 1));  // 0 番と 1 番は同じ絵の左右の脚なので, 1 番だけ反転して描く
  SET_YFLIP(p, (q->flags & Y_FLIP) != 0);
  SetSpriteAnimation(p, gCannonHopperDebrisPartMotions[partIdx]);
  if (flip) partIdx = 2 - partIdx;
  // IDIOM(plus-minus-n)
  VELOCITY(p)->x = PIXEL(partIdx - 1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
  VELOCITY(p)->y = -PIXEL(2) - (RANDOM(gRng) & 0x1FF);
  p->work[2] = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  CannonHopperDebris_Update(p);
}

// 脚や小さな部品, 点滅しながら放物線を描いて落ち, 地形に当たると煙を出して消える
static void CannonHopperDebris_UpdatePart(VFX* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  UpdateSpriteAnimation(p);
  p->work[2]++;
  if (p->work[2] & 1) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

static const VFXFunc sCannonHopperDebrisInits[2] = {
    [DEBRIS_BODY] = CannonHopperDebris_InitBody,
    [DEBRIS_PART] = CannonHopperDebris_InitPart,
};

static const VFXFunc sCannonHopperDebrisUpdates[2] = {
    [DEBRIS_BODY] = CannonHopperDebris_UpdateBody,
    [DEBRIS_PART] = CannonHopperDebris_UpdatePart,
};

const MotionID gCannonHopperDebrisPartMotions[3] = {
    MOTION(OM220_CANNON_HOPPER, 8),
    MOTION(OM220_CANNON_HOPPER, 8),
    MOTION(OM220_CANNON_HOPPER, 9),
};
