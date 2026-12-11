#include "boss.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "palette_animation.h"
#include "random.h"
#include "stage/weil_labo.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

// I call Omega Second Form "Omega ZX" because his shoulder pads look like Zero and X.

typedef struct PACKED ALIGNED(2) {
  MotionID motions[2];  // 0x0
  u8 head;              // 0x4, レーザーを撃つ頭
  u8 _;                 // 0x5, padding
} OmegaZXProjectileTemplate;
static_assert(sizeof(OmegaZXProjectileTemplate) == 6);

typedef struct OmegaZX {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4;          // 0xB4
  s8 prevModes[2];    // 0xB5
  u8 unk_b7;          // 0xB7
  s32 hoverBaseY;     // 0xB8, 浮かぶ高さの基準
  Entity* unk_bc;     // 0xBC
  u16 hoverPhaseY;    // 0xC0
  u16 hoverPhaseX;    // 0xC2
  Entity* unk_c4;     // 0xC4
  u8 laserPattern;    // 0xC8, トリプルレーザーを撃つ順番の組 (0..5)
  u8 unk_c9[3];       // 0xC9
  Entity* enemy60;    // 0xCC
  s32 y_d0;           // 0xD0
  u8 unk_d4[16];      // 0xD4
} OmegaZX;
static_assert(sizeof(OmegaZX) == sizeof(Boss));

typedef bool32 (*OmegaZXBoolFunc)(OmegaZX*);
typedef void (*OmegaZXFunc)(OmegaZX*);

static const HitboxDef sOmegaZXHitboxDefs[];
static const OmegaZXProjectileTemplate sOmegaZXProjectileTemplates[18];

Entity* CreateOmegaZX_X(Coords32* c, u8 kind, Entity* boss);

static void OmegaZX_Init(OmegaZX*);
static void OmegaZX_Update(OmegaZX*);
static void OmegaZX_Die(OmegaZX*);
static void OmegaZX_Disappear(OmegaZX*);

const BossRoutine gOmegaZXRoutine = {
    [ENTITY_INIT] = (void*)OmegaZX_Init,
    [ENTITY_UPDATE] = (void*)OmegaZX_Update,
    [ENTITY_DIE] = (void*)OmegaZX_Die,
    [ENTITY_DISAPPEAR] = (void*)OmegaZX_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static OmegaZX* UNUSED CreateOmegaZX(Coords32* c, u8 n) {
  OmegaZX* p = AllocEntityLast(gBossHeaderPtr);
  if (p != NULL) {
    INIT_BOSS_ROUTINE(p, BOSS_OMEGA_ZX);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static void OmegaZX_OnHit(HitboxBody*, Coords32*, Coords32*);

// 残差は原典に残っている使われない計算 (r7 = pos.y - PIXEL(80)) と, そのせいで 0 が ip に入り r6 も push される点
// Tier A は試済 (y の再代入, 空の inline 関数, 定数の if, 一時変数), 未: 使われない計算が残る書き方
NON_MATCH static void OmegaZX_Init(OmegaZX* p) {
#ifdef NONMATCHING_C
  Coords32 c;
  s32 y;
  WeilLabo_SetOmegaZX((Boss*)p, &p->pos, VELOCITY(p));
  gWorld.state[1] = 0;
  p->flags &= ~DISPLAY;
  ResetBossBody((void*)p, &sOmegaZXHitboxDefs[0], 96);
  HitboxBody_SetOnHit(OmegaZX_OnHit, &p->body);
  p->unk_b4 = 0;
  p->prevModes[0] = -1;
  p->prevModes[1] = p->prevModes[0];
  p->unk_bc = NULL;
  p->unk_b7 = 0;
  p->hoverPhaseY = 0;
  p->hoverPhaseX = 0;
  y = p->pos.y - PIXEL(80);
  y = CAM->pos.y + PIXEL(64) - 1;
  p->pos.y = y - PIXEL(40);
  p->hoverBaseY = p->pos.y;
  p->pos.y += PIXEL(180);
  (*VELOCITY(p)) = p->pos;
  UNK_COORD(p)->y = p->hoverBaseY;
  UNK_COORD(p)->x = p->pos.x;
  p->link = NULL;
  p->unk_bc = NULL;
  p->unk_c4 = NULL;
  p->enemy60 = NULL;
  if (p->work[0] == 0) {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
  }
  CreateOmegaZX_X(&c, 0, (Entity*)p);
  CreateOmegaZX_X(&c, 1, (Entity*)p);
  p->enemy60 = CreateOmegaZX_X(&c, 2, (Entity*)p);
  StartPaletteAnimation(PANIM_167, 0x2C0);
  StartPaletteAnimation(PANIM_168, 0x2E0);
  StartPaletteAnimation(PANIM_169, 0x300);
  StartPaletteAnimation(PANIM_170, 0x2C0);
  OmegaZX_Update(p);
#else
  INCFUNC("asm/func/OmegaZX_Init.inc");
#endif
}

static u16 OmegaZX_NextMode(OmegaZX* p, u32 mode);

static bool32 FUN_08060f98(OmegaZX*);
static bool32 FUN_08060fd8(OmegaZX*);
static bool32 FUN_08061064(OmegaZX*);
static bool32 FUN_080610a8(OmegaZX*);
static bool32 FUN_08061230(OmegaZX*);
static bool32 FUN_080612d4(OmegaZX*);
static bool32 FUN_080613b8(OmegaZX*);
static bool32 FUN_080614a4(OmegaZX*);
static bool32 FUN_080615d8(OmegaZX*);

static void OmegaZX_Mode0(OmegaZX*);
static void OmegaZX_Mode1(OmegaZX*);
static void OmegaZX_Mode2(OmegaZX*);
static void OmegaZX_Neutral(OmegaZX*);
static void OmegaZX_ExceedBuster(OmegaZX*);
void OmegaZX_Mode5(OmegaZX*);
void OmegaZX_BindingBall(OmegaZX*);
void OmegaZX_TripleLaser(OmegaZX*);
void OmegaZX_ExceedBusterNeo(OmegaZX*);
static void OmegaZX_Hover(OmegaZX*);

static void OmegaZX_Update(OmegaZX* p) {
  static const OmegaZXBoolFunc sOmegaZXUpdates1[9] = {
      FUN_08060f98,
      FUN_08060fd8,
      FUN_08061064,
      FUN_080610a8,
      FUN_08061230,
      FUN_080612d4,
      FUN_080613b8,
      FUN_080614a4,
      FUN_080615d8,
  };

  static const OmegaZXFunc sOmegaZXUpdates2[9] = {
      OmegaZX_Mode0,
      OmegaZX_Mode1,
      OmegaZX_Mode2,
      OmegaZX_Neutral,
      OmegaZX_ExceedBuster,
      OmegaZX_Mode5,
      OmegaZX_BindingBall,
      OmegaZX_TripleLaser,
      OmegaZX_ExceedBusterNeo,
  };

  if (((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) {
    if (!(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
      SET_BOSS_ROUTINE(p, ENTITY_DIE);
      OmegaZX_Die(p);
      return;
    }
  }

  (sOmegaZXUpdates1[p->mode[1]])(p);
  (sOmegaZXUpdates2[p->mode[1]])(p);
}

static void OmegaZX_Death0(OmegaZX*);
static void OmegaZX_Death1(OmegaZX*);

static void OmegaZX_Die(OmegaZX* p) {
  static const OmegaZXFunc sOmegaZXDeads[2] = {
      OmegaZX_Death0,
      OmegaZX_Death1,
  };
  (sOmegaZXDeads[p->mode[1]])(p);
}

static void OmegaZX_Disappear(OmegaZX* p) {
  RemovePaletteAnimation(PANIM_167);
  RemovePaletteAnimation(PANIM_168);
  RemovePaletteAnimation(PANIM_169);
  RemovePaletteAnimation(PANIM_170);
  DeleteBoss((void*)p);
}

static void OmegaZX_Death0(OmegaZX* p) {
  switch (p->mode[2]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      EXIT_BODY(p);
      p->work[2] = 90;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      StepPaletteAnimation(PANIM_167);
      StepPaletteAnimation(PANIM_168);
      StepPaletteAnimation(PANIM_169);
      StepPaletteAnimation(PANIM_170);
      if (p->work[2] != 0) {
        p->work[2]--;
        if (p->work[2] == 0) p->mode[2]++;
      }
      break;
    }
    case 2: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 煙と爆発音を出しながら落ちていき, 落ち切ったらスクリプトに合図して姿を消す
static void OmegaZX_Death1(OmegaZX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[3] = 0;
      p->work[2] = 182;
      UNK_COORD(p)->y = 0;
      p->mode[3] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      StepPaletteAnimation(PANIM_167);
      StepPaletteAnimation(PANIM_168);
      StepPaletteAnimation(PANIM_169);
      StepPaletteAnimation(PANIM_170);
      UNK_COORD(p)->y += PIXEL(1) / 32;
      if (UNK_COORD(p)->y > PIXEL(1.25)) UNK_COORD(p)->y = PIXEL(1.25);
      p->pos.y += UNK_COORD(p)->y;
      VELOCITY(p)->y += UNK_COORD(p)->y;
      if (p->work[3] % 2 == 0) {
        Coords32 c;
        c = p->pos;
        c.y += PIXEL(50);
        // IDIOM(plus-minus-n)
        c.x += PIXEL(JITTER(gRng, 85));
        c.y += PIXEL(RANDOM(gRng) % 150 - 95);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      }
      if (p->work[3] % p->mode[3] == 0) {
        p->mode[3] = RANDOM(gRng) % 6 + 8;
        PlaySound(SE_ENEMY_EXPLODE);
      }
      p->work[3]++;
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 2: {
      RemovePaletteAnimation(PANIM_167);
      RemovePaletteAnimation(PANIM_168);
      RemovePaletteAnimation(PANIM_169);
      RemovePaletteAnimation(PANIM_170);
      gStageRun.vm.active |= VM_FLAG1;
      p->flags &= ~DISPLAY;
      gWorld.state[1] = 0;
      break;
    }
  }
}

static bool32 FUN_08060f98(OmegaZX* p) { return TRUE; }

static void OmegaZX_Mode0(OmegaZX* p) {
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

static bool32 FUN_08060fd8(OmegaZX* p) { return TRUE; }

static void OmegaZX_Mode1(OmegaZX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      p->y_d0 = 0x280;
      p->work[2] = 240;
      FALLTHROUGH;
    }
    case 1: {
      s32 vy = p->y_d0;
      vy += Q8_MUL_FLOOR(0x98 - vy, Q8(0.04));
      p->y_d0 = vy;
      p->pos.y -= vy;
      if (p->pos.y < p->hoverBaseY) p->pos.y = p->hoverBaseY;
      (*VELOCITY(p)) = p->pos;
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

static bool32 FUN_08061064(OmegaZX* p) { return TRUE; }

Entity* CreateOmegaZXEyeGlow(Coords32* c, void* _, Entity* e);

static void OmegaZX_Mode2(OmegaZX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        Coords32 c;
        p->link = CreateOmegaZXEyeGlow(&c, NULL, (void*)p);
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 FUN_080610a8(OmegaZX* p) { return TRUE; }

// 浮かびながら待ち, HP に応じた表から同じ技が 3 回続かないように次の技を選ぶ
static void OmegaZX_Neutral(OmegaZX* p) {
  static ALIGNED(4) u8 sOmegaZXModes[1 + 16] = {16, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7};  // 0x080FEFD8
  static u8 sOmegaZXLowHpModes[1 + 16] = {16, 4, 4, 5, 5, 6, 6, 6, 7, 7, 7, 8, 8, 8, 8, 8, 8};        // HP が 32 以下のときの技, エクシードバスターNEO (8) が加わる

  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sOmegaZXHitboxDefs[1]);
      if (p->mode[3] == 0xFF) {
        p->work[3] = 1;
        p->mode[3] = 0;
      } else {
        p->work[3] = 120;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      OmegaZX_Hover(p);
      if ((p->work[3] != 0) && (--p->work[3] == 0)) {
        u32 mode, idx;
        if (p->prevModes[0] == p->prevModes[1]) {
          if ((p->body).hp <= 32) {
            idx = RANDOM(gRng) % sOmegaZXLowHpModes[0];
            mode = sOmegaZXLowHpModes[1 + idx];
            if (mode == p->prevModes[0]) mode = OmegaZX_NextMode(p, mode);
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            idx = RANDOM(gRng) % sOmegaZXModes[0];
            mode = sOmegaZXModes[1 + idx];
            if (mode == p->prevModes[0]) mode = OmegaZX_NextMode(p, mode);
            p->mode[1] = mode, p->mode[2] = 0;
          }
        } else {
          if ((p->body).hp <= 32) {
            idx = RANDOM(gRng) % sOmegaZXLowHpModes[0];
            mode = sOmegaZXLowHpModes[1 + idx];
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            idx = RANDOM(gRng) % sOmegaZXModes[0];
            mode = sOmegaZXModes[1 + idx];
            p->mode[1] = mode, p->mode[2] = 0;
          }
        }

        p->prevModes[1] = p->prevModes[0];
        p->prevModes[0] = mode;
      }
      break;
    }
  }
}

static bool32 FUN_08061230(OmegaZX* p) { return TRUE; }

// 光りながら浮かび, その間に X の部位がエクシードバスターを 3 発撃つ
static void OmegaZX_ExceedBuster(OmegaZX* p) {
  switch (p->mode[2]) {
    case 0: {
      RemovePaletteAnimation(PANIM_167);
      RemovePaletteAnimation(PANIM_168);
      RemovePaletteAnimation(PANIM_169);
      RemovePaletteAnimation(PANIM_170);
      StartPaletteAnimation(PANIM_167, 0x2C0);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      OmegaZX_Hover(p);
      StepPaletteAnimation(PANIM_167);
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[2] = 60;
      p->mode[2]++;
      break;
    }
    case 3: {
      OmegaZX_Hover(p);
      StepPaletteAnimation(PANIM_167);
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      OmegaZX_Hover(p);
      RemovePaletteAnimation(PANIM_167);
      p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 FUN_080612d4(OmegaZX* p) { return TRUE; }

Projectile* CreateOmegaZXProj(Entity* parent, Coords32* c, u8 n);

void OmegaZX_Mode5(OmegaZX* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      RemovePaletteAnimation(PANIM_167);
      RemovePaletteAnimation(PANIM_168);
      RemovePaletteAnimation(PANIM_169);
      RemovePaletteAnimation(PANIM_170);
      StartPaletteAnimation(PANIM_170, 0x2C0);
      CreateOmegaZXProj((void*)p, &p->pos, 1);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      StepPaletteAnimation(PANIM_170);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      c.x = -PIXEL(35);
      c.y = -PIXEL(86);
      p->unk_c4 = (Entity*)CreateOmegaZXProj((void*)p, &c, 3);
      p->work[2] = 0xFF;
      p->work[3] = -1;
      p->mode[2]++;
      break;
    }
    case 3: {
      StepPaletteAnimation(PANIM_170);
      if ((p->unk_c4)->mode[0] > 1) {
        p->unk_c4 = NULL;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      RemovePaletteAnimation(PANIM_170);
      p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 FUN_080613b8(OmegaZX* p) { return TRUE; }

Projectile* CreateOmegaZXSparkChaser(Entity* parent, Coords32* c, u8 n);
Projectile* CreateOmegaZXTripleLaser(Entity* parent, Coords32* c, MotionID m, u8 head);
Entity* CreateOmegaZXBindingBallBurst(Entity* parent, Coords32* c, u8 n);

void OmegaZX_BindingBall(OmegaZX* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      RemovePaletteAnimation(PANIM_167);
      RemovePaletteAnimation(PANIM_168);
      RemovePaletteAnimation(PANIM_169);
      RemovePaletteAnimation(PANIM_170);
      StartPaletteAnimation(PANIM_168, 0x2E0);
      CreateOmegaZXBindingBallBurst((void*)p, &p->pos, 0);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      OmegaZX_Hover(p);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      c.x = p->pos.x - PIXEL(4);
      c.y = p->pos.y - PIXEL(34);
      p->unk_c4 = (Entity*)CreateOmegaZXSparkChaser((void*)p, &c, 0);
      p->mode[2]++;
      break;
    }
    case 3: {
      OmegaZX_Hover(p);
      StepPaletteAnimation(PANIM_168);
      if ((p->unk_c4)->mode[0] > 1) {
        p->unk_c4 = NULL;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      OmegaZX_Hover(p);
      RemovePaletteAnimation(PANIM_168);
      p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 FUN_080614a4(OmegaZX* p) { return TRUE; }

// 6 通りの順番から 1 つ選び, 3 つの頭から 1 本ずつレーザーを撃つ
// 残差は case 1 の表の先頭を読む位置 (原典は添字より先) と, head を (表 + 4) + 添字 * 6 で読む 2 命令
// Tier A-C は試済 (PACKED を packed, aligned(2) に, 添字の一時変数 / 引数に直書き / (pattern + 1) * 3), 未: 引数の評価順
NON_MATCH void OmegaZX_TripleLaser(OmegaZX* p) {
#ifdef NONMATCHING_C
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      RemovePaletteAnimation(PANIM_167);
      RemovePaletteAnimation(PANIM_168);
      RemovePaletteAnimation(PANIM_169);
      RemovePaletteAnimation(PANIM_170);
      StartPaletteAnimation(PANIM_169, 0x300);
      p->work[3] = 3;
      p->laserPattern = RANDOM(gRng) % 6;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 i;
      c = p->pos;
      i = p->laserPattern * 3 + 3;
      i -= p->work[3];
      CreateOmegaZXTripleLaser((Entity*)p, &c, sOmegaZXProjectileTemplates[i].motions[0], sOmegaZXProjectileTemplates[i].head);
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      StepPaletteAnimation(PANIM_169);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->work[3]--;
        if (p->work[3] == 0) {
          p->mode[2]++;
        } else {
          p->mode[2] = 1;
        }
      }
      break;
    }
    case 3: {
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      StepPaletteAnimation(PANIM_169);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        RemovePaletteAnimation(PANIM_169);
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/OmegaZX_TripleLaser.inc");
#endif
}

static bool32 FUN_080615d8(OmegaZX* p) { return TRUE; }

// 光りながら浮かび, X の部位がエクシードバスターNEO を撃ち終えたら Neutral に戻る
void OmegaZX_ExceedBusterNeo(OmegaZX* p) {
  switch (p->mode[2]) {
    case 0: {
      RemovePaletteAnimation(PANIM_167);
      RemovePaletteAnimation(PANIM_168);
      RemovePaletteAnimation(PANIM_169);
      RemovePaletteAnimation(PANIM_170);
      StartPaletteAnimation(PANIM_167, 0x2C0);
      OmegaZX_Hover(p);
      p->mode[2]++;
      break;
    }
    case 1: {
      OmegaZX_Hover(p);
      StepPaletteAnimation(PANIM_167);
      if ((p->enemy60)->mode[1] != 7) {
        RemovePaletteAnimation(PANIM_167);
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 直前の技の次の技を返す, HP が 32 以下になると 5 つ目の技も順番に入る
static u16 OmegaZX_NextMode(OmegaZX* p, u32 mode) {
  static u16 sOmegaZXAttackModes[5] = {4, 5, 6, 7, 8};
  s32 i;
  if ((p->body).hp <= 32) {
    for (i = 0; i < 5; i++) {
      if (sOmegaZXAttackModes[i] == mode) return sOmegaZXAttackModes[(i + 1) % 5];
    }
  } else {
    for (i = 0; i < 4; i++) {
      if (sOmegaZXAttackModes[i] == mode) return sOmegaZXAttackModes[(i + 1) % 4];
    }
  }
}

// 攻撃を受けたら目の光などの付属物を隠し, 消えかけのものは手放す
static void OmegaZX_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  if (((OmegaZX*)body->owner)->link != NULL) {
    if ((((OmegaZX*)body->owner)->link)->mode[0] > 1) {
      ((OmegaZX*)body->owner)->link = NULL;
    } else {
      (((OmegaZX*)body->owner)->link)->flags &= ~DISPLAY;
    }
  }
  if (((OmegaZX*)body->owner)->unk_bc != NULL) {
    if ((((OmegaZX*)body->owner)->unk_bc)->mode[0] > 1) {
      ((OmegaZX*)body->owner)->unk_bc = NULL;
    } else {
      (((OmegaZX*)body->owner)->unk_bc)->flags &= ~DISPLAY;
    }
  }
}

// 基準の位置のまわりを上下左右にゆらゆら浮かぶ
static void OmegaZX_Hover(OmegaZX* p) {
  u16 phase;
  s32 offset;

  phase = (p->hoverPhaseY + 1) & 0xFF;
  p->hoverPhaseY = phase;
  offset = SIN(phase) << 2;
  p->pos.y = UNK_COORD(p)->y + offset;

  phase = (p->hoverPhaseX + 2) & 0xFF;
  p->hoverPhaseX = phase;
  offset = SIN(phase) << 3;
  p->pos.x = UNK_COORD(p)->x + offset;

  VELOCITY(p)->y += ((p->pos.y - VELOCITY(p)->y) << 3) >> 8;
  VELOCITY(p)->x = p->pos.x;
}

static const HitboxDef sOmegaZXHitboxDefs[3] = {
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
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(33), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(33), PIXEL(16), PIXEL(16)},
     },
};  // 0x083655D4

static const OmegaZXProjectileTemplate sOmegaZXProjectileTemplates[18] = {
    [0] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 0), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 1)}, head : 0},
    [1] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 2), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 3)}, head : 1},
    [2] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 4), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 5)}, head : 2},
    [3] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 0), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 1)}, head : 0},
    [4] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 4), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 5)}, head : 2},
    [5] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 2), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 3)}, head : 1},
    [6] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 2), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 3)}, head : 1},
    [7] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 0), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 1)}, head : 0},
    [8] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 4), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 5)}, head : 2},
    [9] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 2), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 3)}, head : 1},
    [10] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 4), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 5)}, head : 2},
    [11] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 0), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 1)}, head : 0},
    [12] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 4), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 5)}, head : 2},
    [13] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 0), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 1)}, head : 0},
    [14] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 2), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 3)}, head : 1},
    [15] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 4), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 5)}, head : 2},
    [16] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 2), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 3)}, head : 1},
    [17] = {motions : {MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 0), MOTION(CM187_OMEGA_ZX_TRIPLE_LASER, 1)}, head : 0},
};  // 0x0836561C
