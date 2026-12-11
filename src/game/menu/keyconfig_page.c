#include "bg.h"
#include "game.h"
#include "game/menu.h"
#include "gfx.h"
#include "global.h"
#include "graphics/bg.h"
#include "input.h"
#include "palette.h"
#include "palette_animation.h"
#include "player.h"

static void KeyConfigPage_Init(GameState* g);
static void KeyConfigPage_Update(GameState* g);
static void KeyConfigPage_Slide(GameState* g);
static void KeyConfigPage_Exit(GameState* g);

const MenuLoopFunc gKeyConfigPageSteps[4] = {
    [MENU_PAGE_INIT] = KeyConfigPage_Init,
    [MENU_PAGE_UPDATE] = KeyConfigPage_Update,
    [MENU_PAGE_SLIDE] = KeyConfigPage_Slide,
    [MENU_PAGE_EXIT] = KeyConfigPage_Exit,
};

// 選んでいるボタン配置, 攻撃方式の項目を明るいパレット (5) で, ほかを暗いパレット (6) で出す
const u8 gKeyConfigOptionPals[3][3] = {
    {5, 6, 6},
    {6, 5, 6},
    {6, 6, 5},
};

// カーソルのある行に応じて, キー割り当ての 4 行のどれを明るいパレット (5) で出すか
const u8 gKeyConfigRowPals[6][4] = {
    {5, 5, 5, 5},
    {5, 6, 6, 6},
    {6, 5, 6, 6},
    {6, 6, 5, 6},
    {6, 6, 6, 5},
    {5, 5, 5, 5},
};

void Page_KeyConfig(GameState* g) {
  (gKeyConfigPageSteps[g->mode[2]])(g);
  return;
}

static void KeyConfigPage_DrawSettings(GameState* g, BgMapEntry* map);

// 0x080F5AD4
static void KeyConfigPage_Init(GameState* g) {
  KeyConfigMenuState* kc = &((g->scene).menu).kc;
  kc->y = 0;
  LoadGraphic(&gGraphic_MiscMenu, (void*)CHAR_BASE(1));
  LoadPalette(&gPalette_MiscMenu, 0);
  CpuFastCopy(BGMAP(BG_MISC_MENU), g->menuBgMap1, 960 * 2);
  KeyConfigPage_DrawSettings(g, g->menuBgMap1);
  StartPaletteAnimation(PANIM_67, 0);
  StepPaletteAnimation(PANIM_67);
  RemovePaletteAnimation(PANIM_67);
  StartPaletteAnimation(PANIM_68, 0);
  StartPaletteAnimation(PANIM_64, 0);
  kc->plttAnimID = PANIM_64;
  RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
  g->mode[2] = MENU_PAGE_SLIDE;
}

static void KeyConfigPage_Update(GameState* g) {
  InputBits old;
  u8 prev, skipTo;
  Player* z = g->z2;

  // キーの割り当ての行では L, R をページ送りに使わない
  if (((KEYCONFIG_MENU->y == 1) || (KEYCONFIG_MENU->y == 2) || (KEYCONFIG_MENU->y == 3) || (KEYCONFIG_MENU->y == 4)) || !Menu_TrySlidePage(g)) {
    prev = KEYCONFIG_MENU->y;
    // ボタン配置がカスタムでないときはキーの行を飛ばし, 下へ動いたら攻撃方式の行, 上へ動いたらボタン配置の行に移る
    skipTo = 0;
    if (gInput[0].pressed & DPAD_UP) {
      KEYCONFIG_MENU->y = (prev + 5) % 6;
      PlaySound(SE_CURSOR);
    }
    if (gInput[0].pressed & DPAD_DOWN) {
      KEYCONFIG_MENU->y = (KEYCONFIG_MENU->y + 1) % 6;
      skipTo = 5;
      PlaySound(SE_CURSOR);
    }

    switch (KEYCONFIG_MENU->y) {
      case 0: {
        if (gInput[0].pressed & DPAD_RIGHT) {
          (ZERO_B4(z)->status).keyConfig.btnMode = ((ZERO_B4(z)->status).keyConfig.btnMode + 1) % 3;
          PlaySound(SE_CURSOR);
        } else if (gInput[0].pressed & DPAD_LEFT) {
          (ZERO_B4(z)->status).keyConfig.btnMode = ((ZERO_B4(z)->status).keyConfig.btnMode + 2) % 3;
          PlaySound(SE_CURSOR);
        }
        if ((ZERO_B4(z)->status).keyConfig.btnMode == BTN_MODE_TYPE_A) {
          (ZERO_B4(z)->input).map.jump = A_BUTTON;
          (ZERO_B4(z)->input).map.dash = L_BUTTON;
          (ZERO_B4(z)->input).map.main = B_BUTTON;
          (ZERO_B4(z)->input).map.sub = R_BUTTON;
        } else if ((ZERO_B4(z)->status).keyConfig.btnMode == BTN_MODE_TYPE_B) {
          (ZERO_B4(z)->input).map.jump = A_BUTTON;
          (ZERO_B4(z)->input).map.dash = R_BUTTON;
          (ZERO_B4(z)->input).map.main = B_BUTTON;
          (ZERO_B4(z)->input).map.sub = L_BUTTON;
        } else {
          (ZERO_B4(z)->input).map.jump = (ZERO_B4(z)->status).keyConfig.keys.jump;
          (ZERO_B4(z)->input).map.dash = (ZERO_B4(z)->status).keyConfig.keys.dash;
          (ZERO_B4(z)->input).map.main = (ZERO_B4(z)->status).keyConfig.keys.main;
          (ZERO_B4(z)->input).map.sub = (ZERO_B4(z)->status).keyConfig.keys.sub;
        }
        break;
      }
      case 1: {
        if ((ZERO_B4(z)->status).keyConfig.btnMode == BTN_MODE_CUSTOM) {
          old = (ZERO_B4(z)->status).keyConfig.keys.main;
          if (gInput[0].pressed & A_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.main = A_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & B_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.main = B_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & R_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.main = R_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & L_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.main = L_BUTTON;
            PlaySound(SE_YES);
          }
          // 同じボタンが割り当てられていた行には, 元のボタンを回す
          if ((ZERO_B4(z)->status).keyConfig.keys.jump == (ZERO_B4(z)->status).keyConfig.keys.main) (ZERO_B4(z)->status).keyConfig.keys.jump = old;
          if ((ZERO_B4(z)->status).keyConfig.keys.dash == (ZERO_B4(z)->status).keyConfig.keys.main) (ZERO_B4(z)->status).keyConfig.keys.dash = old;
          if ((ZERO_B4(z)->status).keyConfig.keys.sub == (ZERO_B4(z)->status).keyConfig.keys.main) (ZERO_B4(z)->status).keyConfig.keys.sub = old;
          (ZERO_B4(z)->input).map.jump = (ZERO_B4(z)->status).keyConfig.keys.jump;
          (ZERO_B4(z)->input).map.dash = (ZERO_B4(z)->status).keyConfig.keys.dash;
          (ZERO_B4(z)->input).map.main = (ZERO_B4(z)->status).keyConfig.keys.main;
          (ZERO_B4(z)->input).map.sub = (ZERO_B4(z)->status).keyConfig.keys.sub;
        } else {
          KEYCONFIG_MENU->y = skipTo;
        }
        break;
      }
      case 2: {
        if ((ZERO_B4(z)->status).keyConfig.btnMode == BTN_MODE_CUSTOM) {
          old = (ZERO_B4(z)->status).keyConfig.keys.jump;
          if (gInput[0].pressed & A_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.jump = A_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & B_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.jump = B_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & R_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.jump = R_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & L_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.jump = L_BUTTON;
            PlaySound(SE_YES);
          }
          if ((ZERO_B4(z)->status).keyConfig.keys.dash == (ZERO_B4(z)->status).keyConfig.keys.jump) (ZERO_B4(z)->status).keyConfig.keys.dash = old;
          if ((ZERO_B4(z)->status).keyConfig.keys.main == (ZERO_B4(z)->status).keyConfig.keys.jump) (ZERO_B4(z)->status).keyConfig.keys.main = old;
          if ((ZERO_B4(z)->status).keyConfig.keys.sub == (ZERO_B4(z)->status).keyConfig.keys.jump) (ZERO_B4(z)->status).keyConfig.keys.sub = old;
          (ZERO_B4(z)->input).map.jump = (ZERO_B4(z)->status).keyConfig.keys.jump;
          (ZERO_B4(z)->input).map.dash = (ZERO_B4(z)->status).keyConfig.keys.dash;
          (ZERO_B4(z)->input).map.main = (ZERO_B4(z)->status).keyConfig.keys.main;
          (ZERO_B4(z)->input).map.sub = (ZERO_B4(z)->status).keyConfig.keys.sub;
        } else {
          KEYCONFIG_MENU->y = skipTo;
        }
        break;
      }
      case 3: {
        if ((ZERO_B4(z)->status).keyConfig.btnMode == BTN_MODE_CUSTOM) {
          old = (ZERO_B4(z)->status).keyConfig.keys.dash;
          if (gInput[0].pressed & A_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.dash = A_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & B_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.dash = B_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & R_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.dash = R_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & L_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.dash = L_BUTTON;
            PlaySound(SE_YES);
          }
          if ((ZERO_B4(z)->status).keyConfig.keys.jump == (ZERO_B4(z)->status).keyConfig.keys.dash) (ZERO_B4(z)->status).keyConfig.keys.jump = old;
          if ((ZERO_B4(z)->status).keyConfig.keys.main == (ZERO_B4(z)->status).keyConfig.keys.dash) (ZERO_B4(z)->status).keyConfig.keys.main = old;
          if ((ZERO_B4(z)->status).keyConfig.keys.sub == (ZERO_B4(z)->status).keyConfig.keys.dash) (ZERO_B4(z)->status).keyConfig.keys.sub = old;
          (ZERO_B4(z)->input).map.jump = (ZERO_B4(z)->status).keyConfig.keys.jump;
          (ZERO_B4(z)->input).map.dash = (ZERO_B4(z)->status).keyConfig.keys.dash;
          (ZERO_B4(z)->input).map.main = (ZERO_B4(z)->status).keyConfig.keys.main;
          (ZERO_B4(z)->input).map.sub = (ZERO_B4(z)->status).keyConfig.keys.sub;
        } else {
          KEYCONFIG_MENU->y = skipTo;
        }
        break;
      }
      case 4: {
        if ((ZERO_B4(z)->status).keyConfig.btnMode == BTN_MODE_CUSTOM) {
          old = (ZERO_B4(z)->status).keyConfig.keys.sub;
          if (gInput[0].pressed & A_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.sub = A_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & B_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.sub = B_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & R_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.sub = R_BUTTON;
            PlaySound(SE_YES);
          } else if (gInput[0].pressed & L_BUTTON) {
            (ZERO_B4(z)->status).keyConfig.keys.sub = L_BUTTON;
            PlaySound(SE_YES);
          }
          if ((ZERO_B4(z)->status).keyConfig.keys.jump == (ZERO_B4(z)->status).keyConfig.keys.sub) (ZERO_B4(z)->status).keyConfig.keys.jump = old;
          if ((ZERO_B4(z)->status).keyConfig.keys.dash == (ZERO_B4(z)->status).keyConfig.keys.sub) (ZERO_B4(z)->status).keyConfig.keys.dash = old;
          if ((ZERO_B4(z)->status).keyConfig.keys.main == (ZERO_B4(z)->status).keyConfig.keys.sub) (ZERO_B4(z)->status).keyConfig.keys.main = old;
          (ZERO_B4(z)->input).map.jump = (ZERO_B4(z)->status).keyConfig.keys.jump;
          (ZERO_B4(z)->input).map.dash = (ZERO_B4(z)->status).keyConfig.keys.dash;
          (ZERO_B4(z)->input).map.main = (ZERO_B4(z)->status).keyConfig.keys.main;
          (ZERO_B4(z)->input).map.sub = (ZERO_B4(z)->status).keyConfig.keys.sub;
        } else {
          KEYCONFIG_MENU->y = skipTo;
        }
        break;
      }
      case 5: {
        if (gInput[0].pressed & DPAD_RIGHT) {
          (ZERO_B4(z)->status).keyConfig.attackMode = ((ZERO_B4(z)->status).keyConfig.attackMode + 1) % 3;
          PlaySound(SE_CURSOR);
        } else if (gInput[0].pressed & DPAD_LEFT) {
          (ZERO_B4(z)->status).keyConfig.attackMode = ((ZERO_B4(z)->status).keyConfig.attackMode + 2) % 3;
          PlaySound(SE_CURSOR);
        }
        break;
      }
    }

    KeyConfigPage_DrawSettings(g, g->menuBgMap1);
    if (prev != KEYCONFIG_MENU->y) {
      if (KEYCONFIG_MENU->y == 5) {
        RemovePaletteAnimation(KEYCONFIG_MENU->plttAnimID);
        StartPaletteAnimation(PANIM_66, 0);
        StepPaletteAnimation(PANIM_66);
        RemovePaletteAnimation(PANIM_66);
        StartPaletteAnimation(PANIM_65, 0);
        KEYCONFIG_MENU->plttAnimID = PANIM_65;
      } else if (prev == 5) {
        RemovePaletteAnimation(KEYCONFIG_MENU->plttAnimID);
        StartPaletteAnimation(PANIM_67, 0);
        StepPaletteAnimation(PANIM_67);
        RemovePaletteAnimation(PANIM_67);
        StartPaletteAnimation(PANIM_64, 0);
        KEYCONFIG_MENU->plttAnimID = PANIM_64;
      }
    }
    StepPaletteAnimation(PANIM_68);
    StepPaletteAnimation(KEYCONFIG_MENU->plttAnimID);
    RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
  }
}

static void KeyConfigPage_Slide(GameState* g) {
  if (MENU->nextPage == MENU_ELF_PAGE) {
    SHADOW_BGHOFS(1) += 16;
  } else {
    SHADOW_BGHOFS(1) -= 16;
  }
  SHADOW_BGHOFS(1) &= 0x1FF;
  if ((SHADOW_BGHOFS(1) & 0xFF) == 0) {
    MENU->page = MENU->nextPage;
    g->mode[2] = MENU_PAGE_UPDATE;
    KeyConfigPage_Exit(g);
  }
}

static void KeyConfigPage_Exit(GameState* g) {
  KeyConfigMenuState* m;
  RemovePaletteAnimation(PANIM_68);

  m = &((g->scene).menu).kc;
  RemovePaletteAnimation(m->plttAnimID);
}

static void KeyConfigPage_PutButtonIcon(BgMapEntry* map, InputBits key, u16 pos, u8 pal) {
  switch (key) {
    case A_BUTTON: {
      map[pos] = (pal << 12) | 0xA1;
      break;
    }
    case B_BUTTON: {
      map[pos] = (pal << 12) | 0xA2;
      break;
    }
    case L_BUTTON: {
      map[pos] = (pal << 12) | 0xA4;
      break;
    }
    case R_BUTTON: {
      map[pos] = (pal << 12) | 0xA5;
      break;
    }
  }
  if (pos < 320) {
    map[pos + 1] = (pal << 12) | 0xCF;
    map[pos + 2] = (pal << 12) | 0xD0;
    map[pos + 3] = (pal << 12) | 0xD1;
    map[pos + 4] = (pal << 12) | 0xD2;
  }
}

// 0x080F614C
// キーコンフィグ画面の BG マップに, 今のボタン配置, 攻撃方式, キー割り当てを描き込む
// 残差は表 (gKeyConfigRowPals, gKeyConfigOptionPals) と 0xFFF を関数の先頭で一度だけレジスタに置くか (原典は GCSE で持ち上げ, こちらは使う所で読む), 手前の関数をすべて C にしても変わらないので §10 の影響ではない
// Tier A (キー割り当てと attackMode をポインタ変数にして 1 つ目のループの後で代入, btnMode をポインタ / 式) は試済
NON_MATCH static void KeyConfigPage_DrawSettings(GameState* g, BgMapEntry* map) {
#ifdef NONMATCHING_C
  u8 i;
  u8 *btnMode, *atkMode;
  InputBits *main, *jump, *dash, *sub;
  Player* z = g->z2;

  btnMode = &(ZERO_B4(z)->status).keyConfig.btnMode;

  for (i = 0; i < 5; i++) {
    map[3 * 32 + 6 + i] = (map[3 * 32 + 6 + i] & 0xFFF) | (gKeyConfigOptionPals[*btnMode][0] << 12);
  }
  atkMode = &(ZERO_B4(z)->status).keyConfig.attackMode;
  main = &(ZERO_B4(z)->input).map.main;
  jump = &(ZERO_B4(z)->input).map.jump;
  dash = &(ZERO_B4(z)->input).map.dash;
  sub = &(ZERO_B4(z)->input).map.sub;
  for (i = 0; i < 5; i++) {
    map[3 * 32 + 13 + i] = (map[3 * 32 + 13 + i] & 0xFFF) | (gKeyConfigOptionPals[*btnMode][1] << 12);
  }
  for (i = 0; i < 4; i++) {
    map[3 * 32 + 20 + i] = (map[3 * 32 + 20 + i] & 0xFFF) | (gKeyConfigOptionPals[*btnMode][2] << 12);
  }
  for (i = 0; i < 5; i++) {
    map[12 * 32 + 5 + i] = (map[12 * 32 + 5 + i] & 0xFFF) | (gKeyConfigOptionPals[*atkMode][0] << 12);
  }
  for (i = 0; i < 5; i++) {
    map[12 * 32 + 12 + i] = (map[12 * 32 + 12 + i] & 0xFFF) | (gKeyConfigOptionPals[*atkMode][1] << 12);
  }
  for (i = 0; i < 5; i++) {
    map[12 * 32 + 19 + i] = (map[12 * 32 + 19 + i] & 0xFFF) | (gKeyConfigOptionPals[*atkMode][2] << 12);
  }

  KeyConfigPage_PutButtonIcon(map, *main, 5 * 32 + 19, gKeyConfigRowPals[((g->scene).menu).kc.y][0]);
  KeyConfigPage_PutButtonIcon(map, *jump, 6 * 32 + 19, gKeyConfigRowPals[((g->scene).menu).kc.y][1]);
  KeyConfigPage_PutButtonIcon(map, *dash, 7 * 32 + 19, gKeyConfigRowPals[((g->scene).menu).kc.y][2]);
  KeyConfigPage_PutButtonIcon(map, *sub, 8 * 32 + 19, gKeyConfigRowPals[((g->scene).menu).kc.y][3]);

  if (*atkMode == 0) {
    KeyConfigPage_PutButtonIcon(map, *main, 14 * 32 + 8, 5);
    KeyConfigPage_PutButtonIcon(map, *sub, 15 * 32 + 6, 5);
    map[15 * 32 + 7] = BGMAP_PAL(5) | 0xB9;
    KeyConfigPage_PutButtonIcon(map, *main, 15 * 32 + 8, 5);
    map[15 * 32 + 15] = BGMAP_PAL(5) | 0xC8;
    map[15 * 32 + 16] = BGMAP_PAL(5) | 0xC9;
    map[15 * 32 + 17] = BGMAP_PAL(5) | 0xCA;
    map[15 * 32 + 18] = BGMAP_PAL(5) | 0xCB;
    map[15 * 32 + 19] = BGMAP_PAL(5) | 0xCC;
    map[15 * 32 + 20] = BGMAP_PAL(5) | 0xCD;
    map[15 * 32 + 21] = BGMAP_PAL(5) | 0xCE;
    map[15 * 32 + 22] = BGMAP_PAL(5) | 0xA0;
    map[15 * 32 + 23] = BGMAP_PAL(5) | 0xA0;
    map[15 * 32 + 24] = BGMAP_PAL(5) | 0xA0;
  } else if (*atkMode == 1) {
    KeyConfigPage_PutButtonIcon(map, *main, 14 * 32 + 8, 5);
    map[15 * 32 + 6] = BGMAP_PAL(5) | 0xA0;
    map[15 * 32 + 7] = BGMAP_PAL(5) | 0xA0;
    KeyConfigPage_PutButtonIcon(map, *sub, 15 * 32 + 8, 5);
    map[15 * 32 + 15] = BGMAP_PAL(5) | 0xC8;
    map[15 * 32 + 16] = BGMAP_PAL(5) | 0xC9;
    map[15 * 32 + 17] = BGMAP_PAL(5) | 0xCA;
    map[15 * 32 + 18] = BGMAP_PAL(5) | 0xCB;
    map[15 * 32 + 19] = BGMAP_PAL(5) | 0xCC;
    map[15 * 32 + 20] = BGMAP_PAL(5) | 0xCD;
    map[15 * 32 + 21] = BGMAP_PAL(5) | 0xCE;
    map[15 * 32 + 22] = BGMAP_PAL(5) | 0xA0;
    map[15 * 32 + 23] = BGMAP_PAL(5) | 0xA0;
    map[15 * 32 + 24] = BGMAP_PAL(5) | 0xA0;
  } else {
    KeyConfigPage_PutButtonIcon(map, *main, 14 * 32 + 8, 5);
    map[15 * 32 + 6] = BGMAP_PAL(5) | 0xA0;
    map[15 * 32 + 7] = BGMAP_PAL(5) | 0xA0;
    KeyConfigPage_PutButtonIcon(map, *sub, 15 * 32 + 8, 5);
    map[15 * 32 + 15] = BGMAP_PAL(5) | 0xC0;
    map[15 * 32 + 16] = BGMAP_PAL(5) | 0xC1;
    map[15 * 32 + 17] = BGMAP_PAL(5) | 0xC2;
    map[15 * 32 + 18] = BGMAP_PAL(5) | 0xBA;
    map[15 * 32 + 19] = BGMAP_PAL(5) | 0xBB;
    map[15 * 32 + 20] = BGMAP_PAL(5) | 0xBC;
    map[15 * 32 + 21] = BGMAP_PAL(5) | 0xB5;
    map[15 * 32 + 22] = BGMAP_PAL(5) | 0xB6;
    map[15 * 32 + 23] = BGMAP_PAL(5) | 0xB7;
    map[15 * 32 + 24] = BGMAP_PAL(5) | 0xB8;
  }
#else
  INCFUNC("asm/func/KeyConfigPage_DrawSettings.inc");
#endif
}
