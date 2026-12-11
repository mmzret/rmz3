#include "bg.h"
#include "camera.h"
#include "constants/bg.h"
#include "entity.h"
#include "game.h"
#include "game/menu.h"
#include "gfx.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/object.h"
#include "input.h"
#include "palette.h"
#include "palette_animation.h"
#include "player.h"
#include "quake.h"
#include "stagerun.h"
#include "strings.h"
#include "text.h"
#include "vm.h"
#include "widget.h"
#include "widget/armor_icons.h"
#include "widget/cursor_square.h"
#include "world.h"

Widget* CreateMenuHPGauge(GameState*, u8, u8);
Widget* CreateWeaponIcon(GameState*, WeaponIDu8, bool8, bool8);
Widget* CreateStatusPageLabel(GameState*, u8, u8);
ArmorIcons* CreateArmorIcons(GameState*, u8, u8);
Widget* CreateSubtankIcon(GameState*, u8, u8);

// 自己相対ポインタの指す先 (値 + 番地の順で足す)
static inline void* GetSelfRelPtr(const u32* p) { return (void*)(*p + (u32)p); }

// カーソルを動かす向き, ステータスページのカーソルの表の 2 つ目の添字
enum StatusPageCursorDir {
  CURSOR_UP,
  CURSOR_RIGHT,
  CURSOR_DOWN,
  CURSOR_LEFT,
};

// 真ん中のゼロの模型の向き (MenuState.modelAngle >> 3) ごとの絵
const u8 gZero3DFrames[16] = {BG_ZERO_3D_0, BG_ZERO_3D_1, BG_ZERO_3D_2, BG_ZERO_3D_3, BG_ZERO_3D_4, BG_ZERO_3D_5, BG_ZERO_3D_6, BG_ZERO_3D_7, BG_ZERO_3D_8, BG_ZERO_3D_7, BG_ZERO_3D_6, BG_ZERO_3D_5, BG_ZERO_3D_4, BG_ZERO_3D_3, BG_ZERO_3D_2, BG_ZERO_3D_1};

// 模型の向きごとのマップ, 後ろ半分は左右反転したもの
const u8 gZero3DMaps[16] = {
    BG_ZERO_3D_MODEL,
    BG_ZERO_3D_MODEL,
    BG_ZERO_3D_MODEL,
    BG_ZERO_3D_MODEL,
    BG_ZERO_3D_MODEL,
    BG_ZERO_3D_MODEL,
    BG_ZERO_3D_MODEL,
    BG_ZERO_3D_MODEL,
    BG_ZERO_3D_MODEL_MIRRORED,
    BG_ZERO_3D_MODEL_MIRRORED,
    BG_ZERO_3D_MODEL_MIRRORED,
    BG_ZERO_3D_MODEL_MIRRORED,
    BG_ZERO_3D_MODEL_MIRRORED,
    BG_ZERO_3D_MODEL_MIRRORED,
    BG_ZERO_3D_MODEL_MIRRORED,
    BG_ZERO_3D_MODEL_MIRRORED,
};

// 項目 (enum StatPageItem) ごとに, 上下左右を押したときに移る項目
const u8 gStatusPageCursorMoves[7][4] = {
    // 上, 右, 下, 左
    [STAT_PAGE_MAIN_WEAPON] = {0, 3, 1, 0},
    [STAT_PAGE_SUB_WEAPON] = {0, 4, 2, 1},
    [STAT_PAGE_SUBTANK] = {1, 5, 6, 2},
    [STAT_PAGE_HEAD] = {3, 3, 4, 0},
    [STAT_PAGE_BODY] = {3, 4, 5, 1},
    [STAT_PAGE_FOOT] = {4, 5, 6, 2},
    [STAT_PAGE_ESCAPE] = {2, 5, 6, 2},
};

// 移る先の項目が出ていないときに, 代わりに次に試す項目 (0xFF なら メイン に戻す)
const u8 gStatusPageCursorFallbacks[7][4] = {
    // 上, 右, 下, 左
    [STAT_PAGE_MAIN_WEAPON] = {-1, -1, -1, -1},
    [STAT_PAGE_SUB_WEAPON] = {-1, -1, -1, -1},
    [STAT_PAGE_SUBTANK] = {5,  -1, 5,  1 },
    [STAT_PAGE_HEAD] = {0,  4,  -1, -1},
    [STAT_PAGE_BODY] = {3,  5,  5,  -1},
    [STAT_PAGE_FOOT] = {1,  6,  6,  -1},
    [STAT_PAGE_ESCAPE] = {-1, -1, -1, -1},
};

// 称号の前半の語ごとの {先頭のタイル番号, 文字数}, 添字 0 は前半なしの意味で使わない
const u8 gCodenamePrefixTiles[12][2] = {
    {0x78, 1},
    {0x20, 7},
    {0x28, 4},
    {0x30, 3},
    {0x38, 4},
    {0x40, 4},
    {0x48, 4},
    {0x50, 3},
    {0x58, 6},
    {0x60, 3},
    {0x68, 2},
    {0x70, 1},
};

// 称号の後半の語ごとの {先頭のタイル番号, 文字数}
const u8 gCodenameSuffixTiles[20][2] = {
    {0xE0, 3},
    {0x00, 4},
    {0x08, 4},
    {0x10, 7},
    {0x18, 5},
    {0x80, 5},
    {0x88, 5},
    {0x90, 6},
    {0x98, 3},
    {0xA0, 5},
    {0xA8, 4},
    {0xB0, 6},
    {0xB8, 8},
    {0xC0, 8},
    {0xC8, 5},
    {0xD0, 6},
    {0xD8, 8},
    {0xF0, 3},
    {0xE8, 5},
    {0xF8, 6},
};

static void StatusPage_Init(GameState*);
static void StatusPage_Update(GameState*);
static void StatusPage_Slide(GameState*);
static void StatusPage_Exit(GameState*);

void Page_Status(GameState* g) {
  static const MenuLoopFunc sStatusPageSteps[4] = {
      [MENU_PAGE_INIT] = StatusPage_Init,
      [MENU_PAGE_UPDATE] = StatusPage_Update,
      [MENU_PAGE_SLIDE] = StatusPage_Slide,
      [MENU_PAGE_EXIT] = StatusPage_Exit,
  };  // 0x08386410
  (sStatusPageSteps[g->mode[2]])(g);
}

// ステータスページを開くときに, 残機やプレイ時間などの数字, 称号, HP ゲージ, 項目のアイコンを並べる
// 927 対 984 命令, 1 回だけ試した下書き, 差は残機とランクを BG マップに書く所から始まる (gScore.total の読み直しや式の組み方), 未: Tier A から
NON_MATCH static void StatusPage_Init(GameState* g) {
#ifdef NONMATCHING_C
  Player* z = g->z2;
  BgMapEntry* map;
  u8 i, x, len, shown;
  u32 t;

  if (Player_GetMaxHP(z) < (z->body).hp) {
    (z->body).hp = Player_GetMaxHP(z);
  }

  MENU->statusPageItem = STAT_PAGE_MAIN_WEAPON;
  MENU->modelAngle = 0;
  MENU->highlightPlttAnimID = 0xFF;
  MENU->exiting = FALSE;
  MENU->selectDone = FALSE;
  MENU->subtankCount = 0;

  // 真ん中の模型の色は装備中のボディチップ, アルティメットモードとハードモードは専用の色
  MENU->modelBodyColor = ZERO_B4(z)->status.body;
  if (ZERO_B4(z)->status.playerGameMode == GAMEMODE_ULTIMATE) {
    MENU->modelBodyColor = BODY_CHIP_ULTIMA;
  }
  if (ZERO_B4(z)->status.playerGameMode == GAMEMODE_HARD) {
    MENU->modelBodyColor = BODY_CHIP_PROTO;
  }
  MENU->modelPlttAnimID = 0;

  LoadGraphic(BG_GRAPHIC(BG_MAIN_MENU), CHAR_BASE(1));
  LoadPalette(BG_PALETTE(BG_MAIN_MENU), 0);
  LoadGraphic(BG_GRAPHIC(BG_CODENAME), CHAR_BASE(1));
  LoadPalette(BG_PALETTE(BG_CODENAME), 0);
  map = g->menuBgMap1;
  CpuFastSet(BGMAP(BG_MAIN_MENU), map, 0x1E0);

  // 残機, ランク
  map[12] = (gScore.total->extraLife + 0x148) | 0x4000;
  map[44] = (gScore.total->extraLife + 0x168) | 0x4000;
  map[76] = ((u8)(6 - gScore.total->rank) + 0x140) | 0x4000;
  map[108] = ((u8)(6 - gScore.total->rank) + 0x160) | 0x4000;

  // プレイ時間 (時:分:秒)
  t = gScore.total->playTime;
  map[79] = ((u8)(t / (60 * 60 * 60 * 10)) + 0x174) | 0x6000;
  map[80] = ((u8)(t / (60 * 60 * 60) % 10) + 0x174) | 0x6000;
  map[82] = ((u8)(t / (60 * 60) % 60 / 10) + 0x174) | 0x6000;
  map[83] = ((u8)(t / (60 * 60) % 60 % 10) + 0x174) | 0x6000;
  map[85] = ((u8)(t / 60 % 60 / 10) + 0x174) | 0x6000;
  map[86] = ((u8)(t / 60 % 60 % 10) + 0x174) | 0x6000;

  // E クリスタル
  if (ZERO_B4(z)->status.EC > 999) {
    map[89] = ((u8)((u16)(ZERO_B4(z)->status.EC / 1000) % 10) + 0x174) | 0x6000;
  }
  if (ZERO_B4(z)->status.EC > 99) {
    map[90] = ((u8)((u16)(ZERO_B4(z)->status.EC / 100) % 10) + 0x174) | 0x6000;
  }
  if (ZERO_B4(z)->status.EC > 9) {
    map[91] = ((u8)((u16)(ZERO_B4(z)->status.EC / 10) % 10) + 0x174) | 0x6000;
  }
  map[92] = ((u8)(ZERO_B4(z)->status.EC % 10) + 0x174) | 0x6000;

  // HP ゲージの枠の長さ
  if (Player_GetBaseMaxHP(z) == 20) {
    for (i = 0; i < 2; i++) {
      map[i * 32 + 137] = (i * 32 + 0x109) | 0x2000;
      map[i * 32 + 138] = (i * 32 + 0x10A) | 0x2000;
      map[i * 32 + 139] = (i * 32 + 0x10B) | 0x2000;
      map[i * 32 + 140] = (i * 32 + 0x107) | 0x2000;
      map[i * 32 + 141] = (i * 32 + 0x108) | 0x2000;
    }
  } else if (Player_GetBaseMaxHP(z) == 24) {
    for (i = 0; i < 2; i++) {
      map[i * 32 + 137] = (i * 32 + 0x109) | 0x2000;
      map[i * 32 + 138] = (i * 32 + 0x10C) | 0x2000;
      map[i * 32 + 139] = (i * 32 + 0x10D) | 0x2000;
      map[i * 32 + 140] = (i * 32 + 0x10E) | 0x2000;
      map[i * 32 + 141] = (i * 32 + 0x108) | 0x2000;
    }
  } else if (Player_GetBaseMaxHP(z) == 28) {
    for (i = 0; i < 2; i++) {
      map[i * 32 + 137] = (i * 32 + 0x109) | 0x2000;
      map[i * 32 + 138] = (i * 32 + 0x10C) | 0x2000;
      map[i * 32 + 139] = (i * 32 + 0x10F) | 0x2000;
      map[i * 32 + 140] = (i * 32 + 0x110) | 0x2000;
      map[i * 32 + 141] = (i * 32 + 0x111) | 0x2000;
    }
  } else if (Player_GetBaseMaxHP(z) == 32) {
    for (i = 0; i < 2; i++) {
      map[i * 32 + 137] = (i * 32 + 0x109) | 0x2000;
      map[i * 32 + 138] = (i * 32 + 0x10C) | 0x2000;
      map[i * 32 + 139] = (i * 32 + 0x10F) | 0x2000;
      map[i * 32 + 140] = (i * 32 + 0x112) | 0x2000;
      map[i * 32 + 141] = (i * 32 + 0x113) | 0x2000;
    }
  }

  // 称号, 前半の語が無ければ後半の語だけを 1 段目に, あれば前半を 1 段目, 後半を 2 段目に書く
  if (gScore.total->codenamePrefix == 0) {
    for (i = 0; i < 8; i++) {
      g->menuBgMap1[i + 143] = (gCodenameSuffixTiles[gScore.total->codenameSuffix][0] + 0x300 + i) | 0xF000;
    }
  } else {
    for (i = 0; i < 8; i++) {
      g->menuBgMap1[i + 143] = (gCodenamePrefixTiles[gScore.total->codenamePrefix][0] + 0x300 + i) | 0xF000;
    }
    x = gCodenamePrefixTiles[gScore.total->codenamePrefix][1];
    len = x + gCodenameSuffixTiles[gScore.total->codenameSuffix][1];
    if (len > 9) {
      x = gCodenamePrefixTiles[gScore.total->codenamePrefix][1] - (len - 9);
    }
    if (gCodenameSuffixTiles[MENU->statusPageItem][1] == 8) {
      x++;
    }
    for (i = 0; i < gCodenameSuffixTiles[gScore.total->codenameSuffix][1]; i++) {
      g->menuBgMap1[x + i + 175] = (gCodenameSuffixTiles[gScore.total->codenameSuffix][0] + 0x300 + i) | 0xF000;
    }
  }

  StartPaletteAnimation(PANIM_4, 0);
  if (MENU->modelBodyColor != 0) {
    StartPaletteAnimation(PANIM_171 + MENU->modelBodyColor, 0);
    StepPaletteAnimation(PANIM_171 + MENU->modelBodyColor);
    RemovePaletteAnimation(PANIM_171 + MENU->modelBodyColor);
  }
  LOAD_OBJECT_GRAPHIC(OM014_CHIPICON);
  LOAD_OBJECT_GRAPHIC(OM015_MENUITEM);
  LOAD_OBJECT_GRAPHIC(OM129_SUBTANK);
  for (i = 0; i < Player_GetBaseMaxHP(z) >> 2; i++) {
    CreateMenuHPGauge(g, i, 0);
  }

  // 項目のラベルとアイコンを並べる, 手に入れていない項目は出さない
  MENU->shownItems = 0;
  CreateStatusPageLabel(g, STAT_PAGE_MAIN_WEAPON, 0);
  MENU->mainWeaponIcon = CreateWeaponIcon(g, ZERO_B4(z)->status.weapons[0], FALSE, FALSE);
  MENU->shownItems |= (1 << STAT_PAGE_MAIN_WEAPON);
  CreateStatusPageLabel(g, STAT_PAGE_SUB_WEAPON, 0);
  MENU->subWeaponIcon = CreateWeaponIcon(g, ZERO_B4(z)->status.weapons[1], TRUE, FALSE);
  MENU->shownItems |= (1 << STAT_PAGE_SUB_WEAPON);
  for (i = 0; i < 4; i++) {
    if (ZERO_B4(z)->status.subtankHP[i] != 0xFF) {
      CreateSubtankIcon(g, i, MENU->subtankCount);
      MENU->subtankCount++;
    }
  }
  if (MENU->subtankCount != 0) {
    CreateStatusPageLabel(g, STAT_PAGE_SUBTANK, 0);
    MENU->shownItems |= (1 << STAT_PAGE_SUBTANK);
  }
  if (ZERO_B4(z)->status.unlockedHead & ((1 << HEAD_CHIP_AUTORECOVER) | (1 << HEAD_CHIP_AUTOCHARGE) | (1 << HEAD_CHIP_QKCHARGE))) {
    CreateStatusPageLabel(g, STAT_PAGE_HEAD, 0);
    CreateArmorIcons(g, FALSE, 0);
    MENU->shownItems |= (1 << STAT_PAGE_HEAD);
  }
  if (ZERO_B4(z)->status.unlockedBody & ((1 << BODY_CHIP_LIGHT) | (1 << BODY_CHIP_ABSORBER) | (1 << BODY_CHIP_FLAME) | (1 << BODY_CHIP_ICE) | (1 << BODY_CHIP_THUNDER))) {
    CreateStatusPageLabel(g, STAT_PAGE_BODY, 0);
    CreateArmorIcons(g, FALSE, 1);
    MENU->shownItems |= (1 << STAT_PAGE_BODY);
  }
  if (ZERO_B4(z)->status.unlockedFoot & ((1 << FOOT_CHIP_SPLASH) | (1 << FOOT_CHIP_DOUBLE) | (1 << FOOT_CHIP_SHADOW) | (1 << FOOT_CHIP_QUICK) | (1 << FOOT_CHIP_SPIKE) | (1 << FOOT_CHIP_FROG) | (1 << FOOT_CHIP_ULTIMA))) {
    CreateStatusPageLabel(g, STAT_PAGE_FOOT, 0);
    CreateArmorIcons(g, FALSE, 2);
    MENU->shownItems |= (1 << STAT_PAGE_FOOT);
  }
  MENU->armorSlot = NULL;
  CreateStatusPageLabel(g, STAT_PAGE_ESCAPE, 0);
  shown = MENU->shownItems;
  MENU->shownItems = shown | (1 << STAT_PAGE_ESCAPE);

  // チップの項目があれば, 真ん中に模型の窓を出す
  if (shown & ((1 << STAT_PAGE_HEAD) | (1 << STAT_PAGE_BODY) | (1 << STAT_PAGE_FOOT))) {
    Menu_CopyBgMap(g->menuBgMap1, SELF_REL_PTR((u32*)(_gBgMapOffsets + BG_ZERO_3D_MODEL * 4)), 12, 7);
  }
  RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
  g->mode[2] = MENU_PAGE_SLIDE;
#else
  INCFUNC("asm/func/StatusPage_Init.inc");
#endif
}

static void StatusPageFocus_None(GameState*);
static void StatusPageFocus_MainWeapon(GameState*);
static void StatusPageFocus_SubWeapon(GameState*);
static void StatusPageFocus_Subtank(GameState*);
static void StatusPageFocus_Head(GameState*);
static void StatusPageFocus_Body(GameState*);
static void StatusPageFocus_Foot(GameState*);
static void StatusPageFocus_Escape(GameState*);
static void StatusPage_UpdateModel(GameState*);
static void StatusPage_PrintText(GameState*);

// 選んでいる項目の処理を動かし, 模型の色と画面下の説明文を更新する
static void StatusPage_Update(GameState* g) {
  static const MenuLoopFunc sStatusPageFocuses[8] = {
      StatusPageFocus_None,
      StatusPageFocus_MainWeapon,
      StatusPageFocus_SubWeapon,
      StatusPageFocus_Subtank,
      StatusPageFocus_Head,
      StatusPageFocus_Body,
      StatusPageFocus_Foot,
      StatusPageFocus_Escape,
  };  // 0x08386420, ステータスページで選択されているもの

  Player* z = g->z2;
  (sStatusPageFocuses[g->mode[3]])(g);
  if (MENU->shownItems & ((1 << STAT_PAGE_HEAD) | (1 << STAT_PAGE_BODY) | (1 << STAT_PAGE_FOOT))) {
    StatusPage_UpdateModel(g);
  }
  StepPaletteAnimation(PANIM_4);

  // ボディチップを替えたら, 真ん中の模型の色を前の色から消して新しい色で出し直す
  if (MENU->modelBodyColor <= BODY_CHIP_ICE) {
    if ((MENU->modelPlttAnimID == 0) && (MENU->modelBodyColor != ZERO_B4(z)->status.body)) {
      MENU->modelPlttAnimID = PANIM_171 + MENU->modelBodyColor;
      StartPaletteAnimation(MENU->modelPlttAnimID, 0);
    }
    if (MENU->modelPlttAnimID != 0) {
      if ((u8)StepPaletteAnimation(MENU->modelPlttAnimID) == ANIM_END) {
        RemovePaletteAnimation(MENU->modelPlttAnimID);
        if (MENU->modelPlttAnimID < PANIM_179) {
          MENU->modelBodyColor = ZERO_B4(z)->status.body;
          MENU->modelPlttAnimID = PANIM_179 + MENU->modelBodyColor;
          StartPaletteAnimation(MENU->modelPlttAnimID, 0);
          StepPaletteAnimation(MENU->modelPlttAnimID);
        } else {
          MENU->modelPlttAnimID = PANIM_171 + ZERO_B4(z)->status.body;
          StartPaletteAnimation(MENU->modelPlttAnimID, 0);
          StepPaletteAnimation(MENU->modelPlttAnimID);
          RemovePaletteAnimation(MENU->modelPlttAnimID);
          MENU->modelPlttAnimID = 0;
        }
      }
    }
  }
  StatusPage_PrintText(g);
}

static void StatusPage_Slide(GameState* g) {
  if (MENU->nextPage == MENU_EXSKILL_PAGE) {
    SHADOW_BGHOFS(1) += 16;
  } else {
    SHADOW_BGHOFS(1) -= 16;
  }
  SHADOW_BGHOFS(1) &= 0x1FF;
  if ((SHADOW_BGHOFS(1) & 0xFF) == 0) {
    MENU->page = MENU->nextPage;
    g->mode[2] = MENU_PAGE_UPDATE;
    StatusPage_Exit(g);
  }
}

static void StatusPage_Exit(GameState* g) {
  MenuState* m = MENU;
  m->exiting = TRUE;
  if (m->highlightPlttAnimID != 0xFF) {
    RemovePaletteAnimation(m->highlightPlttAnimID);
  }
  if (m->modelPlttAnimID != 0) {
    RemovePaletteAnimation(m->modelPlttAnimID);
  }
  RemovePaletteAnimation(PANIM_4);
}

static void StatusPageFocus_None(GameState* g) {
  MenuState* m = MENU;
  MENU->step = 0;
  if (Menu_TrySlidePage(g)) {
    return;
  }

  if (gInput[0].pressed & A_BUTTON) {
    if (m->statusPageItem <= STAT_PAGE_FOOT) {
      g->mode[3] = m->statusPageItem + 1;
      if (m->statusPageItem == STAT_PAGE_SUBTANK) {
        m->listCursor = 0;
      }
      PlaySound(SE_YES);
    } else if (FLAG(gRunProgress.progress.flags, IS_FREERUN)) {
      // エスケープはフリーランのときだけ選べる
      g->mode[3] = m->statusPageItem + 1;
      PlaySound(SE_YES);
    } else {
      PlaySound(SE_NOT_ALLOWED);
    }
  } else {
    u8 dir = 0xFF;
    u8 prev;
    if (gInput[0].repeat & DPAD_UP) dir = CURSOR_UP;
    if (gInput[0].repeat & DPAD_RIGHT) dir = CURSOR_RIGHT;
    if (gInput[0].repeat & DPAD_DOWN) dir = CURSOR_DOWN;
    if (gInput[0].repeat & DPAD_LEFT) dir = CURSOR_LEFT;
    prev = m->statusPageItem;
    if (dir != 0xFF) {
      u8 next = gStatusPageCursorMoves[prev][dir];
      if ((m->shownItems >> next) & 1) {
        m->statusPageItem = next;
      } else {
        while (TRUE) {
          if (next == STAT_PAGE_BODY && dir == CURSOR_UP && !(MENU->shownItems & (1 << STAT_PAGE_HEAD))) {
            MENU->statusPageItem = STAT_PAGE_SUB_WEAPON;
            break;
          }
          next = gStatusPageCursorFallbacks[next][dir];
          if (next == 0xFF) {
            MENU->statusPageItem = STAT_PAGE_MAIN_WEAPON;
            break;
          }
          if ((MENU->shownItems >> next) & 1) {
            MENU->statusPageItem = next;
            break;
          }
        }
      }
      if (prev != MENU->statusPageItem) {
        PlaySound(SE_CURSOR);
      }
    }
  }
}

// メインの武器のリストを開き, 左右で選んで A で装備する
static void StatusPageFocus_MainWeapon(GameState* g) {
  Player* z = g->z2;
  MenuState* m = MENU;
  switch (MENU->step) {
    case 0: {
      // 武器のアイコンが開ききったらカーソルを出す
      MENU->closeBlocked = TRUE;
      if (m->mainWeaponIcon->mode[1] > 2) {
        m->cursor = (SquareCursorWidget*)CreateSquareCursor(g, FALSE, 0);
        m->listCursor = ZERO_B4(z)->status.weapons[0];
        m->cursor->px = m->listCursor * 16 + 68;
        m->cursor->py = 56;
        MENU->step++;
      }
      break;
    }
    case 1: {
      if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) {
        m->cursor->dead = TRUE;
        m->selectDone = TRUE;
        MENU->step++;
        if (gInput[0].pressed & B_BUTTON) {
          PlaySound(SE_NO);
        } else {
          // サブと同じ武器を選んだら, サブには今のメインを回す
          if (ZERO_B4(z)->status.weapons[1] == m->listCursor) {
            ZERO_B4(z)->status.weapons[1] = ZERO_B4(z)->status.weapons[0];
          }
          ZERO_B4(z)->status.weapons[0] = m->listCursor;
          PlaySound(SE_YES);
        }
      } else {
        // ロッドかシールドを手に入れていれば 4 つ, そうでなければバスターとセイバーの 2 つから選ぶ
        if (ZERO_B4(z)->status.unlockedWeapon & ((1 << WEAPON_ROD) | (1 << WEAPON_SHIELD))) {
          if (gInput[0].repeat & DPAD_RIGHT) {
            m->listCursor = (m->listCursor + 1) & 3;
            PlaySound(SE_CURSOR);
          }
          if (gInput[0].repeat & DPAD_LEFT) {
            m->listCursor = (m->listCursor + 3) & 3;
            PlaySound(SE_CURSOR);
          }
        } else if (gInput[0].repeat & (DPAD_RIGHT | DPAD_LEFT)) {
          m->listCursor = (m->listCursor + 1) & 1;
          PlaySound(SE_CURSOR);
        }
        MENU->cursor->px = MENU->listCursor * 16 + 68;
      }
      break;
    }
    case 2: {
      // リストが畳み終わったら項目の選択に戻る
      MENU->closeBlocked = TRUE;
      if (!m->selectDone) {
        g->mode[3] = 0;
      }
      break;
    }
  }
}

// サブの武器のリストを開き, 左右で選んで A で装備する
static void StatusPageFocus_SubWeapon(GameState* g) {
  Player* z = g->z2;
  MenuState* m = MENU;
  switch (MENU->step) {
    case 0: {
      // 武器のアイコンが開ききったらカーソルを出す
      MENU->closeBlocked = TRUE;
      if (m->subWeaponIcon->mode[1] > 2) {
        m->cursor = (SquareCursorWidget*)CreateSquareCursor(g, FALSE, 0);
        m->listCursor = ZERO_B4(z)->status.weapons[1];
        m->cursor->px = m->listCursor * 16 + 68;
        m->cursor->py = 80;
        MENU->step++;
      }
      break;
    }
    case 1: {
      if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) {
        m->cursor->dead = TRUE;
        m->selectDone = TRUE;
        MENU->step++;
        if (gInput[0].pressed & B_BUTTON) {
          PlaySound(SE_NO);
        } else {
          // メインと同じ武器を選んだら, メインには今のサブを回す
          if (ZERO_B4(z)->status.weapons[0] == m->listCursor) {
            ZERO_B4(z)->status.weapons[0] = ZERO_B4(z)->status.weapons[1];
          }
          ZERO_B4(z)->status.weapons[1] = m->listCursor;
          PlaySound(SE_YES);
        }
      } else {
        // ロッドかシールドを手に入れていれば 4 つ, そうでなければバスターとセイバーの 2 つから選ぶ
        if (ZERO_B4(z)->status.unlockedWeapon & ((1 << WEAPON_ROD) | (1 << WEAPON_SHIELD))) {
          if (gInput[0].repeat & DPAD_RIGHT) {
            m->listCursor = (m->listCursor + 1) & 3;
            PlaySound(SE_CURSOR);
          }
          if (gInput[0].repeat & DPAD_LEFT) {
            m->listCursor = (m->listCursor + 3) & 3;
            PlaySound(SE_CURSOR);
          }
        } else if (gInput[0].repeat & (DPAD_RIGHT | DPAD_LEFT)) {
          m->listCursor = (m->listCursor + 1) & 1;
          PlaySound(SE_CURSOR);
        }
        MENU->cursor->px = MENU->listCursor * 16 + 68;
      }
      break;
    }
    case 2: {
      // リストが畳み終わったら項目の選択に戻る
      MENU->closeBlocked = TRUE;
      if (!m->selectDone) {
        g->mode[3] = 0;
      }
      break;
    }
  }
}

static void StatusPage_SortSubtanks(Player*);

// サブタンクのリストを開き, 左右で選んで A で HP に移す
// 残差はアドレスの定数を作る一時レジスタ (r0/r1/r2/r4) の選び方と, 冒頭で subtanks を r8 に置いてから r4 へ写す順だけ, 命令数と分岐の並びは一致
// case 3 は *hp == 0 || ((*hp)--, !Player_UseSubtank(z)) の形で分岐の並びが一致する, 試済: subtanks のローカル化と宣言順, if の入れ子 2 通り, 未: Tier C の残り
NON_MATCH static void StatusPageFocus_Subtank(GameState* g) {
#ifdef NONMATCHING_C
  Player* z = g->z2;
  u8 i = 0, n = 0;
  u8* subtanks = ZERO_B4(z)->status.subtankHP;

  // リストの listCursor 番目に並んでいる (空でない) サブタンクの番号を探す
  for (; i < 4; i++) {
    if (subtanks[i] != 0xFF) {
      if (n == MENU->listCursor) {
        MENU->subtankSlot = i;
        break;
      }
      n++;
    }
  }

  switch (MENU->step) {
    case 0: {
      MENU->closeBlocked = TRUE;
      MENU->cursor = NULL;
      MENU->timer = 8;
      MENU->step++;
      break;
    }
    case 1: {
      // 少し待ってからカーソルを出す
      MENU->closeBlocked = TRUE;
      if (--MENU->timer == 0xFF) {
        MENU->cursor = (SquareCursorWidget*)CreateSquareCursor(g, FALSE, 0);
        MENU->cursor->py = 104;
        MENU->listCursor = 0;
        MENU->step++;
      }
      break;
    }
    case 2: {
      if (gInput[0].pressed & A_BUTTON) {
        // HP が満タンのときと, 空のサブタンクは使えない
        if (Player_GetMaxHP(z) == (z->body).hp) {
          PlaySound(SE_NOT_ALLOWED);
          return;
        }
        if (subtanks[MENU->subtankSlot] == 0) {
          PlaySound(SE_NOT_ALLOWED);
          break;
        }
        MENU->timer = 0;
        MENU->step++;
      } else if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        MENU->cursor->dead = TRUE;
        MENU->cursor = NULL;
        MENU->timer = 8;
        MENU->step += 2;
      } else {
        u8 prev = MENU->listCursor;
        if (gInput[0].repeat & DPAD_RIGHT) {
          MENU->listCursor = (prev + 1) % MENU->subtankCount;
        }
        if (gInput[0].repeat & DPAD_LEFT) {
          s32 c = MENU->listCursor - 1;
          MENU->listCursor = (c + MENU->subtankCount) % MENU->subtankCount;
        }
        if (prev != MENU->listCursor) {
          PlaySound(SE_CURSOR);
        }
      }
      break;
    }
    case 3: {
      // 毎フレーム 1 ずつサブタンクから HP に移す
      MENU->closeBlocked = TRUE;
      if (--MENU->timer == 0xFF) {
        // サブタンクが空になるか HP が満タンになったら, 並べ直してサブタンクの選択に戻る
        u8* hp = &subtanks[MENU->subtankSlot];
        if (*hp == 0 || ((*hp)--, !Player_UseSubtank(z))) {
          StatusPage_SortSubtanks(z);
          MENU->step = 2;
        } else {
          MENU->timer = 3;
        }
      }
      break;
    }
    case 4: {
      // B で閉じたときは, 少し待ってから項目の選択に戻る
      MENU->closeBlocked = TRUE;
      if (--MENU->timer == 0xFF) {
        StatusPage_SortSubtanks(z);
        g->mode[3] = 0;
      }
      break;
    }
  }
  if (MENU->cursor != NULL) {
    MENU->cursor->px = MENU->listCursor * 16 + 68;
  }
#else
  INCFUNC("asm/func/StatusPageFocus_Subtank.inc");
#endif
}

// ヘッドチップのリストを開き, 上下左右で選んで A で装備する
static void StatusPageFocus_Head(GameState* g) {
  Player* z = g->z2;
  MenuState* m = MENU;
  ArmorIcons* slot = MENU->armorSlot;
  switch (MENU->step) {
    case 0: {
      // チップのリストが開ききったら, 今つけているチップにカーソルを合わせて出す
      MENU->closeBlocked = TRUE;
      if (m->armorSlot != NULL && slot->mode[1] > 1) {
        u8 i;
        m->cursor = (SquareCursorWidget*)CreateSquareCursor(g, FALSE, 0);
        m->listCursor = 0;
        for (i = 0; i < slot->itemCount; i++) {
          if (StatusPage_GetHeadChip(g, i) == ZERO_B4(z)->status.head) {
            MENU->listCursor = i;
            break;
          }
        }
        MENU->cursor->px = 156 - MENU->listCursor * 16;
        MENU->cursor->py = 56;
        MENU->step++;
      }
      break;
    }
    case 1: {
      if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) {
        m->cursor->dead = TRUE;
        m->selectDone = TRUE;
        MENU->step++;
        if (gInput[0].pressed & B_BUTTON) {
          PlaySound(SE_NO);
        } else {
          ZERO_B4(z)->status.head = StatusPage_GetHeadChip(g, m->listCursor);
          PlaySound(SE_YES);
        }
      } else {
        // チップは右から左へ 4 つずつ並ぶ
        u8 prev = m->listCursor;
        if (gInput[0].repeat & DPAD_LEFT) {
          m->listCursor = (prev + 1) % slot->itemCount;
        }
        if (gInput[0].repeat & DPAD_RIGHT) {
          s32 c = m->listCursor - 1;
          m->listCursor = (c + slot->itemCount) % slot->itemCount;
        }
        if ((gInput[0].repeat & (DPAD_UP | DPAD_DOWN)) && slot->itemCount > 4) {
          if (m->listCursor > 3) {
            m->listCursor -= 4;
          } else if (m->listCursor + 4 >= slot->itemCount) {
            m->listCursor = slot->itemCount - 1;
          } else {
            m->listCursor += 4;
          }
        }
        if (prev != MENU->listCursor) {
          PlaySound(SE_CURSOR);
        }
        MENU->cursor->px = 156 - (MENU->listCursor % 4) * 16;
        if (MENU->listCursor > 3) {
          MENU->cursor->py = 72;
        } else {
          MENU->cursor->py = 56;
        }
      }
      break;
    }
    case 2: {
      MENU->closeBlocked = TRUE;
      if (!m->selectDone) {
        g->mode[3] = 0;
      }
      break;
    }
  }
}

// ボディチップのリストを開き, 上下左右で選んで A で装備する
static void StatusPageFocus_Body(GameState* g) {
  Player* z = g->z2;
  MenuState* m = MENU;
  ArmorIcons* slot = MENU->armorSlot;
  switch (MENU->step) {
    case 0: {
      // チップのリストが開ききったら, 今つけているチップにカーソルを合わせて出す
      MENU->closeBlocked = TRUE;
      if (m->armorSlot != NULL && slot->mode[1] > 1) {
        u8 i;
        m->cursor = (SquareCursorWidget*)CreateSquareCursor(g, FALSE, 0);
        m->listCursor = 0;
        for (i = 0; i < slot->itemCount; i++) {
          if (StatusPage_GetBodyChip(g, i) == ZERO_B4(z)->status.body) {
            MENU->listCursor = i;
            break;
          }
        }
        MENU->cursor->px = 156 - (MENU->listCursor % 3) * 16;
        MENU->cursor->py = (MENU->listCursor / 3) * 16 + 80;
        MENU->step++;
      }
      break;
    }
    case 1: {
      if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) {
        m->cursor->dead = TRUE;
        m->selectDone = TRUE;
        MENU->step++;
        if (gInput[0].pressed & B_BUTTON) {
          PlaySound(SE_NO);
        } else {
          // 属性のボディチップなら, チャージ攻撃の属性も替える
          ZERO_B4(z)->status.body = StatusPage_GetBodyChip(g, m->listCursor);
          if (ZERO_B4(z)->status.body == BODY_CHIP_THUNDER) {
            ZERO_B4(z)->status.element = ELEMENT_THUNDER;
          } else if (ZERO_B4(z)->status.body == BODY_CHIP_FLAME) {
            ZERO_B4(z)->status.element = ELEMENT_FLAME;
          } else if (ZERO_B4(z)->status.body == BODY_CHIP_ICE) {
            ZERO_B4(z)->status.element = ELEMENT_ICE;
          } else {
            ZERO_B4(z)->status.element = ELEMENT_NONE;
          }
          PlaySound(SE_YES);
        }
      } else {
        // チップは右から左へ 3 つずつ並ぶ
        u8 prev = m->listCursor;
        if (gInput[0].repeat & DPAD_LEFT) {
          m->listCursor = (prev + 1) % slot->itemCount;
        }
        if (gInput[0].repeat & DPAD_RIGHT) {
          s32 c = m->listCursor - 1;
          m->listCursor = (c + slot->itemCount) % slot->itemCount;
        }
        if ((gInput[0].repeat & (DPAD_UP | DPAD_DOWN)) && slot->itemCount > 3) {
          if (m->listCursor > 2) {
            m->listCursor -= 3;
          } else if (m->listCursor + 3 >= slot->itemCount) {
            m->listCursor = slot->itemCount - 1;
          } else {
            m->listCursor += 3;
          }
        }
        if (prev != MENU->listCursor) {
          PlaySound(SE_CURSOR);
        }
        MENU->cursor->px = 156 - (MENU->listCursor % 3) * 16;
        if (MENU->listCursor > 2) {
          MENU->cursor->py = 96;
        } else {
          MENU->cursor->py = 80;
        }
      }
      break;
    }
    case 2: {
      MENU->closeBlocked = TRUE;
      if (!m->selectDone) {
        g->mode[3] = 0;
      }
      break;
    }
  }
}

// フットチップのリストを開き, 上下左右で選んで A で装備する
static void StatusPageFocus_Foot(GameState* g) {
  Player* z = g->z2;
  MenuState* m = MENU;
  ArmorIcons* slot = MENU->armorSlot;
  switch (MENU->step) {
    case 0: {
      // チップのリストが開ききったら, 今つけているチップにカーソルを合わせて出す
      MENU->closeBlocked = TRUE;
      if (m->armorSlot != NULL && slot->mode[1] > 1) {
        u8 i;
        m->cursor = (SquareCursorWidget*)CreateSquareCursor(g, FALSE, 0);
        m->listCursor = 0;
        for (i = 0; i < slot->itemCount; i++) {
          if (StatusPage_GetFootChip(g, i) == ZERO_B4(z)->status.foot) {
            MENU->listCursor = i;
            break;
          }
        }
        MENU->cursor->px = 156 - (MENU->listCursor % 4) * 16;
        MENU->cursor->py = (MENU->listCursor / 4) * 16 + 104;
        MENU->step++;
      }
      break;
    }
    case 1: {
      if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) {
        m->cursor->dead = TRUE;
        m->selectDone = TRUE;
        MENU->step++;
        if (gInput[0].pressed & B_BUTTON) {
          PlaySound(SE_NO);
        } else {
          ZERO_B4(z)->status.foot = StatusPage_GetFootChip(g, m->listCursor);
          PlaySound(SE_YES);
        }
      } else {
        // チップは右から左へ 4 つずつ並ぶ
        u8 prev = m->listCursor;
        if (gInput[0].repeat & DPAD_LEFT) {
          m->listCursor = (prev + 1) % slot->itemCount;
        }
        if (gInput[0].repeat & DPAD_RIGHT) {
          s32 c = m->listCursor - 1;
          m->listCursor = (c + slot->itemCount) % slot->itemCount;
        }
        if ((gInput[0].repeat & (DPAD_UP | DPAD_DOWN)) && slot->itemCount > 4) {
          if (m->listCursor > 3) {
            m->listCursor -= 4;
          } else if (m->listCursor + 4 >= slot->itemCount) {
            m->listCursor = slot->itemCount - 1;
          } else {
            m->listCursor += 4;
          }
        }
        if (prev != MENU->listCursor) {
          PlaySound(SE_CURSOR);
        }
        MENU->cursor->px = 156 - (MENU->listCursor % 4) * 16;
        if (MENU->listCursor > 3) {
          MENU->cursor->py = 120;
        } else {
          MENU->cursor->py = 104;
        }
      }
      break;
    }
    case 2: {
      MENU->closeBlocked = TRUE;
      if (!m->selectDone) {
        g->mode[3] = 0;
      }
      break;
    }
  }
}

static void StatusPageFocus_Escape(GameState* g) {
  switch ((&(g->scene).menu)->step) {
    case 0: {
      (&(g->scene).menu)->step = 1;
      break;
    }
    case 1: {
      if (gInput[0].pressed & A_BUTTON) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_ESCAPE;
        g->mode[1] = MENU_FADE_OUT, g->mode[2] = MENU_PAGE_EXIT;
        PlaySound(SE_YES);
      } else if (gInput[0].pressed & B_BUTTON) {
        g->mode[3] = 0;
        PlaySound(SE_NO);
      }
      break;
    }
  }
}

// 真ん中のゼロの模型を回し, ヘッド, ボディ, フットを選んでいる間は正面に向けてその部分を光らせる
static void StatusPage_UpdateModel(GameState* g) {
  MenuState* m = MENU;
  u8 prev = m->modelAngle >> 3;  // 模型の向き (16 段階)
  u8 frame;
  // ヘッド, ボディ, フットを選んでいる間は模型を正面へ回し, 正面を向いたらその部分を光らせる
  // それ以外は模型をゆっくり回し続ける
  if (m->statusPageItem == STAT_PAGE_HEAD || m->statusPageItem == STAT_PAGE_BODY || m->statusPageItem == STAT_PAGE_FOOT) {
    if (prev != 0) {
      m->modelAngle += 8;
    } else {
      if (m->highlightPlttAnimID == 0xFF) {
        m->highlightPlttAnimID = m->statusPageItem - STAT_PAGE_HEAD;
        StartPaletteAnimation(m->highlightPlttAnimID, 0);
      } else if (m->highlightPlttAnimID != m->statusPageItem - STAT_PAGE_HEAD) {
        RemovePaletteAnimation(m->highlightPlttAnimID);
        StartPaletteAnimation(PANIM_3, 0);
        StepPaletteAnimation(PANIM_3);
        RemovePaletteAnimation(PANIM_3);
        m->highlightPlttAnimID = m->statusPageItem - STAT_PAGE_HEAD;
        StartPaletteAnimation(m->highlightPlttAnimID, 0);
      }
      StepPaletteAnimation(MENU->highlightPlttAnimID);
    }
  } else {
    m->modelAngle++;
    if (m->highlightPlttAnimID != 0xFF) {
      RemovePaletteAnimation(m->highlightPlttAnimID);
      StartPaletteAnimation(PANIM_3, 0);
      StepPaletteAnimation(PANIM_3);
      RemovePaletteAnimation(PANIM_3);
      m->highlightPlttAnimID = 0xFF;
    }
  }
  if ((s8)MENU->modelAngle < 0) {
    MENU->modelAngle = 0;
  }
  // 向きが変わったら模型の絵を読み直す, 後ろ半分は左右反転したマップで出す
  frame = MENU->modelAngle >> 3;
  if (prev != frame) {
    LoadGraphic(BG_GRAPHIC(((u8*)gZero3DFrames)[frame]), CHAR_BASE(1));
    LoadPalette(BG_PALETTE(((u8*)gZero3DFrames)[frame]), 0);
    if (gZero3DMaps[frame] != gZero3DMaps[prev]) {
      Menu_CopyBgMap(g->menuBgMap1, GetSelfRelPtr(&gBgMapOffsets[gZero3DMaps[frame]]), 12, 7);
      RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
    }
  }
}

// 画面下に, 選んでいる項目やリストで選んでいるものの説明を出す ("メインでそうびしているブキ" など)
static void StatusPage_PrintText(GameState* g) {
  Player* z = g->z2;
  switch (g->mode[3]) {
    case 0: {
      // 項目を選んでいる間は, その項目の説明
      if (MENU->statusPageItem == STAT_PAGE_ESCAPE) {
        if (FLAG(gRunProgress.progress.flags, IS_FREERUN)) {
          TextPrinter_Print(STRING(STR_ESCAPE_DESC), 1, 18);
        } else {
          TextPrinter_Print(STRING(STR_ESCAPE_NOT_ALLOWED), 1, 18);
        }
      } else {
        TextPrinter_Print(STRING(STR_EQUIP_DESC(MENU->statusPageItem)), 1, 18);
      }
      break;
    }
    case STAT_PAGE_MAIN_WEAPON + 1: {
      if (MENU->step != 0) {
        TextPrinter_Print(STRING(STR_WEAPON_NAME(MENU->listCursor)), 1, 18);
      }
      break;
    }
    case STAT_PAGE_SUB_WEAPON + 1: {
      if (MENU->step != 0) {
        TextPrinter_Print(STRING(STR_WEAPON_NAME(MENU->listCursor)), 1, 18);
      }
      break;
    }
    case STAT_PAGE_SUBTANK + 1: {
      if (MENU->step != 0) {
        u8 hp;
        TextPrinter_Print(STRING(STR_SUBTANK_ENERGY), 1, 18);
        // 2 桁になったら 1 文字右へずらす
        hp = ZERO_B4(z)->status.subtankHP[MENU->subtankSlot];
        if (hp < 10) {
          Menu_PrintNumber(hp, 12, 18);
        } else {
          Menu_PrintNumber(hp, 13, 18);
        }
      }
      break;
    }
    // 3 つとも StatusPage_GetFootChip で引いている (どれも MenuState.chipList を引くだけなので同じ)
    case STAT_PAGE_HEAD + 1: {
      if (MENU->step != 0) {
        TextPrinter_Print(STRING(STR_HEAD_CHIP_DESC(StatusPage_GetFootChip(g, MENU->listCursor))), 1, 18);
      }
      break;
    }
    case STAT_PAGE_BODY + 1: {
      if (MENU->step != 0) {
        TextPrinter_Print(STRING(STR_BODY_CHIP_DESC(StatusPage_GetFootChip(g, MENU->listCursor))), 1, 18);
      }
      break;
    }
    case STAT_PAGE_FOOT + 1: {
      if (MENU->step != 0) {
        TextPrinter_Print(STRING(STR_FOOT_CHIP_DESC(StatusPage_GetFootChip(g, MENU->listCursor))), 1, 18);
      }
      break;
    }
    case STAT_PAGE_ESCAPE + 1: {
      if (FLAG(gRunProgress.progress.flags, IS_FREERUN)) {
        TextPrinter_Print(STRING(STR_ESCAPE_CONFIRM), 1, 18);
      } else {
        TextPrinter_Print(STRING(STR_ESCAPE_NOT_ALLOWED), 1, 18);
      }
      break;
    }
  }
}

// 手に入れたヘッドチップのうち index 番目を返す, index が 0xFF ならリスト (MenuState.chipList) を作り直す
u8 StatusPage_GetHeadChip(GameState* g, u8 index) {
  Player* z = g->z2;
  if (index == 0xFF) {
    u8 n = 0;
    if (ZERO_B4(z)->status.unlockedHead & (1 << HEAD_CHIP_NONE)) {
      MENU->chipList[n] = HEAD_CHIP_NONE;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedHead & (1 << HEAD_CHIP_AUTORECOVER)) {
      MENU->chipList[n] = HEAD_CHIP_AUTORECOVER;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedHead & (1 << HEAD_CHIP_AUTOCHARGE)) {
      MENU->chipList[n] = HEAD_CHIP_AUTOCHARGE;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedHead & (1 << HEAD_CHIP_QKCHARGE)) {
      MENU->chipList[n] = HEAD_CHIP_QKCHARGE;
      n++;
    }
  } else {
    return MENU->chipList[index];
  }
  return 0xFF;
}

// 手に入れたボディチップのうち index 番目を返す, index が 0xFF ならリスト (MenuState.chipList) を作り直す
u8 StatusPage_GetBodyChip(GameState* g, u8 index) {
  Player* z = g->z2;
  if (index == 0xFF) {
    u8 n = 0;
    if (ZERO_B4(z)->status.unlockedBody & (1 << BODY_CHIP_NONE)) {
      MENU->chipList[n] = BODY_CHIP_NONE;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedBody & (1 << BODY_CHIP_LIGHT)) {
      MENU->chipList[n] = BODY_CHIP_LIGHT;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedBody & (1 << BODY_CHIP_ABSORBER)) {
      MENU->chipList[n] = BODY_CHIP_ABSORBER;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedBody & (1 << BODY_CHIP_FLAME)) {
      MENU->chipList[n] = BODY_CHIP_FLAME;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedBody & (1 << BODY_CHIP_ICE)) {
      MENU->chipList[n] = BODY_CHIP_ICE;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedBody & (1 << BODY_CHIP_THUNDER)) {
      MENU->chipList[n] = BODY_CHIP_THUNDER;
      n++;
    }
  } else {
    return MENU->chipList[index];
  }
  return 0;
}

// 手に入れたフットチップのうち index 番目を返す, index が 0xFF ならリスト (MenuState.chipList) を作り直す
u8 StatusPage_GetFootChip(GameState* g, u8 index) {
  Player* z = g->z2;
  if (index == 0xFF) {
    u8 n = 0;
    if (ZERO_B4(z)->status.unlockedFoot & (1 << FOOT_CHIP_NONE)) {
      MENU->chipList[n] = FOOT_CHIP_NONE;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedFoot & (1 << FOOT_CHIP_SPLASH)) {
      MENU->chipList[n] = FOOT_CHIP_SPLASH;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedFoot & (1 << FOOT_CHIP_DOUBLE)) {
      MENU->chipList[n] = FOOT_CHIP_DOUBLE;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedFoot & (1 << FOOT_CHIP_SHADOW)) {
      MENU->chipList[n] = FOOT_CHIP_SHADOW;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedFoot & (1 << FOOT_CHIP_QUICK)) {
      MENU->chipList[n] = FOOT_CHIP_QUICK;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedFoot & (1 << FOOT_CHIP_SPIKE)) {
      MENU->chipList[n] = FOOT_CHIP_SPIKE;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedFoot & (1 << FOOT_CHIP_FROG)) {
      MENU->chipList[n] = FOOT_CHIP_FROG;
      n++;
    }
    if (ZERO_B4(z)->status.unlockedFoot & (1 << FOOT_CHIP_ULTIMA)) {
      MENU->chipList[n] = FOOT_CHIP_ULTIMA;
      n++;
    }
  } else {
    return MENU->chipList[index];
  }
  return 0;
}

#define SWAP(a, b, temp) \
  {                      \
    temp = a;            \
    a = b;               \
    b = temp;            \
  }

// 残量の多いサブタンクが前に来るように, 2 つずつの組の中で並べ替える
static void StatusPage_SortSubtanks(Player* z) {
  u8 tmp;
  if (((&ZERO_B4(z)->status)->subtankHP[0] != 0xFF) && ((&ZERO_B4(z)->status)->subtankHP[1] != 0xFF)) {
    if ((&ZERO_B4(z)->status)->subtankHP[0] < (&ZERO_B4(z)->status)->subtankHP[1]) {
      SWAP((&ZERO_B4(z)->status)->subtankHP[0], (&ZERO_B4(z)->status)->subtankHP[1], tmp);
    }
  }
  if (((&ZERO_B4(z)->status)->subtankHP[2] != 0xFF) && ((&ZERO_B4(z)->status)->subtankHP[3] != 0xFF)) {
    if ((&ZERO_B4(z)->status)->subtankHP[2] < (&ZERO_B4(z)->status)->subtankHP[3]) {
      SWAP((&ZERO_B4(z)->status)->subtankHP[2], (&ZERO_B4(z)->status)->subtankHP[3], tmp);
    }
  }
}
