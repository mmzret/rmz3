#include "enemy/lemmingles_nest.h"

#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef void (*LemminglesNestFunc)(LemminglesNest*);

static void LemminglesNest_Init(LemminglesNest*);
static void LemminglesNest_Update(LemminglesNest*);
static void LemminglesNest_Die(LemminglesNest*);

const EnemyRoutine gLemminglesNestRoutine = {
    [ENTITY_INIT] = (EnemyFunc)LemminglesNest_Init,
    [ENTITY_UPDATE] = (EnemyFunc)LemminglesNest_Update,
    [ENTITY_DIE] = (EnemyFunc)LemminglesNest_Die,
    [ENTITY_DISAPPEAR] = (EnemyFunc)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void FUN_0806df3c(Entity* e) {
  LemminglesNest* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_LEMMINGLES_NEST);
    p->pos.x = e->pos.x, p->pos.y = e->pos.y;
    p->owner = (void*)e;
    if (e->work[0] == 0) {
      p->work[0] = 2;
    } else {
      p->work[0] = 3;
    }
  }
}

static void nop_0806e284(LemminglesNest*);

static const LemminglesNestFunc sLemminglesNestUpdates1[4] = {
    nop_0806e284,
    nop_0806e284,
    nop_0806e284,
    nop_0806e284,
};  // 0x083667A4

static void LemminglesNest_Mode0(LemminglesNest*);
static void LemminglesNest_Mode1(LemminglesNest*);
static void LemminglesNest_Mode2(LemminglesNest*);
static void LemminglesNest_Mode3(LemminglesNest*);

static const LemminglesNestFunc sLemminglesNestUpdates2[4] = {
    LemminglesNest_Mode0,
    LemminglesNest_Mode1,
    LemminglesNest_Mode2,
    LemminglesNest_Mode3,
};  // 0x083667B4

static bool8 FUN_0806dfa4(LemminglesNest* p) {
  switch (p->mode[3]) {
    case 0: {
      if (IsFrozen(p)) {
        (sLemminglesNestUpdates1[p->mode[1]])(p);
        (sLemminglesNestUpdates2[p->mode[1]])(p);
        p->mode[3]++;
        UpdateSpriteAnimation(p);
        return TRUE;
      }
      break;
    }
    case 1: {
      if (IsFrozen(p)) return TRUE;
      p->mode[3] = 0;
      break;
    }
  }
  return FALSE;
}

void CreateLemmingles(Entity*, u8, u8, u8);
static const u8 sLemminglesNestInitModes[];
static const HitboxDef sLemminglesNestHitboxDefs[3];

static void LemminglesNest_Init(LemminglesNest* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sLemminglesNestInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (!(p->work[0] == 2 || p->work[0] == 3)) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    if (p->work[0] == 0 || p->work[0] == 1) FUN_0806df3c((Entity*)p);
    INIT_BODY(p, sLemminglesNestHitboxDefs, 16, NULL);
    p->children |= NEST_ALIVE(0);
    p->children |= NEST_ALIVE(1);
    p->children |= NEST_ALIVE(2);
    p->children |= NEST_ALIVE(3);
    p->children &= ~NEST_B8(0);
    p->children &= ~NEST_B8(1);
    p->children &= ~NEST_B8(2);
    p->children &= ~NEST_B8(3);
  }
  LemminglesNest_Update(p);
}

static void LemminglesNest_Update(LemminglesNest* p) {
  if (p->work[0] > 3 && IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->work[0] == 2 || p->work[0] == 3) {
    if (p->owner->mode[0] > ENTITY_UPDATE) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      LemminglesNest_Die(p);
      return;
    }
  } else if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    LemminglesNest_Die(p);
    return;
  }
  if (FUN_0806dfa4(p)) return;
  (sLemminglesNestUpdates1[p->mode[1]])(p);
  (sLemminglesNestUpdates2[p->mode[1]])(p);
  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(400)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

static void LemminglesNest_Die(LemminglesNest* p) {
  Coords32 c;
  if (p->work[0] == 0 || p->work[0] == 1 || p->work[0] == 4 || p->work[0] == 5) {
    EXIT_BODY(p);
    p->flags &= ~DISPLAY;
    c.x = p->pos.x;
    c.y = p->pos.y - PIXEL(16);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    PlaySound(SE_ENEMY_EXPLODE);
    TryDropItem(4, &p->pos);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  }
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

static void nop_0806e284(LemminglesNest* p) {}

// 巣で待ち, ゼロが巣と違う向きを向いて巣の向く側 120 ドット以内に来たら子を出す (モード 2)
// 残差: 定数 1 の扱いだけ, 原典は & 1 の 1 (r6) で zflip != 1 も比べる (LemminglesNest_Mode2 と同じ型), Tier A-B 試済 (三項演算子, && / ||, 向きのビット同士の比較, u8 の zflip, % 2, u32 の zflip, 条件を変数に受ける)
// 追加で試済: s32 の (flags >> 4) & 1, IS_BEHIND を三項演算子で直接, 1 を変数に (定数に畳まれる), zflip != ((p->flags & X_FLIP) != 0) (ビットどうしの比較になる), 同じ残差: Spearook_TowerIdle, PantheonGuardian_Mode0
NON_MATCH static void LemminglesNest_Mode0(LemminglesNest* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] > 3) {
        Hitbox_SetDefs(&p->body, &sLemminglesNestHitboxDefs[2]);
        p->flags &= ~DISPLAY;
        SET_FACING(p, p->work[0] == 5);
      } else {
        SetSpriteAnimation(p, MOTION(OM030_LEMMINGLES_NEST, 20));
        SET_FACING(p, p->work[0] == 1);
      }
      p->renderPrio = 23;
      p->work[2] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0) {
        p->work[2]--;
      } else {
        bool8 zeroFacesRight;
        // FAKEMATCH(is-behind-temp): ゼロが自分と逆を向いているか
        zeroFacesRight = (pZero2->flags & X_FLIP) != 0;
        if (IS_BEHIND(p, zeroFacesRight)) {
          s32 dx = pZero2->pos.x - p->pos.x;
          if (!(p->flags & X_FLIP)) {
            if (dx < 0 && dx > -PIXEL(120)) p->mode[1] = 2, p->mode[2] = 0;
          } else {
            if (dx > 0 && dx < PIXEL(120)) p->mode[1] = 2, p->mode[2] = 0;
          }
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/LemminglesNest_Mode0.inc");
#endif
}

// 生きている子の数を数えて戻った印を消し, 32 フレームごとに子を 1 匹ずつ出し, 最後の子を出したらモード 3 で戻りを待つ
static void LemminglesNest_Mode2(LemminglesNest* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      p->work[3] = 0;
      VELOCITY(p)->x = p->children & NEST_ALIVE(0);
      VELOCITY(p)->x += (p->children & NEST_ALIVE(1)) >> 1;
      VELOCITY(p)->x += (p->children & NEST_ALIVE(2)) >> 2;
      VELOCITY(p)->x += (p->children & NEST_ALIVE(3)) >> 3;
      p->children &= ~NEST_RETURNED(0);
      p->children &= ~NEST_RETURNED(1);
      p->children &= ~NEST_RETURNED(2);
      p->children &= ~NEST_RETURNED(3);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0) {
        p->work[2] = 32;
        p->work[3]++;
        if (VELOCITY(p)->x == p->work[3]) {
          if ((p->children & NEST_B8(p->work[3] - 1)) >> (p->work[3] + 7)) {
            CreateLemmingles((Entity*)p, 2, (p->flags & X_FLIP) != 0, p->work[3] - 1);
          } else {
            CreateLemmingles((Entity*)p, 0, (p->flags & X_FLIP) != 0, p->work[3] - 1);
          }
          p->mode[1] = 3, p->mode[2] = 0;
        } else {
          if ((p->children & NEST_B8(p->work[3] - 1)) >> (p->work[3] + 7)) {
            CreateLemmingles((Entity*)p, 3, (p->flags & X_FLIP) != 0, p->work[3] - 1);
          } else {
            CreateLemmingles((Entity*)p, 1, (p->flags & X_FLIP) != 0, p->work[3] - 1);
          }
        }
      } else {
        p->work[2]--;
      }
      break;
    }
  }
}

// 生きている子がみんな巣に戻ってきたら, モード 0 に戻って 60 フレーム後にまた出す
static void LemminglesNest_Mode3(LemminglesNest* p) {
  u32 alive = (p->children & NEST_ALIVE(0)) + ((p->children & NEST_ALIVE(1)) >> 1) + ((p->children & NEST_ALIVE(2)) >> 2) + ((p->children & NEST_ALIVE(3)) >> 3);
  u32 returned = ((p->children & NEST_RETURNED(0)) >> 4) + ((p->children & NEST_RETURNED(1)) >> 5) + ((p->children & NEST_RETURNED(2)) >> 6) + ((p->children & NEST_RETURNED(3)) >> 7);
  if (alive == returned && alive != 0) {
    p->mode[1] = 0, p->mode[2] = 1;
    p->work[2] = 60;
  }
}

static void LemminglesNest_Mode1(LemminglesNest* p) {
  Entity* q = (void*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = q->uniqueID;
      SetSpriteAnimation(p, MOTION(OM030_LEMMINGLES_NEST, 21));
      SET_FACING(p, p->work[0] == 3);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sLemminglesNestHitboxDefs[3] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(12), PIXEL(24), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     range : {PIXEL(0), -PIXEL(12), PIXEL(24), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : HARDNESS_B3,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
};  // 0x083667C4

static const u8 sLemminglesNestInitModes[8] = {0, 0, 1, 1, 0, 0, 0, 0};  // 0x0836680C
