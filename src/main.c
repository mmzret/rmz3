#include "bg.h"
#include "blend.h"
#include "game.h"
#include "gfx.h"
#include "global.h"
#include "input.h"
#include "intr.h"
#include "intro.h"
#include "link.h"
#include "memory.h"
#include "mosaic.h"
#include "oam.h"
#include "palette.h"
#include "palette_animation.h"
#include "process.h"
#include "sram.h"
#include "text.h"
#include "window.h"

void Sram_Reset(void);
void ClearVRAM(void);
void InitSound(void);
void TextPrinter_Init(void* tilemap);
static void usrHBlankCallback(void);
static void usrVBlankCallback(void);
static NORETURN void Process_System(Process*);
void doGraphicTransferTasks(void);

void SoundHBlank(void);
void SoundVBlank(void);

// hblankCallback を呼ぶ行を変える, 今の行がまだその行に届いていなければ今のフレームから VCount 割り込みの行も合わせる
#define SET_LYC(line)         \
  {                           \
    u8 _line = (line);        \
    if (REG_VCOUNT < _line) { \
      REG_DISPSTAT_H = _line; \
    }                         \
    gIntrManager.lyc = _line; \
  }

// 起動時のエントリポイント, ハードウェアと各サブシステムを初期化して, ソフトリセットとシステムのプロセスを登録しスケジューラを回す
void AgbMain(void) {
  ClearMemory();
  Intr_Init();
  clear0x020014e0();
  Input_Init();
  Sram_Reset();
  REG_DISPCNT = DISPCNT_FORCED_BLANK;
  ClearVRAM();
  InitPaletteManager();
  RemoveAllPaletteAnimations();
  Bg_Reset();
  Oam_Reset();
  Blend_Reset();
  Window_Reset();
  Mosaic_Reset();
  InitSound();
  EnableBG0(gGameState.bg0, SCREEN_BASE(0), 704 * sizeof(BgMapEntry), RGB(0, 30, 0));
  TextPrinter_Init(gGameState.bg0);
  (*(u16*)(&gPaletteManager.buf[0])) = RGB_WHITE;
  gIntrManager.vblanksPerFrame = 1;
  gIntrManager.hblankCallback = usrHBlankCallback;
  SET_LYC(0);
  gIntrManager.vblankCallback = usrVBlankCallback;
  gGameState.softResetEnabled = TRUE;
  Intro_SetMode(&gIntro, INTRO_CAPCOM_INTI);
  gIntro.demoID = 0;

  InitScheduler(TRUE);
  ResetProcess(0, Process_SoftReset);  // Process_SoftReset -> Process_Intro -> Process_Game
  ResetProcess(2, Process_System);

  RunScheduler();
}

void Process_SoftReset(Process* _) {
  gIntrManager.vblanksPerFrame = 1;
  Bg_Reset();
  EnableBG0(gGameState.bg0, SCREEN_BASE(0), 704 * sizeof(BgMapEntry), RGB(0, 30, 0));
  gInput[0].repeatDelay = 24;
  gInput[0].repeatInterval = 4;
  gInput[1].repeatDelay = 24;
  gInput[1].repeatInterval = 4;
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
  gPaletteManager.post_process = NULL;
  RemoveAllPaletteAnimations();
  gBlendRegBuffer.bldcnt = 0;
  gWindowRegBuffer.dispcnt = 0;
  gWindowRegBuffer.winin[2] = 0xFF;
  gMOSAIC = 0x00;
  (*(u16*)(&gPaletteManager.buf[0])) = RGB_BLACK;
  StopAllMusics();
  TextPrinter_LoadAsciiFont();
  TextPrinter_LoadKanaFont();
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
  SET_SHADOW_BGOFS(0, 0, 0);
  if (gIntro.mode[0] == INTRO_CAPCOM_INTI) {
    (*(u16*)(&gPaletteManager.buf[0])) = RGB_WHITE;
  }
  SwitchProcess(TRUE);
  exec(Process_Intro);
}

// 毎フレーム回るシステムの Process, ゲーム速度ぶんの VBlank を待ってバッファをハードウェアへ反映し, ソフトリセットの入力を見る
static NORETURN void Process_System(Process* p) {
  SystemBuffer* heap = &gSystemBuffer;
  u16* head = &heap->ofs;
  vu8* ratio = &gIntrManager.vblanksPerFrame;
  while (TRUE) {
    TextPrinter_Draw();
    TransferAnimatedPalettesToPaletteBuffer();

    // SystemBuffer の表と裏を入れ替えて空にする
    heap->idx = (heap->idx == 0);
    *head = 0;
    Sram_Update();

    // ゲーム速度ぶんのフレームが過ぎ, VBlank に入るまで待つ
    do {
    } while ((gIntrManager.vblankCount < *ratio) || (REG_VCOUNT != 161));
    gIntrManager.vblankCount = 0;

    // VBlank の間に入力を読み, 各バッファをハードウェアへ反映する
    Input_Update();
    REG_DISPCNT &= ~DISPCNT_FORCED_BLANK;
    Bg_Flush();
    Oam_Flush();
    Blend_Flush();
    Window_Flush();
    Mosaic_Flush();
    Intr_FlushRaster();
    TextPrinter_LoadGlyphTiles();
    FlushPalette();
    doGraphicTransferTasks();

    // A+B+START+SELECT を押したままどれかを押し直すとソフトリセットする
    if (gSramState.mode == 0) {
      if (gGameState.softResetEnabled != 0) {
        if (((gInput[0].held & (SELECT_BUTTON | START_BUTTON)) == (SELECT_BUTTON | START_BUTTON)) && (gInput[0].held & A_BUTTON) && (gInput[0].held & B_BUTTON)) {
          if ((gInput[0].pressed & (SELECT_BUTTON | START_BUTTON)) || (gInput[0].pressed & A_BUTTON) || (gInput[0].pressed & B_BUTTON)) {
            disableProcess(0);
            disableProcess(1);
            Intro_SetMode(&gIntro, INTRO_COME_BACK_TITLE);
            ResetProcess(0, Process_SoftReset);
          }
        }
      }
    }
    InterruptSystemProcess(p, 1);
  }
}

static void usrHBlankCallback(void) { SoundHBlank(); }

static void usrVBlankCallback(void) {
  LinkVSync();
  SoundVBlank();
}
