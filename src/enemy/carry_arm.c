#include "enemy.h"
#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "random.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

// ファーブニルのミニゲームのキャリーアーム (work[0] == 0) と, それが運び去ろうとする荷物 (work[0] == 1)
// キャリーアームの link は狙う荷物, 荷物の link は自分を狙うキャリーアーム, 荷物の owner は自分をつかんだキャリーアーム
typedef struct CarryArm {
  HITBOX_ENTITY_HDR;           // 0x00
  FefnirMinigameState* state;  // 0xB4
  bool8 noTarget;              // 0xB8, 狙う荷物がない (ほかのキャリーアームが先に狙っていた) か
  u8 unk_b9[11];               // 0xB9
} CarryArm;
static_assert(sizeof(CarryArm) == sizeof(Enemy));

typedef void (*CarryArmFunc)(CarryArm*);

void CarryArm_Init(CarryArm* p);
void CarryArm_Update(CarryArm* p);
void CarryArm_Die(CarryArm* p);

const EnemyRoutine gCarryArmRoutine = {
    [ENTITY_INIT] = (void*)CarryArm_Init,
    [ENTITY_UPDATE] = (void*)CarryArm_Update,
    [ENTITY_DIE] = (void*)CarryArm_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

void nop_080716a8(CarryArm* p);

static const CarryArmFunc sCarryArmUpdates1[6] = {
    nop_080716a8,
    nop_080716a8,
    nop_080716a8,
    nop_080716a8,
    nop_080716a8,
    nop_080716a8,
};

void CarryArm_Mode0(CarryArm* p);
static void CarryArm_Mode1(CarryArm* p);
void CarryArm_Mode2(CarryArm* p);
void CarryArm_Mode3(CarryArm* p);
void CarryArm_Mode4(CarryArm* p);
void CarryArm_Mode5(CarryArm* p);

static const CarryArmFunc sCarryArmUpdates2[6] = {
    CarryArm_Mode0,
    CarryArm_Mode1,
    CarryArm_Mode2,
    CarryArm_Mode3,
    CarryArm_Mode4,
    CarryArm_Mode5,
};

void CarryArm_Death0(CarryArm* p);
void CarryArm_Death1(CarryArm* p);

static const CarryArmFunc sCarryArmDeads[2] = {
    CarryArm_Death0,
    CarryArm_Death1,
};

static const HitboxDef sCarryArmHitboxDefs[] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
     },
};

static const u8 sCarryArmInitModes[2] = {0, 3};

static const MotionID sCarryArmMotions[4] = {
    MOTION(OM034_CARRYARM, 2),
    MOTION(OM034_CARRYARM, 3),
    MOTION(OM034_CARRYARM, 4),
    MOTION(OM034_CARRYARM, 5),
};

// 荷物を狙うキャリーアームを作る, 荷物がほかのキャリーアームに狙われていれば狙わない
CarryArm* CreateCarryArm(FefnirMinigameState* state, Entity* cargo, s32 x, s32 y, u8 n) {
  CarryArm* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CARRY_ARM);
    p->work[0] = 0;
    p->work[1] = n;
    p->pos.x = x;
    p->pos.y = y;
    if (cargo->link != NULL) {
      p->link = NULL;
      p->noTarget = TRUE;
    } else {
      p->link = cargo;
      p->noTarget = FALSE;
      cargo->link = (Entity*)p;
    }
    p->state = state;
  }
  return p;
}

// ファーブニルのミニゲームで守る荷物を作る
CarryArm* CreateCarryArmCargo(FefnirMinigameState* state, s32 x, s32 y) {
  CarryArm* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CARRY_ARM);
    p->work[0] = 1;
    p->pos.x = x;
    p->pos.y = y;
    p->state = state;
  }
  return p;
}

static void CarryArm_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// 倒されていれば種類ごとの Die へ移って TRUE を返す
bool8 CarryArm_CheckDeath(CarryArm* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = p->work[0];
    CarryArm_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 種類 (work[0]) ごとに当たり判定を付け, 荷物なら床に置いて最初の更新をする
void CarryArm_Init(CarryArm* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sCarryArmInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] == 1) {
    INIT_BODY(p, &sCarryArmHitboxDefs[1], 2, NULL);
    p->owner = NULL;
    p->link = NULL;
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  } else {
    INIT_BODY(p, &sCarryArmHitboxDefs[0], 2, CarryArm_OnHit);
  }
  CarryArm_Update(p);
}

// 倒されていなければ今のモードの処理をする
void CarryArm_Update(CarryArm* p) {
  bool8 isDead = CarryArm_CheckDeath(p);
  if (!isDead) {
    (sCarryArmUpdates1[p->mode[1]])(p);
    (sCarryArmUpdates2[p->mode[1]])(p);
  }
}

// 種類ごとの倒されたときの処理をする
void CarryArm_Die(CarryArm* p) { (sCarryArmDeads[p->mode[1]])(p); }

void nop_080716a8(CarryArm* p) {}

// 画面の端から弧を描いて入ってきて, 16 フレームで漂うモードへ
void CarryArm_Mode0(CarryArm* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 23;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(48);
      VELOCITY(p)->x -= p->work[1] * PIXEL(96);
      VELOCITY(p)->x /= 16;
      UNK_COORD(p)->y = -32;
      VELOCITY(p)->y = PIXEL(1);
      VELOCITY(p)->y -= UNK_COORD(p)->y * 8;
      SET_FACING(p, VELOCITY(p)->x > 0);
      p->work[2] = 16;
      GotoSpriteAnimation(p, MOTION(OM034_CARRYARM, 1), 6, 3);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += UNK_COORD(p)->y;
      p->pos.y += VELOCITY(p)->y;
      if (--p->work[2] == 0) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 8 の字を描いて漂い, 時間が来たら荷物へ向かうか, 狙う荷物がなければ飛び去る
static void CarryArm_Mode1(CarryArm* p) {
  Entity* cargo = p->link;
  if (cargo != NULL && cargo->mode[0] > ENTITY_UPDATE) {
    cargo = NULL;
    p->link = NULL;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      p->work[3] = (RANDOM(gRng) & 3) * 64 + 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x = COS(p->work[2] << 1) * 4;
      if (p->work[1] == 1) VELOCITY(p)->x = -VELOCITY(p)->x;
      VELOCITY(p)->y = SIN(p->work[2] << 1) >> 1;
      SET_FACING(p, VELOCITY(p)->x > 0);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (++p->work[2] >= p->work[3]) {
        if (p->noTarget || cargo == NULL) {
          p->mode[1] = 5, p->mode[2] = 0;
        } else {
          p->mode[1] = 2, p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 40 フレームで荷物の少し上へ放物線を描いて飛び, つかむモードへ, 荷物がなくなったら飛び去る
void CarryArm_Mode2(CarryArm* p) {
  Entity* cargo = p->link;
  if (cargo != NULL && cargo->mode[0] > ENTITY_UPDATE) {
    cargo = NULL;
    p->link = NULL;
    p->mode[1] = 5, p->mode[2] = 0;
    CarryArm_Mode5(p);
  }
  switch (p->mode[2]) {
    case 0: {
      s32 y;
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = cargo->pos.x - p->pos.x;
      VELOCITY(p)->x /= 40;
      UNK_COORD(p)->y = -32;
      y = cargo->pos.y - PIXEL(34);
      VELOCITY(p)->y = y - p->pos.y;
      VELOCITY(p)->y = VELOCITY(p)->y / 40 + PIXEL(2.5);
      SET_FACING(p, VELOCITY(p)->x > 0);
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += UNK_COORD(p)->y;
      p->pos.y += VELOCITY(p)->y;
      if (--p->work[2] == 0) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 荷物, つかまれていなければ落ちて床に止まり, 空中にある間は 4 フレームごとにスコアを 4 足す
void CarryArm_Mode3(CarryArm* p) {
  Entity* carrier;
  FefnirMinigameState* state;
  if ((p->link)->mode[0] > ENTITY_UPDATE) p->link = NULL;
  carrier = p->owner;
  if (carrier->mode[0] > ENTITY_UPDATE) {
    p->owner = NULL;
    carrier = NULL;
  }
  state = p->state;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      p->work[3] = 0;
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM035_CONTAINER, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (carrier == NULL) {
        s32 dy;
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
        dy = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (dy < 0) {
          if (!p->work[2]) {
            PlaySound(SE_UNK_91);
            p->work[2] = TRUE;
          }
          VELOCITY(p)->y = 0;
          p->pos.y += dy;
        } else {
          p->work[2] = FALSE;
          if (!state->cargoLost) {
            if (p->work[3] % 4 == 0) state->score += 4;
            p->work[3]++;
          }
        }
      } else {
        p->work[2] = FALSE;
        p->work[3] = 4;
        VELOCITY(p)->y = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 荷物が近ければつかんで上へ運び去り, 画面の上に出たら荷物ごと消える
void CarryArm_Mode4(CarryArm* p) {
  Entity* cargo = p->link;
  if (cargo != NULL && cargo->mode[0] > ENTITY_UPDATE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_RESULT);
      if (cargo != NULL) {
        if (cargo->owner == NULL && cargo->pos.y - p->pos.y < PIXEL(40)) {
          cargo->owner = (Entity*)p;
          SetSpriteAnimation(p, MOTION(OM034_CARRYARM, 0));
        } else {
          cargo = NULL;
          p->link = NULL;
        }
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y -= PIXEL(1.25);
      if (p->pos.x < PIXEL(9856)) p->pos.x = PIXEL(9856);
      if (p->pos.x > PIXEL(10064)) p->pos.x = PIXEL(10064);
      UpdateSpriteAnimation(p);
      if (cargo != NULL) {
        cargo->pos.x = p->pos.x;
        cargo->pos.y = p->pos.y + PIXEL(34);
      }
      if (p->pos.y < PIXEL(416)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
        if (cargo != NULL) {
          cargo->flags &= ~DISPLAY;
          cargo->flags &= ~FLIPABLE;
          EXIT_BODY(cargo);
          SET_ENEMY_ROUTINE(cargo, ENTITY_DISAPPEAR);
        }
      }
      break;
    }
  }
}

// 上へ飛び去り, 画面の上に出たら消える
void CarryArm_Mode5(CarryArm* p) {
  VELOCITY(p)->y -= 16;
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (p->pos.y < PIXEL(416)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
  UpdateSpriteAnimation(p);
}

// キャリーアームが倒されたとき, 煙と破片を出し, 荷物が無事ならスコアを 5 足して消える
void CarryArm_Death0(CarryArm* p) {
  Coords32 c;
  EXIT_BODY(p);
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sCarryArmMotions, 4);
  if (!p->state->cargoLost) p->state->score += 5;
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// そのまま消える
void CarryArm_Death1(CarryArm* p) { SET_ENEMY_ROUTINE(p, ENTITY_EXIT); }
