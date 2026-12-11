#ifndef __INCLUDE_WIDGET_H__
#define __INCLUDE_WIDGET_H__

#include "entity.h"
#include "entity_macros.h"
#include "types.h"

// Entity.kind = 9(ENTITY_WIDGET), ウィジェット(メニュー画面のUIパーツ)
struct Widget {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  u8 buffer[16];  // 0x74
};  // 132 bytes
static_assert(sizeof(struct Widget) == 132);

extern EntityHeader* gWidgetHeaderPtr;
extern Widget gWidgets[64];

void InitWidgetHeader(EntityHeader* h, Widget* p, s16 len);

typedef void (*WidgetFunc)(Widget*);
typedef WidgetFunc WidgetRoutine[5];
extern const WidgetRoutine* const gWidgetFnTable[14];

// --------------------------------------------

#define INIT_WIDGET_ROUTINE(entity, entityID) INIT_RENDER_ENTITY(16, gWidgetFnTable, entity, entityID)
#define SET_WIDGET_ROUTINE(entity, modeID) SET_ENTITY_ROUTINE(gWidgetFnTable, entity, modeID)

// --------------------------------------------

struct GameState;

void DeleteWidget(Entity* w);
Widget* CreateElfIcon(struct GameState* g);
Widget* CreateElfMenuItem(struct GameState* g, u8 row, u8 unused);

#endif  // __INCLUDE_WIDGET_H__
