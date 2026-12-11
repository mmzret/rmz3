#include "bg.h"
#include "game.h"
#include "global.h"
#include "widget.h"
#include "widget_id.h"

/*
  ステータスページの、"メイン", "サブ", "サブタンク", "ヘッド" などの項目名
*/

static const MotionID sStatusPageLabelMotions[7][2];
static const u8 sStatusPageLabelX[7];
static const u8 sStatusPageLabelY[7];

static void StatusPageLabel_Init(Widget*);
static void StatusPageLabel_Update(Widget*);
static void StatusPageLabel_Die(Widget*);

const WidgetRoutine gStatusPageLabelRoutine = {
    [ENTITY_INIT] = (void*)StatusPageLabel_Init,
    [ENTITY_UPDATE] = (void*)StatusPageLabel_Update,
    [ENTITY_DIE] = (void*)StatusPageLabel_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Widget* CreateStatusPageLabel(GameState* g, u8 item, u8 unused) {
  Widget* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_STATUS_PAGE_LABEL);
    p->owner = (Entity*)g;
    p->work[0] = item, p->work[1] = unused;
  }
  return p;
}

static void StatusPageLabel_Init(Widget* p) {
  GameState* g = (GameState*)p->owner;
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  p->work[2] = MENU->statusPageItem;
  if (p->work[0] == MENU->statusPageItem) {
    SetSpriteAnimation(p, sStatusPageLabelMotions[p->work[0]][1]);
  } else {
    SetSpriteAnimation(p, sStatusPageLabelMotions[p->work[0]][0]);
  }
  p->pos.x = PIXEL(sStatusPageLabelX[p->work[0]]);
  p->pos.y = PIXEL(sStatusPageLabelY[p->work[0]]);
  (*UNK_COORD(p)) = p->pos;
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  StatusPageLabel_Update(p);
}

// カーソルが動いたら (work[2] に覚えた項目と違ったら), カーソルのある項目だけ選択中の色にする
static void StatusPageLabel_Update(Widget* p) {
  GameState* g = (GameState*)p->owner;
  if (MENU->exiting) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  p->pos = (*UNK_COORD(p));
  if (p->work[2] != MENU->statusPageItem) {
    if (p->work[0] == MENU->statusPageItem) {
      SetSpriteAnimation(p, sStatusPageLabelMotions[p->work[0]][1]);
    } else {
      SetSpriteAnimation(p, sStatusPageLabelMotions[p->work[0]][0]);
    }
    p->work[2] = MENU->statusPageItem;
  }
  UpdateSpriteAnimation(p);
  (*UNK_COORD(p)) = p->pos;
  if (SHADOW_BGHOFS(1) > 256) p->pos.x += PIXEL(512);
}

static void StatusPageLabel_Die(Widget* p) { SET_WIDGET_ROUTINE(p, ENTITY_EXIT); }

// 項目ごとのモーション, [0] がふだん, [1] がカーソルのあるとき
static const MotionID sStatusPageLabelMotions[7][2] = {
    [STAT_PAGE_MAIN_WEAPON] = {MOTION(OM015_MENUITEM, 0),  MOTION(OM015_MENUITEM, 1) },
    [STAT_PAGE_SUB_WEAPON] = {MOTION(OM015_MENUITEM, 2),  MOTION(OM015_MENUITEM, 3) },
    [STAT_PAGE_SUBTANK] = {MOTION(OM015_MENUITEM, 10), MOTION(OM015_MENUITEM, 11)},
    [STAT_PAGE_HEAD] = {MOTION(OM015_MENUITEM, 4),  MOTION(OM015_MENUITEM, 5) },
    [STAT_PAGE_BODY] = {MOTION(OM015_MENUITEM, 6),  MOTION(OM015_MENUITEM, 7) },
    [STAT_PAGE_FOOT] = {MOTION(OM015_MENUITEM, 8),  MOTION(OM015_MENUITEM, 9) },
    [STAT_PAGE_ESCAPE] = {MOTION(OM015_MENUITEM, 12), MOTION(OM015_MENUITEM, 13)},
};

// 項目名を置く位置 (ピクセル)
static const u8 sStatusPageLabelX[7] = {
    [STAT_PAGE_MAIN_WEAPON] = 24,
    [STAT_PAGE_SUB_WEAPON] = 24,
    [STAT_PAGE_SUBTANK] = 24,
    [STAT_PAGE_HEAD] = 176,
    [STAT_PAGE_BODY] = 176,
    [STAT_PAGE_FOOT] = 176,
    [STAT_PAGE_ESCAPE] = 92,
};

static const u8 sStatusPageLabelY[7] = {
    [STAT_PAGE_MAIN_WEAPON] = 56,
    [STAT_PAGE_SUB_WEAPON] = 80,
    [STAT_PAGE_SUBTANK] = 104,
    [STAT_PAGE_HEAD] = 56,
    [STAT_PAGE_BODY] = 80,
    [STAT_PAGE_FOOT] = 104,
    [STAT_PAGE_ESCAPE] = 120,
};
