#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "solid.h"

// 溶岩の間欠泉の上にある岩の足場

static const u8 sLavaGeyserPlatformInitModes[4];
static const Rect sLavaGeyserPlatformSize;

bool8 LavaGeyser_IsFrozen(Solid* p);

static void LavaGeyserPlatform_Init(Solid* p);
static void LavaGeyserPlatform_Update(Solid* p);
static void LavaGeyserPlatform_Die(Solid* p);

const SolidRoutine gLavaGeyserPlatformRoutine = {
    [ENTITY_INIT] = (void*)LavaGeyserPlatform_Init,
    [ENTITY_UPDATE] = (void*)LavaGeyserPlatform_Update,
    [ENTITY_DIE] = (void*)LavaGeyserPlatform_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateLavaGeyserPlatform(Solid* s) {
  Solid* p = AllocEntityFirst(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_LAVA_GEYSER_PLATFORM);
    p->work[0] = 0;
    p->owner = (Entity*)s;
  }
}

static void LavaGeyserPlatform_Init(Solid* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sLavaGeyserPlatformInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sLavaGeyserPlatformSize;
  p->physicsAttr = SHAPE_BLOCK;
  LavaGeyserPlatform_Update(p);
}

static void LavaGeyserPlatform_PreUpdateNop(Solid* p);
static void LavaGeyserPlatform_Mode0(Solid* p);

static void LavaGeyserPlatform_Update(Solid* p) {
  static const SolidFunc sLavaGeyserPlatformPreUpdates[1] = {
      LavaGeyserPlatform_PreUpdateNop,
  };
  static const SolidFunc sLavaGeyserPlatformModes[1] = {
      LavaGeyserPlatform_Mode0,
  };

  if ((p->owner)->mode[0] == 4) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  (sLavaGeyserPlatformPreUpdates[p->mode[1]])(p);
  (sLavaGeyserPlatformModes[p->mode[1]])(p);
}

static void LavaGeyserPlatform_Die(Solid* p) {
  p->flags2 &= ~ENTI_PHYSICS;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void LavaGeyserPlatform_PreUpdateNop(Solid* p) { return; }

static void LavaGeyserPlatform_Mode0(Solid* p) {
  Solid* anchor = (Solid*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM058_VOLCANO_RISING_PLATFORM, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (LavaGeyser_IsFrozen(anchor)) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM058_VOLCANO_RISING_PLATFORM, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (!LavaGeyser_IsFrozen(anchor)) p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
  p->pos.x = anchor->pos.x;
  p->pos.y = anchor->pos.y - PIXEL(15);
}

static const Rect sLavaGeyserPlatformSize = {PIXEL(0), PIXEL(8), PIXEL(40), PIXEL(16)};

static const u8 sLavaGeyserPlatformInitModes[4] = {0, 0, 0, 0};
