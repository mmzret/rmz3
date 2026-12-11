#include "vfx/exceed_buster_neo_window.h"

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

extern Player* pZero2;

typedef void (*ExceedBusterNeoWindowFunc)(ExceedBusterNeoWindow*);

static void ExceedBusterNeoWindow_Init(ExceedBusterNeoWindow*);
static void ExceedBusterNeoWindow_Update(ExceedBusterNeoWindow*);
static void ExceedBusterNeoWindow_Die(ExceedBusterNeoWindow*);

const VFXRoutine gExceedBusterNeoWindowRoutine = {
    [ENTITY_INIT] = (VFXFunc)ExceedBusterNeoWindow_Init,
    [ENTITY_UPDATE] = (VFXFunc)ExceedBusterNeoWindow_Update,
    [ENTITY_DIE] = (VFXFunc)ExceedBusterNeoWindow_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

ExceedBusterNeoWindow* CreateExceedBusterNeoWindow(Entity* e) {
  ExceedBusterNeoWindow* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_EXCEED_BUSTER_NEO_WINDOW);
    p->work[0] = 0, p->work[1] = 0;
    p->owner = e;
  }
  return p;
}

static void ExceedBusterNeoWindow_Draw(RenderData*, Viewport*);

static void ExceedBusterNeoWindow_Init(ExceedBusterNeoWindow* p) {
  SetTaskCallback(&p->task.node, ExceedBusterNeoWindow_Draw);
  p->task.ptr = p;
  p->flags &= ~USE_COMMON_OAM_RENDERER;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  ExceedBusterNeoWindow_Update(p);
}

static void ExceedBusterNeoWindow_Nop0(ExceedBusterNeoWindow*);
static void ExceedBusterNeoWindow_Nop1(ExceedBusterNeoWindow*);

static void ExceedBusterNeoWindow_Update(ExceedBusterNeoWindow* p) {
  static const ExceedBusterNeoWindowFunc sExceedBusterNeoWindowUpdates[2] = {
      ExceedBusterNeoWindow_Nop0,
      ExceedBusterNeoWindow_Nop1,
  };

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
  (sExceedBusterNeoWindowUpdates[p->mode[1]])(p);
}

static void ExceedBusterNeoWindow_Die(ExceedBusterNeoWindow* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void ExceedBusterNeoWindow_Nop0(ExceedBusterNeoWindow* _) {}

static void ExceedBusterNeoWindow_Nop1(ExceedBusterNeoWindow* _) {}

static const u8 sWindowRightOfs[32] = {
    2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1,
};

// オメガ ZX の X の後ろに 32 ラインの帯状の窓 (WIN1) を HBlank DMA で張る
// RESIDUAL
// 残差: 表の添字 y - top をスタックに逃がし, x の読み込みが添字の計算と表の参照の間に入る (64 対 68 命令, 他は一致)
// 試済: 0x74.. を TripleLaserWindow と同じ共用体にして毎回読み直す形にした, 終わりの行の書き方 4 通り, 足し算の左右, 添字をループ内 / ブロックの変数に入れる, x を変数に受ける, u8 の添字 (4 か所まで減るが切り詰めが入る)
// 未: 添字がレジスタを取れずスタックに落ちる原因 (global alloc で低位レジスタが埋まる形)
NON_MATCH static void ExceedBusterNeoWindow_Draw(RenderData* t, Viewport* _) {
#ifdef NONMATCHING_C
  ExceedBusterNeoWindow* p = t->ptr;
  u16* buf = Malloc(DISPLAY_HEIGHT * 2);
  if (buf != NULL) {
    s32 y;
    FillMemory(0, buf, DISPLAY_HEIGHT * 2);
    (*(u16*)(&gPaletteManager.buf[0])) = 0xFFFF;
    for (y = p->u.window.top + p->u.window.inset; y < p->u.window.top + (32 - p->u.window.inset); y++) {
      buf[y] = (sWindowRightOfs[y - p->u.window.top] + p->u.window.x) & 0xFF;
    }
    Intr_RequestRaster16(buf, REG_ADDR_WIN1H, 2);
  }
#else
  INCFUNC("asm/func/ExceedBusterNeoWindow_Draw.inc");
#endif
}
