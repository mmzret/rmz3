#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"

// 斬られて倒されたブレイジンの片割れ, 作る経路が見当たらない, 中身は BossSlashedHalf の片割れ (BossSlashedHalf_Drift) とほぼ同じ

static void BlazinSlashedHalf_Init(VFX*);
static void BlazinSlashedHalf_Update(VFX*);
static void BlazinSlashedHalf_Die(VFX*);

const VFXRoutine gBlazinSlashedHalfRoutine = {
    [ENTITY_INIT] = (void*)BlazinSlashedHalf_Init,
    [ENTITY_UPDATE] = (void*)BlazinSlashedHalf_Update,
    [ENTITY_DIE] = (void*)BlazinSlashedHalf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

VFX* CreateBlazinSlashedHalf(Entity* e, Coords32* c, u8 xflip, u32 hasTail) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BLAZIN_SLASHED_HALF);
    p->work[0] = xflip, p->work[1] = hasTail;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = e;
  }
  return p;
}

static void BlazinSlashedHalf_Init(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }
  if (p->work[0] == 0) {
    VELOCITY(p)->x = PIXEL(1) / 2;
  } else {
    VELOCITY(p)->x = -PIXEL(1) / 2;
  }
  VELOCITY(p)->y = 0;
  p->work[2] = 0xFF;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  BlazinSlashedHalf_Update(p);
}

static void BlazinSlashedHalf_Nop(VFX*);
static void BlazinSlashedHalf_Drift(VFX*);

static void BlazinSlashedHalf_Update(VFX* p) {
  static const VFXFunc sBlazinSlashedHalfUpdates[2] = {
      BlazinSlashedHalf_Nop,
      BlazinSlashedHalf_Drift,
  };
  (sBlazinSlashedHalfUpdates[p->mode[1]])(p);
}

static void BlazinSlashedHalf_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void BlazinSlashedHalf_Nop(VFX* _) {}

static void BlazinSlashedHalf_Drift(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->work[1] == 1) {
        SetSpriteAnimation(p, MOTION(CM162_BLAZIN, 5));
      } else {
        SetSpriteAnimation(p, MOTION(CM162_BLAZIN, 26));
      }
      p->work[2] = 60;
      if (VELOCITY(p)->x > 0) {
        UNK_COORD(p)->x = ((p->owner)->pos).x + PIXEL(12);
      } else {
        UNK_COORD(p)->x = ((p->owner)->pos).x - PIXEL(12);
      }
      VELOCITY(p)->y = 0x80;
      UNK_COORD(p)->y = ((p->owner)->pos).y + PIXEL(6);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += ((UNK_COORD(p)->x - p->pos.x) << 4) >> 8;
      p->pos.y += ((UNK_COORD(p)->y - p->pos.y) << 4) >> 8;
      UpdateSpriteAnimation(p);
      if ((p->owner)->flags & DISPLAY) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      break;
    }
    case 2: {
      if (((p->owner)->actor)->signals & (1 << 7)) {
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
        PlaySound(SE_ENEMY_EXPLODE);
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}
