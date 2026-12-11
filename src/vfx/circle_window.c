#include "vfx/circle_window.h"

#include "bg.h"
#include "entity_pool.h"
#include "gba/syscall.h"
#include "gfx.h"
#include "global.h"
#include "input.h"
#include "intr.h"
#include "memory.h"
#include "palette.h"
#include "vfx.h"
#include "window.h"

/*
  背景色で塗りつぶした円を WIN1 で描く (スプライトは持たない)
  円の内側では winin1 に入っていないレイヤーが消えて背景色が見える
  色 (color) と半径 (radius) は呼び出し側が毎フレーム書き換える, erase を 0 以外にすると消える
  d.y を 0 以外にすると, 中心から離れたラインほど横にずらして傾いた形にする (1 ラインあたり d.y / 256 ピクセル)
  変身演出 (Deathtanz_Transform, PantheonAquaMod_Transform) やトランジション (CopyX_Death4) などで使われる
*/

typedef void (*CircleWindowFunc)(CircleWindow*);

// 走査線 1 本の左右端を画面の中に収めて WIN1H の値にする
#define CIRCLE_WINDOW_LINE(dst, l, r)                 \
  {                                                   \
    s16 left, right;                                  \
    left = (l);                                       \
    if (left < 0) left = 0;                           \
    if (left > DISPLAY_WIDTH) left = DISPLAY_WIDTH;   \
    right = (r);                                      \
    if (right < 0) right = 0;                         \
    if (right > DISPLAY_WIDTH) right = DISPLAY_WIDTH; \
    (dst) = WIN_RANGE(left, right);                   \
  }

static void CircleWindow_Init(CircleWindow*);
static void CircleWindow_Update(CircleWindow*);
static void CircleWindow_Die(CircleWindow*);

const VFXRoutine gCircleWindowRoutine = {
    [ENTITY_INIT] = (VFXFunc)CircleWindow_Init,
    [ENTITY_UPDATE] = (VFXFunc)CircleWindow_Update,
    [ENTITY_DIE] = (VFXFunc)CircleWindow_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

// 0x080BD3BC
Entity* CreateCircleWindow(Coords32* c, u8 kind, u8 r2) {
  CircleWindow* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CIRCLE_WINDOW);
    p->pos = *c;
    p->work[0] = kind, p->work[1] = r2;
    p->u.circle.winin1 = 0x31, p->u.circle.winout = 0x0E;
  }
  return (void*)p;
}

static void CircleWindow_Draw(RenderData*, Viewport*);

static void CircleWindow_Init(CircleWindow* p) {
  SetTaskCallback(&p->task.node, CircleWindow_Draw);
  p->task.ptr = p;
  p->flags &= ~USE_COMMON_OAM_RENDERER;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  p->u.circle.erase = FALSE;
  VELOCITY(p)->y = PIXEL(0);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  CircleWindow_Update(p);
}

static void CircleWindow_UpdateDebug(CircleWindow*);
static void CircleWindow_UpdateNormal(CircleWindow*);

static void CircleWindow_Update(CircleWindow* p) {
  static const CircleWindowFunc sCircleWindowUpdates[4] = {
      [CIRCLE_DEBUG] = CircleWindow_UpdateDebug,
      [CIRCLE_NORMAL] = CircleWindow_UpdateNormal,
      [CIRCLE_UNUSED_2] = CircleWindow_UpdateNormal,
      [CIRCLE_TR_DMA] = CircleWindow_UpdateNormal,
  };
  (sCircleWindowUpdates[p->work[0]])(p);
}

// 半径を A/B で, d.y を R/L で変えられ (R と L 同時で 0), 色は白と薄い緑で点滅する
static void CircleWindow_UpdateDebug(CircleWindow* p) {
  if (p->mode[2] == 0) {
    gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
    gWindowRegBuffer.winin[1] = 0x31;
    gWindowRegBuffer.winin[2] |= 0x0E;
    p->u.circle.radius = PIXEL(32);
    p->u.circle.color[0] = 0, p->u.circle.color[1] = 0, p->u.circle.color[2] = 0;
    p->mode[2]++;
  }
  if (gInput[0].held & A_BUTTON) {
    p->u.circle.radius += PIXEL(1);
  } else if (gInput[0].held & B_BUTTON) {
    p->u.circle.radius -= PIXEL(1);
  }
  if ((gInput[0].held & (R_BUTTON | L_BUTTON)) == (R_BUTTON | L_BUTTON)) {
    VELOCITY(p)->y = 0;
  } else if (gInput[0].held & R_BUTTON) {
    VELOCITY(p)->y += 16;
  } else if (gInput[0].held & L_BUTTON) {
    VELOCITY(p)->y -= 16;
  }
  p->work[3]++;
  if (p->work[3] & 1) {
    p->u.circle.color[0] = 31, p->u.circle.color[1] = 31, p->u.circle.color[2] = 31;
  } else {
    p->u.circle.color[0] = 24, p->u.circle.color[1] = 31, p->u.circle.color[2] = 24;
  }
}

// 最初に WIN1 を有効にして winin1 と winout を設定し, erase が立ったら消える
static void CircleWindow_UpdateNormal(CircleWindow* p) {
  if (p->mode[2] == 0) {
    gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
    gWindowRegBuffer.winin[1] = p->u.circle.winin1;
    gWindowRegBuffer.winin[2] |= p->u.circle.winout;
    p->mode[2]++;
  }
  if (p->u.circle.erase) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 背景色を黒に戻し WIN1 を切って消える
static void CircleWindow_Die(CircleWindow* p) {
  gPaletteManager.buf[0] = RGB_BLACK;
  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 円の半径から走査線ごとの半幅を Sqrt と線形補間で作り, 左右端を WIN1H 用に HBlank DMA で流す
// 602 対 602 命令で形は一致, 残差はリロードのレジスタ (原典は r4 も回して r4, r5, r7, r0.. の順に使うが, こちらは r4 を飛ばす) と, それに伴う数か所のずれ
// 試済: 色の式の順 (BGR), ループの終わりに j を使い回す, 補間の有無を bool8 に入れる, 宣言順でスタックの並びを合わせる, 半幅を変数にしない, 左右端の処理の書き分け (その場に展開, static inline, 左右を先に計算するマクロ, 左を収めてから右のマクロ)
NON_MATCH static void CircleWindow_Draw(RenderData* t, Viewport* vp) {
#ifdef NONMATCHING_C
  CircleWindow* p = t->ptr;
  s32 r = p->u.circle.radius >> 8;
  u16 cx = (p->pos.x - (vp->topLeft).x) >> 8;
  s16 y;
  u8 step;
  bool8 interp;
  s32 start, n;
  u16* widths;
  y = (p->pos.y - (vp->topLeft).y) >> 8;
  gPaletteManager.buf[0] = (p->u.circle.color[2] << 10) | (p->u.circle.color[1] << 5) | p->u.circle.color[0];
  if (y < 0) {
    start = -y;
  } else if (y >= DISPLAY_HEIGHT) {
    start = y - DISPLAY_HEIGHT;
  } else {
    start = 0;
  }
  if (r <= 0 || r <= start) {
    gWindowRegBuffer.winH.half[1] = 0;
    gWindowRegBuffer.winV.half[1] = 0;
    return;
  }
  n = r - start;
  if (n > DISPLAY_HEIGHT) n = DISPLAY_HEIGHT;
  if ((r >> 5) > 4) {
    step = 4;
  } else {
    step = r >> 5;
  }
  widths = Malloc((n + 1) * 2);
  if (widths != NULL) {
    u32 i, j;
    u16* buf;
    FillMemory(0, widths, (n + 1) * 2);
    if (start != 0) {
      widths[0] = Sqrt(r * r - start * start);
    } else {
      widths[0] = r;
    }
    j = 0;
    i = 0;
    interp = n > (1 << step);
    if (interp) {
      while (i <= n) {
        u32 acc;
        s32 delta;
        j = i + (1 << step);
        widths[j] = Sqrt(r * r - (start + j) * (start + j));
        delta = ((widths[i] - widths[j]) << 16) >> step;
        acc = widths[i] << 16;
        for (i++; i < j; i++) {
          acc -= delta;
          widths[i] = acc >> 16;
        }
      }
    }
    if (interp) {
      i = n - (1 << step);
    } else {
      i = 0;
    }
    for (; i <= n; i++) {
      widths[i] = Sqrt(r * r - (i + start) * (i + start));
    }
    i = 0;
    if (j > (2 << step)) i = j - (2 << step);
    if (interp) {
      j = n - (1 << step);
    } else {
      j = 0;
    }
    if (i != j) {
      u16 a = widths[i];
      u32 delta = ((a - widths[j]) << 16) / (j - i);
      u32 acc = a << 16;
      for (i++; i < j; i++) {
        acc -= delta;
        widths[i] = acc >> 16;
      }
    }
    buf = Malloc(DISPLAY_HEIGHT * 2);
    if (buf != NULL) {
      s32 slope;
      FillMemory(0, buf, DISPLAY_HEIGHT * 2);
      if ((u16)y < DISPLAY_HEIGHT) {
        CIRCLE_WINDOW_LINE(buf[y], cx - widths[1], widths[1] + cx);
      }
      if (y >= 0 && y < r + DISPLAY_HEIGHT) {
        i = y - DISPLAY_HEIGHT;
        if (y < DISPLAY_HEIGHT) i = 1;
        j = r;
        if (y - r < 0) j = y + 1;
        slope = VELOCITY(p)->y;
        if (slope != 0) {
          for (; i < j; i++) {
            CIRCLE_WINDOW_LINE(buf[y - i], cx - widths[i - start] + Q8_MUL_FLOOR(start + i, slope), widths[i - start] + cx + Q8_MUL_FLOOR(start + i, slope));
          }
        } else {
          for (; i < j; i++) {
            CIRCLE_WINDOW_LINE(buf[y - i], cx - widths[i - start], widths[i - start] + cx);
          }
        }
      }
      if (y >= -r && y < DISPLAY_HEIGHT) {
        i = -y;
        if (y >= 0) i = 1;
        if (y + r >= DISPLAY_HEIGHT) {
          j = DISPLAY_HEIGHT - y;
        } else {
          j = r;
        }
        slope = VELOCITY(p)->y;
        if (slope != 0) {
          for (; i < j; i++) {
            CIRCLE_WINDOW_LINE(buf[y + i], cx - widths[i - start] - Q8_MUL_FLOOR(start + i, slope), widths[i - start] + cx - Q8_MUL_FLOOR(start + i, slope));
          }
        } else {
          for (; i < j; i++) {
            CIRCLE_WINDOW_LINE(buf[y + i], cx - widths[i - start], widths[i - start] + cx);
          }
        }
      }
      if (p->work[0] == CIRCLE_TR_DMA) {
        gIntrManager.rasterTransfers[0].nextSrc = buf;
        gIntrManager.rasterTransfers[0].nextDst = (void*)REG_ADDR_WIN1H;
        gIntrManager.rasterTransfers[0].nextCnt = ((DMA_ENABLE | DMA_START_HBLANK | DMA_REPEAT | DMA_DEST_RELOAD | DMA_16BIT) << 16) | 1;
      } else {
        gIntrManager.nextRasterDma.src = (u32)buf;
        gIntrManager.nextRasterDma.dst = REG_ADDR_WIN1H;
        gIntrManager.nextRasterDma.cnt = ((DMA_ENABLE | DMA_START_HBLANK | DMA_REPEAT | DMA_DEST_RELOAD | DMA_16BIT) << 16) | 1;
      }
    }
    gWindowRegBuffer.winV.half[1] = DISPLAY_HEIGHT;
  }
#else
  INCFUNC("asm/func/CircleWindow_Draw.inc");
#endif
}
