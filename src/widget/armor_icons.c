#include "widget/armor_icons.h"

#include "bg.h"
#include "game.h"
#include "global.h"
#include "player.h"
#include "widget.h"
#include "widget_id.h"

// x の n ビット目 (0 か 1)
#define BIT(x, n) (((x) & (1 << (n))) >> (n))

static const MotionID sHeadChipMotions[4];
static const MotionID sBodyChipMotions[6];
static const u8 sBodyChipPalIDs[6];
static const MotionID sFootChipMotions[8];
static const u8 sChipHeight[3];
static const u8 sWaitItemColumns[3];
static const u8 sItemColumns[3];

enum {
  ARMORS_HEAD,
  ARMORS_BODY,
  ARMORS_FOOT,
};

static void ArmorIcons_Init(ArmorIcons*);
static void ArmorIcons_Update(ArmorIcons*);
static void ArmorIcons_Die(ArmorIcons*);

const WidgetRoutine gArmorIconsRoutine = {
    [ENTITY_INIT] = (void*)ArmorIcons_Init,
    [ENTITY_UPDATE] = (void*)ArmorIcons_Update,
    [ENTITY_DIE] = (void*)ArmorIcons_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

ArmorIcons* CreateArmorIcons(GameState* g, u8 isItem, u8 slot) {
  ArmorIcons* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_ARMOR_ICONS);
    p->owner = (void*)g;
    p->work[0] = isItem, p->work[1] = slot;
  }
  return p;
}

Entity* CreateArmorIconsItem(GameState* g, Widget* parent, u8 chip, u8 index) {
  ArmorIcons* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_ARMOR_ICONS);
    p->owner = (void*)g;
    p->parent = parent;
    p->work[0] = 1, p->work[1] = chip;
    p->index = index;
  }
  return (void*)p;
}

static void ArmorIcons_InitSlot(ArmorIcons*);
static void ArmorIcons_InitItem(ArmorIcons*);

static void ArmorIcons_Init(ArmorIcons* p) {
  if (p->work[0] != 0) {
    ArmorIcons_InitItem(p);
  } else {
    ArmorIcons_InitSlot(p);
  }
  (*UNK_COORD(p)) = p->pos;
  ArmorIcons_Update(p);
}

static void ArmorIcons_UpdateItem(ArmorIcons*);
static void ArmorIcons_UpdateSlot(ArmorIcons*);

static void ArmorIcons_Update(ArmorIcons* p) {
  p->pos = (*UNK_COORD(p));
  if (p->work[0] != 0) {
    ArmorIcons_UpdateItem(p);
  } else {
    ArmorIcons_UpdateSlot(p);
  }
  (*UNK_COORD(p)) = p->pos;
  if (SHADOW_BGHOFS(1) > 256) p->pos.x += PIXEL(512);
}

static void ArmorIcons_Die(ArmorIcons* p) { SET_WIDGET_ROUTINE(p, ENTITY_EXIT); }

static void ArmorIcons_InitSlot(ArmorIcons* p) {
  Player* z = ((GameState*)p->owner)->z2;
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[1] == ARMORS_HEAD) {
    SetSpriteAnimation(p, sHeadChipMotions[ZERO_B4(z)->status.head]);
    ForceEntityPalette(p, 5);
  } else if (p->work[1] == ARMORS_BODY) {
    SetSpriteAnimation(p, sBodyChipMotions[ZERO_B4(z)->status.body]);
    ForceEntityPalette(p, sBodyChipPalIDs[ZERO_B4(z)->status.body]);
  } else {
    SetSpriteAnimation(p, sFootChipMotions[ZERO_B4(z)->status.foot]);
    ForceEntityPalette(p, 5);
  }
  SET_FACING_2(p, FALSE);
  p->spr.oam.priority = 2;
  p->pos.x = PIXEL(156);
  p->pos.y = sChipHeight[p->work[1]] * PIXEL(1);
  p->itemCount = 0;
}

static void ArmorIcons_InitItem(ArmorIcons* p) {
  Widget* parent = p->parent;
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (parent->work[1] == ARMORS_HEAD) {
    SetSpriteAnimation(p, sHeadChipMotions[p->work[1]]);
    ForceEntityPalette(p, 5);
  } else if (parent->work[1] == ARMORS_BODY) {
    SetSpriteAnimation(p, sBodyChipMotions[p->work[1]]);
    ForceEntityPalette(p, sBodyChipPalIDs[p->work[1]]);
  } else {
    SetSpriteAnimation(p, sFootChipMotions[p->work[1]]);
    ForceEntityPalette(p, 5);
  }
  SET_FACING_2(p, FALSE);
  p->spr.oam.priority = 1;
  p->pos = parent->pos;
  p->work[2] = 0;
}

static void ArmorIcons_UpdateSlot(ArmorIcons* p) {
  GameState* g = (GameState*)p->owner;
  Player* z = g->z2;
  UpdateSpriteAnimation(p);
  if (MENU->exiting) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  switch (p->mode[1]) {
    case 0:
      if (g->mode[3] == p->work[1] + 4) {
        u32 i;
        MENU->armorSlot = p;
        if (p->work[1] == ARMORS_HEAD) {
          p->itemCount = BIT(ZERO_B4(z)->status.unlockedHead, 0) + BIT(ZERO_B4(z)->status.unlockedHead, 1) + BIT(ZERO_B4(z)->status.unlockedHead, 2) + BIT(ZERO_B4(z)->status.unlockedHead, 3);
          StatusPage_GetHeadChip(g, 0xFF);
          for (i = 0; i < p->itemCount; i++) {
            CreateArmorIconsItem(g, (Widget*)p, StatusPage_GetHeadChip(g, i), i);
          }
        } else if (p->work[1] == ARMORS_BODY) {
          p->itemCount = BIT(ZERO_B4(z)->status.unlockedBody, 0) + BIT(ZERO_B4(z)->status.unlockedBody, 1) + BIT(ZERO_B4(z)->status.unlockedBody, 2) + BIT(ZERO_B4(z)->status.unlockedBody, 4) + BIT(ZERO_B4(z)->status.unlockedBody, 5) + BIT(ZERO_B4(z)->status.unlockedBody, 3);
          StatusPage_GetBodyChip(g, 0xFF);
          for (i = 0; i < p->itemCount; i++) {
            CreateArmorIconsItem(g, (Widget*)p, StatusPage_GetBodyChip(g, i), i);
          }
        } else {
          p->itemCount = BIT(ZERO_B4(z)->status.unlockedFoot, 0) + BIT(ZERO_B4(z)->status.unlockedFoot, 1) + BIT(ZERO_B4(z)->status.unlockedFoot, 2) + BIT(ZERO_B4(z)->status.unlockedFoot, 3) + BIT(ZERO_B4(z)->status.unlockedFoot, 4) + BIT(ZERO_B4(z)->status.unlockedFoot, 5) +
                         BIT(ZERO_B4(z)->status.unlockedFoot, 6) + BIT(ZERO_B4(z)->status.unlockedFoot, 7);
          StatusPage_GetFootChip(g, 0xFF);
          for (i = 0; i < p->itemCount; i++) {
            CreateArmorIconsItem(g, (Widget*)p, StatusPage_GetFootChip(g, i), i);
          }
        }
        if (p->itemCount > sWaitItemColumns[p->work[0]]) {
          p->work[2] = 12;
        } else {
          p->work[2] = 8;
        }
        p->work[3] = 0;
        p->mode[1]++;
      }
      break;

    case 1:
      p->work[3]++;
      if (p->work[3] >= p->work[2]) {
        p->mode[1]++;
      }
      break;

    case 2:
      if (MENU->selectDone) {
        if (p->work[1] == ARMORS_HEAD) {
          SetSpriteAnimation(p, sHeadChipMotions[ZERO_B4(z)->status.head]);
          ForceEntityPalette(p, 5);
        } else if (p->work[1] == ARMORS_BODY) {
          SetSpriteAnimation(p, sBodyChipMotions[ZERO_B4(z)->status.body]);
          ForceEntityPalette(p, sBodyChipPalIDs[ZERO_B4(z)->status.body]);
        } else {
          SetSpriteAnimation(p, sFootChipMotions[ZERO_B4(z)->status.foot]);
          ForceEntityPalette(p, 5);
        }
        UpdateSpriteAnimation(p);
        p->mode[1]++;
      }
      break;

    case 3:
      p->work[3]--;
      if (p->work[3] == 0) {
        MENU->selectDone = FALSE;
        p->mode[1] = 0;
      }
      break;
  }
}

static void ArmorIcons_UpdateItem(ArmorIcons* p) {
  GameState* g = (GameState*)p->owner;
  Widget* parent = p->parent;
  UpdateSpriteAnimation(p);
  switch (p->mode[1]) {
    case 0:
      p->work[2]++;
      p->pos.x -= (u8)(p->index % sItemColumns[parent->work[1]]) * PIXEL(2);
      if (p->work[2] >= 8) {
        if (p->index < sItemColumns[parent->work[1]]) {
          p->mode[1] += 2;
        } else {
          p->mode[1]++;
        }
      }
      break;

    case 1:
      p->work[2]++;
      p->pos.y += PIXEL(4);
      if (p->work[2] >= 12) {
        p->mode[1]++;
      }
      break;

    case 2:
      if (MENU->selectDone) {
        if (((p->spriteID << 8) | p->motion.id) == ((parent->spriteID << 8) | parent->motion.id)) {
          p->spr.oam.priority = 0;
        } else {
          p->spr.oam.priority = 1;
        }
        p->work[2] = parent->work[3];
        p->mode[1]++;
      }
      break;

    case 3:
      p->work[2]--;
      if (p->index >= sItemColumns[parent->work[1]]) {
        p->pos.y -= PIXEL(4);
      }
      if (p->work[2] <= 8) {
        p->mode[1]++;
      }
      break;

    case 4:
      p->work[2]--;
      p->pos.x += (u8)(p->index % sItemColumns[parent->work[1]]) * PIXEL(2);
      if (p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
  }
}

static const MotionID sHeadChipMotions[4] = {
    MOTION(OM014_CHIPICON, 27),
    MOTION(OM014_CHIPICON, 30),
    MOTION(OM014_CHIPICON, 28),
    MOTION(OM014_CHIPICON, 29),
};

static const MotionID sBodyChipMotions[6] = {
    MOTION(OM014_CHIPICON, 31),
    MOTION(OM014_CHIPICON, 36),
    MOTION(OM014_CHIPICON, 35),
    MOTION(OM014_CHIPICON, 7),
    MOTION(OM014_CHIPICON, 8),
    MOTION(OM014_CHIPICON, 9),
};

static const u8 sBodyChipPalIDs[6] = {5, 5, 5, 4, 4, 4};

static const MotionID sFootChipMotions[8] = {
    MOTION(OM014_CHIPICON, 37),
    MOTION(OM014_CHIPICON, 38),
    MOTION(OM014_CHIPICON, 39),
    MOTION(OM014_CHIPICON, 40),
    MOTION(OM014_CHIPICON, 41),
    MOTION(OM014_CHIPICON, 42),
    MOTION(OM014_CHIPICON, 43),
    MOTION(OM014_CHIPICON, 44),
};

static const u8 sChipHeight[3] = {
    [ARMORS_HEAD] = 0x38,
    [ARMORS_BODY] = 0x50,
    [ARMORS_FOOT] = 0x68,
};

// sItemColumns と同じ中身, 項目が 2 段になるかを見て, 項目が出きるまで待つフレーム数を決める (添字はスロットでは 0 の work[0])
static const u8 sWaitItemColumns[3] = {
    [ARMORS_HEAD] = 4,
    [ARMORS_BODY] = 3,
    [ARMORS_FOOT] = 4,
};

// 項目を横に並べる数, これを超えた項目は下の段に並ぶ
static const u8 sItemColumns[3] = {
    [ARMORS_HEAD] = 4,
    [ARMORS_BODY] = 3,
    [ARMORS_FOOT] = 4,
};
