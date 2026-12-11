#include "boss/glacierle.h"

#include "boss.h"
#include "element.h"
#include "enemy.h"
#include "enemy/glacierle_arm.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "player.h"
#include "player/zero_mode.h"
#include "quake.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "tile.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

typedef void (*GlacierleFunc)(Glacierle*);

void CreateGlacierleIcicle(Entity* e, s32 x, s32 y);
void CreateGlacierleIceShard(s32 x, s32 y, s32 dx, s32 dy);

static const u8 sGlacierleInitModes[2];
static const HitboxDef sGlacierleHitboxDefs[];
static const Coords32 sGlacierleElementCoord;
static const u8 sGlacierleModes[3][16];
static const u8 sGlacierlePressStartHitboxes[3];
static const u8 sGlacierleIceCarnivalStartHitboxes[4];
static const u8 sGlacierleHammerPunchStartHitboxes[4];
static const u8 sGlacierleIceRainJumpHitboxes[5];
static const u8 sGlacierlePressLandHitboxes[3];
static const u8 sGlacierleTurnHitboxes[3];
static const Coords32 sGlacierleExplosionCoords[2];
static const u8 sGlacierleRetractArmHitboxes[5];
static const u8 sGlacierleWalkHitboxes[8];
static const u8 sGlacierleIceRainDropHitboxes[2];
static const s16 sGlacierleShoulderOffsets[2][2];
static const u8 sGlacierleIceRainHangHitboxes[5];
static const u8 sGlacierlePressJumpHitboxes[3];
static const MotionID sGlacierleSwingMotions[8];
static const u8 sGlacierleSwingDurations[8];
static const s16 sGlacierleSwingSuckerXs[8];
static const u8 sGlacierleSwingAngles[8];
static const s16 sGlacierleIceShardSpeeds[3][2];
static const s16 sGlacierleIceShardOffsets[3][2];

static void Glacierle_Init(Glacierle* p);
static void Glacierle_Update(Glacierle* p);
static void Glacierle_Die(Glacierle* p);

// *flags8 にビットを立てる, prevMode へのアクセスが不自然なのでそれを誤魔化すもの、 自然な形がわかったら削除したい
static inline void SetBits8(u8* flags8, u32 bits) {
  u32 v = *flags8 | bits;
  *flags8 = v;
}

const BossRoutine gGlacierleRoutine = {
    [ENTITY_INIT] = (void*)Glacierle_Init,
    [ENTITY_UPDATE] = (void*)Glacierle_Update,
    [ENTITY_DIE] = (void*)Glacierle_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// ゼロとの距離に応じて次の技を乱数で選ぶ, 同じ技は続けて2回まで, アイスカーニバルは A ランク以上
static void Glacierle_ChooseNextMode(Glacierle* p) {
  s32 dist;
  u32 idx;
  dist = abs(p->pos.x - pZero2->pos.x);
  if (dist < PIXEL(96)) {
    dist = 0;
  } else if (dist < PIXEL(176)) {
    dist = 1;
  } else {
    dist = 2;
  }
  do {
    idx = RANDOM(gRng) & 0xF;
  } while ((p->prevMode == sGlacierleModes[dist][idx] && p->repeatCount != 0) || (sGlacierleModes[dist][idx] == 15 && (gScore.total)->rank <= RANK_B));
  if (p->prevMode == sGlacierleModes[dist][idx]) {
    p->repeatCount++;
  } else {
    p->prevMode = sGlacierleModes[dist][idx];
    p->repeatCount = 0;
  }
  p->mode[1] = sGlacierleModes[dist][idx], p->mode[2] = 0;
}

static void Glacierle_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  Entity* q = (Entity*)body->opponent->owner;
  Glacierle* p = (Glacierle*)body->owner;

  if (body->hitStatus & BODY_STATUS_WHITE) {
    (p->hitFrom).x = q->pos.x;
    (p->hitFrom).y = q->pos.y;
    p->attackedFromRight = p->pos.x < q->pos.x;
  }
}

static bool8 Glacierle_CheckDeath(Glacierle* p) {
  u32* status = &(p->body).status;

  if (((*status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    PlaySound(SE_GLACIERLE_DEATH);
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    if (*status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    Glacierle_Die(p);
    return TRUE;
  }

  return FALSE;
}

static void Glacierle_Init(Glacierle* p) {
  u32 mask = 0xFF;

  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sGlacierleInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  ResetBossBody((void*)p, &sGlacierleHitboxDefs[0], 64);
  HitboxBody_SetOnHit(Glacierle_OnHit, &p->body);
  p->elfx = NULL;
  if (p->work[0] == 0) {
    s32 n, left;
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    n = Collision_FindCeilingY(p->pos.x, p->pos.y);
    left = Collision_FindLeftWallX(p->pos.x, n);
    n = Collision_FindRightWallX(p->pos.x, n);
    p->centerX = (left + n) / 2;
    CreateGlacierleIcicle((Entity*)p, p->centerX - PIXEL(96), p->pos.y);
    CreateGlacierleIcicle((Entity*)p, p->centerX - PIXEL(32), p->pos.y);
    CreateGlacierleIcicle((Entity*)p, p->centerX + PIXEL(32), p->pos.y);
    CreateGlacierleIcicle((Entity*)p, p->centerX + PIXEL(96), p->pos.y);
    p->stateFlags = GLACIERLE_ARMS_ON_BODY;
    SetBits8(&p->prevMode, mask);
    p->repeatCount = 0;
    LOAD_OBJECT_GRAPHIC(OM089_GLACIERLE_HAND);
    LOAD_OBJECT_GRAPHIC(OM090_ICICLE);
  }
  Glacierle_Update(p);
}

static void Glacierle_ApplyElementHit(Glacierle* p);
static void Glacierle_TryMakeFlinch(Glacierle* p);
static void nop_08057cfc(Glacierle* p);

static void Glacierle_Neutral(Glacierle* p);
static void Glacierle_Appear(Glacierle* p);
static void Glacierle_Turn(Glacierle* p);
static void Glacierle_Walk(Glacierle* p);
static void Glacierle_CactusPressStart(Glacierle* p);
static void Glacierle_CactusPressJump(Glacierle* p);
static void Glacierle_CactusPressFall(Glacierle* p);
static void Glacierle_CactusPressLand(Glacierle* p);
static void Glacierle_HammerPunchStart(Glacierle* p);
static void Glacierle_HammerPunch(Glacierle* p);
static void Glacierle_HammerPunchPull(Glacierle* p);
static void Glacierle_IceRainJump(Glacierle* p);
static void Glacierle_IceRainHang(Glacierle* p);
static void Glacierle_IceRain(Glacierle* p);
static void Glacierle_IceRainDrop(Glacierle* p);
static void Glacierle_IceCarnivalStart(Glacierle* p);
static void Glacierle_IceCarnival(Glacierle* p);
static void Glacierle_RetractArm(Glacierle* p);
static void Glacierle_SlashedHalf(Glacierle* p);
static void Glacierle_Stun(Glacierle* p);
static void Glacierle_KnockBackDamage(Glacierle* p);

static void Glacierle_Update(Glacierle* p) {
  // clang-format off
  static const GlacierleFunc sGlacierleUpdates1[21] = {
      Glacierle_TryMakeFlinch,
      nop_08057cfc,
      Glacierle_TryMakeFlinch,
      Glacierle_TryMakeFlinch,
      Glacierle_TryMakeFlinch,
      Glacierle_TryMakeFlinch,
      Glacierle_TryMakeFlinch,
      Glacierle_TryMakeFlinch,
      Glacierle_ApplyElementHit,
      Glacierle_ApplyElementHit,
      Glacierle_ApplyElementHit,
      Glacierle_TryMakeFlinch,
      Glacierle_ApplyElementHit,
      Glacierle_ApplyElementHit,
      Glacierle_ApplyElementHit,
      Glacierle_ApplyElementHit,
      Glacierle_ApplyElementHit,
      Glacierle_ApplyElementHit,
      nop_08057cfc,
      nop_08057cfc,
      Glacierle_ApplyElementHit,
  };
  // clang-format on

  // clang-format off
  static const GlacierleFunc sGlacierleUpdates2[21] = {
      Glacierle_Neutral,
      Glacierle_Appear,
      Glacierle_Turn,
      Glacierle_Walk,
      Glacierle_CactusPressStart,
      Glacierle_CactusPressJump,
      Glacierle_CactusPressFall,
      Glacierle_CactusPressLand,
      Glacierle_HammerPunchStart,
      Glacierle_HammerPunch,
      Glacierle_HammerPunchPull,
      Glacierle_IceRainJump,
      Glacierle_IceRainHang,
      Glacierle_IceRain,
      Glacierle_IceRainDrop,
      Glacierle_IceCarnivalStart,
      Glacierle_IceCarnival,
      Glacierle_RetractArm,
      Glacierle_SlashedHalf,
      Glacierle_Stun,
      Glacierle_KnockBackDamage,
  };
  // clang-format on

  if (p->elfx != NULL) {
    if (Element_IsEffectDone(p->elfx)) p->elfx = NULL;
  }
  if (Glacierle_CheckDeath(p)) {
    return;
  }
  (sGlacierleUpdates1[p->mode[1]])(p);
  (sGlacierleUpdates2[p->mode[1]])(p);
}

static void Glacierle_Death0(Glacierle* p);
static void Glacierle_Death1(Glacierle* p);

static void Glacierle_Die(Glacierle* p) {
  static const GlacierleFunc sGlacierleDeads[2] = {
      Glacierle_Death0,
      Glacierle_Death1,
  };
  (sGlacierleDeads[p->mode[1]])(p);
}

static void nop_08057cfc(Glacierle* p) {}

static void Glacierle_ApplyElementHit(Glacierle* p) {
  if (((p->body).status & BODY_STATUS_WHITE) && (p->elfx == NULL)) {
    p->elfx = (void*)Element_ApplyEffect(25, (HitboxEntity*)p, &sGlacierleElementCoord);
  }
}

// 0x08057D30
static void Glacierle_TryMakeFlinch(Glacierle* p) {
  if ((p->body).status & BODY_STATUS_WHITE) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 20, p->mode[2] = 0;
    }
    if (p->elfx == NULL) {
      p->elfx = (void*)Element_ApplyEffect(25, (HitboxEntity*)p, &sGlacierleElementCoord);
      if (p->elfx != NULL) {
        p->mode[1] = 19, p->mode[2] = 0;
      }
    }
  }
}

static void Glacierle_Neutral(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 24;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool8 isZeroRight;
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[1]);
      UpdateSpriteAnimation(p);

      // FAKEMATCH(is-behind-temp): ゼロが後ろにいるか
      isZeroRight = p->pos.x < pZero2->pos.x;
      if (p->flags & X_FLIP) {
        if (!isZeroRight) goto _MODE2;
      } else if (isZeroRight) {
      _MODE2:
        p->mode[1] = 2;
        p->mode[2] = 0;
      }

      p->work[2]--;
      if (p->work[2] == 0) {
        if (!((pZero2->body).status & BODY_STATUS_DEAD) && ((pZero2->body).hp != 0)) {
          Glacierle_ChooseNextMode(p);
        }
      }
      break;
    }
  }
}

// 戦闘開始時の演出, 名乗りを上げて地面を踏み鳴らし, スクリプトが終わったら待機に移る
static void Glacierle_Appear(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      PlaySound(SE_GLACIERLE_PREBATTLE);
      p->work[2] = 40;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 26));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->work[2] = 32;
      PlaySound(SE_HANU_REFLECT);
      AppendQuake(3, &p->pos);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 8: {
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 0, p->mode[2] = 1;
        p->work[2] = 24;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ゼロのほうへ振り向いて待機に戻る
static void Glacierle_Turn(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierleTurnHitboxes[p->motion.cmdIdx]]);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[1]);
      SET_FACING_2(p, !(p->flags & X_FLIP));
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 0));
      UpdateSpriteAnimation(p);
      p->mode[1] = 0, p->mode[2] = 1;
      break;
    }
  }
}

// 向いている方へ歩く, 壁に当たるか約2秒歩いたら待機に戻る
static void Glacierle_Walk(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 x;
      x = p->pos.x - PIXEL(50);
      if (p->flags & X_FLIP) x = p->pos.x + PIXEL(50);
      if (Collision_GetAttrAt(x, p->pos.y - PIXEL(16))) {
        UpdateSpriteAnimation(p);
        p->mode[1] = 0, p->mode[2] = 0;
        p->repeatCount = 10;
        break;
      }
      p->work[2] = 128;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(0.75);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(0.75) * 2 : 0;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool32 wall = FALSE;
      s32 x;
      x = p->pos.x - PIXEL(50);
      if (p->flags & X_FLIP) x = p->pos.x + PIXEL(50);
      if (Collision_GetAttrAt(x, p->pos.y - PIXEL(16))) wall = TRUE;
      if (p->work[2] != 0) p->work[2]--;
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx != 1 && p->motion.cmdIdx != 5 && !wall) {
        p->pos.x += VELOCITY(p)->x;
      }
      if ((p->motion.cmdIdx == 0 && p->motion.duration == 1) || (p->motion.cmdIdx == 4 && p->motion.duration == 1)) {
        PlaySound(SE_GLACIERLE_METAL);
      }
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierleWalkHitboxes[p->motion.cmdIdx]]);
      if (wall) {
        p->mode[1] = 0, p->mode[2] = 0;
      } else if (p->work[2] == 0 && p->motion.cmdIdx == 2) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// カクタスプレスで跳ぶ前に屈む
static void Glacierle_CactusPressStart(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_GLACIERLE_JUMP);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 5, p->mode[2] = 0;
      }
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierlePressStartHitboxes[p->motion.cmdIdx]]);
      break;
    }
  }
}

// ゼロの真上を目がけて跳び, 頂点を過ぎて少ししたら落下に移る
static void Glacierle_CactusPressJump(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 7));
      p->work[2] = Sqrt(1024);
      VELOCITY(p)->y = -(Sqrt(1024) * 32);
      dx = pZero2->pos.x - p->pos.x;
      if (!(p->flags & X_FLIP)) {
        if (dx < -PIXEL(128)) dx = -PIXEL(128);
        if (dx > -PIXEL(32)) dx = -PIXEL(32);
      } else {
        if (dx > PIXEL(128)) dx = PIXEL(128);
        if (dx < PIXEL(32)) dx = PIXEL(32);
      }
      VELOCITY(p)->x = dx / Sqrt(1024);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 x;
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      x = p->pos.x - PIXEL(26);
      if (VELOCITY(p)->x > 0) x = p->pos.x + PIXEL(26);
      if (!Collision_GetAttrAt(x, p->pos.y - PIXEL(16))) {
        p->pos.x += VELOCITY(p)->x;
      }
      VELOCITY(p)->y += PIXEL(0.125);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierlePressJumpHitboxes[p->motion.cmdIdx]]);
      break;
    }
    case 2: {
      p->work[2] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->mode[1] = 6, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierlePressJumpHitboxes[p->motion.cmdIdx]]);
      break;
    }
  }
}

// カクタスプレスの頂点から着地するまで落ちる
static void Glacierle_CactusPressFall(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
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
        p->mode[1] = 7, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// カクタスプレスの着地, 地面を揺らして天井のつららを落とす
static void Glacierle_CactusPressLand(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_91);
      p->stateFlags |= GLACIERLE_QUAKE;
      p->quakeX = p->pos.x;
      AppendQuake(3, &p->pos);
      p->work[2] = 18;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierlePressLandHitboxes[p->motion.cmdIdx]]);
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->stateFlags &= ~GLACIERLE_QUAKE;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// ハンマーパンチの溜め, 腕を振りかぶってから打ち出す
static void Glacierle_HammerPunchStart(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 18));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierleHammerPunchStartHitboxes[p->motion.cmdIdx]]);
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[123]);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 19));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->motion.duration == 1) {
        p->mode[1] = 9, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 腕を前へ打ち出し, 壁に当たったら部屋を揺らして天井のつららを落とし, 少し待ってから引き戻しに移る
static void Glacierle_HammerPunch(Glacierle* p) {
  GlacierleAtkArm* hand;
  switch (p->mode[2]) {
    case 0: {
      s32 base;
      PlaySound(SE_GLACIERLE_HAMMER_PUNCH);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[126]);
      p->stateFlags &= ~GLACIERLE_ARMS_ON_BODY;
      hand = createGlacierleAtkHand((Entity*)p);
      p->owner = (Entity*)GlacierleArm_AddJoint(hand, (Entity*)p);
      p->link = (Entity*)hand;
      base = p->pos.x;
      // FAKEMATCH(plus-minus-n)
      hand->pos.x = base - PIXEL(47);
      hand->pos.x += (p->flags & X_FLIP) ? PIXEL(47) * 2 : 0;
      hand->pos.y = p->pos.y - PIXEL(41);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(3);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(3) * 2 : 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx, x, y;
      hand = (GlacierleAtkArm*)p->link;
      hand->pos.x += VELOCITY(p)->x;
      if ((*(u32*)pZero2->mode & 0xFFFF00) == GAMEMODE(0, ZERO_DAMAGED, 0, 0) && ((hand->body).status & BODY_STATUS_HIT)) {
        PlaySound(SE_HANU_REFLECT);
      }
      dx = hand->pos.x - p->pos.x;
      if ((dx >= -PIXEL(128)) && (dx <= PIXEL(128))) {
        if (!(p->flags & X_FLIP)) {
          if (hand->pos.x - PIXEL(26) < p->centerX - PIXEL(172)) {
            p->stateFlags |= GLACIERLE_QUAKE;
            p->quakeX = p->centerX - PIXEL(172);
            AppendQuake(3, &p->pos);
            p->mode[2]++;
          }
        } else {
          if (hand->pos.x + PIXEL(26) > p->centerX + PIXEL(172)) {
            p->stateFlags |= GLACIERLE_QUAKE;
            p->quakeX = p->centerX + PIXEL(172);
            AppendQuake(3, &p->pos);
            p->mode[2]++;
          }
        }
      } else {
        p->mode[2]++;
      }
      x = p->pos.x;
      x -= PIXEL(23);
      if (p->flags & X_FLIP) x += PIXEL(46);
      y = p->pos.y - PIXEL(41);
      GlacierleArm_SetJointCount(hand, (Entity*)p, x, y);
      GlacierleArm_Stretch(hand, x, y);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[2] == 16) p->stateFlags &= ~GLACIERLE_QUAKE;
      if (--p->work[2] == 0) {
        p->mode[1] = 10, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 伸ばした腕を鎖ごと巻き取って引き戻し, 戻りきったら待機に戻る
static void Glacierle_HammerPunchPull(Glacierle* p) {
  GlacierleAtkArm* hand;
  Entity* e;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 1;
      hand = (GlacierleAtkArm*)p->link;
      hand->unk_b5 = FALSE;
      UNK_COORD(hand)->x = GlacierleArm_GetJointLength(hand) + PIXEL(3);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 20));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] & 3) == 0) {
        PlaySound(SE_UNK_8f);
        p->work[2]++;
      }
      UpdateSpriteAnimation(p);
      e = p->owner;
      {
        // FAKEMATCH(plus-minus-n)
        e->pos.x = p->pos.x;
        e->pos.x += sGlacierleShoulderOffsets[p->motion.cmdIdx][0];
        e->pos.x -= (p->flags & X_FLIP) ? sGlacierleShoulderOffsets[p->motion.cmdIdx][0] * 2 : 0;
        // FAKEMATCH(staged-store)
        e->pos.y = p->pos.y;
        e->pos.y += sGlacierleShoulderOffsets[p->motion.cmdIdx][1];
      }
      hand = (GlacierleAtkArm*)p->link;
      if (UNK_COORD(hand)->x >= 0) {
        UNK_COORD(hand)->x -= 32;
      } else {
        p->mode[2]++;
      }
      p->work[2] += GlacierleArm_UpdateRope(hand, TRUE);
      {
        // FAKEMATCH(plus-minus-n)
        e->pos.x = p->pos.x;
        e->pos.x += sGlacierleShoulderOffsets[p->motion.cmdIdx][0];
        e->pos.x -= (p->flags & X_FLIP) ? sGlacierleShoulderOffsets[p->motion.cmdIdx][0] * 2 : 0;
        // FAKEMATCH(staged-store)
        e->pos.y = p->pos.y;
        e->pos.y += sGlacierleShoulderOffsets[p->motion.cmdIdx][1];
      }
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[128]);
      hand = (GlacierleAtkArm*)p->link;
      while (hand->jointCount != 0) {
        GlacierleArm_RemoveJoint(hand);
      }
      hand->flags &= ~DISPLAY;
      hand->flags &= ~FLIPABLE;
      EXIT_BODY(hand);
      SET_ENEMY_ROUTINE(hand, ENTITY_DISAPPEAR);
      p->stateFlags |= GLACIERLE_ARMS_ON_BODY;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 21));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// アイスレインのために天井近くまで跳び上がる
static void Glacierle_IceRainJump(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_GLACIERLE_JUMP);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 10));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierleIceRainJumpHitboxes[p->motion.cmdIdx]]);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UNK_COORD(p)->y = Collision_FindCeilingY(p->pos.x, p->pos.y);
      VELOCITY(p)->y = -PIXEL(4.5);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 y;
      VELOCITY(p)->y += PIXEL(0.125);
      p->pos.y += VELOCITY(p)->y;
      y = UNK_COORD(p)->y + PIXEL(93);
      if (p->pos.y < y) {
        p->pos.y = y;
        p->mode[1] = 12, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 天井へ腕を伸ばして吸盤でぶら下がり, 「罰を受けよ!」と叫んでからアイスレインに移る
static void Glacierle_IceRainHang(Glacierle* p) {
  GlacierleAtkArm* sucker;
  GlacierleAtkArm* hand;
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_93);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierleIceRainHangHitboxes[p->motion.cmdIdx]]);
      if (p->motion.cmdIdx == 2 && p->motion.duration == 1) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->stateFlags &= ~GLACIERLE_ARMS_ON_BODY;
      hand = createGlacierleAtkHand((Entity*)p);
      p->link = (Entity*)hand;
      if (hand != NULL) {
        GlacierleAtkArm* joint;
        s32 x, base;
        joint = GlacierleArm_AddJoint(hand, (Entity*)p);
        GlacierleArm_AddJoint(hand, (Entity*)p);
        GlacierleArm_AddJoint(hand, (Entity*)p);
        GlacierleArm_AddJoint(hand, (Entity*)p);
        if (joint != NULL) {
          s32 base;
          sucker = createGlacierleSucker(joint, (Entity*)p);
          p->owner = (Entity*)sucker;
          base = p->pos.x;
          // FAKEMATCH(plus-minus-n)
          sucker->pos.x = base + PIXEL(10);
          sucker->pos.x -= (p->flags & X_FLIP) ? PIXEL(10) * 2 : 0;
          sucker->pos.y = p->pos.y - PIXEL(45);
        }
        base = p->pos.x;
        // FAKEMATCH(plus-minus-n)
        hand->pos.x = base + PIXEL(10);
        hand->pos.x -= (p->flags & X_FLIP) ? PIXEL(10) * 2 : 0;
        base = p->pos.y;
        hand->pos.y = base - PIXEL(2);
        GlacierleArm_Stretch(hand, hand->pos.x, base - PIXEL(30));
        hand->unk_b5 = FALSE;
        UNK_COORD(hand)->x = PIXEL(7);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      sucker = (GlacierleAtkArm*)p->owner;
      GlacierleArm_PlaceNext(sucker, 64);
      hand = (GlacierleAtkArm*)p->link;
      GlacierleArm_UpdateRope(hand, FALSE);
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierleIceRainHangHitboxes[p->motion.cmdIdx]]);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      PlaySound(SE_GLACIERLE_ICERAIN);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 12));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      sucker = (GlacierleAtkArm*)p->owner;
      GlacierleArm_PlaceNext(sucker, 64);
      hand = (GlacierleAtkArm*)p->link;
      GlacierleArm_UpdateRope(hand, FALSE);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 13, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 天井からぶら下がって体を揺らしながら氷の破片を 2 つずつ 3 回投げ, 投げ終えたら手を離しに移る
static void Glacierle_IceRain(Glacierle* p) {
  GlacierleAtkArm* sucker;
  GlacierleAtkArm* hand;
  switch (p->mode[2]) {
    case 0: {
      hand = (GlacierleAtkArm*)p->link;
      if (hand != NULL) {
        GlacierleArm_AddJointSpeed(hand, (p->flags & X_FLIP) ? -PIXEL(2.5) : PIXEL(2.5), 0);
      }
      UNK_COORD(p)->x = 32;
      UNK_COORD(p)->y = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      sucker = (GlacierleAtkArm*)p->owner;
      if (sucker != NULL) {
        // FAKEMATCH(plus-minus-n)
        sucker->pos.x = p->pos.x;
        sucker->pos.x += sGlacierleSwingSuckerXs[p->work[2]];
        sucker->pos.x -= (p->flags & X_FLIP) ? sGlacierleSwingSuckerXs[p->work[2]] * 2 : 0;
        sucker->pos.y = p->pos.y - PIXEL(45);
      }
      p->work[3] = 0;
      SetSpriteAnimation(p, sGlacierleSwingMotions[p->work[2]]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      s32 a;
      sucker = (GlacierleAtkArm*)p->owner;
      a = sGlacierleSwingAngles[p->work[2]];
      a += (sGlacierleSwingAngles[(p->work[2] + 1) % 8] - a) * p->work[3] / sGlacierleSwingDurations[p->work[2]];
      if (p->flags & X_FLIP) {
        GlacierleArm_PlaceNext(sucker, 0x80 - a);
      } else {
        GlacierleArm_PlaceNext(sucker, a);
      }
      hand = (GlacierleAtkArm*)p->link;
      GlacierleArm_UpdateRope(hand, FALSE);
      if (++p->work[3] == sGlacierleSwingDurations[p->work[2]]) {
        p->work[2]++;
        p->work[2] %= 8;
        p->mode[2] = 1;
      }
      if (UNK_COORD(p)->y == 3 && p->work[2] == 4 && p->mode[2] == 1) {
        p->mode[1] = 14, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }

  if (--UNK_COORD(p)->x == 0 && UNK_COORD(p)->y < 3) {
    s32 dx, dy, x;
    u32 xflip;
    PlaySound(SE_ENEMY_BOMB);
    UNK_COORD(p)->x = 32;
    dx = sGlacierleIceShardSpeeds[UNK_COORD(p)->y][0];
    xflip = (u8)(p->flags & X_FLIP);
    if (xflip) dx = -dx;
    dy = sGlacierleIceShardSpeeds[UNK_COORD(p)->y][1];
    // FAKEMATCH(plus-minus-n)
    x = p->pos.x + sGlacierleIceShardOffsets[UNK_COORD(p)->y][0];
    if (xflip) x -= sGlacierleIceShardOffsets[UNK_COORD(p)->y][0] * 2;
    CreateGlacierleIceShard(x, p->pos.y + sGlacierleIceShardOffsets[UNK_COORD(p)->y][1], dx, dy);
    dx = Q8_MUL(dx, Q8(1.625));
    dy = Q8_MUL(dy, Q8(1.375));
    // FAKEMATCH(plus-minus-n)
    x = p->pos.x + sGlacierleIceShardOffsets[UNK_COORD(p)->y][0];
    if (p->flags & X_FLIP) x -= sGlacierleIceShardOffsets[UNK_COORD(p)->y][0] * 2;
    CreateGlacierleIceShard(x, p->pos.y + sGlacierleIceShardOffsets[UNK_COORD(p)->y][1], dx, dy);
    UNK_COORD(p)->y++;
  }
}

// アイスレインを撃ち終えたら天井の腕を外して落ち, 着地したら待機に戻る
static void Glacierle_IceRainDrop(Glacierle* p) {
  GlacierleAtkArm* sucker;
  GlacierleAtkArm* hand;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 30));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      sucker = (GlacierleAtkArm*)p->owner;
      GlacierleArm_PlaceNext(sucker, 64);
      hand = (GlacierleAtkArm*)p->link;
      GlacierleArm_UpdateRope(hand, FALSE);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      hand = (GlacierleAtkArm*)p->link;
      while (hand->jointCount != 0) {
        GlacierleArm_RemoveJoint(hand);
      }
      sucker = (GlacierleAtkArm*)p->owner;
      sucker->flags &= ~DISPLAY;
      sucker->flags &= ~FLIPABLE;
      EXIT_BODY(sucker);
      SET_ENEMY_ROUTINE(sucker, ENTITY_DISAPPEAR);
      hand->flags &= ~DISPLAY;
      hand->flags &= ~FLIPABLE;
      EXIT_BODY(hand);
      SET_ENEMY_ROUTINE(hand, ENTITY_DISAPPEAR);
      p->stateFlags |= GLACIERLE_ARMS_ON_BODY;
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 17));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 n;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierleIceRainDropHitboxes[p->motion.cmdIdx]]);
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      PlaySound(SE_UNK_91);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// アイスカーニバルの構え, 部屋の中央から離れていたら出さずに待機に戻る
static void Glacierle_IceCarnivalStart(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx = p->pos.x - p->centerX;
      if (!((dx >= -PIXEL(60)) && (dx <= PIXEL(60)))) {
        UpdateSpriteAnimation(p);
        p->mode[1] = 0, p->mode[2] = 0;
        p->repeatCount = 10;
        break;
      }
      PlaySound(SE_GLACIERLE_EX_VOICE);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 22));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 16, p->mode[2] = 0;
      }
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierleIceCarnivalStartHitboxes[p->motion.cmdIdx]]);
      break;
    }
  }
}

// 腕を伸ばして振り回しながら氷の破片を全方位にばらまき, 回転を緩めてから腕を戻す
static void Glacierle_IceCarnival(Glacierle* p) {
  GlacierleAtkArm* hand;
  GlacierleAtkArm* sucker;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[13]);
      p->work[2] = 0;
      p->stateFlags &= ~GLACIERLE_ARMS_ON_BODY;
      hand = createGlacierleAtkHand((Entity*)p);
      p->link = (Entity*)hand;
      if (hand != NULL) {
        GlacierleAtkArm* joint;
        s32 aimX;
        joint = GlacierleArm_AddJoint(hand, (Entity*)p);
        GlacierleArm_AddJoint(hand, (Entity*)p);
        GlacierleArm_AddJoint(hand, (Entity*)p);
        GlacierleArm_AddJoint(hand, (Entity*)p);
        if (joint != NULL) {
          sucker = createGlacierleSucker(joint, (Entity*)p);
          p->owner = (Entity*)sucker;
          // FAKEMATCH(plus-minus-n)
          sucker->pos.x = p->pos.x + PIXEL(10);
          sucker->pos.x -= (p->flags & X_FLIP) ? PIXEL(10) * 2 : 0;
          sucker->pos.y = p->pos.y - PIXEL(37);
        }
        // FAKEMATCH(plus-minus-n)
        hand->pos.x = p->pos.x + PIXEL(44);
        hand->pos.x -= (p->flags & X_FLIP) ? PIXEL(44) * 2 : 0;
        hand->pos.y = p->pos.y - PIXEL(55);
        aimX = p->pos.x + PIXEL(17);
        if (p->flags & X_FLIP) aimX = p->pos.x - PIXEL(17);
        GlacierleArm_Stretch(hand, aimX, p->pos.y - PIXEL(44));
        hand->unk_b5 = FALSE;
        UNK_COORD(hand)->x = PIXEL(4);
        p->work[2] = hand->angle + 0x80;
        GlacierleArm_AddJointSpeed(hand, 0, 304);
      }
      p->work[3] = 32;
      UNK_COORD(p)->x = 0;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 23));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      hand = (GlacierleAtkArm*)p->link;
      UNK_COORD(hand)->x = PIXEL(4);
      UNK_COORD(hand)->x = SIN((UNK_COORD(p)->x << 8) / 530) * 5 + PIXEL(4);
      if ((*(u32*)pZero2->mode & 0xFFFF00) == GAMEMODE(0, ZERO_DAMAGED, 0, 0) && ((hand->body).status & BODY_STATUS_HIT)) {
        PlaySound(SE_HANU_REFLECT);
      }
      if (hand->jointCount <= 6 && --p->work[3] == 0) {
        p->work[3] = 8;
        GlacierleArm_AddJoint(hand, (Entity*)p);
      }
      sucker = (GlacierleAtkArm*)p->owner;
      if (++UNK_COORD(p)->x > 2) {
        if (p->flags & X_FLIP) {
          p->work[2] -= 6;
        } else {
          p->work[2] += 6;
        }
      }
      if (UNK_COORD(p)->x > 144) {
        if (!(p->flags & X_FLIP) ? (p->work[2] == 28) : (p->work[2] == 100)) p->mode[2]++;
      }
      if (p->work[2] % 32 < 6) {
        u8 a = hand->angle + 0x80;
        s32 dx = Q8_MUL(COS(a), PIXEL(3.5));
        s32 dy = Q8_MUL(SIN(a), PIXEL(3.5));
        CreateGlacierleIceShard(hand->pos.x + dx, hand->pos.y + dy, dx, dy);
      }
      if (p->work[2] < 6) PlaySound(SE_GLACIERLE_EX);
      GlacierleArm_PlaceNext(sucker, p->work[2]);
      GlacierleArm_UpdateRope(hand, FALSE);
      GlacierleArm_PlaceNext(sucker, p->work[2]);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[3] = 30;
      UNK_COORD(p)->x = PIXEL(6);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      hand = (GlacierleAtkArm*)p->link;
      sucker = (GlacierleAtkArm*)p->owner;
      if ((*(u32*)pZero2->mode & 0xFFFF00) == GAMEMODE(0, ZERO_DAMAGED, 0, 0) && ((hand->body).status & BODY_STATUS_HIT)) {
        PlaySound(SE_HANU_REFLECT);
      }
      UNK_COORD(p)->x -= 100;
      if (UNK_COORD(p)->x < PIXEL(3)) UNK_COORD(p)->x = PIXEL(3);
      if (p->flags & X_FLIP) {
        p->work[2] -= UNK_COORD(p)->x >> 8;
      } else {
        p->work[2] += UNK_COORD(p)->x >> 8;
      }
      GlacierleArm_PlaceNext(sucker, p->work[2]);
      GlacierleArm_UpdateRope(hand, FALSE);
      GlacierleArm_PlaceNext(sucker, p->work[2]);
      if (--p->work[3] == 0) {
        p->mode[1] = 17, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 伸ばした腕を消して体に戻し, 待機に戻る
static void Glacierle_RetractArm(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      GlacierleAtkArm* hand = (GlacierleAtkArm*)p->link;
      Entity* e;
      while (hand->jointCount != 0) {
        GlacierleArm_RemoveJoint(hand);
      }
      e = p->owner;
      e->flags &= ~DISPLAY;
      e->flags &= ~FLIPABLE;
      EXIT_BODY(e);
      SET_ENEMY_ROUTINE(e, ENTITY_DISAPPEAR);
      hand->flags &= ~DISPLAY;
      hand->flags &= ~FLIPABLE;
      EXIT_BODY(hand);
      SET_ENEMY_ROUTINE(hand, ENTITY_DISAPPEAR);
      p->stateFlags |= GLACIERLE_ARMS_ON_BODY;
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 25));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[sGlacierleRetractArmHitboxes[p->motion.cmdIdx]]);
      break;
    }
  }
}

// 斬撃で倒されたときに分かれた体の片割れ, 滑って止まり, 本体が消えると一緒に消える
static void Glacierle_SlashedHalf(Glacierle* p) {
  Glacierle* q = (Glacierle*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = q->uniqueID;
      EXIT_BODY(p);
      SET_FACING_2(p, (q->flags & X_FLIP) != 0);
      if (q->stateFlags & GLACIERLE_ARMS_ON_BODY) {
        SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 2));
      } else {
        SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 28));
      }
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

// 属性攻撃を受けてひるみ, 落ちながら少し止まる
static void Glacierle_Stun(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_GLACIERLE_STUN);
      Hitbox_SetDefs(&p->body, &sGlacierleHitboxDefs[131]);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 4));
      VELOCITY(p)->y = 0;
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      VELOCITY(p)->y += PIXEL(0.125);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        VELOCITY(p)->y = 0;
      }
      if (--p->work[2] == 0) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// リコイルロッドで吹き飛ばされ, 部屋の端で止まりながら落ちて着地したら待機に戻る
static void Glacierle_KnockBackDamage(Glacierle* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      s32 y;
      PlaySound(SE_GLACIERLE_STUN);
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 4));
      VELOCITY(p)->x = p->pos.x - (p->hitFrom).x;
      y = p->pos.y - PIXEL(48);
      VELOCITY(p)->y = y - (p->hitFrom).y;
      n = POW2(VELOCITY(p)->x >> 8);
      n += POW2(VELOCITY(p)->y >> 8);
      n = Sqrt(n) << 8;
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = (VELOCITY(p)->x << 8) / n;
      VELOCITY(p)->y = (VELOCITY(p)->y << 8) / n;
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(2.5));
      VELOCITY(p)->y = Q8_MUL(VELOCITY(p)->y, Q8(2.5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      if (p->pos.x > p->centerX + PIXEL(154)) {
        p->pos.x = p->centerX + PIXEL(154);
      } else if (p->pos.x < p->centerX - PIXEL(154)) {
        p->pos.x = p->centerX - PIXEL(154);
      }
      VELOCITY(p)->y += PIXEL(0.125);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) {
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0) {
          p->pos.y += n;
          p->mode[1] = 0, p->mode[2] = 0;
        }
      } else {
        n = Collision_PushOutDown(p->pos.x, p->pos.y - PIXEL(48));
        if (n < 0) {
          p->pos.y += n;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 倒されたときの演出, スクリプトの合図で爆発する
static void Glacierle_Death0(Glacierle* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->work[2] = 80;
      if (p->stateFlags & GLACIERLE_ARMS_ON_BODY) {
        SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 4));
      } else {
        SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 29));
      }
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
      p->link = CreateBossExplosion((Entity*)p, (Coords32*)&sGlacierleExplosionCoords[0]);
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

// 斬撃で倒されたときの演出, 体を分けて片割れ (SlashedHalf) を作り, 自分は逆向きに滑ってからスクリプトの合図で爆発する
static void Glacierle_Death1(Glacierle* p) {
  Coords32 c;
  bool16 n;
  switch (p->mode[2]) {
    case 0: {
      Glacierle* q;
      s32 x;
      PlaySound(SE_LIGHT);
      n = p->attackedFromRight;
      q = AllocEntityLast(gBossHeaderPtr);
      if (q != NULL) {
        INIT_BOSS_ROUTINE(q, BOSS_GLACIERLE);
        q->pos.x = p->pos.x;
        q->pos.y = p->pos.y;
        // FAKEMATCH(plus-minus-n)
        VELOCITY(q)->x = PIXEL(1);
        VELOCITY(q)->x -= n * PIXEL(2);
        q->owner = (Entity*)p;
        q->work[0] = 1;
        q->work[3] = ((p->flags >> 4) % 2) ^ n;
      }
      SetSpriteAnimation(p, MOTION(CM178_GLACIERLE, 3));
      EXIT_BODY(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(1);
      VELOCITY(p)->x -= n * PIXEL(2);
      x = p->pos.x + PIXEL(8);
      c.x = x - PIXEL(n * 16);
      c.y = p->pos.y - PIXEL(40);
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
      p->link = CreateBossExplosion((Entity*)p, (Coords32*)&sGlacierleExplosionCoords[1]);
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

static const HitboxDef sGlacierleHitboxDefs[135] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(1), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(20), -PIXEL(7), PIXEL(18), PIXEL(19)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(1), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(6), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(30), -PIXEL(7), PIXEL(18), PIXEL(19)},
           },
    [6] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(6), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [7] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(1), -PIXEL(24), PIXEL(34), PIXEL(47)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(42), -PIXEL(34), PIXEL(18), PIXEL(19)},
           },
    [9] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(1), -PIXEL(24), PIXEL(34), PIXEL(47)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(1), -PIXEL(24), PIXEL(34), PIXEL(47)},
           },
    [11] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(38), -PIXEL(58), PIXEL(18), PIXEL(19)},
           },
    [12] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(1), -PIXEL(24), PIXEL(34), PIXEL(47)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(1), -PIXEL(24), PIXEL(34), PIXEL(47)},
           },
    [14] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(1), -PIXEL(24), PIXEL(34), PIXEL(47)},
           },
    [15] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(1), -PIXEL(24), PIXEL(34), PIXEL(47)},
           },
    [16] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(38), -PIXEL(37), PIXEL(18), PIXEL(19)},
           },
    [17] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(1), -PIXEL(24), PIXEL(34), PIXEL(47)},
           },
    [18] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(7), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [19] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(28), -PIXEL(31), PIXEL(18), PIXEL(19)},
           },
    [20] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(7), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [21] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(7), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [22] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(14), -PIXEL(12), PIXEL(18), PIXEL(19)},
           },
    [23] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(7), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [24] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [25] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(14), -PIXEL(7), PIXEL(18), PIXEL(19)},
           },
    [26] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [27] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [28] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(19), -PIXEL(8), PIXEL(18), PIXEL(19)},
           },
    [29] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [30] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [31] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(27), -PIXEL(7), PIXEL(18), PIXEL(19)},
           },
    [32] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [33] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [34] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 4,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(35), -PIXEL(9), PIXEL(18), PIXEL(19)},
           },
    [35] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(35), -PIXEL(9), PIXEL(18), PIXEL(19)},
           },
    [36] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [37] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [38] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(27), -PIXEL(7), PIXEL(18), PIXEL(19)},
           },
    [39] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [40] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [41] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(19), -PIXEL(11), PIXEL(18), PIXEL(19)},
           },
    [42] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [43] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [44] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(32), -PIXEL(21), PIXEL(18), PIXEL(19)},
           },
    [45] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [46] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [47] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(3), -PIXEL(11), PIXEL(18), PIXEL(19)},
           },
    [48] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [49] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [50] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(17), -PIXEL(14), PIXEL(18), PIXEL(19)},
           },
    [51] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(20), -PIXEL(13), PIXEL(18), PIXEL(19)},
           },
    [52] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [53] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [54] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(28), -PIXEL(14), PIXEL(18), PIXEL(19)},
           },
    [55] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(40), -PIXEL(22), PIXEL(18), PIXEL(19)},
           },
    [56] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [57] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [58] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(42), -PIXEL(26), PIXEL(18), PIXEL(19)},
           },
    [59] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(34), -PIXEL(19), PIXEL(18), PIXEL(19)},
           },
    [60] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [61] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [62] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(30), -PIXEL(14), PIXEL(18), PIXEL(19)},
           },
    [63] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(31), -PIXEL(14), PIXEL(18), PIXEL(19)},
           },
    [64] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [65] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [66] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(3), -PIXEL(10), PIXEL(18), PIXEL(19)},
           },
    [67] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [68] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [69] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(11), -PIXEL(5), PIXEL(18), PIXEL(19)},
           },
    [70] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [71] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [72] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(38), -PIXEL(12), PIXEL(18), PIXEL(19)},
           },
    [73] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [74] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [75] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(39), -PIXEL(17), PIXEL(18), PIXEL(19)},
           },
    [76] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [77] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(28), PIXEL(34), PIXEL(47)},
           },
    [78] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(37), -PIXEL(49), PIXEL(18), PIXEL(19)},
           },
    [79] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(15), -PIXEL(49), PIXEL(18), PIXEL(19)},
           },
    [80] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(28), PIXEL(34), PIXEL(47)},
           },
    [81] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(33), PIXEL(34), PIXEL(47)},
           },
    [82] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(35), -PIXEL(74), PIXEL(18), PIXEL(19)},
           },
    [83] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(4), -PIXEL(74), PIXEL(18), PIXEL(19)},
           },
    [84] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(33), PIXEL(34), PIXEL(47)},
           },
    [85] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(33), PIXEL(34), PIXEL(47)},
           },
    [86] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(23), -PIXEL(70), PIXEL(18), PIXEL(19)},
           },
    [87] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(19), -PIXEL(70), PIXEL(18), PIXEL(19)},
           },
    [88] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(33), PIXEL(34), PIXEL(47)},
           },
    [89] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(4), -PIXEL(21), PIXEL(34), PIXEL(47)},
           },
    [90] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(32), -PIXEL(14), PIXEL(18), PIXEL(19)},
           },
    [91] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(15), -PIXEL(11), PIXEL(18), PIXEL(19)},
           },
    [92] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(4), -PIXEL(21), PIXEL(34), PIXEL(47)},
           },
    [93] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(2), -PIXEL(31), PIXEL(34), PIXEL(47)},
           },
    [94] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(38), -PIXEL(46), PIXEL(18), PIXEL(19)},
           },
    [95] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(22), -PIXEL(19), PIXEL(18), PIXEL(19)},
           },
    [96] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(2), -PIXEL(31), PIXEL(34), PIXEL(47)},
           },
    [97] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(2), -PIXEL(31), PIXEL(34), PIXEL(47)},
           },
    [98] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(27), -PIXEL(46), PIXEL(18), PIXEL(19)},
           },
    [99] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(14), -PIXEL(20), PIXEL(18), PIXEL(19)},
           },
    [100] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(2), -PIXEL(31), PIXEL(34), PIXEL(47)},
           },
    [101] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(2), -PIXEL(30), PIXEL(34), PIXEL(47)},
           },
    [102] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(7), -PIXEL(90), PIXEL(18), PIXEL(19)},
           },
    [103] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(20), -PIXEL(8), PIXEL(18), PIXEL(19)},
           },
    [104] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(2), -PIXEL(30), PIXEL(34), PIXEL(47)},
           },
    [105] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(2), -PIXEL(30), PIXEL(34), PIXEL(47)},
           },
    [106] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(7), -PIXEL(90), PIXEL(18), PIXEL(19)},
           },
    [107] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(2), -PIXEL(30), PIXEL(34), PIXEL(47)},
           },
    [108] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(2), -PIXEL(30), PIXEL(34), PIXEL(47)},
           },
    [109] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(26), -PIXEL(67), PIXEL(18), PIXEL(19)},
           },
    [110] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(12), -PIXEL(21), PIXEL(18), PIXEL(19)},
           },
    [111] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(2), -PIXEL(30), PIXEL(34), PIXEL(47)},
           },
    [112] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(2), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [113] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(26), -PIXEL(9), PIXEL(18), PIXEL(19)},
           },
    [114] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {-PIXEL(2), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [115] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [116] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(34), -PIXEL(31), PIXEL(18), PIXEL(19)},
           },
    [117] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(57), -PIXEL(37), PIXEL(18), PIXEL(19)},
           },
    [118] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [119] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [120] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(19), -PIXEL(49), PIXEL(18), PIXEL(19)},
           },
    [121] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(50), -PIXEL(64), PIXEL(18), PIXEL(19)},
           },
    [122] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [123] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [124] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(4), -PIXEL(41), PIXEL(18), PIXEL(19)},
           },
    [125] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [126] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [127] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [128] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [129] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(10), -PIXEL(10), PIXEL(18), PIXEL(19)},
           },
    [130] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [131] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
    [132] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(26), -PIXEL(46), PIXEL(18), PIXEL(19)},
           },
    [133] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(48), -PIXEL(50), PIXEL(18), PIXEL(19)},
           },
    [134] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 8,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(3), -PIXEL(22), PIXEL(34), PIXEL(47)},
           },
};  // 0x08363DCC

static const Coords32 sGlacierleElementCoord = {PIXEL(0), -PIXEL(16)};

// ゼロとの距離 (近い, 中くらい, 遠い) ごとの技の候補
static const u8 sGlacierleModes[3][16] = {
    {3, 3, 4, 4, 4, 4, 8, 8, 8, 8,  11, 11, 15, 15, 15, 15},
    {3, 3, 3, 4, 4, 4, 4, 8, 8, 11, 11, 11, 11, 15, 15, 15},
    {3, 3, 3, 3, 3, 3, 4, 4, 4, 4,  4,  4,  11, 11, 15, 15},
};

static const u8 sGlacierleInitModes[2] = {1, 18};
static const u8 sGlacierleTurnHitboxes[3] = {30, 33, 37};
static const u8 sGlacierleWalkHitboxes[8] = {40, 43, 46, 49, 53, 57, 61, 65};
static const u8 sGlacierlePressStartHitboxes[3] = {68, 71, 74};
static const u8 sGlacierlePressJumpHitboxes[3] = {77, 81, 85};
static const u8 sGlacierlePressLandHitboxes[3] = {89, 1, 1};
static const u8 sGlacierleHammerPunchStartHitboxes[4] = {112, 115, 119, 119};

// ハンマーパンチを引き戻すときの, 体から見た腕の付け根の位置 (cmdIdx ごと)
// ハンマーパンチを引き戻すときの腕の付け根の位置 (体から見た x, y), cmdIdx ごと
static const s16 ALIGNED(2) sGlacierleShoulderOffsets[2][2] = {
    {-PIXEL(9), -PIXEL(40)},
    {PIXEL(8),  -PIXEL(33)},
};

static const u8 sGlacierleIceRainJumpHitboxes[5] = {68, 71, 74, 93, 97};
static const u8 sGlacierleIceRainHangHitboxes[5] = {101, 101, 101, 105, 0};

static const MotionID sGlacierleSwingMotions[8] = {
    MOTION(CM178_GLACIERLE, 27),
    MOTION(CM178_GLACIERLE, 13),
    MOTION(CM178_GLACIERLE, 14),
    MOTION(CM178_GLACIERLE, 13),
    MOTION(CM178_GLACIERLE, 27),
    MOTION(CM178_GLACIERLE, 15),
    MOTION(CM178_GLACIERLE, 16),
    MOTION(CM178_GLACIERLE, 15),
};  // 0x08364AD8

// アイスレインで揺れる 8 段階ごとのフレーム数
static const u8 sGlacierleSwingDurations[8] = {4, 8, 24, 8, 4, 8, 24, 8};
// 揺れの段階ごとの, 体から見た天井の吸盤の x
static const s16 sGlacierleSwingSuckerXs[8] = {PIXEL(8), PIXEL(6), PIXEL(4), PIXEL(6), PIXEL(8), PIXEL(10), PIXEL(12), PIXEL(10)};
// 揺れの段階ごとの腕の角度, 段階の間はこの角度を補間する
static const u8 sGlacierleSwingAngles[8] = {64, 44, 24, 42, 64, 76, 88, 76};
// アイスレインで投げる氷の破片の速さ (x, y), 投げた回数ごと
static const s16 sGlacierleIceShardSpeeds[3][2] = {
    {-PIXEL(1.75), -PIXEL(1.75)},
    {-PIXEL(2.75), -PIXEL(1.5) },
    {-PIXEL(2),    -PIXEL(1.75)},
};
// 氷の破片を出す位置 (体から見た x, y), 投げた回数ごと
static const s16 sGlacierleIceShardOffsets[3][2] = {
    {-PIXEL(11), -PIXEL(33)},
    {-PIXEL(12), -PIXEL(31)},
    {-PIXEL(13), -PIXEL(20)},
};
static const u8 sGlacierleIceRainDropHitboxes[2] = {101, 108};
static const u8 sGlacierleIceCarnivalStartHitboxes[4] = {4, 7, 10, 10};
static const u8 sGlacierleRetractArmHitboxes[5] = {15, 18, 21, 24, 27};

static const Coords32 sGlacierleExplosionCoords[2] = {
    {PIXEL(0), -PIXEL(35)},
    {PIXEL(0), -PIXEL(35)},
};  // 0x08364B2C
