#include "cyberelf_collection.h"
#include "game.h"
#include "gfx.h"
#include "global.h"
#include "graphic.h"
#include "graphics/elf_mugshot.h"
#include "palette.h"
#include "player.h"
#include "widget.h"
#include "widget_id.h"

extern const ColorGraphic gCyberElfCategoryIcons[];

static const u8 sElfMugshotIDs[CYBERELF_LENGTH];

// エルフのアイコンの状態 (mode[1])
enum ElfIconMode {
  ELF_ICON_LOAD,       // 今のページに合わせて絵を読み込む
  ELF_ICON_LIST,       // リストのカーソルにあるエルフの顔
  ELF_ICON_CATEGORY,   // タブで選んでいるエルフの種類のアイコン
  ELF_ICON_SATELLITE,  // サテライトエルフの顔
};

static void ElfIcon_Init(Widget*);
static void ElfIcon_Update(Widget*);
static void ElfIcon_Die(Widget*);

const WidgetRoutine gElfIconRoutine = {
    [ENTITY_INIT] = (void*)ElfIcon_Init,
    [ENTITY_UPDATE] = (void*)ElfIcon_Update,
    [ENTITY_DIE] = (void*)ElfIcon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080E7E5C
Widget* CreateElfIcon(GameState* g) {
  Widget* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_ELF_ICON);
    p->owner = (void*)g;
    p->work[0] = 0, p->work[1] = 0;
  }
  return p;
}

static void ElfIcon_Init(Widget* p) {
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  gObjectTilenums[OM143_CYBERELF_ICON] = 863, gObjectPalIDs[OM143_CYBERELF_ICON] = 11;
  EnableSpriteAnimation_Normal(p);
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM143_CYBERELF_ICON, 0));
  SET_FACING_2(p, FALSE);
  p->pos.x = PIXEL(404), p->pos.y = PIXEL(19);
  ElfIcon_Update(p);
}

// 304 対 300 命令, 顔の絵とパレットを ELF_MUGSHOT_GRAPHIC / ELF_MUGSHOT_PALETTE で引くと (1) パレットを表の先頭 +12 の定数から引き直す所は一致 (47 → 39 hunk)
// 残差は (2) 原典は衛星エルフ 1 と 2 で本体を 2 回書いて cross-jump でまとめたような形 (else-if で ELF_MENU を r5 に入れ直す) と, それに伴う p / g / ELF_MENU のレジスタのずれ
// 試済: 本体を if の腕ごとに 2 回書く (break の位置 2 通り, どちらも 346 命令でまとめられない), ELF_MENU をローカル変数に取る位置 16 通り, 未: ZERO_B4(z)->status と gElfMugshotGraphics の型が固まってから見直す
NON_MATCH static void ElfIcon_Update(Widget* p) {
#ifdef NONMATCHING_C
  GameState* g = (GameState*)p->owner;
  Player* z = g->z2;
  CyberElfID e;

  if (ELF_MENU->flags.closing) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  ForceEntityPalette(p, 11);
  switch (p->mode[1]) {
    case ELF_ICON_LOAD:
      p->flags &= ~DISPLAY;
      if (g->mode[3] == 0) {
        if (ELF_MENU->mode == 0 && ZERO_B4(z)->status.satelites[0] != ELF_NONE) {
          e = ZERO_B4(z)->status.satelites[0];
        } else if (ELF_MENU->mode == 1 && ZERO_B4(z)->status.satelites[1] != ELF_NONE) {
          e = ZERO_B4(z)->status.satelites[1];
        } else {
          break;
        }
        p->work[0] = sElfMugshotIDs[e] - ((ElfFlagsBits*)&gElfFlags[e])->growth;
        RequestGraphicTransfer(ELF_MUGSHOT_GRAPHIC(p->work[0]), (void*)((863 - ELF_MUGSHOT_GRAPHIC(p->work[0])->tileId) * 32 + 0x10000));
        LoadPalette(ELF_MUGSHOT_PALETTE(p->work[0]), (11 - ELF_MUGSHOT_PALETTE(p->work[0])->dst) * 32 + 512);
        p->work[0] = ELF_MENU->mode;
        p->mode[1] = ELF_ICON_SATELLITE;
        break;
      } else if (g->mode[3] == 2) {
        p->work[0] = ELF_MENU->tab;
        RequestGraphicTransfer(&gCyberElfCategoryIcons[ELF_MENU->tab].g, (void*)((863 - gCyberElfCategoryIcons[ELF_MENU->tab].g.tileId) * 32 + 0x10000));
        LoadPalette(&gCyberElfCategoryIcons[ELF_MENU->tab].pal, (11 - gCyberElfCategoryIcons[ELF_MENU->tab].pal.dst) * 32 + 512);
        p->mode[1] += 2;
        break;
      } else if (g->mode[3] != 3) {
        break;
      }
      e = ELF_MENU->displayed[ELF_MENU->cursor];
      p->work[0] = sElfMugshotIDs[e] - ((ElfFlagsBits*)&gElfFlags[e])->growth;
      if (e == ELF_NONE) {
        break;
      }
      RequestGraphicTransfer(ELF_MUGSHOT_GRAPHIC(p->work[0]), (void*)((863 - ELF_MUGSHOT_GRAPHIC(p->work[0])->tileId) * 32 + 0x10000));
      LoadPalette(ELF_MUGSHOT_PALETTE(p->work[0]), (11 - ELF_MUGSHOT_PALETTE(p->work[0])->dst) * 32 + 512);
      p->mode[1]++;
      FALLTHROUGH;

    case ELF_ICON_LIST: {
      u16 icon;
      p->flags |= DISPLAY;
      UpdateSpriteAnimation(p);
      if (g->mode[3] == 3) {
        e = ELF_MENU->displayed[ELF_MENU->cursor];
        icon = sElfMugshotIDs[e] - ((ElfFlagsBits*)&gElfFlags[e])->growth;
        if (gElfFlags[e] & ELF_FLAG_USED) {
          if (ZERO_B4(z)->status.playerGameMode == GAMEMODE_ULTIMATE) {
            if (!CyberElf_IsPermanent(e)) {
              ForceEntityPalette(p, 12);
            }
          } else {
            ForceEntityPalette(p, 12);
          }
        }
        if (p->work[0] == icon) {
          break;
        }
      }
      p->mode[1] = 0;
      break;
    }

    case ELF_ICON_CATEGORY:
      p->flags |= DISPLAY;
      UpdateSpriteAnimation(p);
      if (g->mode[3] != 2 || p->work[0] != ELF_MENU->tab) {
        p->mode[1] = 0;
      }
      break;

    case ELF_ICON_SATELLITE:
      p->flags |= DISPLAY;
      UpdateSpriteAnimation(p);
      if (p->work[0] != ELF_MENU->mode || g->mode[3] != 0) {
        p->mode[1] = 0;
      }
      break;
  }
#else
  INCFUNC("asm/func/ElfIcon_Update.inc");
#endif
}

static void ElfIcon_Die(Widget* p) { SET_WIDGET_ROUTINE(p, ENTITY_EXIT); }

// エルフの顔の絵 (gElfMugshotGraphics) の番号, 成長した段階の数を引いて使う
static const u8 sElfMugshotIDs[CYBERELF_LENGTH] = {
    2,  4,  4,  4,  4,  6,  6,  47, 47, 4,  4,  4,  4,  4,  4,  4,  4,  10, 10, 10, 10, 10, 10, 6,  6,  12, 12, 15, 17, 19, 21, 23, 24, 24, 25, 25, 26,
    26, 27, 27, 30, 31, 33, 33, 33, 33, 33, 33, 34, 34, 34, 34, 35, 36, 36, 36, 36, 36, 38, 38, 38, 39, 39, 39, 39, 39, 41, 41, 41, 42, 42, 42, 42, 42,
};  // 0x08372198
