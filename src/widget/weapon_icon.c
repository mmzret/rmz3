#include "bg.h"
#include "camera.h"
#include "entity.h"
#include "entity_pool.h"
#include "game.h"
#include "global.h"
#include "player.h"
#include "quake.h"
#include "stagerun.h"
#include "vm.h"
#include "widget.h"
#include "widget_id.h"
#include "world.h"

static void WeaponIcon_Init(Widget*);
static void WeaponIcon_Update(Widget*);
static void WeaponIcon_Die(Widget*);

const WidgetRoutine gWeaponIconRoutine = {
    [ENTITY_INIT] = (void*)WeaponIcon_Init,
    [ENTITY_UPDATE] = (void*)WeaponIcon_Update,
    [ENTITY_DIE] = (void*)WeaponIcon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWidget,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static const MotionID sWeaponIconMotions[WEAPON_KINDS] = {
    [WEAPON_BUSTER] = MOTION(OM014_CHIPICON, 0),
    [WEAPON_SABER] = MOTION(OM014_CHIPICON, 1),
    [WEAPON_ROD] = MOTION(OM014_CHIPICON, 2),
    [WEAPON_SHIELD] = MOTION(OM014_CHIPICON, 3),
};

// isItem は装備を選ぶリストの項目として作ったか (選び終えると消える)
Widget* CreateWeaponIcon(GameState* g, WeaponIDu8 weapon, bool8 isSubWeapon, bool8 isItem) {
  Widget* p = AllocEntityLast(gWidgetHeaderPtr);
  if (p != NULL) {
    INIT_WIDGET_ROUTINE(p, WIDGET_WEAPON_ICON);
    p->owner = (Entity*)g;
    p->work[0] = weapon, p->work[1] = isSubWeapon, p->work[3] = isItem;
  }
  return p;
}

static void WeaponIcon_Init(Widget* p) {
  s32 x, y;

  SET_WIDGET_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, sWeaponIconMotions[p->work[0]]);
  SET_FACING_2(p, FALSE);

  p->pos.x = PIXEL(68);
  if (p->work[1] != 0) {
    p->pos.y = PIXEL(80);  // sub
  } else {
    p->pos.y = PIXEL(56);  // main
  }

  p->work[2] = 0;
  if (p->work[3] != 0) {
    p->spr.oam.priority = 1;
    p->mode[1] = 2;
  } else {
    p->spr.oam.priority = 0;
  }

  (*UNK_COORD(p)) = p->pos;
  WeaponIcon_Update(p);
}

// 装備している武器を出し, その欄を選ぶとほかの武器のアイコンを作って右へ広げる
static void WeaponIcon_Update(Widget* p) {
  GameState* g = (GameState*)p->owner;
  Player* z = g->z2;

  if (MENU->exiting) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  p->pos = (*UNK_COORD(p));
  switch (p->mode[1]) {
    case 0:
      if (p->work[1]) {
        if (p->work[0] != ZERO_B4(z)->status.weapons[1]) {
          p->work[0] = ZERO_B4(z)->status.weapons[1];
          SetSpriteAnimation(p, sWeaponIconMotions[p->work[0]]);
        }
        if (g->mode[3] == STAT_PAGE_SUB_WEAPON + 1) {
          p->mode[1]++;
        }
      } else {
        if (p->work[0] != ZERO_B4(z)->status.weapons[0]) {
          p->work[0] = ZERO_B4(z)->status.weapons[0];
          SetSpriteAnimation(p, sWeaponIconMotions[p->work[0]]);
        }
        if (g->mode[3] == STAT_PAGE_MAIN_WEAPON + 1) {
          p->mode[1]++;
        }
      }
      break;

    case 1: {
      u8 i;
      u8 n;
      if (ZERO_B4(z)->status.unlockedWeapon & ((1 << WEAPON_ROD) | (1 << WEAPON_SHIELD))) {
        n = 4;
      } else {
        n = 2;  // バスターとセイバー
      }
      for (i = 0; i < n; i++) {
        if (i != p->work[0]) {
          CreateWeaponIcon(g, i, p->work[1], TRUE);
        }
      }
      p->mode[1]++;
      FALLTHROUGH;
    }

    case 2:
      p->work[2]++;
      p->pos.x += p->work[0] * PIXEL(2);
      if (p->work[2] >= 8) {
        p->mode[1]++;
      }
      break;

    case 3:
      if (MENU->selectDone) {
        p->mode[1]++;
      }
      break;

    case 4:
      if (p->work[1]) {
        if (p->work[0] == ZERO_B4(z)->status.weapons[1]) {
          p->spr.oam.priority = 0;
        } else {
          p->spr.oam.priority = 1;
        }
      } else {
        if (p->work[0] == ZERO_B4(z)->status.weapons[0]) {
          p->spr.oam.priority = 0;
        } else {
          p->spr.oam.priority = 1;
        }
      }
      p->mode[1]++;
      FALLTHROUGH;

    case 5:
      p->work[2]--;
      p->pos.x -= p->work[0] * PIXEL(2);
      if (p->work[2] == 0) {
        if (p->work[3]) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          SET_WIDGET_ROUTINE(p, ENTITY_DISAPPEAR);
        } else {
          if (p->work[1]) {
            p->work[0] = ZERO_B4(z)->status.weapons[1];
          } else {
            p->work[0] = ZERO_B4(z)->status.weapons[0];
          }
          SetSpriteAnimation(p, sWeaponIconMotions[p->work[0]]);
          p->spr.oam.priority = 0;
          MENU->selectDone = FALSE;
          p->mode[1] = 0;
        }
      }
      break;
  }
  UpdateSpriteAnimation(p);
  (*UNK_COORD(p)) = p->pos;
  if (SHADOW_BGHOFS(1) > 256) p->pos.x += PIXEL(512);
}

static void WeaponIcon_Die(Widget* p) { SET_WIDGET_ROUTINE(p, ENTITY_EXIT); }
