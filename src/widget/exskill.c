#include "game.h"
#include "global.h"
#include "player.h"
#include "widget.h"
#include "widget_id.h"

#define KIND (p->work[0])

static const MotionID sExIconMotions[12];

static void ExIcon_Init(Widget*);
static void ExIcon_Update(Widget*);
static void ExIcon_Die(Widget*);

const WidgetRoutine gExIconRoutine = {
    [ENTITY_INIT] = (void*)ExIcon_Init,
    [ENTITY_UPDATE] = (void*)ExIcon_Update,
    [ENTITY_DIE] = (void*)ExIcon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateExSkillIcon(GameState* g, u8 kind) {
  Widget* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_EXSKILL_ICON);
    p->owner = (void*)g;
    p->work[0] = kind, p->work[1] = 0;
  }
  return (Entity*)p;
}

static void ExIcon_Init(Widget* p) {
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  p->pos.x = PIXEL((KIND % 4) * 24 + 16) + PIXEL(256);
  p->pos.y = PIXEL((KIND / 4) * 24 + 28);
  ExIcon_Update(p);
}

static void ExIcon_Update(Widget* p) {
  u8 n;
  GameState* g = (GameState*)p->owner;
  Player* z = g->z2;

  if ((&((g->scene).menu).exskill)->inactive) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if ((ZERO_B4(z)->status.exSkill & (1 << KIND)) >> KIND) {
    p->palID = 0;
    EnableSpriteAnimation_Normal(p);
    SetSpriteAnimation(p, sExIconMotions[KIND]);
  } else {
    p->palID = 1;
    EnableSpriteAnimation_Normal(p);
    SetSpriteAnimation(p, sExIconMotions[KIND]);
  }
  UpdateSpriteAnimation(p);
}

static void ExIcon_Die(Widget* p) {
  SET_WIDGET_ROUTINE(p, ENTITY_EXIT);
  return;
}

static const MotionID sExIconMotions[12] = {
    MOTION(OM069_EXSKILL_ICON, 5),
    MOTION(OM069_EXSKILL_ICON, 4),
    MOTION(OM069_EXSKILL_ICON, 6),
    MOTION(OM069_EXSKILL_ICON, 7),
    MOTION(OM069_EXSKILL_ICON, 3),
    MOTION(OM069_EXSKILL_ICON, 0),
    MOTION(OM069_EXSKILL_ICON, 1),
    MOTION(OM069_EXSKILL_ICON, 2),
    MOTION(OM069_EXSKILL_ICON, 8),
    MOTION(OM069_EXSKILL_ICON, 9),
    MOTION(OM069_EXSKILL_ICON, 11),
    MOTION(OM069_EXSKILL_ICON, 10),
};

#undef KIND
