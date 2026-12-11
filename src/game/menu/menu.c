#include "game/menu.h"

#include "bg.h"
#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "element.h"
#include "entity_system.h"
#include "game.h"
#include "game/play.h"
#include "gfx.h"
#include "global.h"
#include "palette.h"
#include "player.h"
#include "sprite.h"
#include "text.h"
#include "weapon.h"
#include "widget.h"

void Page_Status(GameState*);
void Page_ExSkill(GameState*);
void Page_KeyConfig(GameState*);
void Page_Elf(GameState*);

static const MenuLoopFunc sMenuPages[4] = {
    [MENU_STATUS_PAGE] = Page_Status,
    [MENU_EXSKILL_PAGE] = Page_ExSkill,
    [MENU_KEYCONFIG_PAGE] = Page_KeyConfig,
    [MENU_ELF_PAGE] = Page_Elf,
};  // 0x083862A4

static void Menu_Init(GameState*);
static void Menu_FadeIn(GameState*);
static void Menu_Update(GameState*);
static void Menu_FadeOut(GameState*);
static void Menu_Exit(GameState*);

static void Menu_UpdateUI(GameState*);

void Scene_Menu(GameState* g) {
  static const MenuLoopFunc sMenuSteps[5] = {
      [MENU_INIT] = Menu_Init,
      [MENU_FADE_IN] = Menu_FadeIn,
      [MENU_UPDATE] = Menu_Update,
      [MENU_FADE_OUT] = Menu_FadeOut,
      [MENU_EXIT] = Menu_Exit,
  };
  (sMenuSteps[g->mode[1]])(g);
  Menu_UpdateUI(g);
}

static void Menu_InitUI(GameState*);

static void Menu_Init(GameState* g) {
  Player* z;

  z = g->z2;
  g->frames = 0;
  MENU->openWeapons[0] = (ZERO_B4(z)->status).weapons[0];
  MENU->openWeapons[1] = (ZERO_B4(z)->status).weapons[1];
  MENU->openElement = (ZERO_B4(z)->status).element;
  MENU->attackMode = (ZERO_B4(z)->status).keyConfig.attackMode;
  MENU->satelites[0] = (ZERO_B4(z)->status).satelites[0];
  MENU->satelites[1] = (ZERO_B4(z)->status).satelites[1];
  MENU->usingElf = ELF_NONE;
  MENU->page = MENU_STATUS_PAGE;
  Menu_InitUI(g);
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_OBJ_ON;
  SHADOW_BGCNT(1) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(2) | BGCNT_TXT512x256;
  SET_SHADOW_BGOFS(1, 0, 0);
  (sMenuPages[MENU->page])(g);
  g->mode[1] = g->mode[2] = 1;  // mode[1] は MENU_FADE_IN, mode[2] は MENU_PAGE_UPDATE
  Menu_FadeIn(g);
}

static void Menu_FadeIn(GameState* g) {
  g->frames++;
  if (g->frames >= 16) {
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
    g->mode[1] = MENU_UPDATE;
    Menu_Update(g);
  } else {
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;
  }
  Menu_UpdateUI(g);
}

static void Menu_Update(GameState* g) {
  MENU->closeBlocked = FALSE;
  (sMenuPages[MENU->page])(g);
  if (!MENU->closeBlocked && (gInput[0].pressed & START_BUTTON)) {
    g->mode[1] = MENU_FADE_OUT, g->mode[2] = MENU_PAGE_EXIT;
  }
}

static void Menu_FadeOut(GameState* g) {
  g->frames--;
  if (g->frames == 0) {
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_BLACK;
    g->mode[1] = MENU_EXIT;
    Menu_Exit(g);
  } else {
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;
  }
}

typedef CyberElf* (*ElfCreateFunc)(Player*, u8, u8, u8);  // エルフの Entity ID ごとの生成関数, メニューで使うと決めたエルフを Menu_Exit で ElfBreedInfo.kind から引いて作る

static const ElfCreateFunc sElfCreateFuncs[13] = {
    [CYBERELF_MAX_HP] = (ElfCreateFunc)CreateMaxHPElf,
    [CYBERELF_RECOVER] = (ElfCreateFunc)CreateRecoverElf,
    [CYBERELF_NURSE_B] = (ElfCreateFunc)CreateNurseBElf,
    [CYBERELF_NURSE_B_BARRIER] = (ElfCreateFunc)CreateNurseBElf,  // CYBERELF_NURSE_B_BARRIER は CYBERELF_NURSE_B が作るエルフなので, 親の生成関数で埋めてある
    [CYBERELF_NURSE_E] = (ElfCreateFunc)CreateNurseEElf,
    [CYBERELF_5] = (ElfCreateFunc)CreateElf5,
    [CYBERELF_STAGE_EFFECT] = (ElfCreateFunc)CreateStageEffectElf,
    [CYBERELF_POWER_UP] = (ElfCreateFunc)CreatePowerUpElf,
    [CYBERELF_FOLLOWER] = (ElfCreateFunc)CreateFollowerElf,
    [CYBERELF_SEA_OTTER] = (ElfCreateFunc)CreateSeaotterElf,
    [CYBERELF_SHOOTER] = (ElfCreateFunc)CreateShooterElf,
    [CYBERELF_SHOOTER_SHOT] = (ElfCreateFunc)CreateShooterElf,  // CYBERELF_SHOOTER_SHOT は CYBERELF_SHOOTER が作るエルフなので, 親の生成関数で埋めてある
    [CYBERELF_BIRD] = (ElfCreateFunc)CreateBirdElf,
};

static void Menu_ApplyWeaponChange(GameState*);
static void Menu_CarryOverCharge(GameState*);
static void Menu_CloseWeapon(Weapon*);
static void Menu_CloseElf(CyberElf*);

// メニューを閉じるときに, 装備, 属性, サテライトエルフの変更と使ったエルフをプレイ中の状態に反映してプレイに戻る
static void Menu_Exit(GameState* g) {
  Player* z = g->z2;
  u8 i;
  Menu_ApplyWeaponChange(g);
  Menu_CarryOverCharge(g);
  if ((MENU->attackMode != ATTACK_MODE_TYPE_C) && ((ZERO_B4(z)->status).keyConfig.attackMode == ATTACK_MODE_TYPE_C)) {
    (ZERO_B4(z)->status).keyConfig.typeCWeapon = 0;
  }
  if (MENU->openElement != (ZERO_B4(z)->status).element) {
    Element_RequestGraphic((ZERO_B4(z)->status).element);
  }
  for (i = 0; i < 2; i++) {
    CyberElfID e;
    if (i == 0) {
      if (MENU->satelites[0] == (ZERO_B4(z)->status).satelites[0]) continue;
      e = (ZERO_B4(z)->status).satelites[0];
    } else {
      if (MENU->satelites[1] == (ZERO_B4(z)->status).satelites[1]) continue;
      e = (ZERO_B4(z)->status).satelites[1];
    }
    CyberElf_CreateSatelite(z, e, i);
  }
  if (MENU->usingElf != ELF_NONE) {
    sElfCreateFuncs[gElfBreedInfo[MENU->usingElf].kind](z, gElfBreedInfo[MENU->usingElf].variant, ((ElfFlagsBits*)&gElfFlags[MENU->usingElf])->upgraded, 0);
    gPause = TRUE;
  }
  if (Player_GetMaxHP(z) < (z->body).hp) {
    (z->body).hp = Player_GetMaxHP(z);
  }
  (sMenuPages[MENU->page])(g);
  KillAllWeapons(Menu_CloseWeapon);
  CyberElf_ForEach(Menu_CloseElf);
  SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_CLOSE_MENU, 0, 0));
}

static void Menu_InitUI(GameState* g) {
  Coords32* pos = &g->unk_0dc4;
  pos->x = PIXEL(DISPLAY_WIDTH / 2), pos->y = PIXEL(DISPLAY_HEIGHT / 2);
  ViewCenter_Init(&g->viewCenterUI, pos, 0, 0);
  Renderer_Init(&g->rendererUI);
  Renderer_SetViewCenter(&g->rendererUI, &g->viewCenterUI);
  InitWidgetHeader(&g->entityHeaders[ENTITY_WIDGET], gWidgets, ARRAY_COUNT(gWidgets));
}

static void Menu_UpdateUI(GameState* g) {
  g->unk_0dc4.x = PIXEL(SHADOW_BGHOFS(1) & 0x1FF) + PIXEL(120);
  Renderer_Clear(&g->rendererUI);
  UpdateEntities(gWidgetHeaderPtr);
  DrawEntity(gWidgetHeaderPtr, &g->rendererUI);
  Renderer_Flush(&g->rendererUI);
}

// メニューで変えた装備を mainCopy, subCopy に反映する, 開いたときから残った武器は元の並びを保つ
static void Menu_ApplyWeaponChange(GameState* g) {
  Player* z = g->z2;
  if (MENU->openWeapons[0] == (ZERO_B4(z)->status).weapons[0]) {
    if (ZERO_B4(z)->mainCopy == (ZERO_B4(z)->status).weapons[0]) {
      ZERO_B4(z)->subCopy = (ZERO_B4(z)->status).weapons[1];
    } else {
      ZERO_B4(z)->mainCopy = (ZERO_B4(z)->status).weapons[1];
    }
  } else if (MENU->openWeapons[1] == (ZERO_B4(z)->status).weapons[1]) {
    if (ZERO_B4(z)->subCopy == MENU->openWeapons[1]) {
      ZERO_B4(z)->mainCopy = (ZERO_B4(z)->status).weapons[0];
    } else {
      ZERO_B4(z)->subCopy = (ZERO_B4(z)->status).weapons[0];
    }
  } else if (MENU->openWeapons[0] == (ZERO_B4(z)->status).weapons[1]) {
    if (MENU->openWeapons[1] != (ZERO_B4(z)->status).weapons[0]) {
      if (ZERO_B4(z)->mainCopy == (ZERO_B4(z)->status).weapons[1]) {
        ZERO_B4(z)->subCopy = (ZERO_B4(z)->status).weapons[0];
      } else {
        ZERO_B4(z)->mainCopy = (ZERO_B4(z)->status).weapons[0];
      }
    }
  } else if (MENU->openWeapons[1] == (ZERO_B4(z)->status).weapons[0]) {
    if (ZERO_B4(z)->mainCopy == MENU->openWeapons[1]) {
      ZERO_B4(z)->subCopy = (ZERO_B4(z)->status).weapons[1];
    } else {
      ZERO_B4(z)->mainCopy = (ZERO_B4(z)->status).weapons[1];
    }
  } else {
    ZERO_B4(z)->mainCopy = (ZERO_B4(z)->status).weapons[0];
    ZERO_B4(z)->subCopy = (ZERO_B4(z)->status).weapons[1];
  }
}

// 武器ごとの Zero_b4.unequippedWeapons のビット
static const u8 sWeaponBits[4] = {1 << WEAPON_BUSTER, 1 << WEAPON_SABER, 1 << WEAPON_ROD, 1 << WEAPON_SHIELD};

// メニューで外した武器を unequippedWeapons に記録し, メインとサブを入れ替えた武器はチャージ中の状態を引き継ぐ (それ以外は捨てる)
static void Menu_CarryOverCharge(GameState* g) {
  Player* z = g->z2;
  bool8 mainCharging = ZERO_B4(z)->mainAttacking;
  bool8 subCharging = ZERO_B4(z)->subAttacking;
  u8 mainCharge = (ZERO_B4(z)->status).charge[0];
  u8 subCharge = (ZERO_B4(z)->status).charge[1];
  if (MENU->openWeapons[0] != (ZERO_B4(z)->status).weapons[0]) {
    if (MENU->openWeapons[0] != (ZERO_B4(z)->status).weapons[1]) {
      ZERO_B4(z)->unequippedWeapons |= UNEQUIPPED_MENU_CLOSED;
      ZERO_B4(z)->unequippedWeapons |= sWeaponBits[MENU->openWeapons[0]];
    }
    if (MENU->openWeapons[1] == (ZERO_B4(z)->status).weapons[0]) {
      ZERO_B4(z)->mainAttacking = subCharging;
      (ZERO_B4(z)->status).charge[0] = subCharge;
    } else {
      ZERO_B4(z)->mainAttacking = FALSE;
      (ZERO_B4(z)->status).charge[0] = 0;
    }
  }
  if (MENU->openWeapons[1] != (ZERO_B4(z)->status).weapons[1]) {
    if (MENU->openWeapons[1] != (ZERO_B4(z)->status).weapons[0]) {
      ZERO_B4(z)->unequippedWeapons |= UNEQUIPPED_MENU_CLOSED;
      ZERO_B4(z)->unequippedWeapons |= sWeaponBits[MENU->openWeapons[1]];
    }
    if (MENU->openWeapons[0] == (ZERO_B4(z)->status).weapons[1]) {
      ZERO_B4(z)->subAttacking = mainCharging;
      (ZERO_B4(z)->status).charge[1] = mainCharge;
    } else {
      ZERO_B4(z)->subAttacking = FALSE;
      (ZERO_B4(z)->status).charge[1] = 0;
    }
  }
}

/**
 * @return TRUE: B,L,Rのいずれかが押されてメニューが遷移, FALSE: 何もなし
 */
bool8 Menu_TrySlidePage(GameState* g) {
  if (gInput[0].pressed & B_BUTTON) {
    g->mode[1] = MENU_FADE_OUT, g->mode[2] = MENU_PAGE_EXIT;
    return TRUE;
  }
  if (gInput[0].pressed & L_BUTTON) {
    MENU->nextPage = (MENU->page + 3) & 3;
    g->mode[2] = MENU_PAGE_INIT;
    (sMenuPages[MENU->nextPage])(g);
    PlaySound(SE_MENU_SLIDE);
    return TRUE;
  }
  if (gInput[0].pressed & R_BUTTON) {
    MENU->nextPage = (MENU->page + 1) & 3;
    g->mode[2] = MENU_PAGE_INIT;
    (sMenuPages[MENU->nextPage])(g);
    PlaySound(SE_MENU_SLIDE);
    return TRUE;
  }
  return FALSE;
}

/**
 * @brief dstが BGMap の (0, 0) としたときに (xタイル ,yタイル) を左上として転送する
 * @param dst BGMap (0, 0) point
 * @param x Start X Tile
 * @param y Start Y Tile
 */
// 残差は src を読む前に r4 へ写すかどうかだけ (原典は src を r4 に写して w と h を読み, そのまま +8 して絵のデータを指す), dst = dst + y * 32 + x で y と x を別々に足す所は一致した
// 試済: 添字を (y + i) * 32 + x + j にする (悪化), dst += y * 32 + x (x を先に y * 32 に足してしまう)
NON_MATCH void Menu_CopyBgMap(BgMapEntry* dst, BgMapHeader* src, u8 x, u8 y) {
#ifdef NONMATCHING_C
  u8 w = src->w;
  u8 h = src->h;
  u16* p = (u16*)(src + 1);
  u8 i, j;
  dst = dst + y * 32 + x;
  for (i = 0; i < h; i++) {
    u16* line = &dst[i * 32];
    for (j = 0; j < w; j++) {
      line[j] = *p++;
    }
  }
#else
  INCFUNC("asm/func/Menu_CopyBgMap.inc");
#endif
}

void Menu_PrintNumber(u16 n, u8 x, u8 y) {
  u8 i = 0;
  while (TRUE) {
    u16 digit = n % 10;
    TextPrinter_Print(gStrNumber(digit), x - i, y);
    n /= 10;
    if (n == 0) {
      break;
    }
    i++;
  }
}

struct SoulLauncher;

void ZBuster_MenuExit(Weapon*);
void MenuExit_ShieldGuard(WeaponCommon*);
void ShieldFly_MenuExit(Weapon*);
void MenuExit_ReflectLaser(Weapon*);
void SoulLauncher_MenuExit(struct SoulLauncher*);
void MenuExit_BurstShot(Weapon*);
void BlizzardArrow_MenuExit(Weapon*);
void ThrowBlade_MenuExit(Weapon*);
void MenuExit_ShieldSweep(WeaponCommon*);
void RodHitBurst_MenuExit(WeaponCommon*);
void SmashElec_MenuExit(Weapon*);
void MenuExit_ShieldSweepElec(Weapon*);

// メニューを閉じるときに, 出ている武器ごとの後始末をする
static void Menu_CloseWeapon(Weapon* p) {
  static const WeaponFunc sWeaponMenuExits[WEAPON_MOVE_COUNT] = {
      [WEAPON_MOVE_Z_BUSTER] = (void*)ZBuster_MenuExit,
      [WEAPON_MOVE_SHIELD_GUARD] = (void*)MenuExit_ShieldGuard,
      [WEAPON_MOVE_SHIELD_FLY] = (void*)ShieldFly_MenuExit,
      [WEAPON_MOVE_REFLECT_LASER] = (void*)MenuExit_ReflectLaser,
      [WEAPON_MOVE_SOUL_LANCHER] = (void*)SoulLauncher_MenuExit,
      [WEAPON_MOVE_BURST_SHOT] = (void*)MenuExit_BurstShot,
      [WEAPON_MOVE_BLIZZARD_ARROW] = (void*)BlizzardArrow_MenuExit,
      [WEAPON_MOVE_ZANEIDAN] = (void*)ThrowBlade_MenuExit,
      [WEAPON_MOVE_SHIELD_SWEEP] = (void*)MenuExit_ShieldSweep,
      [WEAPON_MOVE_ROD_HIT_BURST] = (void*)RodHitBurst_MenuExit,
      [WEAPON_MOVE_RAKUSAIGA] = (void*)SmashElec_MenuExit,
      [WEAPON_MOVE_SHIELD_SWEEP_ELEC] = (void*)MenuExit_ShieldSweepElec,
  };
  if (sWeaponMenuExits[p->id] != NULL) {
    (sWeaponMenuExits[p->id])(p);
  }
}

// メニューを閉じるときに, 出ているエルフごとの後始末をする
static void Menu_CloseElf(CyberElf* p) {
  static const CyberElfFunc sElfMenuExits[13] = {
      [CYBERELF_NURSE_B] = (void*)NurseB_MenuExit,
      [CYBERELF_NURSE_E] = (void*)NurseE_MenuExit,
      [CYBERELF_FOLLOWER] = (void*)FollowerElf_MenuExit,
      [CYBERELF_SEA_OTTER] = (void*)SeaOtterElf_MenuExit,
      [CYBERELF_SHOOTER] = (void*)ShooterElf_MenuExit,
      [CYBERELF_BIRD] = (void*)BirdElf_MenuExit,
  };  // 0x08386344

  if (sElfMenuExits[p->id] != NULL) {
    (sElfMenuExits[p->id])(p);
  }
}
