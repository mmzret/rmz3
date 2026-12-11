#include "boss.h"
#include "definition.h"
#include "element.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "quake.h"
#include "random.h"
#include "sound.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

// Spearook.stateFlags (土台の stateFlags を塔と槍が読み書きする)
#define SPEAROOK_TURN (1 << 0)        // 塔がゼロと逆を向いている, 槍も向きを変える
#define SPEAROOK_TILTED (1 << 1)      // 塔が大きく傾いている, その間は土台へのダメージが 2 倍
#define SPEAROOK_DASH (1 << 2)        // 土台が突進している
#define SPEAROOK_FACE_RIGHT (1 << 3)  // 塔が右を向いている, 突進する向き
#define SPEAROOK_DASH_WAIT (1 << 4)   // 突進の前に塔が構えるのを待っている
#define SPEAROOK_THROW (1 << 5)       // 土台が塔にブーメランを投げさせている
#define SPEAROOK_KNOCKED (1 << 6)     // 土台がリコイルロッドで押された, 塔が大きく傾く
#define SPEAROOK_EXPLODE (1 << 7)     // 土台の撃破演出が進み, 塔が爆発をはじめる
#define SPEAROOK_FLAG_8 (1 << 8)      // 立てる処理が見つからない, 立っていれば塔は撃破演出をしない

// work[0] が 0 なら土台, 1 なら塔 (owner が土台), 2 なら槍 (owner が土台, link が塔)
typedef struct Spearook {
  HITBOX_ENTITY_HDR;        // 0x00
  Entity* elfx;             // 0xB4, Element Effect
  s16 tilt;                 // 0xB8, 塔の傾き, 上位バイトが角度
  s16 targetTilt;           // 0xBA, 塔の傾きはここへ近づいていく
  u32 stateFlags;           // 0xBC, SPEAROOK_* (土台のものだけ使う)
  bool8 attackedFromRight;  // 0xC0, 最後に攻撃してきたゼロが右にいた
  u8 lastHp;                // 0xC1, 前に攻撃を受けたときの体力
  u8 prevMode;              // 0xC2, 前回 ChooseNextMode で選んだ技
  u8 repeatCount;           // 0xC3, prevMode を続けて選んだ回数, 0 でないと同じ技は選ばない
  u8 idleCount;             // 0xC4, 待機を終えるたびに 0 と 1 を繰り返し, 1 ならゼロへ近づく
  u8 unk_c5[31];            // 0xC5
} Spearook;
static_assert(sizeof(Spearook) == sizeof(Boss));

typedef void (*SpearookFunc)(Spearook*);

void CreateSpearookBoomerang(s32 x, s32 y, u8 xflip, bool8 low);

static const SpearookFunc sSpearookDeads[5];

static void Spearook_Update(Spearook* p);
static void Spearook_Die(Spearook* p);
static const HitboxDef sSpearookHitboxDefs[17];
static const Coords32 sSpearookElementCoord;
static const u8 sSpearookModes[16];
static const u8 sSpearookThrowCounts[16];
static const u8 sSpearookInitModes[4];
static const SpearookFunc sSpearookUpdates1[17];
static const SpearookFunc sSpearookUpdates2[17];

// 塔の傾きに合わせて回した位置に煙を出す
static void Spearook_CreateTiltedSmoke(Spearook* p, s32 dx, s32 dy) {
  Coords32 c;
  u8 a = p->tilt >> 8;
  if (p->flags & X_FLIP) {
    dx = -dx;
  }
  c.x = Q8_MUL(dx, COS(a));
  c.x += Q8_MUL(-SIN(a), dy);
  c.y = Q8_MUL(dx, SIN(a));
  c.y += Q8_MUL(dy, COS(a));
  c.x = p->pos.x + c.x;
  c.y = p->pos.y + c.y;
  CreateBattleVFX(BATTLE_VFX_PUFF, &c);
}

// 突進かブーメランを乱数で選ぶ, 同じ技は続けて 2 回まで
static void Spearook_ChooseNextMode(Spearook* p) {
  u32 idx;
  do {
    idx = RANDOM(gRng) & 0xF;
  } while (p->prevMode == sSpearookModes[idx] && p->repeatCount != 0);
  if (p->prevMode == sSpearookModes[idx]) {
    p->repeatCount++;
  } else {
    p->prevMode = sSpearookModes[idx];
    p->repeatCount = 0;
  }
  p->mode[1] = sSpearookModes[idx], p->mode[2] = 0;
}

static Entity* Spearook_CreateTower(Spearook* p) {
  Entity* q = AllocEntityLast(gBossHeaderPtr);
  if (q != NULL) {
    INIT_BOSS_ROUTINE(q, BOSS_SPEAROOK);
    q->work[0] = 1;
    q->owner = (Entity*)p;
    q->flags2 |= WHITE_PAINTABLE;
    q->invincibleID = p->uniqueID;
  }
  return q;
}

static void Spearook_CreateSpear(Spearook* p, Entity* tower) {
  Entity* q = AllocEntityLast(gBossHeaderPtr);
  if (q != NULL) {
    INIT_BOSS_ROUTINE(q, BOSS_SPEAROOK);
    q->work[0] = 2;
    q->owner = (Entity*)p;
    q->link = tower;
    q->flags2 |= WHITE_PAINTABLE;
    q->invincibleID = p->uniqueID;
  }
}

// 叩かれた向きを覚え, 塔が大きく傾いている間は土台へのダメージを 2 倍にして煙を出す
static void Spearook_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Spearook* p = (Spearook*)body->owner;
  if (p->work[0] == 1) {
    if (body->hitStatus & BODY_STATUS_HIT_NO_DAMAGE) {
      p->attackedFromRight = p->pos.x < pZero2->pos.x;
    }
  } else if (p->work[0] == 0) {
    if (body->hitStatus & BODY_STATUS_WHITE) {
      p->attackedFromRight = p->pos.x < pZero2->pos.x;
      if (p->stateFlags & SPEAROOK_TILTED) {
        Coords32 c;
        s32 x, y;
        (p->body).hp = (p->body).hp + (p->body).hp - p->lastHp;
        x = p->pos.x - PIXEL(8);
        c.x = (RANDOM(gRng) & 0x7FF) + x;
        y = p->pos.y - PIXEL(20);
        c.y = (RANDOM(gRng) & 0x7FF) + y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        PlaySound(SE_ENEMY_EXPLODE);
      }
      p->lastHp = (p->body).hp;
    }
  }
}

// 土台は体力が尽きたら, 塔と槍は土台が倒されたら撃破演出へ移る
static bool8 Spearook_CheckDeath(Spearook* p) {
  Spearook* base;
  switch (p->work[0]) {
    case 0: {
      if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
        SET_BOSS_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 0;
        Spearook_Die(p);
        return TRUE;
      }
      break;
    }
    case 1: {
      base = (Spearook*)p->owner;
      if (base->mode[0] >= ENTITY_DIE) {
        SET_BOSS_ROUTINE(p, ENTITY_DIE);
        if (base->stateFlags & SPEAROOK_FLAG_8) {
          p->mode[1] = 4;
        } else {
          p->mode[1] = 2;
        }
        Spearook_Die(p);
        return TRUE;
      }
      break;
    }
    case 2: {
      base = (Spearook*)p->owner;
      if (base->mode[0] >= ENTITY_DIE) {
        SET_BOSS_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 3;
        Spearook_Die(p);
        return TRUE;
      }
      break;
    }
  }
  return FALSE;
}

// 属性の攻撃で演出が付いたら突進をやめて止まる
static void Spearook_ApplyElementHit(Spearook* p) {
  if ((p->elfx == NULL) && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (HitboxEntity*)p, &sSpearookElementCoord);
    if (p->elfx != NULL) {
      p->stateFlags &= ~SPEAROOK_DASH;
      p->mode[1] = 15, p->mode[2] = 0;
    }
  }
}

static void Spearook_Init(Spearook* p) {
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sSpearookInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  if (p->work[0] == 1) {
    EnableSpriteAnimation_Rotatable(p);
    p->tilt = 0;
    p->targetTilt = 0;
  } else if (p->work[0] == 3) {
    EnableSpriteAnimation_Rotatable(p);
  } else {
    EnableSpriteAnimation_Normal(p);
  }
  ResetBossBody((void*)p, &sSpearookHitboxDefs[0], 96);
  HitboxBody_SetOnHit(Spearook_OnHit, &p->body);
  p->elfx = NULL;
  if (p->work[0] == 0) {
    Spearook_CreateSpear(p, Spearook_CreateTower(p));
    LOAD_OBJECT_GRAPHIC(OM214_SPEAROOK);
    LOAD_OBJECT_GRAPHIC(OM215_SPEAROOK_BOOMERANG);
    p->stateFlags = 0;
    p->lastHp = 96;
  }
  p->attackedFromRight = FALSE;
  p->prevMode = 0xFF;
  p->repeatCount = 0;
  p->idleCount = 0;
  Spearook_Update(p);
}

// 塔は叩かれた傾きに近づき, 属性の演出が無ければ少しずつまっすぐに戻る, 大きく傾いたら土台に知らせる
static void Spearook_Update(Spearook* p) {
  Spearook* base;
  s32 target;
  if (Spearook_CheckDeath(p)) {
    return;
  }
  Spearook_ApplyElementHit(p);
  (sSpearookUpdates1[p->mode[1]])(p);
  (sSpearookUpdates2[p->mode[1]])(p);
  if (p->work[0] != 1) {
    return;
  }
  base = (Spearook*)p->owner;
  if (base->stateFlags & SPEAROOK_KNOCKED) {
    if (p->mode[1] == 10 || p->mode[1] == 11 || p->mode[1] == 12) {
      p->mode[1] = 2, p->mode[2] = 0;
      base->stateFlags &= ~SPEAROOK_THROW;
    }
    base->stateFlags &= ~SPEAROOK_KNOCKED;
    p->targetTilt += 0x3000;
    p->targetTilt -= base->attackedFromRight * 0x6000;
    if (p->targetTilt < -0x4000) {
      p->targetTilt = -0x4000;
    } else if (p->targetTilt > 0x4000) {
      p->targetTilt = 0x4000;
    }
  }
  p->tilt += (p->targetTilt - p->tilt) / 16;
  if (base->elfx == NULL) {
    if (p->tilt > 0) {
      p->targetTilt -= 0x80;
      if (p->targetTilt < 0) p->targetTilt = 0;
      p->tilt -= 0x80;
      if (p->tilt < 0) p->tilt = 0;
    } else {
      p->targetTilt += 0x80;
      if (p->targetTilt > 0) p->targetTilt = 0;
      p->tilt += 0x80;
      if (p->tilt > 0) p->tilt = 0;
    }
  } else if (p->mode[1] == 10 || p->mode[1] == 11 || p->mode[1] == 12) {
    p->mode[1] = 2, p->mode[2] = 0;
    base->stateFlags &= ~SPEAROOK_THROW;
  }
  target = p->targetTilt;
  if (!((target >= -0x1000) && (target <= 0x1000))) {
    base->stateFlags |= SPEAROOK_TILTED;
  } else {
    base->stateFlags &= ~SPEAROOK_TILTED;
  }
  if (p->flags & X_FLIP) {
    p->angle = -(p->tilt >> 8);
  } else {
    p->angle = p->tilt >> 8;
  }
}

static void Spearook_Die(Spearook* p) { (sSpearookDeads[p->mode[1]])(p); }

static void nop_08062264(Spearook* p) {}

// 属性の演出で止まっている間, 演出が消えたら待機に戻る
static void Spearook_WaitElfx(Spearook* p) {
  if ((p->elfx == NULL) || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

// 塔の装甲が叩かれたら叩かれた方と逆へ傾ける, リコイルロッドなら大きく傾ける
static void Spearook_PushTower(Spearook* p) {
  u32 status = (p->body).status;
  if (status & BODY_STATUS_HIT_NO_DAMAGE) {
    if (status & BODY_STATUS_RECOILED) {
      p->targetTilt += 0x4000;
      p->targetTilt -= p->attackedFromRight << 15;
    } else {
      p->targetTilt += 0x800;
      p->targetTilt -= p->attackedFromRight << 12;
    }
    if (p->targetTilt < -0x4000) {
      p->targetTilt = -0x4000;
    } else if (p->targetTilt > 0x4000) {
      p->targetTilt = 0x4000;
    }
  }
}

// リコイルロッドで叩かれたら突進をやめて押される
static void Spearook_CheckKnockBack(Spearook* p) {
  u32 status = (p->body).status;
  if (status & BODY_STATUS_WHITE) {
    if (status & BODY_STATUS_RECOILED) {
      p->stateFlags &= ~SPEAROOK_DASH;
      p->mode[1] = 14, p->mode[2] = 0;
    }
  }
}

// 24 フレーム止まってから, 1 回おきにゼロへ近づくか技を選ぶ
static void Spearook_Idle(Spearook* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sSpearookHitboxDefs[1]);
      p->work[2] = 24;
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 0));
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        if (p->idleCount == 0) {
          Spearook_ChooseNextMode(p);
        } else {
          p->mode[1] = 4, p->mode[2] = 0;
        }
        if (++p->idleCount > 1) {
          p->idleCount = 0;
        }
      }
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      break;
    }
  }
}

// スクリプトの合図で画面の上から落ちてきて部屋を揺らし, イベントが終わったら戦闘を始める
static void Spearook_Appear(Spearook* p) {
  switch (p->mode[2]) {
    case 0: {
      p->pos.y = CAM->pos.y - PIXEL(144);
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->flags |= DISPLAY;
      p->pos.y = CAM->pos.y - PIXEL(144);
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 n;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        AppendQuake(3, &p->pos);
        p->pos.y += n;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 土台の上でゼロの方を向き, 土台の合図で向き直り・突進の構え・ブーメランの構えへ移る
// 残差: 命令数は一致, x が r3 (原典は r6) で定数 1 をレジスタに持たない (原典は r3 に 1 を置いて cmp r1, r3)
// Tier A-C の一部は試済 (向きの判定を xflip の三項演算子, xflip != (x < zx), x を局所変数に, u8 の xflip を != 0 で, ゼロの側を変数に受けて比べる, PantheonHunter_Mode9 と同じ (zx <= x) != xflip の形, !xflip / == 0, == 1 の形), 未: Tier C の宣言順
NON_MATCH static void Spearook_TowerIdle(Spearook* p) {
#ifdef NONMATCHING_C
  Spearook* base = (Spearook*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 x;
      if (base->mode[1] != 1) {
        Hitbox_SetDefs(&p->body, &sSpearookHitboxDefs[3]);
      }
      p->work[2]++;
      p->work[2] %= 15;
      if (p->work[2] == 0) {
        Spearook_CreateTiltedSmoke(p, PIXEL(20), -PIXEL(49));
      }
      UpdateSpriteAnimation(p);
      x = base->pos.x;
      p->pos.x = x;
      p->pos.y = base->pos.y - PIXEL(18);
      if (!(base->stateFlags & SPEAROOK_TILTED)) {
        u32 xflip = (p->flags >> 4) & 1;
        if ((x < pZero2->pos.x) ? (xflip != 1) : (xflip != 0)) {
          base->stateFlags |= SPEAROOK_TURN;
          p->mode[1] = 5, p->mode[2] = 0;
          break;
        }
      }
      if (base->stateFlags & SPEAROOK_DASH) {
        p->mode[1] = 8, p->mode[2] = 0;
      } else if (base->stateFlags & SPEAROOK_THROW) {
        p->mode[1] = 10, p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Spearook_TowerIdle.inc");
#endif
}

// 塔の傾きに合わせて槍を付け, 塔が大きく傾いたら槍を倒し, 塔が向き直るときは槍も向きを変える
static void Spearook_SpearIdle(Spearook* p) {
  Spearook* base = (Spearook*)p->owner;
  Spearook* tower = (Spearook*)p->link;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 13));
      p->work[2] = 0;
      p->work[3] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0) {
        if (p->work[3] == 0 && IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 13));
          p->work[3] = 1;
        }
        if (base->stateFlags & SPEAROOK_TILTED) {
          SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 14));
          p->work[2] = 1;
        }
      } else if (!(base->stateFlags & SPEAROOK_TILTED)) {
        SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 15));
        p->work[2] = 0;
        p->work[3] = 0;
      }
      UpdateSpriteAnimation(p);
      if (base->stateFlags & SPEAROOK_TURN) {
        base->stateFlags &= ~SPEAROOK_TURN;
        p->mode[1] = 6, p->mode[2] = 0;
      }
      // FAKEMATCH(staged-store)
      p->pos.x = tower->pos.x;
      p->pos.x += SIN(tower->tilt >> 8) * 11;
      p->pos.y = tower->pos.y;
      p->pos.y -= COS(tower->tilt >> 8) * 11;
      break;
    }
  }
}

// ゼロから 96 ピクセル以内に入るまで近づく, 足元の先に床が無いか 120 フレーム経ったら止まる
static void Spearook_Approach(Spearook* p) {
  switch (p->mode[2]) {
    case 0: {
      if (!(p->stateFlags & SPEAROOK_THROW)) {
        p->mode[2] = 1;
      }
      break;
    }
    case 1: {
      p->work[2] = 120;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      bool8 stop;
      s32 dx = pZero2->pos.x - p->pos.x;
      if ((dx >= -PIXEL(96)) && (dx < PIXEL(96))) {
        p->mode[1] = 0, p->mode[2] = 0;
        break;
      }
      stop = FALSE;
      if (p->pos.x > pZero2->pos.x) {
        if (Collision_GetAttrAt(p->pos.x - PIXEL(22), p->pos.y + PIXEL(4))) {
          p->pos.x -= PIXEL(1) / 2;
        } else {
          stop = TRUE;
        }
      } else {
        if (Collision_GetAttrAt(p->pos.x + PIXEL(22), p->pos.y + PIXEL(4))) {
          p->pos.x += PIXEL(1) / 2;
        } else {
          stop = TRUE;
        }
      }
      if (--p->work[2] == 0 || stop) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      break;
    }
  }
}

// 塔を回して向きを変え, 突進する向きを土台に伝える
static void Spearook_TowerTurn(Spearook* p) {
  Spearook* base = (Spearook*)p->owner;
  p->pos.x = base->pos.x;
  p->pos.y = base->pos.y - PIXEL(18);
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SET_FACING_2(p, !(p->flags & X_FLIP));
      if (p->flags & X_FLIP) {
        base->stateFlags |= SPEAROOK_FACE_RIGHT;
      } else {
        base->stateFlags &= ~SPEAROOK_FACE_RIGHT;
      }
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 槍を立ててから向きを変えて倒し直す
static void Spearook_SpearTurn(Spearook* p) {
  Spearook* tower = (Spearook*)p->link;
  // FAKEMATCH(staged-store)
  p->pos.x = tower->pos.x;
  p->pos.x += SIN(tower->tilt >> 8) * 11;
  p->pos.y = tower->pos.y;
  p->pos.y -= COS(tower->tilt >> 8) * 11;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 14));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SET_FACING_2(p, !(p->flags & X_FLIP));
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 15));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 塔の構えを待って塔の向きへ加速しながら突進し, 床の端に来たら押し戻されながら止まる
static void Spearook_Dash(Spearook* p) {
  switch (p->mode[2]) {
    case 0: {
      p->stateFlags |= SPEAROOK_DASH;
      p->stateFlags |= SPEAROOK_DASH_WAIT;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!(p->stateFlags & (SPEAROOK_TILTED | SPEAROOK_DASH_WAIT))) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->stateFlags & SPEAROOK_FACE_RIGHT) {
        UNK_COORD(p)->x = PIXEL(0.125);
      } else {
        UNK_COORD(p)->x = -PIXEL(0.125);
      }
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      bool8 stop = FALSE;
      if ((VELOCITY(p)->x >= -PIXEL(3)) && (VELOCITY(p)->x < PIXEL(3))) {
        VELOCITY(p)->x += UNK_COORD(p)->x;
      }
      if (VELOCITY(p)->x < 0) {
        if (Collision_GetAttrAt(p->pos.x - PIXEL(22), p->pos.y + PIXEL(4))) {
          p->pos.x += VELOCITY(p)->x;
        } else {
          stop = TRUE;
        }
      } else {
        if (Collision_GetAttrAt(p->pos.x + PIXEL(22), p->pos.y + PIXEL(4))) {
          p->pos.x += VELOCITY(p)->x;
        } else {
          stop = TRUE;
        }
      }
      if (stop) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      s32 dx = -VELOCITY(p)->x;
      VELOCITY(p)->x = dx;
      UNK_COORD(p)->x = -12;
      UNK_COORD(p)->x = (dx < 0) ? 12 : -12;
      p->work[2] = dx < 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      u8 left;
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x += UNK_COORD(p)->x;
      left = p->work[2];
      if ((VELOCITY(p)->x < 0) ? (left != 1) : (left != 0)) {
        p->stateFlags &= ~SPEAROOK_DASH;
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
}

// 突進の前に塔を震わせながら煙を噴いて構え, 構え終わったら土台に知らせ, 突進が終わるまで煙を噴き続ける
static void Spearook_TowerDash(Spearook* p) {
  Spearook* base = (Spearook*)p->owner;
  p->pos.x = base->pos.x;
  p->pos.y = base->pos.y - PIXEL(18);
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 2));
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]--;
      if ((p->work[2] & 3) == 0) {
        Spearook_CreateTiltedSmoke(p, PIXEL(15), -PIXEL(49));
      }
      if (p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      base->stateFlags &= ~SPEAROOK_DASH_WAIT;
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]--;
      if ((p->work[2] & 3) == 0) {
        Spearook_CreateTiltedSmoke(p, PIXEL(15), -PIXEL(49));
      }
      if (!(base->stateFlags & SPEAROOK_DASH)) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 塔にブーメランを投げさせ, 投げ終わるまで待つ
static void Spearook_OrderThrow(Spearook* p) {
  switch (p->mode[2]) {
    case 0: {
      p->stateFlags |= SPEAROOK_THROW;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!(p->stateFlags & SPEAROOK_THROW)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      break;
    }
  }
}

// 槍を伸ばしてブーメランを投げる回数を決め, 上か下の構えを乱数で選ぶ
static void Spearook_PrepareThrow(Spearook* p) {
  Spearook* base = (Spearook*)p->owner;
  p->pos.x = base->pos.x;
  p->pos.y = base->pos.y - PIXEL(18);
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_103);
      p->work[2] = sSpearookThrowCounts[RANDOM(gRng) & 0xF];
      p->work[3] = 0xFF;
      UNK_COORD(p)->x = 0;
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        Hitbox_SetDefs(&p->body, &sSpearookHitboxDefs[9]);
        if (RANDOM(gRng) & 1) {
          p->mode[1] = 12;
        } else {
          p->mode[1] = 11;
        }
        p->mode[2] = 0;
      }
      break;
    }
  }
}

// 槍を上に構えてブーメランを投げる, 回数を投げ終えたら槍を収め, 続けて上に投げていたら次は下に投げる
static void Spearook_ThrowHigh(Spearook* p) {
  Spearook* base = (Spearook*)p->owner;
  p->pos.x = base->pos.x;
  p->pos.y = base->pos.y - PIXEL(18);
  switch (p->mode[2]) {
    case 0: {
      if (p->work[3] == 0) {
        UNK_COORD(p)->x++;
      } else {
        UNK_COORD(p)->x = 0;
      }
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      s32 dx, x, y;
      Spearook_CreateTiltedSmoke(p, PIXEL(20), -PIXEL(69));
      dx = -PIXEL(11);
      if (p->flags & X_FLIP) {
        dx = PIXEL(11);
      }
      x = Q8_MUL(dx, COS(p->tilt >> 8));
      x += Q8_MUL(-SIN(p->tilt >> 8), -PIXEL(53));
      y = Q8_MUL(dx, SIN(p->tilt >> 8));
      y += Q8_MUL(-PIXEL(53), COS(p->tilt >> 8));
      PlaySound(SE_UNK_12f);
      CreateSpearookBoomerang(p->pos.x + x, p->pos.y + y, (p->flags >> 4) & 1, 0);
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      UNK_COORD(p)->y = 45;
      GotoSpriteAnimation(p, MOTION(OM214_SPEAROOK, 3), 10, 1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (--UNK_COORD(p)->y == 0) {
        if (--p->work[2] == 0) {
          p->mode[1] = 13, p->mode[2] = 0;
        } else if ((UNK_COORD(p)->x > 0) || ((RANDOM(gRng) & 0xF) > 5)) {
          p->mode[1] = 12, p->mode[2] = 0;
        } else {
          p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 槍を下に構えてブーメランを投げる, 回数を投げ終えたら槍を収め, 続けて下に投げていたら次は上に投げる
static void Spearook_ThrowLow(Spearook* p) {
  Spearook* base = (Spearook*)p->owner;
  p->pos.x = base->pos.x;
  p->pos.y = base->pos.y - PIXEL(18);
  switch (p->mode[2]) {
    case 0: {
      if (p->work[3] == 1) {
        UNK_COORD(p)->x++;
      } else {
        UNK_COORD(p)->x = 0;
      }
      p->work[3] = 1;
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 10));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      s32 dx, x, y;
      Spearook_CreateTiltedSmoke(p, PIXEL(20), -PIXEL(69));
      dx = -PIXEL(11);
      if (p->flags & X_FLIP) {
        dx = PIXEL(11);
      }
      x = Q8_MUL(dx, COS(p->tilt >> 8));
      x += Q8_MUL(-SIN(p->tilt >> 8), -PIXEL(21));
      y = Q8_MUL(dx, SIN(p->tilt >> 8));
      y += Q8_MUL(-PIXEL(21), COS(p->tilt >> 8));
      PlaySound(SE_UNK_12f);
      CreateSpearookBoomerang(p->pos.x + x, p->pos.y + y, (p->flags & X_FLIP) != 0, 1);
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 12));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      UNK_COORD(p)->y = 45;
      GotoSpriteAnimation(p, MOTION(OM214_SPEAROOK, 3), 10, 1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (--UNK_COORD(p)->y == 0) {
        if (--p->work[2] == 0) {
          p->mode[1] = 13, p->mode[2] = 0;
        } else if ((UNK_COORD(p)->x > 0) || ((RANDOM(gRng) & 0xF) <= 4)) {
          p->mode[1] = 11, p->mode[2] = 0;
        } else {
          p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ブーメランを投げ終えて槍を収め, 土台に投げ終わりを返す
static void Spearook_EndThrow(Spearook* p) {
  Spearook* base = (Spearook*)p->owner;
  p->pos.x = base->pos.x;
  p->pos.y = base->pos.y - PIXEL(18);
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sSpearookHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 4));
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x++;
      VELOCITY(p)->x %= 15;
      if (VELOCITY(p)->x == 0) {
        Spearook_CreateTiltedSmoke(p, PIXEL(15), -PIXEL(49));
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        base->stateFlags &= ~SPEAROOK_THROW;
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// リコイルロッドで殴られた方と逆へ滑り, 床の端に来たら押し戻されながら止まる
static void Spearook_KnockBack(Spearook* p) {
  switch (p->mode[2]) {
    case 0: {
      p->stateFlags |= SPEAROOK_KNOCKED;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(3);
      VELOCITY(p)->x -= p->attackedFromRight * PIXEL(6);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool8 stop;
      p->pos.x += VELOCITY(p)->x;
      stop = FALSE;
      if (VELOCITY(p)->x < 0) {
        if (Collision_GetAttrAt(p->pos.x - PIXEL(22), p->pos.y + PIXEL(4))) {
          p->pos.x += VELOCITY(p)->x;
        } else {
          stop = TRUE;
        }
      } else {
        if (Collision_GetAttrAt(p->pos.x + PIXEL(22), p->pos.y + PIXEL(4))) {
          p->pos.x += VELOCITY(p)->x;
        } else {
          stop = TRUE;
        }
      }
      if (stop) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      s32 dx = -VELOCITY(p)->x;
      VELOCITY(p)->x = dx;
      UNK_COORD(p)->x = -24;
      UNK_COORD(p)->x = (dx < 0) ? 24 : -24;
      p->work[2] = dx < 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      u8 left;
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x += UNK_COORD(p)->x;
      left = p->work[2];
      if ((VELOCITY(p)->x < 0) ? (left != 1) : (left != 0)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
}

static void nop_0806316c(Spearook* p) {}

static void nop_08063170(Spearook* p) {}

// 倒されたら 60 フレーム後に塔を爆発させ, さらに 40 フレーム後にアイテムを落として煙とともに消える
static void Spearook_Death0(Spearook* p) {
  switch (p->mode[2]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->work[2] = 60;
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->stateFlags |= SPEAROOK_EXPLODE;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        Coords32 c;
        TryDropItem(16, &p->pos);
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(12);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_BOSS_ROUTINE(p, ENTITY_DISAPPEAR);
        gStageRun.vm.active |= VM_FLAG1;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      break;
    }
  }
}

static void Spearook_Death1(Spearook* p) {
  if (p->mode[2] == 0) {
    if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
      gStageRun.missionStatus &= ~MISSION_STAY;
      gStageRun.missionStatus |= MISSION_SUCCESS;
    }
    EXIT_BODY(p);
    p->mode[2]++;
  }
}

// 土台の合図まで塔から煙を出し, 合図が来たら塔の根元から先へ順に爆発させて消える
static void Spearook_Death2(Spearook* p) {
  Coords32 c, c2;
  Spearook* base = (Spearook*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM214_SPEAROOK, 1));
      p->work[2] = 0;
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if ((p->work[2] & 3) == 0) {
        u8 a;
        // IDIOM(plus-minus-n)
        c.x = ((RANDOM(gRng) & 0xF) - 8) * PIXEL(1);
        c.y = -(RANDOM(gRng) & 0x3F) * PIXEL(1);
        a = p->tilt >> 8;
        c2.x = Q8_MUL(c.x, COS(a));
        c2.x += Q8_MUL(-SIN(a), c.y);
        c2.y = Q8_MUL(c.x, SIN(a));
        c2.y += Q8_MUL(c.y, COS(a));
        c2.x = p->pos.x + c2.x;
        c2.y = p->pos.y + c2.y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c2);
      }
      if (base->stateFlags & SPEAROOK_EXPLODE) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->work[2] = 0;
      p->work[3] = 0;
      UNK_COORD(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]++;
      if ((p->work[2] % 5) == 0) {
        c.x = p->pos.x + Q8_MUL(SIN(p->tilt >> 8), UNK_COORD(p)->x);
        c.y = p->pos.y - Q8_MUL(COS(p->tilt >> 8), UNK_COORD(p)->x);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        if (!(p->work[3] & 1)) {
          PlaySound(SE_ENEMY_EXPLODE);
        }
        UNK_COORD(p)->x += PIXEL(16);
        if (++p->work[3] >= 5) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_BOSS_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      }
      break;
    }
  }
}

static void nop_08063510(Spearook* p) {}

// 土台が倒されたら槍を床まで落とし, 床で爆発させて消す
static void Spearook_Death3(Spearook* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
        PlaySound(SE_ENEMY_EXPLODE);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_BOSS_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static void Spearook_Init(Spearook* p);
static void Spearook_Update(Spearook* p);
static void Spearook_Die(Spearook* p);

const BossRoutine gSpearookRoutine = {
    [ENTITY_INIT] = (void*)Spearook_Init,
    [ENTITY_UPDATE] = (void*)Spearook_Update,
    [ENTITY_DIE] = (void*)Spearook_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Spearook_CheckKnockBack(Spearook* p);
static void nop_08062264(Spearook* p);
static void Spearook_PushTower(Spearook* p);
static void Spearook_WaitElfx(Spearook* p);

static const SpearookFunc sSpearookUpdates1[17] = {
    Spearook_CheckKnockBack,
    nop_08062264,
    Spearook_PushTower,
    nop_08062264,
    Spearook_CheckKnockBack,
    Spearook_PushTower,
    nop_08062264,
    Spearook_CheckKnockBack,
    Spearook_PushTower,
    Spearook_CheckKnockBack,
    Spearook_PushTower,
    Spearook_PushTower,
    Spearook_PushTower,
    Spearook_PushTower,
    Spearook_CheckKnockBack,
    Spearook_WaitElfx,
    nop_08062264,
};

static void Spearook_Idle(Spearook* p);
static void Spearook_Appear(Spearook* p);
static void Spearook_TowerIdle(Spearook* p);
static void Spearook_SpearIdle(Spearook* p);
static void Spearook_Approach(Spearook* p);
static void Spearook_TowerTurn(Spearook* p);
static void Spearook_SpearTurn(Spearook* p);
static void Spearook_Dash(Spearook* p);
static void Spearook_TowerDash(Spearook* p);
static void Spearook_OrderThrow(Spearook* p);
static void Spearook_PrepareThrow(Spearook* p);
static void Spearook_ThrowHigh(Spearook* p);
static void Spearook_ThrowLow(Spearook* p);
static void Spearook_EndThrow(Spearook* p);
static void Spearook_KnockBack(Spearook* p);
static void nop_0806316c(Spearook* p);
static void nop_08063170(Spearook* p);

static const SpearookFunc sSpearookUpdates2[17] = {
    Spearook_Idle,
    Spearook_Appear,
    Spearook_TowerIdle,
    Spearook_SpearIdle,
    Spearook_Approach,
    Spearook_TowerTurn,
    Spearook_SpearTurn,
    Spearook_Dash,
    Spearook_TowerDash,
    Spearook_OrderThrow,
    Spearook_PrepareThrow,
    Spearook_ThrowHigh,
    Spearook_ThrowLow,
    Spearook_EndThrow,
    Spearook_KnockBack,
    nop_0806316c,
    nop_08063170,
};

static void Spearook_Death0(Spearook* p);
static void Spearook_Death1(Spearook* p);
static void Spearook_Death2(Spearook* p);
static void Spearook_Death3(Spearook* p);
static void nop_08063510(Spearook* p);

static const SpearookFunc sSpearookDeads[5] = {
    Spearook_Death0,
    Spearook_Death1,
    Spearook_Death2,
    Spearook_Death3,
    nop_08063510,
};

static const HitboxDef sSpearookHitboxDefs[17] = {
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
     role : ROLE_BOSS,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(7), PIXEL(42), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(22), PIXEL(20), PIXEL(13)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 5,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(46), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(31), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(17), PIXEL(21), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 2,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(46), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 1,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(31), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(17), PIXEL(21), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 7,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(64), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 6,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(46), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 5,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(31), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(17), PIXEL(21), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 3,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(64), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 2,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(46), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 1,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(31), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(17), PIXEL(21), PIXEL(12)},
     },
};  // 0x08365784

static const u8 sSpearookModes[16] = {
    7,
    7,
    7,
    7,
    7,
    7,
    7,
    7,
    9,
    9,
    9,
    9,
    9,
    9,
    9,
    9,
};

static const Coords32 sSpearookElementCoord = {PIXEL(0), -PIXEL(16)};
static const u8 sSpearookInitModes[4] = {1, 2, 3, 16};

static const u8 sSpearookThrowCounts[16] = {
    3,
    3,
    3,
    4,
    4,
    4,
    4,
    5,
    5,
    5,
    5,
    6,
    6,
    6,
    7,
    7,
};
