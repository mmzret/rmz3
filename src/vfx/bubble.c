#include "vfx/bubble.h"

#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "stagerun.h"
#include "tile.h"
#include "trig.h"
#include "vfx.h"
#include "world.h"

typedef void (*BubbleVFXFunc)(BubbleVFX*);

static void Bubble_Init(BubbleVFX*);
static void Bubble_Update(BubbleVFX*);
static void Bubble_Die(BubbleVFX*);

const VFXRoutine gBubbleRoutine = {
    [ENTITY_INIT] = (void*)Bubble_Init,
    [ENTITY_UPDATE] = (void*)Bubble_Update,
    [ENTITY_DIE] = (void*)Bubble_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateBubble(s32 x, s32 y, u8 kind) {
  BubbleVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BUBBLE);
    p->work[0] = kind;
    p->pos.x = x, p->pos.y = y;
  }
}

void Bubble_InitKind0(BubbleVFX*);
void Bubble_InitKind1(BubbleVFX*);
void Bubble_InitKind2(BubbleVFX*);
void Bubble_InitKind3(BubbleVFX*);

static void Bubble_Init(BubbleVFX* p) {
  static const BubbleVFXFunc sBubbleInitializers[4] = {
      Bubble_InitKind0,
      Bubble_InitKind1,
      Bubble_InitKind2,
      Bubble_InitKind3,
  };
  (sBubbleInitializers[p->work[0]])(p);
}

static void Bubble_UpdateKind0(BubbleVFX*);
static void Bubble_UpdateKind1(BubbleVFX*);
static void Bubble_UpdateKind2(BubbleVFX*);
static void Bubble_UpdateKind3(BubbleVFX*);

static void Bubble_Update(BubbleVFX* p) {
  static const BubbleVFXFunc sBubbleUpdates[4] = {
      Bubble_UpdateKind0,
      Bubble_UpdateKind1,
      Bubble_UpdateKind2,
      Bubble_UpdateKind3,
  };
  if (p->life != 0) {
    if (p->life-- < 32) {
      if (p->life & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
    }
  } else {
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sBubbleUpdates[p->work[0]])(p);
}

static void Bubble_Die(BubbleVFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

void Bubble_InitKind0(BubbleVFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 13));
  VELOCITY(p)->x = PIXEL(1) / 4 - (RANDOM(gRng) & 0x7F);
  VELOCITY(p)->y = PIXEL(3) / 4 + (RANDOM(gRng) & 0x1F);
  p->baseX = p->pos.x;
  p->work[2] = RANDOM(gRng);
  p->work[3] = RANDOM(gRng);
  p->life = 0x80;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  Bubble_Update(p);
}

void Bubble_InitKind1(BubbleVFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 12));
  VELOCITY(p)->x = PIXEL(2);
  VELOCITY(p)->y = PIXEL(1) / 2 + (RANDOM(gRng) & 0x1F);
  p->baseX = p->pos.x;
  p->work[2] = RANDOM(gRng);
  p->work[3] = RANDOM(gRng);
  p->life = 0x80;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  Bubble_Update(p);
}

void Bubble_InitKind2(BubbleVFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 13));
  VELOCITY(p)->x = PIXEL(1) / 2 - (RANDOM(gRng) & 0xFF);
  VELOCITY(p)->y = PIXEL(9) / 2 + (RANDOM(gRng) & 0xFF);
  p->baseX = p->pos.x;
  p->work[2] = RANDOM(gRng);
  p->work[3] = RANDOM(gRng);
  p->life = 0x80;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  Bubble_Update(p);
}

void Bubble_InitKind3(BubbleVFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 12));
  VELOCITY(p)->x = PIXEL(2);
  VELOCITY(p)->y = PIXEL(4) + (RANDOM(gRng) & 0xFF);
  p->baseX = p->pos.x;
  p->work[2] = RANDOM(gRng);
  p->work[3] = RANDOM(gRng);
  p->life = 0x80;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  Bubble_Update(p);
}

// 左右に揺れながら浮かび, 画面外か水面より上に出たら消える
static void Bubble_UpdateKind0(BubbleVFX* p) {
  UpdateSpriteAnimation(p);
  p->work[2] += 8;
  p->pos.y -= VELOCITY(p)->y;
  p->pos.x += VELOCITY(p)->x + (SIN(p->work[2]) >> 2);
  if ((Camera_GetDistance(CAM, &p->pos) != 0) || ((gWorld.sea >= p->pos.y - VELOCITY(p)->y * 2) && (GetTileAttr(p->pos.x, p->pos.y) != TATTR_SOFT_PLATFORM))) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 揺れ幅を広げながら浮かび, 画面外か水面より上に出たら消える
static void Bubble_UpdateKind1(BubbleVFX* p) {
  UpdateSpriteAnimation(p);
  p->work[2]++;
  VELOCITY(p)->x += 8;
  p->pos.y -= VELOCITY(p)->y;
  p->pos.x = p->baseX + SIN(p->work[2]) * (VELOCITY(p)->x >> 8);
  if ((Camera_GetDistance(CAM, &p->pos) != 0) || ((gWorld.sea >= p->pos.y - VELOCITY(p)->y * 2) && (GetTileAttr(p->pos.x, p->pos.y) != TATTR_SOFT_PLATFORM))) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 一度沈んでから揺れながら浮かび上がり, 画面外か水面より上に出たら消える
static void Bubble_UpdateKind2(BubbleVFX* p) {
  UpdateSpriteAnimation(p);
  p->work[2] += 8;
  VELOCITY(p)->y -= PIXEL(3) / 8;
  if (VELOCITY(p)->y < -PIXEL(1)) VELOCITY(p)->y = -PIXEL(1);
  p->pos.y += VELOCITY(p)->y;
  p->pos.x += VELOCITY(p)->x + (SIN(p->work[2]) >> 2);
  if ((Camera_GetDistance(CAM, &p->pos) != 0) || ((gWorld.sea >= p->pos.y - VELOCITY(p)->y * 2) && (GetTileAttr(p->pos.x, p->pos.y) != TATTR_SOFT_PLATFORM))) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 一度沈んでから揺れ幅を広げながら浮かび上がり, 画面外か水面より上に出たら消える
static void Bubble_UpdateKind3(BubbleVFX* p) {
  UpdateSpriteAnimation(p);
  p->work[2]++;
  VELOCITY(p)->x += 8;
  VELOCITY(p)->y -= PIXEL(3) / 8;
  if (VELOCITY(p)->y < -PIXEL(1)) VELOCITY(p)->y = -PIXEL(1);
  p->pos.y += VELOCITY(p)->y;
  p->pos.x = p->baseX + SIN(p->work[2]) * (VELOCITY(p)->x >> 8);
  if ((Camera_GetDistance(CAM, &p->pos) != 0) || ((gWorld.sea >= p->pos.y - VELOCITY(p)->y * 2) && (GetTileAttr(p->pos.x, p->pos.y) != TATTR_SOFT_PLATFORM))) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}
