#include "boss/reactor_core.h"

#include "boss.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "palette_animation.h"
#include "random.h"
#include "stagerun.h"
#include "tile.h"
#include "vm.h"
#include "world.h"

typedef void (*ReactorCoreFunc)(ReactorCore*);

static const ReactorCoreFunc sReactorCoreUpdates1[2];
static const ReactorCoreFunc sReactorCoreUpdates2[2];
static const ReactorCoreFunc sReactorCoreDeads[1];

struct Crossbyne* CreateCrossbyne(s32, s32, u8);

static void ReactorCore_Die(ReactorCore* p);
static void ReactorCore_Update(ReactorCore* p);
void CreateReactorCoreSwitch(Entity*, u8, u8);
static const HitboxDef sReactorCoreHitboxDefs[1];
static const Rect sReactorCoreSize;
static const u8 sReactorCoreInitModes[4];

static void ReactorCore_Init(ReactorCore* p) {
  s32 i;
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sReactorCoreSize;
  p->physicsAttr = SHAPE_BLOCK;
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sReactorCoreInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags &= ~DISPLAY;
  for (i = 0; i < 6; i++) {
    p->switchHp[i] = 7;
    CreateReactorCoreSwitch((Entity*)p, i, p->work[0]);
  }
  p->crossbyneTimer = 0;
  LOAD_OBJECT_GRAPHIC(OM139_ENERGY_FACILITY_BTN);
  LOAD_OBJECT_GRAPHIC(OM067_CROSSBYNE);
  ResetBossBody((void*)p, &sReactorCoreHitboxDefs[0], 1);
  {
    s32 y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(24);
    p->pos.y = y - p->work[0] * PIXEL(24);
  }
  p->palID = 0;
  SetSpriteAnimation(p, MOTION(OM139_ENERGY_FACILITY_BTN, 0));
  StartPaletteAnimation(PANIM_203, (GetEntityPaletteID(p) << 5) | 0x200);
  p->palID = 1;
  SetSpriteAnimation(p, MOTION(OM139_ENERGY_FACILITY_BTN, 0));
  StartPaletteAnimation(PANIM_204, (GetEntityPaletteID(p) << 5) | 0x200);
  PlaySound(SE_UNK_e0);
  ReactorCore_Update(p);
}

// 2 部屋目ではクロスバインを 90 フレームごとに呼び, スイッチが全部押されたら倒れる
static void ReactorCore_Update(ReactorCore* p) {
  s32 sum;
  s32 i;
  StepPaletteAnimation(PANIM_203);
  StepPaletteAnimation(PANIM_204);
  if (!(gStageRun.vm.active & VM_ACTIVE)) {
    u8 room = p->work[0];
    if (room == 1) {
      if (p->crossbyneTimer == 0) {
        s32 x, y;
        p->crossbyneTimer = 90;
        // FAKEMATCH(plus-minus-n)
        x = CAM->pos.x - PIXEL(96);
        x += RANDOM(gRng) % PIXEL(192);
        // FAKEMATCH(staged-store)
        y = CAM->pos.y - PIXEL(48);
        y += RANDOM(gRng) & 0x3FFF;
        CreateCrossbyne(x, y, RANDOM(gRng) & room);  // room は 1 なので左右どちら向きかを乱数で決める
      }
      p->crossbyneTimer--;
    }
  }
  sum = 0;
  for (i = 0; i < 6; i++) {
    sum += p->switchHp[i];
  }
  if (sum == 0) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    ReactorCore_Die(p);
  } else {
    (sReactorCoreUpdates1[p->mode[1]])(p);
    (sReactorCoreUpdates2[p->mode[1]])(p);
  }
}

static void ReactorCore_Die(ReactorCore* p) {
  StepPaletteAnimation(PANIM_203);
  StepPaletteAnimation(PANIM_204);
  (sReactorCoreDeads[p->mode[1]])(p);
}

static void ReactorCore_Disappear(ReactorCore* p) {
  RemovePaletteAnimation(PANIM_203);
  RemovePaletteAnimation(PANIM_204);
  DeleteBoss((Entity*)p);
}

static void nop_08061a74(ReactorCore* _) {}

static void ReactorCore_Idle(ReactorCore* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM139_ENERGY_FACILITY_BTN, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// スクリプトの合図を待ち, イベントが終わったら通常の状態に戻る, 初期モードの表からは使われない
static void ReactorCore_WaitForScript(ReactorCore* p) {
  switch (p->mode[2]) {
    case 0: {
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
        p->mode[2] = 1;
      }
      break;
    }
    case 1: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 6 つのスイッチが全部押されたら炉心の判定を消してうなり音を止め, 少し待ってスクリプトに合図を送る
static void ReactorCore_Death(ReactorCore* p) {
  switch (p->mode[2]) {
    case 0: {
      StopSound(SE_UNK_e0);
      p->flags2 &= ~ENTI_PHYSICS;
      EXIT_BODY(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->work[2] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        gStageRun.vm.active |= VM_FLAG1;
        p->mode[2]++;
      }
      break;
    }
  }
}

static void ReactorCore_Init(ReactorCore* p);
static void ReactorCore_Update(ReactorCore* p);
static void ReactorCore_Die(ReactorCore* p);
static void ReactorCore_Update(ReactorCore* p);
void CreateReactorCoreSwitch(Entity*, u8, u8);
static const HitboxDef sReactorCoreHitboxDefs[1];
static const Rect sReactorCoreSize;
static const u8 sReactorCoreInitModes[4];
static void ReactorCore_Disappear(ReactorCore* p);

const BossRoutine gReactorCoreRoutine = {
    [ENTITY_INIT] = (void*)ReactorCore_Init,
    [ENTITY_UPDATE] = (void*)ReactorCore_Update,
    [ENTITY_DIE] = (void*)ReactorCore_Die,
    [ENTITY_DISAPPEAR] = (void*)ReactorCore_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void nop_08061a74(ReactorCore* p);

static const ReactorCoreFunc sReactorCoreUpdates1[2] = {
    nop_08061a74,
    nop_08061a74,
};

static void ReactorCore_Idle(ReactorCore* p);
static void ReactorCore_WaitForScript(ReactorCore* p);

static const ReactorCoreFunc sReactorCoreUpdates2[2] = {
    ReactorCore_Idle,
    ReactorCore_WaitForScript,
};

static void ReactorCore_Death(ReactorCore* p);

static const ReactorCoreFunc sReactorCoreDeads[1] = {
    ReactorCore_Death,
};

static const HitboxDef sReactorCoreHitboxDefs[1] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(48), PIXEL(32)},
     },
};  // 0x083656B0

static const Rect sReactorCoreSize = {PIXEL(0), PIXEL(0), PIXEL(48), PIXEL(26)};
static const u8 sReactorCoreInitModes[4] = {0, 0, 0, 0};
