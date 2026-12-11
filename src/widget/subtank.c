#include "bg.h"
#include "game.h"
#include "global.h"
#include "player.h"
#include "widget.h"
#include "widget_id.h"

static const u8 sSubtankCoords[4];

// サブタンクのアイコンの状態 (mode[1])
enum SubtankIconMode {
  SUBTANK_ICON_CLOSED,   // 並び順の位置に詰めて置く
  SUBTANK_ICON_OPENING,  // サブタンクの欄を選んだので右へ広げていく
  SUBTANK_ICON_OPEN,     // 広げ終えた
  SUBTANK_ICON_CLOSING,  // 欄を離れたので詰めていく
};

static void SubtankIcon_Init(Widget*);
static void SubtankIcon_Update(Widget*);
static void SubtankIcon_Die(Widget*);

const WidgetRoutine gSubtankIconRoutine = {
    [ENTITY_INIT] = (void*)SubtankIcon_Init,
    [ENTITY_UPDATE] = (void*)SubtankIcon_Update,
    [ENTITY_DIE] = (void*)SubtankIcon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// slot は subtankHP の添字, order は持っているサブタンクの中で何番目か
Widget* CreateSubtankIcon(GameState* g, u8 slot, u8 order) {
  Widget* p = AllocEntityFirst(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_SUBTANK_ICON);
    p->owner = (Entity*)g;
    p->work[0] = slot, p->work[1] = order;
  }
  return p;
}

static void SubtankIcon_Init(Widget* p) {
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  p->spr.oam.priority = 1;
  p->pos.y = PIXEL(104);
  SubtankIcon_Update(p);
}

// 中身の残りに合わせて絵を変え, サブタンクの欄を選んでいる間は並び順に応じて右へ広げる
static void SubtankIcon_Update(Widget* p) {
  GameState* g = (GameState*)p->owner;
  Player* z = g->z2;
  MotionID m;
  // 0 と 1 はアイテムのサブタンク, 2 と 3 はエルフが変わったサブタンクで, 絵が違う
  if (p->work[0] < 2) {
    m = MOTION(OM129_SUBTANK, 14);
  } else {
    m = MOTION(OM129_SUBTANK, 0);
  }
  if (ZERO_B4(z)->status.subtankHP[p->work[0]] != 0) {
    if (ZERO_B4(z)->status.subtankHP[p->work[0]] == 32) {
      m += 11;
    } else if (ZERO_B4(z)->status.subtankHP[p->work[0]] == 31) {
      m += 10;
    } else {
      m += (ZERO_B4(z)->status.subtankHP[p->work[0]] - 1) / 3 + 1;
    }
  }
  SetSpriteAnimation(p, m);
  UpdateSpriteAnimation(p);

  switch (p->mode[1]) {
    case SUBTANK_ICON_CLOSED:
      p->pos.x = PIXEL(sSubtankCoords[p->work[1]]);
      if (g->mode[3] != 3 || MENU->step != 1) {
        break;
      }
      p->mode[1]++;
      p->work[2] = 0;
      FALLTHROUGH;

    case SUBTANK_ICON_OPENING:
      p->work[2]++;
      p->pos.x = PIXEL(sSubtankCoords[p->work[1]]);
      p->pos.x += p->work[2] * PIXEL(p->work[1]);
      if (p->work[2] < 8) {
        break;
      }
      p->mode[1]++;
      FALLTHROUGH;

    case SUBTANK_ICON_OPEN:
      if (MENU->step == 4) {
        p->mode[1]++;
      }
      break;

    case SUBTANK_ICON_CLOSING:
      p->work[2]--;
      p->pos.x = PIXEL(sSubtankCoords[p->work[1]]);
      p->pos.x += p->work[2] * PIXEL(p->work[1]);
      if (p->work[2] == 0) {
        p->mode[1] = SUBTANK_ICON_CLOSED;
      }
      break;
  }

  if (MENU->exiting) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (SHADOW_BGHOFS(1) > 256) p->pos.x += PIXEL(512);
}

static void SubtankIcon_Die(Widget* p) {
  SET_WIDGET_ROUTINE(p, ENTITY_EXIT);
  return;
}

// order 番目のサブタンクを詰めて置くときの X (ピクセル)
static const u8 sSubtankCoords[4] = {0x44, 0x4C, 0x54, 0x5C};
