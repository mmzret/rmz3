#include "widget/disk_modal_border.h"

#include "game.h"
#include "global.h"
#include "widget.h"
#include "widget_id.h"

// セルヴォの研究所でシークレットディスクの中身を表すモーダルの四隅の枠

static void DiskModalBorder_Init(Widget*);
static void DiskModalBorder_Update(Widget*);
static void DiskModalBorder_Die(Widget*);

const WidgetRoutine gDiskModalBorderRoutine = {
    [ENTITY_INIT] = (void*)DiskModalBorder_Init,
    [ENTITY_UPDATE] = (void*)DiskModalBorder_Update,
    [ENTITY_DIE] = (void*)DiskModalBorder_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Widget* CreateDiskModalBorder(GameState* g, u8 corner) {
  Widget* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_DISK_MODAL_BORDER);
    p->owner = (Entity*)g;
    p->work[0] = corner, p->work[1] = 0;
  }
  return p;
}

static void DiskModalBorder_Init(Widget* p) {
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM014_CHIPICON, 4));
  SET_FACING_2(p, p->work[0] & 1);
  SET_YFLIP_2(p, p->work[0] >> 1);
  DiskModalBorder_Update(p);
}

static void DiskModalBorder_Update(Widget* p) {
  GameState* g = (GameState*)p->owner;
  DiskDexState* m = DEX_STATE(g);

  if (m->exiting != 0) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
  } else if (m->modalHalfWidth != 0) {
    p->flags |= DISPLAY;
    UpdateSpriteAnimation(p);
    switch (p->work[0]) {
      case DISK_MODAL_BORDER_TOP_LEFT: {
        p->pos.x = PIXEL(64 - m->modalHalfWidth);
        p->pos.y = PIXEL(80 - m->modalHalfHeight);
        break;
      }
      case DISK_MODAL_BORDER_TOP_RIGHT: {
        p->pos.x = PIXEL(64 + m->modalHalfWidth);
        p->pos.y = PIXEL(80 - m->modalHalfHeight);
        break;
      }
      case DISK_MODAL_BORDER_BOTTOM_LEFT: {
        p->pos.x = PIXEL(64 - m->modalHalfWidth);
        p->pos.y = PIXEL(80 + m->modalHalfHeight);
        break;
      }
      case DISK_MODAL_BORDER_BOTTOM_RIGHT: {
        p->pos.x = PIXEL(64 + m->modalHalfWidth);
        p->pos.y = PIXEL(80 + m->modalHalfHeight);
        break;
      }
    }
  } else {
    p->flags &= ~DISPLAY;
  }
}

static void DiskModalBorder_Die(Widget* p) { SET_WIDGET_ROUTINE(p, ENTITY_EXIT); }
