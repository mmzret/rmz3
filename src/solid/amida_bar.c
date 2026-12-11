#include "solid/amida_bar.h"

#include "game.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "solid.h"

// シエルのミニゲームのあみだくじの横棒の蓋と, 横棒を選ぶカーソル

static void AmidaBar_InitBarCover(Solid* p);
static void AmidaBar_InitCursor(Solid* p);
static void AmidaBar_UpdateBarCover(Solid* p);
static void AmidaBar_UpdateCursor(Solid* p);

static const s32 sAmidaBarX[10];
static const s32 sAmidaBarY[10];

void CreateAmidaBar(GameState* g, u8 kind, u8 idx) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_AMIDA_BAR);
    p->owner = (Entity*)g;
    p->work[0] = kind;
    p->work[1] = idx;
  }
}

static void AmidaBar_Init(Solid* p) {
  if (p->work[0] == AMIDA_BAR_COVER) {
    AmidaBar_InitBarCover(p);
  } else {
    AmidaBar_InitCursor(p);
  }
}

static void AmidaBar_Update(Solid* p) {
  if (p->work[0] == AMIDA_BAR_COVER) {
    AmidaBar_UpdateBarCover(p);
  } else {
    AmidaBar_UpdateCursor(p);
  }
}

static void AmidaBar_Die(Solid* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }

static void AmidaBar_InitBarCover(Solid* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM232_CIEL_MINIGAME_PARTS, 10));
  UpdateSpriteAnimation(p);
  SET_FACING(p, FALSE);
  (p->spr).oam.priority = 1;
  p->pos.x = sAmidaBarX[p->work[1]];
  p->pos.y = sAmidaBarY[p->work[1]];
  AmidaBar_Update(p);
}

static void AmidaBar_InitCursor(Solid* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM232_CIEL_MINIGAME_PARTS, 12));
  UpdateSpriteAnimation(p);
  SET_FACING(p, FALSE);
  (p->spr).oam.priority = 1;
  AmidaBar_Update(p);
}

// 横棒が無いときだけ蓋を出す
static void AmidaBar_UpdateBarCover(Solid* p) {
  GameState* g = (GameState*)p->owner;
  UpdateSpriteAnimation(p);
  if ((g->scene).mg.ciel.bars[p->work[1]] == 0xFF) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
}

// カーソルを選んでいる横棒の位置へ動かし, unk_05 に合わせて色を変える
static void AmidaBar_UpdateCursor(Solid* p) {
  GameState* g = (GameState*)p->owner;
  CielMinigameState* mg = &(g->scene).mg.ciel;
  u8 cursor = mg->cursor;
  p->pos.x = sAmidaBarX[cursor];
  p->pos.y = sAmidaBarY[cursor];
  if (p->mode[1] == 0) {
    if (mg->unk_05 == 1) {
      SetSpriteAnimation(p, MOTION(OM232_CIEL_MINIGAME_PARTS, 11));
      p->mode[1] = 1;
    }
  } else {
    if (mg->unk_05 == 0) {
      SetSpriteAnimation(p, MOTION(OM232_CIEL_MINIGAME_PARTS, 12));
      p->mode[1] = 0;
    }
  }
  UpdateSpriteAnimation(p);
}

const SolidRoutine gAmidaBarRoutine = {
    [ENTITY_INIT] = AmidaBar_Init,
    [ENTITY_UPDATE] = AmidaBar_Update,
    [ENTITY_DIE] = AmidaBar_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

// 横棒 (CielMinigameState.bars の添字) ごとの座標
static const s32 sAmidaBarX[10] = {
    PIXEL(40),
    PIXEL(104),
    PIXEL(72),
    PIXEL(136),
    PIXEL(40),
    PIXEL(104),
    PIXEL(72),
    PIXEL(136),
    PIXEL(40),
    PIXEL(104),
};

static const s32 sAmidaBarY[10] = {
    PIXEL(40),
    PIXEL(40),
    PIXEL(56),
    PIXEL(56),
    PIXEL(72),
    PIXEL(72),
    PIXEL(88),
    PIXEL(88),
    PIXEL(104),
    PIXEL(104),
};
