#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "solid.h"
#include "tile.h"

// SubArcadia's platform

static const HitboxDef sSubArcadiaPlatformHitboxDefs[];
static const Rect sSubArcadiaPlatformSize;
static const u8 sSubArcadiaPlatformInitModes[];
static const MotionID sSubArcadiaPlatformIdleMotions[4];
static const MotionID sSubArcadiaPlatformRiddenMotions[4];
static const MotionID sSubArcadiaPlatformEmptyMotions[4];
static const s16 sSubArcadiaPlatformVelocities[4][2];
static const s16 sSubArcadiaPlatformProbes[4][4];

static void SubArcadiaPlatform_Init(Solid* p);
static void SubArcadiaPlatform_Update(Solid* p);
static void SubArcadiaPlatform_Die(Solid* p);

const SolidRoutine gSubArcadiaPlatformRoutine = {
    [ENTITY_INIT] = (SolidFunc)SubArcadiaPlatform_Init,
    [ENTITY_UPDATE] = (SolidFunc)SubArcadiaPlatform_Update,
    [ENTITY_DIE] = (SolidFunc)SubArcadiaPlatform_Die,
    [ENTITY_DISAPPEAR] = (SolidFunc)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

// プレイヤーが上から乗ったら動きだし, 動いている途中で別の台座にぶつかったら戻りはじめる
static void SubArcadiaPlatform_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Entity* q = (Entity*)body->opponent->owner;
  Solid* p = (Solid*)body->owner;
  if ((body->hitStatus & BODY_STATUS_HIT) && (q->kind == ENTITY_PLAYER) && (pZero2->pos.y <= p->pos.y)) {
    p->work[2] = TRUE;
    if (p->mode[1] == 0) {
      p->mode[1] = 1, p->mode[2] = 0;
    }
  }
  if ((body->hitStatus & BODY_STATUS_DEALT_NO_DAMAGE) && (q->kind == ENTITY_SOLID) && (q->id == SOLID_PLATFORM_SUBARCADIA) && (p->mode[1] == 1)) {
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

static void SubArcadiaPlatform_Init(Solid* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sSubArcadiaPlatformInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sSubArcadiaPlatformHitboxDefs, 1, NULL);
  p->flags2 &= ~WHITE_PAINTABLE;
  p->invincibleID = p->uniqueID;
  HitboxBody_SetOnHit(SubArcadiaPlatform_OnHit, &p->body);
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sSubArcadiaPlatformSize;
  p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
  p->pos.x -= PIXEL(8);
  p->pos.y -= PIXEL(8);
  UNK_COORD(p)->x = p->pos.x;
  UNK_COORD(p)->y = p->pos.y;
  p->work[3] = 0;
  SubArcadiaPlatform_Update(p);
}

static void SubArcadiaPlatform_PreUpdateNop(Solid* _);
static void SubArcadiaPlatform_Wait(Solid* p);
static void SubArcadiaPlatform_Move(Solid* p);
static void SubArcadiaPlatform_Return(Solid* p);

static void SubArcadiaPlatform_Update(Solid* p) {
  static const SolidFunc sSubArcadiaPlatformPreUpdates[] = {
      SubArcadiaPlatform_PreUpdateNop,
      SubArcadiaPlatform_PreUpdateNop,
      SubArcadiaPlatform_PreUpdateNop,
  };
  static const SolidFunc sSubArcadiaPlatformModes[] = {
      SubArcadiaPlatform_Wait,
      SubArcadiaPlatform_Move,
      SubArcadiaPlatform_Return,
  };
  (sSubArcadiaPlatformPreUpdates[(p->mode)[1]])(p);
  (sSubArcadiaPlatformModes[(p->mode)[1]])(p);
  p->work[3] = p->work[2];
  p->work[2] = 0;
}

static void SubArcadiaPlatform_Die(Solid* p) {
  p->flags2 &= ~ENTI_PHYSICS;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void SubArcadiaPlatform_PreUpdateNop(Solid* _) {}

// 元の位置で止まって待つ
static void SubArcadiaPlatform_Wait(Solid* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sSubArcadiaPlatformHitboxDefs[1]);
      SetSpriteAnimation(p, sSubArcadiaPlatformIdleMotions[p->work[0]]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 向き (work[0]) の方へ 1 ピクセルずつ進み, 進む側の辺が地形に当たったら戻りはじめる
static void SubArcadiaPlatform_Move(Solid* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, sSubArcadiaPlatformRiddenMotions[p->work[0]]);
      VELOCITY(p)->x = sSubArcadiaPlatformVelocities[p->work[0]][0];
      VELOCITY(p)->y = sSubArcadiaPlatformVelocities[p->work[0]][1];
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] == 1) && (p->work[3] == 0)) {
        GotoSpriteAnimation(p, sSubArcadiaPlatformRiddenMotions[p->work[0]], p->motion.cmdIdx, p->motion.duration);
      }
      if ((p->work[2] == 0) && (p->work[3] == 1)) {
        GotoSpriteAnimation(p, sSubArcadiaPlatformEmptyMotions[p->work[0]], p->motion.cmdIdx, p->motion.duration);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((Collision_GetAttrAt(p->pos.x + sSubArcadiaPlatformProbes[p->work[0]][0], p->pos.y + sSubArcadiaPlatformProbes[p->work[0]][1]) != 0) ||
          (Collision_GetAttrAt(p->pos.x + sSubArcadiaPlatformProbes[p->work[0]][2], p->pos.y + sSubArcadiaPlatformProbes[p->work[0]][3]) != 0)) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 来た道を戻り, 元の位置に着いたら待機に戻る
static void SubArcadiaPlatform_Return(Solid* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] == 1) && (p->work[3] == 0)) {
        GotoSpriteAnimation(p, sSubArcadiaPlatformRiddenMotions[p->work[0]], p->motion.cmdIdx, p->motion.duration);
      }
      if ((p->work[2] == 0) && (p->work[3] == 1)) {
        GotoSpriteAnimation(p, sSubArcadiaPlatformEmptyMotions[p->work[0]], p->motion.cmdIdx, p->motion.duration);
      }
      p->pos.x -= VELOCITY(p)->x;
      p->pos.y -= VELOCITY(p)->y;
      if ((p->pos.x == UNK_COORD(p)->x) && (p->pos.y == UNK_COORD(p)->y)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sSubArcadiaPlatformHitboxDefs[3] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_NEUTRAL,
           damage : 255,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(12), PIXEL(30), PIXEL(32)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0,
           hardness : HARDNESS_B3,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(14), PIXEL(30), PIXEL(28)},
           },
};  // 0x083705BC

// 向き (work[0]) ごとの止まっているときのモーション
static const MotionID sSubArcadiaPlatformIdleMotions[4] = {
    MOTION(OM108_SUBARCADIA_PLATFORM, 6),
    MOTION(OM108_SUBARCADIA_PLATFORM, 4),
    MOTION(OM108_SUBARCADIA_PLATFORM, 2),
    MOTION(OM108_SUBARCADIA_PLATFORM, 8),
};  // 0x08370604

// プレイヤーが乗っているときのモーション
static const MotionID sSubArcadiaPlatformRiddenMotions[4] = {
    MOTION(OM108_SUBARCADIA_PLATFORM, 7),
    MOTION(OM108_SUBARCADIA_PLATFORM, 5),
    MOTION(OM108_SUBARCADIA_PLATFORM, 3),
    MOTION(OM108_SUBARCADIA_PLATFORM, 9),
};  // 0x0837060C

// 動いている途中でプレイヤーが降りたときのモーション
static const MotionID sSubArcadiaPlatformEmptyMotions[4] = {
    MOTION(OM108_SUBARCADIA_PLATFORM, 12),
    MOTION(OM108_SUBARCADIA_PLATFORM, 11),
    MOTION(OM108_SUBARCADIA_PLATFORM, 10),
    MOTION(OM108_SUBARCADIA_PLATFORM, 13),
};  // 0x08370614

static const Rect sSubArcadiaPlatformSize = {PIXEL(0), PIXEL(14), PIXEL(30), PIXEL(28)};  // 0x0837061C

static const u8 sSubArcadiaPlatformInitModes[4] = {0, 0, 0, 0};  // 0x08370624

// 向き (work[0]) ごとの動く方向 (x, y)
static const s16 sSubArcadiaPlatformVelocities[4][2] = {
    {PIXEL(0),  PIXEL(1) },
    {-PIXEL(1), PIXEL(0) },
    {PIXEL(0),  -PIXEL(1)},
    {PIXEL(1),  PIXEL(0) },
};  // 0x08370628

// 向きごとに進む側の辺の両端 (x1, y1, x2, y2), どちらかが地形に当たったら止まって戻る
static const s16 sSubArcadiaPlatformProbes[4][4] = {
    {-PIXEL(15), PIXEL(28), PIXEL(15),  PIXEL(28)},
    {-PIXEL(15), PIXEL(0),  -PIXEL(15), PIXEL(28)},
    {-PIXEL(15), PIXEL(0),  PIXEL(15),  PIXEL(0) },
    {PIXEL(15),  PIXEL(0),  PIXEL(15),  PIXEL(28)},
};  // 0x08370638
