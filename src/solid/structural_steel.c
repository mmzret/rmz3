#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "solid.h"
#include "trig.h"
#include "world.h"

// エネルギー施設の鉄骨足場

typedef struct StructuralSteel {
  HITBOX_ENTITY_HDR;  // 0x00
  s16 tiltTarget;     // 0xB4, 足場の傾きの目標, プレイヤーが乗っている位置で決まる
  s16 tilt;           // 0xB6, 足場の傾き (上位 8 ビットが angle)
  u8 unk_b8[12];      // 0xB8
} StructuralSteel;
static_assert(sizeof(StructuralSteel) == sizeof(Solid));

typedef void (*StructuralSteelFunc)(StructuralSteel*);

static const HitboxDef sStructuralSteelHitboxDef;
static const u8 sStructuralSteelInitModes[4];
static const Rect sStructuralSteelSize;

static void StructuralSteel_Init(StructuralSteel* p);
static void StructuralSteel_Update(StructuralSteel* p);
static void StructuralSteel_Die(StructuralSteel* p);
static void StructuralSteel_Disappear(StructuralSteel* p);

const SolidRoutine gStructuralSteelRoutine = {
    [ENTITY_INIT] = (void*)StructuralSteel_Init,
    [ENTITY_UPDATE] = (void*)StructuralSteel_Update,
    [ENTITY_DIE] = (void*)StructuralSteel_Die,
    [ENTITY_DISAPPEAR] = (void*)StructuralSteel_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Solid* CreateStructuralSteel(s32 x, s32 y, u8 slot, u8 rail, u8 n) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_STRUCTURAL_STEEL);
    p->work[0] = n, p->work[2] = slot, p->work[3] = rail;
    p->pos.x = x, p->pos.y = y;
    UNK_COORD(p)->x = x, UNK_COORD(p)->y = y;
  }
  return p;
}

static void CreateStructuralSteelBeam(Entity* e) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_STRUCTURAL_STEEL);
    p->work[0] = 2;
    p->owner = e;
  }
}

static void StructuralSteel_Init(StructuralSteel* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sStructuralSteelInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);

  if (p->work[0] != 2) {
    CreateStructuralSteelBeam((Entity*)p);
  } else {
    INIT_BODY(p, &sStructuralSteelHitboxDef, 1, NULL);
    p->flags2 |= ENTI_PHYSICS;
    p->size = &sStructuralSteelSize;
    p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
  }

  StructuralSteel_Update(p);
}

static void StructuralSteel_UpdateHook(StructuralSteel* p);
static void StructuralSteel_UpdateBeam(StructuralSteel* p);

static void StructuralSteel_Update(StructuralSteel* p) {
  static const StructuralSteelFunc sStructuralSteelUpdates[2] = {
      StructuralSteel_UpdateHook,
      StructuralSteel_UpdateBeam,
  };
  (sStructuralSteelUpdates[p->mode[1]])(p);
}

static void StructuralSteel_Die(StructuralSteel* p) {
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
  return;
}

static void StructuralSteel_Disappear(StructuralSteel* p) {
  p->flags2 &= ~ENTI_PHYSICS;
  DeleteSolid((void*)p);
}

// レールを流れるフックの位置を追いかける
static void StructuralSteel_UpdateHook(StructuralSteel* p) {
  s32 x;
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 31;
      SetSpriteAnimation(p, MOTION(OM222_STRUCTURAL_STEEL, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] == 0) {
        x = gWorld.work.eFacility.hookRailPos[0] << 8;
        x += p->work[2] << 16;
      } else {
        x = gWorld.work.eFacility.hookRailPos[1] << 8;
        x -= p->work[2] << 15;
      }
      x %= (p->work[0] == 0) ? PIXEL(1552) : PIXEL(544);
      p->pos.x = x + UNK_COORD(p)->x;
      p->pos.y = UNK_COORD(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// フックに吊られた足場, プレイヤーが乗った位置に応じて傾く
// 残差は tilt を 0 に寄せる範囲判定で tilt を読み直すか (目標は ldrsh で読み直す) と, 割り算の結果のレジスタ割り当て
// 試済: x の差を変数に受ける, tilt の差を変数に受ける, 掛け算の左右を入れ替える
NON_MATCH static void StructuralSteel_UpdateBeam(StructuralSteel* p) {
#ifdef NONMATCHING_C
  Entity* hook = p->owner;
  s32 dx;
  if (hook->mode[0] >= ENTITY_DIE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      p->tiltTarget = 0;
      p->tilt = 0;
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM222_STRUCTURAL_STEEL, 1));
      p->spr.c = VELOCITY(p);
      p->pos.x = hook->pos.x;
      p->pos.y = hook->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x = hook->pos.x;
      VELOCITY(p)->y = hook->pos.y;
      if (((p->body).status & BODY_STATUS_HIT) && (pZero2->pos.y < p->pos.y) && ZERO_B4(pZero2)->onGround) {
        dx = pZero2->pos.x - hook->pos.x;
        p->tiltTarget = Q8_MUL(dx, Q8(0.75));
      } else {
        p->tiltTarget = Q8_MUL(p->tiltTarget, Q8(0.875));
      }
      dx = p->tiltTarget - p->tilt;
      p->tilt += dx / 16;
      if ((p->tilt >= -15) && (p->tilt <= 16)) {
        p->tilt = 0;
      }
      p->angle = p->tilt >> 8;
      p->pos.x = hook->pos.x;
      if ((pZero2->pos.x >= hook->pos.x - PIXEL(40)) && (pZero2->pos.x <= hook->pos.x + PIXEL(40))) {
        s32 r;
        dx = pZero2->pos.x - hook->pos.x;
        r = (dx << 8) / COS(p->tilt >> 8);
        // FAKEMATCH(staged-store)
        p->pos.y = hook->pos.y;
        p->pos.y += Q8_MUL(SIN(p->tilt >> 8), r);
      } else {
        p->pos.y = hook->pos.y;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/StructuralSteel_UpdateBeam.inc");
#endif
}

static const HitboxDef sStructuralSteelHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ENEMY,
  damage : 255,
  remaining : 0,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), PIXEL(0), PIXEL(52), PIXEL(10)},
};

static const u8 sStructuralSteelInitModes[4] = {0, 0, 1, 0};
static const Rect sStructuralSteelSize = {PIXEL(0), PIXEL(8), PIXEL(52), PIXEL(16)};
