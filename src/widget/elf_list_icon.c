#include "cyberelf_collection.h"
#include "game.h"
#include "global.h"
#include "player.h"
#include "widget.h"
#include "widget_id.h"

// エルフのリストの行の右に出すアイコンの列 (work[0])
enum ElfListIconColumn {
  ELF_LIST_ICON_STATUS,  // 右の列, 装備中 (e1 / e2), 使用済み (×), 成長の残り (L1 / L2), 改造できるか
  ELF_LIST_ICON_KIND,    // 左の列, フュージョン (F) かサテライト (S) か, A はどちらにも切り替えられるエルフ
};

static void ElfListIcon_Init(Widget*);
static void ElfListIcon_Update(Widget*);
static void ElfListIcon_Die(Widget*);

const WidgetRoutine gElfListIconRoutine = {
    [ENTITY_INIT] = (void*)ElfListIcon_Init,
    [ENTITY_UPDATE] = (void*)ElfListIcon_Update,
    [ENTITY_DIE] = (void*)ElfListIcon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Widget* CreateElfListIcon(GameState* g, u8 column, u8 row) {
  Widget* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_ELF_LIST_ICON);
    p->owner = (Entity*)g;
    p->work[0] = column, p->work[1] = row;
  }
  return p;
}

static void ElfListIcon_InitStatus(Widget*);
static void ElfListIcon_InitKind(Widget*);

static void ElfListIcon_Init(Widget* p) {
  static const WidgetFunc sElfListIconInitializers[2] = {
      [ELF_LIST_ICON_STATUS] = ElfListIcon_InitStatus,
      [ELF_LIST_ICON_KIND] = ElfListIcon_InitKind,
  };
  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  (sElfListIconInitializers[p->work[0]])(p);
  ElfListIcon_Update(p);
}

static void ElfListIcon_UpdateStatus(Widget*);
static void ElfListIcon_UpdateKind(Widget*);

static void ElfListIcon_Update(Widget* p) {
  static const WidgetFunc sElfListIconUpdates[2] = {
      [ELF_LIST_ICON_STATUS] = ElfListIcon_UpdateStatus,
      [ELF_LIST_ICON_KIND] = ElfListIcon_UpdateKind,
  };

  GameState* g = (GameState*)p->owner;
  if (((&((g->scene).menu).elf)->flags.closing != 0) || g->mode[3] == 0) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if (g->mode[3] < 2) {
    p->flags &= ~DISPLAY;
  } else {
    p->flags |= DISPLAY;
    (sElfListIconUpdates[p->work[0]])(p);
  }
  UpdateSpriteAnimation(p);
}

static void ElfListIcon_Die(Widget* p) { SET_WIDGET_ROUTINE(p, ENTITY_EXIT); }

static void ElfListIcon_InitStatus(Widget* p) {
  p->pos.x = PIXEL(357);
  p->pos.y = p->work[1] * PIXEL(16) + PIXEL(16);
}

static void ElfListIcon_InitKind(Widget* p) {
  p->pos.x = PIXEL(340);
  p->pos.y = p->work[1] * PIXEL(16) + PIXEL(16);
}

// 使用済み, 装備中, 成長の残り, 改造の状態の順に見てアイコンを選ぶ
static void ElfListIcon_UpdateStatus(Widget* p) {
  GameState* g = (GameState*)p->owner;
  Player* z = g->z2;
  CyberElfID e = ELF_MENU->displayed[p->work[1]];
  if (e != ELF_NONE) {
    if (gElfFlags[e] & ELF_FLAG_USED) {
      SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 2));
    } else if (ZERO_B4(z)->status.satelites[0] == e) {
      SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 1));
    } else if (ZERO_B4(z)->status.satelites[1] == e) {
      SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 15));
    } else {
      switch (gElfBreedInfo[e].attr.bits.growthSteps - ((ElfFlagsBits*)&gElfFlags[e])->growth) {
        case 0:
          if (gElfBreedInfo[e].attr.bits.upgradeKind == ELF_UPGRADE_SWITCH) {
            SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 3));
          } else if (gElfBreedInfo[e].attr.bits.upgradeKind == ELF_UPGRADE_POWER) {
            if (gElfFlags[e] & ELF_FLAG_UPGRADED) {
              SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 0));
            } else {
              SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 6));
            }
          } else {
            SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 0));
          }
          break;
        case 1:
          SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 4));
          break;
        case 2:
          SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 5));
          break;
      }
    }
  } else {
    p->flags &= ~DISPLAY;
  }
}

// 残差は改造で切り替えた分岐の switchable の判定 1 命令のみ, 原典はそこだけビット 7 を符号で見る (lsls 24 / bge), 1 つ目の分岐は lsrs 7
// 試済: 三項演算子 (各分岐を SetSpriteAnimation 1 回にすると 53 命令), 条件を || でまとめる, 否定の向き, raw & 0x80, 育成情報をポインタに取る, e を u32, switchable を s8 のビットフィールド (1 つ目の分岐が逆に崩れる), そこだけ (s8)attr.raw < 0 にすると一致するが不自然なので採らない
NON_MATCH static void ElfListIcon_UpdateKind(Widget* p) {
#ifdef NONMATCHING_C
  GameState* g = (GameState*)p->owner;
  CyberElfID e = ELF_MENU->displayed[p->work[1]];
  if (e != ELF_NONE) {
    if (gElfBreedInfo[e].attr.bits.sateliteOnly) {
      if (gElfBreedInfo[e].attr.bits.switchable) {
        SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 17));
      } else {
        SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 8));
      }
    } else if ((gElfFlags[e] & ELF_FLAG_UPGRADED) && gElfBreedInfo[e].attr.bits.upgradeKind == ELF_UPGRADE_SWITCH) {
      if (gElfBreedInfo[e].attr.bits.switchable) {
        SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 17));
      } else {
        SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 8));
      }
    } else {
      if (gElfBreedInfo[e].attr.bits.switchable) {
        SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 16));
      } else {
        SetSpriteAnimation(p, MOTION(OM083_ELF_MENU_ICON, 7));
      }
    }
  } else {
    p->flags &= ~DISPLAY;
  }
#else
  INCFUNC("asm/func/ElfListIcon_UpdateKind.inc");
#endif
}
