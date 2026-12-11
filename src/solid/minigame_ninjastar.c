#include "entity.h"
#include "game.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "solid.h"
#include "trig.h"

// ファントムのミニゲームに出てくるでかい手裏剣

static const u8 sMgNinjaStarInitModes[4];
static const SolidFunc sMgNinjaStarPreUpdates[2];
static const SolidFunc sMgNinjaStarModes[2];
static const Rect sMgNinjaStarRects[2];

static void MgNinjaStar_Init(Solid* p);
static void MgNinjaStar_Update(Solid* p);
static void MgNinjaStar_Die(Solid* p);
static void MgNinjaStar_PreUpdateNop(Solid* _);
static void MgNinjaStar_Still(Solid* p);
static void MgNinjaStar_Orbit(Solid* p);

const SolidRoutine gMinigameNinjaStarRoutine = {
    [ENTITY_INIT] = MgNinjaStar_Init,
    [ENTITY_UPDATE] = MgNinjaStar_Update,
    [ENTITY_DIE] = MgNinjaStar_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

void CreateStillMgNinjaStar(PhantomMinigameState* s, s32 x, s32 y) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_MG_NINJASTAR);
    p->work[0] = 0;
    p->pos.x = x;
    p->pos.y = y;
    p->owner = (Entity*)s;
  }
}

void CreateOrbitingMgNinjaStar(PhantomMinigameState* s, s32 x, s32 y, bool8 clockwise) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_MG_NINJASTAR);
    p->work[0] = 1;
    p->pos.x = x;
    p->pos.y = y;
    p->owner = (Entity*)s;
    p->work[2] = clockwise;
  }
}

static void MgNinjaStar_Init(Solid* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sMgNinjaStarInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  MgNinjaStar_Update(p);
}

// ファントムから 192 ピクセル以上後ろに離れたら消え, それまでは画面と一緒に流れる
static void MgNinjaStar_Update(Solid* p) {
  PhantomMinigameState* s = (PhantomMinigameState*)p->owner;
  if (s->phantom->pos.x - p->pos.x > PIXEL(192)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
  } else {
    p->pos.x += s->scrollDx;
    UNK_COORD(p)->x += s->scrollDx;
    (sMgNinjaStarPreUpdates[p->mode[1]])(p);
    (sMgNinjaStarModes[p->mode[1]])(p);
  }
}

static void MgNinjaStar_Die(Solid* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }

static void MgNinjaStar_PreUpdateNop(Solid* _) {}

// その場で回り, ファントムが上にいるときだけ足場になる
static void MgNinjaStar_Still(Solid* p) {
  PhantomMinigameState* s = (PhantomMinigameState*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM134_NINJA_STAR, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (s->phantom->pos.y < p->pos.y - PIXEL(1)) {
        p->flags2 |= ENTI_PHYSICS;
        p->size = (Rect*)&sMgNinjaStarRects[0];
        p->physicsAttr = SHAPE_BLOCK;
      } else {
        p->flags2 &= ~ENTI_PHYSICS;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 置かれた位置を中心に横長の楕円を描いて回り, ファントムが上にいるときだけ足場になる
static void MgNinjaStar_Orbit(Solid* p) {
  PhantomMinigameState* s = (PhantomMinigameState*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = s->starSpeed;
      SetSpriteAnimation(p, MOTION(OM134_NINJA_STAR, 0));
      SET_FACING(p, TRUE);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // FAKEMATCH(staged-store)
      p->pos.x = UNK_COORD(p)->x;
      p->pos.x += COS(VELOCITY(p)->x >> 8) * 48;
      p->pos.y = UNK_COORD(p)->y;
      p->pos.y += SIN(VELOCITY(p)->x >> 8) * 8;
      if (p->work[2] != 0) {
        VELOCITY(p)->x += VELOCITY(p)->y;
      } else {
        VELOCITY(p)->x -= VELOCITY(p)->y;
      }
      if (s->phantom->pos.y < p->pos.y - PIXEL(1)) {
        p->flags2 |= ENTI_PHYSICS;
        p->size = (Rect*)&sMgNinjaStarRects[1];
        p->physicsAttr = SHAPE_BLOCK;
      } else {
        p->flags2 &= ~ENTI_PHYSICS;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const SolidFunc sMgNinjaStarPreUpdates[2] = {
    MgNinjaStar_PreUpdateNop,
    MgNinjaStar_PreUpdateNop,
};

static const SolidFunc sMgNinjaStarModes[2] = {
    MgNinjaStar_Still,
    MgNinjaStar_Orbit,
};

static const u8 sMgNinjaStarInitModes[4] = {0, 1, 0, 0};

static const Rect sMgNinjaStarRects[2] = {
    {0, 0x600, 0x2000, 0x1000},
    {0, 0x600, 0x2000, 0x1000},
};
