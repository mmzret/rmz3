#include "bg.h"
#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "game.h"
#include "global.h"
#include "mosaic.h"
#include "player.h"
#include "player/zero.h"
#include "progress.h"
#include "score.h"
#include "spawn.h"
#include "trig.h"
#include "vfx.h"

// ステージ (周回) 全体に効く効果をオンにするサイバーエルフ (バイズ, メットール系, タイム系など), 画面にモザイクをかけてから効果のフラグを立てる

typedef struct StageEffectElf {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* player;     // 0xB4
  u8 spinPhase;       // 0xB8
  u8 particleTimer;   // 0xB9
  u16 lifetime;       // 0xBA
  s32 radius;         // 0xBC
  u8 fadeTimer;       // 0xC0
  u8 unk_c1[3];       // 0xC1
} StageEffectElf;
static_assert(sizeof(StageEffectElf) == sizeof(CyberElf));

static const u16 sElfEffectFlags[7];
static const u8 sFusionPenalties[7];

static void StageEffectElf_Init(StageEffectElf* p);
static void StageEffectElf_Update(StageEffectElf* p);
static void StageEffectElf_Die(StageEffectElf* p);

const ElfRoutine gStageEffectElfRoutine = {
    [ENTITY_INIT] = (void*)StageEffectElf_Init,
    [ENTITY_UPDATE] = (void*)StageEffectElf_Update,
    [ENTITY_DIE] = (void*)StageEffectElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateStageEffectElf(Player* z, u8 variant, bool8 upgraded, u8 _) {
  StageEffectElf* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_STAGE_EFFECT);
    p->player = z;
    p->work[0] = variant, p->work[1] = upgraded;
  }
  return (Entity*)p;
}

static void StageEffectElf_Init(StageEffectElf* p) {
  Player* z = p->player;
  gPause = TRUE;
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, CyberElf_GetMotion(2));
  SET_FACING_2(p, (z->flags & X_FLIP) != 0);
  p->spr.oam.priority = 0;
  p->radius = 0;
  p->spinPhase = 0;
  p->particleTimer = 32;
  p->lifetime = 288;
  StageEffectElf_Update(p);
}

// ゼロの周りを渦巻き状に広がりながら回り, 残り時間が少なくなると画面のモザイクを強めていく
static void StageEffectElf_Update(StageEffectElf* p) {
  s32 radius, t, dir;
  u32 lifetime;
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  UpdateSpriteAnimation(p);
  if ((z->body.status & BODY_STATUS_DEAD) || (z->body.hp == 0)) {
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    return;
  }
  p->pos.x = z->pos.x + r.x;
  p->pos.y = z->pos.y + r.y;
  radius = p->radius + PIXEL(0.375);
  p->radius = radius;
  t = p->spinPhase + 1;
  t %= 48;
  p->spinPhase = t;
  t = (t << 8) / 48;
  dir = (p->flags & X_FLIP) ? 1 : -1;
  p->pos.x += Q8_MUL_FLOOR(radius, COS(t)) * dir;
  p->pos.y += Q8_MUL_FLOOR(radius, SIN(t));
  lifetime = p->lifetime - 1;
  p->lifetime = lifetime;
  if (--p->particleTimer == 0xFF) {
    CreateElfParticle(&p->pos, 0);
    p->particleTimer = 32;
  }
  if (lifetime == 0) SET_ELF_ROUTINE(p, ENTITY_DIE);
  if (lifetime < 240) {
    u32 lv;
    lifetime = 240 - lifetime;
    lv = lifetime * 15;
    lv /= 240;
    lifetime %= 16;
    lifetime /= 4;
    if (lifetime == 1) lv++;
    gMOSAIC = ((lv & 15) | ((lv & 15) << 4)) | (((lv & 15) | ((lv & 15) << 4)) << 8);
  }
}

// エルフを使用済みにして減点と効果のフラグを適用し, モザイクを戻しながら消える
static void StageEffectElf_Die(StageEffectElf* p) {
  u32 fade, lv;
  Player* z = p->player;
  if (p->mode[1] == 0) {
    u8** flags;
    u16 flag;
    CreateElfParticleRing(&p->pos, 0);
    flags = &gElfFlags;
    (*flags)[ZERO_B4(z)->usingElf] |= ELF_FLAG_USED;
    if (sFusionPenalties[p->work[0]] != 0) (ZERO_B4(z)->status).fusions += sFusionPenalties[p->work[0]];
    if ((gScore.total)->fusionCount < 99) (gScore.total)->fusionCount++;
    flag = sElfEffectFlags[p->work[0]];
    SET_FLAG(gRunProgress.progress.flags, flag);
    if (flag == BYSE_ENABLED) {
      SET_FLAG((&gGameState.save.progress)->flags, BYSE_ENABLED);
      SET_FLAG((&gGameState.save.savedProgress)->flags, BYSE_ENABLED);
    }
    if (flag == TIME_ELF_ENABLED) {
      if ((gTimeElfTimer & 0x7FFF) + SECOND(30) > 0x7FFF) {
        gTimeElfTimer = 0xFFFF;
      } else {
        gTimeElfTimer = (gTimeElfTimer + SECOND(30)) | 0x8000;
      }
    }
    if (flag == FLAG_RANK_ELF) (gScore.total)->rank = RANK_A;
    gPause = FALSE;
    p->fadeTimer = 4;
    p->mode[1]++;
  } else if (p->mode[1] == 1) {
    gPause = TRUE;
    p->mode[1]++;
  }
  fade = p->fadeTimer - 1;
  p->fadeTimer = fade;
  if (fade == 0) {
    gPause = FALSE;
    p->flags &= ~DISPLAY;
    SET_ELF_ROUTINE(p, ENTITY_EXIT);
  }
  lv = (fade * 15) / 4;
  gMOSAIC = ((lv & 15) | ((lv & 15) << 4)) | (((lv & 15) | ((lv & 15) << 4)) << 8);
}

// 使ったエルフの種類 (work[0]) ごとに立てる効果のフラグ
static const u16 sElfEffectFlags[7] = {
    [STAGE_EFFECT_ITEM_DOUBLE] = BYSE_ENABLED,
    [STAGE_EFFECT_ITEM_DROP] = DYLPHINA_ENABLED,
    [STAGE_EFFECT_METTAUR] = METTAUR_ENABLED,
    [STAGE_EFFECT_ERASE_ENEMIES] = ARMOR_ELF_ENABLED,
    [STAGE_EFFECT_TIME_STOP] = TIME_ELF_ENABLED,
    [STAGE_EFFECT_BOSS_HALF_HP] = GIANT_ELF_ENABLED,
    [STAGE_EFFECT_RANK_A] = FLAG_RANK_ELF,
};

static const u8 sFusionPenalties[7] = {
    [STAGE_EFFECT_ITEM_DOUBLE] = 5,
    [STAGE_EFFECT_ITEM_DROP] = 0,
    [STAGE_EFFECT_METTAUR] = 1,
    [STAGE_EFFECT_ERASE_ENEMIES] = 5,
    [STAGE_EFFECT_TIME_STOP] = 1,
    [STAGE_EFFECT_BOSS_HALF_HP] = 5,
    [STAGE_EFFECT_RANK_A] = 1,
};
