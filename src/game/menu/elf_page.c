#include "bg.h"
#include "blend.h"
#include "cyberelf.h"
#include "cyberelf_collection.h"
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
#include "progress.h"
#include "strings.h"
#include "text.h"
#include "widget.h"
#include "widget/cursor_triangle.h"
#include "window.h"

extern const u8 gGraphics_CyberElfTab[];
extern const u8 gPalettes_CyberElfTab[];
#define gGraphic_ElfTab(category) ((const Graphic*)(gGraphics_CyberElfTab + (category * sizeof(ColorGraphic))))
#define gPalette_ElfTab(category) ((const Palette*)(gPalettes_CyberElfTab + (category * sizeof(ColorGraphic))))

extern const Graphic gGraphic_ElfMenu;
extern const Palette gPalette_ElfMenu;

extern const Graphic gGraphic_Unk39;
extern const Palette gPalette_Unk39;

static void ElfPage_PrintNames(GameState* g);
static void ElfPage_PrintDescription(GameState* g);
static void ElfPage_PrintBottomText(GameState* g);
static StringID ElfPage_GetDescStringID(GameState* g, u8 r1);

static void ElfPage_Init(GameState* g);
static void ElfPage_Update(GameState* g);
static void ElfPage_Slide(GameState* g);
static void ElfPage_Exit(GameState* g);

static const MenuLoopFunc sElfPageSteps[4] = {
    [MENU_PAGE_INIT] = ElfPage_Init,
    [MENU_PAGE_UPDATE] = ElfPage_Update,
    [MENU_PAGE_SLIDE] = ElfPage_Slide,
    [MENU_PAGE_EXIT] = ElfPage_Exit,
};

static void ElfPageFocus_None(GameState* g);
static void ElfPageFocus_OpenTab(GameState* g);
static void ElfPageFocus_TabSelect(GameState* g);
static void ElfPageFocus_ElfSelect(GameState* g);

static const MenuLoopFunc sElfPageFocuses[4] = {
    ElfPageFocus_None,
    ElfPageFocus_OpenTab,
    ElfPageFocus_TabSelect,
    ElfPageFocus_ElfSelect,
};

// エルフのタブ (ナース, アニマル, ハッカー) ごとの最初のエルフの ID
const u8 gElfTabFirstIDs[3] = {0, 27, 40};

// エルフのタブごとのエルフの数
const u8 gElfTabCounts[3] = {27, 13, 34};

void Page_Elf(GameState* g) {
  (sElfPageSteps[g->mode[2]])(g);
  return;
}

static void ElfPage_Init(GameState* g) {
  u8 i;
  Player* z = g->z2;
  LoadGraphic(&gGraphic_ElfMenu, CHAR_BASE(1));
  LoadPalette(&gPalette_ElfMenu, 0);
  MemCopy32(BGMAP(BG_ELF_MENU), g->menuBgMap2, 1920);
  RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
  for (i = 0; i < 6; i++) {
    (&((g->scene).menu).elf)->displayed[i] = 0;
  }
  (&((g->scene).menu).elf)->y = 0;
  if ((ZERO_B4(z)->status).playerGameMode == GAMEMODE_HARD) {
    (&((g->scene).menu).elf)->mode = 4;
  } else {
    (&((g->scene).menu).elf)->mode = 0;
  }
  (&((g->scene).menu).elf)->cursor = (&((g->scene).menu).elf)->tab = 0;
  (&((g->scene).menu).elf)->unk_a = 6;
  (&((g->scene).menu).elf)->blendAlpha = 0x10;
  (&((g->scene).menu).elf)->plttAnimID = 0;

  (&((g->scene).menu).elf)->flags.moreAbove = 0;
  (&((g->scene).menu).elf)->flags.moreBelow = 0;
  (&((g->scene).menu).elf)->flags.closing = 0;

  gBlendRegBuffer.bldcnt = BLDCNT_TGT2_BG1 | BLDCNT_TGT1_OBJ;

  LOAD_OBJECT_GRAPHIC(OM082_ELF_MENU);
  LOAD_OBJECT_GRAPHIC(OM083_ELF_MENU_ICON);
  LOAD_OBJECT_GRAPHIC(OM083_ELF_MENU_ICON);
  if ((ZERO_B4(z)->status).playerGameMode == GAMEMODE_HARD) {
    CreateElfMenuItem(g, ELF_MENU_LIST, 0);
  } else {
    for (i = 0; i < 5; i++) CreateElfMenuItem(g, i, 0);
  }
  CreateElfIcon(g);
  StartPaletteAnimation(PANIM_81, 0);
  g->mode[2] = MENU_PAGE_SLIDE;
}

static void ElfPage_Update(GameState* g) {
  Player* z = g->z2;
  u8 tab = ELF_MENU->tab;
  u8 prev = g->mode[3];
  if ((g->mode[3] != 0) || (!Menu_TrySlidePage(g))) {
    (sElfPageFocuses[g->mode[3]])(g);
    StepPaletteAnimation(PANIM_81);
    if (ELF_MENU->plttAnimID != 0) {
      StepPaletteAnimation(ELF_MENU->plttAnimID);
    }
    gBlendRegBuffer.bldalpha = (ELF_MENU->blendAlpha & 0x1F) | ((0x10 - ELF_MENU->blendAlpha) << 8);
    if (tab != ELF_MENU->tab) {
      LoadGraphic(gGraphic_ElfTab(ELF_MENU->tab), (void*)CHAR_BASE(1));
      LoadPalette(gPalette_ElfTab(ELF_MENU->tab), 0);
    }

    if (g->mode[3] >= 2) {
      if (tab != ELF_MENU->tab || (prev < 2)) {
        LoadGraphic(BG_GRAPHIC(BG_ELF_CATEGORY) + (sizeof(ColorGraphic) * ELF_MENU->tab), (void*)CHAR_BASE(1));
        LoadPalette(BG_PALETTE(BG_ELF_CATEGORY) + (sizeof(ColorGraphic) * ELF_MENU->tab), 0);
      }
    } else {
      if (1 < prev) {
        LoadGraphic(&gGraphic_Unk39, (void*)CHAR_BASE(1));
        LoadPalette(&gPalette_Unk39, 0);
      }
      if ((ELF_MENU->mode == 0) && ((ZERO_B4(z)->status).satelites[0] != ELF_NONE)) {
        TextPrinter_Print(STRING(STR_CYBERELF_NAME((ZERO_B4(z)->status).satelites[0])), 21, 1);
      }
      if ((ELF_MENU->mode == 1) && ((ZERO_B4(z)->status).satelites[1] != ELF_NONE)) {
        TextPrinter_Print(STRING(STR_CYBERELF_NAME((ZERO_B4(z)->status).satelites[1])), 21, 1);
      }
    }

    ElfPage_PrintNames(g);
    ElfPage_PrintDescription(g);
    ElfPage_PrintBottomText(g);
    RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
  }
}

static void ElfPage_Slide(GameState* g) {
  if (MENU->nextPage == MENU_STATUS_PAGE) {
    SHADOW_BGHOFS(1) += 16;
  } else {
    SHADOW_BGHOFS(1) -= 16;
  }
  SHADOW_BGHOFS(1) &= 0x1FF;
  if ((SHADOW_BGHOFS(1) & 0xFF) == 0) {
    MENU->page = MENU->nextPage;
    g->mode[2] = MENU_PAGE_UPDATE;
    ElfPage_Exit(g);
  }
}

static void ElfPage_Exit(GameState* g) {
  ElfMenuState* m = &((g->scene).menu).elf;
  m->flags.closing = 1;
  RemovePaletteAnimation(PANIM_81);
  if (m->plttAnimID != 0) {
    RemovePaletteAnimation(m->plttAnimID);
  }
}

static void ElfPageFocus_None(GameState* g) {
  Player* z = g->z2;
  u8 mode;

  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN0_ON;

  if (ELF_MENU->blendAlpha <= 0xF) ELF_MENU->blendAlpha++;
  mode = ELF_MENU->mode;

  if ((ZERO_B4(z)->status).playerGameMode != 1) {
    if (gInput[0].repeat & DPAD_UP) {
      ELF_MENU->mode = (mode + 4) % 5;
    }
    if (gInput[0].repeat & DPAD_DOWN) {
      ELF_MENU->mode = (ELF_MENU->mode + 1) % 5;
    }
  }
  if (mode != ELF_MENU->mode) PlaySound(SE_CURSOR);
  if (gInput[0].pressed & A_BUTTON) {
    ELF_MENU->y = 0;
    ELF_MENU->cursor = 0;
    g->mode[3] = 1;
    MENU->step = 0;
    if (ELF_MENU->plttAnimID != 0) RemovePaletteAnimation(ELF_MENU->plttAnimID);
    ELF_MENU->plttAnimID = PANIM_77;
    StartPaletteAnimation(PANIM_77, 0);
    StepPaletteAnimation(ELF_MENU->plttAnimID);
    PlaySound(SE_YES);
  }
}

void ElfPage_BuildList(GameState* g);
Widget* CreateElfListIcon(GameState* g, u8 column, u8 row);

static void ElfPageFocus_OpenTab(GameState* g) {
  StepPaletteAnimation(ELF_MENU->plttAnimID);

  if (MENU->step == 0) {
    u8 i;
    ElfPage_BuildList(g);
    for (i = 0; i < 3; i++) {
      CreateTriangleCursor(g, i);
    }
    for (i = 0; i < 6; i++) {
      CreateElfListIcon(g, 0, i);
      CreateElfListIcon(g, 1, i);
    }
    MENU->step++;
  }

  if (gInput[0].pressed & B_BUTTON) {
    g->mode[3] = 0;
    RemovePaletteAnimation(ELF_MENU->plttAnimID);
    ELF_MENU->plttAnimID = PANIM_78;
    StartPaletteAnimation(PANIM_78, 0);
    StepPaletteAnimation(ELF_MENU->plttAnimID);
    PlaySound(3);
  } else if (ELF_MENU->blendAlpha != 0) {
    ELF_MENU->blendAlpha--;
  } else {
    g->mode[3] = 2;
    MENU->step = 0;
    ELF_MENU->tab = 0;
    if (ELF_MENU->plttAnimID != 0) {
      RemovePaletteAnimation(ELF_MENU->plttAnimID);
      ELF_MENU->plttAnimID = 0;
    }
    gWindowRegBuffer.dispcnt |= DISPCNT_WIN0_ON;
    gWindowRegBuffer.winin[0] = 2;
    gWindowRegBuffer.winin[2] |= 0x11;
    gWindowRegBuffer.winH.half[0] = 0x1078;
    gWindowRegBuffer.winV.half[0] = 0x1090;
    ELF_MENU->windowTop = 16;
  }
}

static void ElfPageFocus_TabSelect(GameState* g) {
  u8 prev;

  if (MENU->step == 0) {
    StartPaletteAnimation(PANIM_79, 0);
    ELF_MENU->unk_a = ELF_MENU->tab;
    MENU->step++;
  }
  StepPaletteAnimation(PANIM_79);

  if (ELF_MENU->windowTop <= 144) {
    u16 top = ELF_MENU->windowTop >> 4;  // 16 ピクセル単位に丸める
    gWindowRegBuffer.winV.half[0] = (top << 12) | 0x90;
    ELF_MENU->windowTop += 8;
  }

  if (gInput[0].pressed & (A_BUTTON | DPAD_DOWN)) {
    g->mode[3] = 3;
    MENU->step = 0;
    RemovePaletteAnimation(PANIM_79);
    PlaySound(SE_YES);
  } else if (gInput[0].pressed & B_BUTTON) {
    g->mode[3] = 0;
    RemovePaletteAnimation(PANIM_79);
    ELF_MENU->plttAnimID = PANIM_78;
    StartPaletteAnimation(PANIM_78, 0);
    StepPaletteAnimation(ELF_MENU->plttAnimID);
    ELF_MENU->tab = 0;
    gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN0_ON;
    PlaySound(SE_NO);
  } else {
    prev = ELF_MENU->tab;
    if (gInput[0].repeat & DPAD_LEFT) {
      ELF_MENU->tab = (prev + 2) % 3;
    }
    if (gInput[0].repeat & DPAD_RIGHT) {
      ELF_MENU->tab = (ELF_MENU->tab + 1) % 3;
    }
    if (prev != ELF_MENU->tab) {
      RemovePaletteAnimation(PANIM_79);
      StartPaletteAnimation(PANIM_79, 0);
      StepPaletteAnimation(PANIM_79);
      ELF_MENU->unk_a = ELF_MENU->tab;
      ELF_MENU->y = 0;
      ELF_MENU->cursor = 0;
      ElfPage_BuildList(g);
      ELF_MENU->windowTop = 16;
      gWindowRegBuffer.winV.half[0] = 0x1090;
      PlaySound(SE_CURSOR);
    }
  }
}

// エルフのリストで選ぶ, サテライトに付け外し, フュージョンで使う, E クリスタルで育てる (確認してから払う), 上で抜けるか B でタブ選びに戻る
// 下書き (410 対 431 命令, 57 hunk), 流れは原典どおりで, ずれはほぼレジスタの割り当てと, 原典が 21 命令長い所 (成長の段階を読む所の書き方か step の switch の木) が残る
// 未: 成長の段階を ElfPage_PrintDescription と同じ << 27 / >> 30 の形で読む, step の switch を if の列にする, Tier A-C
NON_MATCH static void ElfPageFocus_ElfSelect(GameState* g) {
#ifdef NONMATCHING_C
  Player* z = g->z2;
  CyberElfID e;
  u16 cost;
  u8 prev;

  if (MENU->step == 0) {
    StartPaletteAnimation(PANIM_79, 0);
    StepPaletteAnimation(PANIM_79);
    RemovePaletteAnimation(PANIM_79);
    MENU->step++;
  }
  if (ELF_MENU->windowTop <= 144) {
    u16 top = ELF_MENU->windowTop >> 4;  // 16 ピクセル単位に丸める
    gWindowRegBuffer.winV.half[0] = (top << 12) | 0x90;
    ELF_MENU->windowTop += 8;
  }

  prev = ELF_MENU->y;
  switch (MENU->step) {
    // 育てるかの確認
    case 2: {
      if (gInput[0].pressed & B_BUTTON) {
        MENU->step = 1;
        PlaySound(SE_NO);
        return;
      }
      if (gInput[0].pressed & A_BUTTON) {
        if (ELF_MENU->confirmChoice == 0) {
          MENU->step = 3;
          return;
        }
        MENU->step = 1;
        PlaySound(SE_NO);
        return;
      }
      prev = ELF_MENU->confirmChoice;
      if (gInput[0].repeat & DPAD_LEFT) ELF_MENU->confirmChoice = 0;
      if (gInput[0].repeat & DPAD_RIGHT) ELF_MENU->confirmChoice = 1;
      if (prev != ELF_MENU->confirmChoice) PlaySound(SE_CURSOR);
      return;
    }
    // E クリスタルを払って育てるか改造する
    case 3: {
      e = ELF_MENU->displayed[ELF_MENU->cursor];
      if (gElfBreedInfo[e].attr.bits.growthSteps == ((ElfFlagsBits*)&gElfFlags[e])->growth) {
        cost = gElfEcCosts[gElfBreedInfo[e].costRow][0];
      } else {
        cost = gElfEcCosts[gElfBreedInfo[e].costRow][((ElfFlagsBits*)&gElfFlags[e])->growth + 1];
      }
      (ZERO_B4(z)->status).EC -= cost;
      PlaySound(SE_ELF_UPGRADE);
      if (gElfBreedInfo[e].attr.bits.growthSteps == ((ElfFlagsBits*)&gElfFlags[e])->growth) {
        if (gElfBreedInfo[e].attr.bits.upgradeKind == ELF_UPGRADE_SWITCH) {
          if (gElfFlags[e] & ELF_FLAG_UPGRADED) {
            gElfFlags[e] &= ~ELF_FLAG_UPGRADED;
          } else {
            gElfFlags[e] |= ELF_FLAG_UPGRADED;
          }
        } else {
          gElfFlags[e] |= ELF_FLAG_UPGRADED;
        }
      } else {
        ((ElfFlagsBits*)&gElfFlags[e])->growth++;
      }
      ElfPage_BuildList(g);
      MENU->step = 1;
      return;
    }
    // 足りないなどの知らせを出している間, 何か押したら戻る
    case 4:
    case 5: {
      if (gInput[0].pressed) MENU->step = 1;
      break;
    }
  }

  if (gInput[0].pressed & A_BUTTON) {
    e = ELF_MENU->displayed[ELF_MENU->cursor];
    if (e == ELF_NONE) {
      PlaySound(SE_NOT_ALLOWED);
      return;
    }
    switch (ELF_MENU->mode) {
      case ELF_MENU_SATELITE1: {
        if (SATELITES(z, 0) == e) {
          SATELITES(z, 0) = ELF_NONE;
        } else {
          if (SATELITES(z, 1) == e) SATELITES(z, 1) = SATELITES(z, 0);
          SATELITES(z, 0) = e;
        }
        break;
      }
      case ELF_MENU_SATELITE2: {
        if (SATELITES(z, 1) == e) {
          SATELITES(z, 1) = ELF_NONE;
        } else {
          if (SATELITES(z, 0) == e) SATELITES(z, 0) = SATELITES(z, 1);
          SATELITES(z, 1) = e;
        }
        break;
      }
      case ELF_MENU_FUSION: {
        PlaySound(SE_USE_ELF);
        ZERO_B4(z)->usingElf = e;
        MENU->usingElf = e;
        g->mode[1] = 3;
        g->mode[2] = 3;
        return;
      }
      case ELF_MENU_ECRYSTAL: {
        if (gElfBreedInfo[e].attr.bits.growthSteps == ((ElfFlagsBits*)&gElfFlags[e])->growth) {
          cost = gElfEcCosts[gElfBreedInfo[e].costRow][0];
        } else {
          cost = gElfEcCosts[gElfBreedInfo[e].costRow][((ElfFlagsBits*)&gElfFlags[e])->growth + 1];
        }
        if (SATELITES(z, 0) == e || SATELITES(z, 1) == e) {
          PlaySound(SE_NOT_ALLOWED);
          MENU->step = 5;
          return;
        }
        if ((ZERO_B4(z)->status).EC < cost) {
          PlaySound(SE_NOT_ALLOWED);
          MENU->step = 4;
          return;
        }
        CreateTriangleCursor(g, 5);
        ELF_MENU->confirmChoice = 0;
        MENU->step = 2;
        break;
      }
    }
    if (ELF_MENU->mode <= ELF_MENU_ECRYSTAL) PlaySound(SE_YES);
    return;
  }

  if (!(gInput[0].pressed & B_BUTTON)) {
    if (gInput[0].repeat & DPAD_UP) {
      if (ELF_MENU->flags.moreAbove || ELF_MENU->cursor != 0) {
        ELF_MENU->y--;
        if (ELF_MENU->cursor == 0) {
          ElfPage_BuildList(g);
        } else {
          ELF_MENU->cursor--;
        }
      } else {
        goto exit;
      }
    }
    if (gInput[0].repeat & DPAD_DOWN) {
      if (ELF_MENU->cursor < 5) {
        if (ELF_MENU->displayed[ELF_MENU->cursor + 1] != ELF_NONE) {
          ELF_MENU->y++;
          ELF_MENU->cursor++;
        }
      } else if (ELF_MENU->flags.moreBelow) {
        ELF_MENU->y++;
        ElfPage_BuildList(g);
      }
    }
    if (prev != ELF_MENU->y) PlaySound(SE_CURSOR);
    return;
  }

exit:
  // タブ選びに戻る
  g->mode[3] = 2;
  MENU->step = 0;
  PlaySound(SE_NO);
#else
  INCFUNC("asm/func/ElfPageFocus_ElfSelect.inc");
#endif
}

// エルフのページの一覧に, 今のタブと行に合うエルフを詰めて 6 行分を作り, 上下にまだあるかの矢印を決める
// 残差はレジスタ割り当て (命令数 391 対 390), 原典は case 0/1, 2, 3 のループで gElfFlags をスタックに逃がし, 定数 2 を r7 に置いて USED の判定と moreBelow の設定で使い回す
// Tier A (gElfFlags を case ごとのローカルに置く), Tier C (宣言の順, e の型) は試済
NON_MATCH void ElfPage_BuildList(GameState* g) {
#ifdef NONMATCHING_C
  u8 i, n, skip, start;
  s32 row;
  u32 e;

  ELF_MENU->flags.moreAbove = FALSE;
  ELF_MENU->flags.moreBelow = FALSE;
  for (i = 0; i < 6; i++) {
    ELF_MENU->displayed[i] = ELF_NONE;
  }
  skip = ELF_MENU->y - ELF_MENU->cursor;
  start = gElfTabFirstIDs[ELF_MENU->tab];
  n = 0;
  switch (ELF_MENU->mode) {
    case 0:
    case 1: {
      // サテライトに付けられる, 育ちきったエルフ
      for (i = 0; i < gElfTabCounts[ELF_MENU->tab]; i++) {
        e = start + i;
        if ((gElfFlags[e] & ELF_FLAG_UNLOCKED) && !(gElfFlags[e] & ELF_FLAG_USED) && (gElfBreedInfo[e].attr.bits.sateliteOnly || ((gElfBreedInfo[e].attr.bits.upgradeKind == ELF_UPGRADE_SWITCH) && (gElfFlags[e] & ELF_FLAG_UPGRADED))) &&
            (gElfBreedInfo[e].attr.bits.growthSteps == ((ElfFlagsBits*)&gElfFlags[e])->growth)) {
          row = n - skip;  // 一覧の何行目に出るか
          if (n < skip) {
            ELF_MENU->flags.moreAbove = TRUE;
          } else if (row >= 6) {
            ELF_MENU->flags.moreBelow = TRUE;
            break;
          } else {
            ELF_MENU->displayed[row] = e;
          }
          n++;
        }
      }
      break;
    }
    case 2: {
      // フュージョンに使える, 育ちきったエルフ
      for (i = 0; i < gElfTabCounts[ELF_MENU->tab]; i++) {
        e = start + i;
        if ((gElfFlags[e] & ELF_FLAG_UNLOCKED) && !(gElfFlags[e] & ELF_FLAG_USED) && !gElfBreedInfo[e].attr.bits.sateliteOnly && !((gElfBreedInfo[e].attr.bits.upgradeKind == ELF_UPGRADE_SWITCH) && (gElfFlags[e] & ELF_FLAG_UPGRADED)) &&
            (gElfBreedInfo[e].attr.bits.growthSteps == ((ElfFlagsBits*)&gElfFlags[e])->growth)) {
          row = n - skip;  // 一覧の何行目に出るか
          if (n < skip) {
            ELF_MENU->flags.moreAbove = TRUE;
          } else if (row >= 6) {
            ELF_MENU->flags.moreBelow = TRUE;
            break;
          } else {
            ELF_MENU->displayed[row] = e;
          }
          n++;
        }
      }
      break;
    }
    case 3: {
      // まだ育てるか改造できるエルフ
      for (i = 0; i < gElfTabCounts[ELF_MENU->tab]; i++) {
        e = start + i;
        if ((gElfFlags[e] & ELF_FLAG_UNLOCKED) && !(gElfFlags[e] & ELF_FLAG_USED) &&
            ((gElfBreedInfo[e].attr.bits.growthSteps != ((ElfFlagsBits*)&gElfFlags[e])->growth) || (gElfBreedInfo[e].attr.bits.upgradeKind == ELF_UPGRADE_SWITCH) || ((gElfBreedInfo[e].attr.bits.upgradeKind == ELF_UPGRADE_POWER) && !(gElfFlags[e] & ELF_FLAG_UPGRADED)))) {
          row = n - skip;  // 一覧の何行目に出るか
          if (n < skip) {
            ELF_MENU->flags.moreAbove = TRUE;
          } else if (row >= 6) {
            ELF_MENU->flags.moreBelow = TRUE;
            break;
          } else {
            ELF_MENU->displayed[row] = e;
          }
          n++;
        }
      }
      break;
    }
    case 4: {
      // 持っているエルフすべて
      for (i = 0; i < gElfTabCounts[ELF_MENU->tab]; i++) {
        e = start + i;
        if (gElfFlags[e] & ELF_FLAG_UNLOCKED) {
          row = n - skip;  // 一覧の何行目に出るか
          if (n < skip) {
            ELF_MENU->flags.moreAbove = TRUE;
          } else if (row >= 6) {
            ELF_MENU->flags.moreBelow = TRUE;
            break;
          } else {
            ELF_MENU->displayed[row] = e;
          }
          n++;
        }
      }
      break;
    }
  }

  // 一覧の下が空いていて上に隠れたエルフがいるなら, 1 行戻して作り直す
  row = n - skip;  // 次に詰める行
  if ((row < 6) && ELF_MENU->flags.moreAbove) {
    ELF_MENU->y--;
    ElfPage_BuildList(g);
  }
  if ((ELF_MENU->displayed[ELF_MENU->cursor] == ELF_NONE) && (ELF_MENU->cursor != 0)) {
    ELF_MENU->y--;
    ELF_MENU->cursor--;
  }
#else
  INCFUNC("asm/func/ElfPage_BuildList.inc");
#endif
}

// エルフ名を6行分描画
static void ElfPage_PrintNames(GameState* g) {
  if (g->mode[3] > 1) {
    u16 i;
    for (i = 0; i < 6; i++) {
      if (((&MENU->elf)->displayed)[i] != ELF_NONE) {
        TextPrinter_Print(STRING(STR_CYBERELF_NAME(((&MENU->elf)->displayed)[i])), 2, 2 + (i * 2));
      }
    }

    if (((&MENU->elf)->displayed)[0] == ELF_NONE) {
      TextPrinter_Print(STRING(STR_ELF_NONE), 2, 2);
    }
  }
}

// エルフメニューの右側に, 選んでいる行やエルフの説明と, 育てるのに要る E クリスタルを出す
// 残差は 346 対 348 命令, 比較は CyberElf_AreAllGrown と同じ u32 のシフトで一致, 原典は growth >> 30 を写してから + 1 する 2 命令 (こちらは adds rN, r0, #1 の 1 命令)
// 試済: steps/growth を関数の先頭で宣言, 表を [12][3] で引く, 添字を ->growth + 1 で読む, 未: Tier C の残り
NON_MATCH static void ElfPage_PrintDescription(GameState* g) {
#ifdef NONMATCHING_C
  Player* z = g->z2;
  u32 steps, growth;

  switch (g->mode[3]) {
    case 0: {
      if (ELF_MENU->mode == 0) {
        if (SATELITES(z, 0) == ELF_NONE) {
          TextPrinter_Print(STRING(STR_NO_SATELITE_ELF(0)), 17, 5);
        } else {
          TextPrinter_Print(STRING(STR_ELF_MENU_ROW(ELF_MENU->mode)), 17, 5);
          TextPrinter_Print(STRING(ElfPage_GetDescStringID(g, SATELITES(z, 0))), 17, 7);
        }
      } else if (ELF_MENU->mode == 1) {
        if (SATELITES(z, 1) == ELF_NONE) {
          TextPrinter_Print(STRING(STR_NO_SATELITE_ELF(1)), 17, 5);
        } else {
          TextPrinter_Print(STRING(STR_ELF_MENU_ROW(ELF_MENU->mode)), 17, 5);
          TextPrinter_Print(STRING(ElfPage_GetDescStringID(g, SATELITES(z, 1))), 17, 7);
        }
      } else {
        TextPrinter_Print(STRING(STR_ELF_MENU_ROW(ELF_MENU->mode)), 17, 5);
      }
      break;
    }
    case 2: {
      TextPrinter_Print(STRING(STR_ELF_TAB_DESC(ELF_MENU->tab)), 17, 5);
      break;
    }
    case 3: {
      u8 e;
      u16 cost;
      if (ELF_MENU->displayed[0] == ELF_NONE) {
        TextPrinter_Print(STRING(STR_NOTHING), 17, 5);
        break;
      }
      e = ELF_MENU->displayed[ELF_MENU->cursor];
      switch (ELF_MENU->mode) {
        case 0:
        case 1: {
          TextPrinter_Print(STRING(ElfPage_GetDescStringID(g, e)), 17, 5);
          break;
        }
        case 2: {
          TextPrinter_Print(STRING(ElfPage_GetDescStringID(g, e)), 17, 5);
          break;
        }
        case 3: {
          switch (MENU->step) {
            case 1:
            case 4:
            case 5: {
              // 次の段階に育てるか, 育ちきっていれば改造するのに要る E クリスタル
              steps = (u32)gElfBreedInfo[e].attr.raw << 29;
              growth = *(u32*)(gElfFlags + e) << 27;
              if ((steps >> 29) != (growth >> 30)) {
                cost = gElfEcCosts[gElfBreedInfo[e].costRow][(growth >> 30) + 1];
              } else {
                cost = gElfEcCosts[gElfBreedInfo[e].costRow][0];
              }
              TextPrinter_Print(STRING(STR_EC_NEEDED_OWNED), 17, 5);
              Menu_PrintNumber(cost, 20, 7);
              TextPrinter_Print(STRING(STR_SLASH), 21, 7);
              Menu_PrintNumber((ZERO_B4(z)->status).EC, 26, 7);
              TextPrinter_Print(STRING(STR_EC), 27, 7);
              TextPrinter_Print(STRING(ElfPage_GetDescStringID(g, e)), 17, 9);
              break;
            }
            case 2: {
              // 育てたあとどうなるか
              steps = (u32)gElfBreedInfo[e].attr.raw << 29;
              growth = *(u32*)(gElfFlags + e) << 27;
              if ((steps >> 29) != (growth >> 30)) {
                cost = gElfEcCosts[gElfBreedInfo[e].costRow][(growth >> 30) + 1];
                TextPrinter_Print(STRING(STR_ELF_UPGRADE_KIND(0)), 17, 9);
              } else {
                cost = gElfEcCosts[gElfBreedInfo[e].costRow][0];
                if (gElfBreedInfo[e].attr.bits.upgradeKind == ELF_UPGRADE_SWITCH) {
                  if (gElfFlags[e] & ELF_FLAG_UPGRADED) {
                    TextPrinter_Print(STRING(STR_ELF_UPGRADE_KIND(2)), 17, 9);
                  } else {
                    TextPrinter_Print(STRING(STR_ELF_UPGRADE_KIND(1)), 17, 9);
                  }
                } else {
                  TextPrinter_Print(STRING(STR_ELF_UPGRADE_KIND(3)), 17, 9);
                }
              }
              TextPrinter_Print(STRING(STR_EC_NEEDED_OWNED), 17, 5);
              Menu_PrintNumber(cost, 20, 7);
              TextPrinter_Print(STRING(STR_SLASH), 21, 7);
              Menu_PrintNumber((ZERO_B4(z)->status).EC, 26, 7);
              TextPrinter_Print(STRING(STR_EC), 27, 7);
              break;
            }
            case 3: {
              break;
            }
          }
          break;
        }
        case 4: {
          TextPrinter_Print(STRING(ElfPage_GetDescStringID(g, e)), 17, 5);
          break;
        }
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/ElfPage_PrintDescription.inc");
#endif
}

static void ElfPage_PrintBottomText(GameState* g) {
  Player* z = g->z2;
  StringID strId = 0;

  switch (g->mode[3]) {
    case 0: {
      if ((ZERO_B4(z)->status).playerGameMode != 1) {
        strId = STR_ELF_TOP_GUIDE;
      }
      break;
    }
    case 2: {
      strId = STR_ELF_TAB_GUIDE;
      break;
    }
    case 3: {
      switch (ELF_MENU->mode) {
        case 0:
        case 1: {
          strId = STR_ELF_SATELITE_GUIDE;
          break;
        }
        case 2: {
          strId = STR_ELF_LIST_GUIDE;
          break;
        }
        case 3: {
          if (MENU->step == 4) {
            strId = STR_NOT_ENOUGH_ECRYSTAL;
          } else if (MENU->step == 5) {
            strId = STR_CANNOT_UPGRADE_EQUIPPED;
          } else {
            strId = STR_ELF_UPGRADE_GUIDE;
          }
          break;
        }
        case 4: {
          break;
        }
      }
      break;
    }
  }
  if (strId != 0) {
    TextPrinter_Print(STRING(strId), 1, 18);
  }
}

static StringID ElfPage_GetDescStringID(GameState* g, u8 e) {
  Player* z = g->z2;

  if (gElfFlags[e] & ELF_FLAG_USED) {
    if ((ZERO_B4(z)->status).playerGameMode == GAMEMODE_ULTIMATE) {
      if (!CyberElf_IsPermanent(e)) {
        TextPrinter_Print(STRING(STR_ELF_MISSION_COMPLETE), 17, 13);
      }
    } else {
      TextPrinter_Print(STRING(STR_ELF_MISSION_COMPLETE), 17, 13);
    }
  }
  if (gElfBreedInfo[e].attr.bits.upgradeKind == ELF_UPGRADE_POWER && (gElfFlags[e] & ELF_FLAG_UPGRADED)) {
    if (e <= 0x1a) return STR_NURSE_ELF_UPGRADED_DESC(e);
    if (e <= 0x27) return STR_ANIMAL_ELF_UPGRADED_DESC(e);
  }
  return STR_CYBERELF_DESC(e);
}
