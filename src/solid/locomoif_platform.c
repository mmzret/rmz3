#include "boss/locomo_if.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "solid.h"
#include "stagerun.h"
#include "trig.h"

// ロコモIF戦で出現する台座
typedef struct LocomoIFPlatform {
  HITBOX_ENTITY_HDR;
  u16 orbitAngle;  // 0xB4, ロコモIF のまわりを回る角度, 上位8ビットが gSineTable の添字
  u8 unk_b6[14];   // 0xB6
} LocomoIFPlatform;
static_assert(sizeof(LocomoIFPlatform) == sizeof(Solid));

typedef void (*LocomoIFPlatformFunc)(LocomoIFPlatform*);

static void LocomoIFPlatform_Init(LocomoIFPlatform* p);
static void LocomoIFPlatform_Update(LocomoIFPlatform* p);
static void LocomoIFPlatform_Die(LocomoIFPlatform* p);
static void LocomoIFPlatform_PreUpdateNop(LocomoIFPlatform* _);
static void LocomoIFPlatform_Wait(LocomoIFPlatform* p);
static void LocomoIFPlatform_SpinUp(LocomoIFPlatform* p);
static void LocomoIFPlatform_Spin(LocomoIFPlatform* p);
static void LocomoIFPlatform_SpinDown(LocomoIFPlatform* p);

static const LocomoIFPlatformFunc sLocomoIFPlatformPreUpdates[4];
static const LocomoIFPlatformFunc sLocomoIFPlatformModes[4];
static const HitboxDef sLocomoIFPlatformHitboxDef;
static const u8 sLocomoIFPlatformInitModes[4];
static const Rect sLocomoIFPlatformRect;

const SolidRoutine gLocomoIFPlatformRoutine = {
    [ENTITY_INIT] = (void*)LocomoIFPlatform_Init,
    [ENTITY_UPDATE] = (void*)LocomoIFPlatform_Update,
    [ENTITY_DIE] = (void*)LocomoIFPlatform_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateLocomoIFPlatform(Boss* locomoif) {
  s32 i;
  for (i = 0; i < 2; i++) {
    LocomoIFPlatform* p = AllocEntityLast(gSolidHeaderPtr);
    if (p != NULL) {
      INIT_SOLID_ROUTINE(p, SOLID_LOCOMOIF_PLATFORM);
      p->work[0] = 0;
      p->orbitAngle = (i << 15);
      p->owner = (void*)locomoif;
    }
  }
}

// ロコモIF を中心とする半径 56 ピクセルの円周上, .orbitAngle の位置に置く
static void LocomoIFPlatform_UpdatePosition(LocomoIFPlatform* p) {
  LocomoIF* boss = (LocomoIF*)p->owner;
  // FAKEMATCH(staged-store)
  p->pos.x = boss->pos.x;
  p->pos.x += COS(p->orbitAngle >> 8) * 56;
  p->pos.y = boss->pos.y - PIXEL(16);
  p->pos.y += SIN(p->orbitAngle >> 8) * 56;
}

static void LocomoIFPlatform_OnHit(HitboxBody* _, Coords32* r1, Coords32* r2) {}

static void LocomoIFPlatform_Init(LocomoIFPlatform* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sLocomoIFPlatformInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sLocomoIFPlatformHitboxDef, 1, LocomoIFPlatform_OnHit);
  LocomoIFPlatform_Update(p);
}

// ロコモIF が倒れたら足場と当たり判定を消して画面から離れたところで消える, それまではプレイヤーが上にいるときだけ足場になる
static void LocomoIFPlatform_Update(LocomoIFPlatform* p) {
  LocomoIF* boss = (LocomoIF*)p->owner;
  (sLocomoIFPlatformPreUpdates[p->mode[1]])(p);
  (sLocomoIFPlatformModes[p->mode[1]])(p);
  if (boss->mode[0] >= ENTITY_DIE) {
    p->flags2 &= ~ENTI_PHYSICS;
    EXIT_BODY(p);
    if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    }
  } else if (pZero2->pos.y < p->pos.y + PIXEL(7)) {
    p->flags2 |= ENTI_PHYSICS;
    p->size = (Rect*)&sLocomoIFPlatformRect;
    p->physicsAttr = TATTR_SOFT_PLATFORM | TATTR_CONVEYOR1 | SHAPE_BLOCK;
  } else {
    p->flags2 &= ~ENTI_PHYSICS;
  }
}

static void LocomoIFPlatform_Die(LocomoIFPlatform* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }

static void LocomoIFPlatform_PreUpdateNop(LocomoIFPlatform* _) {}

// ロコモIF が回転を指示するまで止まっている
static void LocomoIFPlatform_Wait(LocomoIFPlatform* p) {
  LocomoIF* boss = (LocomoIF*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 23;
      SetSpriteAnimation(p, MOTION(OM085_LOCOMO_IF_PLATFORM, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      LocomoIFPlatform_UpdatePosition(p);
      UpdateSpriteAnimation(p);
      if (boss->spinPlatforms) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// ロコモIF が倒れるまで同じ速さで回る
static void LocomoIFPlatform_Spin(LocomoIFPlatform* p) {
  LocomoIF* boss = (LocomoIF*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      FALLTHROUGH;
    }
    case 1: {
      p->orbitAngle += VELOCITY(p)->x;
      LocomoIFPlatform_UpdatePosition(p);
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (boss->mode[0] >= ENTITY_DIE) {
    p->mode[1] = 3, p->mode[2] = 0;
  }
}

// 回転音を鳴らし, 64 フレームかけて回転を速める
static void LocomoIFPlatform_SpinUp(LocomoIFPlatform* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_10b);
      SetSpriteAnimation(p, MOTION(OM085_LOCOMO_IF_PLATFORM, 1));
      p->work[2] = 64;
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x += 4;
      p->orbitAngle += VELOCITY(p)->x;
      LocomoIFPlatform_UpdatePosition(p);
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 64 フレームかけて回転を止め, 待機に戻る
static void LocomoIFPlatform_SpinDown(LocomoIFPlatform* p) {
  LocomoIF* boss = (LocomoIF*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 64;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x -= 4;
      p->orbitAngle += VELOCITY(p)->x;
      LocomoIFPlatform_UpdatePosition(p);
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        StopSound(SE_UNK_10b);
        boss->spinPlatforms = FALSE;
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

static const LocomoIFPlatformFunc sLocomoIFPlatformPreUpdates[4] = {
    LocomoIFPlatform_PreUpdateNop,
    LocomoIFPlatform_PreUpdateNop,
    LocomoIFPlatform_PreUpdateNop,
    LocomoIFPlatform_PreUpdateNop,
};

static const LocomoIFPlatformFunc sLocomoIFPlatformModes[4] = {
    LocomoIFPlatform_Wait,
    LocomoIFPlatform_SpinUp,
    LocomoIFPlatform_Spin,
    LocomoIFPlatform_SpinDown,
};

static const HitboxDef sLocomoIFPlatformHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ENEMY,
  damage : 255,
  attr : {atk : {flags : ATKFLAG_BLOCK}},
  remaining : 0,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), PIXEL(13), PIXEL(47), PIXEL(22)},
};

static const u8 sLocomoIFPlatformInitModes[4] = {0, 0, 0, 0};

static const Rect sLocomoIFPlatformRect = {PIXEL(0), PIXEL(11), PIXEL(48), PIXEL(22)};
