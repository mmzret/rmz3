#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "tile.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"

// スネークコードの演出 (電撃, 火花, 撃破時の破片)

// Entity.work[0]
enum {
  SNAKECORD_SHOCK = 0,    // 電撃の塊 (Snakecord_Mode9)
  SNAKECORD_SPARK,        // 小さな火花 (Snakecord_Mode1)
  SNAKECORD_SPARK_BURST,  // はじけて散る火花 (Snakecord_Mode1)
  SNAKECORD_DEBRIS,       // 撃破時にばらける体の破片, 3つ出る (Snakecord_Death0)
};

static void SnakecordVFX_Init(VFX*);
static void SnakecordVFX_Update(VFX*);
static void SnakecordVFX_Die(VFX*);

const VFXRoutine gSnakecordVFXRoutine = {
    [ENTITY_INIT] = (void*)SnakecordVFX_Init,
    [ENTITY_UPDATE] = (void*)SnakecordVFX_Update,
    [ENTITY_DIE] = (void*)SnakecordVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateSnakecordShock(Entity* e) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SNAKECORD);
    p->work[0] = SNAKECORD_SHOCK;
    p->owner = (void*)e;
  }
}

Entity* CreateSnakecordSpark(Entity* e) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SNAKECORD);
    p->work[0] = SNAKECORD_SPARK;
    p->owner = (void*)e;
  }
}

Entity* CreateSnakecordSparkBurst(Entity* e) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SNAKECORD);
    p->work[0] = SNAKECORD_SPARK_BURST;
    p->owner = (void*)e;
  }
}

void CreateSnakecordDebris(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < 3; i++) {
    VFX* p = AllocEntityFirst(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_SNAKECORD);
      p->work[0] = SNAKECORD_DEBRIS, p->work[1] = i;
      p->pos.x = x, p->pos.y = y;
    }
  }
}

static const u8 sSnakecordVFXInitModes[];
static const MotionID sSnakecordVFXDebrisMotions[3];

static void SnakecordVFX_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sSnakecordVFXInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SnakecordVFX_Update(p);
}

static void SnakecordVFX_UpdateShock(VFX*);
static void SnakecordVFX_UpdateSpark(VFX*);
static void SnakecordVFX_UpdateSparkBurst(VFX*);
static void SnakecordVFX_UpdateDebris(VFX*);

static void SnakecordVFX_Update(VFX* p) {
  static const VFXFunc sSnakecordVFXModes[4] = {
      SnakecordVFX_UpdateShock,
      SnakecordVFX_UpdateSpark,
      SnakecordVFX_UpdateSparkBurst,
      SnakecordVFX_UpdateDebris,
  };

  // メットールに置き換わっているときは出さない
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sSnakecordVFXModes[(p->mode)[1]])(p);
}

static void SnakecordVFX_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

// ゼロの頭上で電撃を出し続け, 捕まえていたスネークコードがいなくなったら消える
static void SnakecordVFX_UpdateShock(VFX* p) {
  if (((Entity*)p->owner)->mode[0] > ENTITY_UPDATE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 13));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = pZero2->pos.x;
      p->pos.y = pZero2->pos.y - PIXEL(16);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// スネークコードの角度に合わせた位置に付いて火花を散らし, アニメが一巡するか本体がいなくなったら消える
static void SnakecordVFX_UpdateSpark(VFX* p) {
  Entity* owner = p->owner;
  if (owner->mode[0] <= ENTITY_UPDATE) {
    switch (p->mode[2]) {
      case 0: {
        SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 2));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        u8 angle;
        // FAKEMATCH(staged-store)
        p->pos.x = owner->pos.x;
        p->pos.y = owner->pos.y;
        angle = owner->angle;
        p->pos.x += COS(angle + 0x80) * 10;
        p->pos.y += SIN(angle + 0x80) * 10;
        UpdateSpriteAnimation(p);
        if ((p->motion).state != ANIM_NEXT_GOTO) return;
        break;
      }
      default: {
        return;
      }
    }
  }
  p->flags &= ~DISPLAY;
  p->flags &= ~FLIPABLE;
  SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
}

// 動きは SnakecordVFX_UpdateSpark と同じで, はじけて散る火花のアニメを出す
static void SnakecordVFX_UpdateSparkBurst(VFX* p) {
  Entity* owner = p->owner;
  if (owner->mode[0] <= ENTITY_UPDATE) {
    switch (p->mode[2]) {
      case 0: {
        SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 4));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        u8 angle;
        // FAKEMATCH(staged-store)
        p->pos.x = owner->pos.x;
        p->pos.y = owner->pos.y;
        angle = owner->angle;
        p->pos.x += COS(angle + 0x80) * 10;
        p->pos.y += SIN(angle + 0x80) * 10;
        UpdateSpriteAnimation(p);
        if ((p->motion).state != ANIM_NEXT_GOTO) return;
        break;
      }
      default: {
        return;
      }
    }
  }
  p->flags &= ~DISPLAY;
  p->flags &= ~FLIPABLE;
  SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
}

// 体の破片を回しながら跳ね上げ, 点滅させて, 落ちる途中で地形に当たったら煙を出して消える
static void SnakecordVFX_UpdateDebris(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      u8 idx;
      EnableSpriteAnimation_Rotatable(p);
      p->angle = RANDOM(gRng);
      idx = p->work[1];
      SetSpriteAnimation(p, sSnakecordVFXDebrisMotions[idx]);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = PIXEL(idx - 1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->y = -PIXEL(2) - (RANDOM(gRng) & 0x1FF);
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
      VELOCITY(p)->y += PIXEL(0.25);
      UpdateSpriteAnimation(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) && VELOCITY(p)->y > 0) {
        CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const u8 sSnakecordVFXInitModes[4] = {
    [SNAKECORD_SHOCK] = 0,
    [SNAKECORD_SPARK] = 1,
    [SNAKECORD_SPARK_BURST] = 2,
    [SNAKECORD_DEBRIS] = 3,
};

static const MotionID sSnakecordVFXDebrisMotions[3] = {
    MOTION(OM040_SNAKECORD, 1),
    MOTION(OM040_SNAKECORD, 0),
    MOTION(OM040_SNAKECORD, 0),
};  // 0x0836ED64
