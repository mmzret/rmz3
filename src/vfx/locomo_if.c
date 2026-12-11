#include "entity_pool.h"
#include "global.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"

// ロコモ IF が倒れるときに飛び散る装甲の破片 (LocomoIF_Death)

static void LocomoIFDebris_Init(VFX*);
static void LocomoIFDebris_Update(VFX*);
static void LocomoIFDebris_Die(VFX*);

const VFXRoutine gLocomoIFDebrisRoutine = {
    [ENTITY_INIT] = (void*)LocomoIFDebris_Init,
    [ENTITY_UPDATE] = (void*)LocomoIFDebris_Update,
    [ENTITY_DIE] = (void*)LocomoIFDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateLocomoIFDebris(Entity* e, s32 x, s32 y) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_LOCOMO_IF_DEBRIS);
    p->pos.x = x, p->pos.y = y;
    p->owner = (void*)e;
  }
}

static const u8 sLocomoIFDebrisInitModes[];

static void LocomoIFDebris_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sLocomoIFDebrisInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  LocomoIFDebris_Update(p);
}

static void LocomoIFDebris_Fall(VFX*);

static void LocomoIFDebris_Update(VFX* p) {
  static const VFXFunc sLocomoIFDebrisUpdates[1] = {
      LocomoIFDebris_Fall,
  };
  (sLocomoIFDebrisUpdates[(p->mode)[1]])(p);
}

static void LocomoIFDebris_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

// 跳ね上がって点滅しながら落ち, 地形に当たったら煙を出して消える
static void LocomoIFDebris_Fall(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = (RANDOM(gRng) & 0x3FF) - PIXEL(2);
      VELOCITY(p)->y = -(RANDOM(gRng) & 0x1FF);
      SetSpriteAnimation(p, MOTION(OM084_LOCOMO_IF, 11) + (RANDOM(gRng) & 1));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static const u8 sLocomoIFDebrisInitModes[4] = {0, 0, 0, 0};
