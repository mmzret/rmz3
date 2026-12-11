#include "vfx/triple_laser_window.h"

#include "entity.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "intr.h"
#include "memory.h"
#include "palette.h"
#include "player.h"
#include "renderer.h"
#include "vfx.h"

typedef void (*TripleLaserWindowFunc)(TripleLaserWindow*);

static void TripleLaserWindow_Init(TripleLaserWindow*);
static void TripleLaserWindow_Update(TripleLaserWindow*);
static void TripleLaserWindow_Die(TripleLaserWindow*);

const VFXRoutine gTripleLaserWindowRoutine = {
    [ENTITY_INIT] = (void*)TripleLaserWindow_Init,
    [ENTITY_UPDATE] = (void*)TripleLaserWindow_Update,
    [ENTITY_DIE] = (void*)TripleLaserWindow_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

TripleLaserWindow* CreateTripleLaserWindow(Entity* q) {
  TripleLaserWindow* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_TRIPLE_LASER_WINDOW);
    p->work[0] = 0, p->work[1] = 0;
    p->owner = q;
  }
  return p;
}

static void TripleLaserWindow_Draw(RenderData*, Viewport*);

static void TripleLaserWindow_Init(TripleLaserWindow* p) {
  SetTaskCallback(&p->task.node, TripleLaserWindow_Draw);
  p->task.ptr = p;
  p->flags &= ~USE_COMMON_OAM_RENDERER;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  TripleLaserWindow_Update(p);
}

static void TripleLaserWindow_Nop0(TripleLaserWindow*);
static void TripleLaserWindow_Nop1(TripleLaserWindow*);
static const TripleLaserWindowFunc sTripleLaserWindowUpdates[2];

// 持ち主 (owner) と link が消えるか, link の mode[2] が 10 以上になるか, ゼロが見えなくなったら消える
static void TripleLaserWindow_Update(TripleLaserWindow* p) {
  Entity* q = p->owner;
  if (q->mode[0] <= ENTITY_UPDATE) {
    if (q->mode[0] != ENTITY_EXIT) {
      Entity* r = p->link;
      if (r->mode[0] <= ENTITY_UPDATE) {
        if ((r->mode[2] < 10) && (r->mode[0] != ENTITY_EXIT)) {
          if (pZero2->flags & DISPLAY) {
            goto _Update;
          }
        }
      }
    }
  }
  p->flags &= ~DISPLAY;
  p->flags &= ~FLIPABLE;
  SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
  return;

_Update:
  (sTripleLaserWindowUpdates[p->mode[1]])(p);
}

static void TripleLaserWindow_Die(TripleLaserWindow* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void TripleLaserWindow_Nop0(TripleLaserWindow*);
static void TripleLaserWindow_Nop1(TripleLaserWindow*);

static const TripleLaserWindowFunc sTripleLaserWindowUpdates[2] = {
    TripleLaserWindow_Nop0,
    TripleLaserWindow_Nop1,
};

static void TripleLaserWindow_Nop0(TripleLaserWindow* p) {}

static void TripleLaserWindow_Nop1(TripleLaserWindow* p) {}

// 頂点 (left, top) から下端までの扇を, 左の辺は d.x, 右の辺は unk_coord.x の傾きで WIN1 の水平範囲として 1 ラインずつ描き, HBlank DMA で流す
static void TripleLaserWindow_Draw(RenderData* t, Viewport* _) {
  TripleLaserWindow* p = t->ptr;
  u16* buf = Malloc(DISPLAY_HEIGHT * 2);
  if (buf != NULL) {
    s32 y;
    FillMemory(0, buf, DISPLAY_HEIGHT * 2);
    (*(u16*)(&gPaletteManager.buf[0])) = 0xFFFF;
    for (y = p->u.laser.top + 1; y < p->u.laser.bottom; y++) {
      s32 left = p->u.laser.left - Q8_MUL_FLOOR(VELOCITY(p)->x, y - p->u.laser.top);
      s32 right = p->u.laser.left - Q8_MUL_FLOOR(UNK_COORD(p)->x, y - p->u.laser.top);
      buf[y] = WIN_RANGE2(left, right & 0xFF);
    }
    Intr_RequestRaster16(buf, REG_ADDR_WIN1H, 2);
  }
}
