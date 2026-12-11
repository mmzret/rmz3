#include "boss.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"
#include "quake.h"
#include "sound.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/after_image.h"
#include "vfx/player.h"
#include "vm.h"
#include "weapon.h"
#include "world_collision.h"

typedef struct BossOmegaZero {
  HITBOX_ENTITY_HDR;          // 0x00
  s32 centerX;                // 0xB4, 部屋の真ん中 (画面の境目) の x, ここから ±224px に押さえる
  s32 floorY;                 // 0xB8, 立っている床の高さ
  Entity* afterImages;        // 0xBC, 乱舞で飛び込むときの残像
  Projectile* ryuenjinSaber;  // 0xC0, 龍炎刃で振り上げるセイバー
  bool8 attackedFromRight;    // 0xC4, 最後に攻撃してきたものが右にいたか, OnHit で覚える
  u8 prevMode;                // 0xC5, 前に選んだ技
  u8 sameModeCount;           // 0xC6, 同じ技を続けて選んだ回数
  u8 unk_c7[29];              // 0xC7, 使われていない
} BossOmegaZero;
static_assert(sizeof(BossOmegaZero) == sizeof(Boss));

typedef void (*BossOmegaZeroFunc)(BossOmegaZero*);

static const u8 sModes[3][16];
static const u8 sOmegaZeroInitModes[4];
static const HitboxDef sOmegaZeroHitboxDefs[6];
static const Coords32 sOmegaZeroExplosionCoords[2];

void CreateOzChargeSaberRock(s32, u8);
void CreateOmegaZeroChargeRays(BossOmegaZero* p);
void CreateOmegaZeroChargeParticles(BossOmegaZero* p);
Projectile* CreateOmegaZeroSaber(Entity* e, u8 kind);
void CreateOmegaZeroCopy(Entity* e);
void CreateOmegaZeroMessenkouSparkle(Entity* e);
void CreateOmegaZeroMessenkouRing(Entity* e);
void CreateMessenkou(Entity* e);
void CreateDoubleChargeWave1(Entity* q);
void CreateDoubleChargeWave2(Entity* q);
void CreateDoubleChargeWave3(Entity* q);
void CreateOmegaZeroRekkohaRing(Entity* e);
void CreateRekkoha(Entity* e, u8 n);
void CreateOzArcBlade(Entity* e, u8 n);

static const BossFunc gOmegaZeroMainRoutine1[24];
static const BossFunc gOmegaZeroMainRoutine2[24];

static void OmegaZero_Init(BossOmegaZero* p);
static void OmegaZero_Update(BossOmegaZero* p);
static void OmegaZero_Die(BossOmegaZero* p);

const BossRoutine gOmegaZeroRoutine = {
    [ENTITY_INIT] = (void*)OmegaZero_Init,
    [ENTITY_UPDATE] = (void*)OmegaZero_Update,
    [ENTITY_DIE] = (void*)OmegaZero_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// Zero との距離に応じた表から次の技を選ぶ, 同じ技は 2 回まで, 乱舞は HP が 32 以下のときだけ
static void OmegaZero_CalcNextAction(BossOmegaZero* p) {
  s32 d;
  u32 n;
  d = abs(p->pos.x - pZero2->pos.x);
  if (d < PIXEL(80)) {
    d = 0;  // 近距離ルーチン
  } else if (d < PIXEL(120)) {
    d = 1;  // 中距離ルーチン
  } else {
    d = 2;  // 遠距離ルーチン
  }

  do {
    n = RANDOM(gRng) & 0xF;
  } while (((p->prevMode == sModes[d][n]) && (p->sameModeCount != 0)) || (((p->body).hp > 32) && (sModes[d][n] == 20)));

  if (p->prevMode == sModes[d][n]) {
    p->sameModeCount++;
  } else {
    p->prevMode = sModes[d][n];
    p->sameModeCount = 0;
  }
  p->mode[1] = sModes[d][n], p->mode[2] = 0;
}

static void OmegaZero_ClampX(BossOmegaZero* p) {
  if (p->pos.x < p->centerX - PIXEL(224)) p->pos.x = p->centerX - PIXEL(224);
  if (p->pos.x > p->centerX + PIXEL(224)) p->pos.x = p->centerX + PIXEL(224);
}

// 0x0805D6D8
static void OmegaZero_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Entity* q = (Entity*)body->opponent->owner;
  BossOmegaZero* p = (BossOmegaZero*)body->owner;

  if (body->hitStatus & BODY_STATUS_WHITE) {
    p->attackedFromRight = p->pos.x < q->pos.x;
  }
}

static bool8 OmegaZero_CheckDeath(BossOmegaZero* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    if (p->afterImages != NULL) {
      p->afterImages->work[1] = 1;
      p->afterImages = NULL;
    }

    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    OmegaZero_Die(p);
    return TRUE;
  }

  return FALSE;
}

// 残差は palID の 4 を早めに r4 に置く位置と, prevMode |= 0xFF を ldrb/orr/strb のまま残す点
// 試済: deathtanz と同じ u32 mask = 0xFF と SetBits8 なら prevMode は合う, u32 mode = ENTITY_UPDATE を SET_BOSS_ROUTINE に渡すと 4 の位置は合うが 1 の movs が先頭に出る
NON_MATCH static void OmegaZero_Init(BossOmegaZero* p) {
#ifdef NONMATCHING_C
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sOmegaZeroInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  ResetBossBody((void*)p, sOmegaZeroHitboxDefs, 96);
  HitboxBody_SetOnHit(OmegaZero_OnHit, &p->body);
  p->palID = 4, p->tileNum = 512;
  if (p->work[0] == 0) {
    LOAD_OBJECT_GRAPHIC(OM128_UNK);
    LOAD_OBJECT_GRAPHIC(OM237_ROCK);
    // FAKEMATCH(staged-store)
    p->centerX = p->pos.x >> 8;
    p->centerX = ((p->centerX / 240) * PIXEL(240));
    p->floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->afterImages = NULL;
    p->prevMode |= 0xFF;
    p->sameModeCount = 0;
    p->pos.y = p->floorY;
    Player_LoadZeroPalette(NULL, 8);
    SetWeaponElement(2, 4);
  }
  OmegaZero_Update(p);
#else
  INCFUNC("asm/func/OmegaZero_Init.inc");
#endif
}

static void nop_0805d950(BossOmegaZero* _);
static void OmegaZero_TryMakeFlinch(BossOmegaZero* p);
static void OmegaZero_Neutral(BossOmegaZero* p);
static void OmegaZero_Intro(BossOmegaZero* p);
static void OmegaZero_Dash(BossOmegaZero* p);
static void OmegaZero_DoubleJump1(BossOmegaZero* p);
static void OmegaZero_DoubleJump2(BossOmegaZero* p);
static void OmegaZero_TripleSlash1(BossOmegaZero* p);
static void OmegaZero_TripleSlash2(BossOmegaZero* p);
static void OmegaZero_TripleSlash3(BossOmegaZero* p);
static void OmegaZero_DoubleChargeWave1(BossOmegaZero* p);
static void OmegaZero_DoubleChargeWave2(BossOmegaZero* p);
static void OmegaZero_DoubleChargeWave3(BossOmegaZero* p);
static void OmegaZero_Ryuenjin1(BossOmegaZero* p);
static void OmegaZero_Ryuenjin2(BossOmegaZero* p);
static void OmegaZero_Ryuenjin3(BossOmegaZero* p);
static void OmegaZero_Messenkou(BossOmegaZero* p);
static void OmegaZero_Rekkoha(BossOmegaZero* p);
static void OmegaZero_ChargeSaber(BossOmegaZero* p);
static void OmegaZero_ArcBlade1(BossOmegaZero* p);
static void OmegaZero_ArcBlade2(BossOmegaZero* p);
static void OmegaZero_Flinch(BossOmegaZero* p);
static void OmegaZero_Ranbu1(BossOmegaZero* p);
static void OmegaZero_Ranbu2(BossOmegaZero* p);
static void OmegaZero_Ranbu3(BossOmegaZero* p);
static void OmegaZero_Ranbu4(BossOmegaZero* p);

static void OmegaZero_Update(BossOmegaZero* p) {
  // clang-format off
  static const BossOmegaZeroFunc sOmegaZeroUpdates1[24] = {
      OmegaZero_TryMakeFlinch,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      OmegaZero_TryMakeFlinch,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      OmegaZero_TryMakeFlinch,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
      OmegaZero_TryMakeFlinch,
      nop_0805d950,
      nop_0805d950,
      nop_0805d950,
  };
  static const BossOmegaZeroFunc sOmegaZeroUpdates2[24] = {
      [0]  = OmegaZero_Neutral,
      [1]  = OmegaZero_Intro,
      [2]  = OmegaZero_Dash,
      [3]  = OmegaZero_DoubleJump1,
      [4]  = OmegaZero_DoubleJump2,
      [5]  = OmegaZero_TripleSlash1,
      [6]  = OmegaZero_TripleSlash2,
      [7]  = OmegaZero_TripleSlash3,
      [8]  = OmegaZero_DoubleChargeWave1,
      [9]  = OmegaZero_DoubleChargeWave2,
      [10] = OmegaZero_DoubleChargeWave3,
      [11] = OmegaZero_Ryuenjin1,
      [12] = OmegaZero_Ryuenjin2,
      [13] = OmegaZero_Ryuenjin3,
      [14] = OmegaZero_Messenkou,
      [15] = OmegaZero_Rekkoha,
      [16] = OmegaZero_ChargeSaber,
      [17] = OmegaZero_ArcBlade1,
      [18] = OmegaZero_ArcBlade2,
      [19] = OmegaZero_Flinch,
      [20] = OmegaZero_Ranbu1,
      [21] = OmegaZero_Ranbu2,
      [22] = OmegaZero_Ranbu3,
      [23] = OmegaZero_Ranbu4,
  };
  // clang-format on
  if (!OmegaZero_CheckDeath(p)) {
    (sOmegaZeroUpdates1[p->mode[1]])(p);
    (sOmegaZeroUpdates2[p->mode[1]])(p);
  }
}

static void OmegaZero_Death0(BossOmegaZero* p);
static void OmegaZero_Death1(BossOmegaZero* p);

static void OmegaZero_Die(BossOmegaZero* p) {
  static const BossOmegaZeroFunc sOmegaZeroDeads[2] = {
      OmegaZero_Death0,
      OmegaZero_Death1,
  };
  (sOmegaZeroDeads[p->mode[1]])(p);
}

static void nop_0805d950(BossOmegaZero* _) {}

// 0x0805D954
static void OmegaZero_TryMakeFlinch(BossOmegaZero* p) {
  if ((p->body).status & BODY_STATUS_WHITE) {
    p->mode[1] = 19, p->mode[2] = 0;
  }
}

// 01 00 -- --
static void OmegaZero_Neutral(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx = pZero2->pos.x - p->pos.x;
      if (!((dx >= -PIXEL(208)) && (dx <= PIXEL(208)))) {
        p->work[2] = 8;
      } else {
        p->work[2] = 24;
      }
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Hitbox_SetDefs(&p->body, &sOmegaZeroHitboxDefs[1]);
      SET_FACING_2(p, p->pos.x < pZero2->pos.x);
      p->work[2]--;
      if (!((pZero2->body).status & BODY_STATUS_DEAD) && ((pZero2->body).hp != 0) && (p->work[2] == 0)) {
        OmegaZero_CalcNextAction(p);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 01 01 xx --, スクリプトの合図で「我はメシアなり」と名乗り, 会話が終わったら戦闘を始める
static void OmegaZero_Intro(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 24;
      SetSpriteAnimation(p, MOTION(CM063_OMEGA_ZERO, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      PlaySound(SE_OMEGAZERO_MESHIA);
      SetSpriteAnimation(p, MOTION(CM063_OMEGA_ZERO, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 4: {
      CreateOmegaZeroCopy((Entity*)p);
      SetSpriteAnimation(p, MOTION(CM063_OMEGA_ZERO, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 0, p->mode[2] = 1;
        p->work[2] = 30;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 01 02 xx --, 砂煙と残像を出しながら前へダッシュする
static void OmegaZero_Dash(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sOmegaZeroHitboxDefs[3]);
      PlaySound(SE_OMEGAZERO_VOICE_e9);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(3.5);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(3.5) * 2 : 0;
      SetSpriteAnimation(p, MOTION(CM003_ZERO_DASH, 0));
      CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_START, (p->flags & X_FLIP) != 0);
      p->afterImages = CreateAfterImages((Entity*)p);
      p->work[2] = 28;
      p->work[3] = 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]--;
      if (p->work[3] == 0) {
        p->work[3] = 3;
        CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_DUST, (p->flags & X_FLIP) != 0);
      }
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      p->work[2]--;
      if (p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sOmegaZeroHitboxDefs[1]);
      if (p->afterImages != NULL) {
        p->afterImages->work[1] = 1;
        p->afterImages = NULL;
      }
      SetSpriteAnimation(p, MOTION(CM003_ZERO_DASH, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

// 01 03 xx --, 前へ 2 段ジャンプする
static void OmegaZero_DoubleJump1(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(2);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(2) * 2 : 0;
      SetSpriteAnimation(p, MOTION(CM004_ZERO_AIR, 0));
      VELOCITY(p)->y = -PIXEL(5);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > 0) p->mode[2]++;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM004_ZERO_AIR, 0));
      VELOCITY(p)->y = -PIXEL(4);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > 0) p->mode[1] = 4, p->mode[2] = 0;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 01 04 xx --
static void OmegaZero_DoubleJump2(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM004_ZERO_AIR, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);

      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);

      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y >= p->floorY) {
        p->pos.y = p->floorY;
        p->mode[1] = 0, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 01 05 xx --
static void OmegaZero_TripleSlash1(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_OMEGAZERO_VOICE_ea);
      CreateOmegaZeroSaber((Entity*)p, 0);
      SetSpriteAnimation(p, MOTION(CM014_ZERO_SABER_TRIPLE1, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 6, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 01 06 xx --
static void OmegaZero_TripleSlash2(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_OMEGAZERO_VOICE_eb);
      CreateOmegaZeroSaber((Entity*)p, 1);
      SetSpriteAnimation(p, MOTION(CM015_ZERO_SABER_TRIPLE2, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 7, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 01 07 xx --
static void OmegaZero_TripleSlash3(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_OMEGAZERO_VOICE_ec);
      CreateOmegaZeroSaber((Entity*)p, 2);
      SetSpriteAnimation(p, MOTION(CM016_ZERO_SABER_TRIPLE3, 0));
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

// 01 08 xx --
static void OmegaZero_DoubleChargeWave1(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 24;
      CreateOmegaZeroChargeRays(p);
      CreateOmegaZeroChargeParticles(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }

    case 2: {
      SetSpriteAnimation(p, MOTION(CM008_ZERO_BUSTER, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 9, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 01 09 xx --, チャージショットを 2 発撃つ
static void OmegaZero_DoubleChargeWave2(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_OMEGAZERO_VOICE_ed);
      CreateDoubleChargeWave1((Entity*)p);
      SetSpriteAnimation(p, MOTION(CM008_ZERO_BUSTER, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[2] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]--;
      if (p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      PlaySound(SE_OMEGAZERO_VOICE_ed);
      CreateDoubleChargeWave2((Entity*)p);
      SetSpriteAnimation(p, MOTION(CM008_ZERO_BUSTER, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM008_ZERO_BUSTER, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 10, p->mode[2] = 0;
      break;
    }
  }
}

// 01 0A xx --, 斬り上げで三日月の衝撃波を飛ばす
static void OmegaZero_DoubleChargeWave3(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]--;
      if (p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      PlaySound(SE_OMEGAZERO_CHARGE_SABER);
      SetSpriteAnimation(p, MOTION(CM017_ZERO_SABER_SLASH_UP, 0));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if ((p->motion.cmdIdx == 1) && (p->work[2] == 0)) {
        p->work[2] = 1;
        CreateOmegaZeroSaber((Entity*)p, 3);
      }
      if (p->motion.cmdIdx == 3 && p->motion.duration == 1) CreateDoubleChargeWave3((Entity*)p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

// 01 0B xx --, Zero の近くまでダッシュして龍炎刃を構える
static void OmegaZero_Ryuenjin1(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sOmegaZeroHitboxDefs[3]);
      PlaySound(SE_OMEGAZERO_VOICE_e9);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(3.5);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(3.5) * 2 : 0;
      SetSpriteAnimation(p, MOTION(CM003_ZERO_DASH, 0));
      CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_START, (p->flags & X_FLIP) != 0);
      p->afterImages = CreateAfterImages((Entity*)p);
      p->work[2] = 28;
      p->work[3] = 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]--;
      if (p->work[3] == 0) {
        p->work[3] = 3;
        CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_DUST, (p->flags & X_FLIP) != 0);
      }
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      p->work[2]--;
      if ((p->work[2] == 0) || (((pZero2->pos.x - p->pos.x) >= -PIXEL(24)) && ((pZero2->pos.x - p->pos.x) < PIXEL(24)))) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sOmegaZeroHitboxDefs[1]);
      CreateOmegaZeroSaber((Entity*)p, 4);
      PlaySound(SE_OMEGAZERO_RYUENJIN);
      if (p->afterImages != NULL) {
        p->afterImages->work[1] = 1;
        p->afterImages = NULL;
      }
      SetSpriteAnimation(p, MOTION(CM018_ZERO_SABER_TENRETSUJIN, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 12, p->mode[2] = 0;
      break;
    }
  }
}

/*
  01 0C xx --, 龍炎刃で斬り上げながら跳び, 頂点でセイバーを消す
  Jump up
*/
static void OmegaZero_Ryuenjin2(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      p->ryuenjinSaber = CreateOmegaZeroSaber((Entity*)p, 5);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(1);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(1) * 2 : 0;
      VELOCITY(p)->y = -PIXEL(6);
      SetSpriteAnimation(p, MOTION(CM018_ZERO_SABER_TENRETSUJIN, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) {
        Projectile* saber = p->ryuenjinSaber;
        if (saber != NULL) {
          saber->flags &= ~DISPLAY;
          saber->flags &= ~FLIPABLE;
          EXIT_BODY(saber);
          SET_PROJECTILE_ROUTINE(saber, ENTITY_DISAPPEAR);
        }
        p->mode[1] = 13, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

/*
  01 0D xx --
  Fall down
*/
static void OmegaZero_Ryuenjin3(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      CreateOmegaZeroSaber((Entity*)p, 6);
      SetSpriteAnimation(p, MOTION(CM018_ZERO_SABER_TENRETSUJIN, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y >= p->floorY) {
        p->pos.y = p->floorY;
        p->mode[1] = 0, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

/*
  01 0E xx --
  滅閃光
*/
static void OmegaZero_Messenkou(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      CreateOmegaZeroMessenkouSparkle((Entity*)p);
      p->work[2] = 30;
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(CM063_OMEGA_ZERO, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]--;
      if (p->work[2] == 0) p->mode[2]++;
      if ((p->work[3] == 0) && (p->motion.cmdIdx == 3)) {
        PlaySound(SE_OMEGAZERO_MESSENKOU);
        CreateOmegaZeroMessenkouRing((Entity*)p);
        CreateMessenkou((Entity*)p);
        p->work[3] = 1;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM063_OMEGA_ZERO, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

/*
  01 0F xx --
  裂光覇
*/
static void OmegaZero_Rekkoha(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      CreateOmegaZeroRekkohaRing((Entity*)p);
      p->work[2] = 90;
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(CM063_OMEGA_ZERO, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]--;
      if (p->work[2] == 0) p->mode[2]++;
      if ((p->work[3] == 0) && (p->motion.cmdIdx == 3)) {
        s32 i;
        Hitbox_SetDefs(&p->body, &sOmegaZeroHitboxDefs[5]);
        PlaySound(SE_OMEGAZERO_REKKOHA);
        for (i = 0; i < 5; i++) CreateRekkoha((Entity*)p, i);
        p->work[3] = 1;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM063_OMEGA_ZERO, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

// 01 10 xx --
static void OmegaZero_ChargeSaber(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 24;
      CreateOmegaZeroChargeRays(p);
      CreateOmegaZeroChargeParticles(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 0;
      PlaySound(SE_OMEGAZERO_CHARGE_SABER);
      CreateOmegaZeroSaber((Entity*)p, 7);
      SetSpriteAnimation(p, MOTION(CM020_ZERO_SABER_CHARGE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 3 && p->motion.duration == 1) {
        s32 x = p->pos.x - PIXEL(48);
        if (p->flags & X_FLIP) {
          x = p->pos.x + PIXEL(48);
        }
        CreateOzChargeSaberRock(x, 0);
        CreateChargeSaberImpact(&p->pos, (p->flags & X_FLIP) != 0);
        AppendQuake(3, &p->pos);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 01 11 xx --, 前へ 2 段ジャンプしてアークブレードに移る
static void OmegaZero_ArcBlade1(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(2);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(2) * 2 : 0;
      SetSpriteAnimation(p, MOTION(CM004_ZERO_AIR, 0));
      VELOCITY(p)->y = -PIXEL(5);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > 0) p->mode[2]++;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM004_ZERO_AIR, 0));
      VELOCITY(p)->y = -PIXEL(4);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > 0) p->mode[1] = 18, p->mode[2] = 0;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 01 12 xx --, 空中で回転しながら 7 方向に三日月の衝撃波を飛ばし, 落ちる
static void OmegaZero_ArcBlade2(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_OMEGAZERO_CHARGE_SABER);
      p->work[2] = 0;
      p->work[3] = 0;
      CreateOmegaZeroSaber((Entity*)p, 8);
      SetSpriteAnimation(p, MOTION(CM026_ZERO_SABER_AIR_ROLLING, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] == 0) && (p->work[3] < 7)) {
        CreateOzArcBlade((Entity*)p, p->work[3]);
        p->work[2] = 2;
        p->work[3]++;
      }
      p->work[2]--;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      VELOCITY(p)->x = 0;
      CreateOmegaZeroSaber((Entity*)p, 9);
      SetSpriteAnimation(p, MOTION(CM025_ZERO_SABER_AIR, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 4, p->mode[2] = 0;
      break;
    }
  }
}

// 攻撃を受けて後ろへ弾かれ, 床に降りたら Neutral に戻る
static void OmegaZero_Flinch(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_OMEGAZERO_DAMAGE_f2);
      SetSpriteAnimation(p, MOTION(CM050_ZERO_STUN, 0));
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(1);
      VELOCITY(p)->x -= p->attackedFromRight * PIXEL(2);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > p->floorY) {
        p->pos.y = p->floorY;
        p->mode[2]++;
      }
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      UpdateSpriteAnimation(p);
      p->mode[1] = 0, p->mode[2] = 1;
      p->work[2] = 10;
      break;
    }
  }
}

// 01 14 xx --, 残像を出しながら Zero へ飛び込み, 当たったら乱舞の連撃に移る
static void OmegaZero_Ranbu1(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      p->afterImages = CreateAfterImages((Entity*)p);
      SetSpriteAnimation(p, MOTION(CM004_ZERO_AIR, 0));
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(4.5);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(4.5) * 2 : 0;
      VELOCITY(p)->y = -PIXEL(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      OmegaZero_ClampX(p);
      VELOCITY(p)->y += PIXEL(0.063);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > p->floorY) {
        if (p->afterImages != NULL) {
          p->afterImages->work[1] = 1;
          p->afterImages = NULL;
        }
        p->pos.y = p->floorY;
        p->mode[1] = 0, p->mode[2] = 0;
      }
      if ((p->body).status & BODY_STATUS_HIT) {
        if (p->afterImages != NULL) {
          p->afterImages->work[1] = 1;
          p->afterImages = NULL;
        }
        p->pos.y = p->floorY;
        p->mode[1] = 21, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 01 15 xx --, 捕まえた Zero の向こう側へ回り込んで 2 回斬る
static void OmegaZero_Ranbu2(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      bool8 right;
      s32 x;
      PlaySound(SE_OMEGAZERO_VOICE_ea);
      CreateOmegaZeroSaber((Entity*)p, 10);
      SetSpriteAnimation(p, MOTION(CM014_ZERO_SABER_TRIPLE1, 0));
      UNK_COORD(p)->x = pZero2->pos.x;
      right = p->pos.x < UNK_COORD(p)->x;
      SET_FACING_2(p, right);
      x = UNK_COORD(p)->x + PIXEL(24);
      p->pos.x = x - right * PIXEL(48);
      UNK_COORD(p)->y = pZero2->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      _FUN_0801779c(p);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      PlaySound(SE_OMEGAZERO_VOICE_eb);
      CreateOmegaZeroSaber((Entity*)p, 11);
      SetSpriteAnimation(p, MOTION(CM015_ZERO_SABER_TRIPLE2, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      _FUN_0801779c(p);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 22, p->mode[2] = 0;
      break;
    }
  }

  pZero2->pos.x = UNK_COORD(p)->x;
  pZero2->pos.y = UNK_COORD(p)->y;
}

// 01 16 xx --, 乱舞の斬り上げと横斬り, その間 Zero を捕まえた位置に留める
static void OmegaZero_Ranbu3(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_OMEGAZERO_CHARGE_SABER);
      SetSpriteAnimation(p, MOTION(CM017_ZERO_SABER_SLASH_UP, 0));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      _FUN_0801779c(p);
      UpdateSpriteAnimation(p);
      if ((p->motion.cmdIdx == 1) && (p->work[2] == 0)) {
        p->work[2] = 1;
        CreateOmegaZeroSaber((Entity*)p, 12);
      }
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      PlaySound(SE_OMEGAZERO_VOICE_eb);
      CreateOmegaZeroSaber((Entity*)p, 13);
      SetSpriteAnimation(p, MOTION(CM015_ZERO_SABER_TRIPLE2, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      _FUN_0801779c(p);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 23, p->mode[2] = 0;
      break;
    }
  }

  pZero2->pos.x = UNK_COORD(p)->x;
  pZero2->pos.y = UNK_COORD(p)->y;
}

// 01 17 xx --
static void OmegaZero_Ranbu4(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_OMEGAZERO_VOICE_ec);
      CreateOmegaZeroSaber((Entity*)p, 14);
      SetSpriteAnimation(p, MOTION(CM016_ZERO_SABER_TRIPLE3, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      _FUN_0801779c(p);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }

    case 2: {
      PlaySound(SE_OMEGAZERO_CHARGE_SABER);
      SetSpriteAnimation(p, MOTION(CM017_ZERO_SABER_SLASH_UP, 0));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      _FUN_0801779c(p);
      UpdateSpriteAnimation(p);
      if ((p->motion.cmdIdx == 1) && (p->work[2] == 0)) {
        p->work[2] = 1;
        CreateOmegaZeroSaber((Entity*)p, 15);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 11, p->mode[2] = 0;
      }
      break;
    }
  }

  pZero2->pos.x = UNK_COORD(p)->x;
  pZero2->pos.y = UNK_COORD(p)->y;
}

// 02 00 xx --
static void OmegaZero_Death0(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->work[2] = 80;
      SetSpriteAnimation(p, MOTION(CM050_ZERO_STUN, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->actor->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2]++;
      }
      break;
    }

    case 2: {
      p->link = CreateBossExplosion((Entity*)p, (Coords32*)sOmegaZeroExplosionCoords);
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

// 02 01 xx --
static void OmegaZero_Death1(BossOmegaZero* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->work[2] = 80;
      SetSpriteAnimation(p, MOTION(CM050_ZERO_STUN, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->actor->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2]++;
      }
      break;
    }

    case 2: {
      p->link = CreateBossExplosion((Entity*)p, (Coords32*)&sOmegaZeroExplosionCoords[1]);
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

static const HitboxDef sOmegaZeroHitboxDefs[6] = {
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
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(1), -PIXEL(14), PIXEL(16), PIXEL(30)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {-PIXEL(1), -PIXEL(14), PIXEL(16), PIXEL(30)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(2), -PIXEL(10), PIXEL(26), PIXEL(22)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {-PIXEL(2), -PIXEL(10), PIXEL(26), PIXEL(22)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(1), -PIXEL(14), PIXEL(16), PIXEL(30)},
     },
};  // 0x0836512C

// clang-format off
static const u8 sModes[3][16] = {
    /* range short */  {5, 5, 5, 5, 5, 5, 11, 11, 15, 15, 15, 15, 16, 16, 16, 16},
    /* range middle */ {8, 8, 8, 8, 11, 11, 20, 20, 14, 14, 14, 14, 17, 17, 17, 17},
    /* range long */   {2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 11, 11, 11, 11},
}; // 0x083651BC
// clang-format on

static const u8 sOmegaZeroInitModes[4] = {1, 0, 0, 0};  // 0x083651EC

static const Coords32 sOmegaZeroExplosionCoords[2] = {
    {PIXEL(0), -PIXEL(28)},
    {PIXEL(0), -PIXEL(28)},
};  // 0x083651F0
