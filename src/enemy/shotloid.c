#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/debris.h"
#include "world.h"

void FUN_080b83d4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void FUN_080b84f4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void FUN_080b857c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void CreateShotloidBomb(s32 x, s32 y, s32 dx, s32 dy, u8 fromElevator);

typedef struct Shotloid {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, Element FX
  u32 armFlags;       // 0xB8, SHOTLOID_ARM_*, 腕 (work[0] == 1) への指示
  u8 entryStep;       // 0xBC, エレベーターから出てくる段階, 0: 着地待ち, 1: 歩いて出る, 2: 床の端から落ちる, 3: ふつう
  bool8 toLeft;       // 0xBD, エレベーターから左へ歩いて出る
  u8 unk_be[6];       // 0xBE
} Shotloid;
static_assert(sizeof(Shotloid) == sizeof(Enemy));

// Shotloid.armFlags
#define SHOTLOID_ARM_UP (1 << 0)    // 腕を出してゼロを狙う
#define SHOTLOID_ARM_FIRE (1 << 1)  // 腕から弾を 1 発撃つ, 撃つと腕が消す

typedef void (*ShotloidFunc)(Shotloid*);

static void Shotloid_Init(Shotloid* p);
static void Shotloid_Update(Shotloid* p);
static void Shotloid_Die(Shotloid* p);

const EnemyRoutine gShotloidRoutine = {
    [ENTITY_INIT] = (void*)Shotloid_Init,
    [ENTITY_UPDATE] = (void*)Shotloid_Update,
    [ENTITY_DIE] = (void*)Shotloid_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void Shotloid_WaitElement(Shotloid* p);
static void nop_08093de0(Shotloid* p);
static void Shotloid_CheckRecoil(Shotloid* p);

static const ShotloidFunc sShotloidUpdates1[9] = {
    Shotloid_WaitElement,
    Shotloid_CheckRecoil,
    Shotloid_CheckRecoil,
    Shotloid_CheckRecoil,
    Shotloid_CheckRecoil,
    Shotloid_CheckRecoil,
    nop_08093de0,
    nop_08093de0,
    Shotloid_CheckRecoil,
};

static void Shotloid_Mode0(Shotloid* p);
static void Shotloid_Mode1(Shotloid* p);
static void Shotloid_Mode2(Shotloid* p);
static void Shotloid_Mode3(Shotloid* p);
static void Shotloid_Mode4(Shotloid* p);
static void Shotloid_Mode5(Shotloid* p);
static void Shotloid_Mode6(Shotloid* p);
static void Shotloid_Mode7(Shotloid* p);
static void Shotloid_Mode8(Shotloid* p);

static const ShotloidFunc sShotloidUpdates2[9] = {
    Shotloid_Mode0,
    Shotloid_Mode1,
    Shotloid_Mode2,
    Shotloid_Mode3,
    Shotloid_Mode4,
    Shotloid_Mode5,
    Shotloid_Mode6,
    Shotloid_Mode7,
    Shotloid_Mode8,
};

static void Shotloid_Death0(Shotloid* p);
static void Shotloid_Death1(Shotloid* p);

static const ShotloidFunc sShotloidDeads[3] = {
    Shotloid_Death0,
    Shotloid_Death1,
    Shotloid_Mode7,
};

static const HitboxDef sShotloidHitboxDefs[3] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(12), PIXEL(23), PIXEL(23)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(12), PIXEL(23), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(12), PIXEL(23), PIXEL(23)},
     },
};

static const Coords32 sShotloidElementCoord = {PIXEL(0), -PIXEL(10)};
static const u8 sShotloidInitModes[2] = {5, 6};

static const MotionID sShotloidMotions[5] = {
    MOTION(OM142_SHOTLOID, 13),
    MOTION(OM142_SHOTLOID, 14),
    MOTION(OM142_SHOTLOID, 15),
    MOTION(OM142_SHOTLOID, 16),
    MOTION(OM142_SHOTLOID, 11),
};

// 巨大エレベーターで, 左右どちらかへ歩いて出てくるショットロイド (work[0] = 2) を作る
Shotloid* CreateShotloidInElevator(s32 x, s32 y, bool8 toLeft) {
  Shotloid* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_SHOTLOID);
    p->work[0] = 2;
    p->pos.x = x;
    p->pos.y = y;
    p->toLeft = toLeft;
  }
  return p;
}

// parent の腕 (work[0] = 1, 回って弾を撃つ) を作る (戻り値は返していない)
static Shotloid* CreateShotloidArm(Shotloid* parent) {
  Shotloid* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_SHOTLOID);
    p->work[0] = 1;
    p->owner = (Entity*)parent;
  }
}

// 進む向きの前の足もとに床があるか
static bool8 Shotloid_HasFloorAhead(Shotloid* p, s32 dx) {
  s32 x = p->pos.x;
  x -= PIXEL(14);
  if (dx > 0) x += PIXEL(28);
  if (Collision_GetAttrAt(x, p->pos.y + PIXEL(10))) return TRUE;
  return FALSE;
}

// ゼロの手前 PIXEL(96) の位置まで PIXEL(8) 以内なら 2 を, そうでなければ進む向き (左なら 1) を返す
static u8 Shotloid_GetWalkDir(Shotloid* p) {
  bool32 toLeft = p->pos.x > pZero2->pos.x;
  // FAKEMATCH(plus-minus-n)
  s32 x = pZero2->pos.x - PIXEL(96);
  x += toLeft * PIXEL(192);
  if (x - p->pos.x >= -PIXEL(8) && x - p->pos.x < PIXEL(8)) return 2;
  return toLeft;
}

// dy だけ下へ動かし, 床が PIXEL(8) 以内なら床に付けて TRUE を返す
static bool8 Shotloid_StickToFloor(Shotloid* p, s32 dy) {
  if (dy > 0) {
    s32 n;
    p->pos.y += dy;
    n = Collision_FindFloorY(p->pos.x, p->pos.y) - p->pos.y;
    if (n < PIXEL(8)) {
      p->pos.y += n;
      return TRUE;
    }
  }
  return FALSE;
}

// 前が壁でなければ dx だけ横に動く, 壁なら動かずに左は 1, 右は 2 を返す
static u8 Shotloid_MoveX(Shotloid* p, s32 dx) {
  if (dx != 0) {
    if (dx < 0) {
      if (Collision_GetAttrAt(p->pos.x - PIXEL(14), p->pos.y - PIXEL(10))) return 1;
    } else {
      if (Collision_GetAttrAt(p->pos.x + PIXEL(14), p->pos.y - PIXEL(10))) return 2;
    }
    p->pos.x += dx;
  }
  return 0;
}

static void Shotloid_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// 倒されたら, 斬られたか, リコイルロッドかで倒れ方を決める
static bool8 Shotloid_TryKill(Shotloid* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 2;
    } else {
      p->mode[1] = 0;
    }
    return TRUE;
  }
  return FALSE;
}

// 凍ったら 1 回だけ更新してから止める, 凍っている間にリコイルロッドで突かれたら動きを戻す
static bool8 Shotloid_UpdateFrozen(Shotloid* p) {
  if (p->mode[1] != 7 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sShotloidUpdates1[p->mode[1]])(p);
          (sShotloidUpdates2[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if (IsFrozen(p)) {
          if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
            p->mode[3] = 0;
            break;
          }
          return TRUE;
        }
        p->mode[3] = 0;
        break;
      }
    }
  }
  return FALSE;
}

// 属性攻撃を受けたらエフェクトを付けて Mode0 に, リコイルロッドなら Mode7 に移る
static void Shotloid_ApplyElementHit(Shotloid* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 7, p->mode[2] = 0;
    } else {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sShotloidElementCoord);
      if (p->elfx != NULL) p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

// エレベーターから出てくるもの (work[0] == 2) は work[1] で覚え, 本体には当たり判定と腕を付けてゼロの方を向き, 最初の更新をする
static void Shotloid_Init(Shotloid* p) {
  if (p->work[0] == 2) {
    p->work[0] = 0;
    p->work[1] = TRUE;
  } else {
    p->work[1] = FALSE;
  }
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sShotloidInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] == 0) {
    INIT_BODY(p, sShotloidHitboxDefs, 6, NULL);
    HitboxBody_SetOnHit(Shotloid_OnHit, &p->body);
    p->elfx = NULL;
    p->armFlags = 0;
    SET_FACING(p, p->pos.x < pZero2->pos.x);
    CreateShotloidArm(p);
    if (p->work[1]) {
      p->entryStep = 0;
    } else {
      p->entryStep = 3;
    }
  }
  Shotloid_Update(p);
}

// 倒されたかを見て, 本体 (work[0] == 0) は属性攻撃と凍結も見てから mode[1] の判定と処理を呼ぶ
static void Shotloid_Update(Shotloid* p) {
  if (Shotloid_TryKill(p)) return;
  if (p->work[0] == 0) {
    Shotloid_ApplyElementHit(p);
    if (Shotloid_UpdateFrozen(p)) return;
  }
  (sShotloidUpdates1[p->mode[1]])(p);
  (sShotloidUpdates2[p->mode[1]])(p);
}

// メットール化が有効なら (エレベーターから出てきたもの以外は) 消え, そうでなければモードに応じた倒れ方を呼ぶ
static void Shotloid_Die(Shotloid* p) {
  if (p->work[1] == 0 && IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sShotloidDeads[p->mode[1]])(p);
}

static void nop_08093de0(Shotloid* _) {}

// リコイルロッドで突かれたら Mode7 に移る
static void Shotloid_CheckRecoil(Shotloid* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 7, p->mode[2] = 0;
}

// エフェクトが消えたら当たり判定を戻し, 凍っていなければ Mode1 に戻る, リコイルロッドで突かれたら Mode7 に移る
static void Shotloid_WaitElement(Shotloid* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sShotloidHitboxDefs[0]);
    if (!IsFrozen(p)) p->mode[1] = 1, p->mode[2] = 0;
  }
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 7, p->mode[2] = 0;
}

// 属性エフェクト中は腕を下ろして止まり, 凍っていなければ落ちるだけ
static void Shotloid_Mode0(Shotloid* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 4));
      p->armFlags &= ~SHOTLOID_ARM_UP;
      Hitbox_SetDefs(&p->body, &sShotloidHitboxDefs[1]);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!IsFrozen(p)) {
        s32 n;
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0) {
          p->pos.y += n;
          VELOCITY(p)->y = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 腕を出して 40 フレーム立ち止まり, ゼロが後ろにいれば Mode4 で振り向く, その後ゼロの手前の位置に着いていれば Mode3 で撃ち, そうでなければ Mode2 で歩くか Mode3 で撃つ
static void Shotloid_Mode1(Shotloid* p) {
  switch (p->mode[2]) {
    case 0: {
      p->armFlags |= SHOTLOID_ARM_UP;
      p->work[2] = 40;
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s8 zeroRight;
      UpdateSpriteAnimation(p);
      // FAKEMATCH(is-behind-temp): ゼロが後ろにいるか
      zeroRight = p->pos.x < pZero2->pos.x;
      if (IS_BEHIND(p, zeroRight)) {
        p->mode[1] = 4, p->mode[2] = 0;
        break;
      }
      if (--p->work[2] == 0) {
        u8 dir = Shotloid_GetWalkDir(p);
        if (dir == 2) {
          p->mode[1] = 3, p->mode[2] = 0;
        } else {
          s32 dx;
          // FAKEMATCH(plus-minus-n)
          s32 x = pZero2->pos.x - PIXEL(96);
          x += dir * PIXEL(192);
          dx = (p->pos.x < x) ? 1 : -1;
          if (!Shotloid_MoveX(p, dx) && Shotloid_HasFloorAhead(p, dx)) {
            p->mode[1] = 2, p->mode[2] = 0;
          } else {
            p->mode[1] = 3, p->mode[2] = 0;
          }
        }
      }
      if (!Shotloid_StickToFloor(p, 1)) p->mode[1] = 5, p->mode[2] = 0;
      break;
    }
  }
}

// 腕を下ろしてゼロの手前の位置へ歩き, 1 ドット進むごとに歩くアニメを 1 コマ進める, 着いたか床が切れたか壁で Mode1 に戻る
static void Shotloid_Mode2(Shotloid* p) {
  switch (p->mode[2]) {
    case 0: {
      p->armFlags &= ~SHOTLOID_ARM_UP;
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 6));
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx;
      u8 dir = Shotloid_GetWalkDir(p);
      dx = pZero2->pos.x;
      dx -= PIXEL(96);
      dx += dir * PIXEL(192);
      dx = (dx - p->pos.x) / 32;
      if (dir == 2 || !Shotloid_HasFloorAhead(p, dx)) {
        p->mode[1] = 1, p->mode[2] = 0;
        break;
      }
      if (!Shotloid_MoveX(p, dx)) {
        bool32 step;
        VELOCITY(p)->x += dx;
        step = FALSE;
        if (VELOCITY(p)->x > PIXEL(1)) {
          VELOCITY(p)->x -= PIXEL(1);
          step = TRUE;
        } else if (VELOCITY(p)->x < -PIXEL(1)) {
          VELOCITY(p)->x += PIXEL(1);
          step = TRUE;
        }
        if (step) {
          s8 fwd;
          p->work[2] %= 8;
          // FAKEMATCH(is-behind-temp): 後ろへ動いているか
          fwd = dx > 0;
          if (IS_BEHIND(p, fwd)) {
            p->work[2]--;
          } else {
            p->work[2]++;
          }
          GotoSpriteAnimation(p, MOTION(OM142_SHOTLOID, 6), p->work[2], 1);
          UpdateSpriteAnimation(p);
        }
      } else {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      if (!Shotloid_StickToFloor(p, 1)) p->mode[1] = 5, p->mode[2] = 0;
      break;
    }
  }
}

// 腕を出して弾を撃たせ, 撃つアニメを流して Mode1 に戻る, 足もとが無くなれば Mode5 で落ちる
static void Shotloid_Mode3(Shotloid* p) {
  switch (p->mode[2]) {
    case 0: {
      p->armFlags |= SHOTLOID_ARM_UP;
      p->armFlags |= SHOTLOID_ARM_FIRE;
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 1, p->mode[2] = 0;
      if (!Shotloid_StickToFloor(p, 1)) p->mode[1] = 5, p->mode[2] = 0;
      break;
    }
  }
}

// 腕を下ろして振り向くアニメを流し, 途中で向きを変えて Mode1 に戻る, 足もとが無くなれば Mode5 で落ちる
static void Shotloid_Mode4(Shotloid* p) {
  switch (p->mode[2]) {
    case 0: {
      p->armFlags &= ~SHOTLOID_ARM_UP;
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 && (p->motion).cmdIdx == 3) {
        p->work[2] = 1;
        SET_FACING(p, !(p->flags & X_FLIP));
      }
      if (IsSpriteAnimEnd(p)) p->mode[1] = 1, p->mode[2] = 0;
      if (!Shotloid_StickToFloor(p, 1)) p->mode[1] = 5, p->mode[2] = 0;
      break;
    }
  }
}

// 腕を下ろして落ち, 床に着いたら着地のアニメを流し, エレベーターから出てきたばかりなら Mode8 で歩いて出る, そうでなければ Mode1 に移る
static void Shotloid_Mode5(Shotloid* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 25;
      p->armFlags &= ~SHOTLOID_ARM_UP;
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 4));
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      if (p->entryStep == 2) {
        s32 x = p->pos.x;
        // FAKEMATCH(plus-minus-n)
        p->pos.x = x - PIXEL(1);
        p->pos.x += (p->flags & X_FLIP) ? PIXEL(1) * 2 : 0;
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->entryStep == 0) {
          p->entryStep = 1;
          p->mode[1] = 8;
        } else {
          if (p->entryStep == 2) p->entryStep = 3;
          p->mode[1] = 1;
        }
        p->mode[2] = 0;
      }
      Shotloid_StickToFloor(p, 1);
      break;
    }
  }
}

// 腕は本体に付いて回り, 本体が腕を出せばゼロの方へ向きを寄せ, 撃てと言えば爆弾を投げる, 本体が倒れたら消える
static void Shotloid_Mode6(Shotloid* p) {
  Shotloid* parent = (Shotloid*)p->owner;
  if (parent->mode[0] > ENTITY_UPDATE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 1));
      p->renderPrio = 26;
      p->work[2] = !(parent->flags & X_FLIP);
      // FAKEMATCH(plus-minus-n)
      UNK_COORD(p)->x = PIXEL(1);
      UNK_COORD(p)->x -= PIXEL(2) * p->work[2];
      UNK_COORD(p)->y = 0;
      p->work[3] = p->work[2] * 128;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = parent->pos.x;
      p->pos.y = parent->pos.y - PIXEL(13);
      if (!IsFrozen(parent)) {
        if (parent->armFlags & SHOTLOID_ARM_UP) {
          s32 dx, x, y, dy;
          p->flags |= DISPLAY;
          x = p->pos.x;
          y = p->pos.y;
          dx = pZero2->pos.x;
          dx -= x;
          dx = Q8_MUL(dx, Q8(0.875));
          dx /= 30;
          if (dx < -PIXEL(3)) dx = -PIXEL(3);
          if (dx > PIXEL(3)) dx = PIXEL(3);
          dy = -PIXEL(3.75);
          UNK_COORD(p)->x += (dx - UNK_COORD(p)->x) / 16;
          UNK_COORD(p)->y += (dy - UNK_COORD(p)->y) / 16;
          p->work[3] = ArcTan2(UNK_COORD(p)->x, UNK_COORD(p)->y) >> 8;
          if (parent->armFlags & SHOTLOID_ARM_FIRE) {
            PlaySound(SE_ENEMY_BOMB);
            parent->armFlags &= ~SHOTLOID_ARM_FIRE;
            x += COS(p->work[3]) * 19;
            y += SIN(p->work[3]) * 19;
            CreateShotloidBomb(x, y, dx, dy, parent->work[1]);
          }
        } else {
          // FAKEMATCH(plus-minus-n)
          UNK_COORD(p)->x = PIXEL(1);
          UNK_COORD(p)->x -= (!(parent->flags & X_FLIP)) ? PIXEL(1) * 2 : 0;
          UNK_COORD(p)->y = 0;
          p->work[3] = ArcTan2(UNK_COORD(p)->x, 0);
          p->flags &= ~DISPLAY;
        }
      } else {
        if (parent->armFlags & SHOTLOID_ARM_UP) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      UpdateSpriteAnimation(p);
      p->angle = p->work[3] + 128;
      break;
    }
  }
}

// リコイルロッドで突かれたらゼロから離れる向きに吹き飛び, 壁か床か何かに当たったら倒れる, エレベーターのものは画面から離れたら消える
static void Shotloid_Mode7(Shotloid* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 len;
      Hitbox_SetDefs(&p->body, &sShotloidHitboxDefs[2]);
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 9));
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = p->pos.x - pZero2->pos.x;
      VELOCITY(p)->y = p->pos.y - (pZero2->pos.y + PIXEL(24));
      len = (VELOCITY(p)->x >> 8) * (VELOCITY(p)->x >> 8);
      len += (VELOCITY(p)->y >> 8) * (VELOCITY(p)->y >> 8);
      len = Sqrt(len) << 8;
      if (len != 0) {
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
        VELOCITY(p)->x *= 6;
        VELOCITY(p)->y *= 6;
      } else {
        VELOCITY(p)->x = PIXEL(6);
        VELOCITY(p)->y = 0;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      UpdateSpriteAnimation(p);
      if (Shotloid_MoveX(p, VELOCITY(p)->x) || ((p->body).status & BODY_STATUS_HIT)) {
        Shotloid_Death0(p);
        break;
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        Shotloid_Death0(p);
      }
      if (p->work[1] != 0 && Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// エレベーターから左右どちらかへ歩いて出て, 床が切れたら Mode5 で落ちる
static void Shotloid_Mode8(Shotloid* p) {
  switch (p->mode[2]) {
    case 0: {
      p->armFlags &= ~SHOTLOID_ARM_UP;
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 6));
      SET_FACING(p, p->toLeft ^ 1);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(1);
      VELOCITY(p)->x -= p->toLeft * PIXEL(2);
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!Shotloid_MoveX(p, VELOCITY(p)->x)) {
        bool32 step;
        step = FALSE;
        VELOCITY(p)->y += VELOCITY(p)->x;
        if (VELOCITY(p)->y > PIXEL(1)) {
          VELOCITY(p)->y -= PIXEL(1);
          step = TRUE;
        } else if (VELOCITY(p)->y < -PIXEL(1)) {
          VELOCITY(p)->y += PIXEL(1);
          step = TRUE;
        }
        if (step) {
          s8 fwd;
          p->work[2] %= 8;
          // FAKEMATCH(is-behind-temp): 後ろへ動いているか
          fwd = VELOCITY(p)->x > 0;
          if (IS_BEHIND(p, fwd)) {
            p->work[2]--;
          } else {
            p->work[2]++;
          }
          GotoSpriteAnimation(p, MOTION(OM142_SHOTLOID, 6), p->work[2], 1);
          UpdateSpriteAnimation(p);
        }
      }
      if (!Shotloid_StickToFloor(p, 1)) {
        p->entryStep = 2;
        p->mode[1] = 5, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 倒れたら判定を消して煙と破片を出し, アイテム, スコア, ディスクの判定をして消える (エレベーターから出てきたものは破片の飛び方が違う)
static void Shotloid_Death0(Shotloid* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  if (p->work[1] == 0) {
    FUN_080b7f70((Entity*)p, &c, (MotionID*)sShotloidMotions, 4);
  } else {
    FUN_080b7ffc((Entity*)p, &c, (MotionID*)sShotloidMotions, 4);
  }
  TryDropItem(4, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたら斬られた姿の破片を飛ばし, 宙にいれば落ちながら, 滑って 24 フレームで Death0 で倒れる
static void Shotloid_Death1(Shotloid* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = pZero2->pos.x - p->pos.x > 0;
      SetSpriteAnimation(p, MOTION(OM142_SHOTLOID, 10));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      // FAKEMATCH(plus-minus-n)
      c.x = PIXEL(0.375);
      c.x -= isRight * PIXEL(0.75);
      c.y = 0;
      if (!Shotloid_StickToFloor(p, 1)) {
        UNK_COORD(p)->y = 32;
        if (p->work[1] == 0) {
          FUN_080b84f4((Entity*)p, &p->pos, &c, 21, (MotionID*)&sShotloidMotions[4], 24);
        } else {
          FUN_080b857c((Entity*)p, &p->pos, &c, 21, (MotionID*)&sShotloidMotions[4], 24);
        }
      } else {
        UNK_COORD(p)->y = 0;
        if (p->work[1] == 0) {
          FUN_080b834c((Entity*)p, &p->pos, &c, 0, (MotionID*)&sShotloidMotions[4], 24);
        } else {
          FUN_080b83d4((Entity*)p, &p->pos, &c, 0, (MotionID*)&sShotloidMotions[4], 24);
        }
      }
      VELOCITY(p)->x = c.x / 4;
      VELOCITY(p)->y = 0;
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (UNK_COORD(p)->y != 0) {
        VELOCITY(p)->y += UNK_COORD(p)->y;
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        Shotloid_StickToFloor(p, VELOCITY(p)->y);
      }
      p->pos.x += VELOCITY(p)->x;
      if (--p->work[2] == 0) Shotloid_Death0(p);
      break;
    }
  }
}
