#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

/*
  !などの吹き出し
*/

static const MotionID sEmotionBubbleMotions[3];

static void EmotionBubble_Init(VFX*);
static void EmotionBubble_Update(VFX*);
static void EmotionBubble_Die(VFX*);

const VFXRoutine gEmotionBubbleRoutine = {
    [ENTITY_INIT] = (void*)EmotionBubble_Init,
    [ENTITY_UPDATE] = (void*)EmotionBubble_Update,
    [ENTITY_DIE] = (void*)EmotionBubble_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static VFX* unused_CreateVFX15(u8 n, Coords32* c) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_EMOTION_BUBBLE);
    p->pos.x = c->x, p->pos.y = c->y;
    p->work[0] = 0;
    EnableSpriteAnimation_Normal(p);
    SetSpriteAnimation(p, sEmotionBubbleMotions[n]);
  }
  return p;
}

// 0x080B6340
Entity* CreateEmotionBubble(u8 kind, Coords32* target, Coords32* offset) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_EMOTION_BUBBLE);
    p->owner = (void*)target;
    UNK_COORD(p)->x = offset->x, UNK_COORD(p)->y = offset->y;
    p->work[0] = 1;
    EnableSpriteAnimation_Normal(p);
    SetSpriteAnimation(p, sEmotionBubbleMotions[kind]);
    SET_FACING(p, (offset->x < 0));
  }
  return (Entity*)p;
}

static void EmotionBubble_Init(VFX* p) {
  p->flags |= DISPLAY;
  p->spr.oam.priority = 0;
  p->work[2] = SECOND(1);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EmotionBubble_Update(p);
}

static void EmotionBubble_Update(VFX* p) {
  UpdateSpriteAnimation(p);
  if (p->work[0] != 0) {
    Coords32* from = (Coords32*)p->owner;
    p->pos.x = from->x + UNK_COORD(p)->x;
    p->pos.y = from->y + UNK_COORD(p)->y;
  }
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

static void EmotionBubble_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static const MotionID sEmotionBubbleMotions[3] = {
    MOTION(OM003_EMOTION_BUBBLE, 0),
    MOTION(OM003_EMOTION_BUBBLE, 1),
    MOTION(OM003_EMOTION_BUBBLE, 2),
};
