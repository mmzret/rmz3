#include "boss.h"
#include "boss/omega1.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "palette_animation.h"
#include "random.h"
#include "stage/weil_labo.h"
#include "stagerun.h"
#include "vm.h"
#include "world.h"

typedef void (*Omega1Func)(Omega1*);

typedef bool32 (*Omega1BoolFunc)(Omega1*);

// Omega (1st gold)

static const HitboxDef sOmegaGoldHitboxDefs[8];
static void Omega1g_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);
static void Omega1g_Hover(Omega1* p);
static u16 Omega1g_NextMode(Omega1* _, u32 old);

static u8 sOmega1g_080fefb8[3] = {0x0E, 0x20, 0x2A};
static u8 sOmega1g_080fefbb[3] = {0x2A, 0x20, 0x0E};

static u8 sOmega1gModes[1 + 16] = {
    16,  // ↓ の長さ
    4,
    4,
    4,
    4,
    5,
    5,
    5,
    5,
    5,
    6,
    6,
    6,
    6,
    6,
    6,
    6,
};  // 0x080FEFBE

static u16 sOmega1g_080fefd0[3] = {4, 5, 6};

static void Omega1g_Init(Omega1* p);
static void Omega1g_Update(Omega1* p);
static void Omega1g_Die(Omega1* p);
static void Omega1g_Disappear(Omega1* p);

const BossRoutine gOmegaGoldRoutine = {
    [ENTITY_INIT] = (void*)Omega1g_Init,
    [ENTITY_UPDATE] = (void*)Omega1g_Update,
    [ENTITY_DIE] = (void*)Omega1g_Die,
    [ENTITY_DISAPPEAR] = (void*)Omega1g_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Omega1* Unused_CreateOmega1g(Coords32* c, u8 n) {
  Omega1* p = AllocEntityLast(gBossHeaderPtr);
  if (p != NULL) {
    INIT_BOSS_ROUTINE(p, BOSS_OMEGA1G);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static void Omega1g_Init(Omega1* p) {
  s32 y;
  Coords32 c;

  WeilLabo_SetOmega1g((Boss*)p);
  gWorld.state[1] = 1;
  LOAD_OBJECT_GRAPHIC(OM009_OMEGA_HAND);
  LOAD_OBJECT_GRAPHIC(OM010_OMEGA_RING);
  LOAD_OBJECT_GRAPHIC_EX(OM012_OMEGA_RUBBLE, 768, 7);
  LOAD_OBJECT_GRAPHIC_EX(OM101_OMEGA_WHITE_SWORD, 788, 8);

  ResetBossBody((void*)p, &sOmegaGoldHitboxDefs[0], 96);
  HitboxBody_SetOnHit(Omega1g_OnHit, &p->body);

  p->unk_b4 = 0;
  p->prevModes[0] = -1, p->prevModes[1] = -1;
  p->unk_bc = NULL;
  p->unk_b7 = 0;
  p->hoverPhase = 0;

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
  CreateOmega1gHand(&c, FALSE, p);
  p->link = NULL;
  CreateOmega1gHand(&c, TRUE, p);
  p->sword = CreateOmega1gSword(&p->pos, 0, p);
  StartPaletteAnimation(PANIM_11, 672);
  StartPaletteAnimation(PANIM_102, 768);
  StartPaletteAnimation(PANIM_271, 640);
  Omega1g_Update(p);
}

static bool32 FUN_0805b41c(Omega1* p);
static bool32 FUN_0805b45c(Omega1* p);
static bool32 FUN_0805b4a4(Omega1* p);
static bool32 Omega1g_ChangeMode(Omega1* p);
static bool32 nop_0805b5dc(Omega1* p);
static bool32 nop_0805b740(Omega1* p);
static bool32 nop_0805b7ec(Omega1* p);
static bool32 nop_0805b874(Omega1* _);

static void Omega1g_Mode0(Omega1* p);
static void Omega1g_Mode1(Omega1* p);
static void Omega1g_Mode2(Omega1* p);
static void Omega1g_Neutral(Omega1* p);
static void Omega1g_Laser(Omega1* p);
static void Omega1g_Mode5(Omega1* p);
static void Omega1g_Mode6(Omega1* p);
static void Omega1g_Mode7(Omega1* p);

static void Omega1g_Update(Omega1* p) {
  static const Omega1BoolFunc sOmegaGoldUpdates1[8] = {
      FUN_0805b41c,
      FUN_0805b45c,
      FUN_0805b4a4,
      Omega1g_ChangeMode,
      nop_0805b5dc,
      nop_0805b740,
      nop_0805b7ec,
      nop_0805b874,
  };
  static const Omega1Func sOmegaGoldUpdates2[8] = {
      Omega1g_Mode0,
      Omega1g_Mode1,
      Omega1g_Mode2,
      Omega1g_Neutral,
      Omega1g_Laser,
      Omega1g_Mode5,
      Omega1g_Mode6,
      Omega1g_Mode7,
  };

  if (((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) {
    if (!(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
      SET_BOSS_ROUTINE(p, ENTITY_DIE);
      Omega1g_Die(p);
      return;
    }
  }
  if (p->mode[1] > 1 && p->mode[1] != 6) StepPaletteAnimation(PANIM_102);
  (sOmegaGoldUpdates1[p->mode[1]])(p);
  (sOmegaGoldUpdates2[p->mode[1]])(p);
}

static void Omega1g_Death0(Omega1* p);
static void Omega1g_Death1(Omega1* p);

static void Omega1g_Die(Omega1* p) {
  static const Omega1Func sOmegaGoldDeads[2] = {
      Omega1g_Death0,
      Omega1g_Death1,
  };
  (sOmegaGoldDeads[p->mode[1]])(p);
}

static void Omega1g_Disappear(Omega1* p) {
  RemovePaletteAnimation(PANIM_11);
  RemovePaletteAnimation(PANIM_102);
  RemovePaletteAnimation(PANIM_103);
  RemovePaletteAnimation(PANIM_271);
  DeleteBoss((void*)p);
}

// 撃破演出の前半, 元の高さへ戻りながらスクリプトの合図を待つ
static void Omega1g_Death0(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      PlaySound(SE_OMEGA1_DEATH);
      RemovePaletteAnimation(PANIM_11);
      RemovePaletteAnimation(PANIM_102);
      RemovePaletteAnimation(PANIM_103);
      RemovePaletteAnimation(PANIM_271);
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 90;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y += Q8_MUL_FLOOR(p->homeY - p->pos.y, Q8(0.032));
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->pos.y += Q8_MUL_FLOOR(p->homeY - p->pos.y, Q8(0.032));
      if (p->actor->signals & BOSS_SIGNAL_DEATH) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 撃破演出の後半, 小刻みに左右へ震えながら落ちていき, 消えてスクリプトに知らせる
static void Omega1g_Death1(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 180;
      VELOCITY(p)->y = 0;
      UNK_COORD(p)->x = p->pos.x;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.032);
      if (VELOCITY(p)->y > PIXEL(1.125)) VELOCITY(p)->y = PIXEL(1.125);
      p->pos.y += VELOCITY(p)->y;
      if (p->work[2] % 2 == 0) {
        // IDIOM(plus-minus-n)
        p->pos.x = UNK_COORD(p)->x + PIXEL(JITTER(gRng, 3));
      }
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      gStageRun.vm.active |= VM_FLAG1;
      p->flags &= ~DISPLAY;
      gWorld.state[1] = 0;
      break;
    }
  }
}

static bool32 FUN_0805b41c(Omega1* p) { return TRUE; }

static void Omega1g_Mode0(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
        gWorld.state[1] = 1;
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 FUN_0805b45c(Omega1* p) { return TRUE; }

static void Omega1g_Mode1(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      p->work[2] = 60;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 FUN_0805b4a4(Omega1* p) { return TRUE; }

static void Omega1g_Mode2(Omega1* p) {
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

// 待ち時間が尽きたら次の行動を乱数で選ぶ, 直前の 2 回が同じ行動ならそれとは違うものにする
static bool32 Omega1g_ChangeMode(Omega1* p) {
  if (p->mode[2] != 0 && p->work[3] != 0) {
    p->work[3]--;
    if (p->work[3] == 0) {
      u32 mode;
      if (p->prevModes[0] == p->prevModes[1]) {
        u32 idx = (RANDOM(gRng) % sOmega1gModes[0]);
        mode = sOmega1gModes[1 + idx];
        if (mode == p->prevModes[0]) {
          mode = Omega1g_NextMode(p, mode);
        }
        p->mode[1] = mode, p->mode[2] = 0;
      } else {
        u32 idx = (RANDOM(gRng) % sOmega1gModes[0]);
        mode = sOmega1gModes[1 + idx];
        p->mode[1] = mode, p->mode[2] = 0;
      }
      p->prevModes[1] = p->prevModes[0];
      p->prevModes[0] = mode;
    }
  }
  return TRUE;
}

static void Omega1g_Neutral(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sOmegaGoldHitboxDefs[1]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[3] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Omega1g_Hover(p);
      break;
    }
  }
}

static bool32 nop_0805b5dc(Omega1* p) { return TRUE; }

Entity* CreateOmega1gLaser(s32 speed, u8 dir, s32 delay, void* omega);

static void Omega1g_Laser(Omega1* p) {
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
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3] = 48;
      if (p->mode[3] == 0) {
        CreateOmega1gLaser(PIXEL(4.813), sOmega1g_080fefb8[p->work[2] - 1], 48, p);
      } else {
        CreateOmega1gLaser(PIXEL(4.813), sOmega1g_080fefbb[p->work[2] - 1], 48, p);
      }
      StepPaletteAnimation(PANIM_11);
      p->mode[2]++;
      break;
    }
    case 2: {
      Omega1g_Hover(p);
      if (p->work[3] != 0 && --p->work[3] == 0) {
        p->mode[2]++;
      }
      Omega1g_Hover(p);
      StepPaletteAnimation(PANIM_11);
      break;
    }
    case 3: {
      Omega1g_Hover(p);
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
      Omega1g_Hover(p);
      StepPaletteAnimation(PANIM_11);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 nop_0805b740(Omega1* p) { return TRUE; }

static void Omega1g_Mode5(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING_2(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 255, p->work[3] = 255;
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
      Omega1g_Hover(p);
      break;
    }
    case 2: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      StepPaletteAnimation(PANIM_11);
      Omega1g_Hover(p);
      break;
    }
  }
}

static bool32 nop_0805b7ec(Omega1* p) { return TRUE; }

static void Omega1g_Mode6(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING_2(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 255, p->work[3] = 255;
      RemovePaletteAnimation(PANIM_102);
      StartPaletteAnimation(PANIM_103, 768);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((Entity*)p->sword)->mode[2] > 29) {
        StartPaletteAnimation(PANIM_102, 768);
        p->mode[1] = 3, p->mode[2] = 0;
      } else {
        StepPaletteAnimation(PANIM_103);
        Omega1g_Hover(p);
      }
      break;
    }
  }
}

static bool32 nop_0805b874(Omega1* _) { return TRUE; }

static void Omega1g_Mode7(Omega1* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(0.25)) VELOCITY(p)->y = PIXEL(0.25);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static u16 Omega1g_NextMode(Omega1* _, u32 old) {
  s32 i;
  for (i = 0; i < (s32)ARRAY_COUNT(sOmega1g_080fefd0); i++) {
    if (sOmega1g_080fefd0[i] == old) {
      return sOmega1g_080fefd0[(i + 1) % ((s32)ARRAY_COUNT(sOmega1g_080fefd0))];
    }
  }
}

// 0x0805B8E0
static void Omega1g_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  {
    Boss* p = (Boss*)body->owner;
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

// 0x0805B924
// オメガが縦にふわふわする処理
static void Omega1g_Hover(Omega1* p) {
  u16 val = (p->hoverPhase + 1) & 0xFF;
  p->hoverPhase = val;
  p->pos.y = UNK_COORD(p)->y + (gSineTable[val] << 3);
}

static const HitboxDef sOmegaGoldHitboxDefs[8] = {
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
     range : {PIXEL(20), -PIXEL(64), PIXEL(54), -PIXEL(128)},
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
};  // 0x08364C74
