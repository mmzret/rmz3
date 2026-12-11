#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "world.h"

typedef struct Beetank {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[4];       // 0xB4
  u8 unk_b8;          // 0xB8
  u8 unk_b9;          // 0xB9
  u8 frozenMode;      // 0xBA, 凍ったときの mode[1]
  u8 unk_bb;          // 0xBB
  Entity* elfx;       // 0xBC, 属性攻撃を受けたときのエフェクト
  u8 unk_c0[4];       // 0xC0
} Beetank;
static_assert(sizeof(Beetank) == sizeof(Enemy));

Projectile* CreateBeetankShot(Coords32*, Coords32*, bool8);
VFX* CreateVirusDeletion(Coords32*, bool8);

typedef bool32 (*BeetankBoolFunc)(Beetank*);
typedef void (*BeetankFunc)(Beetank*);

static void Beetank_Init(Beetank*);
static void Beetank_Update(Beetank*);
static void Beetank_Die(Beetank*);
static bool32 Beetank_ApplyElementHit(Beetank*);
static void Beetank_OnHit(HitboxBody*, Coords32*, Coords32*);

const EnemyRoutine gBeetankRoutine = {
    [ENTITY_INIT] = (void*)Beetank_Init,
    [ENTITY_UPDATE] = (void*)Beetank_Update,
    [ENTITY_DIE] = (void*)Beetank_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

Beetank* CreateBeetank(Coords32* c, u8 n) {
  Beetank* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_BEETANK);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static bool32 nop_0807bc8c(Beetank*);
static bool32 nop_0807bd3c(Beetank*);
static bool32 nop_0807bde4(Beetank*);
static bool32 FUN_0807be14(Beetank*);
static bool32 FUN_0807be1c(Beetank*);

static const BeetankBoolFunc sBeetankUpdates1[5] = {
    nop_0807bc8c,
    nop_0807bd3c,
    nop_0807bde4,
    FUN_0807be14,
    FUN_0807be1c,
};

static void Beetank_Mode0(Beetank*);
static void Beetank_Mode1(Beetank*);
static void Beetank_Mode2(Beetank*);
static void Beetank_Mode3(Beetank*);
static void Beetank_Mode4(Beetank*);

static const BeetankFunc sBeetankUpdates2[5] = {
    Beetank_Mode0,
    Beetank_Mode1,
    Beetank_Mode2,
    Beetank_Mode3,
    Beetank_Mode4,
};

static const HitboxDef sBeetankHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(10), PIXEL(24), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(10), PIXEL(24), PIXEL(24)},
     },
};  // 0x083679EC

static const Coords32 sBeetankElementCoord = {PIXEL(0), -PIXEL(8)};  // 0x08367A1C

static void Beetank_Init(Beetank* p) {
  s32 d[2];
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING(p, FALSE);
  d[0] = Collision_PushOutLeft(p->pos.x + PIXEL(16), p->pos.y - PIXEL(12));
  d[1] = Collision_PushOutRight(p->pos.x - PIXEL(16), p->pos.y - PIXEL(12));
  if (d[0] != 0) {
    if (d[1] == 0) p->pos.x += d[0];
  } else if (d[1] != 0) {
    p->pos.x += d[1];
  }
  d[0] = Collision_FindFloorY(p->pos.x - PIXEL(16), p->pos.y - PIXEL(6));
  d[1] = Collision_FindFloorY(p->pos.x + PIXEL(16), p->pos.y - PIXEL(6));
  if (d[0] < d[1]) {
    p->pos.y = d[0];
  } else {
    p->pos.y = d[1];
  }
  INIT_BODY(p, sBeetankHitboxDefs, 6, Beetank_OnHit);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->elfx = NULL;
  p->unk_b8 = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM062_BEETANK, 0));
    UpdateSpriteAnimation(p);
  }
  Beetank_Update(p);
}

// 壁から押し出し, 左右 16 ドットの床の高い方に乗せる, 凍っている間は凍ったときのモードを覚えて止まる
static void Beetank_Update(Beetank* p) {
  s32 n[2];
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Beetank_Die(p);
    return;
  }
  (sBeetankUpdates1[p->mode[1]])(p);
  Beetank_ApplyElementHit(p);
  n[0] = Collision_PushOutLeft(p->pos.x + PIXEL(4), p->pos.y - PIXEL(4));
  if (n[0] != 0) p->pos.x += n[0];
  n[0] = Collision_PushOutRight(p->pos.x - PIXEL(4), p->pos.y - PIXEL(4));
  if (n[0] != 0) p->pos.x += n[0];
  n[0] = Collision_FindFloorY(p->pos.x - PIXEL(16), p->pos.y - PIXEL(6));
  n[1] = Collision_FindFloorY(p->pos.x + PIXEL(16), p->pos.y - PIXEL(6));
  if (n[0] < n[1]) {
    p->pos.y = n[0];
  } else {
    p->pos.y = n[1];
  }
  if (IsFrozen(p)) {
    p->frozenMode = p->mode[1];
    return;
  }
  (sBeetankUpdates2[p->mode[1]])(p);
}

// 倒されたとき, ウイルスとして消える演出 (点滅して白くなる) をしてから消える
static void Beetank_Die(Beetank* p) {
  if (gStageRun.vm.actors[1].entity != NULL) {
    TryDropItem(5, &p->pos);
    PlaySound(MUS_DUMMY);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    p->flags &= ~DISPLAY;
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      SetSpriteAnimation(p, MOTION(OM062_BEETANK, 2));
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(8);
      CreateVirusDeletion(&c, (p->flags >> 4) & 1);
      TryDropItem(5, &p->pos);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      PaintEntityWhite((Entity*)p);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->work[2] = 60;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        PlaySound(MUS_DUMMY);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}

static bool32 nop_0807bc8c(Beetank* p) { return TRUE; }

// ゼロの方を向いて 120 フレーム待ち, モード 1 (撃つ) へ
static void Beetank_Mode0(Beetank* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM062_BEETANK, 0));
      p->work[2] = 120;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (pZero2->pos.x > p->pos.x) {
        if (!(p->flags & X_FLIP)) SET_FACING(p, !(p->flags & X_FLIP));
      } else {
        if (p->flags & X_FLIP) SET_FACING(p, !(p->flags & X_FLIP));
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 nop_0807bd3c(Beetank* p) { return TRUE; }

// 少し溜めてから前に弾を撃ち, 撃ち終わったらモード 0 に戻る
static void Beetank_Mode1(Beetank* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 4;
      SetSpriteAnimation(p, MOTION(OM062_BEETANK, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        Coords32 c;
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(16);
        if (!(p->flags & X_FLIP)) {
          c.x -= PIXEL(16);
        } else {
          c.x += PIXEL(16);
        }
        CreateBeetankShot(&c, &c, (p->flags >> 4) & 1);
        PlaySound(SE_ENEMY_BOMB);
        p->mode[2]++;
      }
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 nop_0807bde4(Beetank* p) { return TRUE; }

// 電撃でしびれている間, エフェクトが消えたらモード 0 に戻る
static void Beetank_Mode2(Beetank* p) {
  if (p->mode[2] == 0) p->mode[2] = 1;
  if (Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

static bool32 FUN_0807be14(Beetank* p) { return TRUE; }

static void Beetank_Mode3(Beetank* p) {}

static bool32 FUN_0807be1c(Beetank* p) { return TRUE; }

// 凍っている間, エフェクトが消えたらモード 0 に戻る
static void Beetank_Mode4(Beetank* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

static bool32 Beetank_ApplyElementHit(Beetank* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sBeetankElementCoord);
    if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        p->mode[1] = 2, p->mode[2] = 0;
      } else if ((p->body).hitElement == ELEMENT_ICE) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
    }
  }
  return TRUE;
}

static void Beetank_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}
