#include "boss.h"
#include "boss/omega1.h"
#include "enemy.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "palette_animation.h"
#include "random.h"
#include "stage/spacecraft.h"
#include "stagerun.h"
#include "vfx.h"
#include "vm.h"
#include "world.h"

typedef void (*Omega1Func)(Omega1*);

typedef bool32 (*Omega1BoolFunc)(Omega1*);

// Omega (1st white)

Entity* CreateOmega1wBodyGlow(Coords32* c, u8 n, Entity* omega);
static void Omega1w_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

Entity* CreateOmega1wHand(Coords32* c, bool8 isLeftHand, Entity* omega);

static const HitboxDef sOmegaWhiteHitboxDefs[8];

// オメガ (白) のレーザーを 3 発撃つときのそれぞれの角度, 2 通りの順番がある (Omega1w_Laser)
static u8 sOmega1wLaserAngles0[3] = {0x0E, 0x20, 0x2A};
static u8 sOmega1wLaserAngles1[3] = {0x2A, 0x20, 0x0E};

Entity* CreateOmega1wLaser(s32, u8, s32, Omega1*);

static void Omega1w_Init(Omega1* p);
static void Omega1w_Update(Omega1* p);
static void Omega1w_Die(Omega1* p);
static void Omega1w_Disappear(Omega1* p);

const BossRoutine gOmegaWhiteRoutine = {
    [ENTITY_INIT] = (void*)Omega1w_Init,
    [ENTITY_UPDATE] = (void*)Omega1w_Update,
    [ENTITY_DIE] = (void*)Omega1w_Die,
    [ENTITY_DISAPPEAR] = (void*)Omega1w_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Omega1w_Hover(Omega1* p);

Omega1* CreateOmega1w(Coords32* c, u8 n) {
  Omega1* p = AllocEntityLast(gBossHeaderPtr);
  if (p != NULL) {
    INIT_BOSS_ROUTINE(p, BOSS_OMEGA1W);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static void Omega1w_Init(Omega1* p) {
  s32 y;
  Coords32 c;

  Spacecraft_SetOmega((Boss*)p);
  gWorld.state[1] = 0;
  LOAD_OBJECT_GRAPHIC(OM009_OMEGA_HAND);
  LOAD_OBJECT_GRAPHIC(OM010_OMEGA_RING);
  LOAD_OBJECT_GRAPHIC(OM011_OMEGA_RECOVER);
  LOAD_OBJECT_GRAPHIC(OM012_OMEGA_RUBBLE);

  ResetBossBody((void*)p, &sOmegaWhiteHitboxDefs[0], 64);
  HitboxBody_SetOnHit(Omega1w_OnHit, &p->body);

  p->unk_b4 = 0;
  p->prevModes[0] = -1, p->prevModes[1] = -1;
  p->unk_bc = NULL;
  p->unk_b7 = 0;
  p->hoverPhase = 0;
  p->handSignals = 0;

  y = p->pos.y - PIXEL(80);
  p->pos.y = Collision_FindFloorY(p->pos.x, y);
  UNK_COORD(p)->y = p->homeY = p->pos.y;

  if (p->work[0] == 0) {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
  }
  CreateOmega1wHand(&c, FALSE, (void*)p);
  p->link = CreateOmega1wBodyGlow(&c, 2, (Entity*)p);
  CreateOmega1wHand(&c, TRUE, (void*)p);
  StartPaletteAnimation(PANIM_11, 672);
  Omega1w_Update(p);
}

static void Omega1w_Mode0(Omega1* p);
static void Omega1w_Mode1(Omega1* p);
static void Omega1w_Neutral(Omega1* p);
static void Omega1w_Laser(Omega1* p);
static void Omega1w_Mode2(Omega1* p);
static bool32 Omega1w_ChangeMode(Omega1* p);
static bool32 nop_0803e240(Omega1* _);
static bool32 nop_0803e278(Omega1* _);
static bool32 nop_0803e29c(Omega1* _);
static bool32 nop_0803e390(Omega1* _);
static bool32 nop_0803e51c(Omega1* _);
static bool32 nop_0803e5e8(Omega1* _);
static void Omega1w_Mode5(Omega1* p);
static void Omega1w_Defeated(Omega1* p);

static void Omega1w_Update(Omega1* p) {
  static const Omega1BoolFunc sOmegaWhiteUpdates1[7] = {
      nop_0803e240,
      nop_0803e278,
      nop_0803e29c,
      Omega1w_ChangeMode,
      nop_0803e390,
      nop_0803e51c,
      nop_0803e5e8,
  };
  static const Omega1Func sOmegaWhiteUpdates2[7] = {
      Omega1w_Mode0,
      Omega1w_Mode1,
      Omega1w_Mode2,
      Omega1w_Neutral,
      Omega1w_Laser,
      Omega1w_Mode5,
      Omega1w_Defeated,
  };

  if (((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) {
    if (!(gStageRun.missionStatus & MISSION_PLAYER_DEAD) && (p->mode[1] != 6)) {
      PlaySound(SE_OMEGA1_DEATH);
      p->mode[1] = 6, p->mode[2] = 0;
    }
  }
  (sOmegaWhiteUpdates1[p->mode[1]])(p);
  (sOmegaWhiteUpdates2[p->mode[1]])(p);
}

static void Omega1w_Death0(Omega1* p);
static void Omega1w_Death1(Omega1* p);

static void Omega1w_Die(Omega1* p) {
  static const Omega1Func sOmegaWhiteSeq[2] = {
      Omega1w_Death0,
      Omega1w_Death1,
  };
  (sOmegaWhiteSeq[p->mode[1]])(p);
}

static void Omega1w_Disappear(Omega1* p) {
  RemovePaletteAnimation(PANIM_11);
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  gWorld.state[1] = 0;
  DeleteBoss((void*)p);
}

static void Omega1w_Death0(Omega1* p) {
  StepPaletteAnimation(PANIM_11);
  switch (p->mode[2]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      PlaySound(SE_OMEGA1_DEATH);
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 90;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->actor->signals & BOSS_SIGNAL_DEATH) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

static void Omega1w_Death1(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      RemovePaletteAnimation(PANIM_11);
      p->flags &= ~DISPLAY;
      gWorld.state[1] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      gStageRun.vm.active |= VM_FLAG1;
      break;
    }
  }
}

static bool32 nop_0803e240(Omega1* _) { return TRUE; }

static void Omega1w_Mode0(Omega1* p) {
  if (p->mode[2] == 0) {
    gWorld.state[1] = 1;
    p->mode[1] = 1, p->mode[2] = 0;
    p->handSignals |= (1 << 0);
    p->mode[2]++;
  }
}

static bool32 nop_0803e278(Omega1* _) { return TRUE; }

static void Omega1w_Mode1(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      FALLTHROUGH;
    }
    case 1: {
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 nop_0803e29c(Omega1* _) { return TRUE; }

static void Omega1w_Mode2(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      FALLTHROUGH;
    }
    case 1: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

// クールタイム終了後のオメガのモードをランダムに4か5にする
// 0x0803E2D0
static bool32 Omega1w_ChangeMode(Omega1* p) {
  if (p->mode[2] == 0) return TRUE;
  if (p->work[3] == 0) return TRUE;
  if (--p->work[3] != 0) return TRUE;

  if ((RANDOM(gRng) & 0xF) < 8) {
    if ((p->prevModes[0] != 0) || (p->prevModes[1] != 0)) {
      p->mode[1] = 4, p->mode[2] = 0;
    } else {
      p->mode[1] = 5, p->mode[2] = 0;
    }
  } else {
    if ((p->prevModes[0] == 1) && (p->prevModes[1] == 1)) {
      p->mode[1] = 4, p->mode[2] = 0;
    } else {
      p->mode[1] = 5, p->mode[2] = 0;
    }
  }
  return TRUE;
}

// オメガが縦にふわふわして何もしていない状態(2秒間)
static void Omega1w_Neutral(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHitboxDefs[1]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[3] = SECOND(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Omega1w_Hover(p);
      break;
    }
  }
}

static bool32 nop_0803e390(Omega1* _) { return TRUE; }

// オメガレーザー(3発の球体を打つやつ)
static void Omega1w_Laser(Omega1* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      SET_FACING_2(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 3;
      if ((RANDOM(gRng) & 1) == 0) {
        p->mode[3] = 0;
      } else {
        p->mode[3] = 1;
      }
      p->unk_bc = CreateOmega1wBodyGlow(&c, 3, (Entity*)p);
      p->prevModes[1] = p->prevModes[0];
      p->prevModes[0] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3] = 48;
      if (p->mode[3] == 0) {
        CreateOmega1wLaser(PIXEL(4.125), sOmega1wLaserAngles0[p->work[2] - 1], 48, p);
      } else {
        CreateOmega1wLaser(PIXEL(4.125), sOmega1wLaserAngles1[p->work[2] - 1], 48, p);
      }
      StepPaletteAnimation(PANIM_11);
      p->mode[2]++;
      break;
    }
    case 2: {
      if (p->work[3] != 0 && --p->work[3] == 0) {
        p->mode[2]++;
      }
      Omega1w_Hover(p);
      StepPaletteAnimation(PANIM_11);
      break;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->unk_bc = NULL;
        p->work[2] = 60;
        p->mode[2]++;
      } else {
        p->mode[2] = 1;
      }
      StepPaletteAnimation(PANIM_11);
      break;
    }
    case 4: {
      Omega1w_Hover(p);
      StepPaletteAnimation(PANIM_11);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
  p->pos.y += Q8_MUL_FLOOR(p->homeY - p->pos.y, Q8(0.125));
}

static bool32 nop_0803e51c(Omega1* _) { return TRUE; }

static void Omega1w_Mode5(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING_2(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 255, p->work[3] = 255;
      p->prevModes[1] = p->prevModes[0];
      p->prevModes[0] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0) {
        p->work[2]--;
      } else if (p->work[3] != 0 && --p->work[3] == 0) {
        p->work[2] = 60;
        p->mode[2]++;
      }
      StepPaletteAnimation(PANIM_11);
      p->pos.y += Q8_MUL_FLOOR(p->homeY - p->pos.y, Q8(0.125));
      break;
    }
    case 2: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->hoverPhase = 0;
        p->mode[1] = 3, p->mode[2] = 0;
      }
      StepPaletteAnimation(PANIM_11);
      break;
    }
  }
}

static bool32 nop_0803e5e8(Omega1* _) { return TRUE; }

// 倒されたときの演出, スクリプトの合図に合わせて手に合図を出しながら白く点滅する
static void Omega1w_Defeated(Omega1* p) {
  StepPaletteAnimation(PANIM_11);
  switch (p->mode[2]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y += Q8_MUL_FLOOR(p->homeY - p->pos.y, Q8(0.125));
      if (p->actor->signals & BOSS_SIGNAL_DEATH) {
        p->handSignals |= (1 << 1);
        p->work[2] = 60;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->handSignals &= ~(1 << 1);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->work[2] = (RANDOM(gRng) & 0xF) + 40;
        PaintEntityWhite((Entity*)p);
      }
      p->pos.y += Q8_MUL_FLOOR(p->homeY - p->pos.y, Q8(0.125));
      if (p->actor->signals & (1 << 0)) {
        p->handSignals |= (1 << 3);
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      p->handSignals &= ~(1 << 3);
      p->pos.y += Q8_MUL_FLOOR(p->homeY - p->pos.y, Q8(0.125));
      if (!(p->actor->signals & (1 << 0))) {
        p->handSignals |= (1 << 1);
        p->work[2] = 60;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      p->handSignals &= ~(1 << 1);
      p->pos.y += Q8_MUL_FLOOR(p->homeY - p->pos.y, Q8(0.125));
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->work[2] = (RANDOM(gRng) & 0xF) + 40;
        PaintEntityWhite((Entity*)p);
      }
      if (p->actor->signals & (1 << 0)) {
        p->handSignals |= (1 << 3);
        p->mode[2]++;
      }
      break;
    }
    case 5: {
      p->handSignals &= ~(1 << 3);
      p->pos.y += Q8_MUL_FLOOR(p->homeY - p->pos.y, Q8(0.125));
      if (p->actor->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2]++;
      }
      break;
    }
  }
}

// 0x0803E7EC
static void Omega1w_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  {
    Omega1* p = (Omega1*)body->owner;
    Entity* fx = (Entity*)p->link;
    if (fx != NULL) {
      if (fx->mode[0] >= ENTITY_DIE) {
        p->link = NULL;
      } else {
        fx->flags &= ~DISPLAY;
      }
    }
  }
  {
    Omega1* p = (Omega1*)body->owner;
    Entity* fx = p->unk_bc;
    if (fx != NULL) {
      if (fx->mode[0] >= ENTITY_DIE) {
        p->unk_bc = NULL;
      } else {
        fx->flags &= ~DISPLAY;
      }
    }
  }
}

// オメガが縦にふわふわする処理
static void Omega1w_Hover(Omega1* p) {
  u16 val = (p->hoverPhase + 1) & 0xFF;
  p->hoverPhase = val;
  p->pos.y = UNK_COORD(p)->y + (gSineTable[val] << 3);
}

static const HitboxDef sOmegaWhiteHitboxDefs[8] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(3), PIXEL(24), PIXEL(24)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(20), -PIXEL(64), PIXEL(54), PIXEL(128)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 1,
     range : {PIXEL(2), -PIXEL(102), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(80), PIXEL(16), PIXEL(28)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(3), PIXEL(40), PIXEL(80)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(80), PIXEL(24), PIXEL(24)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(3), PIXEL(40), PIXEL(80)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(80), PIXEL(24), PIXEL(24)},
     },
};
