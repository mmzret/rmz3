#include "widget.h"

#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "widget_id.h"

EntityHeader* gWidgetHeaderPtr;  // 0x02030300

extern const WidgetRoutine gWeaponIconRoutine;
extern const WidgetRoutine gStatusPageLabelRoutine;
extern const WidgetRoutine gSquareCursorRoutine;
extern const WidgetRoutine gSubtankIconRoutine;
extern const WidgetRoutine gMenuHPRoutine;
extern const WidgetRoutine gArmorIconsRoutine;
extern const WidgetRoutine gExIconRoutine;
extern const WidgetRoutine gElfMenuItemRoutine;
extern const WidgetRoutine gTriangleCursorRoutine;
extern const WidgetRoutine gElfListIconRoutine;
extern const WidgetRoutine gDiskIconRoutine;
extern const WidgetRoutine gElfIconRoutine;
extern const WidgetRoutine gDiskModalBorderRoutine;
extern const WidgetRoutine gDiskContentRoutine;

const WidgetRoutine* const gWidgetFnTable[14] = {
    [WIDGET_WEAPON_ICON] = &gWeaponIconRoutine,
    [WIDGET_STATUS_PAGE_LABEL] = &gStatusPageLabelRoutine,
    [WIDGET_SQUARE_CURSOR] = &gSquareCursorRoutine,
    [WIDGET_SUBTANK_ICON] = &gSubtankIconRoutine,
    [WIDGET_HP_GAUGE] = &gMenuHPRoutine,
    [WIDGET_ARMOR_ICONS] = &gArmorIconsRoutine,
    [WIDGET_EXSKILL_ICON] = &gExIconRoutine,
    [WIDGET_ELF_MENU_ITEM] = &gElfMenuItemRoutine,
    [WIDGET_TRIANGLE_CURSOR] = &gTriangleCursorRoutine,
    [WIDGET_ELF_LIST_ICON] = &gElfListIconRoutine,
    [WIDGET_DISK_ICON] = &gDiskIconRoutine,
    [WIDGET_ELF_ICON] = &gElfIconRoutine,
    [WIDGET_DISK_MODAL_BORDER] = &gDiskModalBorderRoutine,
    [WIDGET_DISK_CONTENT] = &gDiskContentRoutine,
};

void InitWidgetHeader(EntityHeader* h, Widget* w, s16 len) {
  s16 i;

  InitEntityHeader(h, ENTITY_WIDGET, (Entity*)w, sizeof(Widget), len);
  for (i = 0; i < len; i++) {
    w[i].uniqueID = gEntityIDGenerator + i;
  }
  gEntityIDGenerator += len;
  gWidgetHeaderPtr = h;
}

void DeleteWidget(Entity* w) {
  w->flags &= ~DISPLAY;
  SET_WIDGET_ROUTINE(w, ENTITY_EXIT);
}
