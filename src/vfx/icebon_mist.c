#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// アイスボンの冷気のもや

// work[0], 種類
enum {
  KIND_ICE_MAKING = 0,  // 製氷中のもや
  KIND_ICE_CUBE,        // 氷の塊が消えるときのもや
};

static void IcebonMist_Init(VFX*);
static void IcebonMist_Update(VFX*);
static void IcebonMist_Die(VFX*);

const VFXRoutine gIcebonMistRoutine = {
    [ENTITY_INIT] = (void*)IcebonMist_Init,
    [ENTITY_UPDATE] = (void*)IcebonMist_Update,
    [ENTITY_DIE] = (void*)IcebonMist_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// アイスボンが氷を作るときに一緒に出る, 製氷中のもや
void CreateIcebonIceMakingMist(s32 x, s32 y) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_ICEBON_MIST);
    p->pos.x = x, p->pos.y = y;
    p->work[0] = KIND_ICE_MAKING;
  }
}

// アイスボンが作った氷の塊が消えるときに出すもや
void CreateIcebonIceCubeMist(s32 x, s32 y) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_ICEBON_MIST);
    p->pos.x = x, p->pos.y = y;
    p->work[0] = KIND_ICE_CUBE;
  }
}

static const u8 sIcebonMistInitModes[];

static void IcebonMist_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sIcebonMistInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  IcebonMist_Update(p);
}

static void IcebonMist_Drift(VFX*);
static void IcebonMist_Stay(VFX*);

static void IcebonMist_Update(VFX* p) {
  static const VFXFunc sIcebonMistUpdates[2] = {
      IcebonMist_Drift,
      IcebonMist_Stay,
  };
  (sIcebonMistUpdates[p->mode[1]])(p);
}

static void IcebonMist_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static void IcebonMist_Drift(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 9));
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = (RANDOM(gRng) & 0x1FF) - PIXEL(1);
      VELOCITY(p)->y = (RANDOM(gRng) & 0x7F) + (PIXEL(1) / 2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

static void IcebonMist_Stay(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM017_ICEBON_ICE, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

static const u8 sIcebonMistInitModes[4] = {0, 1, 0, 0};  // 0x0836EAFC
