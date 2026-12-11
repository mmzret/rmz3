#include "bg.h"
#include "game.h"
#include "game/menu.h"
#include "gfx.h"
#include "global.h"
#include "graphic.h"
#include "graphics/bg.h"
#include "graphics/object.h"
#include "palette.h"
#include "palette_animation.h"
#include "player.h"
#include "text.h"
#include "widget/cursor_square.h"
#include "widget/exskill_icons.h"

extern const Graphic gGraphic_ExSkillMenu;
extern const Palette gPalette_ExSkillMenu;

static void ExSkillPage_Init(GameState* g);
static void ExSkillPage_Update(GameState* g);
static void ExSkillPage_Slide(GameState* g);
static void ExSkillPage_Exit(GameState* g);

void Page_ExSkill(GameState* g) {
  static const MenuLoopFunc sExSkillPageSteps[4] = {
      [MENU_PAGE_INIT] = ExSkillPage_Init,
      [MENU_PAGE_UPDATE] = ExSkillPage_Update,
      [MENU_PAGE_SLIDE] = ExSkillPage_Slide,
      [MENU_PAGE_EXIT] = ExSkillPage_Exit,
  };  // 0x0838649C
  (sExSkillPageSteps[g->mode[2]])(g);
}

// 0x080F7A04
static void ExSkillPage_Init(GameState* g) {
  u8 i;
  Player* z = g->z2;
  ExSkillMenuState* exskill = &((g->scene).menu).exskill;
  exskill->selected = 0;
  exskill->inactive = FALSE;
  LoadGraphic(&gGraphic_ExSkillMenu, (void*)CHAR_BASE(1));
  LoadPalette(&gPalette_ExSkillMenu, 0);
  CpuFastCopy(BGMAP(BG_EXSKILL_MENU), g->menuBgMap2, 960 * 2);
  RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
  StartPaletteAnimation(PANIM_62, 0);
  StartPaletteAnimation(PANIM_63, 0);
  exskill->cursor = (SquareCursorWidget*)CreateSquareCursor(g, TRUE, 0);
  (exskill->cursor)->px = 284;
  (exskill->cursor)->py = 40;
  LOAD_OBJECT_GRAPHIC(OM069_EXSKILL_ICON);
  for (i = 0; i < 12; i++) {
    u16 exskill = (ZERO_B4(z)->status).unlockedExSkill;
    if ((exskill & (1 << i)) >> i) CreateExSkillIcon(g, i);
  }
  g->mode[2] = MENU_PAGE_SLIDE;
}

NON_MATCH static void ExSkillPage_Update(GameState* g) {
#ifdef NONMATCHING_C
  Player* z = g->z2;
  if (!Menu_TrySlidePage(g)) {
    u8 prev;
    StepPaletteAnimation(PANIM_62);
    StepPaletteAnimation(PANIM_63);
    prev = EXSKILL_MENU->selected;
    if (gInput[0].repeat & DPAD_UP) {
      EXSKILL_MENU->selected = (EXSKILL_MENU->selected + 8) % 12;  // -4
    }
    if (gInput[0].repeat & DPAD_DOWN) {
      EXSKILL_MENU->selected = (EXSKILL_MENU->selected + 4) % 12;  // 1行にEXSKILLアイコンは4つ
    }
    if (gInput[0].repeat & DPAD_LEFT) {
      s32 selected = EXSKILL_MENU->selected;
      EXSKILL_MENU->selected = (((u32)selected >> 2) << 2) + ((selected + 3) % 4);  // -1
    }
    if (gInput[0].repeat & DPAD_RIGHT) {
      s32 selected = EXSKILL_MENU->selected;
      EXSKILL_MENU->selected = (((u32)selected >> 2) << 2) + ((selected + 1) % 4);  // +1
    }
    if (prev != EXSKILL_MENU->selected) PlaySound(SE_CURSOR);
    if (gInput[0].pressed & A_BUTTON) {
      if (((ZERO_B4(z)->status).unlockedExSkill & (1 << EXSKILL_MENU->selected)) >> EXSKILL_MENU->selected) {
        if ((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_MENU->selected)) {
          (ZERO_B4(z)->status).exSkill ^= (1 << EXSKILL_MENU->selected);
          PlaySound(SE_NO);
        } else {
          (ZERO_B4(z)->status).exSkill |= (1 << EXSKILL_MENU->selected);
          PlaySound(SE_YES);
        }
      } else {
        PlaySound(SE_NOT_ALLOWED);
      }
    }
    (EXSKILL_MENU->cursor)->px = (EXSKILL_MENU->selected & 3) * 24 + 256 + 28;
    (EXSKILL_MENU->cursor)->py = (EXSKILL_MENU->selected >> 2) * 24 + 40;

    if (((ZERO_B4(z)->status).unlockedExSkill & (1 << EXSKILL_MENU->selected)) >> EXSKILL_MENU->selected) {
      TextPrinter_Print(STRING(STR_EXSKILL_NAME(EXSKILL_MENU->selected)), 2, 14);
      TextPrinter_Print(STRING(STR_EXSKILL_DESC(EXSKILL_MENU->selected)), 17, 1);
    } else {
      TextPrinter_Print(STRING(STR_EXSKILL_NAME_UNKNOWN), 2, 14);
      TextPrinter_Print(STRING(STR_EXSKILL_DESC_UNKNOWN), 17, 1);
    }
  }
#else
  INCFUNC("asm/func/ExSkillPage_Update.inc");
#endif
}

static void ExSkillPage_Slide(GameState* g) {
  if ((&(g->scene).menu)->nextPage == MENU_KEYCONFIG_PAGE) {
    SHADOW_BGHOFS(1) += 16;
  } else {
    SHADOW_BGHOFS(1) -= 16;
  }
  SHADOW_BGHOFS(1) &= 0x1FF;
  if ((SHADOW_BGHOFS(1) & 0xFF) == 0) {
    (&(g->scene).menu)->page = (&(g->scene).menu)->nextPage;
    g->mode[2] = MENU_PAGE_UPDATE;
    ExSkillPage_Exit(g);
  }
}

static void ExSkillPage_Exit(GameState* g) {
  EXSKILL_MENU->inactive = TRUE;
  RemovePaletteAnimation(PANIM_62);
  RemovePaletteAnimation(PANIM_63);
  (EXSKILL_MENU->cursor)->dead = TRUE;
}
