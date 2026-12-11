#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Deathlock {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, Element FX
  u8 landCount;       // 0xB8, 落ちて床に着いた回数 (数えるだけで使われない)
  u8 lostParts;       // 0xB9, 崩れて落ちた段の数 (0..5), 見た目と当たり判定が段ごとに変わる, 倒れたときは残りの段を破片にする
  u8 attackWait;      // 0xBA, がれきを吐いたあと次に吐けるまでのフレーム数
  bool8 slashed;      // 0xBB, 斬られて倒れた
  bool8 noReward;     // 0xBC, ベルトコンベアから落ちるなどして自滅した, アイテム, スコア, ディスクを出さない
  u8 unk_bd[7];       // 0xBD
} Deathlock;
static_assert(sizeof(Deathlock) == sizeof(Enemy));

typedef void (*DeathlockFunc)(Deathlock*);

void CreateDeathlockDebris(s32 x, s32 y, u8 tier, bool8 xflip);
void FUN_080b83d4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void FUN_080b857c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

static void Deathlock_Init(Deathlock* p);
static void Deathlock_Update(Deathlock* p);
static void Deathlock_Die(Deathlock* p);

const EnemyRoutine gDeathlockRoutine = {
    [ENTITY_INIT] = (EnemyFunc)Deathlock_Init,
    [ENTITY_UPDATE] = (EnemyFunc)Deathlock_Update,
    [ENTITY_DIE] = (EnemyFunc)Deathlock_Die,
    [ENTITY_DISAPPEAR] = (EnemyFunc)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void Deathlock_WaitElement(Deathlock* p);
static void Deathlock_CheckRecoil(Deathlock* p);
static void nop_0808d6f4(Deathlock* p);

static const DeathlockFunc sDeathlockUpdates1[8] = {
    Deathlock_WaitElement,
    Deathlock_CheckRecoil,
    Deathlock_CheckRecoil,
    nop_0808d6f4,
    Deathlock_CheckRecoil,
    nop_0808d6f4,
    nop_0808d6f4,
    nop_0808d6f4,
};

static void Deathlock_Mode0(Deathlock* p);
static void Deathlock_Mode1(Deathlock* p);
static void Deathlock_Mode2(Deathlock* p);
void Deathlock_Mode3(Deathlock* p);
static void Deathlock_Mode4(Deathlock* p);
static void Deathlock_Mode5(Deathlock* p);
static void Deathlock_Mode6(Deathlock* p);
static void Deathlock_Mode7(Deathlock* p);

static const DeathlockFunc sDeathlockUpdates2[8] = {
    Deathlock_Mode0,
    Deathlock_Mode1,
    Deathlock_Mode2,
    Deathlock_Mode3,
    Deathlock_Mode4,
    Deathlock_Mode5,
    Deathlock_Mode6,
    Deathlock_Mode7,
};

static void Deathlock_Death0(Deathlock* p);
static void Deathlock_Death1(Deathlock* p);
static void Deathlock_Death2(Deathlock* p);

static const DeathlockFunc sDeathlockDeads[4] = {
    Deathlock_Death0,
    Deathlock_Death1,
    Deathlock_Death2,
    Deathlock_Mode6,
};

static const HitboxDef sDeathlockHitboxDefs[15] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 1,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(14), PIXEL(34), PIXEL(33)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(1), -PIXEL(14), PIXEL(34), PIXEL(33)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(9), -PIXEL(24), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(8), PIXEL(34), PIXEL(19)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 1,
     range : {PIXEL(9), -PIXEL(24), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(1), -PIXEL(8), PIXEL(34), PIXEL(19)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(8), PIXEL(34), PIXEL(19)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(1), -PIXEL(8), PIXEL(34), PIXEL(19)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(4), -PIXEL(8), PIXEL(34), PIXEL(19)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(4), -PIXEL(8), PIXEL(34), PIXEL(19)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(8), -PIXEL(8), PIXEL(19), PIXEL(19)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(8), -PIXEL(8), PIXEL(19), PIXEL(19)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(14), PIXEL(34), PIXEL(33)},
     },
};  // 0x08369198

// 0x08369300
// 崩れた段の数ごとのモーション
static const MotionID sDeathlockPartMotions[6] = {
    MOTION(OM116_DEATHLOCK, 1),
    MOTION(OM116_DEATHLOCK, 4),
    MOTION(OM116_DEATHLOCK, 5),
    MOTION(OM116_DEATHLOCK, 6),
    MOTION(OM116_DEATHLOCK, 7),
    MOTION(OM116_DEATHLOCK, 8),
};

// 0x0836930C
// 崩れた段の数 (lostParts) ごとの当たり判定 (sDeathlockHitboxDefs の添字)
static const u8 sDeathlockPartHitboxes[6] = {2, 4, 8, 10, 10, 12};

static const Coords32 sDeathlockElementCoord = {PIXEL(0), -PIXEL(12)};  // 0x08369314

// 0x0836931C
// 崩れた段の数ごとの, 攻撃判定を持たない当たり判定 (属性エフェクト中, Mode0)
static const u8 sDeathlockPartHurtboxes[6] = {3, 6, 9, 11, 11, 13};

static const MotionID sDeathlockDebrisMotions[4] = {
    MOTION(OM116_DEATHLOCK, 17),
    MOTION(OM116_DEATHLOCK, 18),
    MOTION(OM116_DEATHLOCK, 19),
    MOTION(OM116_DEATHLOCK, 14),
};  // 0x08369322

// 種類 n のダスロックを (x, y) に作る
static void CreateDeathlock(s32 x, s32 y, u8 n) {
  Deathlock* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_DEATHLOCK);
    p->work[0] = n;
    p->pos.x = x, p->pos.y = y;
  }
}

// e の上から吐き出すがれきの塊 (work[0] == 9) を作る
static void CreateDeathlockJunk(Entity* e) {
  Deathlock* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_DEATHLOCK);
    p->work[0] = 9;
    p->owner = e;
  }
}

// dx だけ横に動かし, 前の端の 3 点で一番深くめり込んだ分だけ地形から押し出す, 左の壁に当たれば 1, 右なら 2 を返す
static u8 Deathlock_MoveX(Deathlock* p, s32 dx) {
  s32 n[3];
  s32 i, j, t;
  p->pos.x += dx;
  if (dx < 0) {
    n[0] = Collision_PushOutRight(p->pos.x - PIXEL(18), p->pos.y);
    n[1] = Collision_PushOutRight(p->pos.x - PIXEL(18), p->pos.y - PIXEL(15));
    n[2] = Collision_PushOutRight(p->pos.x - PIXEL(18), p->pos.y - PIXEL(30));
    for (i = 0; i < 2; i++) {
      for (j = i + 1; j < 3; j++) {
        if (n[i] < n[j]) {
          t = n[i];
          n[i] = n[j];
          n[j] = t;
        }
      }
    }
    if (n[0] > 0) {
      p->pos.x += n[0];
      return 1;
    }
  } else {
    n[0] = Collision_PushOutLeft(p->pos.x + PIXEL(18), p->pos.y);
    n[1] = Collision_PushOutLeft(p->pos.x + PIXEL(18), p->pos.y - PIXEL(15));
    n[2] = Collision_PushOutLeft(p->pos.x + PIXEL(18), p->pos.y - PIXEL(30));
    for (i = 0; i < 2; i++) {
      for (j = i + 1; j < 3; j++) {
        if (n[i] > n[j]) {
          t = n[i];
          n[i] = n[j];
          n[j] = t;
        }
      }
    }
    if (n[0] < 0) {
      p->pos.x += n[0];
      return 2;
    }
  }
  return 0;
}

// dy だけ縦に動かし, 左右の端で地形から押し出す, 天井に当たれば 1, 床なら 2 を返す
static u8 Deathlock_MoveY(Deathlock* p, s32 dy) {
  s32 n[2];
  p->pos.y += dy;
  if (dy < 0) {
    n[0] = Collision_PushOutDown(p->pos.x - PIXEL(18), p->pos.y - PIXEL(30));
    n[1] = Collision_PushOutDown(p->pos.x + PIXEL(18), p->pos.y - PIXEL(30));
    if (n[0] < n[1]) n[0] = n[1];
    if (n[0] > 0) {
      p->pos.y += n[0];
      return 1;
    }
  } else {
    n[0] = Collision_PushOutUp(p->pos.x - PIXEL(18), p->pos.y);
    n[1] = Collision_PushOutUp(p->pos.x + PIXEL(18), p->pos.y);
    if (n[0] > n[1]) n[0] = n[1];
    if (n[0] < 0) {
      p->pos.y += n[0];
      return 2;
    }
  }
  return 0;
}

static void Deathlock_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// 倒されたら, がれきか, 斬られたか, リコイルロッドかで倒れ方を決めて Die を呼ぶ
static bool8 Deathlock_TryKill(Deathlock* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if (p->work[0] == 9) {
      p->mode[1] = 0;
    } else if ((p->body).status & BODY_STATUS_SLASHED) {
      p->slashed = TRUE;
      p->mode[1] = 2;
    } else {
      p->slashed = FALSE;
      if ((p->body).status & BODY_STATUS_RECOILED) {
        p->mode[1] = 3;
      } else {
        p->mode[1] = 1;
      }
    }
    Deathlock_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 凍ったら 1 回だけ更新してから止め, 凍っている間もベルトコンベアには流される, 凍っている間にリコイルロッドで突かれたら動きを戻す
static bool8 Deathlock_UpdateFrozen(Deathlock* p) {
  if (p->mode[1] != 6 && p->work[0] != 9 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sDeathlockUpdates1[p->mode[1]])(p);
          (sDeathlockUpdates2[p->mode[1]])(p);
          if (p->mode[1] == 3) {
            Hitbox_SetDefs(&p->body, &sDeathlockHitboxDefs[sDeathlockPartHitboxes[p->lostParts]]);
            SetSpriteAnimation(p, sDeathlockPartMotions[p->lostParts]);
          }
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if (IsFrozen(p)) {
          s32 n = Collision_GetConveyorSpeedAt(p->pos.x - PIXEL(18), p->pos.y + PIXEL(4));
          if (n == 0) n = Collision_GetConveyorSpeedAt(p->pos.x + PIXEL(18), p->pos.y + PIXEL(4));
          if (n != 0) Deathlock_MoveX(p, n);
          if (p->mode[1] == 3) UNK_COORD(p)->x = p->pos.x;
          if (p->work[0] != 8 && p->mode[1] != 3 && ((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
            p->mode[3] = 0;
            return FALSE;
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

// 属性攻撃を受けたらエフェクトを付けて Mode0 に, リコイルロッドなら Mode6 に移る (シューターとがれきは除く)
static void Deathlock_ApplyElementHit(Deathlock* p) {
  if (!(p->work[0] == 8 || p->work[0] == 9) && p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 6, p->mode[2] = 0;
    } else {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sDeathlockElementCoord);
      if (p->elfx != NULL) p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

// 種類ごとのモードと HP (改造カードで増える) を決め, 床に置くかシューターから落ちてきた印を付けて最初の更新をする
static void Deathlock_Init(Deathlock* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->work[1] = 1;
  if (p->work[0] == 8) {
    p->mode[1] = 7;
    p->pos.y -= PIXEL(8);
  } else if (p->work[0] == 9) {
    p->mode[1] = 5;
  } else {
    p->mode[1] = 1;
  }
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] < 8) {
    if (FLAG(gSystemSaveData.flags, MOD_DEATHLOCK) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, sDeathlockHitboxDefs, 14, NULL);
    } else {
      INIT_BODY(p, sDeathlockHitboxDefs, 10, NULL);
    }
    HitboxBody_SetOnHit(Deathlock_OnHit, &p->body);
  } else if (p->work[0] == 9) {
    INIT_BODY(p, sDeathlockHitboxDefs, 4, NULL);
    HitboxBody_SetOnHit(Deathlock_OnHit, &p->body);
  }
  p->elfx = NULL;
  if (p->work[0] < 4) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  } else if (p->work[0] == 4 || p->work[0] == 5 || p->work[0] == 6 || p->work[0] == 7) {
    p->work[0] -= 4;
    p->work[1] = 1;
  }
  p->landCount = 0;
  p->lostParts = 0;
  p->attackWait = 0;
  p->noReward = FALSE;
  Deathlock_Update(p);
}

// アーマーエルフが有効ならシューター (work[0] == 8) 以外は消え, そうでなければ倒されたかと属性攻撃を見て mode[1] の処理を呼ぶ
static void Deathlock_Update(Deathlock* p) {
  if (p->work[0] != 8 && FLAG(gRunProgress.progress.flags, ARMOR_ELF_ENABLED)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (Deathlock_TryKill(p)) return;
  Deathlock_ApplyElementHit(p);
  if (Deathlock_UpdateFrozen(p)) return;
  (sDeathlockUpdates1[p->mode[1]])(p);
  (sDeathlockUpdates2[p->mode[1]])(p);
}

static void Deathlock_Die(Deathlock* p) { (sDeathlockDeads[p->mode[1]])(p); }

static void nop_0808d6f4(Deathlock* _) {}

// エフェクトが消えたら当たり判定を戻し, 凍っていなければ Mode2 に移る, リコイルロッドで突かれたら Mode6 に移る
static void Deathlock_WaitElement(Deathlock* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sDeathlockHitboxDefs[sDeathlockPartHitboxes[p->lostParts]]);
    if (!IsFrozen(p)) p->mode[1] = 2, p->mode[2] = 0;
  }
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 6, p->mode[2] = 0;
}

// リコイルロッドで突かれたら Mode6 に移る
static void Deathlock_CheckRecoil(Deathlock* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 6, p->mode[2] = 0;
}

// 属性エフェクト中や凍っている間は止まって落ちるだけ, ベルトコンベアには流され, コンベアの無い床に着くと自滅する
static void Deathlock_Mode0(Deathlock* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, sDeathlockPartMotions[p->lostParts]);
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sDeathlockHitboxDefs[sDeathlockPartHurtboxes[p->lostParts]]);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n = Collision_GetConveyorSpeedAt(p->pos.x - PIXEL(18), p->pos.y + PIXEL(4));
      if (n == 0) n = Collision_GetConveyorSpeedAt(p->pos.x + PIXEL(18), p->pos.y + PIXEL(4));
      if (n != 0) Deathlock_MoveX(p, n);
      if (!IsFrozen(p)) {
        if (!Deathlock_MoveY(p, 1)) {
          VELOCITY(p)->y += PIXEL(0.25);
          if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
          p->pos.y += VELOCITY(p)->y;
          Deathlock_MoveY(p, 1);
        } else {
          VELOCITY(p)->y = 0;
          if (p->work[1] != 0 && n == 0) {
            p->slashed = FALSE;
            p->noReward = TRUE;
            SET_ENEMY_ROUTINE(p, ENTITY_DIE);
            p->mode[1] = 1;
          }
        }
      }
      break;
    }
  }
}

// ベルトコンベアに乗って流され, 壁に押し付けられたら Mode3 に, 足もとが無くなれば Mode2 に移る, 崩れていない種類 0, 1 は近くのゼロにがれきを吐く (Mode4)
static void Deathlock_Mode1(Deathlock* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sDeathlockHitboxDefs[sDeathlockPartHitboxes[p->lostParts]]);
      if (p->work[0] == 0 || p->work[0] == 2) {
        SET_FACING(p, FALSE);
      } else {
        SET_FACING(p, TRUE);
      }
      if (p->lostParts != 0) {
        SetSpriteAnimation(p, sDeathlockPartMotions[p->lostParts]);
      } else if (p->work[0] == 0 || p->work[0] == 1) {
        SetSpriteAnimation(p, MOTION(OM116_DEATHLOCK, 2));
      } else {
        SetSpriteAnimation(p, MOTION(OM116_DEATHLOCK, 1));
      }
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n = Collision_GetConveyorSpeedAt(p->pos.x - PIXEL(18), p->pos.y + PIXEL(4));
      if (n == 0) n = Collision_GetConveyorSpeedAt(p->pos.x + PIXEL(18), p->pos.y + PIXEL(4));
      if (n != 0) {
        if (Deathlock_MoveX(p, n)) p->mode[1] = 3, p->mode[2] = 0;
        UpdateSpriteAnimation(p);
      }
      if (!Deathlock_MoveY(p, 1)) p->mode[1] = 2, p->mode[2] = 0;
      if (p->attackWait != 0) {
        p->attackWait--;
      } else if (p->lostParts == 0 && (p->work[0] == 0 || p->work[0] == 1) && (pZero2->pos.x - p->pos.x >= -PIXEL(72) && pZero2->pos.x - p->pos.x < PIXEL(72)) && (pZero2->pos.y - p->pos.y >= -PIXEL(32) && pZero2->pos.y - p->pos.y < PIXEL(32))) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 落ちて床に着いたら Mode1 に戻る, コンベアの無い床に着くと自滅し, 画面から離れたら消える
static void Deathlock_Mode2(Deathlock* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sDeathlockHitboxDefs[sDeathlockPartHitboxes[p->lostParts]]);
      VELOCITY(p)->y = 0;
      if (p->lostParts != 0) {
        SetSpriteAnimation(p, sDeathlockPartMotions[p->lostParts]);
      } else {
        SetSpriteAnimation(p, MOTION(OM116_DEATHLOCK, 0));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Deathlock_MoveY(p, VELOCITY(p)->y)) {
        s32 n;
        p->landCount++;
        n = Collision_GetConveyorSpeedAt(p->pos.x - PIXEL(18), p->pos.y + PIXEL(4));
        if (n == 0) n = Collision_GetConveyorSpeedAt(p->pos.x + PIXEL(18), p->pos.y + PIXEL(4));
        if (n != 0) {
          p->mode[1] = 1, p->mode[2] = 0;
        } else {
          p->slashed = FALSE;
          p->noReward = TRUE;
          SET_ENEMY_ROUTINE(p, ENTITY_DIE);
          p->mode[1] = 1;
        }
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// ベルトコンベアで壁に押し付けられている間は震えて煙を出し, 一定時間ごとに 1 段ずつ崩れ落ちる, 6 段崩れたら消える
void Deathlock_Mode3(Deathlock* p) {
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->x = p->pos.x;
      SetSpriteAnimation(p, sDeathlockPartMotions[p->lostParts]);
      if (p->lostParts == 0) {
        p->work[2] = 8;
      } else {
        p->work[2] = 24;
      }
      Hitbox_SetDefs(&p->body, &sDeathlockHitboxDefs[sDeathlockPartHitboxes[p->lostParts]]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n = Collision_GetConveyorSpeedAt(p->pos.x - PIXEL(18), p->pos.y + PIXEL(4));
      if (n == 0) n = Collision_GetConveyorSpeedAt(p->pos.x + PIXEL(18), p->pos.y + PIXEL(4));
      p->pos.x = UNK_COORD(p)->x;
      if (n == 0 || !Deathlock_MoveX(p, n)) {
        p->mode[1] = 1, p->mode[2] = 0;
      } else {
        // IDIOM(plus-minus-n)
        p->pos.x += JITTER(gRng, PIXEL(2));
      }
      if (p->work[2] % 7 == 0) {
        Coords32 c;
        // FAKEMATCH(plus-minus-n)
        s32 x = p->pos.x - PIXEL(16);
        c.x = RANDOM(gRng) % PIXEL(32) + x;
        // FAKEMATCH(plus-minus-n)
        c.y = p->pos.y - PIXEL(16);
        c.y += RANDOM(gRng) % PIXEL(32);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
      }
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        PlaySound(SE_UNK_56);
        CreateDeathlockDebris(p->pos.x, p->pos.y, p->lostParts, (p->flags & X_FLIP) != 0);
        p->lostParts++;
        p->mode[2] = 0;
        if (p->lostParts > 5) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// がれきを吐き出して少し待ってから Mode1 に戻る, ベルトコンベアで壁に押し付けられたら Mode3 に, 足もとが無くなれば Mode2 に移り, 画面から離れたら消える
static void Deathlock_Mode4(Deathlock* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 24;
      SetSpriteAnimation(p, MOTION(OM116_DEATHLOCK, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        CreateDeathlockJunk((Entity*)p);
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM116_DEATHLOCK, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->attackWait = 32;
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
  n = Collision_GetConveyorSpeedAt(p->pos.x - PIXEL(18), p->pos.y + PIXEL(4));
  if (n == 0) n = Collision_GetConveyorSpeedAt(p->pos.x + PIXEL(18), p->pos.y + PIXEL(4));
  if (n != 0 && Deathlock_MoveX(p, n)) p->mode[1] = 3, p->mode[2] = 0;
  if (!Deathlock_MoveY(p, 1)) p->mode[1] = 2, p->mode[2] = 0;
  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// がれき (work[0] == 9) として, 吐き出した本体の上へ揺れながらせり上がってからゼロの方へ放物線を描いて飛び, 地形に当たると割れる
static void Deathlock_Mode5(Deathlock* p) {
  Entity* parent = p->owner;
  if (parent != NULL && parent->mode[0] > ENTITY_UPDATE) {
    parent = NULL;
    p->owner = NULL;
  }
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_106);
      Hitbox_SetDefs(&p->body, &sDeathlockHitboxDefs[1]);
      p->renderPrio = 25;
      UNK_COORD(p)->y = -PIXEL(28);
      p->work[2] = 32;
      SetSpriteAnimation(p, MOTION(OM116_DEATHLOCK, 16));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 x = parent->pos.x - PIXEL(2);
      p->pos.x = x + RANDOM(gRng) % PIXEL(4);
      p->pos.y = parent->pos.y + UNK_COORD(p)->y;
      UNK_COORD(p)->y -= 128;
      if (--p->work[2] == 0 || parent == NULL) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sDeathlockHitboxDefs[0]);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(2);
      VELOCITY(p)->x += (p->pos.x < pZero2->pos.x) ? PIXEL(2) * 2 : 0;
      p->work[2] = Sqrt(384);
      VELOCITY(p)->y = p->work[2] * -64;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        p->noReward = TRUE;
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 0;
      }
      break;
    }
  }
}

// リコイルロッドで突かれたらゼロから離れる向きに吹き飛び, 壁か床か何かに当たったら倒れる, 画面から離れたら消える
static void Deathlock_Mode6(Deathlock* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 len;
      SetSpriteAnimation(p, sDeathlockPartMotions[p->lostParts]);
      Hitbox_SetDefs(&p->body, &sDeathlockHitboxDefs[sDeathlockPartHitboxes[p->lostParts]]);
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
      if (Deathlock_MoveX(p, VELOCITY(p)->x) || ((p->body).status & BODY_STATUS_HIT)) {
        p->slashed = FALSE;
        Deathlock_Death1(p);
        break;
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Deathlock_MoveY(p, VELOCITY(p)->y)) {
        p->slashed = FALSE;
        Deathlock_Death1(p);
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// シューター (work[0] == 8) として, 192 フレームごとにゼロの側を向いたダスロックを下に落とす
static void Deathlock_Mode7(Deathlock* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 64;
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM118_LEVER_SWITCH_RED, 0));
      p->renderPrio = 23;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->work[2] = 192;
        if (p->pos.x < pZero2->pos.x) {
          CreateDeathlock(p->pos.x, p->pos.y + PIXEL(23), p->work[3] == 1 ? 5 : 7);
        } else {
          CreateDeathlock(p->pos.x, p->pos.y + PIXEL(23), p->work[3] == 1 ? 4 : 6);
        }
        p->work[3]++;
        p->work[3] %= 3;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// がれきが落ちて割れたら判定を消し, 煙と破片を出して消える
static void Deathlock_Death0(Deathlock* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sDeathlockDebrisMotions, 3);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 倒れたら判定を消して煙を出し, 斬られていなければ残った段を崩して, アイテム, スコア, ディスクの判定をして消える
static void Deathlock_Death1(Deathlock* p) {
  Coords32 c;
  s32 i;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  if (!p->slashed) {
    for (i = p->lostParts; i < 6; i++) CreateDeathlockDebris(p->pos.x, p->pos.y, i, (p->flags & X_FLIP) != 0);
  }
  if (!p->noReward) {
    if (p->work[0] != 9) TryDropItem(0, &p->pos);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
  }
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたら残った段を崩して斬られた姿の破片を飛ばし, 宙にいれば落ちながら, 24 フレームか地形に当たったところで Death1 で倒れる
static void Deathlock_Death2(Deathlock* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      s32 i;
      bool32 isRight;
      for (i = p->lostParts; i < 6; i++) CreateDeathlockDebris(p->pos.x, p->pos.y, i, (p->flags & X_FLIP) != 0);
      isRight = pZero2->pos.x - p->pos.x > 0;
      p->pos.x -= isRight * PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM116_DEATHLOCK, 15));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      p->work[3] = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(4)) >= 0;
      // FAKEMATCH(plus-minus-n)
      c.x = PIXEL(0.375);
      c.x -= isRight * PIXEL(0.75);
      c.y = PIXEL(0.375);
      if (p->work[3]) {
        FUN_080b857c((Entity*)p, &p->pos, &c, 32, (MotionID*)&sDeathlockDebrisMotions[3], 24);
        VELOCITY(p)->y = 0;
      } else {
        FUN_080b83d4((Entity*)p, &p->pos, &c, 0, (MotionID*)&sDeathlockDebrisMotions[3], 24);
      }
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3]) {
        VELOCITY(p)->y += 21;
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
      }
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[3]) {
        if (p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.x)) Deathlock_Death1(p);
      } else if (p->work[2] == 0) {
        Deathlock_Death1(p);
      }
      break;
    }
  }
}
