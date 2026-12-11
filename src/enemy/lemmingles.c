#include "element.h"
#include "enemy.h"
#include "enemy/lemmingles_nest.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/debris.h"
#include "world.h"

typedef struct EnemyLemmingles {
  HITBOX_ENTITY_HDR;
  // props (16bytes, offset: 0xB4..)
  Entity* elfx;  // 0xB4, 属性攻撃を受けたときのエフェクト
  s32 nestX;     // 0xB8, 出てきた巣の x, ここから PIXEL(240) より離れたら振り返る
  bool8 armed;   // 0xBC, ゼロが前にいないときに立ち, ゼロに近づいたときに下ろして Mode3 に移る
  u8 snapDelay;  // 0xBD, 0 になるまで床の高さに合わせない
  u8 unk_be[6];  // 0xBE
} EnemyLemmingles;
static_assert(sizeof(EnemyLemmingles) == sizeof(Enemy));

typedef void (*EnemyLemminglesFunc)(EnemyLemmingles*);

void FUN_080b84f4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

static void Lemmingles_Init(EnemyLemmingles* p);
void Lemmingles_Update(EnemyLemmingles* p);
void Lemmingles_Die(EnemyLemmingles* p);

const EnemyRoutine gLemminglesRoutine = {
    [ENTITY_INIT] = (EnemyFunc)Lemmingles_Init,
    [ENTITY_UPDATE] = (EnemyFunc)Lemmingles_Update,
    [ENTITY_DIE] = (EnemyFunc)Lemmingles_Die,
    [ENTITY_DISAPPEAR] = (EnemyFunc)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

void CreateLemmingles(Entity* e, u8 kind1, u8 kind2, u8 kind3) {
  EnemyLemmingles* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_LEMMINGLES);
    p->pos.x = e->pos.x;
    p->pos.y = e->pos.y;
    p->owner = (void*)e;
    p->work[0] = kind1;
    p->work[1] = kind3;
    p->work[2] = kind2;
    p->nestX = e->pos.x;
  }
}

// 0x0806E600
static void Lemmingles_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) { return; }

void Lemmingles_WaitElfx(EnemyLemmingles* p);
void Lemmingles_CheckRecoil(EnemyLemmingles* p);
void nop_0806e96c(EnemyLemmingles* p);

static const EnemyLemminglesFunc sLemminglesUpdates1[7] = {
    Lemmingles_WaitElfx,
    Lemmingles_CheckRecoil,
    Lemmingles_CheckRecoil,
    Lemmingles_CheckRecoil,
    Lemmingles_CheckRecoil,
    Lemmingles_CheckRecoil,
    nop_0806e96c,
};

void Lemmingles_Mode0(EnemyLemmingles* p);
void Lemmingles_Mode1(EnemyLemmingles* p);
void Lemmingles_Mode2(EnemyLemmingles* p);
void Lemmingles_Mode3(EnemyLemmingles* p);
void Lemmingles_Mode4(EnemyLemmingles* p);
void Lemmingles_Mode5(EnemyLemmingles* p);
void Lemmingles_Mode6(EnemyLemmingles* p);

static const EnemyLemminglesFunc sLemminglesUpdates2[7] = {
    Lemmingles_Mode0,
    Lemmingles_Mode1,
    Lemmingles_Mode2,
    Lemmingles_Mode3,
    Lemmingles_Mode4,
    Lemmingles_Mode5,
    Lemmingles_Mode6,
};

void Lemmingles_Death0(EnemyLemmingles* p);
void Lemmingles_Death1(EnemyLemmingles* p);
void Lemmingles_Mode6(EnemyLemmingles* p);

static const EnemyLemminglesFunc sLemminglesDeads[3] = {
    Lemmingles_Death0,
    Lemmingles_Death1,
    Lemmingles_Mode6,
};

static const HitboxDef sLemminglesHitboxDefs[7] = {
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
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(7), PIXEL(24), PIXEL(15)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(7), PIXEL(24), PIXEL(15)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(7), PIXEL(24), PIXEL(15)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(7), PIXEL(24), PIXEL(15)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(7), PIXEL(24), PIXEL(15)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(7), PIXEL(24), PIXEL(15)},
     },
};  // 0x0836686C

static const Coords32 sLemminglesElementCoord = {PIXEL(0), -PIXEL(8)};
static const u8 sLemminglesInitModes[4] = {1, 1, 1, 1};

static const MotionID sLemminglesMotions[4] = {
    MOTION(OM029_LEMMINGLES, 1),
    MOTION(OM029_LEMMINGLES, 0),
    MOTION(OM029_LEMMINGLES, 3),
    MOTION(OM029_LEMMINGLES, 2),
};  // 0x08366920

// リコイルロッドで突かれたとき, work[0] で引く
static const MotionID sLemminglesRecoilMotions[4] = {
    MOTION(OM029_LEMMINGLES, 1),
    MOTION(OM029_LEMMINGLES, 5),
    MOTION(OM029_LEMMINGLES, 3),
    MOTION(OM029_LEMMINGLES, 11),
};

static const MotionID sLemminglesDebrisMotions[3] = {
    MOTION(OM029_LEMMINGLES, 22),
    MOTION(OM029_LEMMINGLES, 23),
    MOTION(OM029_LEMMINGLES, 24),
};

// 斬られたときの片割れ, [1] は種類 1 と 3
static const MotionID sLemminglesSlashedMotions[2] = {
    MOTION(OM029_LEMMINGLES, 19),
    MOTION(OM029_LEMMINGLES, 17),
};

// 倒されたら巣の生存ビットを落とし, 倒され方に応じた Die に移る
bool8 Lemmingles_TryKill(EnemyLemmingles* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    LemminglesNest* nest = (LemminglesNest*)p->owner;
    if (nest != NULL) nest->children &= ~NEST_ALIVE(p->work[1]);
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 2;
    } else {
      p->mode[1] = 0;
    }
    Lemmingles_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 凍ったら 1 回だけ更新してから止める, 凍っている間にリコイルロッドで突かれたら動きを戻す
bool8 Lemmingles_UpdateFrozen(EnemyLemmingles* p) {
  if (p->mode[1] != 6 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sLemminglesUpdates1[p->mode[1]])(p);
          (sLemminglesUpdates2[p->mode[1]])(p);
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

// 属性攻撃を受けたらエフェクトを付けて Mode0 に, リコイルロッドなら Mode6 に移る
void Lemmingles_ApplyElementHit(EnemyLemmingles* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 6, p->mode[2] = 0;
    } else {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sLemminglesElementCoord);
      if (p->elfx != NULL) p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

// 改造カードと種類で HP を決めて当たり判定を付け, 種類ごとのモードから始める
static void Lemmingles_Init(EnemyLemmingles* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sLemminglesInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (FLAG(gSystemSaveData.flags, MOD_LEMMINGLES) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sLemminglesHitboxDefs, p->work[0] < 2 ? 8 : 12, NULL);
  } else {
    INIT_BODY(p, sLemminglesHitboxDefs, p->work[0] < 2 ? 4 : 8, NULL);
  }
  HitboxBody_SetOnHit(Lemmingles_OnHit, &p->body);
  p->elfx = NULL;
  p->armed = 1;
  Lemmingles_Update(p);
}

// 画面から遠いかキーナイト系のエルフかメットール化で消え, そうでなければ倒されたか, 属性攻撃を受けたか, 凍っているかを見てから mode[1] の処理を呼ぶ
void Lemmingles_Update(EnemyLemmingles* p) {
  LemminglesNest* nest = (LemminglesNest*)p->owner;
  if (nest != NULL && nest->mode[0] > ENTITY_UPDATE) p->owner = NULL;
  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96) || FLAG(gRunProgress.progress.flags, ARMOR_ELF_ENABLED) || IS_METTAUR) {
    if (nest != NULL) nest->children &= ~NEST_ALIVE(p->work[1]);
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (Lemmingles_TryKill(p)) return;
  Lemmingles_ApplyElementHit(p);
  if (Lemmingles_UpdateFrozen(p)) return;
  (sLemminglesUpdates1[p->mode[1]])(p);
  (sLemminglesUpdates2[p->mode[1]])(p);
}

// メットール化が有効なら消え, そうでなければモードに応じた倒れ方を呼ぶ
void Lemmingles_Die(EnemyLemmingles* p) {
  if (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sLemminglesDeads[p->mode[1]])(p);
}

void nop_0806e96c(EnemyLemmingles* _) {}

// リコイルロッドで突かれたら Mode6 に移る
void Lemmingles_CheckRecoil(EnemyLemmingles* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 6, p->mode[2] = 0;
  }
}

// エフェクトが消えたら当たり判定を戻し, 凍っていなければ Mode1 に戻る
void Lemmingles_WaitElfx(EnemyLemmingles* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, p->work[0] > 1 ? &sLemminglesHitboxDefs[3] : &sLemminglesHitboxDefs[1]);
    if (!IsFrozen(p)) {
      p->mode[1] = 1, p->mode[2] = 1;
      p->snapDelay = 0;
    }
  }
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 6, p->mode[2] = 0;
  }
}

// 属性攻撃で固まっている間, 凍っていなければ床まで落ちる
void Lemmingles_Mode0(EnemyLemmingles* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      VELOCITY(p)->x = 0;
      Hitbox_SetDefs(&p->body, &sLemminglesHitboxDefs[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!IsFrozen(p)) {
        s32 dy;
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
        dy = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (dy < 0) {
          VELOCITY(p)->y = 0;
          p->pos.y += dy;
        }
      }
      break;
    }
  }
}

// 巣の近くを歩き回り, 巣から離れすぎるか壁に当たると振り返る, ゼロに近づくと Mode3 へ, 床がなければ Mode2 へ, 巣の入り口に戻ったら消えて巣に知らせる
// 保留: 向きの真偽を作ってから別の条件で分ける 4 か所で, 原典は近い方へ beq で飛んで遠い方へ b で飛ぶ (こちらは遠い方へ bne で飛ぶ), 範囲外で離れていくときは turn を立てずに直接反転へ飛ぶ, 三項演算子 / if を入れ子にする / == FALSE / return で抜けるのは試済
// 残差: 範囲外で離れていくときに原典は turn を立てずに反転へ直接飛ぶ (turn = TRUE が合流のあとの if で読まれず飛び先がつなぎ替わる), レジスタは原典が floorY r5 / nest r6 / turn r7
// 試済: turn を bool32, 条件を三項演算子 1 つに, 宣言の順, dx と b を関数スコープで巣の処理と共有, goto で反転へ飛ぶ (命令数は一致するが割り当てが合わず差 46 行), ゼロとの距離は変数に受けず式のまま判定すると近づく
NON_MATCH void Lemmingles_Mode1(EnemyLemmingles* p) {
#ifdef NONMATCHING_C
  LemminglesNest* nest = (LemminglesNest*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->snapDelay = 8;
      SET_FACING(p, p->work[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Hitbox_SetDefs(&p->body, p->work[0] > 1 ? &sLemminglesHitboxDefs[3] : &sLemminglesHitboxDefs[1]);
      {
        // FAKEMATCH(plus-minus-n)
        VELOCITY(p)->x = -PIXEL(2.25);
        VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(2.25) * 2 : 0;
      }
      SetSpriteAnimation(p, sLemminglesMotions[p->work[0]]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      s32 floorY, dx, x;
      bool8 turn, b;
      p->pos.x += VELOCITY(p)->x;
      floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
      turn = FALSE;
      dx = p->pos.x - p->nestX;
      if (!(dx >= -PIXEL(240) && dx <= PIXEL(240))) {
        b = dx > 0;
        if (VELOCITY(p)->x < 0) {
          if (!b) turn = TRUE;
        } else {
          if (b) turn = TRUE;
        }
      }
      if (!turn) {
        x = p->pos.x - PIXEL(10);
        if (p->flags & X_FLIP) x = p->pos.x + PIXEL(10);
        if (Collision_GetAttrAt(x, p->pos.y - PIXEL(8))) turn = TRUE;
      }
      if (turn) {
        VELOCITY(p)->x = -VELOCITY(p)->x;
        SET_FACING(p, !(p->flags & X_FLIP));
      }
      if (pZero2->pos.x - p->pos.x >= -PIXEL(48) && pZero2->pos.x - p->pos.x < PIXEL(48)) {
        b = p->pos.x < pZero2->pos.x;
        if (VELOCITY(p)->x < 0 ? b == FALSE : b) {
          if (p->armed) {
            p->armed = FALSE;
            p->mode[1] = 3, p->mode[2] = 0;
          }
        } else {
          p->armed = TRUE;
        }
      } else {
        p->armed = TRUE;
      }
      if (floorY - p->pos.y >= PIXEL(10)) {
        p->mode[1] = 2, p->mode[2] = 0;
      } else if (p->snapDelay == 0) {
        p->pos.y = floorY;
      } else {
        p->snapDelay--;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (nest != NULL) {
    s32 dx = nest->pos.x - p->pos.x;
    // FAKEMATCH(is-behind-temp): 自分が巣の前にいるか
    bool8 b = dx > 0;
    if (nest->flags & X_FLIP) {
      if (b) return;
    } else {
      if (!b) return;
    }
    b = VELOCITY(p)->x > 0;
    if (nest->flags & X_FLIP) {
      if (b) return;
    } else {
      if (!b) return;
    }
    if (p->pos.y <= nest->pos.y && p->pos.y > nest->pos.y - PIXEL(24) && (dx >= -PIXEL(2.75) && dx < PIXEL(2.75))) {
      nest->children |= NEST_RETURNED(p->work[1]);
      nest->children |= NEST_B8(p->work[1]);
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    }
  }
#else
  INCFUNC("asm/func/Lemmingles_Mode1.inc");
#endif
}

// 跳んで落ち, 壁で止まりながら着地したら Mode5 に移る, トゲに落ちたら倒れる
void Lemmingles_Mode2(EnemyLemmingles* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 1) SetSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 7));
      if (p->work[0] == 3) SetSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 13));
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[0] == 1 || p->work[0] == 3) UpdateSpriteAnimation(p);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(4), p->pos.y);
        if (n < 0) p->pos.x += n;
      } else {
        n = Collision_PushOutRight(p->pos.x - PIXEL(4), p->pos.y);
        if (n > 0) p->pos.x += n;
      }
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        if (GetTileAttr(p->pos.x, p->pos.y) & TATTR_SPIKE) {
          LemminglesNest* nest = (LemminglesNest*)p->owner;
          if (nest != NULL) nest->children &= ~NEST_ALIVE(p->work[1]);
          SET_ENEMY_ROUTINE(p, ENTITY_DIE);
          p->mode[1] = 0;
        } else {
          p->pos.y += n;
          p->mode[1] = 5, p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

// ゼロに近づいたら 18 フレーム構え, 種類 1 と 3 は Mode4 で跳びかかり, ほかは Mode1 に戻る
void Lemmingles_Mode3(EnemyLemmingles* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 1) SetSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 4));
      if (p->work[0] == 3) SetSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 10));
      p->work[3] = Collision_GetAttrAt(p->pos.x, p->pos.y);
      p->work[2] = 18;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        if (p->work[0] == 1 || p->work[0] == 3) {
          p->mode[1] = 4, p->mode[2] = 0;
        } else {
          p->mode[1] = 1, p->mode[2] = 1;
          if (p->work[3] == 0) p->snapDelay = 0;
        }
      }
      break;
    }
  }
}

// 種類 1 と 3 が横の速さを落として跳び上がり, 落ち始めたら Mode2 に移る, 壁の中から跳んだときは抜けるまで天井と壁を見ない
void Lemmingles_Mode4(EnemyLemmingles* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 1) {
        SetSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 5));
      } else {
        SetSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 11));
      }
      p->work[2] = 0;
      VELOCITY(p)->y = -PIXEL(5.61);
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.813));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (++p->work[2] == 18) {
        if (p->work[0] == 1) {
          SetSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 6));
        } else {
          SetSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 12));
        }
      }
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] == 0) {
        n = Collision_PushOutDown(p->pos.x, p->pos.y);
        if (n > 0) p->pos.y += n;
      }
      p->pos.x += VELOCITY(p)->x;
      if (p->work[3] == 0) {
        if (VELOCITY(p)->x > 0) {
          n = Collision_PushOutLeft(p->pos.x, p->pos.y);
          if (n < 0) p->pos.x += n;
        } else {
          n = Collision_PushOutRight(p->pos.x, p->pos.y);
          if (n > 0) p->pos.x += n;
        }
      }
      if (VELOCITY(p)->y > 0) p->mode[1] = 2, p->mode[2] = 0;
      if (p->work[3] != 0) p->work[3] = Collision_GetAttrAt(p->pos.x, p->pos.y);
      break;
    }
  }
}

// 種類 1 と 3 が 8 フレーム構えてから 16 フレーム戻りのアニメを流し, Mode1 に戻る
void Lemmingles_Mode5(EnemyLemmingles* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 8;
      if (p->work[0] == 1) SetSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 8));
      if (p->work[0] == 3) SetSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 14));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      if (p->work[0] == 1 || p->work[0] == 3) UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 16;
      if (p->work[0] == 1) GotoSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 9), 1, 8);
      if (p->work[0] == 3) GotoSpriteAnimation(p, MOTION(OM029_LEMMINGLES, 15), 1, 8);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[0] == 1 || p->work[0] == 3) UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1] = 1, p->mode[2] = 1;
        p->snapDelay = 0;
      }
      break;
    }
  }
}

// リコイルロッドで突かれて, ゼロと反対の向きへ飛ばされ, 壁か床に当たるか何かに当てたら倒れる
void Lemmingles_Mode6(EnemyLemmingles* p) {
  s32 dx, y, dy, n;
  switch (p->mode[2]) {
    case 0: {
      LemminglesNest* nest = (LemminglesNest*)p->owner;
      if (nest != NULL) nest->children &= ~NEST_ALIVE(p->work[1]);
      Hitbox_SetDefs(&p->body, p->work[0] > 1 ? &sLemminglesHitboxDefs[6] : &sLemminglesHitboxDefs[5]);
      SetSpriteAnimation(p, sLemminglesRecoilMotions[p->work[0]]);
      VELOCITY(p)->x = dx = p->pos.x - pZero2->pos.x;
      y = p->pos.y - PIXEL(24);
      VELOCITY(p)->y = dy = y - pZero2->pos.y;
      n = (dx >> 8) * (dx >> 8);
      n += (dy >> 8) * (dy >> 8);
      n = Sqrt(n) << 8;
      if (n != 0) {
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = (VELOCITY(p)->x * PIXEL(1)) / n;
        VELOCITY(p)->y = (VELOCITY(p)->y * PIXEL(1)) / n;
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
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x, p->pos.y);
        if (n < 0) {
          p->pos.x += n;
          Lemmingles_Death0(p);
          break;
        }
      } else {
        n = Collision_PushOutRight(p->pos.x, p->pos.y);
        if (n > 0) {
          p->pos.x += n;
          Lemmingles_Death0(p);
          break;
        }
      }
      if ((p->body).status & BODY_STATUS_HIT) {
        Lemmingles_Death0(p);
        break;
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) {
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0) {
          p->pos.y += n;
          Lemmingles_Death0(p);
        }
      } else {
        n = Collision_PushOutDown(p->pos.x, p->pos.y);
        if (n > 0) p->pos.y += n;
      }
      break;
    }
  }
}

// 倒されたら煙と破片を出してアイテム, スコア, ディスクの判定をして消える
void Lemmingles_Death0(EnemyLemmingles* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sLemminglesDebrisMotions, 3);
  TryDropItem(3, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたとき, 斬られた姿で破片を飛ばし, 床から離れていれば落ちながら滑って, 24 フレームで爆発する (Lemmingles_Death0)
void Lemmingles_Death1(EnemyLemmingles* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = (pZero2->pos.x - p->pos.x > 0);
      bool8 big = (p->work[0] == 1 || p->work[0] == 3);
      SetSpriteAnimation(p, big ? MOTION(OM029_LEMMINGLES, 16) : MOTION(OM029_LEMMINGLES, 18));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      c.x = VELOCITY(p)->x / 4;
      c.y = 0;
      n = Collision_FindFloorY(p->pos.x, p->pos.y);
      if (n - p->pos.y >= PIXEL(4)) {
        UNK_COORD(p)->y = 32;
        FUN_080b84f4((Entity*)p, &p->pos, &c, 21, (MotionID*)&sLemminglesSlashedMotions[big], 24);
      } else {
        UNK_COORD(p)->y = 0;
        FUN_080b834c((Entity*)p, &p->pos, &c, 0, (MotionID*)&sLemminglesSlashedMotions[big], 24);
      }
      VELOCITY(p)->x /= 10;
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
        p->pos.y += VELOCITY(p)->y;
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0) p->pos.y += n;
      }
      p->pos.x += VELOCITY(p)->x;
      if (--p->work[2] == 0) Lemmingles_Death0(p);
      break;
    }
  }
}
