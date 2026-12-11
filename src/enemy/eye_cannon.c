#include "constants/flag.h"
#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "score.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct EyeCannon {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, 属性攻撃を受けたときのエフェクト
  u8 unk_b8[12];      // 0xB8
} EyeCannon;
static_assert(sizeof(EyeCannon) == sizeof(Enemy));

typedef void (*EyeCannonFunc)(EyeCannon*);

static void EyeCannon_Init(EyeCannon*);
static void EyeCannon_Update(EyeCannon*);
static void EyeCannon_Die(EyeCannon*);
static bool8 FUN_08084744(EyeCannon*);
static void EyeCannon_ApplyElementHit(EyeCannon*);

const EnemyRoutine gEyeCannonRoutine = {
    [ENTITY_INIT] = (void*)EyeCannon_Init,
    [ENTITY_UPDATE] = (void*)EyeCannon_Update,
    [ENTITY_DIE] = (void*)EyeCannon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void EyeCannon_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  // NOP
  return;
}

static bool8 FUN_08084708(EyeCannon* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    EyeCannon_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void FUN_08084934(EyeCannon*);
static void FUN_08084930(EyeCannon*);

static const EyeCannonFunc sEyeCannonUpdates1[6] = {
    FUN_08084934,
    FUN_08084930,
    FUN_08084930,
    FUN_08084930,
    FUN_08084930,
    FUN_08084930,
};

static void EyeCannon_Mode0(EyeCannon*);
static void EyeCannon_Mode1(EyeCannon*);
static void EyeCannon_Mode2(EyeCannon*);
static void EyeCannon_Mode3(EyeCannon*);
static void EyeCannon_Mode4(EyeCannon*);
static void EyeCannon_Mode5(EyeCannon*);

static const EyeCannonFunc sEyeCannonUpdates2[6] = {
    EyeCannon_Mode0,
    EyeCannon_Mode1,
    EyeCannon_Mode2,
    EyeCannon_Mode3,
    EyeCannon_Mode4,
    EyeCannon_Mode5,
};

static void EyeCannon_Death0(EyeCannon*);

static const EyeCannonFunc sEyeCannonDeads[1] = {
    EyeCannon_Death0,
};

static const HitboxDef sEyeCannonHitboxDefs[3] = {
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
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(18), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(18), PIXEL(20), PIXEL(20)},
     },
};

static const u32 sEyeCannonDestroyedFlags[4] = {
    FLAG_EYE_CANNON_0_DESTROYED,
    FLAG_EYE_CANNON_1_DESTROYED,
    FLAG_EYE_CANNON_2_DESTROYED,
    FLAG_EYE_CANNON_3_DESTROYED,
};

static const Coords32 sEyeCannonElementCoord = {PIXEL(0), PIXEL(18)};

static const u8 sEyeCannonShotAngles[4] = {
    249,
    135,
    224,
    160,
};

static const MotionID sEyeCannonMotions[3] = {
    MOTION(102, 5),
    MOTION(102, 6),
    MOTION(102, 7),
};

// 凍っている間は更新を止める
static bool8 FUN_08084744(EyeCannon* p) {
  if (p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sEyeCannonUpdates1[p->mode[1]])(p);
          (sEyeCannonUpdates2[p->mode[1]])(p);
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
  }
  return FALSE;
}

static void EyeCannon_ApplyElementHit(EyeCannon* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sEyeCannonElementCoord);
    if (p->elfx != NULL) p->mode[1] = 0, p->mode[2] = 0;
  }
}

static void EyeCannon_Init(EyeCannon* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1;
  if (p->work[0] != 0 && FLAG(gRunProgress.progress.flags, sEyeCannonDestroyedFlags[p->work[0] - 1])) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sEyeCannonHitboxDefs, 7, EyeCannon_OnHit);
  p->elfx = NULL;
  p->pos.y = Collision_FindCeilingY(p->pos.x, p->pos.y);
  EyeCannon_Update(p);
}

static void EyeCannon_Update(EyeCannon* p) {
  if (FUN_08084708(p)) return;
  EyeCannon_ApplyElementHit(p);
  if (FUN_08084744(p)) return;
  (sEyeCannonUpdates1[p->mode[1]])(p);
  (sEyeCannonUpdates2[p->mode[1]])(p);
}

static void EyeCannon_Die(EyeCannon* p) { (sEyeCannonDeads[p->mode[1]])(p); }

static void FUN_08084930(EyeCannon* p) {}

static void FUN_08084934(EyeCannon* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sEyeCannonHitboxDefs[1]);
    if (!IsFrozen(p)) p->mode[1] = 1, p->mode[2] = 0;
  }
}

static void EyeCannon_Mode0(EyeCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM102_EYE_CANNON, 0));
      Hitbox_SetDefs(&p->body, &sEyeCannonHitboxDefs[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 前方 16〜120 ドット, 下 0〜112 ドットにゼロが入ったら見つけ (モード 5), 128 フレームでモード 2 へ
static void EyeCannon_Mode1(EyeCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sEyeCannonHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM102_EYE_CANNON, 1));
      p->work[2] = 128;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!(p->flags & X_FLIP)) {
        s32 dx = pZero2->pos.x - p->pos.x;
        if ((dx >= -PIXEL(120)) && (dx < -PIXEL(16))) {
          s32 dy = pZero2->pos.y - p->pos.y;
          if ((dy >= 0) && (dy < PIXEL(112))) p->mode[1] = 5, p->mode[2] = 0;
        }
      } else {
        s32 dx = pZero2->pos.x - p->pos.x;
        if ((dx >= PIXEL(16)) && (dx < PIXEL(120))) {
          s32 dy = pZero2->pos.y - p->pos.y;
          if ((dy >= 0) && (dy < PIXEL(112))) p->mode[1] = 5, p->mode[2] = 0;
        }
      }
      if (--p->work[2] == 0) p->mode[1] = 2, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 振り返ってから 16 フレーム待ち, モード 1 に戻る
static void EyeCannon_Mode2(EyeCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM102_EYE_CANNON, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      SET_FACING(p, !(p->flags & X_FLIP));
      SetSpriteAnimation(p, MOTION(OM102_EYE_CANNON, 0));
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

// 32 フレーム待ってからレモン弾を 2 発撃ち, アニメが終わったらモード 4 へ
static void EyeCannon_Mode3(EyeCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      Coords32 c;
      // FAKEMATCH(plus-minus-n)
      c.x = p->pos.x - PIXEL(4);
      c.x += (p->flags & X_FLIP) ? PIXEL(4) * 2 : 0;
      c.y = p->pos.y + PIXEL(21);
      CreateLemon(&c, PIXEL(3), sEyeCannonShotAngles[(p->flags >> 4) & 1]);
      // FAKEMATCH(plus-minus-n)
      c.x = p->pos.x - PIXEL(1);
      c.x += (p->flags & X_FLIP) ? PIXEL(1) : 0;
      c.y = p->pos.y + PIXEL(27);
      CreateLemon(&c, PIXEL(3), sEyeCannonShotAngles[(p->flags & X_FLIP) ? 3 : 2]);
      PlaySound(SE_ENEMY_SHOT);
      SetSpriteAnimation(p, MOTION(OM102_EYE_CANNON, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 4, p->mode[2] = 0;
      break;
    }
  }
}

// 96 フレームでモード 3 へ, その間にゼロが前方 16〜120 ドット, 下 0〜112 ドットの外に出たらモード 1 に戻る
static void EyeCannon_Mode4(EyeCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 96;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[1] = 3, p->mode[2] = 0;
      if (!(p->flags & X_FLIP)) {
        s32 dx = pZero2->pos.x - p->pos.x;
        if (!(((dx >= -PIXEL(120)) && (dx <= -PIXEL(16))) && ((pZero2->pos.y - p->pos.y >= 0) && (pZero2->pos.y - p->pos.y <= PIXEL(112))))) p->mode[1] = 1, p->mode[2] = 0;
      } else {
        s32 dx = pZero2->pos.x - p->pos.x;
        if (!(((dx >= PIXEL(16)) && (dx <= PIXEL(120))) && ((pZero2->pos.y - p->pos.y >= 0) && (pZero2->pos.y - p->pos.y <= PIXEL(112))))) p->mode[1] = 1, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ゼロを見つけて音を鳴らし, アニメが終わったらモード 3 へ
static void EyeCannon_Mode5(EyeCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_CAMERA_BEEP);
      SetSpriteAnimation(p, MOTION(OM102_EYE_CANNON, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

// 倒されたら爆発して消え, 配置で決まったフラグを立てて二度と出てこないようにする
static void EyeCannon_Death0(EyeCannon* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y + PIXEL(18);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sEyeCannonMotions, 3);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  TryDropItem(3, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  if (p->work[0] != 0) SET_FLAG(gRunProgress.progress.flags, sEyeCannonDestroyedFlags[p->work[0] - 1]);
}
