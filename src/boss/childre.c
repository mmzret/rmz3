#include "boss.h"
#include "camera.h"
#include "element.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "player.h"
#include "quake.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/bubble.h"
#include "vfx/debris.h"
#include "vm.h"
#include "world.h"

typedef struct Childre {
  HITBOX_ENTITY_HDR;        // 0x00
  Entity* elfx;             // 0xB4, Element FX
  s32 hopTargetX;           // 0xB8, 跳ねて近づくときの目標の X, ゼロの手前か向こう側
  Coords32 home;            // 0xBC, x は部屋の中央, y は床
  u8 prevAttack;            // 0xC4
  u8 repeatCount;           // 0xC5, 同じ攻撃が続いた回数
  bool8 attackedFromRight;  // 0xC6, 最後に攻撃してきたものが右にいたか
  u8 unk_c7;                // 0xC7
  Coords32 hitFrom;         // 0xC8, 最後に当たった相手の座標
  u8 unk_d0[20];            // 0xD0
} Childre;
static_assert(sizeof(Childre) == sizeof(Boss));

typedef void (*ChildreFunc)(Childre*);

static const u8 sChildreInitModes[4];
static const HitboxDef sChildreHitboxDefs[];
static const Coords32 sChildre_ElfxOffsets;
static const MotionID sChildreIceDebrisMotion;
static const Coords32 sChildre_ExplosionOffsets[2];
extern const u8 gChildreAttacksNear[16];
extern const u8 gChildreAttacksMiddle[16];
extern const u8 gChildreAttacksFar[16];
extern const u8 gChildreAttackModes[4];

void CreateChildreScrewIce(s32, s32, u8);
void createEarShot(s32, s32, u8, bool8);
void CreateSplitMineBomb(s32, s32);
void CreateChildreMissile(s32, s32, u8);
static const MotionID sChildreMissileMotions[6];

static void Childre_Init(Childre* p);
static void Childre_Update(Childre* p);
static void Childre_Die(Childre* p);

const BossRoutine gChildreRoutine = {
    [ENTITY_INIT] = (void*)Childre_Init,
    [ENTITY_UPDATE] = (void*)Childre_Update,
    [ENTITY_DIE] = (void*)Childre_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// *flags8 にビットを立てる, prevAttack へのアクセスが不自然なのでそれを誤魔化すもの、 自然な形がわかったら削除したい
static inline void SetBits8(u8* flags8, u32 bits) {
  u32 v = *flags8 | bits;
  *flags8 = v;
}

// ゼロとの距離と乱数で次の攻撃を選ぶ, 同じ攻撃は3回まで
// 残差はレジスタ割り当て (p を ip に置かない) と r の写し1命令のみ, 原典は距離ごとの表の先頭をループの外に出さない
// Tier A-C は試済 (2次元の表 → 距離ごとの3つの表で命令の形が一致, r の宣言位置, 三項演算子, attack の型)
NON_MATCH void Childre_ChooseNextMode(Childre* p) {
#ifdef NONMATCHING_C
  s32 dist = abs(pZero2->pos.x - p->pos.x);
  u8 attack;
  u32 r;
  do {
    r = RANDOM(gRng) & 0xF;
    if (dist < PIXEL(80)) {
      attack = gChildreAttacksNear[r];
    } else if (dist < PIXEL(144)) {
      attack = gChildreAttacksMiddle[r];
    } else {
      attack = gChildreAttacksFar[r];
    }
  } while ((p->prevAttack == attack) && (p->repeatCount > 1));
  if (p->prevAttack == attack) {
    p->repeatCount++;
  } else {
    p->prevAttack = attack;
    p->repeatCount = 0;
  }
  p->mode[1] = gChildreAttackModes[attack];
  if (attack < 2) {
    p->work[2] = attack;
  }
  p->mode[2] = 0;
#else
  INCFUNC("asm/func/Childre_ChooseNextMode.inc");
#endif
}

void Childre_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  HitboxEntity* q = (HitboxEntity*)body->opponent->owner;
  Childre* p = (Childre*)body->owner;

  if (body->hitStatus & BODY_STATUS_WHITE) {
    (p->hitFrom).x = q->pos.x;
    (p->hitFrom).y = q->pos.y;
    p->attackedFromRight = p->pos.x < q->pos.x;
  }
}

static bool8 Childre_CheckDeath(Childre* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    PlaySound(SE_CHILDRE_DEATH);
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    Childre_Die(p);
    return TRUE;
  }

  return FALSE;
}

static void Childre_Init(Childre* p) {
  u32 mask = 0xFF;

  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sChildreInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);

  ResetBossBody((void*)p, &sChildreHitboxDefs[0], 64);
  HitboxBody_SetOnHit(Childre_OnHit, &p->body);

  if (p->work[0] == 0) {
    s32 y;

    LOAD_OBJECT_GRAPHIC(OM036_UNK);
    LOAD_OBJECT_GRAPHIC(OM037_EAR_SHOT);
    LOAD_OBJECT_GRAPHIC(OM038_UNK);
    p->elfx = NULL;

    y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->pos.y = y;
    p->home.y = y;
    p->home.x = ((p->pos.x / PIXEL(240)) * PIXEL(240)) + PIXEL(120);
    SetBits8(&p->prevAttack, mask);
    p->repeatCount = 0;
  }
  Childre_Update(p);
}

void Childre_ReactToHit(Childre* p);
static void nop_08040788(Childre* p);

void Childre_Idle(Childre* p);
static void Childre_Appear(Childre* p);
static void Childre_HopStart(Childre* p);
static void Childre_Hop(Childre* p);
void Childre_JumpToWall(Childre* p);
static void Childre_WallJump(Childre* p);
static void Childre_SplitMineStart(Childre* p);
static void Childre_SplitMine(Childre* p);
static void Childre_SplitMineEnd(Childre* p);
static void Childre_ScrewIce(Childre* p);
static void Childre_ScrewIceStuck(Childre* p);
void Childre_ScrewIceEnd(Childre* p);
static void Childre_Missile(Childre* p);
static void Childre_StartEarShot(Childre* p);
static void Childre_EarShot(Childre* p);
static void Childre_EndEarShot(Childre* p);
static void Childre_SlashedHalf(Childre* p);
static void Childre_Stun(Childre* p);
static void Childre_KnockBack(Childre* p);

static void Childre_Update(Childre* p) {
  // clang-format off
  static const ChildreFunc sChildreUpdates1[19] = {
      Childre_ReactToHit,
      nop_08040788,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      Childre_ReactToHit,
      nop_08040788,
      nop_08040788,
      nop_08040788,
  };
  // clang-format on

  // clang-format off
  static const ChildreFunc sChildreUpdates2[19] = {
      Childre_Idle,
      Childre_Appear,
      Childre_HopStart,
      Childre_Hop,
      Childre_JumpToWall,
      Childre_WallJump,
      Childre_SplitMineStart,
      Childre_SplitMine,
      Childre_SplitMineEnd,
      Childre_ScrewIce,
      Childre_ScrewIceStuck,
      Childre_ScrewIceEnd,
      Childre_Missile,
      Childre_StartEarShot,
      Childre_EarShot,
      Childre_EndEarShot,
      Childre_SlashedHalf,
      Childre_Stun,
      Childre_KnockBack,
  };
  // clang-format on

  if ((p->elfx != NULL) && Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
  }
  if (!Childre_CheckDeath(p)) {
    (sChildreUpdates1[p->mode[1]])(p);
    (sChildreUpdates2[p->mode[1]])(p);
  }
}

static void Childre_Death0(Childre* p);
static void Childre_Death1(Childre* p);

static void Childre_Die(Childre* p) {
  static const ChildreFunc sChildreDeads[2] = {
      Childre_Death0,
      Childre_Death1,
  };
  (sChildreDeads[p->mode[1]])(p);
}

static void nop_08040788(Childre* _) {}

// 毎フレーム呼ばれ, はじかれたら弾き飛ばされ, 炎を受けたらひるむ
void Childre_ReactToHit(Childre* p) {
  if ((p->body).status & BODY_STATUS_WHITE) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      if (p->mode[1] == 5) {
        // FAKEMATCH(plus-minus-n)
        p->pos.x += PIXEL(8);
        p->pos.x -= (p->flags & X_FLIP) ? PIXEL(8) * 2 : 0;
        p->pos.y += PIXEL(8);
      }
      p->mode[1] = 18, p->mode[2] = 0;
    }
    if ((p->body).hitElement == ELEMENT_FLAME) {
      if ((p->pos.y - PIXEL(16)) > gWorld.sea) {
        s32 i;
        for (i = 0; i < 5; i++) {
          if ((RANDOM(gRng) & 1) == 0) {
            // IDIOM(plus-minus-n)
            s32 x = p->pos.x - PIXEL(16) + (RANDOM(gRng) & 0x1FFF);
            // IDIOM(plus-minus-n)
            s32 y = p->pos.y - PIXEL(16) + (RANDOM(gRng) & 0x1FFF);
            CreateBubble(x, y, 0);
          } else {
            // IDIOM(plus-minus-n)
            s32 x = p->pos.x - PIXEL(16) + (RANDOM(gRng) & 0x1FFF);
            // IDIOM(plus-minus-n)
            s32 y = p->pos.y - PIXEL(16) + (RANDOM(gRng) & 0x1FFF);
            CreateBubble(x, y, 1);
          }
        }
      } else {
        p->elfx = Element_ApplyEffect(10, (HitboxEntity*)p, &sChildre_ElfxOffsets);
      }
      p->mode[1] = 17, p->mode[2] = 0;
    }
  }
}

void Childre_Idle(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      bool32 isPlayerRight;
      p->pos.y = (p->home).y;
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      p->work[2] = 0;
      // FAKEMATCH(is-behind-temp): ゼロが前にいるか
      isPlayerRight = pZero2->pos.x - p->pos.x < 0;
      if (p->flags & X_FLIP) {
        if (!isPlayerRight) {
          goto _MODE2;
        }
      } else {
        if (isPlayerRight) {
        _MODE2:
          p->mode[2] += 2;
          break;
        }
      }

      PlaySound(SE_UNK_67);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 8));
      VELOCITY(p)->y = -PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = (p->home).y - p->pos.y;
      if (dy < 0) p->pos.y += dy;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 1;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->work[2] != 0) SET_FACING_2(p, !(p->flags & X_FLIP));
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      p->work[2] = 32;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]--;
      if (p->work[2] == 0) {
        if (!((pZero2->body).status & BODY_STATUS_DEAD) && ((pZero2->body).hp != 0)) {
          Childre_ChooseNextMode(p);
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 登場演出, スクリプトの合図で叫んで跳ね, 着地して耳から氷のかけらを散らす
static void Childre_Appear(Childre* p) {
  Coords32 c, d;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) p->mode[2]++;
      break;
    }
    case 2: {
      PlaySound(SE_CHILDRE_VOICE_1);
      p->work[2] = 4;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 27));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--(p->work[2]) == 0) p->mode[2]++;
      break;
    }
    case 4: {
      PlaySound(SE_UNK_67);
      VELOCITY(p)->y = -PIXEL(2);
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 28));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->work[2] == 0 && VELOCITY(p)->y > 0) {
        p->work[2] = 1;
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 29));
      }
      c.x = (p->home).y - p->pos.y;
      if (c.x < 0 && VELOCITY(p)->y > 0) {
        p->pos.y += c.x;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      p->work[2] = 4;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 27));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (--(p->work[2]) == 0) p->mode[2]++;
      break;
    }
    case 8: {
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 25));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      s8 i;
      UpdateSpriteAnimation(p);
      p->work[2]++;
      if (p->work[2] == 5) PlaySound(SE_UNK_66);
      i = p->work[2] % 5;
      if (i == 0) {
        if ((p->motion).cmdIdx == 1 || (p->motion).cmdIdx == 4 || (p->motion).cmdIdx == 5) {
          c.x = p->pos.x + PIXEL(3);
          c.y = p->pos.y - PIXEL(20);
          d.x = PIXEL(1);
          d.y = RANDOM(gRng);  // すぐ上書きされる, 乱数を1つ読み捨てる形で原典と一致する
          // FAKEMATCH(staged-store)
          d.y = -0x55;
          d.y -= RANDOM(gRng) & 0xFF;
          FUN_080b834c((Entity*)p, &c, &d, 0, (MotionID*)&sChildreIceDebrisMotion, 24);
          c.x = p->pos.x - PIXEL(8);
          c.y = p->pos.y - PIXEL(20);
          d.x = 0x60;
          d.y = RANDOM(gRng);
          // FAKEMATCH(staged-store)
          d.y = -0x20;
          d.y -= RANDOM(gRng) & 0xFF;
          FUN_080b8454((Entity*)p, &c, &d, 0, (MotionID*)&sChildreIceDebrisMotion, 24, 25);
        }
      }
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (!(gStageRun.vm.active & VM_ACTIVE)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

// ゼロの手前か向こう側に跳ねる目標を決め, 向きが逆なら一度跳ねて振り向く
static void Childre_HopStart(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      u8 side;
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      p->hopTargetX = pZero2->pos.x - PIXEL(56);
      // FAKEMATCH(is-behind-temp): 跳ぶ向きが後ろか
      side = p->work[2];
      if (pZero2->pos.x - p->pos.x > 0) side ^= 1;
      if (p->flags & X_FLIP) {
        if (side != 1) goto _TURN;
      } else {
        if (side != 0) goto _TURN;
      }
      {
        s32 x = p->hopTargetX;
        if (p->flags & X_FLIP) x += PIXEL(112);
        p->hopTargetX = x;
        p->mode[1] = 3, p->mode[2] = 0;
        Childre_Hop(p);
        break;
      }
    _TURN:
      {
        s32 x = p->hopTargetX;
        if (!(p->flags & X_FLIP)) x += PIXEL(112);
        p->hopTargetX = x;
      }
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 8));
      VELOCITY(p)->y = -PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = (p->home).y - p->pos.y;
      if (dy < 0) p->pos.y += dy;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 4));
        UpdateSpriteAnimation(p);
        SET_FACING_2(p, !(p->flags & X_FLIP));
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 目標の位置まで何度か跳ねて近づく, 部屋の端寄りで壁の方を向いていれば壁へ跳ぶ攻撃に移る
static void Childre_Hop(Childre* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      p->work[2] = 4;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      PlaySound(SE_UNK_67);
      n = (p->home).x - p->pos.x;
      if (!((n >= -PIXEL(48)) && (n <= PIXEL(48)))) {
        // FAKEMATCH(is-behind-temp): home が後ろにあるか
        bool32 isCenterRight = n > 0;
        if (p->flags & X_FLIP) {
          if (!isCenterRight) {
            goto _RISE;
          }
        } else {
          if (isCenterRight) {
          _RISE:
            p->mode[1] = 4, p->mode[2] = 0;
            Childre_JumpToWall(p);
            break;
          }
        }
      }
      {
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 5));
        // FAKEMATCH(plus-minus-n)
        VELOCITY(p)->x = -PIXEL(3);
        VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(3) * 2 : 0;
      }
      VELOCITY(p)->y = -PIXEL(4);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      n = (p->home).x - p->pos.x;
      if (!((n >= -PIXEL(96)) && (n <= PIXEL(96)))) p->pos.x -= VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if ((p->work[2] == 0) && (VELOCITY(p)->y > 0)) {
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 6));
        p->work[2] = 1;
      }
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->work[2] = 4;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        // FAKEMATCH(is-behind-temp): 跳ぶ目標が後ろにあるか
        bool32 isTargetRight = p->hopTargetX - p->pos.x > 0;
        if (p->flags & X_FLIP) {
          if (!isTargetRight) {
            goto _DONE;
          }
        } else {
          if (isTargetRight) {
          _DONE:
            p->mode[1] = 0, p->mode[2] = 0;
            break;
          }
        }
        p->mode[2] = 2;
      }
      break;
    }
  }
}

// 回転しながら部屋の端の壁へ跳ぶ
void Childre_JumpToWall(Childre* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_67);
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[3]);
      p->pos.y -= PIXEL(8);
      n = 256;
      n = Sqrt(n);
      VELOCITY(p)->y = -(n << 6);
      p->pos.y += VELOCITY(p)->y;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = (p->home).x - PIXEL(96);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(96) * 2 : 0;
      VELOCITY(p)->x -= p->pos.x;
      VELOCITY(p)->x = VELOCITY(p)->x / n;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 26));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool32 out = FALSE;
      p->pos.x += VELOCITY(p)->x;
      n = (p->home).x - p->pos.x;
      if (!((n >= -PIXEL(104)) && (n <= PIXEL(104)))) out = TRUE;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (out || (VELOCITY(p)->y > 0)) {
        // FAKEMATCH(plus-minus-n)
        p->pos.x = (p->home).x - PIXEL(104);
        p->pos.x += (p->flags & X_FLIP) ? PIXEL(104) * 2 : 0;
        p->mode[1] = 5, p->mode[2] = 0;
      }
      if (p->motion.cmdIdx != 6) {
        UpdateSpriteAnimation(p);
      }
      break;
    }
  }
}

// 左右の壁を蹴って画面の上まで昇り, 機雷かスクリューアイスを選ぶ
static void Childre_WallJump(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_CHILDRE_NOROMA);
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteTableChara(p);
      p->angle = 0x40;
      p->work[2] = 4;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      PlaySound(SE_UNK_67);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 5));
      VELOCITY(p)->y = -PIXEL(4);
      VELOCITY(p)->x = -PIXEL(4);
      if (!(p->flags & X_FLIP)) VELOCITY(p)->x = -VELOCITY(p)->x;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      u32 xflip = (p->flags >> 4) & 1;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x -= PIXEL(1) / 4;
      VELOCITY(p)->x += xflip * (PIXEL(1) / 2);
      if (p->work[2] == 0) {
        if ((VELOCITY(p)->x < 0) ? (xflip != 1) : (xflip != 0)) {
          SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 6));
          p->work[2] = 1;
        }
      }
      p->pos.x += VELOCITY(p)->x;
      {
        s32 dx = (p->home).x - p->pos.x;
        if (!((dx >= -PIXEL(104)) && (dx <= PIXEL(104)))) {
          if ((VELOCITY(p)->x < 0) ? (xflip != 1) : (xflip != 0)) {
            // FAKEMATCH(plus-minus-n)
            p->pos.x = (p->home).x - PIXEL(104);
            p->pos.x += xflip * PIXEL(208);
            p->mode[2]++;
          }
        }
      }
      UpdateSpriteAnimation(p);
      {
        s32 top = (p->home).y - PIXEL(384);
        if ((p->pos.y < top) || (p->pos.y < CAM->pos.y - PIXEL(144))) {
          p->pos.y = top;
          if (RANDOM(gRng) & 1) {
            p->mode[1] = 6;
          } else {
            p->mode[1] = 9;
          }
          p->mode[2] = 0;
        }
      }
      break;
    }
    case 4: {
      p->work[2] = 4;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[2] = 2;
      }
      break;
    }
  }
}

// 画面外で向きを変えてから部屋の端に現れ, 水面まで降りる
static void Childre_SplitMineStart(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      p->flags &= ~DISPLAY;
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      SET_FACING_2(p, !(p->flags & X_FLIP));
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      s32 base = (p->home).x;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = base + PIXEL(80);
      p->pos.x -= (p->flags & X_FLIP) ? PIXEL(80) * 2 : 0;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 6));
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > gWorld.sea) {
        p->pos.y = gWorld.sea;
        p->mode[1] = 7, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 水面を跳ねながら機雷を4つ落とす
static void Childre_SplitMine(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      p->work[2] = 4;
      p->work[3] = 3;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      CreateSplitMineBomb(p->pos.x, p->pos.y);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 5));
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(2);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(2) * 2 : 0;
      VELOCITY(p)->y = -PIXEL(6);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 dy;
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(1) / 2;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if ((p->work[2] == 0) && (VELOCITY(p)->y > 0)) {
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 6));
        p->work[2] = 1;
      }
      p->pos.y += VELOCITY(p)->y;
      dy = gWorld.sea - p->pos.y;
      if ((dy < 0) && (VELOCITY(p)->y > 0)) {
        p->pos.y += dy;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->work[2] = 4;
      if (--p->work[3] == 0) {
        CreateSplitMineBomb(p->pos.x, p->pos.y);
        p->mode[1] = 8, p->mode[2] = 0;
        Childre_SplitMineEnd(p);
        break;
      }
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[2] = 2;
      }
      break;
    }
  }
}

// 水に潜って床まで沈み, 跳ねて元の位置に戻る
static void Childre_SplitMineEnd(Childre* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 6));
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      VELOCITY(p)->y = -PIXEL(2);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = (p->home).y - p->pos.y;
      if (n < 0) p->pos.y += n;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 0));
        UpdateSpriteAnimation(p);
        SET_FACING_2(p, !(p->flags & X_FLIP));
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 姿を消してからゼロの真上に現れて急降下し, 着地で氷のかけらを4つ飛ばす
static void Childre_ScrewIce(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      PlaySound(SE_CHILDRE_YAHHH);
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[5]);
      p->pos.x = pZero2->pos.x;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 dy;
      p->pos.y += PIXEL(5);
      dy = (p->home).y - p->pos.y;
      if (dy < 0) {
        p->pos.y += dy;
        CreateChildreScrewIce(p->pos.x - PIXEL(5), p->pos.y, 104);
        CreateChildreScrewIce(p->pos.x + PIXEL(5), p->pos.y, 24);
        CreateChildreScrewIce(p->pos.x - PIXEL(5), p->pos.y, 120);
        CreateChildreScrewIce(p->pos.x + PIXEL(5), p->pos.y, 8);
        if (gWorld.sea - (p->home).y > -PIXEL(32)) {
          p->mode[1] = 10, p->mode[2] = 0;
        } else {
          p->mode[1] = 11, p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 水の外ではスクリューアイスの耳が地面に刺さって少し動けなくなる
static void Childre_ScrewIceStuck(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_ICE_40);
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[7]);
      p->work[2] = 48;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 12));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1] = 11, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 耳を地面から抜き, 回転しながら跳ねて床に戻る
// 残差は部屋の範囲判定で 96px の定数を置くレジスタ (r1 / 原典は r5) のみ, 原典は和を差と別のレジスタ (r1) に作る
// Tier A-C は試済 (範囲判定の書き方 3 通り, dx を関数スコープに, dx を使わず式で書く, IN_RANGE と同じ上限と下限から作る形 (和の計算が home.x の読み込みより前に出る)), 着地判定は home.y - 8px を変数に入れると一致
// 追加で試済: dx と top を関数スコープに (順も入れ替え), dx と top を 1 つの変数に (Childre_Hop はこれに近い形で一致した), || の範囲判定
NON_MATCH void Childre_ScrewIceEnd(Childre* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_ICE_40);
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[7]);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 13));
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
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[3]);
      CreateChildreIceShards(p->pos.x, p->pos.y);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(2.5);
      VELOCITY(p)->x -= (p->flags & X_FLIP) ? PIXEL(2.5) * 2 : 0;
      VELOCITY(p)->y = -PIXEL(3);
      p->pos.y -= PIXEL(32);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 14));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 dx;
      s32 top;
      p->pos.x += VELOCITY(p)->x;
      dx = (p->home).x - p->pos.x;
      if (!((dx >= -PIXEL(96)) && (dx <= PIXEL(96)))) p->pos.x -= VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      top = (p->home).y - PIXEL(8);
      if (top - p->pos.y < 0) {
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 0));
        UpdateSpriteAnimation(p);
        p->pos.y = (p->home).y;
        p->mode[1] = 0, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/Childre_ScrewIceEnd.inc");
#endif
}

// ゼロの方を向いて, ホーミングミサイルを4発撃つ
static void Childre_Missile(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      bool32 isPlayerRight;
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      p->work[2] = 0;
      // FAKEMATCH(is-behind-temp): ゼロが前にいるか
      isPlayerRight = pZero2->pos.x - p->pos.x < 0;
      if (p->flags & X_FLIP) {
        if (!isPlayerRight) {
          goto _MODE2;
        }
      } else {
        if (isPlayerRight) {
        _MODE2:
          p->mode[2] += 2;
          break;
        }
      }
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 8));
      VELOCITY(p)->y = -PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = (p->home).y - p->pos.y;
      if (dy < 0) p->pos.y += dy;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 1;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      PlaySound(SE_CHILDRE_ORAORA);
      if (p->work[2] != 0) SET_FACING_2(p, !(p->flags & X_FLIP));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      SetSpriteAnimation(p, sChildreMissileMotions[p->work[2]]);
      if (p->work[2] == 1 || p->work[2] == 2 || p->work[2] == 3 || p->work[2] == 4) {
        PlaySound(SE_UNK_64);
        CreateChildreMissile(p->pos.x, p->pos.y - PIXEL(26), (p->flags & X_FLIP) != 0);
      }
      p->work[3] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || p->work[2] == 5) {
        if (IsSpriteAnimEnd(p)) {
          if (++p->work[2] == 6) {
            p->mode[1] = 0, p->mode[2] = 0;
          } else {
            p->mode[2] = 3;
          }
        }
      } else if (--p->work[3] == 0) {
        p->work[2]++;
        p->mode[2] = 3;
      }
      break;
    }
  }
}

// ゼロに背を向けていたら跳ねて振り向き, 耳に氷をためて叫ぶ
static void Childre_StartEarShot(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      bool32 isPlayerRight;
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      p->work[2] = 0;
      isPlayerRight = pZero2->pos.x - p->pos.x < 0;
      if (p->flags & X_FLIP) {
        if (!isPlayerRight) {
          goto _MODE2;
        }
      } else {
        if (isPlayerRight) {
        _MODE2:
          p->mode[2] += 2;
          break;
        }
      }
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 8));
      VELOCITY(p)->y = -PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = (p->home).y - p->pos.y;
      if (dy < 0) p->pos.y += dy;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 1;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 19));
      if (p->work[2] != 0) SET_FACING_2(p, !(p->flags & X_FLIP));
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 3));
      p->work[2] = 0;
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
      PlaySound(SE_CHILDRE_KURAE);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 14, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 耳から氷の刃を撃つ, ランクA以上ならスーパーイヤーショットになる
static void Childre_EarShot(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      if ((gScore.total)->rank > RANK_B) {
        Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[12]);
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 23));
      } else {
        Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[9]);
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 20));
      }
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
      PlaySound(SE_UNK_6b);
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      if ((gScore.total)->rank > RANK_B) {
        s32 x = p->pos.x - PIXEL(76);
        if (p->flags & X_FLIP) x = p->pos.x + PIXEL(76);
        createEarShot(x, p->pos.y - PIXEL(12), (p->flags & X_FLIP) != 0, TRUE);
      } else {
        s32 x = p->pos.x - PIXEL(37);
        if (p->flags & X_FLIP) x = p->pos.x + PIXEL(37);
        createEarShot(x, p->pos.y - PIXEL(13), (p->flags & X_FLIP) != 0, FALSE);
      }
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 21));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 15, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 耳を元に戻して待機に戻る
static void Childre_EndEarShot(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sChildreHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 22));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 斬られて分かれた体の片割れ, 滑りながら止まり, 本体が消えると一緒に消える
static void Childre_SlashedHalf(Childre* p) {
  Childre* q = (Childre*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = q->uniqueID;
      EXIT_BODY(p);
      SET_FACING_2(p, (q->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, p->work[3] ? Q8(0.961) : Q8(0.98));
      _FUN_0801779c(p);
      if (q->mode[0] == ENTITY_EXIT) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_BOSS_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 炎を受けてひるみ, 部屋の中に戻されて床まで落ちる
static void Childre_Stun(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_CHILDRE_STUN);
      p->flags |= DISPLAY;
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 31));
      p->work[2] = 16;
      VELOCITY(p)->y = 0;
      p->pos.y += PIXEL(8);
      if (p->pos.x > (p->home).x + PIXEL(96)) {
        p->pos.x = (p->home).x + PIXEL(96);
      } else if (p->pos.x < (p->home).x - PIXEL(96)) {
        p->pos.x = (p->home).x - PIXEL(96);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      s32 bottom;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      bottom = (p->home).y + PIXEL(8);
      dy = bottom - p->pos.y;
      if ((dy < 0) && (VELOCITY(p)->y > 0)) p->pos.y += dy;
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        if ((dy < 0) && (VELOCITY(p)->y > 0)) {
          p->mode[1] = 0, p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

// 攻撃を受けた向きと反対へ弾き飛ばされ, 床に落ちる
static void Childre_KnockBack(Childre* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_CHILDRE_STUN);
      p->flags |= DISPLAY;
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 31));
      p->pos.y += PIXEL(8);
      VELOCITY(p)->x = p->pos.x - (p->hitFrom).x;
      {
        s32 y = p->pos.y - PIXEL(48);
        VELOCITY(p)->y = y - (p->hitFrom).y;
      }
      n = (VELOCITY(p)->x >> 8) * (VELOCITY(p)->x >> 8);
      n += (VELOCITY(p)->y >> 8) * (VELOCITY(p)->y >> 8);
      n = Sqrt(n) << 8;
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = (VELOCITY(p)->x << 8) / n;
      VELOCITY(p)->y = (VELOCITY(p)->y << 8) / n;
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, PIXEL(5.5));
      VELOCITY(p)->y = Q8_MUL(VELOCITY(p)->y, PIXEL(5.5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 bottom;
      p->pos.x += VELOCITY(p)->x;
      if (p->pos.x > (p->home).x + PIXEL(96)) {
        p->pos.x = (p->home).x + PIXEL(96);
      } else if (p->pos.x < (p->home).x - PIXEL(96)) {
        p->pos.x = (p->home).x - PIXEL(96);
      }
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      bottom = (p->home).y + PIXEL(8);
      n = bottom - p->pos.y;
      if ((n < 0) && (VELOCITY(p)->y > 0)) p->pos.y += n;
      UpdateSpriteAnimation(p);
      if ((n < 0) && (VELOCITY(p)->y > 0)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 倒れてイベントの合図を待ち, 爆発する
static void Childre_Death0(Childre* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->work[2] = 80;
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 31));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->link = CreateBossExplosion((Entity*)p, (Coords32*)&sChildre_ExplosionOffsets[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((p->link)->mode[0] >= 2) {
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

// 斬られて倒されたとき, 体を2つに分けて滑らせてから爆発する
static void Childre_Death1(Childre* p) {
  Coords32 c;
  bool16 n;
  switch (p->mode[2]) {
    case 0: {
      Childre* q;
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      PlaySound(SE_LIGHT);
      n = p->attackedFromRight;
      q = AllocEntityLast(gBossHeaderPtr);
      if (q != NULL) {
        INIT_BOSS_ROUTINE(q, BOSS_CHILDRE);
        q->pos.x = p->pos.x;
        q->pos.y = p->pos.y;
        // FAKEMATCH(plus-minus-n)
        VELOCITY(q)->x = PIXEL(1);
        VELOCITY(q)->x -= n * PIXEL(2);
        q->owner = (Entity*)p;
        q->work[0] = 1;
        q->work[3] = ((p->flags >> 4) % 2) ^ n;
      }
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 10));
      EXIT_BODY(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(1);
      VELOCITY(p)->x -= n * PIXEL(2);
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(16);
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), n);
      p->work[2] = 50;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      u8 right;
      p->pos.x += VELOCITY(p)->x;
      // FAKEMATCH(is-behind-temp): 後ろから被弾したか
      right = p->attackedFromRight;
      if (IS_BEHIND(p, right)) {
        VELOCITY(p)->x = Q8_MUL(Q8(0.98), VELOCITY(p)->x);
      } else {
        VELOCITY(p)->x = Q8_MUL(Q8(0.961), VELOCITY(p)->x);
      }
      p->work[2]--;
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->link = CreateBossExplosion((Entity*)p, (Coords32*)&sChildre_ExplosionOffsets[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((p->link)->mode[0] >= 2) {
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

static const HitboxDef sChildreHitboxDefs[16] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-13), PIXEL(20), PIXEL(26)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x08,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-13), PIXEL(20), PIXEL(26)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(19), PIXEL(21)},
           },
    [4] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x08,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(19), PIXEL(21)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 4,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-18), PIXEL(16), PIXEL(56)},
           },
    [6] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x08,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-38), PIXEL(18), PIXEL(24)},
           },
    [7] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-18), PIXEL(16), PIXEL(56)},
           },
    [8] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x08,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-38), PIXEL(18), PIXEL(24)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-13), PIXEL(20), PIXEL(26)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-16), PIXEL(-14), PIXEL(48), PIXEL(14)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x08,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-13), PIXEL(20), PIXEL(26)},
           },
    [12] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-13), PIXEL(20), PIXEL(26)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-34), PIXEL(-11), PIXEL(82), PIXEL(14)},
           },
    [14] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-14), PIXEL(-12), PIXEL(43), PIXEL(34)},
           },
    [15] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x08,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-13), PIXEL(20), PIXEL(26)},
           },
};  // 0x08361EAC

// ゼロとの距離ごとに乱数 (0-15) で選ぶ攻撃, 0, 1: 跳ねてゼロに近づく (0 と 1 で回り込む向きが違う) 2: ミサイル 3: イヤーショット
const u8 gChildreAttacksNear[16] = {0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3};
const u8 gChildreAttacksMiddle[16] = {0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3};
const u8 gChildreAttacksFar[16] = {0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3};

// 攻撃ごとに最初のモード
const u8 gChildreAttackModes[4] = {2, 2, 12, 13};

static const u8 sChildreInitModes[4] = {1, 16, 0, 0};

static const Coords32 sChildre_ElfxOffsets = {PIXEL(0), -PIXEL(16)};

static const MotionID sChildreIceDebrisMotion = MOTION(OM038_UNK, 1);

// ミサイルを撃つときのモーション, 0 と 5 は構えと戻り, 1-4 で1発ずつ撃つ
static const MotionID sChildreMissileMotions[6] = {
    MOTION(CM164_CHILDRE, 16),
    MOTION(CM164_CHILDRE, 17),
    MOTION(CM164_CHILDRE, 17),
    MOTION(CM164_CHILDRE, 17),
    MOTION(CM164_CHILDRE, 17),
    MOTION(CM164_CHILDRE, 18),
};  // 0x0836206E

static const Coords32 sChildre_ExplosionOffsets[2] = {
    {PIXEL(2), -PIXEL(24)},
    {PIXEL(6), -PIXEL(25)},
};  // 0x0836207C
