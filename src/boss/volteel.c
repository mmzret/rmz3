#include "boss.h"
#include "element.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

typedef struct Volteel {
  HITBOX_ENTITY_HDR;    // 0x00
  u8 unk_b4;            // 0xB4
  s8 prevModes[2];      // 0xB5
  u8 unk_b7;            // 0xB7
  Coords32 initCoords;  // 0xB8
  Entity* elfx;         // 0xC0
  s32 swimDist;         // 0xC4, 穴から穴まで泳ぐ残りの距離
  u8 sparkChaserCount;  // 0xC8, スパークチェイサーを続けて出した回数
  u8 maxHp;             // 0xC9
  u8 hole;              // 0xCA, 出入りする穴 (0: 天井, 1: 右の壁, 2: 床, 3: 左の壁)
  u8 unk_cb;            // 0xCB
  s32 swimSpeed;        // 0xCC
  u8 savedModes[3];     // 0xD0, 凍らされる前の mode[1..3]
  u8 unk_d3;            // 0xD3
  s32 ceilingY;         // 0xD4, 部屋の中央の天井
  s32 floorY;           // 0xD8, 部屋の中央の床
  s32 leftWallX;        // 0xDC
  s32 rightWallX;       // 0xE0
} Volteel;
static_assert(sizeof(Volteel) == sizeof(Boss));

typedef bool32 (*VolteelBoolFunc)(Volteel*);
typedef void (*VolteelFunc)(Volteel*);

static const HitboxDef sVolteelHitboxDefs[24];
static const Coords32 sVolteelElementCoords[7];

// Volteel_IsInHole ごとの技の候補, 先頭は候補の数
static u8 sVolteelModes[2][1 + 16] = {
    {0x0D, 0x04, 0x05, 0x07, 0x05, 0x04, 0x05, 0x07, 0x05, 0x05, 0x07, 0x08, 0x04, 0x08, 0x03, 0x03, 0x03},
    {0x10, 0x05, 0x06, 0x05, 0x06, 0x09, 0x06, 0x09, 0x05, 0x09, 0x06, 0x06, 0x09, 0x06, 0x05, 0x06, 0x06},
};

// A ランク以上のときの sVolteelModes
static u8 sVolteelEXModes[2][1 + 16] = {
    {0x10, 0x04, 0x05, 0x07, 0x04, 0x05, 0x08, 0x05, 0x05, 0x07, 0x0A, 0x07, 0x08, 0x04, 0x0A, 0x05, 0x0A},
    {0x10, 0x09, 0x05, 0x09, 0x06, 0x09, 0x06, 0x06, 0x09, 0x06, 0x05, 0x06, 0x06, 0x05, 0x06, 0x05, 0x06},
};

// 使われていない
static u16 sVolteel_080fee78[4] = {0x0004, 0x0005, 0x0006, 0x0007};

// 080fee80, 使われていない
static u16 sVolteel_080fee80[3] = {0x0008, 0x0009, 0x000A};

// 080fee86, 穴の外にいるときに Volteel_NextMode が順に回す技
static u16 sVolteelAttackModes[5] = {0x0004, 0x0005, 0x0007, 0x0008, 0x000A};

// 080fee90, 穴の中にいるとき (mode[1] == 5) に Volteel_NextMode が順に回す技
static u16 sVolteelHoleAttackModes[4] = {0x0005, 0x0006, 0x0009, 0x0000};

Projectile* CreateVolteelTailLaser(Entity* e, Coords32* c, Coords32* d, u8 angle);
Entity* CreateBossSlashedHalf(Entity*, Coords32*, MotionID, u8);
VFX* CreateVolteelSparkChaser(Entity* e, Coords32* c, u8 wall);

static bool8 Volteel_ApplyElementHit(Volteel* p);

static void Volteel_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

static void Volteel_Init(Volteel* p);
static void Volteel_Update(Volteel* p);
static void Volteel_Die(Volteel* p);

const BossRoutine gVolteelRoutine = {
    [ENTITY_INIT] = (void*)Volteel_Init,
    [ENTITY_UPDATE] = (void*)Volteel_Update,
    [ENTITY_DIE] = (void*)Volteel_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static Volteel* Unused_CreateVolteel(Coords32* c, u8 n) {
  Volteel* p = AllocEntityLast(gBossHeaderPtr);
  if (p != NULL) {
    INIT_BOSS_ROUTINE(p, BOSS_VOLTEEL);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

// 残差 (156 対 156 命令, 並びは一致): 天井と左右の壁から中央を出すところの r4 / r5 の入れ替えだけ, 原典は天井の y と中央の x を同じ r5, 左の壁を r4 に置く (こちらは天井と中央が r4, 左が r5)
//   prevModes は一致済みの Blazin_Init と同じく prevModes[0] = -1; prevModes[1] = prevModes[0]; と書くと 0xFF の使い回しが一致した
//   Blazin_Init は天井の y を関数の変数で受け, 幅 w を w -= left で作り直す形 (列の位置を 4 つ出す) で, 中央 1 つの Volteel とは計算が違う
// 試済: 天井の y や中央の x を関数の y や 1 つの変数で使い回す (p が r7 から r6 に移って 38 か所以上ずれる), 関数の頭で Blazin と同じ並び (y, left, right, top) に宣言する, 中央を別の変数 x にする (7 か所のまま), right -= left で幅にする, ブロック内の宣言の位置
// 試済: 天井の y を関数の頭の y に使い回す (y が長く生きて 157 命令), 局所変数の宣言順 2 通り, 原典の並びでは天井の y と真ん中の x が同じ r5 に乗る
// 未: 天井の判定を ceilingY に先に書いて読み直す形 (原典ではフィールドへの書き込みは最後にまとまっている), Tier C の残り
NON_MATCH static void Volteel_Init(Volteel* p) {
#ifdef NONMATCHING_C
  s32 y;
  EnableSpriteAnimation_Normal(p);
  p->angle = 0;
  (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
  SetSpriteTableChara(p);
  p->flags &= ~DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  ResetBossBody((void*)p, &sVolteelHitboxDefs[0], 64);
  p->maxHp = 64;
  HitboxBody_SetOnHit(Volteel_OnHit, &p->body);
  p->unk_b4 = 0;
  p->prevModes[0] = -1;
  p->prevModes[1] = p->prevModes[0];
  p->elfx = NULL;
  p->unk_b7 = 0;
  y = p->pos.y - PIXEL(64);
  p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, y);
  (p->initCoords).x = p->pos.x, (p->initCoords).y = p->pos.y;

  {
    s32 top, right, left, x;
    top = Collision_FindCeilingY(p->pos.x, p->pos.y);
    right = Collision_FindRightWallX(p->pos.x, top);
    left = Collision_FindLeftWallX(p->pos.x, top);
    x = left + ((right - left) >> 1);
    p->ceilingY = Collision_FindCeilingY(x, p->pos.y);
    p->floorY = Collision_FindFloorYTilesOnly(x, p->pos.y);
    p->leftWallX = left;
    p->rightWallX = right;
  }
  p->hole = 0;
  if (p->work[0] == 0) {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[1] = 0;
  Volteel_Update(p);
#else
  INCFUNC("asm/func/Volteel_Init.inc");
#endif
}

bool32 nop_080438a4(Volteel* p);
bool32 FUN_080438f0(Volteel* p);
bool32 FUN_08043988(Volteel* p);
bool32 nop_080439d0(Volteel* p);
bool32 nop_08043db0(Volteel* p);
bool32 FUN_080440c0(Volteel* p);
bool32 FUN_080449f0(Volteel* p);
bool32 FUN_08044cb4(Volteel* p);
bool32 FUN_08044f00(Volteel* p);
bool32 FUN_080450bc(Volteel* p);
bool32 FUN_08045464(Volteel* p);
bool32 FUN_08045570(Volteel* p);
bool32 FUN_08045610(Volteel* p);

void Volteel_Mode0(Volteel* p);
static void Volteel_PreBattle(Volteel* p);
void Volteel_Mode2(Volteel* p);
static void Volteel_Neutral(Volteel* p);
void Volteel_JumpToZero(Volteel* p);
static void Volteel_SwimBetweenHoles(Volteel* p);
static void Volteel_LeapFromWall(Volteel* p);
static void Volteel_ElectricCage(Volteel* p);
static void Volteel_WireShot(Volteel* p);
static void Volteel_SparkChaser(Volteel* p);
static void Volteel_VLaser(Volteel* p);
static void Volteel_Stun(Volteel* p);
static void Volteel_KnockBackDamage(Volteel* p);

static void Volteel_Update(Volteel* p) {
  static const VolteelBoolFunc sVolteelUpdates1[] = {
      nop_080438a4,
      FUN_080438f0,
      FUN_08043988,
      nop_080439d0,
      nop_08043db0,
      FUN_080440c0,
      FUN_080449f0,
      FUN_08044cb4,
      FUN_08044f00,
      FUN_080450bc,
      FUN_08045464,
      FUN_08045570,
      FUN_08045610,
  };
  static const VolteelFunc sVolteelUpdates2[] = {
      Volteel_Mode0,
      Volteel_PreBattle,
      Volteel_Mode2,
      Volteel_Neutral,
      Volteel_JumpToZero,
      Volteel_SwimBetweenHoles,
      Volteel_LeapFromWall,
      Volteel_ElectricCage,
      Volteel_WireShot,
      Volteel_SparkChaser,
      Volteel_VLaser,
      Volteel_Stun,
      Volteel_KnockBackDamage,
  };
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    PlaySound(SE_VOLTEEL_DEATH);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[3] = 1;
    } else {
      p->mode[3] = 0;
    }
    Volteel_Die(p);
    return;
  }

  (sVolteelUpdates1[p->mode[1]])(p);
  Volteel_ApplyElementHit(p);
  (sVolteelUpdates2[p->mode[1]])(p);
}

static void Volteel_Death0(Volteel* p);
static void Volteel_Death1(Volteel* p);

static void Volteel_Die(Volteel* p) {
  static const VolteelFunc sVolteelSeq[2] = {
      Volteel_Death0,
      Volteel_Death1,
  };
  (sVolteelSeq[p->mode[1]])(p);
}

static void Volteel_Death0(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      SET_SPRITE_YFLIP(p->spr, FALSE);
      p->flags &= ~Y_FLIP;
      if (isSoundPlaying(SE_VOLTEEL_EX)) StopSound(SE_VOLTEEL_EX);
      if ((gWorld.map.id & 0x7F) == ST_SUNKEN_LIBRARY) {
        gWorld.state[0] = 0;
      } else {
        gWorld.state[2] = 0;
      }
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] != 0) && (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 2: {
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

// 倒されたときの演出, 斬られていれば体が上下に分かれ, イベントの合図を待って爆発して消える
static void Volteel_Death1(Volteel* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      (p->spr).oam.priority = 2;
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 4));
      p->flags |= DISPLAY;
      if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD) && p->mode[3] == 1) {
        p->mode[2] = 1;
      } else {
        p->mode[2] = 10;
      }
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      FALLTHROUGH;
    }
    case 1:
    case 10: {
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      break;
    }
    case 2: {
      VELOCITY(p)->y = 0;
      // FAKEMATCH(plus-minus-n)
      c.x = p->pos.x;
      c.y = p->pos.y;
      if (!(p->flags & X_FLIP)) {
        c.x -= PIXEL(0);
        c.y -= PIXEL(37);
      } else {
        c.x += PIXEL(0);
        c.y -= PIXEL(37);
      }
      if (p->work[1] == 0xFF) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else if (p->work[1] == 0xFE) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      } else if (pZero2->pos.x > p->pos.x) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      }
      PlaySound(SE_LIGHT);
      p->mode[2]++;
      break;
    }
    case 3: {
      CreateBossSlashedHalf((Entity*)p, &p->pos, MOTION(CM165_VOLTEEL, 5), (p->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 6));
      UpdateSpriteAnimation(p);
      p->work[2] = 68;
      p->mode[2]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
        if (p->work[2] != 0) break;
      }
      FALLTHROUGH;
    }
    case 11: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2] = 20;
      }
      break;
    }
    case 20: {
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2]++;
      }
      break;
    }
    case 22: {
      if (!(p->flags & X_FLIP)) {
        p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&sVolteelElementCoords[1]);
      } else {
        p->elfx = CreateBossExplosion((Entity*)p, (Coords32*)&sVolteelElementCoords[2]);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      if ((p->elfx)->mode[0] >= 2) {
        p->mode[2]++;
      }
      break;
    }
    case 24: {
      p->work[2] = 60;
      gStageRun.vm.active |= VM_FLAG1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 25: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->flags &= ~DISPLAY;
      }
      break;
    }
  }
}

bool32 nop_080438a4(Volteel* p) { return TRUE; }

void Volteel_Mode0(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_080438f0(Volteel* p) { return TRUE; }

// 名乗りを上げてから戦闘に入る
static void Volteel_PreBattle(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      PlaySound(SE_VOLTEEL_PREBATTLE);
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 14));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 16));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_08043988(Volteel* p) { return TRUE; }

void Volteel_Mode2(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) p->mode[1] = 3, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 nop_080439d0(Volteel* p) { return TRUE; }

static u16 Volteel_NextMode(Volteel* p, u32 mode, u32 ex);
static void Volteel_TurnToZero(Volteel*);
bool32 Volteel_IsInHole(Volteel* p);

// 床に降りて Zero を向いて待ち, 穴の中か外かとランクに応じて次の技を選ぶ, HP が半分より多い間は泳ぎに戻る
static void Volteel_Neutral(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      (p->spr).oam.priority = 2;
      p->angle = 0;
      if ((p->pos.y == Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y)) || (p->pos.y == Collision_FindFloorYTilesOnly(p->pos.x - PIXEL(18), p->pos.y)) || (p->pos.y == Collision_FindFloorYTilesOnly(p->pos.x + PIXEL(18), p->pos.y))) {
        SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 0));
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
      } else {
        GotoSpriteAnimation(p, MOTION(CM165_VOLTEEL, 1), 1, 0);
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[3]);
      }
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      UNK_COORD(p)->x = UNK_COORD(p)->y = 0;
      if (p->mode[3] == 0xFF) {
        p->mode[3] = 0;
        p->work[3] = 1;
        if (pZero2->pos.x > p->pos.x) {
          SET_FACING_2(p, TRUE);
        } else {
          SET_FACING_2(p, FALSE);
        }
      } else {
        p->work[3] = 30;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((p->spriteID << 8) | p->motion.id) == MOTION(CM165_VOLTEEL, 1)) {
        s32 fy = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
        UNK_COORD(p)->y += PIXEL(1) / 16;
        if (UNK_COORD(p)->y > PIXEL(3.5)) UNK_COORD(p)->y = PIXEL(3.5);
        p->pos.y += UNK_COORD(p)->y;
        if (p->pos.y > fy) {
          SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 0));
          Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
          p->mode[2]++;
        }
      } else {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      s32 floor, min, fy;
      floor = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
      min = 0x7FFFFFFF;
      fy = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
      if ((fy < min) && (fy > (p->initCoords).y - PIXEL(80))) {
        min = fy;
        floor = fy;
      }
      fy = Collision_FindFloorYTilesOnly(p->pos.x - PIXEL(18), p->pos.y);
      if ((fy < min) && (fy > (p->initCoords).y - PIXEL(80))) {
        min = fy;
        floor = fy;
      }
      fy = Collision_FindFloorYTilesOnly(p->pos.x + PIXEL(18), p->pos.y);
      if ((fy < min) && (fy > (p->initCoords).y - PIXEL(80))) {
        floor = fy;
      }
      Volteel_TurnToZero(p);
      UpdateSpriteAnimation(p);
      UNK_COORD(p)->y += PIXEL(1) / 16;
      if (UNK_COORD(p)->y > PIXEL(3.5)) UNK_COORD(p)->y = PIXEL(3.5);
      p->pos.y += UNK_COORD(p)->y;
      if (p->pos.y > floor) p->pos.y = floor;
      if (p->pos.y != floor) break;
      if ((p->work[3] != 0) && (--p->work[3] == 0)) {
        u32 mode, idx;
        s32 hole;
        if (p->prevModes[0] == p->prevModes[1]) {
          if ((gScore.total)->rank > RANK_B) {
            hole = Volteel_IsInHole(p);
            idx = RANDOM(gRng) % sVolteelEXModes[hole][0];
            mode = sVolteelEXModes[hole][1 + idx];
            if (mode == p->prevModes[0]) mode = Volteel_NextMode(p, mode, TRUE);
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            hole = Volteel_IsInHole(p);
            idx = RANDOM(gRng) % sVolteelModes[hole][0];
            mode = sVolteelModes[hole][1 + idx];
            if (mode == p->prevModes[0]) mode = Volteel_NextMode(p, mode, FALSE);
            p->mode[1] = mode, p->mode[2] = 0;
          }
        } else {
          if ((gScore.total)->rank > RANK_B) {
            hole = Volteel_IsInHole(p);
            idx = RANDOM(gRng) % sVolteelEXModes[hole][0];
            mode = sVolteelEXModes[hole][1 + idx];
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            hole = Volteel_IsInHole(p);
            idx = RANDOM(gRng) % sVolteelModes[hole][0];
            mode = sVolteelModes[hole][1 + idx];
            p->mode[1] = mode, p->mode[2] = 0;
          }
        }
        if ((p->maxHp >> 1) < (p->body).hp) {
          mode = 5;
          p->mode[1] = 5, p->mode[2] = 0;
        }
        p->prevModes[1] = p->prevModes[0];
        p->prevModes[0] = mode;
      }
      break;
    }
  }
}

bool32 nop_08043db0(Volteel* p) { return TRUE; }

static void Volteel_TurnToZero(Volteel*);

void Volteel_JumpToZero(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 cx, x, fy, y;
      y = 0x7FFFFFFF;
      x = pZero2->pos.x - PIXEL(18);
      fy = Collision_FindFloorYTilesOnly(x, p->pos.y - PIXEL(80));
      if ((fy < y) && (fy > (p->initCoords).y - PIXEL(80))) y = fy;
      cx = pZero2->pos.x + PIXEL(18);
      fy = Collision_FindFloorYTilesOnly(cx, p->pos.y - PIXEL(80));
      if ((fy < y) && (fy > (p->initCoords).y - PIXEL(80))) {
        y = fy;
        x = cx;
      }
      cx = pZero2->pos.x;
      fy = Collision_FindFloorYTilesOnly(cx, p->pos.y - PIXEL(80));
      if ((fy < y) && (fy > (p->initCoords).y - PIXEL(80))) {
        y = fy;
        x = cx;
      }
      p->work[2] = 80;
      VELOCITY(p)->x = (x - p->pos.x) / p->work[2];
      // 着地点との高さの差を引いた 200px ぶん跳び上がる
      fy = PIXEL(200);
      fy -= y - p->pos.y;
      VELOCITY(p)->y = -(fy / p->work[2]);
      p->work[2]--;
      p->work[3] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Volteel_TurnToZero(p);
      if ((p->work[3] == 0) || (--p->work[3] == 0)) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 1));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[3]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      bool32 landed = FALSE;
      s32 n;
      VELOCITY(p)->y += PIXEL(1) / 16;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUpTilesOnly(p->pos.x + PIXEL(18), p->pos.y);
      if ((n != 0) && (abs(n) < PIXEL(8))) {
        p->pos.y += n;
        landed = TRUE;
      }
      n = Collision_PushOutUpTilesOnly(p->pos.x - PIXEL(18), p->pos.y);
      if ((n != 0) && (abs(n) < PIXEL(8))) {
        p->pos.y += n;
        landed = TRUE;
      }
      n = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y);
      if ((n != 0) && (abs(n) < PIXEL(8))) {
        p->pos.y += n;
        landed = TRUE;
      }
      n = Collision_PushOutLeftTilesOnly(p->pos.x + PIXEL(18), p->pos.y);
      if (n != 0) p->pos.x += n;
      Collision_PushOutRightTilesOnly(p->pos.x - PIXEL(18), p->pos.y);
      if (n != 0) p->pos.x += n;
      if ((((p->spriteID << 8) | p->motion.id) != MOTION(CM165_VOLTEEL, 2)) && (VELOCITY(p)->y > 0)) {
        SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 2));
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[2]++;
      } else if (landed == TRUE) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      s32 y, fy;
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 3));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
      y = 0x7FFFFFFF;
      fy = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y - PIXEL(16));
      if ((fy < y) && (fy > (p->initCoords).y - PIXEL(80))) {
        y = fy;
        p->pos.y = y;
      }
      fy = Collision_FindFloorYTilesOnly(p->pos.x - PIXEL(18), p->pos.y - PIXEL(16));
      if ((fy < y) && (fy > (p->initCoords).y - PIXEL(80))) {
        y = fy;
        p->pos.y = y;
      }
      fy = Collision_FindFloorYTilesOnly(p->pos.x + PIXEL(18), p->pos.y - PIXEL(16));
      if ((fy < y) && (fy > (p->initCoords).y - PIXEL(80))) {
        p->pos.y = fy;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_080440c0(Volteel* p) { return TRUE; }

// 壁の穴に潜って別の穴まで泳ぎ, 穴の中で次の技を選ぶ
static void Volteel_SwimBetweenHoles(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dl;
      dl = p->pos.x - p->leftWallX;
      if (dl <= 0) dl = p->leftWallX - p->pos.x;
      if (dl > (((p->pos.x - p->rightWallX) > 0) ? (p->pos.x - p->rightWallX) : (p->rightWallX - p->pos.x))) {
        if (p->flags & X_FLIP) {
          SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 7));
          UpdateSpriteAnimation(p);
          p->mode[2]++;
        } else {
          p->mode[2] += 2;
        }
        UNK_COORD(p)->x = p->leftWallX;
        p->hole = 3;
      } else {
        if (!(p->flags & X_FLIP)) {
          SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 7));
          UpdateSpriteAnimation(p);
          p->mode[2]++;
        } else {
          p->mode[2] += 2;
        }
        UNK_COORD(p)->x = p->rightWallX;
        p->hole = 1;
      }
      UNK_COORD(p)->y = p->floorY - ((p->floorY - p->ceilingY) >> 1) + PIXEL(18);
      VELOCITY(p)->y = -PIXEL(1.8125);
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
      break;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((((p->spriteID << 8) | p->motion.id) == MOTION(CM165_VOLTEEL, 7)) && IsSpriteAnimEnd(p)) {
        SET_FACING_2(p, !(p->flags & X_FLIP));
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += PIXEL(1) / 16;
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      s32 dist;
      VELOCITY(p)->x = UNK_COORD(p)->x - p->pos.x;
      VELOCITY(p)->y = UNK_COORD(p)->y - p->pos.y;
      dist = Sqrt((VELOCITY(p)->x >> 2) * (VELOCITY(p)->x >> 2) + (VELOCITY(p)->y >> 2) * (VELOCITY(p)->y >> 2)) << 2;
      if (dist != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / dist;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / dist;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(3));
      VELOCITY(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, PIXEL(3));
      p->swimDist = dist;
      p->swimSpeed = PIXEL(3);
      p->work[2] = 20;
      (p->spr).oam.priority = 3;
      PlaySound(SE_VOLTEEL_SWIMMING);
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 17));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if ((p->work[3] == 0) && (p->motion.cmdIdx == 2)) {
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
        p->work[3] = 1;
      }
      if ((p->work[3] == 1) && (p->motion.cmdIdx == 3)) {
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[0]);
        p->work[3] = 2;
      }
      if (p->motion.cmdIdx > 0) {
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 18));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      p->work[3]++;
      if (p->work[3] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->swimDist -= p->swimSpeed;
      if (p->swimDist <= 0) {
        p->swimDist = 0;
        if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      }
      break;
    }
    case 8: {
      p->work[3] = 30;
      p->angle = 0;
      SET_FACING_2(p, FALSE);
      p->pos.x = UNK_COORD(p)->x, p->pos.y = UNK_COORD(p)->y;
      p->flags &= ~DISPLAY;
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      bool32 again = FALSE;
      UpdateSpriteAnimation(p);
      if ((p->work[3] != 0) && (--p->work[3] == 0)) {
        u16 mode;
        u32 idx;
        s32 hole;
        if (p->prevModes[0] == 9) {
          p->sparkChaserCount++;
          if (p->sparkChaserCount < 4) {
            again = TRUE;
          } else {
            p->sparkChaserCount = 0;
          }
        } else {
          p->sparkChaserCount = 0;
        }
        if (again == TRUE) {
          mode = 9;
          p->mode[1] = 9, p->mode[2] = 0;
        } else if (p->prevModes[0] == p->prevModes[1]) {
          if ((gScore.total)->rank > RANK_B) {
            hole = Volteel_IsInHole(p);
            idx = RANDOM(gRng) % sVolteelModes[hole][0];
            mode = sVolteelModes[hole][1 + idx];
            if (mode == p->prevModes[0]) mode = Volteel_NextMode(p, mode, TRUE);
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            hole = Volteel_IsInHole(p);
            idx = RANDOM(gRng) % sVolteelEXModes[hole][0];
            mode = sVolteelEXModes[hole][1 + idx];
            if (mode == p->prevModes[0]) mode = Volteel_NextMode(p, mode, FALSE);
            p->mode[1] = mode, p->mode[2] = 0;
          }
        } else {
          if ((gScore.total)->rank > RANK_B) {
            hole = Volteel_IsInHole(p);
            idx = RANDOM(gRng) % sVolteelModes[hole][0];
            mode = sVolteelModes[hole][1 + idx];
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            hole = Volteel_IsInHole(p);
            idx = RANDOM(gRng) % sVolteelEXModes[hole][0];
            mode = sVolteelEXModes[hole][1 + idx];
            p->mode[1] = mode, p->mode[2] = 0;
          }
        }
        if ((p->maxHp >> 1) < (p->body).hp) {
          if (mode == 5 || mode == 6) {
            if ((p->prevModes[0] == p->prevModes[1]) && (p->prevModes[0] == 5)) {
              mode = 9;
              p->mode[1] = 9, p->mode[2] = 0;
              p->prevModes[1] = p->prevModes[0];
              p->prevModes[0] = mode;
            } else {
              mode = 5;
              p->mode[1] = 5, p->mode[2] = 0;
              p->prevModes[1] = p->prevModes[0];
              p->prevModes[0] = mode;
            }
          } else {
            p->prevModes[1] = p->prevModes[0];
            p->prevModes[0] = mode;
          }
        } else {
          p->prevModes[1] = p->prevModes[0];
          p->prevModes[0] = mode;
        }
        if (mode != 9) p->sparkChaserCount = 0;
        if (p->prevModes[0] == 5) p->mode[1] = 5, p->mode[2] = 10, p->mode[3] = 0;
      }
      break;
    }
    case 10: {
      s32 dist;
      u32 n;
      EnableSpriteAnimation_Affine(p);
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      SetSpriteTableChara(p);
      (p->spr).oam.priority = 3;
      n = RANDOM(gRng) % 4;
      if (n == 0) {
        p->pos.x = p->leftWallX + ((p->rightWallX - p->leftWallX) >> 1) + PIXEL(18);
        p->pos.y = p->ceilingY;
        UNK_COORD(p)->x = p->leftWallX + ((p->rightWallX - p->leftWallX) >> 1) + PIXEL(18);
        UNK_COORD(p)->y = p->floorY;
        p->hole = 2;
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[0]);
        p->angle = 192;
        SET_FACING_2(p, FALSE);
      } else if (n == 1) {
        p->pos.x = p->rightWallX;
        p->pos.y = p->floorY - ((p->floorY - p->ceilingY) >> 1) + PIXEL(18);
        UNK_COORD(p)->x = p->leftWallX;
        UNK_COORD(p)->y = p->floorY - ((p->floorY - p->ceilingY) >> 1) + PIXEL(18);
        p->hole = 3;
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[0]);
        p->angle = 0;
        SET_FACING_2(p, FALSE);
      } else if (n == 2) {
        p->pos.x = p->leftWallX + ((p->rightWallX - p->leftWallX) >> 1) + PIXEL(18);
        p->pos.y = p->floorY;
        UNK_COORD(p)->x = p->leftWallX + ((p->rightWallX - p->leftWallX) >> 1) + PIXEL(18);
        UNK_COORD(p)->y = p->ceilingY;
        p->hole = 0;
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[0]);
        p->angle = 64;
        SET_FACING_2(p, TRUE);
      } else {
        p->pos.x = p->leftWallX;
        p->pos.y = p->floorY - ((p->floorY - p->ceilingY) >> 1) + PIXEL(18);
        UNK_COORD(p)->x = p->rightWallX;
        UNK_COORD(p)->y = p->floorY - ((p->floorY - p->ceilingY) >> 1) + PIXEL(18);
        p->hole = 1;
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[0]);
        p->angle = 0;
        SET_FACING_2(p, TRUE);
      }
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 18));
      VELOCITY(p)->x = UNK_COORD(p)->x - p->pos.x;
      VELOCITY(p)->y = UNK_COORD(p)->y - p->pos.y;
      dist = Sqrt((VELOCITY(p)->x >> 2) * (VELOCITY(p)->x >> 2) + (VELOCITY(p)->y >> 2) * (VELOCITY(p)->y >> 2)) << 2;
      if (dist != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / dist;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / dist;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(3));
      VELOCITY(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, PIXEL(3));
      p->flags |= DISPLAY;
      p->swimDist = dist;
      p->swimSpeed = PIXEL(3);
      p->work[2] = 20;
      p->work[3] = 0;
      PlaySound(SE_VOLTEEL_SWIMMING);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      p->work[3]++;
      if (p->work[3] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->swimDist -= p->swimSpeed;
      if (p->swimDist <= 0) {
        p->swimDist = 0;
        if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      }
      break;
    }
    case 12: {
      p->work[3] = 30;
      p->angle = 0;
      SET_FACING_2(p, FALSE);
      p->pos.x = UNK_COORD(p)->x, p->pos.y = UNK_COORD(p)->y;
      p->flags &= ~DISPLAY;
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[0]);
      p->mode[2] = 9;
      EnableSpriteAnimation_Normal(p);
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      SetSpriteTableChara(p);
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 18));
      (p->spr).oam.priority = 3;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 FUN_080449f0(Volteel* p) { return TRUE; }

// ゼロに近い側の壁から現れ, 反対側の壁寄りの床へ跳ぶ
static void Volteel_LeapFromWall(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 zx, dl, x, y, fy;
      p->flags |= DISPLAY;
      dl = pZero2->pos.x - p->leftWallX;
      zx = pZero2->pos.x;
      if (dl <= 0) dl = p->leftWallX - zx;
      if (dl > (((zx - p->rightWallX) > 0) ? (zx - p->rightWallX) : (p->rightWallX - zx))) {
        p->pos.x = p->rightWallX;
        UNK_COORD(p)->x = p->leftWallX + PIXEL(64);
        p->hole = 1;
        SET_FACING_2(p, FALSE);
      } else {
        p->pos.x = p->leftWallX;
        UNK_COORD(p)->x = p->rightWallX - PIXEL(64);
        p->hole = 3;
        SET_FACING_2(p, TRUE);
      }
      y = p->floorY - ((p->floorY - p->ceilingY) >> 1);
      p->pos.y = y + PIXEL(36);
      UNK_COORD(p)->y = 0x7FFFFFFF;
      fy = Collision_FindFloorYTilesOnly(UNK_COORD(p)->x, p->pos.y - PIXEL(80));
      if ((fy < UNK_COORD(p)->y) && (fy > (p->initCoords).y - PIXEL(80))) UNK_COORD(p)->y = fy;
      fy = Collision_FindFloorYTilesOnly(UNK_COORD(p)->x + PIXEL(18), p->pos.y - PIXEL(80));
      if ((fy < UNK_COORD(p)->y) && (fy > (p->initCoords).y - PIXEL(80))) UNK_COORD(p)->y = fy;
      fy = Collision_FindFloorYTilesOnly(UNK_COORD(p)->x - PIXEL(18), p->pos.y - PIXEL(80));
      if ((fy < UNK_COORD(p)->y) && (fy > (p->initCoords).y - PIXEL(80))) UNK_COORD(p)->y = fy;
      x = UNK_COORD(p)->x;
      p->work[2] = 80;
      VELOCITY(p)->x = (x - p->pos.x) / p->work[2];
      // 着地点との高さの差を引いた 200px ぶん跳び上がる
      fy = PIXEL(200);
      fy -= UNK_COORD(p)->y - p->pos.y;
      VELOCITY(p)->y = -(fy / p->work[2]);
      p->work[2]--;
      p->work[3] = p->work[2];
      PlaySound(SE_VOLTEEL_SWIMMING);
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 18));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(1) / 16;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (((p->spriteID << 8) | p->motion.id) != MOTION(CM165_VOLTEEL, 19)) {
        if (p->work[2] < (p->work[3] >> 1)) {
          p->flags |= DISPLAY;
          Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[15]);
          SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 19));
        } else if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      if (p->work[2] != 0) p->work[2]--;
      break;
    }
    case 2: {
      (p->spr).oam.priority = 2;
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += PIXEL(1) / 16;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 4: {
      p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_08044cb4(Volteel* p) { return TRUE; }

// エレクトリックケージ, 尻尾を床に挿して部屋中に電気を流す, 前が段差なら先に振り向く
static void Volteel_ElectricCage(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 y;
      if (!(p->flags & X_FLIP)) {
        y = Collision_FindFloorY(p->pos.x + PIXEL(54), p->pos.y - PIXEL(8));
        if (y != p->pos.y) {
          p->mode[2]++;
        } else {
          p->mode[2] = 10;
        }
      } else {
        y = Collision_FindFloorY(p->pos.x - PIXEL(54), p->pos.y - PIXEL(8));
        if (y != p->pos.y) {
          p->mode[2]++;
        } else {
          p->mode[2] = 10;
        }
      }
      break;
    }
    case 1: {
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (!(p->flags & X_FLIP)) {
          SET_FACING_2(p, TRUE);
        } else {
          SET_FACING_2(p, FALSE);
        }
        p->mode[2] = 10;
      }
      break;
    }
    case 10: {
      p->work[2] = 70;
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 8));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
      p->work[3] = 18;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && ((p->work[3] == 0) || (--p->work[3] == 0))) p->mode[2]++;
      break;
    }
    case 12: {
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 9));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[5]);
      if ((gWorld.map.id & 0x7F) == ST_SUNKEN_LIBRARY) {
        gWorld.state[0] = 1;
      } else {
        gWorld.state[2] = 1;
      }
      PlaySound(SE_VOLTEEL_ELECTRIC_CAGE);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 14: {
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 10));
      if ((gWorld.map.id & 0x7F) == ST_SUNKEN_LIBRARY) {
        gWorld.state[0] = 0;
      } else {
        gWorld.state[2] = 0;
      }
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 15: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_08044f00(Volteel* p) { return TRUE; }

// ワイヤーショット, 2 本の尻尾で順に Zero をなぎ払う
static void Volteel_WireShot(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 12));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
      PlaySound(SE_VOLTEEL_VOICE_7b);
      UpdateSpriteAnimation(p);
      p->work[3] = 11;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[3] == 0) || (--p->work[3] == 0)) {
        p->work[3] = 0;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if ((p->work[3] == 0) && ((p->motion).cmdIdx == 4)) {
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[21]);
        p->work[3] = 1;
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 13));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 5: {
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 11));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
      PlaySound(SE_VOLTEEL_VOICE_7b);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      if ((p->work[3] == 0) && ((p->motion).cmdIdx == 4)) {
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[21]);
        p->work[3] = 1;
      }
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 7: {
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 13));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_080450bc(Volteel* p) { return TRUE; }

// スパークチェイサー, ランダムな穴から顔を出し, 別の穴から Zero を追う電気の玉を出す
static void Volteel_SparkChaser(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      u32 hole;
      p->flags |= DISPLAY;
      p->angle = 0;
      hole = RANDOM(gRng) & 3;
      if (hole == 0) {
        p->pos.x = p->leftWallX + ((p->rightWallX - p->leftWallX) >> 1);
        p->pos.y = p->ceilingY;
        p->hole = 0;
        SET_SPRITE_YFLIP(p->spr, FALSE);
        p->flags &= ~Y_FLIP;
        SET_FACING_2(p, FALSE);
        SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 22));
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[19]);
      } else if (hole == 1) {
        p->pos.x = p->rightWallX;
        p->pos.y = p->floorY - ((p->floorY - p->ceilingY) >> 1);
        p->hole = 1;
        SET_SPRITE_YFLIP(p->spr, FALSE);
        p->flags &= ~Y_FLIP;
        SET_FACING_2(p, FALSE);
        SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 20));
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[17]);
      } else if (hole == 2) {
        p->pos.x = p->leftWallX + ((p->rightWallX - p->leftWallX) >> 1);
        p->pos.y = p->floorY;
        p->hole = 2;
        SET_SPRITE_YFLIP(p->spr, TRUE);
        p->flags |= Y_FLIP;
        SET_FACING_2(p, FALSE);
        SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 22));
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[19]);
      } else {
        p->pos.x = p->leftWallX;
        p->pos.y = p->floorY - ((p->floorY - p->ceilingY) >> 1);
        p->hole = 3;
        SET_SPRITE_YFLIP(p->spr, FALSE);
        p->flags &= ~Y_FLIP;
        SET_FACING_2(p, TRUE);
        SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 20));
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[17]);
      }
      p->work[3] = hole;
      p->work[2] = 32;
      PlaySound(SE_VOLTEEL_SPARK_CHASER_1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && ((p->work[2] == 0) || (--p->work[2] == 0))) p->mode[2]++;
      break;
    }
    case 2: {
      Coords32 c;
      s32 n = RANDOM(gRng) & 3;
      if (n == p->hole) n = (n + 1) % 4;
      p->work[2] = 60;
      if (n == 0) {
        c.x = p->leftWallX + ((p->rightWallX - p->leftWallX) >> 1);
        c.y = p->ceilingY;
      } else if (n == 1) {
        c.x = p->rightWallX;
        c.y = p->floorY - ((p->floorY - p->ceilingY) >> 1);
      } else if (n == 2) {
        c.x = p->leftWallX + ((p->rightWallX - p->leftWallX) >> 1);
        c.y = p->floorY;
      } else {
        c.x = p->leftWallX;
        c.y = p->floorY - ((p->floorY - p->ceilingY) >> 1);
      }
      CreateVolteelSparkChaser((Entity*)p, &c, n);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 4: {
      if (p->hole == 0) {
        SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 23));
      } else if (p->hole == 1) {
        SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 21));
      } else {
        SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 21));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[0]);
        SET_SPRITE_YFLIP(p->spr, FALSE);
        p->flags &= ~Y_FLIP;
        SET_FACING_2(p, FALSE);
        p->flags &= ~DISPLAY;
        p->mode[1] = 5, p->mode[2] = 8, p->mode[3] = 0;
      }
      break;
    }
  }
}

bool32 FUN_08045464(Volteel* p) { return TRUE; }

static void Volteel_FireVLaser(Volteel*);

// EX 技 V レーザー, 尻尾を立てて V の字のレーザーを 3 回撃つ
static void Volteel_VLaser(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 48;
      p->work[3] = 4;
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 14));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[8]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      PlaySound(SE_VOLTEEL_EX);
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 15));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        if ((p->work[3] == 0) || (--p->work[3] == 0)) {
          p->mode[2]++;
        } else {
          Volteel_FireVLaser(p);
          PlaySound(SE_UNK_80);
          p->work[2] = 48;
        }
      }
      break;
    }
    case 4: {
      StopSound(SE_VOLTEEL_EX);
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 10));
      Hitbox_SetDefs(&p->body, &sVolteelHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 FUN_08045570(Volteel* p) { return TRUE; }

// 氷で凍らされて止まり, 解けたら凍る前の行動に戻る
static void Volteel_Stun(Volteel* p) {
  if (p->mode[2] == 0) {
    if (isSoundPlaying(SE_VOLTEEL_EX)) StopSound(SE_VOLTEEL_EX);
    if ((gWorld.map.id & 0x7F) == ST_SUNKEN_LIBRARY) {
      gWorld.state[0] = 0;
    } else {
      gWorld.state[2] = 0;
    }
    p->flags |= DISPLAY;
    PlaySound(SE_VOLTEEL_STUN);
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    if ((p->savedModes[0] == 5) || (p->savedModes[0] == 9)) {
      p->mode[1] = p->savedModes[0];
      p->mode[2] = p->savedModes[1];
      p->mode[3] = p->savedModes[2];
    } else {
      p->mode[1] = 3, p->mode[2] = 0;
      p->mode[3] = 0xFF;
    }
  }
}

bool32 FUN_08045610(Volteel* p) { return TRUE; }

// リコイルロッドで叩かれて Zero と反対へ吹き飛ぶ
static void Volteel_KnockBackDamage(Volteel* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_VOLTEEL_STUN);
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 4));
      if (isSoundPlaying(SE_VOLTEEL_EX)) StopSound(SE_VOLTEEL_EX);
      if (pZero2->pos.x > p->pos.x) {
        VELOCITY(p)->x = -PIXEL(2);
        SET_FACING_2(p, TRUE);
      } else {
        VELOCITY(p)->x = PIXEL(2);
        SET_FACING_2(p, FALSE);
      }
      p->elfx = NULL;
      if ((gWorld.map.id & 0x7F) == ST_SUNKEN_LIBRARY) {
        gWorld.state[0] = 0;
      } else {
        gWorld.state[2] = 0;
      }
      p->flags |= DISPLAY;
      (p->spr).oam.priority = 2;
      p->angle = 0;
      SET_SPRITE_YFLIP(p->spr, FALSE);
      p->flags &= ~Y_FLIP;
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.032));
      VELOCITY(p)->y += PIXEL(0.125);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeftTilesOnly(p->pos.x + PIXEL(18), p->pos.y - PIXEL(8));
        if (n != 0) p->pos.x += n;
      }
      if (VELOCITY(p)->x < 0) {
        n = Collision_PushOutRightTilesOnly(p->pos.x - PIXEL(18), p->pos.y - PIXEL(8));
        if (n != 0) p->pos.x += n;
      }
      n = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y);
      if (n != 0) p->pos.y += n;
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0xFF;
      }
      break;
    }
  }
}

// 属性の演出を付け, 氷で斬られたら今の行動を覚えて凍らせる
static bool8 Volteel_ApplyElementHit(Volteel* p) {
  if ((p->elfx == NULL) && ((p->body).status & BODY_STATUS_WHITE)) {
    if (p->mode[1] == 9) {
      if (p->work[3] == 0) {
        p->elfx = Element_ApplyEffect(13, (HitboxEntity*)p, &sVolteelElementCoords[4]);
      } else if (p->work[3] == 1) {
        p->elfx = Element_ApplyEffect(13, (HitboxEntity*)p, &sVolteelElementCoords[5]);
      } else if (p->work[3] == 2) {
        p->elfx = Element_ApplyEffect(13, (HitboxEntity*)p, &sVolteelElementCoords[3]);
      } else if (p->work[3] == 3) {
        p->elfx = Element_ApplyEffect(13, (HitboxEntity*)p, &sVolteelElementCoords[6]);
      }
    } else {
      p->elfx = Element_ApplyEffect(13, (HitboxEntity*)p, &sVolteelElementCoords[0]);
    }
    if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_ICE) {
        p->savedModes[0] = p->mode[1];
        p->savedModes[1] = p->mode[2];
        p->savedModes[2] = p->mode[3];
        p->mode[1] = 11, p->mode[2] = 0;
      } else {
        p->elfx = NULL;
      }
    }
  }
  return TRUE;
}

// シールドブーメランなどで倒されたら吹き飛ぶ向きを決め, リコイルロッドで叩かれたらノックバックさせる
static void Volteel_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  const HitboxDef* def = (body->opponent)->hitDef;
  if ((def->attr.atk.type == ATK_SHIELD_BOOMERANG) || (def->attr.atk.type == ATK_UNK14) || (def->attr.atk.type == ATK_UNK15)) {
    Volteel* p = (Volteel*)body->owner;
    Entity* q = (Entity*)(body->opponent)->owner;
    if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
      if (VELOCITY(q)->x < 0) {
        p->work[1] = 0xFF;
      } else {
        p->work[1] = 0xFE;
      }
    }
  }
  def = (body->opponent)->hitDef;
  if ((body->hitDef)->kind != HITBOX_GUARD && (body->hitDef)->layer.noDamage != 0xFFFFFFFF && (def->attr.hurtMask & (0xFF | (ATKFLAG_ENCHANTABLE << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16))) {
    Volteel* p = (Volteel*)body->owner;
    if (!((p->mode[1] == 12) || (p->mode[1] == 9) || ((p->mode[1] == 5) && (p->mode[2] > 4)))) {
      p->mode[1] = 12, p->mode[2] = 0;
    }
  }
}

bool32 Volteel_IsInHole(Volteel* p);

// 直前の技の次の技を返す, 穴の中と外で候補の表が変わる
static u16 Volteel_NextMode(Volteel* p, u32 mode, u32 ex) {
  s32 i;
  if (ex == TRUE) {
    if (Volteel_IsInHole(p)) {
      for (i = 0; i < 3; i++) {
        if (sVolteelHoleAttackModes[i] == mode) return sVolteelHoleAttackModes[(i + 1) % 3];
      }
    } else {
      for (i = 0; i < 5; i++) {
        if (sVolteelAttackModes[i] == mode) return sVolteelAttackModes[(i + 1) % 5];
      }
    }
  } else {
    if (Volteel_IsInHole(p)) {
      for (i = 0; i < 3; i++) {
        if (sVolteelHoleAttackModes[i] == mode) return sVolteelHoleAttackModes[(i + 1) % 3];
      }
    } else {
      for (i = 0; i < 4; i++) {
        if (sVolteelAttackModes[i] == mode) return sVolteelAttackModes[(i + 1) % 4];
      }
    }
  }
}

bool32 Volteel_IsInHole(Volteel* p) {
  if (p->mode[1] == 5) return TRUE;
  return FALSE;
}

// 尻尾の先から V の字にレーザーを 2 本撃つ
static void Volteel_FireVLaser(Volteel* p) {
  Coords32 c, d;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(62);
  if (!(p->flags & X_FLIP)) {
    c.x -= PIXEL(18);
    d.x = COS(0x72), d.y = SIN(0x72 + 0x80);
    CreateVolteelTailLaser((Entity*)p, &c, &d, 0x72);
    d.x = COS(0x8E), d.y = SIN(0x8E + 0x80);
    CreateVolteelTailLaser((Entity*)p, &c, &d, 0x8E);
  } else {
    c.x += PIXEL(18);
    d.x = COS(0xF2), d.y = SIN(0xF2 + 0x80);
    CreateVolteelTailLaser((Entity*)p, &c, &d, 0xF2);
    d.x = COS(0x0E), d.y = SIN(0x0E + 0x80);
    CreateVolteelTailLaser((Entity*)p, &c, &d, 0x0E);
  }
}

// Zero と反対を向いていたら振り向くアニメを流し, 終わったら向きを変える
static void Volteel_TurnToZero(Volteel* p) {
  if (((p->spriteID << 8) | p->motion.id) == MOTION(CM165_VOLTEEL, 7)) {
    if (IsSpriteAnimEnd(p)) {
      if (!(p->flags & X_FLIP)) {
        SET_FACING_2(p, TRUE);
      } else {
        SET_FACING_2(p, FALSE);
      }
      SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 0));
    }
  } else if (pZero2->pos.x > p->pos.x) {
    if (!(p->flags & X_FLIP)) SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 7));
  } else {
    if (p->flags & X_FLIP) SetSpriteAnimation(p, MOTION(CM165_VOLTEEL, 7));
  }
}

static const HitboxDef sVolteelHitboxDefs[24] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(-18), PIXEL(36), PIXEL(38)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-24), PIXEL(28), PIXEL(38)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-25), PIXEL(30), PIXEL(40)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-28), PIXEL(28), PIXEL(60)},
           },
    [4] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-29), PIXEL(30), PIXEL(62)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-2), PIXEL(-28), PIXEL(26), PIXEL(54)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(40), PIXEL(-15), PIXEL(23), PIXEL(33)},
           },
    [7] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           range : {PIXEL(-3), PIXEL(-29), PIXEL(28), PIXEL(56)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-7), PIXEL(-22), PIXEL(31), PIXEL(38)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-10), PIXEL(-63), PIXEL(35), PIXEL(17)},
           },
    [10] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           range : {PIXEL(-8), PIXEL(-23), PIXEL(33), PIXEL(40)},
           },
    [11] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(6), PIXEL(-17), PIXEL(124), PIXEL(16)},
           },
    [12] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           range : {PIXEL(7), PIXEL(-18), PIXEL(126), PIXEL(18)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-17), PIXEL(16), PIXEL(124)},
           },
    [14] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-18), PIXEL(18), PIXEL(126)},
           },
    [15] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-28), PIXEL(26), PIXEL(54)},
           },
    [16] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           range : {PIXEL(1), PIXEL(-29), PIXEL(28), PIXEL(56)},
           },
    [17] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-14), PIXEL(0), PIXEL(28), PIXEL(14)},
           },
    [18] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           range : {PIXEL(-15), PIXEL(0), PIXEL(30), PIXEL(16)},
           },
    [19] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(14), PIXEL(14), PIXEL(28)},
           },
    [20] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           range : {PIXEL(0), PIXEL(15), PIXEL(16), PIXEL(30)},
           },
    [21] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-28), PIXEL(26), PIXEL(54)},
           },
    [22] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 5,
           attr : {atk : {element : ELEMENT_THUNDER}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_THUNDER)},
           range : {PIXEL(-78), PIXEL(-25), PIXEL(69), PIXEL(16)},
           },
    [23] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x06,
           remaining : 0,
           range : {PIXEL(1), PIXEL(-29), PIXEL(28), PIXEL(56)},
           },
};  // 0x08362330

static const Coords32 sVolteelElementCoords[7] = {
    {0x00000000,  -0x00002000},
    {0x00000600,  -0x00002500},
    {0x00000600,  -0x00002500},
    {0x00000000,  0x00000400 },
    {0x00000000,  0x00000400 },
    {-0x00001000, 0x00000000 },
    {-0x00001000, 0x00000000 },
};  // 0x08362570
