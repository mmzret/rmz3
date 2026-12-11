#include "widget/cursor_square.h"

#include "bg.h"
#include "game.h"
#include "global.h"
#include "motion.h"
#include "widget.h"
#include "widget_id.h"

// エレメントチップ や ExSkill を選択する際の以下の形をしたカーソル
// ┌    ┐
//
// └    ┘

static void SquareCursor_Init(SquareCursorWidget*);
static void SquareCursor_Update(SquareCursorWidget*);
static void SquareCursor_Die(SquareCursorWidget*);

const WidgetRoutine gSquareCursorRoutine = {
    [ENTITY_INIT] = (void*)SquareCursor_Init,
    [ENTITY_UPDATE] = (void*)SquareCursor_Update,
    [ENTITY_DIE] = (void*)SquareCursor_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

/**
 * @param big EXスキル選択　のような大きい四角なら TRUE, エレメントチップ選択のような小さい四角なら FALSE
 * @note 0x080E6420
 */
Entity* CreateSquareCursor(GameState* g, bool8 big, u8 r2) {
  SquareCursorWidget* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_SQUARE_CURSOR);
    p->owner = (void*)g;
    p->work[0] = big, p->work[1] = r2;
  }
  return (Entity*)p;
}

static void SquareCursor_Init(SquareCursorWidget* p) {
  static const MotionID sSquareCursorMotions[2] = {
      MOTION(OM014_CHIPICON, 11),
      MOTION(OM014_CHIPICON, 24),
  };  // 0x08372044

  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, sSquareCursorMotions[p->work[0]]);
  SET_FACING_2(p, FALSE);
  (p->spr).oam.priority = 0;
  p->dead = FALSE;
  SquareCursor_Update(p);
}

static void SquareCursor_Update(SquareCursorWidget* p) {
  UpdateSpriteAnimation(p);
  if (p->dead) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->pos.x = p->px * PIXEL(1);
  p->pos.y = p->py * PIXEL(1);
  if (p->work[0] == 0) {
    if (SHADOW_BGHOFS(1) > 256) p->pos.x += PIXEL(512);
  }
}

static void SquareCursor_Die(SquareCursorWidget* p) { SET_WIDGET_ROUTINE(p, ENTITY_EXIT); }
