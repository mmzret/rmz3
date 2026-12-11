#include "vfx/debris.h"

#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "vfx.h"
#include "vfx/battle.h"

/*
  敵や物が壊れたときに飛び散る破片の汎用処理
  破片の絵は持たず, 呼び出し側が自分の部品のモーションの配列を渡す
  20 種類以上の敵のほか, ステージのオブジェクト (スノーボード, Icebon の氷塊など) や弾, チルドレの攻撃の煙にも使われる

  生成関数は 2 系統ある
    - DEBRIS_0..2: 破片を len 個まとめて出す (FUN_080b7f70 など)
        i 番目の破片は motions[i] を使い, i - 1 ピクセル/フレーム ほどの横速度で左右に散る (親が X_FLIP なら左右反転)
        点滅しながら放物線で落ちて, 着地すると煙を出して消える
    - DEBRIS_3..4: 破片を 1 つだけ, 指定した軌道で飛ばす (FUN_080b834c など)
        motions[0] を使い, dc が初速, y が重力 (毎フレーム d.y に足す), frame が寿命

  生成関数ごとの違いは次のフィールドと引数だけ
    - unk_78: 0 以外なら, 敵がメットールに置き換わっているときに表示せず消える
    - unk_79: 着地したときの煙, 0 なら BATTLE_VFX_PUFF, 1 なら BATTLE_VFX_EXPLOSION_S (DEBRIS_4 は常に BATTLE_VFX_EXPLOSION)
    - palID, renderPrio: 引数で受け取る版がある
*/

typedef void (*DebrisFunc)(Debris*);

// Entity.work[0]
enum DebrisKind {
  DEBRIS_0,  // 複数の破片を放物線で飛ばし, 点滅させて着地で消す
  DEBRIS_1,  // DEBRIS_0 と同じだが重力が弱い
  DEBRIS_2,  // DEBRIS_0 と同じだが 24 フレームは着地しない
  DEBRIS_3,  // 1 つを指定の軌道で飛ばし, 寿命で消す (切断死の片割れ, チルドレの煙など)
  DEBRIS_4,  // DEBRIS_3 と同じだが地形に当たっても消える
};

static const u8 sDebrisInitModes[5];

static void Debris_Init(Debris*);
static void Debris_Update(Debris*);
static void Debris_Die(Debris*);

const VFXRoutine gDebrisRoutine = {
    [ENTITY_INIT] = (void*)Debris_Init,
    [ENTITY_UPDATE] = (void*)Debris_Update,
    [ENTITY_DIE] = (void*)Debris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void FUN_080b7f70(Entity* e, Coords32* c, MotionID* motions, u8 len) {
  s32 i;
  for (i = 0; i < len; i++) {
    Debris* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_DEBRIS);
      p->work[0] = DEBRIS_0, p->work[1] = i;
      p->owner = e;
      p->anim74 = motions;
      p->pos.x = c->x, p->pos.y = c->y;
      p->unk_78 = 1, p->unk_79 = 0;
    }
  }
}

void FUN_080b7ffc(Entity* e, Coords32* c, MotionID* motions, u8 len) {
  s32 i;
  for (i = 0; i < len; i++) {
    Debris* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_DEBRIS);
      p->work[0] = DEBRIS_0, p->work[1] = i;
      p->owner = e;
      p->anim74 = motions;
      p->pos.x = c->x, p->pos.y = c->y;
      p->unk_78 = 0, p->unk_79 = 0;
    }
  }
}

void FUN_080b8080(Enemy* e, Coords32* c, MotionID* motions, u8 len, u8 r4) {
  s32 i;
  for (i = 0; i < len; i++) {
    Debris* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_DEBRIS);
      p->work[0] = DEBRIS_0, p->work[1] = i;
      p->owner = (void*)e;
      p->anim74 = motions;
      p->pos.x = c->x, p->pos.y = c->y;
      p->palID = r4;
      p->unk_78 = 1, p->unk_79 = 0;
    }
  }
}

static void Unused_080b8114(Entity* e, Coords32* c, MotionID* motions, u8 len) {
  s32 i;
  for (i = 0; i < len; i++) {
    Debris* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_DEBRIS);
      p->work[0] = DEBRIS_1, p->work[1] = i;
      p->owner = e;
      p->anim74 = motions;
      p->pos.x = c->x, p->pos.y = c->y;
      p->unk_78 = 1, p->unk_79 = 0;
    }
  }
}

void FUN_080b81a0(Entity* e, Coords32* c, MotionID* motions, u8 len) {
  s32 i;
  for (i = 0; i < len; i++) {
    Debris* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_DEBRIS);
      p->work[0] = DEBRIS_1, p->work[1] = i;
      p->owner = e;
      p->anim74 = motions;
      p->pos.x = c->x, p->pos.y = c->y;
      p->unk_78 = 0, p->unk_79 = 0;
    }
  }
}

void FUN_080b822c(Enemy* e, Coords32* c, MotionID* motions, u8 len, u8 r4) {
  s32 i;
  for (i = 0; i < len; i++) {
    Debris* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_DEBRIS);
      p->work[0] = DEBRIS_1, p->work[1] = i;
      p->owner = (void*)e;
      p->anim74 = motions;
      p->pos.x = c->x, p->pos.y = c->y;
      p->unk_78 = 1, p->unk_79 = 1;
      p->palID = r4;
    }
  }
}

void FUN_080b82c0(Entity* e, Coords32* c, MotionID* motions, u8 len) {
  s32 i;
  for (i = 0; i < len; i++) {
    Debris* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_DEBRIS);
      p->work[0] = DEBRIS_2, p->work[1] = i;
      p->owner = e;
      p->anim74 = motions;
      p->pos.x = c->x, p->pos.y = c->y;
      p->unk_78 = 1, p->unk_79 = 0;
    }
  }
}

void FUN_080b834c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame) {
  Debris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_DEBRIS);
    p->work[0] = DEBRIS_3;
    p->owner = e;
    p->anim74 = motions;
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = dc->x, VELOCITY(p)->y = dc->y;
    UNK_COORD(p)->y = y;
    p->work[2] = frame;
    p->unk_78 = 1, p->unk_79 = 0;
  }
}

void FUN_080b83d4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame) {
  Debris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_DEBRIS);
    p->work[0] = DEBRIS_3;
    p->owner = e;
    p->anim74 = motions;
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = dc->x, VELOCITY(p)->y = dc->y;
    UNK_COORD(p)->y = y;
    p->work[2] = frame;
    p->unk_78 = 0, p->unk_79 = 0;
  }
}

void FUN_080b8454(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame, u8 renderPrio) {
  Debris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_DEBRIS);
    p->work[0] = DEBRIS_3;
    p->owner = e;
    p->anim74 = motions;
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = dc->x, VELOCITY(p)->y = dc->y;
    UNK_COORD(p)->y = y;
    p->work[2] = frame;
    p->renderPrio = renderPrio;
    p->unk_78 = 1, p->unk_79 = 0;
  }
}

void FUN_080b84f4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame) {
  Debris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_DEBRIS);
    p->work[0] = DEBRIS_4;
    p->owner = e;
    p->anim74 = motions;
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = dc->x, VELOCITY(p)->y = dc->y;
    UNK_COORD(p)->y = y;
    p->work[2] = frame;
    p->unk_78 = 1, p->unk_79 = 0;
  }
}

void FUN_080b857c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame) {
  Debris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_DEBRIS);
    p->work[0] = DEBRIS_4;
    p->owner = e;
    p->anim74 = motions;
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = dc->x, VELOCITY(p)->y = dc->y;
    UNK_COORD(p)->y = y;
    p->work[2] = frame;
    p->unk_78 = 0, p->unk_79 = 0;
  }
}

void FUN_080b85fc(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame, u8 renderPrio) {
  Debris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_DEBRIS);
    p->work[0] = DEBRIS_4;
    p->owner = e;
    p->anim74 = motions;
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = dc->x, VELOCITY(p)->y = dc->y;
    UNK_COORD(p)->y = y;
    p->work[2] = frame;
    p->renderPrio = renderPrio;
    p->unk_78 = 1, p->unk_79 = 0;
  }
}

void FUN_080b869c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame, u8 renderPrio, u8 palID) {
  Debris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_DEBRIS);
    p->work[0] = DEBRIS_4;
    p->owner = e;
    p->anim74 = motions;
    p->pos.x = c->x, p->pos.y = c->y;
    VELOCITY(p)->x = dc->x, VELOCITY(p)->y = dc->y;
    UNK_COORD(p)->y = y;
    p->work[2] = frame;
    p->renderPrio = renderPrio, p->palID = palID;
    p->unk_78 = 1, p->unk_79 = 0;
  }
}

static void Debris_Init(Debris* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sDebrisInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  Debris_Update(p);
}

static void Debris_Mode0(Debris*);
static void Debris_Mode1(Debris*);
static void Debris_Mode2(Debris*);
static void Debris_Mode3(Debris*);
static void Debris_Mode4(Debris*);

static void Debris_Update(Debris* p) {
  static const DebrisFunc sDebrisModes[5] = {
      Debris_Mode0,
      Debris_Mode1,
      Debris_Mode2,
      Debris_Mode3,
      Debris_Mode4,
  };
  if (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED) && p->unk_78 != 0) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sDebrisModes[p->mode[1]])(p);
}

static void Debris_Die(Debris* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

// 0x080B8804
static void Debris_Mode0(Debris* p) {
  bool8 xflip = ((p->owner)->flags & X_FLIP) != 0;
  bool8 yflip = ((p->owner)->flags & Y_FLIP) != 0;
  u32 idx = p->work[1];
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SET_FACING(p, xflip);
      SET_YFLIP(p, yflip);
      SetSpriteAnimation(p, p->anim74[idx]);
      if (xflip) idx = 2 - idx;
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = PIXEL(idx - 1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->y = -(RANDOM(gRng) & 0x1FF) - PIXEL(2);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(1) / 4;
      _FUN_0801779c(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) && VELOCITY(p)->y > 0) {
        if (p->unk_79 == 0) {
          CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
        } else {
          CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
        }
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void Debris_Mode1(Debris* p) {
  bool8 xflip = ((p->owner)->flags & X_FLIP) != 0;
  bool8 yflip = ((p->owner)->flags & Y_FLIP) != 0;
  u32 idx = p->work[1];
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SET_FACING(p, xflip);
      SET_YFLIP(p, yflip);
      SetSpriteAnimation(p, p->anim74[idx]);
      if (xflip) idx = 2 - idx;
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = PIXEL(idx - 1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->y = -PIXEL(2) - (RANDOM(gRng) & 0x100);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.125);
      _FUN_0801779c(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        if (p->unk_79 == 0) {
          CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
        } else {
          CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
        }
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void Debris_Mode2(Debris* p) {
  bool8 xflip = ((p->owner)->flags & X_FLIP) != 0;
  bool8 yflip = ((p->owner)->flags & Y_FLIP) != 0;
  u32 idx = p->work[1];
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SET_FACING(p, xflip);
      SET_YFLIP(p, yflip);
      SetSpriteAnimation(p, p->anim74[idx]);
      if (xflip) idx = 2 - idx;
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = PIXEL(idx - 1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->y = -PIXEL(2) - (RANDOM(gRng) & 0x100);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(1) / 4;
      _FUN_0801779c(p);
      if ((p->work[2] > 24) && Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        if (p->unk_79 == 0) {
          CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
        } else {
          CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
        }
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void Debris_Mode3(Debris* p) {
  bool8 xflip = ((p->owner)->flags & X_FLIP) != 0;
  bool8 yflip = ((p->owner)->flags & Y_FLIP) != 0;
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SET_FACING(p, xflip);
      SET_YFLIP(p, yflip);
      SetSpriteAnimation(p, p->anim74[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += UNK_COORD(p)->y;
      p->work[2]--;
      if (p->work[2] == 0) SET_VFX_ROUTINE(p, ENTITY_DIE);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Debris_Mode4(Debris* p) {
  bool8 xflip = ((p->owner)->flags & X_FLIP) != 0;
  bool8 yflip = ((p->owner)->flags & Y_FLIP) != 0;
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SET_FACING(p, xflip);
      SET_YFLIP(p, yflip);
      SetSpriteAnimation(p, p->anim74[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += UNK_COORD(p)->y;
      p->work[2]--;
      if (p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const u8 sDebrisInitModes[5] = {0, 1, 2, 3, 4};  // 0x0836ea84
