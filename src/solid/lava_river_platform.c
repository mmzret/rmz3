#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "random.h"
#include "solid.h"
#include "sound.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/player.h"
#include "world.h"

typedef struct LavaRiverPlatform {
  HITBOX_ENTITY_HDR;
  s32 bottomOfs;  // 0xB4, 原点から接地する底までの距離, 溶岩に沈むにつれて減る
  u8 unk_b8[12];
} LavaRiverPlatform;
static_assert(sizeof(LavaRiverPlatform) == sizeof(Solid));

typedef void (*LavaRiverPlatformFunc)(LavaRiverPlatform*);

static const Rect sLavaRiverPlatformSize;
static const u8 sLavaRiverPlatformInitModes[4];

static void LavaRiverPlatform_Init(LavaRiverPlatform* p);
static void LavaRiverPlatform_Update(LavaRiverPlatform* p);
static void LavaRiverPlatform_Die(LavaRiverPlatform* p);

const SolidRoutine gLavaRiverPlatformRoutine = {
    [ENTITY_INIT] = (void*)LavaRiverPlatform_Init,
    [ENTITY_UPDATE] = (void*)LavaRiverPlatform_Update,
    [ENTITY_DIE] = (void*)LavaRiverPlatform_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateLavaRiverPlatform(u32 x, u32 y) {
  LavaRiverPlatform* p = AllocEntityFirst(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_LAVA_RIVER_PLATFORM);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
  }
}

static void LavaRiverPlatform_Init(LavaRiverPlatform* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sLavaRiverPlatformInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  p->flags2 |= ENTI_PHYSICS;
  p->size = (Rect*)&sLavaRiverPlatformSize;
  p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
  p->bottomOfs = PIXEL(40);
  LavaRiverPlatform_Update(p);
}

static void LavaRiverPlatform_PreUpdateNop(LavaRiverPlatform* p);
static void LavaRiverPlatform_Mode0(LavaRiverPlatform* p);
static void LavaRiverPlatform_Mode1(LavaRiverPlatform* p);

static void LavaRiverPlatform_Update(LavaRiverPlatform* p) {
  static const LavaRiverPlatformFunc sLavaRiverPlatformPreUpdates[2] = {
      LavaRiverPlatform_PreUpdateNop,
      LavaRiverPlatform_PreUpdateNop,
  };
  static const LavaRiverPlatformFunc sLavaRiverPlatformModes[2] = {
      LavaRiverPlatform_Mode0,
      LavaRiverPlatform_Mode1,
  };
  (sLavaRiverPlatformPreUpdates[p->mode[1]])(p);
  (sLavaRiverPlatformModes[p->mode[1]])(p);
}

static void LavaRiverPlatform_Die(LavaRiverPlatform* p) {
  p->flags2 &= ~ENTI_PHYSICS;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void LavaRiverPlatform_PreUpdateNop(LavaRiverPlatform* _) {}

// 溶岩の川に流されながら沈んでいき, 沈みきったら消える
static void LavaRiverPlatform_Mode0(LavaRiverPlatform* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_77);
      VELOCITY(p)->y = 0;
      p->work[2] = 0;
      UNK_COORD(p)->x = 0;
      SetSpriteAnimation(p, MOTION(OM059_LAVA_PLATFORM, 0));
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy, bottom, speed;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y + p->bottomOfs);
      if (dy < 0) {
        p->pos.y += dy;
      }

      bottom = p->pos.y;
      bottom += p->bottomOfs;
      if (bottom < p->pos.y + PIXEL(16)) {
        bottom = p->pos.y + PIXEL(16);
      }
      speed = Collision_GetConveyorSpeedAt(p->pos.x, bottom + PIXEL(8));
      if (speed != 0) {
        p->pos.x += speed;
      }

      UNK_COORD(p)->x++;
      p->work[2]++;
      if ((p->work[2] & 3) == 0) {
        if ((Camera_GetDistance(CAM, &p->pos) < PIXEL(8)) && (UNK_COORD(p)->x < 120)) {
          Coords32 c;
          // FAKEMATCH(staged-store)
          c.x = p->pos.x - PIXEL(40);
          c.x += RANDOM(gRng) % PIXEL(40);
          c.y = bottom - PIXEL(4);
          CreatePlayerVFX(&c, PLAYER_VFX_DASH_DUST, 0);
        }
      }

      p->bottomOfs -= 96;
      if (p->bottomOfs < -PIXEL(16)) {
        SET_SOLID_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// 溶岩の川へ落ちてきて, 着地したら流され始める
static void LavaRiverPlatform_Mode1(LavaRiverPlatform* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM059_LAVA_PLATFORM, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y + p->bottomOfs);
      if (p->work[2] == 0) {
        VELOCITY(p)->y = PIXEL(1) / 2;
        if (dy == 0) {
          p->work[2] = 1;
        }
      } else if (dy < 0) {
        p->pos.y += dy;
        p->mode[1] = 0;
        p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const Rect sLavaRiverPlatformSize = {PIXEL(0), PIXEL(24), PIXEL(48), PIXEL(48)};

static const u8 sLavaRiverPlatformInitModes[4] = {1, 0, 0, 0};
