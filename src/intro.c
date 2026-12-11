#include "intro.h"

#include "bg.h"
#include "blend.h"
#include "game.h"
#include "game/play.h"
#include "gfx.h"
#include "global.h"
#include "graphic.h"
#include "graphics/object.h"
#include "input.h"
#include "intr.h"
#include "memory.h"
#include "messages.h"
#include "mod.h"
#include "mosaic.h"
#include "motion.h"
#include "msg_window.h"
#include "palette.h"
#include "palette_animation.h"
#include "process.h"
#include "sio/core.h"
#include "sio/ecard.h"
#include "sound.h"
#include "sprite.h"
#include "sram.h"
#include "system_data.h"
#include "text.h"
#include "window.h"

COMMON_DATA Intro gIntro = {};  // 0x02030900
COMMON_DATA u32 gUnkMmbn4 = 0;  // 0x02030B54

typedef void (*IntroLoopFunc)(Intro*);

extern const Graphic gGraphic_Capcom;
extern const Palette gPalette_Capcom;

extern const Graphic gGraphic_Inti;
extern const Palette gPalette_Inti;

extern const Graphic gGraphic_TitleScreen;
extern const Palette gPalette_TitleScreen;

extern const Graphic gGraphic_TitleZero;
extern const Palette gPalette_TitleZero;
extern const Graphic gGraphic_TitleCiel;
extern const Palette gPalette_TitleCiel;

extern const Graphic gGraphic_OpeningAnim1;
extern const Palette gPalette_OpeningAnim1;
extern const Graphic gGraphic_OpeningAnim2;
extern const Palette gPalette_OpeningAnim2;

static const u8 sECardMinigameKeyIDs[7];
extern const MsgID ModCardMsgIDs[120];
extern const u8 MaybeCharTable[122];
extern const MsgID UnlockMinigameMsgIDs[7];
static const s32 sLogoLetterWaypointX[8];
static const Coords32 sLogoLetterPositions[8];
static const Coords32 sLogoLetterOffsets[4];

static void Intro_CapcomInti(Intro*);
static void Intro_ComeBackTitle(Intro*);
static void Intro_DemoPlay1(Intro*);
static void Intro_DemoPlay2(Intro*);
static void Intro_TitleScreen(Intro*);
static void Intro_StartMainGame(Intro*);
static void Intro_Minigame(Intro*);

/*
  Process の1つ
  無限ループとして、 sIntroLoops を実行し続ける
  ただし、 sIntroLoops の実行後は RunScheduler に処理を戻し、別のProcessを挟む
*/
void Process_Intro(Process* p) {
  static const IntroLoopFunc sIntroLoops[7] = {
      [INTRO_CAPCOM_INTI] = Intro_CapcomInti,
      [INTRO_COME_BACK_TITLE] = Intro_ComeBackTitle,
      [INTRO_DEMO_PLAY1] = Intro_DemoPlay1,
      [INTRO_DEMO_PLAY2] = Intro_DemoPlay2,
      [INTRO_TITLE_SCREEN] = Intro_TitleScreen,
      [INTRO_START_MAIN_GAME] = Intro_StartMainGame,
      [INTRO_MINIGAME] = Intro_Minigame,
  };
  FUN_08002428(p);
  do {
    sIntroLoops[gIntro.mode[0]](&gIntro);
    SwitchProcess(TRUE);
  } while (TRUE);
}

void Intro_SetMode(Intro* p, u32 mode) {
  *(u32*)(&p->mode) = mode;
  *(u32*)(&p->titleFrame) = 0;
}

static void Intro_InitGameSavedata(Intro*);

static void Intro_CapcomInti(Intro* p) {
  if (gInput[0].pressed) {
    p->titleFrame = 3;
  }
  switch (p->mode[1]) {
    case 0: {
      Intro_InitGameSavedata(p);
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= (DISPCNT_BG0_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
      SHADOW_BGCNT(3) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(2);
      SET_SHADOW_BGOFS(3, 0, 0);
      gPaletteManager.buf[0] = RGB_BLACK;
      LoadGraphic(&gGraphic_Capcom, (void*)0x4000);
      LoadPalette(&gPalette_Capcom, 0);
      Bg_LoadMap(USE_BG3, gBgMapOffsets, BG_CAPCOM, 0, 0);
      p->titleFrame = 0;
      p->frame = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      p->frame += 1 + p->titleFrame;
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_WHITE - p->frame;
      if (p->frame < 32) {
        break;
      }
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
      p->frame = 120;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 2: {
      p->frame--;
      if ((p->frame != 0) && (p->titleFrame == 0)) {
        break;
      }
      p->frame = 32;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3: {
      p->frame -= 1 + p->titleFrame;
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = p->frame;
      if (p->frame > 0) {
        break;
      }
      LoadGraphic(&gGraphic_Inti, (void*)CHAR_BASE(3));
      LoadPalette(&gPalette_Inti, 0);
      Bg_LoadMap(USE_BG3, gBgMapOffsets, BG_INTI, 0, 0);
      p->frame = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 4: {
      p->frame += 1 + p->titleFrame;
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = p->frame;
      if (p->frame < 32) {
        break;
      }
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
      p->frame = 120;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 5: {
      p->frame--;
      if ((p->frame != 0) && (p->titleFrame == 0)) {
        break;
      }
      p->frame = 32;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 6: {
      p->frame -= 1 + p->titleFrame;
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = p->frame;
      if (p->frame > 0) {
        break;
      }
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
      gVideoRegBuffer.dispcnt &= 0xC7FF;
      Intro_SetMode(p, INTRO_TITLE_SCREEN);
      break;
    }
  }
}

// ソフトリセット時、セーブデータ選択画面でBボタンを押した時
static void Intro_ComeBackTitle(Intro* p) {
  Intro_InitGameSavedata(p);
  Intro_SetMode(p, INTRO_TITLE_SCREEN);
}

static void Intro_InitGameSavedata(Intro* p) {
  s16 sector;

  SystemData_Load();
  p->saveOK = FALSE;
  sector = 0;
  do {
    if (Sram_ValidateSector(sector, sizeof(GameSaveData))) p->saveOK = 1;
    sector++;
  } while (sector < GAME_SECTOR_NUM);
}

// デモプレイ1 (ゲームのプロローグを垂れ流して、プレイヤーが A,B,START のいずれかを押すとタイトルに戻る)
static void Intro_DemoPlay1(Intro* p) {
  switch (p->mode[1]) {
    case 0: {
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
      gPaletteManager.post_process = NULL;
      RemoveAllPaletteAnimations();
      gBlendRegBuffer.bldcnt = 0;
      gWindowRegBuffer.dispcnt = 0;
      gWindowRegBuffer.winin[2] = 0xFF;
      gMOSAIC = 0x0;
      gPaletteManager.buf[0] = RGB_BLACK;
      TextPrinter_LoadAsciiFont();
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      SwitchProcess(1);
      SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_START_DEMO_PLAY, 0, 0));
      gGameState.save.stageID = ST_SPACECRAFT;
      ResetProcess(1, Process_Game);  // P0 は このプロセスで使っているので デモプレイは P1 で実行される
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (gInput[0].pressed & (A_BUTTON | B_BUTTON | START_BUTTON)) {
        disableProcess(1);
      } else {
        gInput[0].repeat = gInput[0].pressed = gInput[0].held = 0;
      }
      if (gProcessManager.processes[1].status == PROCESS_DISABLED) {
        gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
        gPaletteManager.post_process = NULL;
        RemoveAllPaletteAnimations();
        gBlendRegBuffer.bldcnt = 0;
        gWindowRegBuffer.dispcnt = 0;
        gWindowRegBuffer.winin[2] = 0xFF;
        gMOSAIC = 0x0;
        gPaletteManager.buf[0] = RGB_BLACK;
        TextPrinter_LoadAsciiFont();
        StopAllMusics();
        p->demoID++;
        Intro_SetMode(&gIntro, INTRO_COME_BACK_TITLE);
        exec(Process_SoftReset);
      }
      break;
    }
    default: {
      break;
    }
  }
}

static const InputBits sDemoplayKeyInputs_Volcano[144] = {
    0x0000, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC02, 0xFE12, 0xFE13, 0xFE12, 0xFF12, 0xFE12, 0xFC12, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFC02, 0xFE12, 0xFE13, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFC02, 0xFC12, 0xFE12,
    0xFF12, 0xFE12, 0xFC02, 0xFC22, 0xFE22, 0xFC22, 0xFC02, 0xFC12, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC02, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFE12, 0xFC12, 0xFC02, 0xFC00, 0xFC02, 0xFC12, 0xFC92, 0xFC82, 0xFCA2, 0xFC22, 0xFD22,
    0xFC22, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFE10, 0xFC12, 0xFC02, 0xFC12, 0xFE12, 0xFC12, 0xFE12, 0xFC12, 0xFC02, 0xFD02, 0xFC02, 0xFD02, 0xFC02, 0xFC03, 0xFC13, 0xFC93, 0xFC92, 0xFC90, 0xFC80, 0xFC82, 0xFCA2, 0xFC22, 0xFE23,
    0xFE22, 0xFC22, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFE93, 0xFE92, 0xFE90, 0xFE80, 0xFE82, 0xFE92, 0xFC92, 0xFE92, 0xFE12, 0xFE13, 0xFC12, 0xFC02, 0xFE12, 0xFC12, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFC02, 0xFC12, 0xFE12,
    0xFE13, 0xFE12, 0xFC12, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFC02, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
};
static const u8 sDemoplayFrames_Volcano[144] = {
    0, 36, 2, 2, 10, 20, 90, 3, 6, 4, 11, 9,  1,  8,  1,  3,  15, 13, 6, 195, 4,  21, 7, 19, 2, 1, 8,  1, 3, 11, 1,  12, 10,  26, 1, 24, 14, 12, 1,  2,  14, 16, 9, 4, 23, 7,  13, 24, 46, 4, 4,  28, 54, 2,  1, 2, 1,  9,  38, 8,  1, 18, 18, 1,  4, 2, 26, 4, 19, 5, 32, 31,
    5, 5,  5, 6, 62, 8,  10, 1, 1, 3, 1,  17, 12, 10, 13, 10, 4,  14, 3, 9,   44, 3,  3, 2,  2, 1, 42, 8, 2, 1,  28, 21, 174, 23, 1, 6,  2,  3,  17, 12, 2,  11, 1, 4, 17, 15, 3,  8,  1,  2, 18, 14, 2,  10, 1, 3, 20, 11, 2,  12, 1, 2,  18, 12, 3, 5, 0,  0, 0,  0, 0,  0,
};

static const InputBits sDemoplayKeyInputs_Ocean[160] = {
    0x0000, 0xFC02, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFC13, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFE12, 0xFC12, 0xFC02, 0xFC12, 0xFC02, 0xFC12, 0xFC02, 0xFE22, 0xFE23, 0xFE22, 0xFC22, 0xFC02, 0xFE12, 0xFE13, 0xFE12, 0xFE92, 0xFCA2, 0xFC22, 0xFC92, 0xFD12,
    0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFE12, 0xFC12, 0xFE12, 0xFE13, 0xFC13, 0xFC12, 0xFC02, 0xFC22, 0xFD22, 0xFD02, 0xFC02, 0xFC22, 0xFC02, 0xFC03, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFC13, 0xFC12, 0xFD12, 0xFC12, 0xFC22, 0xFC20, 0xFC00,
    0xFC02, 0xFC12, 0xFE12, 0xFC12, 0xFC02, 0xFC22, 0xFC62, 0xFC42, 0xFC12, 0xFD02, 0xFC02, 0xFC12, 0xFE12, 0xFC12, 0xFE12, 0xFC12, 0xFE12, 0xFC10, 0xFC02, 0xFC12, 0xFE12, 0xFC12, 0xFC22, 0xFC02, 0xFC03, 0xFD03, 0xFD13, 0xFC13, 0xFC12, 0xFE12, 0xFE13, 0xFE12,
    0xFC12, 0xFC10, 0xFC00, 0xFC02, 0xFC22, 0xFC62, 0xFC02, 0xFC12, 0xFD12, 0xFD02, 0xFC02, 0xFC12, 0xFE12, 0xFC12, 0xFE12, 0xFE10, 0xFE12, 0xFC12, 0xFC13, 0xFC12, 0xFC92, 0xFCA2, 0xFC22, 0xFC92, 0xFC12, 0xFD12, 0xFD02, 0xFC02, 0xFC12, 0xFE12, 0xFC12, 0xFE12,
    0xFE13, 0xFC13, 0xFC10, 0xFC12, 0xFC02, 0xFC22, 0xFE22, 0xFC22, 0xFC23, 0xFC22, 0xFC02, 0xFC12, 0xFE12, 0xFC12, 0xFE12, 0xFC13, 0xFC03, 0xFC12, 0xFC13, 0xFC12, 0xFC13, 0xFC12, 0xFE12, 0xFE13, 0xFE12, 0xFC12, 0xFC02, 0xFE02, 0xFE23, 0xFE63, 0x0000, 0x0000,
};
static const u8 sDemoplayFrames_Ocean[160] = {
    0,  31, 7, 21, 4,  3,  11, 19, 11, 11, 3,  20, 12, 2,  62, 43, 25, 15, 39, 1,  29, 5, 3,  10, 5,  19, 2,  1, 1,  2, 1,  10, 11, 3, 9,  5,  20, 21, 6,  16, 38, 1,  42, 10, 3, 7,  8,  13, 24, 4, 12, 38, 1, 2,
    24, 1,  5, 14, 11, 10, 23, 10, 1,  4,  19, 5,  41, 61, 4,  3,  1,  1,  6,  10, 10, 5, 18, 5,  15, 7,  19, 5, 27, 3, 22, 7,  5,  8, 6,  11, 12, 1,  21, 9,  13, 4,  14, 3,  2, 16, 3,  2,  1,  3, 4,  6,  8, 7,
    19, 6,  7, 2,  14, 15, 14, 12, 2,  1,  3,  2,  6,  4,  6,  14, 6,  21, 6,  18, 3,  2, 5,  10, 49, 23, 20, 1, 6,  6, 48, 1,  17, 6, 26, 4,  28, 8,  16, 18, 9,  23, 26, 18, 8, 4,  20, 1,  4,  1, 0,  0,
};

static const InputBits sDemoplayKeyInputs_RepairFactory[136] = {
    0x0000, 0xFD00, 0xFD10, 0xFF10, 0xFF11, 0xFF10, 0xFF11, 0xFF91, 0xFF81, 0xFF21, 0xFF20, 0xFD00, 0xFD02, 0xFD00, 0xFD02, 0xFD00, 0xFD20, 0xFF20, 0xFF61, 0xFF41, 0xFD40, 0xFD50, 0xFD40, 0xFD50, 0xFD10, 0xFF10, 0xFD10, 0xFF10, 0xFD10, 0xFF10, 0xFF11, 0xFF10, 0xFD10, 0xFC10,
    0xFC00, 0xFD00, 0xFD10, 0xFF10, 0xFD10, 0xFF10, 0xFF11, 0xFD11, 0xFD10, 0xFD00, 0xFD01, 0xFD03, 0xFD02, 0xFD03, 0xFC03, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFC13, 0xFC12, 0xFC10, 0xFC12, 0xFC02, 0xFC03, 0xFC13, 0xFC12, 0xFC13, 0xFC12, 0xFC02, 0xFC22, 0xFC02, 0xFC12, 0xFC13,
    0xFC12, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFC12, 0xFC02, 0xFC00, 0xFC02, 0xFC12, 0xFC13, 0xFC12, 0xFC10, 0xFC12, 0xFE12, 0xFC12, 0xFC92, 0xFC82, 0xFC83, 0xFC03, 0xFC02, 0xFC22, 0xFC02, 0xFC12, 0xFC02, 0xFC22, 0xFC02, 0xFC12, 0xFC02, 0xFC12, 0xFC92, 0xFC82, 0xFC22, 0xFC00,
    0xFC02, 0xFC22, 0xFC23, 0xFC22, 0xFC23, 0xFC22, 0xFC02, 0xFC12, 0xFC02, 0xFC22, 0xFC02, 0xFC12, 0xFE12, 0xFE13, 0xFC13, 0xFC12, 0xFC13, 0xFC12, 0xFC13, 0xFC12, 0xFC13, 0xFC12, 0xFC10, 0xFC00, 0xFC02, 0xFC12, 0xFE12, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
};
static const u8 sDemoplayFrames_RepairFactory[136] = {
    0,  14, 13, 20, 12, 6,  1,  2, 1,  12, 14, 6, 5, 4,  6,  19, 10, 3, 22, 1, 3,  22, 24, 3,  4,  25, 7,  32, 24, 2,  11, 9, 64, 1, 4,  11, 23, 27, 6,  17, 19, 2,  8,  15, 11, 7, 79, 8,  3, 33, 1,  7, 27, 2, 3, 5, 1, 33, 12, 10, 16, 24, 16, 7, 32, 2, 47, 13,
    14, 8,  3,  6,  21, 13, 30, 5, 42, 1,  12, 1, 4, 25, 21, 1,  2,  2, 8,  2, 34, 53, 27, 49, 21, 47, 28, 40, 17, 19, 1,  1, 9,  3, 31, 1,  29, 11, 23, 7,  11, 20, 15, 8,  19, 3, 3,  26, 1, 32, 22, 6, 10, 5, 9, 1, 2, 3,  40, 16, 26, 0,  0,  0, 0,  0, 0,  0,
};

static const InputBits sDemoplayKeyInputs_OldLifeArea[144] = {
    0x0000, 0xFC10, 0xFE10, 0xFC10, 0xFE10, 0xFC10, 0xFE10, 0xFE11, 0xFC11, 0xFC10, 0xFC11, 0xFC10, 0xFC11, 0xFE11, 0xFE81, 0xFE21, 0xFC21, 0xFC20, 0xFC00, 0xFC02, 0xFC00, 0xFC20, 0xFE20, 0xFC20, 0xFE20, 0xFE21, 0xFE20, 0xFE21, 0xFE20,
    0xFE21, 0xFE61, 0xFE11, 0xFE10, 0xFC10, 0xFC00, 0xFC02, 0xFC00, 0xFC10, 0xFE10, 0xFC10, 0xFE10, 0xFE11, 0xFC11, 0xFC10, 0xFC11, 0xFC10, 0xFC11, 0xFE91, 0xFE21, 0xFE20, 0xFC20, 0xFC00, 0xFC02, 0xFC22, 0xFC02, 0xFC00, 0xFC20, 0xFC21,
    0xFC20, 0xFC21, 0xFC20, 0xFC21, 0xFC20, 0xFC81, 0xFC91, 0xFE11, 0xFE10, 0xFC10, 0xFC11, 0xFC10, 0xFC00, 0xFC01, 0xFC11, 0xFD11, 0xFC11, 0xFC10, 0xFE10, 0xFC10, 0xFC00, 0xFC10, 0xFC11, 0xFC10, 0xFE10, 0xFC10, 0xFE10, 0xFC10, 0xFE10,
    0xFE11, 0xFC11, 0xFC10, 0xFC00, 0xFD00, 0xFC00, 0xFC10, 0xFD00, 0xFC00, 0xFC10, 0xFC00, 0xFD00, 0xFC00, 0xFC10, 0xFE10, 0xFC10, 0xFE10, 0xFC10, 0xFE10, 0xFC10, 0xFC00, 0xFC01, 0xFD01, 0xFC00, 0xFC10, 0xFE10, 0xFC10, 0xFC00, 0xFC01,
    0xFD01, 0xFC00, 0xFC10, 0xFE10, 0xFC10, 0xFE10, 0xFE11, 0xFE10, 0xFC10, 0xFC90, 0xFC80, 0xFC81, 0xFC01, 0xFC00, 0xFC20, 0xFE20, 0xFF20, 0xFD20, 0xFD00, 0xFC00, 0xFC01, 0xFC21, 0xFD21, 0xFD20, 0xFD00, 0xFC00, 0xFC20, 0x0000,
};
static const u8 sDemoplayFrames_OldLifeArea[144] = {
    0,  3,  26, 6,  29, 7, 24, 1,  14, 3,  15, 6, 4,  9, 1,  8, 4, 6, 2, 32, 6,  10, 18, 6,  4,  14, 3,  14, 6, 1,  2,  11, 4, 4,  6, 39, 4, 5,  12, 5, 7,  13, 2, 3, 14, 7,  1, 2,  13, 5,  7,  2, 45, 82, 18, 26, 56, 11, 4,  17, 28, 15, 4, 1,  1,  20, 2, 7, 21, 1,  94, 1,
    13, 12, 1,  29, 10, 3, 53, 16, 22, 15, 27, 7, 23, 8, 14, 5, 8, 9, 1, 9,  24, 36, 15, 10, 21, 11, 18, 8,  5, 36, 28, 23, 5, 11, 2, 40, 1, 13, 17, 7, 21, 3,  1, 1, 14, 27, 2, 23, 7,  10, 22, 8, 16, 2,  3,  9,  3,  20, 28, 12, 4,  2,  4, 24, 19, 6,  2, 1, 10, 33, 14, 0,
};

static const InputBits* const sDemoplayKeyInputs[4] = {
    sDemoplayKeyInputs_Volcano,
    sDemoplayKeyInputs_Ocean,
    sDemoplayKeyInputs_RepairFactory,
    sDemoplayKeyInputs_OldLifeArea,
};  // Demoplay Key inputs

static const u8* const sDemoplayKeyFrames[4] = {
    sDemoplayFrames_Volcano,
    sDemoplayFrames_Ocean,
    sDemoplayFrames_RepairFactory,
    sDemoplayFrames_OldLifeArea,
};  // Demoplay Key inputs

static void Intro_StepDemoPlay2(Intro*);

// デモプレイ2 (最初の4ステージでのお手本プレイが流れて、プレイヤーが A,B,START のいずれかを押すとタイトルに戻る)
static void Intro_DemoPlay2(Intro* p) {
  static const u8 sDemoPlay2StageIDs[4] = {
      ST_VOLCANO,
      ST_OCEAN,
      ST_REPAIR_FACTORY,
      ST_OLD_RESIDENTIAL,
  };

  switch (p->mode[1]) {
    case 0: {
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
      gPaletteManager.post_process = NULL;
      RemoveAllPaletteAnimations();
      gBlendRegBuffer.bldcnt = 0;
      gWindowRegBuffer.dispcnt = 0;
      gWindowRegBuffer.winin[2] = 0xFF;
      gMOSAIC = 0x0;
      gPaletteManager.buf[0] = RGB_BLACK;
      TextPrinter_LoadAsciiFont();
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      SwitchProcess(1);
      SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_START_DEMO_PLAY, 0, 0));
      gGameState.save.stageID = sDemoPlay2StageIDs[(p->demoID >> 1) & 3];
      ResetProcess(1, Process_Game);  // P0 は このプロセスで使っているので デモプレイは P1 で実行される
      p->demoKeyIdx = 1;
      p->demoKeyFrame = 0;
      p->demoKeyFrameEnd = 0;
      p->demoOrCard.demo.prevKey = 0;
      p->demoOrCard.demo.prevInput = gInput[0].held;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->demoOrCard.demo.prevInput ^ gInput[0].held) & gInput[0].held & (A_BUTTON | B_BUTTON | START_BUTTON)) {
        disableProcess(1);
      } else {
        p->demoOrCard.demo.prevInput = gInput[0].held;
        Intro_StepDemoPlay2(p);
      }
      if (gProcessManager.processes[1].status == PROCESS_DISABLED) {
        gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
        gPaletteManager.post_process = NULL;
        RemoveAllPaletteAnimations();
        gBlendRegBuffer.bldcnt = 0;
        gWindowRegBuffer.dispcnt = 0;
        gWindowRegBuffer.winin[2] = 0xFF;
        gMOSAIC = 0x0;
        gPaletteManager.buf[0] = RGB_BLACK;
        TextPrinter_LoadAsciiFont();
        StopAllMusics();
        p->demoID++;
        Intro_SetMode(&gIntro, INTRO_COME_BACK_TITLE);
        exec(Process_SoftReset);
      }
      break;
    }
    default: {
      break;
    }
  }
}

// デモプレイの入力処理, 0x080ebe84
static void Intro_StepDemoPlay2(Intro* p) {
  InputBits tmp = p->demoOrCard.demo.prevKey;
  if (p->demoKeyFrame == p->demoKeyFrameEnd) {
    tmp = sDemoplayKeyInputs[(p->demoID >> 1) & 3][p->demoKeyIdx];
    p->demoKeyFrameEnd = sDemoplayKeyFrames[(p->demoID >> 1) & 3][p->demoKeyIdx];
    p->demoKeyFrame = 0;
    p->demoKeyIdx++;
  }
  p->demoKeyFrame++;
  gInput[0].held = tmp;
  gInput[0].pressed = tmp & ~p->demoOrCard.demo.prevKey;
  gInput[0].repeat = 0;
  p->demoOrCard.demo.prevKey = tmp;
}

static void Intro_InitTitleAnimation(Intro*);
static void Intro_UpdateTitleAnimation(Intro*);
static void Intro_InitTitleScreen(Intro*);
static void Intro_SelectOnTitle(Intro*);
static u8 Intro_UpdateECardSession(Intro*);
static void Intro_HandleTitleAction(Intro*);

// タイトル画面の流れ (mode[1]), Intro_TitleScreen の関数表の添字
enum IntroTitleMode {
  INTRO_TITLE_INIT_ANIMATION,  // オープニングのアニメーションの準備
  INTRO_TITLE_ANIMATION,       // オープニングのアニメーション
  INTRO_TITLE_INIT,            // タイトル画面の準備
  INTRO_TITLE_SELECT,          // タイトル画面で項目を選ぶ
  INTRO_TITLE_DECIDE,          // 選んだ項目に進む
};

// タイトル画面で選んだもの (cursor)
enum TitleCursor {
  TITLE_NEW_GAME,
  TITLE_CONTINUE,
  TITLE_MINIGAME,
  TITLE_DEMO_PLAY,  // 項目ではなく, スタートを待つ画面で 1200 フレーム何も押さないと入る (デモプレイに移る)
};

static void Intro_TitleScreen(Intro* p) {
  static const IntroLoopFunc sIntroSeq[5] = {
      Intro_InitTitleAnimation,
      Intro_UpdateTitleAnimation,
      Intro_InitTitleScreen,
      Intro_SelectOnTitle,
      Intro_HandleTitleAction,
  };
  (sIntroSeq[p->mode[1]])(p);
}

static void Intro_InitTitleAnimation(Intro* p) {
  DisableBG0();
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
  gPaletteManager.post_process = NULL;
  RemoveAllPaletteAnimations();
  gBlendRegBuffer.bldcnt = 0;
  gWindowRegBuffer.dispcnt = 0;
  gWindowRegBuffer.winin[2] = 0xFF;
  gMOSAIC = 0x0;
  gPaletteManager.buf[0] = RGB_BLACK;
  TextPrinter_LoadAsciiFont();
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  p->eCardActive = 0;
  p->cardEState = 0;
  p->demoOrCard.cardResult = 0;
  p->mode[2] = 0;
  p->mode[1] = INTRO_TITLE_ANIMATION;
}

static void Intro_InitOpeningBg(Intro*);
static void Intro_InitLogo(Intro*);
static void Intro_UpdateOpeningBg(Intro*);
static void Intro_AssembleLogo(Intro*);
static void Intro_DrawLogoLetters(Intro*, u8);
static void Intro_InitZeroPortraits(Intro*);
static void Intro_SlideZeroPortrait(Intro*, u8);

// 残差は終わりのフェードのみ: 原典は mode[2] に書く 0 を titleFrame++ の所で r4 に置いて呼び出しをまたいで持つので, フェードの 2 つの腕が r3 を使って末尾を共有する
// 試済: 末尾の if の形 (else if / return / ++ の前置), 前半 (case 0 の rng の位置, 絵と文字の条件の順) は一致済み
NON_MATCH static void Intro_UpdateTitleAnimation(Intro* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      PlayBGM(BGM_TITLE);
      gIntro.rng = 0;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG1;
      gBlendRegBuffer.bldalpha = 0x1000;
      Intro_InitOpeningBg(p);
      Intro_InitLogo(p);
      Intro_InitZeroPortraits(p);
      p->fadeInFrame = 0;
      p->fadeOutTimer = 0;
      p->titleFrame = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Intro_UpdateOpeningBg(p);
      if (p->titleFrame <= 284) {
        if (p->titleFrame == 284) {
          gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
        } else if (p->titleFrame >= 184) {
          Intro_SlideZeroPortrait(p, 0);
        } else if (p->titleFrame >= 84) {
          Intro_SlideZeroPortrait(p, 1);
        }
      }
      if (p->titleFrame < 300) {
        if (p->titleFrame >= 240) {
          Intro_DrawLogoLetters(p, 3);
        } else if (p->titleFrame >= 200) {
          Intro_DrawLogoLetters(p, 2);
        } else if (p->titleFrame >= 140) {
          Intro_DrawLogoLetters(p, 1);
        } else if (p->titleFrame >= 100) {
          Intro_DrawLogoLetters(p, 0);
        }
      }
      if (p->titleFrame > 318) {
        Intro_AssembleLogo(p);
      }
      if (p->titleFrame > 414) {
        gVideoRegBuffer.dispcnt |= DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON;
        Intro_SlideZeroPortrait(p, 2);
      }
      break;
    }
  }

  if (p->fadeOutTimer != 0) {
    p->fadeOutTimer--;
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_WHITE - p->fadeOutTimer;
  } else if (p->fadeInFrame < 64) {
    p->fadeInFrame++;
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = p->fadeInFrame >> 1;
  }
  p->titleFrame++;

  if (p->titleFrame > 429) {
    PlaySound(SE_UNK_14d);
  } else {
    if ((p->eCardActive == 0) && !(gInput[0].pressed & (A_BUTTON | B_BUTTON | START_BUTTON))) {
      return;
    }
    PlaySound(SE_UNK_14d);
    FadeOutBGM(BGM_TITLE);
  }
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_WHITE;
  p->mode[2] = 0;
  p->mode[1] = INTRO_TITLE_INIT;
#else
  INCFUNC("asm/func/Intro_UpdateTitleAnimation.inc");
#endif
}

static void Intro_LoadTitleScreen(Intro*);

static void Intro_InitTitleScreen(Intro* p) {
  EnableBG0(gGameState.bg0, SCREEN_BASE(0), 704 * sizeof(BgMapEntry), RGB(0, 30, 0));
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  gVideoRegBuffer.dispcnt |= (DISPCNT_BG_ALL_ON | DISPCNT_WIN1_ON);
  TextPrinter_LoadBigFontPalette();

  SHADOW_BGCNT(0) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1);
  SET_SHADOW_BGOFS(0, 0, 0);

  SHADOW_BGCNT(1) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(2);
  SET_SHADOW_BGOFS(1, 0, 0);
  MemFill32(0, SCREEN_ADDR(1), 2048);
  Bg_LoadMap(USE_BG1, gBgMapOffsets, BG_TITLE_PRESS_START, 0, 14);

  SHADOW_BGCNT(2) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_256COLOR | BGCNT_SCREENBASE(4);
  SET_SHADOW_BGOFS(2, 0, 0);
  LoadGraphic(&gGraphic_TitleScreen, (void*)0x4000);
  LoadPalette(&gPalette_TitleScreen, 0);
  Bg_LoadMap(USE_BG2, gBgMapOffsets, BG_TITLE_SCREEN, 0, 0);

  SHADOW_BGCNT(3) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(6);
  MemFill32(0, SCREEN_ADDR(3), 2048);
  Intro_LoadTitleScreen(p);
  StartPaletteAnimation(PANIM_240, 416);

  gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[1] = 0xFF;
  gWindowRegBuffer.winin[2] |= (WINOUT_WIN01_BG1 | WINOUT_WIN01_BG2);
  gWindowRegBuffer.winin[2] &= ~WINOUT_WIN01_BG3;
  gWindowRegBuffer.winH.half[1] = 80;
  gWindowRegBuffer.winV.half[1] = 160;
  gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG0 | BLDCNT_TGT1_BG1 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
  gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(8, 8);

  p->fadeInFrame = 0;
  p->fadeOutTimer = 0;
  p->eCardActive = 0;
  p->cardEState = 0;
  p->mode[2] = 0;
  p->mode[1] = INTRO_TITLE_SELECT;
}

// タイトル画面でスタートを待ってから項目を選ばせる, その間に e カードを読み, 文字を揺らす演出も行う
// 命令数は一致 (895), 残差は p (原典 r7) と乱数の帯のループの i (原典 r6) のレジスタの入れ替わりと, amp >> 1 を出す位置
// 試済: カーソルのループの形, case 12 の FALLTHROUGH, 文字列の添字の形, 前のカーソル/e カードの結果/前のタイトル画面を 1 つの変数にする (原典は 3 つとも r5), i の宣言の位置, 最初のループの向き
NON_MATCH static void Intro_SelectOnTitle(Intro* p) {
#ifdef NONMATCHING_C
  u8 tmp;
  switch (p->mode[2]) {
    case 0: {
      gIntro.rng = 0;
      p->titleFrame = 32;
      p->frame = 1200;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->eCardActive = Intro_UpdateECardSession(p) | p->eCardActive;
      if (p->eCardActive) {
        if (p->titleFrame & 0x60) {
          p->titleFrame = 0;
        }
        p->mode[2] = 3;
      } else if (--p->frame == 0) {
        if (p->titleFrame & 0x60) {
          p->titleFrame = 0;
        }
        p->fadeOutTimer = 32;
        p->mode[2]++;
      } else if (gInput[0].pressed & START_BUTTON) {
        PlaySound(SE_YES);
        if (p->titleFrame & 0x60) {
          p->titleFrame = 0;
        }
        p->mode[2] = 3;
      }
      break;
    }
    case 2: {
      if (p->fadeOutTimer == 0) {
        gBlendRegBuffer.bldcnt = 0;
        SHADOW_BGCNT(0) = BGCNT_CHARBASE(2);
        SHADOW_BGCNT(1) = BGCNT_CHARBASE(2);
        p->cursor = TITLE_DEMO_PLAY;
        p->mode[2] = 0;
        p->mode[1] = INTRO_TITLE_DECIDE;
      }
      break;
    }
    case 3: {
      p->titleFrame++;
      if (!(p->titleFrame & 0x20)) {
        break;
      }
      SHADOW_BGCNT(0) = BGCNT_CHARBASE(2);
      SHADOW_BGCNT(1) = BGCNT_CHARBASE(2);
      gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG0 | BLDCNT_TGT1_BG1 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
      p->titleFrame = 32;
      p->cursor = p->saveOK;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      p->eCardActive |= Intro_UpdateECardSession(p);
      if (p->titleFrame < 64) {
        p->titleFrame += 2;
      } else if (p->eCardActive) {
        p->titleFrame = 0;
        p->mode[2] = 6;
      }
      tmp = p->cursor;
      if (gInput[0].repeat & DPAD_DOWN) {
        while (TRUE) {
          p->cursor = (p->cursor + 1) % 3;
          if (p->cursor == 0 || (p->cursor == 1 && p->saveOK) || (p->cursor == 2 && SystemData_IsAnyMinigameUnlocked())) {
            break;
          }
        }
      }
      if (gInput[0].repeat & DPAD_UP) {
        while (TRUE) {
          p->cursor = (p->cursor + 2) % 3;
          if (p->cursor == 0 || (p->cursor == 1 && p->saveOK) || (p->cursor == 2 && SystemData_IsAnyMinigameUnlocked())) {
            break;
          }
        }
      }
      if (tmp != p->cursor) {
        PlaySound(SE_CURSOR);
      }
      if (p->eCardActive == 0 && (gInput[0].pressed & (A_BUTTON | START_BUTTON))) {
        PlaySound(SE_YES);
        p->fadeOutTimer = 32;
        p->titleFrame = 0;
        p->mode[2]++;
      }
      break;
    }
    case 5: {
      p->titleFrame++;
      if (p->fadeOutTimer == 0) {
        gBlendRegBuffer.bldcnt = 0;
        p->mode[2] = 0;
        p->mode[1] = INTRO_TITLE_DECIDE;
        return;
      }
      break;
    }
    case 6: {
      tmp = Intro_UpdateECardSession(p);
      if (++p->titleFrame < 32) {
        break;
      }
      p->eCardActive = 0;
      gBlendRegBuffer.bldcnt = 0;
      MsgWin_Reset(gGameState.bg0);
      if (tmp == 0) {
        p->mode[2] = 11;
      } else if (p->eCardReceiving == 0) {
        MsgWin_ShowChoice(0x73);
        p->cursor = 0;
        p->mode[2]++;
      } else {
        PlaySound(SE_NOTIFICATION);
        MsgWin_ShowMessage(UnlockMinigameMsgIDs[p->demoOrCard.cardResult]);
        gSystemSaveData.keys[sECardMinigameKeyIDs[p->demoOrCard.cardResult] - 0xF0] = gSineTable[(u8)(sECardMinigameKeyIDs[p->demoOrCard.cardResult] + 24)];
        SystemData_Save();
        p->eCardRequest = 1;
        p->mode[2] = 13;
      }
      break;
    }
    case 7: {
      tmp = Intro_UpdateECardSession(p);
      MsgWin_Update();
      if (IS_MSG_BUSY()) {
        break;
      }
      if (gInput[0].repeat & DPAD_DOWN) {
        PlaySound(SE_CURSOR);
        p->cursor = (p->cursor + 1) & 1;
      } else if (gInput[0].repeat & DPAD_UP) {
        PlaySound(SE_CURSOR);
        p->cursor = (p->cursor + 1) & 1;
      }
      TextPrinter_Print(STRING(STR_CURSOR), 8 - IS_MSG_SHIFTED(MSG) * 7, p->cursor * 2 + 2 + MSG->y8);
      if (tmp == 0) {
        p->mode[2] = 11;
      } else if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        p->eCardRequest = 2;
        p->mode[2] = 10;
      } else if (gInput[0].pressed & A_BUTTON) {
        PlaySound(SE_YES);
        if (p->cursor == 0) {
          p->eCardRequest = 1;
          p->mode[2]++;
        } else {
          p->eCardRequest = 2;
          p->mode[2] = 10;
        }
      }
      break;
    }
    case 8: {
      tmp = Intro_UpdateECardSession(p);
      MsgWin_Update();
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
      } else if (tmp == 0) {
        if (p->demoOrCard.cardResult < 0) {
          p->mode[2] = 11;
        } else {
          u8 id = MaybeCharTable[p->demoOrCard.cardResult];
          if (FLAG(gSystemSaveData.flags, MOD_FLAG_START + id - 1)) {
            gTextPrinter.insertedText = (char*)STRING(800 + p->demoOrCard.cardResult);
            MsgWin_ShowMessage(MSG_CARD_MOD_RESET);
          } else {
            MsgWin_ShowMessage(ModCardMsgIDs[id - 1]);
          }
          tmp = gSystemSaveData.titleScreen;
          SystemData_ToggleMod(MaybeCharTable[p->demoOrCard.cardResult]);
          if (tmp != gSystemSaveData.titleScreen) {
            p->titleFrame = 32;
          } else {
            p->titleFrame = 0;
          }
          PlaySound(SE_NOTIFICATION);
          p->mode[2]++;
        }
      }
      break;
    }
    case 9: {
      MsgWin_Update();
      if (p->titleFrame != 0) {
        p->titleFrame--;
        if (p->titleFrame > 16) {
          gMOSAIC = (((32 - p->titleFrame) & 0xF) << 4) | ((32 - p->titleFrame) & 0xF);
        } else if (p->titleFrame < 16) {
          gMOSAIC = ((p->titleFrame & 0xF) << 4) | (p->titleFrame & 0xF);
        }
        if (p->titleFrame == 16) {
          Intro_LoadTitleScreen(p);
        }
      }
      if (!IS_MSG_OPEN()) {
        p->titleFrame = 32;
        p->mode[2] = 3;
      }
      break;
    }
    case 10: {
      tmp = Intro_UpdateECardSession(p);
      MsgWin_Update();
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
        break;
      }
      if (tmp != 0) {
        break;
      }
      if (p->demoOrCard.cardResult >= 0) {
        p->titleFrame = 32;
        p->mode[2] = 3;
        break;
      }
      FALLTHROUGH;
    }
    case 11: {
      PlaySound(SE_NOT_ALLOWED);
      MsgWin_ShowMessage(MSG_CARD_LINK_ERROR);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 12: {
      MsgWin_Update();
      if (IS_MSG_OPEN()) {
        break;
      }
      p->titleFrame = 32;
      p->mode[2] = 3;
      FALLTHROUGH;
    }
    case 13: {
      MsgWin_Update();
      if (!IS_MSG_OPEN()) {
        p->titleFrame = 32;
        p->mode[2] = 3;
      }
      break;
    }
  }

  StepPaletteAnimation(PANIM_240);
  if (p->fadeOutTimer != 0) {
    p->fadeOutTimer--;
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = p->fadeOutTimer;
    p->fadeInFrame = 32;
  } else if (p->fadeInFrame < 32) {
    p->fadeInFrame++;
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_WHITE - p->fadeInFrame;
  }

  if (p->mode[2] <= 6) {
    u16 amp;
    if (p->titleFrame & 0x40) {
      amp = 0;
      if (p->mode[2] <= 3) {
        amp = 2;
      }
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(8, 8);
    } else {
      s16 a;
      amp = SIN((p->titleFrame & 0x3F) * 2) >> 4;
      if (!(p->titleFrame & 0x20)) {
        a = 8 - ((p->titleFrame & 0x1F) >> 2);
      } else {
        a = (p->titleFrame & 0x1F) >> 2;
      }
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND1(a & 0x1F, 16 - a);
    }
    if (amp != 0) {
      u32* buf = Malloc(DISPLAY_HEIGHT * 2 * sizeof(u32));
      if (buf != NULL) {
        s32 i;
        Intr_RequestRaster32(buf, REG_ADDR_BG0HOFS, 8);
        for (i = 0; i < 192; i++) {
          buf[i] = 0;
        }
        for (i = 192; i < 288; i++) {
          buf[i] = ((RANDOM2(gIntro.rng) % amp - (amp >> 1)) << 16) | ((RANDOM2(gIntro.rng) % amp - (amp >> 1)) & 0xFFFF);
        }
        for (; i < 320; i++) {
          buf[i] = 0;
        }
      }
    }
    if (p->mode[2] <= 3) {
      p->titleFrame++;
      MemFill32(0, gGameState.bg0, sizeof(gGameState.bg0));
      Bg_LoadMapTo(gGameState.bg0, gBgMapOffsets, BG_TITLE_PRESS_START, 0, 14);
    } else if (SystemData_IsAnyMinigameUnlocked()) {
      TextPrinter_Print(STRING(STR_TITLE_MENU(0 + (p->cursor != 0))), 10, 12);
      TextPrinter_Print(STRING(STR_TITLE_MENU(2 + (p->cursor != 1))), 10, 14);
      TextPrinter_Print(STRING(STR_TITLE_MENU(4 + (p->cursor != 2))), 10, 16);
    } else {
      TextPrinter_Print(STRING(STR_TITLE_MENU(0 + (p->cursor != 0))), 10, 13);
      TextPrinter_Print(STRING(STR_TITLE_MENU(2 + (p->cursor != 1))), 10, 15);
    }
  }
#else
  INCFUNC("asm/func/Intro_SelectOnTitle.inc");
#endif
}

static void Intro_HandleTitleAction(Intro* p) {
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
  gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG_ALL_ON | DISPCNT_WIN1_ON);
  SHADOW_BGCNT(0) = BGCNT_CHARBASE(2) | BGCNT_TXT512x256;
  gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[2] |= 0xE;
  gBlendRegBuffer.bldcnt = 0;
  RemovePaletteAnimation(PANIM_240);
  Sio_SendDisconnect();
  ECard_AbortSession();
  switch (p->cursor) {
    case TITLE_NEW_GAME: {
      SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_NEW_GAME, 0, 0));
      Intro_SetMode(p, INTRO_START_MAIN_GAME);
      return;
    }
    case TITLE_CONTINUE: {
      SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_CONTINUE, 0, 0));
      Intro_SetMode(p, INTRO_START_MAIN_GAME);
      return;
    }
    case TITLE_MINIGAME: {
      Intro_SetMode(p, INTRO_MINIGAME);
      return;
    }
    case TITLE_DEMO_PLAY: {
      if ((p->demoID & 1) == 0) {
        Intro_SetMode(p, INTRO_DEMO_PLAY1);
      } else {
        Intro_SetMode(p, INTRO_DEMO_PLAY2);
      }
      return;
    }
  }
}

// eカード通信セッション全体をステートマシンで制御するトップレベル関数
// 命令数は一致 (286), 残差は p と &p->cardEState の r4/r5 の入れ替わりと, case 9 のキーの番地を (base + T) - 0xD8 でなく (T - 0xD8) + base で作る順番
// 試済: case 4/6 の分岐の向き, キーの式 (flags[], keys[T - 0xF0], ポインタ演算, ローカルのポインタ), state のローカルのポインタ (悪化)
NON_MATCH static u8 Intro_UpdateECardSession(Intro* p) {
#ifdef NONMATCHING_C
  switch (p->cardEState) {
    case 0: {
      p->eCardReceiving = 0;
      p->eCardTimer = 60;
      p->cardEState = 1;
      ECard_InitHandshake();
      break;
    }
    case 1: {
      if (ECard_WaitForConnect()) {
        PlaySound(SE_NOTIFICATION);
        p->eCardRequest = 0;
        p->cardEState = 4;
      } else if (p->eCardTimer != 0) {
        p->eCardTimer--;
      } else {
        p->cardEState = 2;
        Sio_SendDisconnect();
      }
      break;
    }
    case 2: {
      p->eCardReceiving = 1;
      p->eCardTimer = 60;
      p->cardEState = 3;
      ECard_InitDataReceive();
      break;
    }
    case 3: {
      if (ECard_CheckAllPlayersConnected() == 0) {
        SIO_LINK_WORK->unk_10 = 0;
        p->eCardRequest = 0;
        p->cardEState = 9;
      } else if (p->eCardTimer != 0) {
        p->eCardTimer--;
      } else {
        p->cardEState = 0;
        ECard_AbortSession();
      }
      break;
    }
    case 4: {
      if (!ECard_HandshakePoll()) {
        if (p->eCardRequest == 1) {
          p->cardEState = 5;
        } else if (p->eCardRequest == 2) {
          p->cardEState = 7;
        }
      } else {
        p->cardEState = 0x80;
      }
      return 1;
    }
    case 5: {
      p->cardEState = 6;
      ECard_BeginCardRead();
      ECard_HandshakePoll();
      return 1;
    }
    case 6: {
      u8 type = ECard_ReadCardType();
      if (type != 0) {
        if (type == 1) {
          p->cardEState = 2;
          p->demoOrCard.cardResult = ECard_GetCardId();
          Sio_SendDisconnect();
        }
      } else {
        p->cardEState = 0x80;
      }
      return 1;
    }
    case 7: {
      p->cardEState = 8;
      Sio_SendDisconnect();
      ECard_HandshakePoll();
      return 1;
    }
    case 8: {
      if (ECard_ConfirmReceipt()) {
        p->cardEState = 2;
        p->demoOrCard.cardResult = 0;
        Sio_SendDisconnect();
      }
      return 1;
    }
    case 9: {
      u8 result = ECard_VerifyCardData();
      if (result == 0) {
        u16 value = SIO_LINK_WORK->unk_10;
        if (value >= 1 && value <= 0x1FF) {
          if (value == 0xFF) {
            p->demoOrCard.cardResult = 4;
          } else if (value == 0x102) {
            p->demoOrCard.cardResult = 5;
          } else if (value & 1) {
            p->demoOrCard.cardResult = 6;
          } else {
            p->demoOrCard.cardResult = 3;
          }
          if (gSystemSaveData.flags[sECardMinigameKeyIDs[p->demoOrCard.cardResult] - 0xD8] != (u8)gSineTable[(u8)(sECardMinigameKeyIDs[p->demoOrCard.cardResult] + 0x18)]) {
            p->cardEState = 10;
            ECard_AbortSession();
          }
        }
      } else if (result == 1) {
        p->cardEState = 0x80;
      }
      break;
    }
    case 10: {
      u8 result = ECard_VerifyCardData();
      if (p->eCardRequest == 0) {
        return 2;
      }
      if (result == 0) {
        p->cardEState = 9;
      } else {
        p->cardEState = 0;
      }
      break;
    }
    case 0x80: {
      p->demoOrCard.cardResult = -1;
      p->cardEState = 0;
      Sio_SendDisconnect();
      ECard_AbortSession();
      break;
    }
  }
  return 0;
#else
  INCFUNC("asm/func/Intro_UpdateECardSession.inc");
#endif
}

static void Intro_LoadTitleScreen(Intro* _) {
  if (gSystemSaveData.titleScreen < 3) {
    SET_SHADOW_BGOFS(3, gSystemSaveData.titleScreen * 80, 0);
    LoadGraphic(&gGraphic_TitleZero, (void*)CHAR_BASE(3));
    LoadPalette(&gPalette_TitleZero, 0);
    Bg_LoadMap(USE_BG3, gBgMapOffsets, BG_TITLE_ZERO, 0, 0);
  } else {
    SET_SHADOW_BGOFS(3, (gSystemSaveData.titleScreen - 3) * 80, 0);
    LoadGraphic(&gGraphic_TitleCiel, (void*)CHAR_BASE(3));
    LoadPalette(&gPalette_TitleCiel, 0);
    Bg_LoadMap(USE_BG3, gBgMapOffsets, BG_TITLE_CIEL, 0, 0);
  }
}

static void Intro_InitOpeningBg(Intro* p) {
  gVideoRegBuffer.dispcnt |= DISPCNT_BG1_ON | DISPCNT_OBJ_ON;
  SHADOW_BGCNT(1) = BGCNT_PRIORITY(3) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(24);
  SET_SHADOW_BGOFS(1, 0, 0);
  LoadGraphic(&gGraphic_OpeningAnim1, (void*)CHAR_BASE(1));
  LoadPalette(&gPalette_OpeningAnim1, 0);
  LoadGraphic(&gGraphic_OpeningAnim2, (void*)CHAR_BASE(1));
  LoadPalette(&gPalette_OpeningAnim2, 0);
  Bg_LoadMap(USE_BG1, gBgMapOffsets, BG_OP_ANIM1, 0, 0);
  p->openingBgFrame = 0;
}

// オープニングの背景 (サイバー空間のトンネル) を 2 フレームごとに切り替えて動かし, 終わりに向けて暗くする
// 残差は gBgMapOffsets の読み込みが if の前に移って r8 に置かれるのみ (GCSE の PRE), intro.o に -fno-gcse を付けると ROM OK
// ループの形 (for/while/do-while/逆順/goto/ポインタ) では変わらない, intro.c にほかにも同じ症状の関数が出たらフラグを付ける (ユーザーと決めた)
NON_MATCH static void Intro_UpdateOpeningBg(Intro* p) {
#ifdef NONMATCHING_C
  p->openingBgFrame++;
  if (p->openingBgFrame > 352) {
    PaletteManager* pm = &gPaletteManager;
    const u16* src = SELF_REL_PTR(&gPalette_OpeningAnim1.src);
    s32 level = (p->openingBgFrame - 352) >> 1;
    s32 i;
    if (level > 32) {
      level = 32;
    }
    level = 32 - level;
    for (i = 0; i < 16; i++) {
      u16 c = src[i];
      pm->buf[32 + i] = RGB(((c & 0x1F) * level) >> 5, (((c >> 5) & 0x1F) * level) >> 5, (((c >> 10) & 0x1F) * level) >> 5);
    }
  }
  Bg_LoadMap(USE_BG1, gBgMapOffsets, BG_OP_ANIM1 + ((p->openingBgFrame >> 1) & 3), 0, (p->openingBgFrame & 1) * 32);
  SHADOW_BGVOFS(1) = (p->openingBgFrame & 1) ? 0 : 256;
#else
  INCFUNC("asm/func/Intro_UpdateOpeningBg.inc");
#endif
}

static void Intro_InitLogo(Intro* p) {
  InitSpriteVramBases();
  LOAD_OBJECT_GRAPHIC(OM149_MEGAMAN_LOGO);
  LOAD_OBJECT_GRAPHIC(OM150_Z_LOGO);
  p->work.title.logoFrame = 0;
  p->work.title.logoStep = 10;
}

static const Coords32 sLogoPositions[9];
static void Intro_DrawObjectSprite(MotionID, s32, s32, u16, u8);

// ロゴの 8 文字を 12 フレームずつずらして, 画面の中央から大きく出して一度横に広げてから決まった位置へ集め, 最後に Z を右から滑り込ませる
static void Intro_AssembleLogo(Intro* p) {
  s32 i;
  for (i = 0; i < 9; i++) {
    s32 t = p->work.title.logoFrame - i * 12;
    if (p->work.title.logoFrame > 101) {
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(16, 16);
    } else {
      s16 k = p->work.title.logoFrame % 6;
      s32 a = SIN(k * 12) >> 4;
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND1(a & 0x1F, 16 - a);
    }
    if (t == 12) {
      PlaySound(SE_UNK_14f);
    }
    if (t > 12) {
      t = 12;
    }
    if (i < 8) {
      if (t >= 0 && t < 6) {
        Intro_DrawObjectSprite(MOTION(OM149_MEGAMAN_LOGO, i), sLogoLetterWaypointX[i] + Q8_MUL_FLOOR(PIXEL(120) - sLogoLetterWaypointX[i], 256 - SIN(t * 10)), sLogoPositions[i].y + PIXEL(48), (6 - t) * 42 + 256, 1);
      } else if (t >= 0 && t < 12) {
        Intro_DrawObjectSprite(MOTION(OM149_MEGAMAN_LOGO, i), Q8_MUL_FLOOR(sLogoPositions[i].x, SIN((t - 6) * 10)) + Q8_MUL_FLOOR(sLogoLetterWaypointX[i], 256 - SIN((t - 6) * 10)), sLogoPositions[i].y + (256 - SIN((t - 6) * 10)) * 48, 256, 0);
      } else if (t >= 0) {
        Intro_DrawObjectSprite(MOTION(OM149_MEGAMAN_LOGO, i), sLogoPositions[i].x, sLogoPositions[i].y, 256, 0);
      }
    } else {
      if (t >= 0 && t < 12) {
        Intro_DrawObjectSprite(MOTION(OM150_Z_LOGO, 0), sLogoPositions[i].x + (256 - SIN(t * 5)) * 120, sLogoPositions[i].y, 256, t < 6 ? 1 : 0);
      } else if (t >= 0) {
        Intro_DrawObjectSprite(MOTION(OM150_Z_LOGO, 0), sLogoPositions[i].x, sLogoPositions[i].y, 256, 0);
      }
    }
  }
  p->work.title.logoFrame++;
}

// ロゴの 7 文字を step ごとの方向にずらし, 1 ピクセルずつ揺らして置く
// 残差はループの中で sLogoLetterOffsets[step] を毎回読み直すかどうかのみ, この表を const でない型で読むと命令列が一致する
// ciel.c の sCursorMoves と同じ問題, 表は .rodata の並び (0x0838604C) にあるので, 原典は別の TU で const 定義し, ここから const なしの extern で見ていたと考えられる
// 表を const のまま引くと読み直しが合わない (const-table-reread, docs/memo/const-table-reread.md)
NON_MATCH static void Intro_DrawLogoLetters(Intro* p, u8 step) {
#ifdef NONMATCHING_C
  s32 i;
  if (p->work.title.logoStep != step) {
    p->work.title.logoStep = step;
    p->work.title.unk_242 = 0;
  }
  for (i = 0; i < 7; i++) {
    MotionID m = MOTION(OM149_MEGAMAN_LOGO, i);
    s32 x = sLogoLetterPositions[i].x + sLogoLetterOffsets[step].x + ((RANDOM2(gIntro.rng) % 3) - 1) * PIXEL(1);
    s32 y = sLogoLetterPositions[i].y + sLogoLetterOffsets[step].y + ((RANDOM2(gIntro.rng) % 3) - 1) * PIXEL(1);
    Intro_DrawObjectSprite(m, x, y, (RANDOM2(gIntro.rng) & 0x3F) + 208, 0);
  }
#else
  INCFUNC("asm/func/Intro_DrawLogoLetters.inc");
#endif
}

// Object のモーションの 1 枚をその場で描く, scale は 256 で等倍 (512 まで), それ以外は拡大縮小して描く
static void Intro_DrawObjectSprite(MotionID m, s32 x, s32 y, u16 scale, u8 objMode) {
  Sprite s;
  Viewport vp;
  Coords32 c;

  vp.topLeft.x = 0, vp.topLeft.y = 0;
  c.x = x, c.y = y;
  if (scale == Q8(1)) {
    Sprite_InitRegular(&s, ((Metasprite**)gObjectMetaspriteTable)[m >> 8], &c);
  } else if (scale > Q8(1)) {
    Sprite_InitScaleRotateDouble(&s, ((Metasprite**)gObjectMetaspriteTable)[m >> 8], &c);
  } else {
    Sprite_InitScaleRotate(&s, ((Metasprite**)gObjectMetaspriteTable)[m >> 8], &c);
  }
  s.oam.tileNum = gObjectTilenums[m >> 8];
  s.oam.paletteNum = gObjectPalIDs[m >> 8];
  s.spriteIdx = m;
  s.oam.priority = 0;
  s.oam.objMode = objMode;
  if (scale != Q8(1)) {
    if (scale > Q8(2)) scale = Q8(2);
    s.mag.x = scale;
    s.mag.y = scale;
    s.oam.matrixNum = m & 0x1F;  // アフィン行列は 32 個しかないので収める
    if (scale > Q8(1)) {
      Sprite_ScaleRotate(&s, 0);
      TaskCB_DrawScaleRotateSpriteDouble(&s, &vp);
    } else {
      Sprite_ScaleRotate(&s, 0);
      TaskCB_DrawScaleRotateSprite(&s, &vp);
    }
  } else {
    TaskCB_DrawRegularSprite(&s, &vp);
  }
}

static void Intro_InitZeroPortraits(Intro* p) {
  gVideoRegBuffer.dispcnt |= (DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
  SHADOW_BGCNT(3) = (BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(26) | BGCNT_TXT512x256);
  SET_SHADOW_BGOFS(3, 0, 0);
  MemFill32(0, SCREEN_ADDR(3), 4096);
  LoadGraphic(&gGraphic_TitleZero, CHAR_BASE(3));
  LoadPalette(&gPalette_TitleZero, 0);
  Bg_LoadMap(USE_BG3, gBgMapOffsets, BG_TITLE_ZERO, 0, 0);

  gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[1] = 0xFF;
  gWindowRegBuffer.winin[2] |= (WINOUT_WIN01_BG1 | WINOUT_WIN01_BG2);
  gWindowRegBuffer.winin[2] &= ~WINOUT_WIN01_BG3;
  gWindowRegBuffer.winV.half[1] = DISPLAY_HEIGHT;
  p->portraitMode = 10;
}

// ゼロの 3 枚の絵の 1 枚を, ウィンドウ 1 ごと横に滑らせて見せる, mode 0 と 1 は横切りながら薄くなって消え, 2 は左端で止まる
static void Intro_SlideZeroPortrait(Intro* p, u8 mode) {
  s32 left = 0;
  s32 right;
  if (p->portraitMode != mode) {
    p->portraitMode = mode;
    p->portraitFrame = 0;
  }

  if (mode == 0 || mode == 1) {
    u16 frame = p->portraitFrame;
    s32 alpha;
    if (p->portraitFrame < 32) {
      left = ((SIN(frame * 2) * 3) >> 3) - 80;
      alpha = SIN(frame * 2) >> 4;
    } else if (p->portraitFrame < 48) {
      left = 16;
      alpha = 16;
    } else if (p->portraitFrame < 104) {
      left = 256 - ((COS(((p->portraitFrame - 48) * 8) / 7) * 15) >> 4);
      if (p->portraitFrame < 72) {
        alpha = 16;
      } else {
        alpha = COS((frame - 72) * 2) >> 4;
      }
    } else {
      alpha = 0;
    }
    gBlendRegBuffer.bldalpha = BLDALPHA_BLEND1(alpha & 0x1F, 16 - ((alpha * 3) >> 2));
  } else if (p->portraitFrame < 12) {
    left = ((SIN(p->portraitFrame * 5) * 5) >> 4) - 80;
  }

  if (mode == 1) {
    left = 160 - left;
  }
  SHADOW_BGHOFS(3) = (2 - mode) * 80 - left;
  right = left + 80;
  if (left < 0) left = 0;
  if (left > DISPLAY_WIDTH) left = DISPLAY_WIDTH;
  if (right < 0) right = 0;
  if (right > DISPLAY_WIDTH) right = DISPLAY_WIDTH;
  gWindowRegBuffer.winH.half[1] = WIN_RANGE2(left, right & 0xFF);
  if (p->portraitFrame < 96) {
    p->portraitFrame++;
  }
}

// タイトル画面で、"はじめから" または "つづきから" を選ぶとここにくる。 ここでゲーム開始の準備をして、ゲーム開始のプロセスに切り替える。
static void Intro_StartMainGame(Intro* p) {
  switch (p->mode[1]) {
    case 0: {
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
      gPaletteManager.post_process = NULL;
      RemoveAllPaletteAnimations();
      gBlendRegBuffer.bldcnt = 0;
      gWindowRegBuffer.dispcnt = 0;
      gWindowRegBuffer.winin[2] = 0xFF;
      gMOSAIC = 0;
      gPaletteManager.buf[0] = RGB_BLACK;
      TextPrinter_LoadAsciiFont();
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      SwitchProcess(TRUE);
      ResetProcess(1, Process_Game);  // P0 は このプロセスで使っているので デモプレイは P1 で実行される
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (gProcessManager.processes[1].status == PROCESS_DISABLED) {
        Intro_SetMode(&gIntro, INTRO_COME_BACK_TITLE);
        exec(Process_SoftReset);
      }
      break;
    }
  }
}

const MsgID ALIGNED(4) ModCardMsgIDs[120] = {
    0x0079, 0x007A, 0x007B, 0x007C, 0x007D, 0x007E, 0x007F, 0x0080, 0x0081, 0x0082, 0x0083, 0x0084, 0x0085, 0x0086, 0x0086, 0x0087, 0x0086, 0x0080, 0x0088, 0x0089, 0x008A, 0x008B, 0x008C, 0x008D, 0x008E, 0x008F, 0x0090, 0x0091, 0x0092, 0x0093,
    0x0094, 0x0095, 0x0089, 0x008F, 0x0096, 0x0086, 0x0097, 0x0098, 0x0099, 0x009A, 0x008A, 0x009B, 0x009C, 0x009D, 0x007B, 0x009E, 0x0081, 0x0080, 0x009F, 0x0086, 0x008F, 0x0079, 0x00A0, 0x0080, 0x008C, 0x0080, 0x0080, 0x0086, 0x0090, 0x0089,
    0x00A1, 0x00A2, 0x0089, 0x0082, 0x00A3, 0x00A4, 0x00A5, 0x00A6, 0x00A7, 0x00A8, 0x00A9, 0x008F, 0x009C, 0x00AA, 0x0086, 0x007A, 0x0086, 0x00AB, 0x00AC, 0x00AD, 0x00AD, 0x00AE, 0x00AF, 0x00AD, 0x00B0, 0x00AD, 0x00AD, 0x0087, 0x00B1, 0x0079,
    0x00B2, 0x0079, 0x00B3, 0x00B4, 0x00B5, 0x00B6, 0x00B7, 0x00B8, 0x00B9, 0x00BA, 0x00BB, 0x00BC, 0x00BD, 0x00BE, 0x00BF, 0x00C0, 0x00C1, 0x00C2, 0x00C3, 0x00C4, 0x00C5, 0x00C6, 0x00C7, 0x00C8, 0x00C9, 0x00CA, 0x00CB, 0x00CC, 0x00CD, 0x00CE,
};

const u8 MaybeCharTable[122] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x21, 0x22, 0x23, 0x24, 0x2B, 0x2C, 0x30, 0x31, 0x34, 0x35, 0x36, 0x38, 0x39, 0x53,
    0x0D, 0x20, 0x25, 0x26, 0x28, 0x29, 0x2D, 0x2E, 0x2F, 0x32, 0x33, 0x37, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x46, 0x47, 0x48, 0x49, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x54, 0x56, 0x57, 0x58, 0x5A, 0x5B, 0x5C, 0x05,
    0x06, 0x0C, 0x19, 0x27, 0x2A, 0x44, 0x45, 0x4A, 0x52, 0x55, 0x59, 0x5D, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x00,
};

const MsgID ALIGNED(2) UnlockMinigameMsgIDs[7] = {0x00D2, 0x00D3, 0x00D4, 0x00D5, 0x00D6, 0x00D7, 0x00D8};

static const u8 sECardMinigameKeyIDs[7] = {0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8};

static const Coords32 sLogoPositions[9] = {
    {PIXEL(25),  PIXEL(48)},
    {PIXEL(45),  PIXEL(48)},
    {PIXEL(66),  PIXEL(48)},
    {PIXEL(88),  PIXEL(48)},
    {PIXEL(111), PIXEL(48)},
    {PIXEL(139), PIXEL(50)},
    {PIXEL(162), PIXEL(48)},
    {PIXEL(198), PIXEL(48)},
    {PIXEL(152), PIXEL(48)},
};  // 0x08385FA4

static const s32 sLogoLetterWaypointX[8] = {PIXEL(160), PIXEL(160), PIXEL(160), PIXEL(160), PIXEL(160), PIXEL(80), PIXEL(80), PIXEL(80)};  // 0x08385FEC

static const Coords32 sLogoLetterPositions[8] = {
    {PIXEL(25),  PIXEL(48)},
    {PIXEL(45),  PIXEL(48)},
    {PIXEL(66),  PIXEL(48)},
    {PIXEL(88),  PIXEL(48)},
    {PIXEL(111), PIXEL(48)},
    {PIXEL(139), PIXEL(50)},
    {PIXEL(162), PIXEL(48)},
    {PIXEL(198), PIXEL(48)},
};  // 0x0838600C

static const Coords32 sLogoLetterOffsets[4] = {
    {PIXEL(52),  PIXEL(-30)},
    {PIXEL(-10), PIXEL(92) },
    {PIXEL(-10), PIXEL(-30)},
    {PIXEL(52),  PIXEL(92) },
};  // 0x0838604C

static void Intro_InitMinigameSelect(Intro*);
static void Intro_SelectMinigame(Intro*);
static void Intro_ShowMinigameRules(Intro*);
static void Intro_StartMinigame(Intro*);

// ミニゲームの選択の流れ (mode[1]), Intro_Minigame の関数表の添字
enum IntroMinigameMode {
  INTRO_MINIGAME_INIT,    // 準備
  INTRO_MINIGAME_SELECT,  // ミニゲームを選ぶ
  INTRO_MINIGAME_RULES,   // ルールを表示する
  INTRO_MINIGAME_START,   // 選んだミニゲームを始める
};

static void Intro_Minigame(Intro* p) {
  static const IntroLoopFunc sIntroMinigameScripts[4] = {
      Intro_InitMinigameSelect,
      Intro_SelectMinigame,
      Intro_ShowMinigameRules,
      Intro_StartMinigame,
  };
  (sIntroMinigameScripts[p->mode[1]])(p);
}

static void Intro_InitMinigameSelect(Intro* p) {
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
  gPaletteManager.post_process = NULL;
  RemoveAllPaletteAnimations();
  gBlendRegBuffer.bldcnt = 0;
  gWindowRegBuffer.dispcnt = 0;
  gWindowRegBuffer.winin[2] = 0xFF;
  gMOSAIC = 0;
  gPaletteManager.buf[0] = RGB_BLACK;
  TextPrinter_LoadAsciiFont();
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
  p->work.minigame.cursor = 0;
  p->mode[2] = 0;
  p->mode[1] = INTRO_MINIGAME_SELECT;
}

static const u8 sMinigameKeyIDs[8] = {0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8};

static const u16 sMinigameNameStringIDs[7] = {0x020E, 0x0210, 0x0212, 0x0214, 0x0216, 0x0218, 0x021A};

static void Intro_SelectMinigame(Intro* p) {
  s16 row = 0;
  s16 i = 0;
  switch (p->mode[2]) {
    case 0: {
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= (DISPCNT_BG0_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
      SHADOW_BGCNT(3) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(6);
      SET_SHADOW_BGOFS(3, 0, 0);
      LoadGraphic(&gGraphic_MiscMenu, CHAR_BASE(2));
      LoadPalette(&gPalette_MiscMenu, 0);
      Bg_LoadMap(USE_BG3, gBgMapOffsets, BG_MINIGAME_SELECT, 0, 0);
      StartPaletteAnimation(PANIM_64, 0);
      gBlendRegBuffer.bldcnt = BLDCNT_TGT1_BG0 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD;
      gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(16, 0);
      TextPrinter_LoadAsciiFont();
      TextPrinter_LoadBigFontPaletteForMinigame();
      p->work.minigame.count = (gSystemSaveData.keys[2 + 0] == (gSineTable[10 + 0] & 0xFF)) + (gSystemSaveData.keys[2 + 1] == (gSineTable[10 + 1] & 0xFF)) + (gSystemSaveData.keys[2 + 2] == (gSineTable[10 + 2] & 0xFF)) +
                               (gSystemSaveData.keys[2 + 3] == (gSineTable[10 + 3] & 0xFF)) + (gSystemSaveData.keys[2 + 4] == (gSineTable[10 + 4] & 0xFF)) + (gSystemSaveData.keys[2 + 5] == (gSineTable[10 + 5] & 0xFF)) +
                               (gSystemSaveData.keys[2 + 6] == (gSineTable[10 + 6] & 0xFF));
      p->titleFrame = 16;
      p->frame = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      u8 prev = p->work.minigame.cursor;
      if (gInput[0].repeat & DPAD_DOWN) {
        p->work.minigame.cursor++;
      }
      if (gInput[0].repeat & DPAD_UP) {
        p->work.minigame.cursor += p->work.minigame.count - 1;
      }
      p->work.minigame.cursor %= p->work.minigame.count;
      if (prev != p->work.minigame.cursor) {
        PlaySound(SE_CURSOR);
      }
      if (p->titleFrame < 16) {
        p->titleFrame++;
        gBlendRegBuffer.bldalpha = BLDALPHA_BLEND1(p->titleFrame & 0x1F, 16 - p->titleFrame);
      }
      if (p->frame < 32) {
        p->frame++;
        gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = p->frame;
      } else if (gInput[0].pressed & (A_BUTTON | START_BUTTON)) {
        PlaySound(SE_YES);
        p->mode[2] += 2;
      } else if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        RemovePaletteAnimation(PANIM_64);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->frame != 0) {
        p->frame--;
        gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = p->frame;
      } else {
        RemovePaletteAnimation(PANIM_64);
        Intro_SetMode(p, INTRO_TITLE_SCREEN);
      }
      break;
    }
    case 3: {
      if (p->titleFrame != 0) {
        p->titleFrame--;
        gBlendRegBuffer.bldalpha = BLDALPHA_BLEND1(p->titleFrame & 0x1F, 16 - p->titleFrame);
      } else {
        p->mode[2] = 0;
        p->mode[1] = INTRO_MINIGAME_RULES;
      }
      break;
    }
  }

  StepPaletteAnimation(PANIM_64);
  for (; row < p->work.minigame.count && i < 7; i++) {
    if (gSystemSaveData.keys[sMinigameKeyIDs[i] - 0xF0] == (gSineTable[(u8)(sMinigameKeyIDs[i] + 24)] & 0xFF)) {
      if (p->work.minigame.cursor == row) {
        p->work.minigame.id = i;
      }
      TextPrinter_Print(STRING(sMinigameNameStringIDs[i] + (p->work.minigame.cursor == row ? 0 : 1)), 8, 10 - p->work.minigame.count + row * 2);
      row++;
    }
  }
}

static void Intro_ShowMinigameRules(Intro* p) {
  static const StringID sMinigameRuleStrings[7] = {
      STR_MINIGAME_DESC(0),
      STR_MINIGAME_DESC(1),
      STR_MINIGAME_DESC(2),
      STR_MINIGAME_DESC(3),
      STR_MINIGAME_DESC(4),
      STR_MINIGAME_DESC(5),
      STR_MINIGAME_DESC(6),
  };

  switch (p->mode[2]) {
    case 0: {
      p->titleFrame = 0;
      p->frame = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->titleFrame < 16) {
        p->titleFrame++;
        gBlendRegBuffer.bldalpha = BLDALPHA_BLEND1(p->titleFrame & 0x1F, 16 - p->titleFrame);
      }
      if (gInput[0].pressed & (A_BUTTON | START_BUTTON)) {
        PlaySound(SE_YES);
        p->mode[2]++;
      } else if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        p->mode[2] += 2;
      }
      break;
    }
    case 2: {
      if (p->frame != 0) {
        p->frame--;
        gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = p->frame;
      } else {
        RemovePaletteAnimation(PANIM_64);
        gBlendRegBuffer.bldcnt = 0;
        p->mode[2] = 0;
        p->mode[1] = INTRO_MINIGAME_START;
      }
      break;
    }
    case 3: {
      if (p->titleFrame != 0) {
        p->titleFrame--;
        gBlendRegBuffer.bldalpha = BLDALPHA_BLEND1(p->titleFrame & 0x1F, 16 - p->titleFrame);
      } else {
        p->mode[2] = 1;
        p->mode[1] = INTRO_MINIGAME_SELECT;
      }
      break;
    }
    default: {
      break;
    }
  }

  StepPaletteAnimation(PANIM_64);
  TextPrinter_Print(STRING(STR_MINIGAME_RULE_TITLE), 13, 2);
  TextPrinter_Print(STRING(sMinigameRuleStrings[p->work.minigame.id]), 3, 4);
}

static void Intro_StartMinigame(Intro* p) {
  switch (p->mode[2]) {
    case 0: {
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
      gPaletteManager.post_process = NULL;
      RemoveAllPaletteAnimations();
      gBlendRegBuffer.bldcnt = 0;
      gWindowRegBuffer.dispcnt = 0;
      gWindowRegBuffer.winin[2] = 0xFF;
      gMOSAIC = 0;
      gPaletteManager.buf[0] = RGB_BLACK;
      TextPrinter_LoadAsciiFont();
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      SwitchProcess(TRUE);
      SetGameMode(&gGameState, (p->work.minigame.id << 8) + 3);
      ResetProcess(1, Process_Game);  // P0 は このプロセスで使っているので デモプレイは P1 で実行される
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (gProcessManager.processes[1].status == PROCESS_DISABLED) {
        p->mode[2] = 0;
        p->mode[1] = INTRO_MINIGAME_SELECT;
      }
      break;
    }
  }
}
