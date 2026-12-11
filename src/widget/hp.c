#include "bg.h"
#include "game.h"
#include "global.h"
#include "player.h"
#include "widget.h"
#include "widget_id.h"

/*
  メニュー画面のHPゲージを構成するメモリ1つ
*/

static void MenuHP_Init(Widget*);
static void MenuHP_Update(Widget*);
static void MenuHP_Die(Widget*);

const WidgetRoutine gMenuHPRoutine = {
    [ENTITY_INIT] = (void*)MenuHP_Init,
    [ENTITY_UPDATE] = (void*)MenuHP_Update,
    [ENTITY_DIE] = (void*)MenuHP_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// cell はゲージの何マス目か (1 マスが HP 4 つぶん)
Widget* CreateMenuHPGauge(GameState* g, u8 cell, u8 unused) {
  Widget* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_HP_GAUGE);
    p->owner = (Entity*)g;
    p->work[0] = cell, p->work[1] = unused;
  }
  return p;
}

static void MenuHP_Init(Widget* p) {
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  p->spr.oam.priority = 3;
  MenuHP_Update(p);
}

// マスの絵を HP に合わせて変える, 最大 HP が 2 倍で HP が元の最大を超えているときは, 超えたぶんを別の色のコマで出す
static void MenuHP_Update(Widget* p) {
  GameState* g = (GameState*)p->owner;
  Player* z = g->z2;
  s8 n;

  p->pos.x = p->work[0] * PIXEL(8) + PIXEL(46);
  p->pos.y = PIXEL(35);
  if (Player_IsMaxHPDoubled(z) && (z->body).hp > Player_GetBaseMaxHP(z)) {
    n = (z->body).hp - Player_GetBaseMaxHP(z) - p->work[0] * 4;
    if (n > 4) n = 4;
    if (n < 0) n = 0;
    n += 4;
  } else {
    n = (z->body).hp - p->work[0] * 4;
    if (n > 4) n = 4;
    if (n < 0) n = 0;
  }
  SetSpriteAnimation(p, MOTION(OM014_CHIPICON, 12) + n);
  UpdateSpriteAnimation(p);

  if (MENU->exiting) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (SHADOW_BGHOFS(1) > 256) p->pos.x += PIXEL(512);
}

static void MenuHP_Die(Widget* p) {
  SET_WIDGET_ROUTINE(p, ENTITY_EXIT);
  return;
}
