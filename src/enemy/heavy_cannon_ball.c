#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct HeavyCannonBall {
  HITBOX_ENTITY_HDR;        // 0x00
  bool8 attackedFromRight;  // 0xB4, 白くなる攻撃を受けたとき, 攻撃してきた相手が右にいたか
  u8 unk_b5[15];            // 0xB5
} HeavyCannonBall;
static_assert(sizeof(HeavyCannonBall) == sizeof(Enemy));

typedef void (*HeavyCannonBallFunc)(HeavyCannonBall*);

static void HeavyCannonBall_OnHit(HitboxBody*, Coords32*, Coords32*);

static void HeavyCannonBall_Init(HeavyCannonBall*);
static void HeavyCannonBall_Update(HeavyCannonBall*);
static bool8 FUN_0807ab30(HeavyCannonBall*);
static void HeavyCannonBall_Die(HeavyCannonBall*);

const EnemyRoutine gHeavyCannonBallRoutine = {
    [ENTITY_INIT] = (void*)HeavyCannonBall_Init,
    [ENTITY_UPDATE] = (void*)HeavyCannonBall_Update,
    [ENTITY_DIE] = (void*)HeavyCannonBall_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateHeavyCannonBall(s32 x, s32 y, u8 kind) {
  HeavyCannonBall* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_HEAVY_CANNON_BALL);
    p->work[0] = 0, p->work[2] = kind;
    p->pos.x = x, p->pos.y = y;
  }
}

static void FUN_0807acd0(HeavyCannonBall*);

static const HeavyCannonBallFunc sHeavyCannonBallUpdates1[2] = {
    FUN_0807acd0,
    FUN_0807acd0,
};

static void HeavyCannonBall_Mode0(HeavyCannonBall*);
static void HeavyCannonBall_Mode1(HeavyCannonBall*);

static const HeavyCannonBallFunc sHeavyCannonBallUpdates2[2] = {
    HeavyCannonBall_Mode0,
    HeavyCannonBall_Mode1,
};

static const HitboxDef sHeavyCannonBallHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
};  // 0x08367784

static const u8 sHeavyCannonBallInitModes[2] = {0, 0};  // 0x083677CC

static const MotionID sHeavyCannonBallMotions[3] = {
    MOTION(OM056_HEAVY_CANNON, 5),
    MOTION(OM056_HEAVY_CANNON, 5),
    MOTION(OM056_HEAVY_CANNON, 5),
};

// 白くなる攻撃を受けたら相手のいる側を覚え, 当たった相手の体力が尽きていたら work[2] を 0xFF にする
static void HeavyCannonBall_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Entity* attacker = (body->opponent)->owner;
  HeavyCannonBall* p = (HeavyCannonBall*)body->owner;
  if (body->hitStatus & BODY_STATUS_WHITE) p->attackedFromRight = (attacker->pos.x - p->pos.x > 0);
  if ((body->hitStatus & BODY_STATUS_HIT) && ((HitboxEntity*)attacker)->body.hp == 0) p->work[2] = 0xFF;
}

static bool8 FUN_0807ab30(HeavyCannonBall* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    HeavyCannonBall_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void HeavyCannonBall_Init(HeavyCannonBall* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sHeavyCannonBallInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sHeavyCannonBallHitboxDefs, 10, HeavyCannonBall_OnHit);
  p->renderPrio = 30;
  HeavyCannonBall_Update(p);
}

static void HeavyCannonBall_Update(HeavyCannonBall* p) {
  bool8 killed;
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  killed = FUN_0807ab30(p);
  if (!killed) {
    (sHeavyCannonBallUpdates1[p->mode[1]])(p);
    (sHeavyCannonBallUpdates2[p->mode[1]])(p);
  }
}

static void HeavyCannonBall_Die(HeavyCannonBall* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y;
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sHeavyCannonBallMotions, 3);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

static void FUN_0807acd0(HeavyCannonBall* p) {}

// 転がって跳ねる砲弾, 床で跳ね返り坂で速さを変え, 壁やロッドで向きを変え, 5 回跳ねるか時間切れで爆発する
static void HeavyCannonBall_Mode0(HeavyCannonBall* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sHeavyCannonBallHitboxDefs[1]);
      p->renderPrio = 31;
      SET_FACING(p, p->work[2]);
      SetSpriteAnimation(p, MOTION(OM056_HEAVY_CANNON, 4));
      p->work[2] = 0;
      p->work[3] = 255;
      VELOCITY(p)->y = 0;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(1.5);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(1.5) * 2 : 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool8 bounced = FALSE;
      s32 d, fy;
      if (((p->body).status & (BODY_STATUS_WHITE | BODY_STATUS_RECOILED)) == (BODY_STATUS_WHITE | BODY_STATUS_RECOILED)) {
        // FAKEMATCH(is-behind-temp): 後ろから被弾したか
        bool8 fromRight = p->attackedFromRight;
        if (IS_BEHIND(p, fromRight)) {
          VELOCITY(p)->x = VELOCITY(p)->x;
        } else {
          VELOCITY(p)->x = -VELOCITY(p)->x;
        }
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) {
        d = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(6));
        if (d < 0) {
          if (VELOCITY(p)->y > PIXEL(2.75)) {
            PlaySound(SE_UNK_105);
            bounced = TRUE;
            VELOCITY(p)->y = Q8_MUL(-VELOCITY(p)->y, Q8(0.75));
          } else {
            if (VELOCITY(p)->y > PIXEL(1)) PlaySound(SE_UNK_105);
            VELOCITY(p)->y = 0;
          }
          p->pos.y += d;
          if (VELOCITY(p)->x < 0) {
            d = Collision_FindFloorY(p->pos.x - PIXEL(0.25), p->pos.y);
            fy = d - PIXEL(6);
            d = fy - p->pos.y;
            if ((d >= -PIXEL(16)) && (d < PIXEL(16))) {
              if (d < 0) d /= 4;
              VELOCITY(p)->x -= d;
            }
          } else {
            d = Collision_FindFloorY(p->pos.x + PIXEL(0.25), p->pos.y);
            fy = d - PIXEL(6);
            d = fy - p->pos.y;
            if ((d >= -PIXEL(16)) && (d < PIXEL(16))) {
              if (d < 0) d /= 4;
              VELOCITY(p)->x += d;
            }
          }
        }
      }
      if ((VELOCITY(p)->y >= -PIXEL(1)) && (VELOCITY(p)->y < PIXEL(1))) {
        if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8))) {
          p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(6);
          VELOCITY(p)->y = 0;
        }
      }
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x < 0) {
        if (Collision_GetAttrAt(p->pos.x - PIXEL(8), p->pos.y - PIXEL(8))) {
          bounced = TRUE;
          PlaySound(SE_UNK_105);
          VELOCITY(p)->x = -VELOCITY(p)->x;
          if ((VELOCITY(p)->y > -PIXEL(3)) && (VELOCITY(p)->y <= 0)) VELOCITY(p)->y = -PIXEL(3);
        }
      } else {
        if (Collision_GetAttrAt(p->pos.x + PIXEL(8), p->pos.y - PIXEL(8))) {
          bounced = TRUE;
          PlaySound(SE_UNK_105);
          VELOCITY(p)->x = -VELOCITY(p)->x;
          if ((VELOCITY(p)->y > -PIXEL(3)) && (VELOCITY(p)->y <= 0)) VELOCITY(p)->y = -PIXEL(3);
        }
      }
      if (((pZero2->body).status & BODY_STATUS_WHITE) && ((p->body).status & BODY_STATUS_HIT)) {
        PlaySound(SE_UNK_105);
        VELOCITY(p)->x = -VELOCITY(p)->x;
      }
      p->work[3]--;
      p->work[2] += bounced;
      if (p->work[2] > 4 || p->work[3] == 0) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        break;
      }
      if (VELOCITY(p)->x < 0) {
        SET_FACING(p, FALSE);
      } else {
        SET_FACING(p, TRUE);
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
        break;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 当たり判定を消し, 点滅しながら落ちて, 画面から離れたら消える
static void HeavyCannonBall_Mode1(HeavyCannonBall* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->work[2]++;
      if (p->work[2] & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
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
