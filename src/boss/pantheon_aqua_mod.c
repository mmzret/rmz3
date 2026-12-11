#include "boss/pantheon_aqua_mod.h"

#include "boss.h"
#include "element.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "mod.h"
#include "palette_animation.h"
#include "player.h"
#include "quake.h"
#include "random.h"
#include "stagerun.h"
#include "system_data.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/circle_window.h"
#include "vm.h"

typedef void (*PAquaModFunc)(PAquaMod*);

void CreatePAquaModLaserSign(Entity* e, s32 x, s32 y);
void createLaserSign2(Entity* e);
void createSweepLaserSign(Entity* e);
void CreatePAquaModElecFlash(Entity* e);
void createPAquaModRubble(s32 x);
void createStretchedArms(Entity* e);
void CreatePAquaModCapturedAqua(Entity* e);
void CreatePAquaModDarkElf(Entity* e);
void CreatePAquaModBubbleFlow(s32 x, s32 y);
void CreatePAquaModRockShard(s32 x, s32 y);
void Unused_CreatePAquaModFlame(Entity* e);
void CreatePAquaModFlameHarpoons(s32 x, s32 y);
void createStretchedGrabArm(Entity* e, bool8 is_right_arm);
static const HitboxDef sPantheonAquaModHitboxDefs[32];

static const PAquaModFunc sPantheonAquaModUpdates1[9];
static const PAquaModFunc sPantheonAquaModUpdates2[9];
static const PAquaModFunc sPantheonAquaModDeads[1];
static const u8 sPantheonAquaModInitModes[4];
static const Coords32 sPantheonAquaModElementCoord;
static const u8 sPantheonAquaModAttackModes[4];

static void PantheonAquaMod_Init(PAquaMod* p);
static void PantheonAquaMod_Update(PAquaMod* p);
static void PantheonAquaMod_Die(PAquaMod* p);

const BossRoutine gPantheonAquaModRoutine = {
    [ENTITY_INIT] = (void*)PantheonAquaMod_Init,
    [ENTITY_UPDATE] = (void*)PantheonAquaMod_Update,
    [ENTITY_DIE] = (void*)PantheonAquaMod_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void PantheonAquaMod_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) { return; }

bool8 PantheonAquaMod_CheckDeath(PAquaMod* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    PantheonAquaMod_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void PantheonAquaMod_Hover(PAquaMod* p) {
  p->x += PIXEL(1);
  p->pos.y = p->y;
  p->pos.y += gSineTable[p->x >> 8] << 2;
}

static void PantheonAquaMod_Init(PAquaMod* p) {
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sPantheonAquaModInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (FLAG(gSystemSaveData.flags, MOD_P_AQUA_MOD)) {
    ResetBossBody((void*)p, &sPantheonAquaModHitboxDefs[0], 80);
  } else {
    ResetBossBody((void*)p, &sPantheonAquaModHitboxDefs[0], 64);
  }
  HitboxBody_SetOnHit(PantheonAquaMod_OnHit, &p->body);
  p->elfx = NULL;
  // FAKEMATCH(staged-store)
  p->pos.x = p->pos.x >> 8;
  p->pos.x = ((p->pos.x / 240) * PIXEL(240)) + PIXEL(120);
  p->pos.y = p->pos.y >> 8;
  p->pos.y = ((p->pos.y / 160) * PIXEL(160)) + PIXEL(80);
  if (p->work[0] == 0) LOAD_OBJECT_GRAPHIC(OM039_PANTHEON_AQUA);
  LOAD_OBJECT_GRAPHIC(OM077_PANTHEON_AQUA_MOD);
  LOAD_OBJECT_GRAPHIC(OM078_PANTHEON_AQUA_MOD_PROJECTILE);
  LOAD_OBJECT_GRAPHIC(OM079_PANTHEON_AQUA_MOD_ROCK);
  LOAD_OBJECT_GRAPHIC(OM080_UNK);
  LOAD_OBJECT_GRAPHIC(OM081_DARK_ELF);
  p->partFlags = 0;
  p->palAnimID = 0;
  p->x = 0;
  p->y = p->pos.y - PIXEL(20);
  p->unk_b9 = 0;
  p->elfx = NULL;
  p->prevMode = 0xFF;
  p->sameModeCount = 0;
  if (p->work[0] == 1) p->pos.y = p->y;
  PantheonAquaMod_Update(p);
}

static void PantheonAquaMod_Update(PAquaMod* p) {
  if ((p->elfx != NULL) && Element_IsEffectDone(p->elfx)) p->elfx = NULL;
  if (!PantheonAquaMod_CheckDeath(p)) {
    (sPantheonAquaModUpdates1[p->mode[1]])(p);
    (sPantheonAquaModUpdates2[p->mode[1]])(p);
  }
}

static void PantheonAquaMod_Die(PAquaMod* p) { (sPantheonAquaModDeads[p->mode[1]])(p); }

static void nop_08051620(PAquaMod* p) {}

// 浮かびながら待ち, 属性攻撃を受けたらエフェクトを出し, 同じ技が 3 回続かないように次の技を選ぶ
static void PantheonAquaMod_Neutral(PAquaMod* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 1));
      p->work[2] = 70;
      if (p->palAnimID != 0) {
        RemovePaletteAnimation(p->palAnimID);
        p->palAnimID = 0;
      }
      StartPaletteAnimation(PANIM_84, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnimID = PANIM_84;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->unk_b9 == 0) {
        if ((p->elfx == NULL) && ((p->body).status & BODY_STATUS_WHITE) && (((p->body).hitElement == ELEMENT_THUNDER) || ((p->body).hitElement == ELEMENT_FLAME) || ((p->body).hitElement == ELEMENT_ICE))) {
          p->elfx = Element_ApplyEffect(21, (HitboxEntity*)p, &sPantheonAquaModElementCoord);
        } else {
          p->work[2]--;
          if ((p->work[2] == 0) && !((pZero2->body).status & BODY_STATUS_DEAD) && ((pZero2->body).hp != 0)) {
            u32 n;
            do {
              n = RANDOM(gRng) & 3;
            } while ((((u8*)sPantheonAquaModAttackModes)[n] == p->prevMode) && (p->sameModeCount > 1));
            if (((u8*)sPantheonAquaModAttackModes)[n] == p->prevMode) p->sameModeCount++;
            p->prevMode = ((u8*)sPantheonAquaModAttackModes)[n];
            p->mode[1] = ((u8*)sPantheonAquaModAttackModes)[n], p->mode[2] = 0;
          }
        }
        PantheonAquaMod_Hover(p);
        StepPaletteAnimation(p->palAnimID);
        UpdateSpriteAnimation(p);
      } else {
        p->unk_b9--;
      }
      Hitbox_SetDefs(&p->body, &sPantheonAquaModHitboxDefs[1]);
      break;
    }
  }
}

// 改造前のパンテオン・アクアとして, スクリプトの合図に合わせてダークエルフに取り込まれるまでの演出
static void PantheonAquaMod_PreBattle(PAquaMod* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 26;
      CreatePAquaModCapturedAqua((Entity*)p);
      CreatePAquaModDarkElf((Entity*)p);
      SET_FACING_2(p, TRUE);
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 0));
      p->work[2] = 0;
      UNK_COORD(p)->y = p->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if ((p->actor)->signals & (1 << 1)) p->mode[2]++;
      p->pos.y = UNK_COORD(p)->y;
      p->pos.y += gSineTable[p->work[2]] << 2;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->partFlags |= (1 << 12);
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 4: {
      p->work[3] = 32;
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      p->work[3]--;
      if ((p->actor)->signals & (1 << 2)) p->mode[2]++;
      break;
    }
    case 6: {
      PlaySound(SE_UNK_63);
      CreatePAquaModBubbleFlow(p->pos.x + PIXEL(30), p->pos.y - PIXEL(29));
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 8: {
      p->work[3] = 32;
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      if (p->partFlags & (1 << 0)) {
        p->work[3]--;
        if (p->work[3] == 0) p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 0));
        UpdateSpriteAnimation(p);
      }
      break;
    }
    case 10: {
      p->work[2] = 200;
      UNK_COORD(p)->x = p->pos.x;
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      s32 x;
      p->work[2]--;
      if ((p->actor)->signals & (1 << 3)) p->mode[1] = 2, p->mode[2] = 0;
      x = UNK_COORD(p)->x - PIXEL(2);
      p->pos.x = x + (RANDOM(gRng) & 0x3FF);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 光の輪を広げて改造後の姿になり, パレットアニメが終わったら OpeningLaser に移る
void PantheonAquaMod_Transform(PAquaMod* p) {
  CircleWindow* w;
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      PlaySound(SE_UNK_11a);
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(16);
      w = (CircleWindow*)CreateCircleWindow(&c, CIRCLE_NORMAL, 0);
      p->link = (Entity*)w;
      if (w != NULL) {
        w->u.circle.winin1 = 0;
        w->u.circle.color[0] = 0;
        w->u.circle.color[1] = 0;
        w->u.circle.color[2] = 0;
        w->u.circle.radius = 0;
      }
      p->work[2] = 50;
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 r;
      r = VELOCITY(p)->x + (PIXEL(88) - VELOCITY(p)->x) / 32;
      VELOCITY(p)->x = r;
      w = (CircleWindow*)p->link;
      if (w != NULL) w->u.circle.radius = r + (r / 8) * (p->work[2] & 1);
      p->work[2]--;
      if (p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SET_FACING_2(p, FALSE);
      p->pos.y = p->y;
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 0));
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      w = (CircleWindow*)p->link;
      if (w != NULL) {
        s32 r = VELOCITY(p)->x;
        w->u.circle.radius = r + (r / 8) * (p->work[2] & 1);
      }
      p->work[2]--;
      if (p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      StartPaletteAnimation(PANIM_82, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnimID = PANIM_82;
      StepPaletteAnimation(p->palAnimID);
      p->work[2] = 96;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      VELOCITY(p)->x -= PIXEL(0.625);
      if (VELOCITY(p)->x < 0) VELOCITY(p)->x = 0;
      w = (CircleWindow*)p->link;
      if (w != NULL) {
        s32 r = VELOCITY(p)->x;
        w->u.circle.radius = r + (r / 8) * (p->work[2] & 1);
      }
      p->work[2]--;
      if (p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 6: {
      w = (CircleWindow*)p->link;
      w->u.circle.erase = TRUE;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if ((u8)StepPaletteAnimation(p->palAnimID) == ANIM_END) p->mode[1] = 3, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 戦闘前の演出, 部品の合図に合わせて光り, レーザーを撃ってから Intro に移る
static void PantheonAquaMod_OpeningLaser(PAquaMod* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_PAQUA_MOD_VOICE_e4);
      p->partFlags &= ~(1 << 2);
      p->partFlags &= ~(1 << 3);
      CreatePAquaModLaserSign((Entity*)p, p->pos.x, p->pos.y);
      if (p->palAnimID != 0) {
        RemovePaletteAnimation(p->palAnimID);
        p->palAnimID = 0;
      }
      StartPaletteAnimation(PANIM_88, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnimID = PANIM_88;
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->partFlags & (1 << 2)) {
        if (p->palAnimID != 0) {
          RemovePaletteAnimation(p->palAnimID);
          p->palAnimID = 0;
        }
        StartPaletteAnimation(PANIM_89, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnimID = PANIM_89;
      }
      if (p->partFlags & (1 << 3)) p->mode[2]++;
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      PlaySound(SE_PAQUA_MOD_LASER);
      createLaserSign2((Entity*)p);
      p->work[2] = 60;
      if (p->palAnimID != 0) {
        RemovePaletteAnimation(p->palAnimID);
        p->palAnimID = 0;
      }
      StartPaletteAnimation(PANIM_84, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnimID = PANIM_84;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]--;
      if (p->work[2] == 0) p->mode[1] = 4, p->mode[2] = 1;
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// スクリプトの合図まで光りながら浮かび, 会話が終わったら戦闘を始める
static void PantheonAquaMod_Intro(PAquaMod* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING_2(p, FALSE);
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 1));
      if (p->palAnimID != 0) {
        RemovePaletteAnimation(p->palAnimID);
        p->palAnimID = 0;
      }
      StartPaletteAnimation(PANIM_84, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnimID = PANIM_84;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) p->mode[2]++;
      PantheonAquaMod_Hover(p);
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 0, p->mode[2] = 1;
        p->work[2] = 70;
      }
      PantheonAquaMod_Hover(p);
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 部品の合図に合わせて光り, 目からなぎ払うレーザーを撃つ
static void PantheonAquaMod_SweepLaser(PAquaMod* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_PAQUA_MOD_VOICE_e5);
      p->partFlags &= ~(1 << 2);
      p->partFlags &= ~(1 << 3);
      p->partFlags &= ~(1 << 4);
      CreatePAquaModLaserSign((Entity*)p, p->pos.x, p->pos.y);
      if (p->palAnimID != 0) {
        RemovePaletteAnimation(p->palAnimID);
        p->palAnimID = 0;
      }
      StartPaletteAnimation(PANIM_88, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnimID = PANIM_88;
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->partFlags & (1 << 2)) {
        if (p->palAnimID != 0) {
          RemovePaletteAnimation(p->palAnimID);
          p->palAnimID = 0;
        }
        StartPaletteAnimation(PANIM_89, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnimID = PANIM_89;
      }
      if (p->partFlags & (1 << 3)) p->mode[2]++;
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      PlaySound(SE_PAQUA_MOD_LASER);
      if (p->palAnimID != 0) {
        RemovePaletteAnimation(p->palAnimID);
        p->palAnimID = 0;
      }
      StartPaletteAnimation(PANIM_84, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnimID = PANIM_84;
      createSweepLaserSign((Entity*)p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->partFlags & (1 << 4)) p->mode[2]++;
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[1] = 0, p->mode[2] = 1;
        p->work[2] = 70;
      }
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// Zero のいる側の腕を伸ばしてつかみ, 腕が戻るまで待つ
static void PantheonAquaMod_GrabArm(PAquaMod* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_PAQUA_MOD_VOICE_e4);
      p->partFlags |= (1 << 5);
      p->partFlags &= ~(1 << 6);
      if (pZero2->pos.x < p->pos.x) {
        Hitbox_SetDefs(&p->body, &sPantheonAquaModHitboxDefs[17]);
        p->work[3] = 0;
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 2));
      } else {
        Hitbox_SetDefs(&p->body, &sPantheonAquaModHitboxDefs[22]);
        p->work[3] = 1;
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 7));
      }
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]--;
      if (p->work[2] == 0) p->mode[2]++;
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (p->work[3] == 0) {
        p->partFlags |= (1 << 7);
        Hitbox_SetDefs(&p->body, &sPantheonAquaModHitboxDefs[9]);
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 3));
      } else {
        Hitbox_SetDefs(&p->body, &sPantheonAquaModHitboxDefs[13]);
        p->partFlags |= (1 << 8);
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 8));
      }
      createStretchedGrabArm((Entity*)p, p->work[3]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->partFlags & (1 << 6)) {
        p->partFlags &= ~(1 << 6);
        CreatePAquaModElecFlash((Entity*)p);
      }
      if (!(p->partFlags & ((1 << 7) | (1 << 8)))) {
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 1));
        p->partFlags &= ~(1 << 5);
        p->mode[1] = 0, p->mode[2] = 1;
        p->work[2] = 70;
      }
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 両腕を壁まで伸ばして部屋を揺らし, 天井から瓦礫を落とす
static void PantheonAquaMod_Rubble(PAquaMod* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_PAQUA_MOD_VOICE_e3);
      Hitbox_SetDefs(&p->body, &sPantheonAquaModHitboxDefs[6]);
      UNK_COORD(p)->x = p->pos.x;
      p->partFlags &= ~(1 << 9);
      p->partFlags &= ~(1 << 10);
      p->partFlags |= (1 << 7);
      p->partFlags |= (1 << 8);
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 14));
      createStretchedArms((Entity*)p);
      p->work[2] = 0;
      p->work[3] = 0;
      UNK_COORD(p)->y = 0;
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->partFlags & (1 << 9)) {
        if (UNK_COORD(p)->y == 0) {
          PlaySound(SE_UNK_10d);
          UNK_COORD(p)->y = 1;
        }
        if (VELOCITY(p)->x % 56 == 0) {
          s32 ofs = (RANDOM(gRng) % 4) * PIXEL(48) - PIXEL(72);
          createPAquaModRubble(p->pos.x + ofs);
        }
        VELOCITY(p)->x++;
        AppendQuake(3, &p->pos);
        p->work[2] += 8;
        if (p->work[2] == 0) {
          p->work[3]++;
          if (p->work[3] > 6) {
            StopSound(SE_UNK_10d);
            p->partFlags |= (1 << 10);
            p->mode[2]++;
          }
        }
        // FAKEMATCH(staged-store)
        p->pos.x = UNK_COORD(p)->x;
        p->pos.x += SIN(p->work[2]) << 3;
      }
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (!(p->partFlags & ((1 << 7) | (1 << 8)))) {
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 1));
        p->mode[1] = 0, p->mode[2] = 1;
        p->work[2] = 70;
      }
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 炎を溜めてから, 炎の銛を 5 本撃つ
static void PantheonAquaMod_FlameHarpoons(PAquaMod* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonAquaModHitboxDefs[27]);
      p->partFlags |= (1 << 11);
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 15));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      PlaySound(SE_PAQUA_MOD_VOICE_e5);
      p->work[2] = 40;
      Unused_CreatePAquaModFlame((Entity*)p);
      if (p->palAnimID != 0) {
        RemovePaletteAnimation(p->palAnimID);
        p->palAnimID = 0;
      }
      StartPaletteAnimation(PANIM_88, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnimID = PANIM_88;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]--;
      if (p->work[2] == 0) p->mode[2]++;
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      PlaySound(SE_ENEMY_SHOT);
      CreatePAquaModFlameHarpoons(p->pos.x, p->pos.y);
      p->partFlags &= ~(1 << 11);
      if (p->palAnimID != 0) {
        RemovePaletteAnimation(p->palAnimID);
        p->palAnimID = 0;
      }
      StartPaletteAnimation(PANIM_89, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnimID = PANIM_89;
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 17));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      StepPaletteAnimation(p->palAnimID);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

// 煙と岩の破片を出しながら点滅して消え, アイテムを落としてスクリプトに知らせる
static void PantheonAquaMod_Death(PAquaMod* p) {
  switch (p->mode[2]) {
    case 0: {
      StopSound(SE_UNK_10d);
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 18));
      if (p->palAnimID != 0) {
        RemovePaletteAnimation(p->palAnimID);
        p->palAnimID = 0;
      }
      StartPaletteAnimation(PANIM_84, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnimID = PANIM_84;
      StepPaletteAnimation(p->palAnimID);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->work[2] = 255;
      p->work[3] = 2;
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] != 0) {
        if (p->work[3] == 1) {
          if (p->palAnimID != 0) {
            RemovePaletteAnimation(p->palAnimID);
            p->palAnimID = 0;
          }
        }
        p->work[3]--;
      }
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] % 8 == 0) {
        Coords32 c;
        s32 x, y;
        // FAKEMATCH(plus-minus-n)
        x = p->pos.x - PIXEL(32);
        c.x = (RANDOM(gRng) & 0x3FFF) + x;
        // FAKEMATCH(plus-minus-n)
        y = p->pos.y - PIXEL(32);
        c.y = (RANDOM(gRng) & 0x3FFF) + y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      }
      if (!((p->work[2] + 2) & 1)) {
        Coords32 pos;
        // IDIOM(plus-minus-n)
        pos.x = p->pos.x + JITTER(gRng, PIXEL(32));
        pos.y = p->pos.y - PIXEL(16) - (RANDOM(gRng) % PIXEL(32));
        CreatePAquaModRockShard(pos.x, pos.y);
      }
      if (p->work[2] % 20 == 0) PlaySound(SE_UNK_31);
      if (p->work[2] < 128) {
        if (p->work[2] & 2) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (p->work[2] == 0) {
        gStageRun.vm.active |= VM_FLAG1;
        TryDropItem(13, &p->pos);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      break;
    }
  }
}

static void nop_08051620(PAquaMod* p);

static const PAquaModFunc sPantheonAquaModUpdates1[9] = {
    nop_08051620,
    nop_08051620,
    nop_08051620,
    nop_08051620,
    nop_08051620,
    nop_08051620,
    nop_08051620,
    nop_08051620,
    nop_08051620,
};

static void PantheonAquaMod_Neutral(PAquaMod* p);
static void PantheonAquaMod_PreBattle(PAquaMod* p);
void PantheonAquaMod_Transform(PAquaMod* p);
static void PantheonAquaMod_OpeningLaser(PAquaMod* p);
static void PantheonAquaMod_Intro(PAquaMod* p);
static void PantheonAquaMod_SweepLaser(PAquaMod* p);
static void PantheonAquaMod_GrabArm(PAquaMod* p);
static void PantheonAquaMod_Rubble(PAquaMod* p);
static void PantheonAquaMod_FlameHarpoons(PAquaMod* p);

static const PAquaModFunc sPantheonAquaModUpdates2[9] = {
    PantheonAquaMod_Neutral,
    PantheonAquaMod_PreBattle,
    PantheonAquaMod_Transform,
    PantheonAquaMod_OpeningLaser,
    PantheonAquaMod_Intro,
    PantheonAquaMod_SweepLaser,
    PantheonAquaMod_GrabArm,
    PantheonAquaMod_Rubble,
    PantheonAquaMod_FlameHarpoons,
};

static void PantheonAquaMod_Death(PAquaMod* p);

static const PAquaModFunc sPantheonAquaModDeads[1] = {
    PantheonAquaMod_Death,
};

static const HitboxDef sPantheonAquaModHitboxDefs[32] = {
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
           remaining : 4,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(6), PIXEL(45), PIXEL(15)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(35)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(27), PIXEL(7), PIXEL(18), PIXEL(18)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(27), PIXEL(7), PIXEL(18), PIXEL(18)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(14), PIXEL(12), PIXEL(12)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(6), PIXEL(45), PIXEL(15)},
           },
    [7] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(35)},
           },
    [8] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(14), PIXEL(12), PIXEL(12)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(6), PIXEL(45), PIXEL(15)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(35)},
           },
    [11] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(27), PIXEL(7), PIXEL(18), PIXEL(18)},
           },
    [12] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(14), PIXEL(12), PIXEL(12)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(6), PIXEL(45), PIXEL(15)},
           },
    [14] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(35)},
           },
    [15] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(27), PIXEL(7), PIXEL(18), PIXEL(18)},
           },
    [16] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(14), PIXEL(12), PIXEL(12)},
           },
    [17] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 4,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(6), PIXEL(45), PIXEL(15)},
           },
    [18] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(35)},
           },
    [19] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(30), -PIXEL(15), PIXEL(18), PIXEL(18)},
           },
    [20] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(27), PIXEL(7), PIXEL(18), PIXEL(18)},
           },
    [21] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(14), PIXEL(12), PIXEL(12)},
           },
    [22] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 4,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(6), PIXEL(45), PIXEL(15)},
           },
    [23] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(35)},
           },
    [24] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(27), PIXEL(7), PIXEL(18), PIXEL(18)},
           },
    [25] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(30), -PIXEL(15), PIXEL(18), PIXEL(18)},
           },
    [26] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(14), PIXEL(12), PIXEL(12)},
           },
    [27] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 4,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(6), PIXEL(45), PIXEL(15)},
           },
    [28] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(35)},
           },
    [29] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(10), PIXEL(7), PIXEL(18), PIXEL(18)},
           },
    [30] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(10), PIXEL(7), PIXEL(18), PIXEL(18)},
           },
    [31] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(14), PIXEL(12), PIXEL(12)},
           },
};  // 0x0836364C

static const u8 sPantheonAquaModInitModes[4] = {1, 4, 0, 0};
static const Coords32 sPantheonAquaModElementCoord = {PIXEL(0), PIXEL(0)};
static const u8 sPantheonAquaModAttackModes[4] = {5, 6, 7, 8};
