#ifndef __INCLUDE_WIDGET_EXSKILL_ICONS_H__
#define __INCLUDE_WIDGET_EXSKILL_ICONS_H__

#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "widget.h"

struct GameState;

typedef struct ExSkillIcons {
  ENTITY_HDR;      // 0x00
  ENTITY_SPRITE;   // 0x28
  u8 unk_000[4];   // 0x74
  u8 unk_004[12];  // 0x78
} ExSkillIcons;
static_assert(sizeof(ExSkillIcons) == sizeof(Widget));

Entity* CreateExSkillIcon(struct GameState* g, u8 kind);

#endif  // __INCLUDE_WIDGET_EXSKILL_ICONS_H__
