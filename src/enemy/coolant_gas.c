#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "vfx.h"

// 氷の前線基地の冷却パイプから出る冷却ガス, 冷気がゼロに当たると氷に閉じ込める
typedef struct CoolantGas {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[16];      // 0xB4
} CoolantGas;
static_assert(sizeof(CoolantGas) == sizeof(Enemy));

// CoolantGas.work[0], 種類
#define COOLANT_GAS_VENT_LEFT 0   // 左へ吹く噴出口 (見えない)
#define COOLANT_GAS_VENT_RIGHT 1  // 右へ吹く噴出口
#define COOLANT_GAS_VENT_UP 2     // 上へ吹く噴出口
#define COOLANT_GAS_VENT_DOWN 3   // 下へ吹く噴出口
#define COOLANT_GAS_CLOUD 4       // 冷気の煙, ゼロに当たると氷 (CoolantGas_FreezeZero) に変わる
#define COOLANT_GAS_PUFF 5        // 小さい煙

typedef void (*CoolantGasFunc)(CoolantGas*);

static const s16 sCoolantGasVelocities[4][2];
static const s8 sCoolantGasVentOffsets[4][2];
static const MotionID sCoolantGasIceShardMotions[4];

static void CoolantGas_Init(CoolantGas*);
static void CoolantGas_Update(CoolantGas*);
static void CoolantGas_Die(CoolantGas*);

const EnemyRoutine gCoolantGasRoutine = {
    [ENTITY_INIT] = (void*)CoolantGas_Init,
    [ENTITY_UPDATE] = (void*)CoolantGas_Update,
    [ENTITY_DIE] = (void*)CoolantGas_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void CreateCoolantGasCloud(s32 x, s32 y, u8 dir) {
  CoolantGas* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_COOLANT_GAS);
    p->work[0] = COOLANT_GAS_CLOUD, p->work[1] = dir;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = sCoolantGasVelocities[dir][0];
    VELOCITY(p)->y = sCoolantGasVelocities[dir][1];
    UNK_COORD(p)->x = PIXEL(3) / 2;
  }
}

static void CreateCoolantGasPuff(s32 x, s32 y, u8 dir) {
  CoolantGas* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_COOLANT_GAS);
    p->work[0] = COOLANT_GAS_PUFF;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = sCoolantGasVelocities[dir][0] / 2;
    VELOCITY(p)->y = sCoolantGasVelocities[dir][1] / 2;
  }
}

// 0x08094AD8
void CoolantGas_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

static const u8 sCoolantGasInitModes[6];
static const HitboxDef sCoolantGasHitboxDefs[3];

static void CoolantGas_Init(CoolantGas* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sCoolantGasInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sCoolantGasHitboxDefs, 1, CoolantGas_OnHit);
  if (p->work[0] < COOLANT_GAS_CLOUD) {
    p->pos.x += PIXEL(sCoolantGasVentOffsets[p->work[0]][0]);
    p->pos.y += PIXEL(sCoolantGasVentOffsets[p->work[0]][1]);
    p->work[2] = 30;
  }
  CoolantGas_Update(p);
}

static void CoolantGas_PreUpdateNop(CoolantGas*);
static void CoolantGas_CheckFreeze(CoolantGas*);
static void CoolantGas_CheckThaw(CoolantGas*);

static void CoolantGas_Vent(CoolantGas*);
static void CoolantGas_Cloud(CoolantGas*);
static void CoolantGas_Puff(CoolantGas*);
static void CoolantGas_FreezeZero(CoolantGas*);

static void CoolantGas_Update(CoolantGas* p) {
  static const CoolantGasFunc sCoolantGasUpdates1[4] = {
      CoolantGas_PreUpdateNop,
      CoolantGas_CheckFreeze,
      CoolantGas_PreUpdateNop,
      CoolantGas_CheckThaw,
  };
  static const CoolantGasFunc sCoolantGasUpdates2[4] = {
      CoolantGas_Vent,
      CoolantGas_Cloud,
      CoolantGas_Puff,
      CoolantGas_FreezeZero,
  };
  (sCoolantGasUpdates1[p->mode[1]])(p);
  (sCoolantGasUpdates2[p->mode[1]])(p);
}

static void CoolantGas_Die(CoolantGas* p) { SET_ENEMY_ROUTINE(p, ENTITY_EXIT); }

static void CoolantGas_PreUpdateNop(CoolantGas* _) {}

static void CoolantGas_CheckFreeze(CoolantGas* p) {
  if ((p->body).status & BODY_STATUS_BINDING) {
    p->mode[1] = 3, p->mode[2] = 0;
  }
}

static void CoolantGas_CheckThaw(CoolantGas* p) {
  if (!((p->body).status & BODY_STATUS_BINDING) || ((pZero2->body).status & BODY_STATUS_WHITE)) {
    Coords32 c;
    PlaySound(SE_ICE_BREAK);
    c.x = p->pos.x, c.y = p->pos.y - PIXEL(16);
    FUN_080b7ffc((void*)p, &c, (MotionID*)sCoolantGasIceShardMotions, 4);
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// 姿を見せずに小さい煙を 2 回出してから, 60 フレームの間 9 フレームごとに冷気を飛ばし, 120 フレーム休んで繰り返す
static void CoolantGas_Vent(CoolantGas* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[3] = 2;
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      CreateCoolantGasPuff(p->pos.x, p->pos.y, p->work[0]);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->work[3]--;
        if (p->work[3] == 0) {
          p->mode[2]++;
        } else {
          p->mode[2] = 2;
        }
      }
      break;
    }
    case 4: {
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->work[2] % 9 == 0) CreateCoolantGasCloud(p->pos.x, p->pos.y, p->work[0]);
      if (--p->work[2] == 0) {
        p->mode[2] = 0;
        p->work[2] = 120;
      }
      break;
    }
  }
}

// 冷気の煙を飛ばし, 56 ドット進んだら速さ半分の煙 (モード 2) に変わって消える, ゼロが無敵の間は攻撃判定を持たない
static void CoolantGas_Cloud(CoolantGas* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM200_SMOKE, 0));
      UNK_COORD(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((pZero2->body).invincibleTime) {
        Hitbox_SetDefs(&p->body, &sCoolantGasHitboxDefs[0]);
      } else {
        Hitbox_SetDefs(&p->body, &sCoolantGasHitboxDefs[1]);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UNK_COORD(p)->y += UNK_COORD(p)->x;
      if (UNK_COORD(p)->y > PIXEL(56)) {
        CreateCoolantGasPuff(p->pos.x, p->pos.y, p->work[1]);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void CoolantGas_Puff(CoolantGas* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM200_SMOKE, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      break;
    }
  }
}

// なんかこれ用意したらコンパイル結果が一致した...

static void CoolantGas_FreezeZero(CoolantGas* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 15;
      PlaySound(SE_ICE_40);
      p->work[2] = 0;
      Hitbox_SetDefs(&p->body, &sCoolantGasHitboxDefs[2]);
      SetSpriteAnimation(p, MOTION(OM088_LOCOMO_IF_ICE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      ZERO_B4(pZero2)->struggleRequest = 1;
      ZERO_B4(pZero2)->struggleMotion = 0;
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x = pZero2->pos.x;
      p->pos.y = pZero2->pos.y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sCoolantGasHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     bindFlags : 0x41,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     bindFlags : 0x41,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(64), PIXEL(64)},
     },
};  // 0x08369EFC

static const s16 sCoolantGasVelocities[4][2] = {
    {-(PIXEL(3) / 2), PIXEL(0)       },
    {(PIXEL(3) / 2),  PIXEL(0)       },
    {PIXEL(0),        -(PIXEL(3) / 2)},
    {PIXEL(0),        (PIXEL(3) / 2) },
};  // 0x08369F44

static const u8 sCoolantGasInitModes[6] = {
    0,
    0,
    0,
    0,
    1,
    2,
};  // 0x08369F54

static const s8 sCoolantGasVentOffsets[4][2] = {
    {8,  0 },
    {-8, 0 },
    {0,  8 },
    {0,  -8},
};  // 0x08369F5A

static const MotionID sCoolantGasIceShardMotions[4] = {
    MOTION(OM088_LOCOMO_IF_ICE, 1),
    MOTION(OM088_LOCOMO_IF_ICE, 2),
    MOTION(OM088_LOCOMO_IF_ICE, 3),
    MOTION(OM088_LOCOMO_IF_ICE, 4),
};  // 0x08369F62
