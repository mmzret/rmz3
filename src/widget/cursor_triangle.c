#include "widget/cursor_triangle.h"

#include "game.h"
#include "global.h"
#include "widget.h"
#include "widget_id.h"

// 三角形のカーソル (▲, ▼, ▶)
// ▲, ▼ は　(セルヴォに話しかけて行う)ディスク解析のメニューでスクロールできることを示すために使用されている
// ▶ は　サイバーエルフのリストのカーソルとして使用されている

static void TriangleCursor_Init(Widget*);
static void TriangleCursor_Update(Widget*);
static void TriangleCursor_Die(Widget*);

const WidgetRoutine gTriangleCursorRoutine = {
    [ENTITY_INIT] = (void*)TriangleCursor_Init,
    [ENTITY_UPDATE] = (void*)TriangleCursor_Update,
    [ENTITY_DIE] = (void*)TriangleCursor_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080E7564
Entity* CreateTriangleCursor(GameState* g, u8 kind) {
  Widget* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_TRIANGLE_CURSOR);
    p->owner = (void*)g;
    p->work[0] = kind, p->work[1] = 0;
  }
  return (Entity*)p;
}

static void TriangleCursor_InitElfUp(Widget*);
static void TriangleCursor_InitElfDown(Widget*);
static void TriangleCursor_InitElfList(Widget*);
static void TriangleCursor_InitDiskUp(Widget*);
static void TriangleCursor_InitDiskDown(Widget*);
static void TriangleCursor_InitElfConfirm(Widget*);

static void TriangleCursor_Init(Widget* p) {
  static const WidgetFunc sTriangleCursorInitializers[6] = {
      [TRIANGLE_CURSOR_ELF_UP] = TriangleCursor_InitElfUp,
      [TRIANGLE_CURSOR_ELF_DOWN] = TriangleCursor_InitElfDown,
      [TRIANGLE_CURSOR_ELF_LIST] = TriangleCursor_InitElfList,
      [TRIANGLE_CURSOR_DISK_UP] = TriangleCursor_InitDiskUp,
      [TRIANGLE_CURSOR_DISK_DOWN] = TriangleCursor_InitDiskDown,
      [TRIANGLE_CURSOR_ELF_CONFIRM] = TriangleCursor_InitElfConfirm,
  };
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  (sTriangleCursorInitializers[p->work[0]])(p);
  TriangleCursor_Update(p);
}

static void TriangleCursor_UpdateElfUp(Widget*);
static void TriangleCursor_UpdateElfDown(Widget*);
static void TriangleCursor_UpdateElfList(Widget*);
static void TriangleCursor_UpdateDiskUp(Widget*);
static void TriangleCursor_UpdateDiskDown(Widget*);
static void TriangleCursor_UpdateElfConfirm(Widget*);

static const WidgetFunc sTriangleCursorUpdates[6] = {
    [TRIANGLE_CURSOR_ELF_UP] = TriangleCursor_UpdateElfUp,
    [TRIANGLE_CURSOR_ELF_DOWN] = TriangleCursor_UpdateElfDown,
    [TRIANGLE_CURSOR_ELF_LIST] = TriangleCursor_UpdateElfList,
    [TRIANGLE_CURSOR_DISK_UP] = TriangleCursor_UpdateDiskUp,
    [TRIANGLE_CURSOR_DISK_DOWN] = TriangleCursor_UpdateDiskDown,
    [TRIANGLE_CURSOR_ELF_CONFIRM] = TriangleCursor_UpdateElfConfirm,
};

static void TriangleCursor_Update(Widget* p) {
  GameState* g = (GameState*)p->owner;
  if (p->work[0] <= TRIANGLE_CURSOR_ELF_LIST || p->work[0] == TRIANGLE_CURSOR_ELF_CONFIRM) {
    if (ELF_MENU->flags.closing || g->mode[3] == 0) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
  } else if (DEX_STATE(g)->exiting) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  sTriangleCursorUpdates[p->work[0]](p);
  UpdateSpriteAnimation(p);
}

static void TriangleCursor_Die(Widget* p) { SET_WIDGET_ROUTINE(p, ENTITY_EXIT); }

static void TriangleCursor_InitElfUp(Widget* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 10));  // ▲
  p->pos.x = PIXEL(356);
  p->pos.y = PIXEL(6);
}

static void TriangleCursor_InitElfDown(Widget* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 12));  // ▼
  p->pos.x = PIXEL(356);
  p->pos.y = PIXEL(122);
}

static void TriangleCursor_InitElfList(Widget* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 14));  // ▶
}

static void TriangleCursor_InitDiskUp(Widget* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 10));  // ▲
  p->pos.x = PIXEL(114);
  p->pos.y = PIXEL(14);
}

static void TriangleCursor_InitDiskDown(Widget* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 12));  // ▼
  p->pos.x = PIXEL(114);
  p->pos.y = PIXEL(128);
}

static void TriangleCursor_InitElfConfirm(Widget* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 14));  // ▶
}

static void TriangleCursor_UpdateElfUp(Widget* p) {
  GameState* g = (GameState*)p->owner;
  if ((g->mode[3] == 3) && (&((g->scene).menu).elf)->flags.moreAbove) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
}

static void TriangleCursor_UpdateElfDown(Widget* p) {
  GameState* g = (GameState*)p->owner;
  if ((g->mode[3] == 3) && (&((g->scene).menu).elf)->flags.moreBelow) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
}

static void TriangleCursor_UpdateElfList(Widget* p) {
  GameState* g = (GameState*)p->owner;
  if (g->mode[3] == 2) {
    p->flags |= DISPLAY;
    p->pos.x = PIXEL(10), p->pos.y = PIXEL(9);
    p->pos.x = ((&((g->scene).menu).elf)->tab * PIXEL(16)) + PIXEL(10);
  } else if (g->mode[3] == 3) {
    p->flags |= DISPLAY;
    p->pos.x = PIXEL(8), p->pos.y = PIXEL(23);
    p->pos.y = ((&((g->scene).menu).elf)->cursor * PIXEL(16)) + PIXEL(23);
  } else {
    p->flags &= ~DISPLAY;
  }
  p->pos.x += PIXEL(256);
}

static void TriangleCursor_UpdateDiskUp(Widget* p) {
  GameState* g = (GameState*)p->owner;
  if ((g->mode[2] == 0) && DEX_STATE(g)->topRow != 0) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
}

static void TriangleCursor_UpdateDiskDown(Widget* p) {
  GameState* g = (GameState*)p->owner;
  if ((g->mode[2] == 0) && DEX_STATE(g)->topRow != 30) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
}

static void TriangleCursor_UpdateElfConfirm(Widget* p) {
  GameState* g = (GameState*)p->owner;
  if ((&(g->scene).menu)->step != 2) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if ((&(g->scene).menu.elf)->confirmChoice != 0) {
    p->pos.x = PIXEL(185);
  } else {
    p->pos.x = PIXEL(145);
  }
  p->pos.y = PIXEL(112);
  p->pos.x += PIXEL(256);
}
