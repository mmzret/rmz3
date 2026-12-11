#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "player/zero_mode.h"
#include "progress.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/debris.h"
#include "world.h"

typedef struct PantheonFist {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, Element FX
  u8 entryStep;       // 0xB8, エレベーターから出てくる段階, 0: 着地待ち, 1: 歩いて出る, 2: 床の端から落ちる, 3: ふつう
  bool8 toLeft;       // 0xB9, エレベーターから左へ歩いて出る
  u8 unk_ba[10];      // 0xBA
} PantheonFist;
static_assert(sizeof(PantheonFist) == sizeof(Enemy));

typedef void (*PantheonFistFunc)(PantheonFist*);

void FUN_080b83d4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void FUN_080b84f4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void FUN_080b857c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

static void PantheonFist_Init(PantheonFist* p);
static void PantheonFist_Update(PantheonFist* p);
static void PantheonFist_Die(PantheonFist* p);

const EnemyRoutine gPantheonFistRoutine = {
    [ENTITY_INIT] = (void*)PantheonFist_Init,
    [ENTITY_UPDATE] = (void*)PantheonFist_Update,
    [ENTITY_DIE] = (void*)PantheonFist_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void nop_080953ac(PantheonFist* p);
static void PantheonFist_CheckRecoil(PantheonFist* p);
static void PantheonFist_WaitElement(PantheonFist* p);

static const PantheonFistFunc sPantheonFistUpdates1[9] = {
    PantheonFist_WaitElement,
    PantheonFist_CheckRecoil,
    PantheonFist_CheckRecoil,
    PantheonFist_CheckRecoil,
    PantheonFist_CheckRecoil,
    PantheonFist_CheckRecoil,
    PantheonFist_CheckRecoil,
    nop_080953ac,
    PantheonFist_CheckRecoil,
};

static void PantheonFist_Mode0(PantheonFist* p);
static void PantheonFist_Mode1(PantheonFist* p);
static void PantheonFist_Mode2(PantheonFist* p);
static void PantheonFist_Mode3(PantheonFist* p);
static void PantheonFist_Mode4(PantheonFist* p);
static void PantheonFist_Mode5(PantheonFist* p);
static void PantheonFist_Mode6(PantheonFist* p);
static void PantheonFist_Mode7(PantheonFist* p);
static void PantheonFist_Mode8(PantheonFist* p);

static const PantheonFistFunc sPantheonFistUpdates2[9] = {
    PantheonFist_Mode0,
    PantheonFist_Mode1,
    PantheonFist_Mode2,
    PantheonFist_Mode3,
    PantheonFist_Mode4,
    PantheonFist_Mode5,
    PantheonFist_Mode6,
    PantheonFist_Mode7,
    PantheonFist_Mode8,
};

static void PantheonFist_Death0(PantheonFist* p);
static void PantheonFist_Death1(PantheonFist* p);
static void PantheonFist_Mode7(PantheonFist* p);

static const PantheonFistFunc sPantheonFistDeads[3] = {
    PantheonFist_Death0,
    PantheonFist_Death1,
    PantheonFist_Mode7,
};

static const HitboxDef sPantheonFistHitboxDefs[6] = {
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
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(4), -PIXEL(15), PIXEL(19), PIXEL(31)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {-PIXEL(4), -PIXEL(15), PIXEL(19), PIXEL(31)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(22), -PIXEL(19), PIXEL(26), PIXEL(13)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(10), -PIXEL(13), PIXEL(22), PIXEL(19)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(4), -PIXEL(15), PIXEL(19), PIXEL(31)},
     },
};  // 0x08369FD4

static const Coords32 sPantheonFistElementCoord = {PIXEL(0), -PIXEL(8)};
static const u8 sPantheonFistInitModes[2] = {2, 0};

static const MotionID sPantheonFistMotions[4] = {
    MOTION(OM212_PANTHEON_FIST, 9),
    MOTION(OM212_PANTHEON_FIST, 10),
    MOTION(OM212_PANTHEON_FIST, 11),
    MOTION(OM212_PANTHEON_FIST, 7),
};  // 0x0836A06E

// 巨大エレベーターで, 左右どちらかへ歩いて出てくるパンテオンフィスト (work[0] = 1) を作る
PantheonFist* CreatePantheonFistInElevator(s32 x, s32 y, bool8 toLeft) {
  PantheonFist* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_FIST);
    p->work[0] = 1;
    p->pos.x = x;
    p->pos.y = y;
    p->toLeft = toLeft;
  }
  return p;
}

// 進む向きの前の足もとに床があるか
static bool8 PantheonFist_HasFloorAhead(PantheonFist* p, s32 dx) {
  s32 x = p->pos.x;
  x -= PIXEL(14);
  if (dx > 0) x += PIXEL(28);
  if (Collision_GetAttrAt(x, p->pos.y + PIXEL(10))) return TRUE;
  return FALSE;
}

// dy だけ下へ動かし, 床が PIXEL(8) 以内なら床に付けて TRUE を返す
static bool8 PantheonFist_StickToFloor(PantheonFist* p, s32 dy) {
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
static u8 PantheonFist_MoveX(PantheonFist* p, s32 dx) {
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

// 進む向きの前 (頭の高さ) に壁があれば, 左なら 1, 右なら 2 を返す
static u8 PantheonFist_CheckWallAhead(PantheonFist* p, s32 dx) {
  if (dx != 0) {
    if (dx < 0) {
      if (Collision_GetAttrAt(p->pos.x - PIXEL(14), p->pos.y - PIXEL(10))) return 1;
    } else {
      if (Collision_GetAttrAt(p->pos.x + PIXEL(14), p->pos.y - PIXEL(10))) return 2;
    }
  }
  return 0;
}

static void PantheonFist_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// 倒されたら, 斬られたか, リコイルロッドかで倒れ方を決める
static bool8 PantheonFist_TryKill(PantheonFist* p) {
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
static bool8 PantheonFist_UpdateFrozen(PantheonFist* p) {
  if (p->mode[1] != 7 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sPantheonFistUpdates1[p->mode[1]])(p);
          (sPantheonFistUpdates2[p->mode[1]])(p);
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
static void PantheonFist_ApplyElementHit(PantheonFist* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 7, p->mode[2] = 0;
    } else {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sPantheonFistElementCoord);
      if (p->elfx != NULL) p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

// エレベーターから出てくるもの (work[0] == 1) は work[1] で覚え, 当たり判定を付けて床に置き (エレベーターのものは落ちてくる), ゼロの方を向いて最初の更新をする
static void PantheonFist_Init(PantheonFist* p) {
  if (p->work[0] == 1) {
    p->work[0] = 0;
    p->work[1] = 1;
  } else {
    p->work[1] = 0;
  }
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sPantheonFistInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sPantheonFistHitboxDefs, 8, NULL);
  HitboxBody_SetOnHit(PantheonFist_OnHit, &p->body);
  p->elfx = NULL;
  if (p->work[1]) {
    p->entryStep = 0;
  } else {
    p->entryStep = 3;
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  }
  SET_FACING(p, p->pos.x < pZero2->pos.x);
  PantheonFist_Update(p);
}

// 倒されたかと属性攻撃を見て, 凍っていなければ mode[1] の判定と処理を呼ぶ
static void PantheonFist_Update(PantheonFist* p) {
  if (PantheonFist_TryKill(p)) return;
  PantheonFist_ApplyElementHit(p);
  if (PantheonFist_UpdateFrozen(p)) return;
  (sPantheonFistUpdates1[p->mode[1]])(p);
  (sPantheonFistUpdates2[p->mode[1]])(p);
}

// メットール化が有効なら (エレベーターから出てきたもの以外は) 消え, そうでなければモードに応じた倒れ方を呼ぶ
static void PantheonFist_Die(PantheonFist* p) {
  if (p->work[1] == 0 && IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sPantheonFistDeads[p->mode[1]])(p);
}

static void nop_080953ac(PantheonFist* _) {}

// リコイルロッドで突かれたら Mode7 に移る
static void PantheonFist_CheckRecoil(PantheonFist* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 7, p->mode[2] = 0;
}

// エフェクトが消えたら当たり判定を戻し, 凍っていなければ Mode1 に戻る, リコイルロッドで突かれたら Mode7 に移る
static void PantheonFist_WaitElement(PantheonFist* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sPantheonFistHitboxDefs[1]);
    if (!IsFrozen(p)) p->mode[1] = 1, p->mode[2] = 0;
  }
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 7, p->mode[2] = 0;
}

// 属性エフェクト中は止まり, 凍っていなければ落ちるだけ
static void PantheonFist_Mode0(PantheonFist* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 6));
      Hitbox_SetDefs(&p->body, &sPantheonFistHitboxDefs[2]);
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

// ゼロの方を向いて 30 フレーム立ち止まり, 前が壁でなく床があれば Mode3 で歩き出す, 足もとが無くなれば Mode2 で落ちる
static void PantheonFist_Mode1(PantheonFist* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonFistHitboxDefs[1]);
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool8 isRight;
      UpdateSpriteAnimation(p);
      isRight = p->pos.x < pZero2->pos.x;
      SET_FACING(p, isRight);
      if (--p->work[2] == 0) {
        // IDIOM(plus-minus-n)
        s32 dir = isRight * 2 - 1;
        if (PantheonFist_CheckWallAhead(p, dir) || !PantheonFist_HasFloorAhead(p, dir)) {
          p->work[2] = 16;
        } else {
          p->mode[1] = 3, p->mode[2] = 0;
        }
      }
      if (!PantheonFist_StickToFloor(p, 1)) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 落ちて床に着いたら着地のアニメを流し, エレベーターから出てきたばかりなら Mode8 で歩いて出る, そうでなければ Mode1 に移る
static void PantheonFist_Mode2(PantheonFist* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonFistHitboxDefs[1]);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 0));
      if (p->entryStep == 2) {
        // FAKEMATCH(plus-minus-n)
        p->pos.x -= PIXEL(0.5);
        p->pos.x += (p->flags & X_FLIP) ? PIXEL(0.5) * 2 : 0;
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 1));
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
      PantheonFist_StickToFloor(p, 1);
      break;
    }
  }
}

// ゼロの方へ歩き, 前 PIXEL(50) 以内に来たら Mode4 でパンチの構えに入る, 床が切れるか壁に当たれば Mode1 で立ち止まる
static void PantheonFist_Mode3(PantheonFist* p) {
  switch (p->mode[2]) {
    case 0: {
      bool32 isRight = p->pos.x < pZero2->pos.x;
      if (!PantheonFist_HasFloorAhead(p, isRight * PIXEL(1) - PIXEL(0.5))) {
        p->mode[1] = 1, p->mode[2] = 0;
        break;
      }
      Hitbox_SetDefs(&p->body, &sPantheonFistHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool8 isRight = p->pos.x < pZero2->pos.x;
      s32 dx;
      SET_FACING(p, isRight);
      if (pZero2->pos.x - p->pos.x >= -PIXEL(50) && pZero2->pos.x - p->pos.x < PIXEL(50)) p->mode[1] = 4, p->mode[2] = 0;
      // IDIOM(plus-minus-n)
      dx = isRight * PIXEL(1) - PIXEL(0.5);
      if (!PantheonFist_HasFloorAhead(p, dx) || PantheonFist_MoveX(p, dx)) p->mode[1] = 1, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      if (!PantheonFist_StickToFloor(p, 1)) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 16 フレーム構えてから Mode5 に移る
static void PantheonFist_Mode4(PantheonFist* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonFistHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 3));
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[1] = 5, p->mode[2] = 0;
      PantheonFist_StickToFloor(p, 1);
      break;
    }
  }
}

// 前へ加速しながら突進パンチを出し, ゼロに当たればゼロを吹き飛ばす, 床が切れるか壁に当たるか時間切れで Mode1 に戻る
static void PantheonFist_Mode5(PantheonFist* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_109);
      Hitbox_SetDefs(&p->body, &sPantheonFistHitboxDefs[3]);
      UNK_COORD(p)->x = 16;
      p->work[2] = Sqrt(PIXEL(5));
      VELOCITY(p)->x = p->work[2] * UNK_COORD(p)->x;
      if (!(p->flags & X_FLIP)) {
        VELOCITY(p)->x = -VELOCITY(p)->x;
      } else {
        UNK_COORD(p)->x = -UNK_COORD(p)->x;
      }
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (((pZero2->body).status & BODY_STATUS_WHITE) && ((p->body).status & BODY_STATUS_HIT) && p->work[2] > 16 && p->work[3] == 0) {
        PlaySound(SE_HANU_REFLECT);
        p->work[3] = 1;
        ZERO_B4(pZero2)->blown = TRUE;
        pZero2->mode[1] = ZERO_DAMAGED;
        pZero2->mode[2] = DAMAGED_START;
      }
      VELOCITY(p)->x += UNK_COORD(p)->x;
      p->work[2]--;
      if (p->work[2] % 4 == 0 && p->work[2] > 8) CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
      if (!PantheonFist_HasFloorAhead(p, VELOCITY(p)->x) || p->work[2] == 0 || PantheonFist_MoveX(p, VELOCITY(p)->x)) p->mode[1] = 1, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      if (!PantheonFist_StickToFloor(p, 1)) p->mode[1] = 2, p->mode[2] = 0;
      PantheonFist_StickToFloor(p, 1);
      break;
    }
  }
}

// パンチを引き戻すアニメを流して Mode1 に戻る
static void PantheonFist_Mode6(PantheonFist* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonFistHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 1, p->mode[2] = 0;
      PantheonFist_StickToFloor(p, 1);
      break;
    }
  }
}

// リコイルロッドで突かれたらゼロから離れる向きに吹き飛び, 壁か床か何かに当たったら倒れる, エレベーターのものは画面から離れたら消える
static void PantheonFist_Mode7(PantheonFist* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 len;
      Hitbox_SetDefs(&p->body, &sPantheonFistHitboxDefs[5]);
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 6));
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
      if (PantheonFist_MoveX(p, VELOCITY(p)->x) || ((p->body).status & BODY_STATUS_HIT)) {
        PantheonFist_Death0(p);
        break;
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        PantheonFist_Death0(p);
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

// エレベーターから左右どちらかへ歩いて出て, 床が切れたら Mode2 で落ちる
static void PantheonFist_Mode8(PantheonFist* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonFistHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 2));
      SET_FACING(p, p->toLeft ^ 1);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(0.5);
      VELOCITY(p)->x -= p->toLeft * PIXEL(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      PantheonFist_MoveX(p, VELOCITY(p)->x);
      UpdateSpriteAnimation(p);
      if (!PantheonFist_StickToFloor(p, 1)) {
        p->entryStep = 2;
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 倒れたら判定を消して煙と破片を出し, アイテム, スコア, ディスクの判定をして消える (エレベーターから出てきたものは破片の飛び方が違う)
static void PantheonFist_Death0(PantheonFist* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  if (p->work[1] == 0) {
    FUN_080b7f70((Entity*)p, &c, (MotionID*)sPantheonFistMotions, 3);
  } else {
    FUN_080b7ffc((Entity*)p, &c, (MotionID*)sPantheonFistMotions, 3);
  }
  TryDropItem(4, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたら斬られた姿の破片を飛ばし, 宙にいれば落ちながら, 滑って 24 フレームで Death0 で倒れる
static void PantheonFist_Death1(PantheonFist* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = pZero2->pos.x - p->pos.x > 0;
      SetSpriteAnimation(p, MOTION(OM212_PANTHEON_FIST, 8));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      // FAKEMATCH(plus-minus-n)
      c.x = PIXEL(0.375);
      c.x -= isRight * PIXEL(0.75);
      c.y = PIXEL(0.375);
      if (!PantheonFist_StickToFloor(p, 1)) {
        UNK_COORD(p)->y = 32;
        if (p->work[1] == 0) {
          FUN_080b84f4((Entity*)p, &p->pos, &c, 21, (MotionID*)&sPantheonFistMotions[3], 24);
        } else {
          FUN_080b857c((Entity*)p, &p->pos, &c, 21, (MotionID*)&sPantheonFistMotions[3], 24);
        }
      } else {
        UNK_COORD(p)->y = 0;
        if (p->work[1] == 0) {
          FUN_080b834c((Entity*)p, &p->pos, &c, 0, (MotionID*)&sPantheonFistMotions[3], 24);
        } else {
          FUN_080b83d4((Entity*)p, &p->pos, &c, 0, (MotionID*)&sPantheonFistMotions[3], 24);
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
        PantheonFist_StickToFloor(p, VELOCITY(p)->y);
      }
      p->pos.x += VELOCITY(p)->x;
      if (--p->work[2] == 0) PantheonFist_Death0(p);
      break;
    }
  }
}
