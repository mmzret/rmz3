#include "game/disk_analysis.h"

#include "bg.h"
#include "blend.h"
#include "camera.h"
#include "constants/bg.h"
#include "constants/diskno.h"
#include "constants/sprite.h"
#include "cyberelf_collection.h"
#include "entity.h"
#include "entity_system.h"
#include "game.h"
#include "game/menu.h"
#include "game/play.h"
#include "gfx.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/object.h"
#include "messages.h"
#include "palette.h"
#include "palette_animation.h"
#include "player.h"
#include "player_status.h"
#include "quake.h"
#include "stagerun.h"
#include "text.h"
#include "vm.h"
#include "widget.h"
#include "widget/cursor_square.h"
#include "widget/cursor_triangle.h"
#include "widget/disk_content.h"
#include "widget/disk_modal_border.h"
#include "window.h"
#include "world.h"

// "シークレットディスクのカイセキ"のシーン

#define DISK_COUNT 180

typedef void (*DiskLoopFunc)(GameState*);

// ディスク一覧の 1 枚は 2x2 タイル, 値は BG マップの値 (パレット 8 か 3 とタイル番号), 右と下のタイルは +1, +32
#define DISK_LIST_TOP_LEFT (3 * 32 + 3)           // 一覧の左上の 1 枚の左上のタイルの位置
#define DISK_TILE_EMPTY (BGMAP_PAL(3) | 0x1A2)    // まだ集めていない, 4 マスとも同じ空き枠のタイル
#define DISK_TILE_FOUND (BGMAP_PAL(8) | 0xEB)     // 集めたがまだ解析していない
#define DISK_TILE_ANALYZED (BGMAP_PAL(8) | 0xED)  // 解析済み

// ディスクごとの中身の絵の出し方
typedef struct DiskContentLayout {
  MotionID motion;  // 0x00, 中身の絵 (CreateDiskContent に渡す)
  s8 offsetX;       // 0x02, 絵の位置, モーダル枠の中心 (64, 80) からこの分だけ左上に置く
  s8 offsetY;       // 0x03
  bool8 isChara;    // 0x04, CreateDiskContent の isChara
  u8 modalWidth;    // 0x05, モーダル枠の幅, 開け閉めのときは 1 フレームにこの 1/16 ずつ変わる
  u8 modalHeight;   // 0x06, モーダル枠の高さ
  u8 palSlot;       // 0x07, CreateDiskContent の palSlot
} DiskContentLayout;
static_assert(sizeof(DiskContentLayout) == 8);

static const DiskContentLayout sDiskContentLayouts[DISK_COUNT];
static const u16 sDiskECrystalAmounts[16];

StageDiskManager gStageDiskManager;  // 0x0203DC50

void ViewCenter_Init(ViewCenter* p, Coords32* pos, u32 _, void* nullVal);
void SecretDisk_ClearStageDisks(void);

static const DiskLoopFunc sDiskAnalysisSteps[5];
static const DiskLoopFunc sDiskAnalysisPhases[3];

static void DiskAnalysis_Init(GameState*);
static void DiskAnalysis_FadeIn(GameState*);
static void DiskAnalysis_Update(GameState*);
static void DiskAnalysis_FadeOut(GameState*);
static void DiskAnalysis_Exit(GameState*);

static void DiskAnalysis_UpdateUI(GameState*);

void Scene_DiskAnalysis(GameState* g) {
  sDiskAnalysisSteps[g->mode[1]](g);
  DiskAnalysis_UpdateUI(g);
}

static void DiskAnalysis_InitUI(GameState*);
static void DiskAnalysis_DrawDiskList(GameState*);

// ディスク解析画面を作る, BG とオブジェクトの絵を読み, カーソルとモーダル枠を出してフェードインを始める
static void DiskAnalysis_Init(GameState* g) {
  u8 i;
  g->frames = 0;
  DEX_STATE(g)->selected = 0;
  DEX_STATE(g)->topRow = 0;
  DEX_STATE(g)->exiting = FALSE;
  DEX_STATE(g)->modalHalfWidth = 0;
  DEX_STATE(g)->modalHalfHeight = 0;
  DEX_STATE(g)->backdrop[0] = 0;
  DEX_STATE(g)->backdrop[1] = 0;
  DEX_STATE(g)->backdrop[2] = 0;
  DiskAnalysis_InitUI(g);

  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  gVideoRegBuffer.dispcnt |= DISPCNT_OBJ_ON | DISPCNT_BG1_ON | DISPCNT_BG0_ON;
  SHADOW_BGCNT(1) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(2) | BGCNT_TXT512x256;
  SET_SHADOW_BGOFS(1, 0, 0);
  gBlendRegBuffer.bldcnt = BLDCNT_TGT1_OBJ | BLDCNT_TGT2_BD;

  // 一覧の枠と, 改造カードで選んだ色のディスクのタイル
  LoadGraphic(BG_GRAPHIC(BG_MISC_MENU), (void*)CHAR_BASE(1));
  LoadPalette(BG_PALETTE(BG_MISC_MENU), 0);
  Menu_CopyBgMap(g->menuBgMap1, SELF_REL_PTR(&gBgMapOffsets[BG_SECRET_DISK]), 0, 0);
  if (gSystemSaveData.disk == 1) {
    LoadGraphic(BG_GRAPHIC(BG_DISK_BLUE), (void*)CHAR_BASE(1));
    LoadPalette(BG_PALETTE(BG_DISK_BLUE), 0);
  } else if (gSystemSaveData.disk == 2) {
    LoadGraphic(BG_GRAPHIC(BG_DISK_RED), (void*)CHAR_BASE(1));
    LoadPalette(BG_PALETTE(BG_DISK_RED), 0);
  }
  DiskAnalysis_DrawDiskList(g);

  LOAD_OBJECT_GRAPHIC(OM014_CHIPICON);
  LOAD_OBJECT_GRAPHIC(OM083_ELF_MENU_ICON);
  CreateTriangleCursor(g, TRIANGLE_CURSOR_DISK_UP);
  CreateTriangleCursor(g, TRIANGLE_CURSOR_DISK_DOWN);
  CreateDiskModalBorder(g, DISK_MODAL_BORDER_TOP_LEFT);
  CreateDiskModalBorder(g, DISK_MODAL_BORDER_TOP_RIGHT);
  CreateDiskModalBorder(g, DISK_MODAL_BORDER_BOTTOM_LEFT);
  CreateDiskModalBorder(g, DISK_MODAL_BORDER_BOTTOM_RIGHT);
  StartPaletteAnimation(PANIM_64, 0);

  // 一覧の色 (パレット 8) を, ディスクを開いて暗くしたあとに戻せるようにパレット 9 に取っておく
  for (i = 0; i < 16; i++) {
    (&gPaletteManager.buf[9 * 16])[i] = (&gPaletteManager.buf[8 * 16])[i];
  }
  RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
  g->mode[1] = 1;
  DiskAnalysis_FadeIn(g);
}

static void DiskAnalysis_FadeIn(GameState* g) {
  g->frames++;
  if (g->frames >= 16) {
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
    g->mode[1] = 2;
    DiskAnalysis_Update(g);
  } else {
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;
  }
}

static void DiskAnalysis_PrintThreeDigits(u16 n, u8 x, u8 y);

// 毎フレームの処理, 今の段 (Phase0..2) を進め, 右側に選んだディスクの説明を書き, 開いている間は WIN0 でモーダル枠の中を背景色にする
// 命令数は一致, 残差はレジスタの割り当て (原典は g が sb, StringOfsTable が r7, gStringData が r8, 桁数が r6) と, チップとファイルの説明で原典は 700 を先にレジスタに置いてから selected を読み直して足すこと
// 試済: 選んだ番号のローカル (外すと命令数が一致), 桁数を数える for を while に, digits = 0 を表示のあとに (形は原典どおりだが割り当てがさらにずれる), チップとファイルの分岐をまとめる, 起点を変数に置く, 未: Tier C の宣言順
NON_MATCH static void DiskAnalysis_Update(GameState* g) {
#ifdef NONMATCHING_C
  u8* disks;
  DEX_STATE(g)->redrawList = FALSE;
  sDiskAnalysisPhases[g->mode[2]](g);
  if (gInput[0].pressed & START_BUTTON) {
    g->mode[1] = 3;
  }

  // 右側の説明
  TextPrinter_Print(STRING(STR_DISK_NO_LABEL), 17, 1);
  DiskAnalysis_PrintThreeDigits(DEX_STATE(g)->selected + 1, 22, 1);
  disks = gStageDiskManager.disk;
  if (IS_DISK_UNLOCKED(disks, DEX_STATE(g)->selected)) {
    if (IS_DISK_ANALYZED(disks, DEX_STATE(g)->selected)) {
      if (DEX_STATE(g)->selected <= DISK_ULTIMA_FOOT - 1) {
        TextPrinter_Print(STRING(STR_DISK_CHIP_FILE_DESC(DEX_STATE(g)->selected)), 17, 4);
      } else if (DEX_STATE(g)->selected <= DISK_FILE_N - 1) {
        TextPrinter_Print(STRING(STR_DISK_CHIP_FILE_DESC(DEX_STATE(g)->selected)), 17, 4);
      } else if (DEX_STATE(g)->selected <= DISK_ELF_AWARNE - 1) {
        u32 name = STR_CYBERELF_NAME(DEX_STATE(g)->selected - (DISK_ELF_MARTINA - 1));
        TextPrinter_Print(STRING(STR_DISK_ELF_FOUND), 17, 4);
        TextPrinter_Print(STRING(name), 17, 6);
        TextPrinter_Print(STRING(STR_DISK_ELF_FOUND_SUFFIX), String_GetLength((char*)STRING(name)) + 17, 6);
        TextPrinter_Print(STRING(STR_DISK_ELF_FOUND_END), 17, 8);
      } else if (DEX_STATE(g)->selected <= DISK_110_100EC - 1) {
        u16 digits = 0;
        u16 n;
        TextPrinter_Print(STRING(STR_DISK_CRYSTAL_FOUND), 17, 4);
        n = sDiskECrystalAmounts[DEX_STATE(g)->selected - (DISK_095_80EC - 1)];
        while (n != 0) {
          n /= 10;
          digits++;
        }
        Menu_PrintNumber(sDiskECrystalAmounts[DEX_STATE(g)->selected - (DISK_095_80EC - 1)], digits + 17, 6);
        TextPrinter_Print(STRING(STR_DISK_CRYSTAL_FOUND_SUFFIX), digits + 18, 6);
        TextPrinter_Print(STRING(STR_DISK_CRYSTAL_FOUND_END), 17, 8);
      } else {
        TextPrinter_Print(STRING(STR_DISK_DATA_DESC(DEX_STATE(g)->selected)), 17, 4);
      }
      TextPrinter_Print(STRING(STR_DISK_ANALYSIS_EXIT), 1, 18);
    } else {
      TextPrinter_Print(STRING(STR_DISK_NOT_ANALYZED), 17, 4);
      TextPrinter_Print(STRING(STR_DISK_ANALYSIS_GUIDE), 1, 18);
    }
  } else {
    TextPrinter_Print(STRING(STR_DISK_ANALYSIS_EXIT), 1, 18);
  }

  // ディスクを開いている間は, WIN0 でモーダル枠の中だけ背景色にする
  if (DEX_STATE(g)->modalHalfWidth != 0) {
    gPaletteManager.buf[0] = (DEX_STATE(g)->backdrop[2] << 10) | (DEX_STATE(g)->backdrop[1] << 5) | DEX_STATE(g)->backdrop[0];
    gWindowRegBuffer.dispcnt |= DISPCNT_WIN0_ON;
    gWindowRegBuffer.winin[0] = WININ_WIN0_OBJ;
    gWindowRegBuffer.winin[2] |= WINOUT_WIN01_BG0 | WINOUT_WIN01_BG1;
    gWindowRegBuffer.winH.half[0] = WIN_RANGE2(64 - DEX_STATE(g)->modalHalfWidth, (64 + DEX_STATE(g)->modalHalfWidth) & 0xFF);
    gWindowRegBuffer.winV.half[0] = WIN_RANGE2(80 - DEX_STATE(g)->modalHalfHeight, (80 + DEX_STATE(g)->modalHalfHeight) & 0xFF);
  } else {
    gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN0_ON;
    DEX_STATE(g)->backdrop[2] = DEX_STATE(g)->backdrop[1] = DEX_STATE(g)->backdrop[0] = 0;
  }
  StepPaletteAnimation(PANIM_64);
  if (DEX_STATE(g)->redrawList) {
    DiskAnalysis_DrawDiskList(g);
  }
#else
  INCFUNC("asm/func/DiskAnalysis_Update.inc");
#endif
}

static void DiskAnalysis_FadeOut(GameState* g) {
  g->frames--;
  if (g->frames == 0) {
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_BLACK;
    g->mode[1] = 4;
    DiskAnalysis_Exit(g);
  } else {
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;
  }
}

static void DiskAnalysis_Exit(GameState* g) {
  RemovePaletteAnimation(PANIM_64);
  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN0_ON;
  gPaletteManager.buf[0] = 0;
  DEX_STATE(g)->exiting = TRUE;
  SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 3, 5));
}

static void DiskAnalysis_InitUI(GameState* g) {
  Coords32* pos = &g->unk_0dc4;
  pos->x = PIXEL(DISPLAY_WIDTH / 2), pos->y = PIXEL(DISPLAY_HEIGHT / 2);
  ViewCenter_Init(&g->viewCenterUI, pos, 0, 0);
  Renderer_Init(&g->rendererUI);
  Renderer_SetViewCenter(&g->rendererUI, &g->viewCenterUI);
  InitWidgetHeader(&g->entityHeaders[ENTITY_WIDGET], gWidgets, ARRAY_COUNT(gWidgets));
}

static void DiskAnalysis_UpdateUI(GameState* g) {
  g->unk_0dc4.x = PIXEL(SHADOW_BGHOFS(1) & 0x1FF) + PIXEL(DISPLAY_WIDTH / 2);
  Renderer_Clear(&g->rendererUI);
  UpdateEntities(gWidgetHeaderPtr);
  DrawEntity(gWidgetHeaderPtr, &g->rendererUI);
  Renderer_Flush(&g->rendererUI);
}

// 一覧に見えている 30 枚 (6 行, 1 行 5 枚) のディスクを, 集めたか解析したかに応じたタイルで描いて BG1 に送る
static void DiskAnalysis_DrawDiskList(GameState* g) {
  BgMapEntry* map = g->menuBgMap1;
  u8 i;
  for (i = 0; i < 30; i++) {
    u8* disks = gStageDiskManager.disk;
    s32 id = DEX_STATE(g)->topRow * 5 + i;
    // IS_DISK_UNLOCKED / IS_DISK_ANALYZED を使うと定数 1 と表の読み込みがループの外に出て一致しない, 原典の書き方はまだ分からない
    if (((disks[id >> 2] & 0x0F) >> (id & 3)) & 1) {
      if ((disks[id >> 2] >> ((id & 3) + 4)) & 1) {
        u8 y = i / 5;
        u8 x = i % 5;
        u32 ofs = y * 64 + x * 2;
        map[ofs + DISK_LIST_TOP_LEFT] = DISK_TILE_ANALYZED;
        map[ofs + DISK_LIST_TOP_LEFT + 1] = DISK_TILE_ANALYZED + 1;
        map[ofs + DISK_LIST_TOP_LEFT + 32] = DISK_TILE_ANALYZED + 32;
        map[ofs + DISK_LIST_TOP_LEFT + 33] = DISK_TILE_ANALYZED + 33;
      } else {
        u8 y = i / 5;
        u8 x = i % 5;
        u32 ofs = y * 64 + x * 2;
        map[ofs + DISK_LIST_TOP_LEFT] = DISK_TILE_FOUND;
        map[ofs + DISK_LIST_TOP_LEFT + 1] = DISK_TILE_FOUND + 1;
        map[ofs + DISK_LIST_TOP_LEFT + 32] = DISK_TILE_FOUND + 32;
        map[ofs + DISK_LIST_TOP_LEFT + 33] = DISK_TILE_FOUND + 33;
      }
    } else {
      u8 y = i / 5;
      u8 x = i % 5;
      u32 ofs = y * 64 + x * 2;
      map[ofs + DISK_LIST_TOP_LEFT] = DISK_TILE_EMPTY;
      map[ofs + DISK_LIST_TOP_LEFT + 1] = DISK_TILE_EMPTY;
      map[ofs + DISK_LIST_TOP_LEFT + 32] = DISK_TILE_EMPTY;
      map[ofs + DISK_LIST_TOP_LEFT + 33] = DISK_TILE_EMPTY;
    }
  }
  RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
}

// ディスク一覧で十字キーで選ぶディスクを動かし, A で集めたディスクを開き (Phase1 へ), B で画面を閉じる
static void DiskAnalysis_Phase0(GameState* g) {
  if (g->mode[3] == 0) {
    DiskDexState* m = DEX_STATE(g);
    m->redrawList = TRUE;
    m->cursor = (SquareCursorWidget*)CreateSquareCursor(g, FALSE, 0);
    m->cursor->px = (m->selected % 5) * 16 + 24;
    m->cursor->py = ((m->selected / 5) - m->topRow) * 16 + 24;
    g->mode[3]++;
  } else {
    u8 prev = DEX_STATE(g)->selected;
    if (gInput[0].repeat & DPAD_LEFT) {
      if (prev != 0) DEX_STATE(g)->selected = prev - 1;
    } else if (gInput[0].repeat & DPAD_RIGHT) {
      if (prev < DISK_COUNT - 1) DEX_STATE(g)->selected = prev + 1;
    } else if (gInput[0].repeat & DPAD_UP) {
      if (prev >= 5) DEX_STATE(g)->selected = prev - 5;
    } else if (gInput[0].repeat & DPAD_DOWN) {
      if (prev < DISK_COUNT - 5) DEX_STATE(g)->selected = prev + 5;
    }
    if (prev != DEX_STATE(g)->selected) PlaySound(SE_CURSOR);

    // カーソルが見えている 6 行から出たら表示する行をずらす
    if (DEX_STATE(g)->topRow > DEX_STATE(g)->selected / 5) {
      DEX_STATE(g)->topRow = DEX_STATE(g)->selected / 5;
      DEX_STATE(g)->redrawList = TRUE;
    } else if (DEX_STATE(g)->topRow < DEX_STATE(g)->selected / 5 - 5) {
      DEX_STATE(g)->topRow = DEX_STATE(g)->selected / 5 - 5;
      DEX_STATE(g)->redrawList = TRUE;
    }
    DEX_STATE(g)->cursor->px = (DEX_STATE(g)->selected % 5) * 16 + 24;
    DEX_STATE(g)->cursor->py = ((DEX_STATE(g)->selected / 5) - DEX_STATE(g)->topRow) * 16 + 24;

    if (gInput[0].pressed & A_BUTTON) {
      if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DEX_STATE(g)->selected)) {
        DEX_STATE(g)->cursor->dead = TRUE;
        g->mode[2] = 1, g->mode[3] = 0;
      } else {
        PlaySound(SE_NOT_ALLOWED);
      }
    } else if (gInput[0].pressed & B_BUTTON) {
      g->mode[1] = 3;
    }
  }
}

// 選んだディスクを開く, 中身を手に入れて一覧を暗くし, モーダル枠を広げて中身を出す, A か B で閉じる (Phase2 へ)
static void DiskAnalysis_Phase1(GameState* g) {
  u16 i;
  if (g->mode[3] == 0) {
    if (IS_DISK_ANALYZED(gStageDiskManager.disk, DEX_STATE(g)->selected)) {
      PlaySound(SE_YES);
    } else {
      PlaySound(SE_ANALYSIS);
    }
    SecretDisk_Open(g, DEX_STATE(g)->selected, FALSE);

    // エルフのディスクは, 開いている間の背景をエルフの種類ごとの色にする
    if (DEX_STATE(g)->selected >= DISK_ELF_MARTINA - 1) {
      if (DEX_STATE(g)->selected <= DISK_ELF_SLOPPE - 1) {
        DEX_STATE(g)->backdrop[0] = 19, DEX_STATE(g)->backdrop[1] = 2, DEX_STATE(g)->backdrop[2] = 9;
      } else if (DEX_STATE(g)->selected <= DISK_ELF_ARCHIL - 1) {
        DEX_STATE(g)->backdrop[0] = 2, DEX_STATE(g)->backdrop[1] = 17, DEX_STATE(g)->backdrop[2] = 7;
      } else if (DEX_STATE(g)->selected <= DISK_ELF_AWARNE - 1) {
        DEX_STATE(g)->backdrop[0] = 8, DEX_STATE(g)->backdrop[1] = 11, DEX_STATE(g)->backdrop[2] = 22;
      } else {
        DEX_STATE(g)->backdrop[0] = DEX_STATE(g)->backdrop[1] = DEX_STATE(g)->backdrop[2] = 0;
      }
    } else {
      DEX_STATE(g)->backdrop[0] = DEX_STATE(g)->backdrop[1] = DEX_STATE(g)->backdrop[2] = 0;
    }
    DEX_STATE(g)->redrawList = TRUE;
    g->mode[3]++;
  }

  // 一覧の色 (パレット 8) を, 取っておいた元の色 (パレット 9) の半分の明るさまで 1 段ずつ暗くする
  for (i = 2; i < 16; i++) {
    u16 c = (&gPaletteManager.buf[8 * 16])[i];
    u16 base = (&gPaletteManager.buf[9 * 16])[i];
    u8 r, gr, b;
    r = c & 0x1F;
    if (r > (base & 0x1F) >> 1) r--;
    gr = (c >> 5) & 0x1F;
    if (gr > ((base >> 5) & 0x1F) >> 1) gr--;
    b = (c >> 10) & 0x1F;
    if (b > ((base >> 10) & 0x1F) >> 1) b--;
    (&gPaletteManager.buf[8 * 16])[i] = (b << 10) | (gr << 5) | r;
  }

  // 中身の絵があるディスクは, モーダル枠を 1 フレームに 1/16 ずつ広げ, 広げ切ったら中身を出す
  if (sDiskContentLayouts[DEX_STATE(g)->selected].motion != 0) {
    if (DEX_STATE(g)->modalHalfWidth < sDiskContentLayouts[DEX_STATE(g)->selected].modalWidth >> 1) {
      DEX_STATE(g)->modalHalfWidth += sDiskContentLayouts[DEX_STATE(g)->selected].modalWidth >> 4;
      DEX_STATE(g)->modalHalfHeight += sDiskContentLayouts[DEX_STATE(g)->selected].modalHeight >> 4;
      if (DEX_STATE(g)->modalHalfWidth > sDiskContentLayouts[DEX_STATE(g)->selected].modalWidth >> 1) {
        DEX_STATE(g)->modalHalfWidth = sDiskContentLayouts[DEX_STATE(g)->selected].modalWidth >> 1;
      }
      if (DEX_STATE(g)->modalHalfHeight > sDiskContentLayouts[DEX_STATE(g)->selected].modalHeight >> 1) {
        DEX_STATE(g)->modalHalfHeight = sDiskContentLayouts[DEX_STATE(g)->selected].modalHeight >> 1;
      }
    } else {
      DEX_STATE(g)->modalHalfWidth = sDiskContentLayouts[DEX_STATE(g)->selected].modalWidth >> 1;
      DEX_STATE(g)->modalHalfHeight = sDiskContentLayouts[DEX_STATE(g)->selected].modalHeight >> 1;
      if (g->mode[3] == 1) {
        DiskIDu8 id = DEX_STATE(g)->selected;
        CreateDiskContent(g, id, sDiskContentLayouts[id].isChara, sDiskContentLayouts[id].motion, PIXEL(64 - sDiskContentLayouts[id].offsetX), PIXEL(80 - sDiskContentLayouts[DEX_STATE(g)->selected].offsetY), sDiskContentLayouts[DEX_STATE(g)->selected].palSlot);
        g->mode[3]++;
      }
    }
  }
  if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) {
    PlaySound(SE_NO);
    g->mode[2]++;
  }
}

// B ボタンで閉じるとき, モーダル枠を 1 フレームに 1/16 ずつ縮める
static void DiskAnalysis_Phase2(GameState* g) {
  DiskDexState* m = DEX_STATE(g);
  u8 i;
  if (m->modalHalfWidth != 0) {
    if (m->modalHalfWidth - (sDiskContentLayouts[m->selected].modalWidth >> 4) > 0) {
      m->modalHalfWidth -= sDiskContentLayouts[m->selected].modalWidth >> 4;
      if (m->modalHalfHeight - (sDiskContentLayouts[m->selected].modalHeight >> 4) > 0) {
        m->modalHalfHeight -= sDiskContentLayouts[m->selected].modalHeight >> 4;
      } else {
        m->modalHalfHeight = 0;
      }
    } else {
      // 閉じ切ったら一覧に戻り, 暗くしていた一覧の色 (パレット 8) を取っておいた元の色 (パレット 9) に戻す
      m->modalHalfWidth = 0, m->modalHalfHeight = 0;
      g->mode[2] = 0, g->mode[3] = 0;
      for (i = 2; i < 16; i++) {
        (&gPaletteManager.buf[8 * 16])[i] = (&gPaletteManager.buf[9 * 16])[i];
      }
    }
  } else {
    m->modalHalfWidth = 0, m->modalHalfHeight = 0;
    g->mode[2] = 0, g->mode[3] = 0;
    for (i = 2; i < 16; i++) {
      (&gPaletteManager.buf[8 * 16])[i] = (&gPaletteManager.buf[9 * 16])[i];
    }
  }
}

static void DiskAnalysis_PrintThreeDigits(u16 n, u8 x, u8 y) {
  u8 i;
  for (i = 0; i < 3; i++) {
    u32 digit = n % 10;
    TextPrinter_Print(gStrNumber(digit), x - i, y);
    n /= 10;
  }
}

/**
 * @brief シークレットディスクを開ける処理
 * @param id ディスクID (0..179, ディスクNo - 1)
 * @param isResult どの場面か, 0(セルヴォの解析) or 1(リザルト画面)
 * @return 手に入れたものを知らせるメッセージ (MSG_DISK_CHIP, MSG_DISK_ITEM), 開けられないか何も入っていなければ 0
 * @note 0x080F8A84
 */
// 残差は E クリスタルの量を表から引くところの r0/r1 の入れ替えだけ (原典は表の先頭が r1, 添字と和が r0), 命令数は一致
// 試済: 戻り値を case ごとに return, チップの switch を if (id <= 5) の中に入れる (これで並びは一致), 表を *(sDiskECrystalAmounts + i) で引く, 未: Tier C の宣言順やローカル変数
NON_MATCH u16 SecretDisk_Open(GameState* g, DiskIDu8 id, bool8 isResult) {
#ifdef NONMATCHING_C
  Player* z = g->z2;

  // リザルト画面ではファイルのディスクは開けない
  if (isResult && ((id >= DISK_FILE_A - 1 && id <= DISK_FILE_N - 1) || id > DISK_110_100EC - 1)) {
    return 0;
  }
  if (IS_DISK_ANALYZED(gStageDiskManager.disk, id)) {
    return 0;
  }
  SET_DISK_ANALYZED(gStageDiskManager.disk, id);

  // チップのディスク
  if (id <= DISK_ULTIMA_FOOT - 1) {
    switch (id) {
      case DISK_AUTO_CHARGE - 1: {
        ZERO_B4(z)->status.unlockedHead |= 1 << HEAD_CHIP_AUTOCHARGE;
        break;
      }
      case DISK_AUTO_RECOVER - 1: {
        ZERO_B4(z)->status.unlockedHead |= 1 << HEAD_CHIP_AUTORECOVER;
        break;
      }
      case DISK_QUICK_CHARGE - 1: {
        ZERO_B4(z)->status.unlockedHead |= 1 << HEAD_CHIP_QKCHARGE;
        break;
      }
      case DISK_FROG - 1: {
        ZERO_B4(z)->status.unlockedFoot |= 1 << FOOT_CHIP_FROG;
        break;
      }
      case DISK_SPLASH_JUMP - 1: {
        ZERO_B4(z)->status.unlockedFoot |= 1 << FOOT_CHIP_SPLASH;
        break;
      }
      case DISK_ULTIMA_FOOT - 1: {
        ZERO_B4(z)->status.unlockedFoot |= 1 << FOOT_CHIP_ULTIMA;
        break;
      }
    }
    return MSG_DISK_CHIP(id);
  }

  // ファイルのディスクは何も手に入らない
  if (id < DISK_ELF_MARTINA - 1) return 0;
  if (id <= DISK_ELF_AWARNE - 1) {
    gElfFlags[id - (DISK_ELF_MARTINA - 1)] |= ELF_FLAG_UNLOCKED;
  } else if (id <= DISK_110_100EC - 1) {
    Player_AddECrystal(z, sDiskECrystalAmounts[id - (DISK_095_80EC - 1)]);
  } else {
    return 0;
  }
  return MSG_DISK_ITEM(id);
#else
  INCFUNC("asm/func/SecretDisk_Open.inc");
#endif
}

/**
 * @param flagbits &GameSaveData.disk[0] (addr: 0x02036e78)
 * @note 0x080F8B94
 */
void SecretDisk_ClearAll(void* flagbits) {
  gStageDiskManager.disk = flagbits;
  MemFill32(0, flagbits, 48);
  SecretDisk_ClearStageDisks();
}

/**
 * @brief SecretDisk_ClearAll のハードモード版
 * @note 0x080F8BD4, 処理は SecretDisk_ClearAll と完全に同じ
 */
void SecretDisk_ClearAllHard(void* flagbits) {
  gStageDiskManager.disk = flagbits;
  MemFill32(0, flagbits, 48);
  SecretDisk_ClearStageDisks();
}

/**
 * @brief SecretDisk_ClearAll のアルティメットモード版
 * @note 0x080F8C14
 */
void SecretDisk_UnlockAll(void* flagbits) {
  u8 i;
  gStageDiskManager.disk = flagbits;
  MemFill32(0, flagbits, 48);
  for (i = 0; i < 180; i++) {
    u8* d = gStageDiskManager.disk;
    gStageDiskManager.disk[i >> 2] = d[i >> 2] | (1 << (i & 3));
    gStageDiskManager.disk[i >> 2] |= 0x10 << (i & 3);
  }
  SecretDisk_ClearStageDisks();
}

void SecretDisk_ClearStageDisks(void) {
  u8 i;
  for (i = 0; i < 10; i++) {
    gStageDiskManager.stageDiskIDs[i] = 0xFF;
  }
  gStageDiskManager.stageDiskCount = 0;
}

void SecretDisk_GetInStageRun(DiskIDu8 id) {
  UNLOCK_DISK(gStageDiskManager.disk, id);
  gStageDiskManager.stageDiskIDs[gStageDiskManager.stageDiskCount] = id;
  gStageDiskManager.stageDiskCount++;
}

bool8 SecretDisk_AllFound(void) {
  u8 i;
  for (i = 0; i < DISK_COUNT; i++) {
    if (!IS_DISK_UNLOCKED(gStageDiskManager.disk, i)) {
      return FALSE;
    }
  }
  return TRUE;
}

static void DiskAnalysis_Phase0(GameState*);
static void DiskAnalysis_Phase1(GameState*);
static void DiskAnalysis_Phase2(GameState*);

// Phase0: 一覧で選ぶ, Phase1: ディスクを開く, Phase2: ディスクを閉じる (g->mode[2])
static const DiskLoopFunc sDiskAnalysisPhases[3] = {
    DiskAnalysis_Phase0,
    DiskAnalysis_Phase1,
    DiskAnalysis_Phase2,
};  // 0x083864AC

static const u16 sDiskECrystalAmounts[16] = {80, 100, 200, 150, 40, 100, 100, 50, 80, 100, 100, 40, 500, 100, 100, 100};  // 0x083864B8

static const DiskContentLayout sDiskContentLayouts[DISK_COUNT] = {
    {0x0E1C, 15,  15,  0, 48,  48,  1},
    {0x0E1E, 15,  15,  0, 48,  48,  1},
    {0x0E1D, 15,  15,  0, 48,  48,  1},
    {0x0E2B, 15,  15,  0, 48,  48,  1},
    {0x0E26, 15,  15,  0, 48,  48,  1},
    {0x0E2C, 15,  15,  0, 48,  48,  1},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0xB00A, 0,   -10, 0, 72,  72,  0},
    {0x9100, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9500, 0,   0,   0, 48,  48,  0},
    {0x9500, 0,   0,   0, 48,  48,  0},
    {0xBE00, 0,   0,   0, 48,  48,  0},
    {0xBE00, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9300, 0,   0,   0, 48,  48,  0},
    {0x9900, 0,   0,   0, 48,  48,  0},
    {0x9900, 0,   0,   0, 48,  48,  0},
    {0x9900, 0,   0,   0, 48,  48,  0},
    {0x9900, 0,   0,   0, 48,  48,  0},
    {0x9900, 0,   0,   0, 48,  48,  0},
    {0x9900, 0,   0,   0, 48,  48,  0},
    {0x9500, 0,   0,   0, 48,  48,  0},
    {0x9500, 0,   0,   0, 48,  48,  0},
    {0x9B00, 0,   0,   0, 48,  48,  0},
    {0x9B00, 0,   0,   0, 48,  48,  0},
    {0x9E00, 0,   0,   0, 48,  48,  0},
    {0xA000, 0,   0,   0, 48,  48,  0},
    {0xA200, 0,   0,   0, 48,  48,  0},
    {0xA400, 0,   0,   0, 48,  48,  0},
    {0xA600, 0,   0,   0, 48,  48,  0},
    {0xA700, 0,   0,   0, 48,  48,  0},
    {0xA700, 0,   0,   0, 48,  48,  0},
    {0xA800, 0,   0,   0, 48,  48,  0},
    {0xA800, 0,   0,   0, 48,  48,  0},
    {0xA900, 0,   0,   0, 48,  48,  0},
    {0xA900, 0,   0,   0, 48,  48,  0},
    {0xAA00, 0,   0,   0, 48,  48,  0},
    {0xAA00, 0,   0,   0, 48,  48,  0},
    {0xAD00, 0,   0,   0, 48,  48,  0},
    {0xAE00, 0,   0,   0, 48,  48,  0},
    {0xB000, 0,   0,   0, 48,  48,  0},
    {0xB000, 0,   0,   0, 48,  48,  0},
    {0xB000, 0,   0,   0, 48,  48,  0},
    {0xB000, 0,   0,   0, 48,  48,  0},
    {0xB000, 0,   0,   0, 48,  48,  0},
    {0xB000, 0,   0,   0, 48,  48,  0},
    {0xB100, 0,   0,   0, 48,  48,  0},
    {0xB100, 0,   0,   0, 48,  48,  0},
    {0xB100, 0,   0,   0, 48,  48,  0},
    {0xB100, 0,   0,   0, 48,  48,  0},
    {0xB200, 0,   0,   0, 48,  48,  0},
    {0xB300, 0,   0,   0, 48,  48,  0},
    {0xB300, 0,   0,   0, 48,  48,  0},
    {0xB300, 0,   0,   0, 48,  48,  0},
    {0xB300, 0,   0,   0, 48,  48,  0},
    {0xB300, 0,   0,   0, 48,  48,  0},
    {0xB500, 0,   0,   0, 48,  48,  0},
    {0xB500, 0,   0,   0, 48,  48,  0},
    {0xB500, 0,   0,   0, 48,  48,  0},
    {0xB600, 0,   0,   0, 48,  48,  0},
    {0xB600, 0,   0,   0, 48,  48,  0},
    {0xB600, 0,   0,   0, 48,  48,  0},
    {0xB600, 0,   0,   0, 48,  48,  0},
    {0xB600, 0,   0,   0, 48,  48,  0},
    {0xB800, 0,   0,   0, 48,  48,  0},
    {0xB800, 0,   0,   0, 48,  48,  0},
    {0xB800, 0,   0,   0, 48,  48,  0},
    {0xB900, 0,   0,   0, 48,  48,  0},
    {0xB900, 0,   0,   0, 48,  48,  0},
    {0xB900, 0,   0,   0, 48,  48,  0},
    {0xB900, 0,   0,   0, 48,  48,  0},
    {0xB900, 0,   0,   0, 48,  48,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xAA04, 0,   -6,  0, 36,  36,  0},
    {0xE100, 8,   4,   0, 120, 150, 0},
    {0xA706, -3,  -33, 1, 88,  88,  0},
    {0xA41E, 5,   -23, 1, 80,  80,  0},
    {0xA200, 2,   -20, 1, 80,  80,  0},
    {0xA804, 2,   -37, 1, 88,  88,  0},
    {0x3100, 0,   0,   0, 72,  72,  0},
    {0x3100, 0,   0,   0, 72,  72,  0},
    {0xAF01, 0,   0,   1, 56,  80,  0},
    {0xB510, 15,  -18, 1, 82,  82,  0},
    {0xB401, 0,   -34, 1, 88,  88,  0},
    {0xB31E, 0,   -20, 1, 72,  72,  0},
    {0xAB09, -6,  -42, 1, 126, 108, 0},
    {0xB200, 0,   -29, 1, 82,  82,  0},
    {0xB002, 0,   -24, 1, 70,  74,  0},
    {0xA500, 8,   -24, 1, 96,  80,  0},
    {0x1309, -2,  -15, 0, 64,  64,  0},
    {0x1401, -1,  -15, 0, 64,  64,  0},
    {0x2700, 0,   -21, 0, 64,  64,  0},
    {0xD402, 0,   -13, 0, 64,  64,  0},
    {0x6D00, 14,  -35, 0, 98,  94,  0},
    {0x7402, 0,   -16, 0, 64,  64,  0},
    {0x170F, 0,   -4,  0, 64,  64,  0},
    {0x0709, 0,   -10, 0, 64,  64,  0},
    {0x2F00, 0,   0,   0, 64,  64,  0},
    {0x0808, -6,  0,   0, 64,  64,  0},
    {0x3809, 0,   -6,  0, 72,  72,  0},
    {0x6806, -7,  0,   0, 64,  64,  0},
    {0x7107, 0,   -26, 0, 102, 74,  0},
    {0x6601, -14, 18,  0, 78,  64,  0},
    {0x0D03, 0,   6,   0, 64,  64,  0},
    {0x2E06, 0,   -10, 0, 64,  64,  0},
    {0x7501, 0,   17,  0, 64,  46,  0},
    {0x7E1D, 0,   -16, 0, 64,  64,  0},
    {0x8E12, 1,   -10, 0, 64,  64,  0},
    {0x770C, 1,   -18, 0, 64,  64,  0},
    {0x190F, 0,   -15, 0, 72,  72,  0},
    {0x1D03, 3,   -8,  0, 64,  64,  0},
    {0xD501, 0,   -20, 0, 64,  64,  0},
    {0x1500, 0,   -7,  0, 64,  64,  0},
    {0x280C, 11,  -16, 0, 64,  64,  0},
    {0x6703, 2,   2,   0, 64,  64,  0},
    {0x4318, 0,   0,   0, 64,  64,  0},
    {0x1601, 0,   0,   0, 64,  64,  0},
    {0x2A02, 0,   -9,  0, 64,  64,  0},
    {0x6B00, 0,   -6,  0, 64,  64,  0},
    {0x0600, 0,   0,   0, 64,  64,  0},
    {0x4703, 0,   0,   0, 64,  64,  0},
    {0x0400, 0,   0,   0, 64,  64,  0},
    {0x1800, 3,   0,   0, 64,  64,  0},
    {0x350B, 1,   -10, 0, 64,  64,  0},
    {0x1000, 0,   -14, 0, 64,  64,  0},
    {0xDB00, 0,   -8,  0, 64,  64,  0},
    {0xDC03, 0,   -8,  0, 64,  64,  0},
    {0xC505, 0,   -32, 1, 70,  70,  0},
    {0xC20E, 0,   -14, 1, 56,  56,  0},
    {0xC203, 0,   -17, 0, 56,  56,  0},
    {0xC401, 0,   -13, 0, 56,  56,  0},
    {0xBB01, 0,   -13, 0, 56,  56,  0},
    {0xC301, 0,   -19, 0, 56,  56,  0},
    {0xC000, 0,   -17, 0, 56,  56,  0},
    {0xC601, 0,   -11, 0, 56,  56,  0},
    {0xBF00, 0,   -19, 0, 56,  56,  0},
    {0xBE00, 0,   -17, 0, 56,  56,  0},
    {0xC100, 0,   -17, 0, 56,  56,  0},
    {0xC500, 0,   -14, 0, 56,  56,  0},
    {0xC700, 0,   -16, 0, 56,  56,  0},
    {0xBE00, -4,  -42, 1, 100, 100, 0},
    {0xA100, -26, -40, 1, 100, 100, 0},
    {0xBD02, -16, -13, 1, 100, 100, 0},
    {0xBC00, 0,   -32, 1, 100, 100, 0},
};  // 0x083864D8

// g->mode[1]
static const DiskLoopFunc sDiskAnalysisSteps[5] = {
    DiskAnalysis_Init,
    DiskAnalysis_FadeIn,
    DiskAnalysis_Update,
    DiskAnalysis_FadeOut,
    DiskAnalysis_Exit,
};  // 0x08386A78
