#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "renderer.h"
#include "vfx.h"

// Z x (残機数) の表示

static void TaskCB_080be5d0(Sprite*, Viewport*);

static void ExlifeIndicator_Init(VFX*);
static void ExlifeIndicator_Update(VFX*);
static void ExlifeIndicator_Die(VFX*);

const VFXRoutine gExlifeIndicatorRoutine = {
    [ENTITY_INIT] = (VFXFunc)ExlifeIndicator_Init,
    [ENTITY_UPDATE] = (VFXFunc)ExlifeIndicator_Update,
    [ENTITY_DIE] = (VFXFunc)ExlifeIndicator_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

Entity* CreateExlifeIndicator(u8 extraLife) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_EXLIFE_INDICATOR);
    p->work[0] = extraLife;
  }
  return (Entity*)p;
}

static void ExlifeIndicator_Init(VFX* p) {
  SetTaskCallback((void*)&p->spr, TaskCB_080be5d0);
  (p->spr).sprites = (Metasprite*)p;
  p->flags &= ~USE_COMMON_OAM_RENDERER;
  p->flags |= DISPLAY;
  LOAD_OBJECT_GRAPHIC(OM060_EXLIFE_INDICATOR);
  p->pos.x = PIXEL(0), p->pos.y = PIXEL(148);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->work[2] = 0;
  ExlifeIndicator_Update(p);
}

// 32 フレームで左から X=220 へ滑り込み, 127 フレーム目から右へ流れて 160 フレームで消える
// 残差: COS(t * 2) の添字を加算後の t (r2) から作る, 原典は t = 加算前 + 1 を combine で畳んで加算前の値 (r4) から ((old << 25) + 0x42000000) で作る, Tier A-B 試済 (u8 t, ++ を条件に, SIN((t + 32) * 2), t * 2 - 192, p->work[2]++ のあと毎回 work[2] を読む (51 命令), u8 / s32 t = ++p->work[2] (増やす前の値を r4 に残さない))
NON_MATCH static void ExlifeIndicator_Update(VFX* p) {
#ifdef NONMATCHING_C
  s32 t = p->work[2] + 1;
  p->work[2] = t;
  if (p->work[2] <= 32) {
    p->pos.x = SIN(t * 2) * 220;
  } else if (p->work[2] >= 127) {
    p->pos.x = PIXEL(440) - COS(t * 2) * 220;
  }
  if (p->work[2] == 160) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
#else
  INCFUNC("asm/func/ExlifeIndicator_Update.inc");
#endif
}

static void ExlifeIndicator_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void TaskCB_080be5d0(Sprite* s, Viewport* vp) {
  static const MotionID sExlifeIndicatorMotions[10] = {
      MOTION(OM060_EXLIFE_INDICATOR, 0),  // Zx0
      MOTION(OM060_EXLIFE_INDICATOR, 1),  // Zx1
      MOTION(OM060_EXLIFE_INDICATOR, 2),  // Zx2
      MOTION(OM060_EXLIFE_INDICATOR, 3),  // Zx3
      MOTION(OM060_EXLIFE_INDICATOR, 4),  // Zx4
      MOTION(OM060_EXLIFE_INDICATOR, 5),  // Zx5
      MOTION(OM060_EXLIFE_INDICATOR, 6),  // Zx6
      MOTION(OM060_EXLIFE_INDICATOR, 7),  // Zx7
      MOTION(OM060_EXLIFE_INDICATOR, 8),  // Zx8
      MOTION(OM060_EXLIFE_INDICATOR, 9),  // Zx9
  };
  VFX* p = (VFX*)s->sprites;
  Coords32 coord;
  coord.x = p->pos.x - PIXEL(120);
  coord.x += (vp->center).x;
  coord.y = p->pos.y - PIXEL(80);
  coord.y += (vp->center).y;
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, sExlifeIndicatorMotions[p->work[0]]);
  p->spr.oam.priority = 0;
  UpdateSpriteAnimation(p);
  p->spr.c = &coord;
  (s->fn)(s, vp);
  SetTaskCallback((void*)&p->spr, TaskCB_080be5d0);
  p->spr.sprites = (Metasprite*)p;
  p->flags &= ~USE_COMMON_OAM_RENDERER;
}
