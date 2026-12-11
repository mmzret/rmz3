#include "game.h"
#include "gfx.h"
#include "global.h"
#include "palette_animation.h"
#include "player.h"
#include "widget.h"
#include "widget_id.h"

// エルフのページのトップメニューの項目名 (サテライト1, サテライト2, フュージョン, Eクリスタル, リスト), 選んでいる行は左に出る

typedef struct ElfMenuItem {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  s32 baseX;      // 0x74, 選ばれていないときの X
  s32 selectedX;  // 0x78, 選ばれているときの X
  u8 unk_7c[8];   // 0x7C
} ElfMenuItem;
static_assert(sizeof(ElfMenuItem) == sizeof(Widget));

static const MotionID sElfMenuItemMotions[5];

static void ElfMenuItem_Init(ElfMenuItem*);
static void ElfMenuItem_Update(ElfMenuItem*);
static void ElfMenuItem_Die(ElfMenuItem*);

const WidgetRoutine gElfMenuItemRoutine = {
    [ENTITY_INIT] = (void*)ElfMenuItem_Init,
    [ENTITY_UPDATE] = (void*)ElfMenuItem_Update,
    [ENTITY_DIE] = (void*)ElfMenuItem_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Widget* CreateElfMenuItem(GameState* g, u8 row, u8 unused) {
  ElfMenuItem* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_ELF_MENU_ITEM);
    p->owner = (Entity*)g;
    p->work[0] = row, p->work[1] = unused;
  }
  return (Widget*)p;
}

static void ElfMenuItem_Init(ElfMenuItem* p) {
  Player* z = ((GameState*)p->owner)->z2;
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  p->pos.x = PIXEL(289);
  if (ZERO_B4(z)->status.playerGameMode == GAMEMODE_HARD) {
    p->pos.y = PIXEL(56);
  } else {
    p->pos.y = p->work[0] * PIXEL(20) + PIXEL(16);
  }
  VELOCITY(p)->x = -PIXEL(1);
  VELOCITY(p)->y = -PIXEL(0.5);
  p->baseX = p->pos.x;
  p->selectedX = p->pos.x + VELOCITY(p)->x * 8;
  (*UNK_COORD(p)) = p->pos;
  if (p->work[0] == ELF_MENU_SATELITE1) {
    StartPaletteAnimation(PANIM_91, 0x300);
  }
  ElfMenuItem_Update(p);
}

static void ElfMenuItem_Update(ElfMenuItem* p) {
  GameState* g = (GameState*)p->owner;
  Player* z = g->z2;

  if (ELF_MENU->flags.closing) {
    if (p->work[0] == ELF_MENU_SATELITE1) {
      RemovePaletteAnimation(PANIM_91);
    }
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if (p->work[0] == ELF_MENU_SATELITE1) {
    StepPaletteAnimation(PANIM_91);
  }
  p->pos = (*UNK_COORD(p));
  if (p->work[0] == ELF_MENU->mode) {
    p->palID = 0;
    if (ELF_MENU->blendAlpha == 16) {
      EnableSpriteAnimation_Normal(p);
    } else {
      EnableSpriteAnimation_Affine(p);
      p->spr.mag.x = Q8(1), p->spr.mag.y = Q8(1);
    }
    SetSpriteAnimation(p, sElfMenuItemMotions[p->work[0]]);
    if (p->selectedX != p->pos.x) {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
    }
  } else {
    p->palID = 1;
    EnableSpriteAnimation_Normal(p);
    SetSpriteAnimation(p, sElfMenuItemMotions[p->work[0]]);
    if (p->baseX != p->pos.x) {
      p->pos.x -= VELOCITY(p)->x;
      p->pos.y -= VELOCITY(p)->y;
    }
  }
  (*UNK_COORD(p)) = p->pos;

  p->flags |= DISPLAY;
  if (ELF_MENU->blendAlpha == 16) {
    p->spr.oam.objMode = ST_OAM_OBJ_NORMAL;
  } else {
    u8 t = 16 - ELF_MENU->blendAlpha;
    p->spr.oam.objMode = ST_OAM_OBJ_BLEND;
    if (p->work[0] != ELF_MENU->mode) {
      s8 dx = t - (((p->work[0] - ELF_MENU->mode >= 0) ? p->work[0] - ELF_MENU->mode : ELF_MENU->mode - p->work[0]) - 1) * 2;
      if (dx > 0) {
        p->pos.x -= dx * PIXEL(4);
      }
    } else {
      if (p->baseX != UNK_COORD(p)->x) {
        UNK_COORD(p)->x -= VELOCITY(p)->x;
        UNK_COORD(p)->y -= VELOCITY(p)->y;
      }
      p->spr.mag.y = p->spr.mag.x = t * 16 + Q8(1);
      if (ZERO_B4(z)->status.playerGameMode == GAMEMODE_HARD) {
        p->pos.y -= (t >> 1) * PIXEL(1);
      } else if (p->work[0] == ELF_MENU_FUSION) {
        p->pos.y -= (t >> 1) * PIXEL(1);
      } else if (p->work[0] > ELF_MENU_FUSION) {
        p->pos.y -= t * PIXEL(1);
      }
    }
  }
  UpdateSpriteAnimation(p);
}

static void ElfMenuItem_Die(ElfMenuItem* p) { SET_WIDGET_ROUTINE(p, ENTITY_EXIT); }

static const MotionID sElfMenuItemMotions[5] = {
    [ELF_MENU_SATELITE1] = MOTION(OM082_ELF_MENU, 0),
    [ELF_MENU_SATELITE2] = MOTION(OM082_ELF_MENU, 1),
    [ELF_MENU_FUSION] = MOTION(OM082_ELF_MENU, 2),
    [ELF_MENU_ECRYSTAL] = MOTION(OM082_ELF_MENU, 3),
    [ELF_MENU_LIST] = MOTION(OM082_ELF_MENU, 4),
};
