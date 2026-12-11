#include "boss/locomo_if.h"

#include "boss.h"
#include "element.h"
#include "enemy/top_gabyoall.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "mod.h"
#include "motion.h"
#include "palette_animation.h"
#include "random.h"
#include "stagerun.h"
#include "system_data.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"

typedef void (*LocomoIFFunc)(LocomoIF*);

static const LocomoIFFunc sLocomoIFUpdates1[7];
static const LocomoIFFunc sLocomoIFUpdates2[7];
static const LocomoIFFunc sLocomoIFDeads[1];
static const HitboxDef sLocomoIFHitboxDefs[3];
static const u8 sLocomoIFInitModes[2];
static const Coords32 sLocomoIFElementCoord;
static const MotionID sLocomoIFMotions[3];

static void LocomoIF_Die(LocomoIF* p);
static void LocomoIF_Update(LocomoIF* p);
static void LocomoIF_OnHit(HitboxBody*, Coords32*, Coords32*);
void CreateLocomoIFPlatform(Boss*);
void CreateLocomoIFChill(s32, s32, u8);
void CreateLocomoIFFlame(s32, s32, u8);
void CreateLocomoIFDebris(Entity*, s32, s32);

static void LocomoIF_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

static bool8 LocomoIF_CheckDeath(LocomoIF* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    LocomoIF_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void LocomoIF_Init(LocomoIF* p) {
  Coords32 c;
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sLocomoIFInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (FLAG(gSystemSaveData.flags, MOD_LOCOMO_IF)) {
    ResetBossBody((void*)p, &sLocomoIFHitboxDefs[0], 48);
  } else {
    ResetBossBody((void*)p, &sLocomoIFHitboxDefs[0], 32);
  }
  HitboxBody_SetOnHit(LocomoIF_OnHit, &p->body);
  p->elfx = NULL;
  LOAD_OBJECT_GRAPHIC(OM021_TOP_GABYOALL);
  LOAD_OBJECT_GRAPHIC(OM084_LOCOMO_IF);
  LOAD_OBJECT_GRAPHIC(OM085_LOCOMO_IF_PLATFORM);
  LOAD_OBJECT_GRAPHIC(OM086_LOCOMO_IF_FLAME);
  LOAD_OBJECT_GRAPHIC(OM087_LOCOMO_IF_CHILL);
  LOAD_OBJECT_GRAPHIC(OM088_LOCOMO_IF_ICE);
  // FAKEMATCH(staged-store)
  p->pos.x = p->pos.x >> 8;
  p->pos.x = (p->pos.x / 240) * PIXEL(240) + PIXEL(120);
  p->pos.y = p->pos.y >> 8;
  p->pos.y = (p->pos.y / 160) * PIXEL(160) + PIXEL(80);
  p->gabyoalls[0] = CreateTopGabyoall(&p->pos, 0, 2);
  c.x = p->pos.x;
  c.y = CAM->pos.y - PIXEL(80);
  p->gabyoalls[1] = CreateTopGabyoall(&c, 2, 2);
  p->gabyoalls[2] = CreateTopGabyoall(&c, 3, 2);
  p->rotation = 0;
  p->isIce = FALSE;
  p->spinPlatforms = FALSE;
  p->paletteAnimID = 0;
  CreateLocomoIFPlatform((Boss*)p);
  LocomoIF_Update(p);
}

// 炎を受けると燃える演出を付ける
static void LocomoIF_Update(LocomoIF* p) {
  if (p->elfx != NULL) {
    if (Element_IsEffectDone(p->elfx)) {
      p->elfx = NULL;
    }
  } else if (((p->body).status & BODY_STATUS_WHITE) && ((p->body).hitElement == ELEMENT_FLAME)) {
    p->elfx = Element_ApplyEffect(23, (HitboxEntity*)p, &sLocomoIFElementCoord);
  }
  if (!LocomoIF_CheckDeath(p)) {
    (sLocomoIFUpdates1[p->mode[1]])(p);
    (sLocomoIFUpdates2[p->mode[1]])(p);
  }
}

static void LocomoIF_Die(LocomoIF* p) { (sLocomoIFDeads[p->mode[1]])(p); }

static void nop_08054ad8(LocomoIF* _) {}

// 閉じたまま 30 フレーム待ってから回転を始める
static void LocomoIF_Wait(LocomoIF* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 登場演出, スクリプトの合図で台座を回し始め, イベントが終わったら戦闘を始める
static void LocomoIF_Appear(LocomoIF* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 0));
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
      p->mode[2] = 3;
      FALLTHROUGH;
    }
    case 3: {
      p->spinPlatforms = TRUE;
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 加速しながら 3 回転ほど回ってから減速する, isIce のときは逆回り
static void LocomoIF_Spin(LocomoIF* p) {
  switch (p->mode[2]) {
    case 0: {
      p->rotation = 0;
      VELOCITY(p)->x = 0;
      p->work[2] = Sqrt(2730);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->rotation += VELOCITY(p)->x;
      VELOCITY(p)->x += 24;
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      VELOCITY(p)->x = Sqrt(2730) * 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->rotation += VELOCITY(p)->x;
      if (p->rotation > 0x307FF) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->work[2] = Sqrt(2730);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      VELOCITY(p)->x -= 24;
      p->rotation += VELOCITY(p)->x;
      if (--p->work[2] == 0) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (p->isIce) {
    p->angle = -(p->rotation >> 8);
  } else {
    p->angle = p->rotation >> 8;
  }
}

// 裏返って体の色を切り替え, 次に吐くものを炎と冷気で入れ替える
static void LocomoIF_SwitchElement(LocomoIF* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_GLACIERLE_EX);
      Hitbox_SetDefs(&p->body, &sLocomoIFHitboxDefs[0]);
      p->angle = 0x80;
      SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 1));
      if (p->paletteAnimID != 0) {
        RemovePaletteAnimation(p->paletteAnimID);
        p->paletteAnimID = 0;
      }
      StartPaletteAnimation(PANIM_245 + p->isIce * 2, (GetEntityPaletteID(p) << 5) | 0x200);
      p->paletteAnimID = PANIM_245 + p->isIce * 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      StepPaletteAnimation(p->paletteAnimID);
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 1) {
        Hitbox_SetDefs(&p->body, &sLocomoIFHitboxDefs[1]);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->angle = 0;
      SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 2));
      if (p->paletteAnimID != 0) {
        RemovePaletteAnimation(p->paletteAnimID);
        p->paletteAnimID = 0;
      }
      StartPaletteAnimation(PANIM_247 - p->isIce * 2, (GetEntityPaletteID(p) << 5) | 0x200);
      p->paletteAnimID = PANIM_247 - p->isIce * 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      StepPaletteAnimation(p->paletteAnimID);
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 1) {
        Hitbox_SetDefs(&p->body, &sLocomoIFHitboxDefs[0]);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 0));
      if (p->paletteAnimID != 0) {
        RemovePaletteAnimation(p->paletteAnimID);
        p->paletteAnimID = 0;
      }
      StartPaletteAnimation(PANIM_246 - p->isIce * 2, (GetEntityPaletteID(p) << 5) | 0x200);
      p->paletteAnimID = PANIM_246 - p->isIce * 2;
      StepPaletteAnimation(p->paletteAnimID);
      UpdateSpriteAnimation(p);
      p->isIce ^= 1;
      p->mode[1] = 5, p->mode[2] = 0;
      break;
    }
  }
}

// 回転を逆向きに減速させて正面 (半回転) で止める
static void LocomoIF_StopSpin(LocomoIF* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = Sqrt(170);
      VELOCITY(p)->x = -(Sqrt(170) * 24);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->rotation += VELOCITY(p)->x;
      VELOCITY(p)->x += 24;
      if (--p->work[2] == 0) {
        p->rotation = 0x8000;
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
  if (p->isIce) {
    p->angle = -(p->rotation >> 8);
  } else {
    p->angle = p->rotation >> 8;
  }
}

// 開いて弱点の判定を出し, 炎か冷気を吐く構えを取る
static void LocomoIF_Open(LocomoIF* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      if (p->motion.cmdIdx == 2) {
        Hitbox_SetDefs(&p->body, &sLocomoIFHitboxDefs[2]);
      }
      break;
    }
    case 2: {
      p->work[2] = 30;
      if (p->isIce) {
        SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 6));
      } else {
        SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 7));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->mode[1] = 6, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 90 フレームのあいだ左右に炎 (下向き) か冷気 (上向き) を吐き, 閉じて最初に戻る
static void LocomoIF_Breathe(LocomoIF* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 4));
      p->work[2] = 90;
      if (p->isIce) {
        PlaySound(SE_UNK_129);
      } else {
        PlaySound(SE_BLAZIN_FIRE_SHOWER);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] % 12 == 0) {
        if (p->isIce) {
          CreateLocomoIFChill(p->pos.x - PIXEL(12), p->pos.y - PIXEL(12), 0);
          CreateLocomoIFChill(p->pos.x + PIXEL(12), p->pos.y - PIXEL(12), 1);
        } else {
          CreateLocomoIFFlame(p->pos.x - PIXEL(12), p->pos.y + PIXEL(12), 0);
          CreateLocomoIFFlame(p->pos.x + PIXEL(12), p->pos.y + PIXEL(12), 1);
        }
      }
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      if (p->motion.cmdIdx == 1) {
        Hitbox_SetDefs(&p->body, &sLocomoIFHitboxDefs[0]);
      }
      break;
    }
  }
}

// 倒されたら爆発しながら煙を出し, アイテムを落としてスクリプトに合図を送る
// 残差はレジスタだけ, 乱数の定数と &d が r8 / r9 で入れ替わり, 原典は &d を y を読んだ直後に作る
// Tier A-C は試済 (% 8 で読み直しが一致, 座標は先に代入してから += で一致, d の宣言位置とスコープ, 並び)
NON_MATCH void LocomoIF_Death(LocomoIF* p) {
#ifdef NONMATCHING_C
  Coords32 c;
  Coords32 d;
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_ENEMY_EXPLODE);
      SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 8));
      if (p->paletteAnimID != 0) {
        RemovePaletteAnimation(p->paletteAnimID);
        p->paletteAnimID = 0;
      }
      if (p->gabyoalls[0] != NULL) p->gabyoalls[0]->shouldDie = TRUE;
      if (p->gabyoalls[1] != NULL) p->gabyoalls[1]->shouldDie = TRUE;
      if (p->gabyoalls[2] != NULL) p->gabyoalls[2]->shouldDie = TRUE;
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      EXIT_BODY(p);
      p->work[2] = 30;
      c.x = p->pos.x;
      c.y = p->pos.y;
      FUN_080b7f70((Entity*)p, &c, (MotionID*)sLocomoIFMotions, 3);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 200;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] % 8 == 0) {
        // FAKEMATCH(plus-minus-n)
        d.x = p->pos.x - PIXEL(32);
        d.x += RANDOM(gRng) & 0x3FFF;
        // FAKEMATCH(plus-minus-n)
        d.y = p->pos.y - PIXEL(32);
        d.y += RANDOM(gRng) & 0x3FFF;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &d);
        // FAKEMATCH(plus-minus-n)
        d.x = p->pos.x - PIXEL(24);
        d.x += RANDOM(gRng) % PIXEL(48);
        // FAKEMATCH(plus-minus-n)
        d.y = p->pos.y - PIXEL(24);
        d.y += RANDOM(gRng) % PIXEL(48);
        CreateLocomoIFDebris((Entity*)p, d.x, d.y);
      }
      if (p->work[2] % 20 == 0) {
        PlaySound(SE_ENEMY_EXPLODE);
      }
      if (p->work[2] == 0) {
        TryDropItem(14, &p->pos);
        gStageRun.vm.active |= VM_FLAG1;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      p->flags &= ~DISPLAY;
      break;
    }
  }
#else
  INCFUNC("asm/func/LocomoIF_Death.inc");
#endif
}

static void LocomoIF_Init(LocomoIF*);
static void LocomoIF_Update(LocomoIF*);
static void LocomoIF_Die(LocomoIF*);

const BossRoutine gLocomoIFRoutine = {
    [ENTITY_INIT] = (void*)LocomoIF_Init,
    [ENTITY_UPDATE] = (void*)LocomoIF_Update,
    [ENTITY_DIE] = (void*)LocomoIF_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void nop_08054ad8(LocomoIF*);

static const LocomoIFFunc sLocomoIFUpdates1[7] = {
    nop_08054ad8,
    nop_08054ad8,
    nop_08054ad8,
    nop_08054ad8,
    nop_08054ad8,
    nop_08054ad8,
    nop_08054ad8,
};

static void LocomoIF_Wait(LocomoIF*);
static void LocomoIF_Appear(LocomoIF*);
static void LocomoIF_Spin(LocomoIF*);
static void LocomoIF_SwitchElement(LocomoIF*);
static void LocomoIF_StopSpin(LocomoIF*);
static void LocomoIF_Open(LocomoIF*);
static void LocomoIF_Breathe(LocomoIF*);

static const LocomoIFFunc sLocomoIFUpdates2[7] = {
    LocomoIF_Wait,
    LocomoIF_Appear,
    LocomoIF_Spin,
    LocomoIF_SwitchElement,
    LocomoIF_StopSpin,
    LocomoIF_Open,
    LocomoIF_Breathe,
};

void LocomoIF_Death(LocomoIF*);

static const LocomoIFFunc sLocomoIFDeads[1] = {
    LocomoIF_Death,
};

static const HitboxDef sLocomoIFHitboxDefs[3] = {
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
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(9), PIXEL(60), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(12)},
     },
};  // 0x08363AF8

static const u8 sLocomoIFInitModes[2] = {1, 0};        // 0x08363B40
static const Coords32 sLocomoIFElementCoord = {0, 0};  // 0x08363B44

static const MotionID sLocomoIFMotions[3] = {
    MOTION(OM084_LOCOMO_IF, 9),
    MOTION(OM084_LOCOMO_IF, 10),
    MOTION(OM084_LOCOMO_IF, 10),
};  // 0x08363B4C
