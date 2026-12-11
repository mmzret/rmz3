#include "game/play.h"

#include "bg.h"
#include "blend.h"
#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "element.h"
#include "enemy.h"
#include "entity.h"
#include "entity_system.h"
#include "game.h"
#include "game/disk_analysis.h"
#include "game/menu.h"
#include "game/minigame.h"
#include "game/play/field.h"
#include "global.h"
#include "graphic.h"
#include "hitbox.h"
#include "hud.h"
#include "messages.h"
#include "mosaic.h"
#include "msg_window.h"
#include "palette.h"
#include "palette_animation.h"
#include "pickup.h"
#include "player.h"
#include "player/zero.h"
#include "player/zero_mode.h"
#include "process.h"
#include "progress.h"
#include "projectile.h"
#include "renderer.h"
#include "score.h"
#include "sound.h"
#include "spawn.h"
#include "stagerun.h"
#include "text.h"
#include "vfx.h"
#include "weapon.h"
#include "window.h"
#include "world.h"

static u16 sCyberSpaceColorHashtable[96];  // 0x02000048, 元のRGB555 の各色　を足した値をインデックスにして、変換後のRGB555の色を返すテーブル
static u8 gCyberSpaceFilterPhase;          // 0x02000108, サイバー空間の色を揺らす sin の位相

// gSaveSlotReadBuffer (src/game/play/field/manage_save_data.c) と同じレイアウト
static GameSaveData gSaveScreenReadBuffer;           // 0x02000110, Play_SystemSaveScreen がセーブデータを読む先
static bool8 gSaveScreenSlotExists[SECTOR_NUM];      // 0x02000360, そのスロットにセーブデータがあるか
static u32 gSaveScreenSlotPlayTime[SECTOR_NUM];      // 0x02000368, プレイ時間 (フレーム単位)
static u32 gSaveScreenSlotRank[GAME_SECTOR_NUM];     // 0x02000380, ランク
static u8 gSaveScreenSlotLap[GAME_SECTOR_NUM + 1];   // 0x02000394, 周回数
static u8 gSaveScreenSlotMode[GAME_SECTOR_NUM + 1];  // 0x0200039C, 0: ノーマル, 1: ハード, 2: アルティメット

static const u16 sCyberSpaceRampHigh[32];
static const GameLoopFunc sPlayStates[16];

extern const Graphic gGraphic_GameOverString;
extern const Palette gPalette_GameOverString;
extern const Graphic gGraphic_OpeningAnim1;
extern const Palette gPalette_OpeningAnim1;
extern const Graphic gGraphic_OpeningAnim2;
extern const Palette gPalette_OpeningAnim2;

static void PostProcess_CyberSpaceColorFilter(void);
static void RecolorPaletteByBrightness(u32* pal, u32 length, u32 mask, u16* lut);

// サイバー空間の色, 暗い緑から明るい緑への濃淡, sCyberSpaceColorHashtable の 0..63 に間隔を揺らして引き写す
static const u16 sCyberSpaceRampLow[64] = {
    0x0000, 0x0000, 0x8000, 0x0020, 0x0020, 0x8020, 0x0040, 0x0040, 0x8040, 0x0060, 0x0060, 0x8060, 0x0080, 0x0080, 0x8080, 0x00A0, 0x00A0, 0x80A0, 0x00C0, 0x00C0, 0x80C0, 0x00E0, 0x00E0, 0x80E0, 0x0100, 0x0100, 0x8100, 0x0120, 0x0120, 0x8120, 0x0140, 0x0140,
    0x8140, 0x0160, 0x0160, 0x8160, 0x0180, 0x0180, 0x8180, 0x01A0, 0x01A0, 0x81A0, 0x01C0, 0x01C0, 0x81C0, 0x01E0, 0x01E0, 0x81E0, 0x0200, 0x0200, 0x8200, 0x0220, 0x0220, 0x8220, 0x0240, 0x0240, 0x8240, 0x0260, 0x0260, 0x8260, 0x0280, 0x0280, 0x8280, 0x02A0,
};

// サイバー空間の色, sCyberSpaceRampLow の続きから白まで, sCyberSpaceColorHashtable の 64..95 にそのまま写す
static const u16 sCyberSpaceRampHigh[32] = {
    0x02A0, 0x82A0, 0x02C0, 0x02C0, 0x82C0, 0x02E0, 0x02E0, 0x82E0, 0x0300, 0x0300, 0x8300, 0x0320, 0x8320, 0x8320, 0x0340, 0x8340, 0x8340, 0x1364, 0x2789, 0xB78D, 0xCBB2, 0x5BD6, 0x6FFB, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
};

/**
 * @brief セーブデータの1行分のテキストを描画する
 * @param idx Save sector index (0..)
 * @param rank 0: F, 1: E, 2: D, 3: C, 4: B, 5: A, 6: S
 * @param playTime プレイ時間 (フレーム単位)
 * @param lap 何周目か (0: 1周目, 1: 2周目, ...)
 * @param mode 0: Normal, 1: Hardmode, 2: Ultimate
 * @param y8 描画先のy座標 (タイル単位)
 * @details ▷${idx+1} レベル${rank} ${playTime} ${lap} ${mode}, e.g.  ▷1 レベルS 01:21'20 2 H
 * @note 0x080EE00C
 * @note Play_SystemSaveScreen から呼ばれる (フィールドでのセーブは PrintSaveDataRow)
 */
void Play_PrintSaveDataRow(u8 idx, u8 rank, u32 playTime, u8 lap, u8 mode, u8 y8) {
  s32 x = 7;                                                                   // 行の左端の x 座標 (タイル単位)
  TextPrinter_Print(gStrNumber(1 + idx), x, y8);                               // ${idx+1}
  TextPrinter_Print(STRING(STR_RANK(rank)), x + 2, y8);                        // レベル${rank}
  TextPrinter_Print(gStrNumber(playTime / (60 * 60 * 60 * 10)), x + 7, y8);    // Hour (digit 10)
  TextPrinter_Print(gStrNumber((playTime / (60 * 60 * 60)) % 10), x + 8, y8);  // Hour (digit 1)
  TextPrinter_Print(STRING(STR_COLON), x + 9, y8);                             // :
  TextPrinter_Print(gStrNumber((playTime / (60 * 60 * 10)) % 6), x + 10, y8);  // Minute (digit 10)
  TextPrinter_Print(gStrNumber((playTime / (60 * 60)) % 10), x + 11, y8);      // Minute (digit 1)
  TextPrinter_Print(STRING(STR_MINUTE_MARK), x + 12, y8);                      // '
  TextPrinter_Print(gStrNumber((playTime / (60 * 10)) % 6), x + 13, y8);       // Second (digit 10)
  TextPrinter_Print(gStrNumber((playTime / 60) % 10), x + 14, y8);             // Second (digit 1)
  if (lap > 0) {
    if (lap > 9) TextPrinter_Print(gStrNumber((u8)(lap / 10)), x + 16, y8);
    TextPrinter_Print(gStrNumber((u8)(lap % 10)), x + 17, y8);
  }
  if (mode == GAMEMODE_HARD) {  // H (Hardmode)
    TextPrinter_Print(STRING(STR_HARD_MARK), x + 18, y8);
  } else if (mode == GAMEMODE_ULTIMATE) {  // U (Ultimate mode)
    TextPrinter_Print(STRING(STR_ULTIMATE_MARK), x + 18, y8);
  }
}

void EnableCyberSpaceColorFilter(void) {
  MemCopy32(sCyberSpaceRampHigh, &sCyberSpaceColorHashtable[64], 64);
  gCyberSpaceFilterPhase = 0;
  gPaletteManager.post_process = PostProcess_CyberSpaceColorFilter;
}

void DisableCyberSpaceColorFilter(void) { gPaletteManager.post_process = NULL; }

// 明るさ (R + G + B) から色を引くテーブルを作り直して, サイバー空間の対象のパレットに掛ける
// 暗い側の 64 段は緑の濃淡を引く間隔を sin で揺らすので, 色がゆらゆらと明滅する
static void PostProcess_CyberSpaceColorFilter(void) {
  s16 i;
  u32 stepLow, stepHigh;
  u32 acc = 0;

  // 前半 32 段は揺れる間隔で進み, 後半 32 段は残りを均等に割ってちょうど sCyberSpaceRampLow の末尾に着く
  gCyberSpaceFilterPhase++;
  stepLow = (SIN(gCyberSpaceFilterPhase) * 16 + 0x1400) >> 1;
  for (i = 0; i < 32; i++) {
    sCyberSpaceColorHashtable[i] = sCyberSpaceRampLow[acc >> 12];
    acc += stepLow;
  }
  stepHigh = (0x40000 - stepLow * 32) / 32;
  for (; i < 64; i++) {
    sCyberSpaceColorHashtable[i] = sCyberSpaceRampLow[acc >> 12];
    acc += stepHigh;
  }

  for (i = 4; i < 10; i++) {
    if ((gSpawnManager.cyberOBPs >> i) & 1) {
      RecolorPaletteByBrightness((u32*)(OBJ_PLTT + i * 32), 16, 0x001F001F, sCyberSpaceColorHashtable);
    }
  }
  RecolorPaletteByBrightness((u32*)(OBJ_PLTT + 2 * 32), 16, 0x001F001F, sCyberSpaceColorHashtable);
  RecolorPaletteByBrightness((u32*)(OBJ_PLTT + 10 * 32), 16, 0x001F001F, sCyberSpaceColorHashtable);
  RecolorPaletteByBrightness((u32*)(BG_PLTT + 2 * 32), 14 * 16, 0x001F001F, sCyberSpaceColorHashtable);
}

/**
 * @brief パレットの各色を R + G + B の和で引いたテーブルの色に置き換える (サイバー空間の色)
 * @param length 2byte 単位の長さ = 色数
 * @param mask 0x001F001F, 2 色ぶんの 1 チャンネル (5bit) を取り出す
 * @param lut sCyberSpaceColorHashtable
 * @note 0x080EE328
 * @note 手書きのアセンブリ, push の前に length を半分にし, ループ末尾の subs の結果を cmp なしで bne が使い, lr を積まずに bx lr で戻るので agbcc では一致しない
 */
NAKED static void RecolorPaletteByBrightness(u32* pal, u32 length, u32 mask, u16* lut) { INCFUNC("asm/func/RecolorPaletteByBrightness.inc"); }

static void Play_NewGame(GameState*);
static void Play_Continue(GameState*);
static void Play_Nop2(GameState*);
static void Play_EnterField(GameState*);
static void Play_Field(GameState*);
static void Play_OpenMenu(GameState*);
static void Play_CloseMenu(GameState*);
static void Play_SwitchCyberspace(GameState*);
static void Play_EndRun(GameState*);
static void Play_GameOver(GameState*);
static void Play_Nop10(GameState*);
static void Play_UnlockMinigame(GameState*);
static void Play_SystemSaveScreen(GameState*);
static void Play_StartSpecialMode(GameState*);
static void Play_StartDemoPlay(GameState*);
static void Play_SkipEvent(GameState*);

void Scene_Play(GameState* g) {
  static const GameLoopFunc sPlayStates[16] = {
      [PLAY_STATE_NEW_GAME] = Play_NewGame,
      [PLAY_STATE_CONTINUE] = Play_Continue,
      [PLAY_STATE_NOP_2] = Play_Nop2,
      [PLAY_STATE_ENTER_FIELD] = Play_EnterField,
      [PLAY_STATE_FIELD] = Play_Field,
      [PLAY_STATE_OPEN_MENU] = Play_OpenMenu,
      [PLAY_STATE_CLOSE_MENU] = Play_CloseMenu,
      [PLAY_STATE_SWITCH_CYBERSPACE] = Play_SwitchCyberspace,
      [PLAY_STATE_END_RUN] = Play_EndRun,
      [PLAY_STATE_GAME_OVER] = Play_GameOver,
      [PLAY_STATE_NOP_10] = Play_Nop10,
      [PLAY_STATE_UNLOCK_MINIGAME] = Play_UnlockMinigame,
      [PLAY_STATE_SYSTEM_SAVE_SCREEN] = Play_SystemSaveScreen,
      [PLAY_STATE_START_SPECIAL_MODE] = Play_StartSpecialMode,
      [PLAY_STATE_START_DEMO_PLAY] = Play_StartDemoPlay,
      [PLAY_STATE_SKIP_EVENT] = Play_SkipEvent,
  };
  (sPlayStates[g->mode[1]])(g);
}

// 0x080EE378
void SaveGraphicState(GameState* g) {
  g->savedColor0 = gPaletteManager.buf[0];
  World_SaveDispRegister();

  MemCopy32(&gBlendRegBuffer, &g->savedBlendRegister, sizeof(WramBlendRegister));
  gBlendRegBuffer.bldcnt = 0;

  MemCopy32(&gWindowRegBuffer, &g->savedWindowRegister, sizeof(WramWindowRegister));
  gWindowRegBuffer.dispcnt = 0;
  gWindowRegBuffer.winin[2] = 0xFF;

  MemCopy32(OBJ_VRAM1, g->savedObjVRAM, OBJ_VRAM1_SIZE);
  MemCopy32(&gPaletteManager.buf[256], g->savedObjPal, OBJ_PLTT_SIZE);
}

// 0x080EE42C
void RestoreGraphicState(GameState* g) {
  World_RestoreBackground();
  MemCopy32(&g->savedBlendRegister, &gBlendRegBuffer, sizeof(WramBlendRegister));
  MemCopy32(&g->savedWindowRegister, &gWindowRegBuffer, sizeof(WramWindowRegister));
  MemCopy32(g->savedObjVRAM, OBJ_VRAM1, OBJ_VRAM1_SIZE);
  MemCopy32(g->savedObjPal, &gPaletteManager.buf[256], OBJ_PLTT_SIZE);
  gPaletteManager.buf[0] = g->savedColor0;
}

static void Play_NewGame(GameState* g) {
  (&(g->save))->gameMode = GAMEMODE_NORMAL;
  gGameState.z2 = gGameState.z3 = gPlayers;
  (g->save).stageID = ST_SPACECRAFT;
  (&(g->save))->lap = 0;
  Progress_Init(&(g->save).progress);
  TotalScore_Clear(&(g->save).totalScore);
  SecretDisk_ClearAll((g->save).disk);
  CyberElf_ResetFlags((g->save).elf);
  ClearZeroStatus(&(g->save).status);
  if ((gSystemSaveData.keys[0] == (gSineTable[8] & 0xFF)) && (gInput[0].held & L_BUTTON)) {
    (&(g->save))->gameMode = GAMEMODE_HARD;
    SET_FLAG((g->save).progress.flags, FLAG_HARD);
    SecretDisk_ClearAllHard((g->save).disk);
    CyberElf_ResetFlagsHard((g->save).elf);
    ClearZeroStatusHard(&(g->save).status);
  }
  if ((gSystemSaveData.keys[1] == (gSineTable[9] & 0xFF)) && (gInput[0].held & R_BUTTON)) {
    (&(g->save))->gameMode = GAMEMODE_ULTIMATE;
    SET_FLAG((g->save).progress.flags, FLAG_ULTIMATE);
    SecretDisk_UnlockAll((g->save).disk);
    CyberElf_UnlockAllForUltimate((g->save).elf);
    ClearZeroStatusUltimate(&(g->save).status);
  }
  StageRun_Init((g->save).stageID);
  if ((&(g->save))->gameMode == GAMEMODE_NORMAL) {
    SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
  } else {
    SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_START_SPECIAL_MODE, 0, 0));
  }
}

// 0x080EE614
static void Play_Continue(GameState* g) {
  (g->save).stageID = ST_BASE;
  gGameState.z2 = gGameState.z3 = gPlayers;
  Progress_Init(&(g->save).progress);
  TotalScore_Clear(&(g->save).totalScore);
  SecretDisk_ClearAll((g->save).disk);
  CyberElf_ResetFlags((g->save).elf);
  ClearZeroStatus(&(g->save).status);
  StageRun_Load((g->save).stageID, 1);
  SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 1, 0x60));
}

static void Play_Nop2(GameState* _) {}

static void Play_EnterField(GameState* g) {
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
  gPaletteManager.post_process = NULL;
  RemoveAllPaletteAnimations();
  gBlendRegBuffer.bldcnt = 0;
  gWindowRegBuffer.dispcnt = 0;
  gWindowRegBuffer.winin[2] = 0xFF;
  gMOSAIC = 0;
  gPaletteManager.buf[0] = RGB_BLACK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
  SET_SHADOW_BGOFS(0, 0, 0);
  g->fieldFrame = 0xFFFFFFFF;
  g->inMenu = FALSE;
  Renderer_Init(&g->rendererMain);
  Hitbox_ResetManager();
  ResetEntityEnvironment();
  gRng = (u32)(g->save).stageID;
  s32_0202f334 = -1;
  gFieldFramePtr = &g->fieldFrame;
  pZero2 = g->z2;
  InitPlayerHeader(&g->entityHeaders[ENTITY_PLAYER], gPlayers, 1);
  InitWeaponHeader(&g->entityHeaders[ENTITY_WEAPON], gWeapons, 24);
  InitBossHeader(&g->entityHeaders[ENTITY_BOSS], gBosses, 5);
  InitEnemyHeader(&g->entityHeaders[ENTITY_ENEMY], gEnemies, 18);
  InitProjectileHeader(&g->entityHeaders[ENTITY_PROJECTILE], gProjectiles, 24);
  InitVFXHeader(&g->entityHeaders[ENTITY_VFX], gVFXs, 64);
  InitSolidHeader(&g->entityHeaders[ENTITY_SOLID], gSolids, 22);
  InitPickupHeader(&g->entityHeaders[ENTITY_ITEM], gPickups, 10);
  InitElfHeader(&g->entityHeaders[ENTITY_ELF], gElfEntities, 16);
  Element_Init();
  HUD_Reset(gGameState.bg0);
  MsgWin_Reset(gGameState.bg0);
  LoadZeroStatus(g->z2, &(g->save).status);
  StageRun_Clear(&g->rendererMain);
  g->mode[1]++;  // -> PLAY_STATE_FIELD
}

/**
 * @brief ステージを遊んでいる間の 1 フレーム, ステージの進行, エンティティの更新と当たり判定, 描画, メニューを開く操作を処理する
 * @note PLAY_STATE_FIELD, メニューを開いている間やヒットストップ中も呼ばれ, そのときはエンティティを止めて描画だけ行う
 */
static void Play_Field(GameState* g) {
  bool8 pause = gPause;
  bool8 isPaused;
  bool32 escape;

  // メニュー, 体力回復の演出, ヒットストップの間はエンティティを止める (gPause はそれとは別の一時停止)
  isPaused = g->inMenu || gLifeRecoverAmount != 0 || gInHitStopFrames;

  // フレームの初めに描画キューと白塗りのフラグを空にする
  g->fieldFrame++;
  Renderer_Clear(&g->rendererMain);
  gMatrixCount = 0;
  MemFill32(0, gWhitePaintFlags, 32);

  // 時間を止めるサイバーエルフ: 効果が切れるまで数え, 残り 3 秒で急かす音を鳴らし, 切れたら BGM を戻す
  if (FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED) && (!isPaused) && (!pause)) {
    if (gTimeElfTimer != 0) {
      if (gTimeElfTimer & 0x8000) {  // 使った直後は bit15 が立っていて, ここで BGM を下げて効果音を鳴らす
        TurnDownBGM();
        PlaySound(SE_TIME_ELF);
        gTimeElfTimer &= 0x7FFF;
      } else if (gTimeElfTimer < SECOND(3)) {
        if (isSoundPlaying(SE_TIME_ELF)) {
          StopSound(SE_TIME_ELF);
        }
        if (!isSoundPlaying(SE_TIME_ELF_HURRY)) {
          PlaySound(SE_TIME_ELF_HURRY);
        }
      }
      gTimeElfTimer--;
    } else {
      TurnUpBGM();
      CLEAR_FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED);
      if (isSoundPlaying(SE_TIME_ELF_HURRY)) {
        StopSound(SE_TIME_ELF_HURRY);
      }
    }
  }

  // ステージのスクリプトを進め, ステージから出るならラン終了へ
  escape = StageRun_Update(isPaused || pause);
  if (escape) {
    gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
    gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
    SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_END_RUN, 0, 0));
    return;
  }

  // エンティティを更新し, 当たり判定に登録し直す
  if (!isPaused) {
    // クリアタイムとプレイ時間を数える (上限で止める)
    if (((gStageRun.missionStatus & MISSION_STAY) && (!(gStageRun.vm.active & VM_ACTIVE))) && ((gStageRun.missionStatus & STOP_TIME_COUNT) == 0)) {
      if (gScore.clearTime < 359999) gScore.clearTime++;
      if ((gScore.total)->playTime < 21599999) (gScore.total)->playTime++;
    }
    Element_Update();  // ゼロの属性(エレメント)　によるグラフィックデータ？
    if (!pause) {
      UpdateColliderEntities(gSolidHeaderPtr);
      UpdateColliderEntities(gBossHeaderPtr);
      UpdateColliderEntities(gEnemyHeaderPtr);
      UpdateEntities(gZeroHeaderPtr);
      UpdateProjectiles();
      UpdateEntities(gWeaponHeaderPtr);
      UpdateEntities(gPickupHeaderPtr);
    }
    UpdateColliderEntities(gElfHeaderPtr);
    UpdateVFXs();
    Hitbox_ClearAll();
    if (!pause) {
      RegisterHitboxes(gSolidHeaderPtr);
      RegisterHitboxes(gBossHeaderPtr);
      RegisterHitboxes(gEnemyHeaderPtr);
      RegisterHitboxes(gZeroHeaderPtr);
      RegisterHitboxes(gProjectileHeaderPtr);
      RegisterHitboxes(gWeaponHeaderPtr);
      RegisterHitboxes(gPickupHeaderPtr);
      RegisterHitboxes(gElfHeaderPtr);
    }
  } else {
    Hitbox_ClearAll();
  }
  // 当たり判定を解決して, ダメージの演出を進める
  CheckItemGain(g);
  Hitbox_UpdateManager();
  RunDamageEffect(gSolidHeaderPtr);
  RunDamageEffect(gBossHeaderPtr);
  RunDamageEffect(gEnemyHeaderPtr);
  RunDamageEffect(gZeroHeaderPtr);
  RunDamageEffect(gPickupHeaderPtr);

  // 描画キューに積む (奥から: ソリッド, ボス, 敵, ゼロ, エルフ, 武器, 弾, 演出, アイテム), HUD とメッセージウィンドウ
  DrawCollidableEntity(gSolidHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gBossHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gEnemyHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gZeroHeaderPtr, &g->rendererMain);
  DrawEntity(gElfHeaderPtr, &g->rendererMain);
  DrawWeapon(&g->rendererMain);
  DrawEntity(gProjectileHeaderPtr, &g->rendererMain);
  DrawEntity(gVFXHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gPickupHeaderPtr, &g->rendererMain);
  DrawHUD(g);
  MsgWin_Update();
  RunFieldEvent(g);

  // START でメニューを開く, ゼロが生きていて, 会話中でもイベント中でもないときだけ
  if ((((gInput[0].pressed & START_BUTTON) && (*(s32*)g->mode == 0x400)) && ((((g->z2->body).status & BODY_STATUS_DEAD) == 0 && ((g->z2->body).hp != 0)))) &&
      ((((!IS_MSG_OPEN() || (MSG->mugshot == 0)) && ((gStageRun.missionStatus & DISABLE_MENU) == 0)) &&
        ((((((gStageRun.missionStatus & MISSION_STAY) && (!(gStageRun.vm.active & VM_ACTIVE))) && (gStageRun.vm.transition == TRANSITION_NONE)) && ((gGameState.mode[2] == 0 && (!pause)))) && ((gMOSAIC == 0 && (gLifeRecoverAmount == 0)))))))) {
    g->inMenu = TRUE;
    SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_OPEN_MENU, 0, 0));
  }

  StageRun_Render(isPaused || pause);
  // 敵にダメージを与えたフレームは, 全滅させたとき以外ひるみ音を鳴らす
  if ((!isPaused) && (!pause)) {
    if ((gIsPlayDamageSE) && ((gHitboxManager.sweep & SWEEP_ALL_ENEMY) == 0)) {
      PlaySound(SE_ENEMY_DAMAGE);
    }
    gIsPlayDamageSE = FALSE;
  }
  gInHitStopFrames = gHitboxManager.hitstop;  // 現在ヒットストップ中かどうかのTRUE/FALSE
}

static void Play_OpenMenu(GameState* g) {
  if (g->mode[3] == 0) {
    TurnDownBGM();
    g->frames = 32;
    g->mode[3]++;
  }
  g->frames -= 2;
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;

  if (g->frames == 0) {
    SaveGraphicState(g);
    gPaletteManager.buf[0] = RGB_BLACK;
    gVideoRegBuffer.dispcnt &= 0xC1FF;
    gMOSAIC = 0;
    PauseAllPaletteAnimations();
    DisableCyberSpaceColorFilter();
    SetGameMode(g, GAMEMODE(SCENE_MENU, 0, 0, 0));
  } else {
    void* dst;
    Renderer* r = &(g->rendererMain);
    Renderer_Clear(r);
    Hitbox_ClearAll();
    gMatrixCount = 0;
    dst = gWhitePaintFlags;
    MemFill32(0, dst, 32);
    StageRun_Update(TRUE);
    DrawCollidableEntity(gSolidHeaderPtr, r);
    DrawCollidableEntity(gBossHeaderPtr, r);
    DrawCollidableEntity(gEnemyHeaderPtr, r);
    DrawCollidableEntity(gZeroHeaderPtr, r);
    DrawEntity(gElfHeaderPtr, r);
    DrawWeapon(r);
    DrawEntity(gProjectileHeaderPtr, r);
    DrawEntity(gVFXHeaderPtr, r);
    DrawCollidableEntity(gPickupHeaderPtr, r);
    StageRun_Render(TRUE);
    DrawHUD(g);
    MsgWin_Update();
  }
}

// 0x080EEDF0
static void Play_CloseMenu(GameState* g) {
  if (g->mode[3] == 0) {
    u8 color = (ZERO_B4(g->z2)->status).body;

    if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) EnableCyberSpaceColorFilter();
    RestoreGraphicState(g);
    ResumeAllPaletteAnimations();
    g->frames = 0;

    if ((&g->save)->gameMode == GAMEMODE_HARD) {
      color = BODY_CHIP_PROTO;
    } else if ((&g->save)->gameMode == GAMEMODE_ULTIMATE) {
      color = BODY_CHIP_ULTIMA;
    }

    // z = g->z2;
    if (ZERO_B4(g->z2)->bodyShape == BODY_SHAPE_SHADOW) {
      Player_LoadZeroPalette((Entity*)g->z2, color);
      Player_LoadShadowDashPalette(g->z2, color);
    } else {
      Player_LoadZeroPalette((Entity*)g->z2, color);
    }

    if (gStageRun.missionStatus & MISSION_ESCAPE) {
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_END_RUN, 0, 0));
      return;
    }
    g->mode[3]++;
  }

  Renderer_Clear(&g->rendererMain);
  Hitbox_ClearAll();
  gMatrixCount = 0;
  MemFill32(0, gWhitePaintFlags, 32);
  StageRun_Update(TRUE);
  DrawCollidableEntity(gSolidHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gBossHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gEnemyHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gZeroHeaderPtr, &g->rendererMain);
  DrawEntity(gElfHeaderPtr, &g->rendererMain);
  DrawWeapon(&g->rendererMain);
  DrawEntity(gProjectileHeaderPtr, &g->rendererMain);
  DrawEntity(gVFXHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gPickupHeaderPtr, &g->rendererMain);
  StageRun_Render(TRUE);
  DrawHUD(g);
  MsgWin_Update();

  g->frames += 2;
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;
  if (g->frames == 32) {
    g->inMenu = FALSE;
    if (!FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED)) {
      TurnUpBGM();
    } else {
      SetStageNoiseVolume(SE_TIME_ELF);
      SetStageNoiseVolume(SE_TIME_ELF_HURRY);
    }
    SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 0, 0));
  }
}

/**
 * @brief サイバー空間のドアに入ったとき, 暗転してトンネルの背景を流し, サイバー空間の色と状態を切り替えてから元の画面に戻す
 * @note PLAY_STATE_SWITCH_CYBERSPACE, mode[3] が 0 なら入る, 1 なら出る
 */
static void Play_SwitchCyberspace(GameState* g) {
  switch (g->mode[2]) {
    case 0: {
      gHitboxManager.disabled |= HITBOXMAN_DISABLED;
      g->frames = 32;
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--g->frames != 0) break;
      pZero2->mode[1] = ZERO_CYBER, pZero2->mode[2] = CYBER_DOOR_STEP_0, pZero2->mode[3] = 0;
      g->frames = 32;
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      g->frames++;
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;
      if (g->frames < 64) break;
      SaveGraphicState(g);
      gPaletteManager.buf[0] = RGB_BLACK;
      gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG_ALL_ON | DISPCNT_WIN1_ON);
      gVideoRegBuffer.dispcnt |= DISPCNT_OBJ_ON | DISPCNT_BG1_ON;
      gMOSAIC = 0;
      PauseAllPaletteAnimations();
      SHADOW_BGCNT(1) = BGCNT_PRIORITY(0) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(2);
      SET_SHADOW_BGOFS(1, 0, 0);
      LoadGraphic(&gGraphic_OpeningAnim1, (void*)CHAR_BASE(1));
      LoadPalette(&gPalette_OpeningAnim1, 0);
      LoadGraphic(&gGraphic_OpeningAnim2, (void*)CHAR_BASE(1));
      LoadPalette(&gPalette_OpeningAnim2, 0);
      Bg_LoadMap(USE_BG1, gBgMapOffsets, BG_OP_ANIM1, 0, 0);
      DisableCyberSpaceColorFilter();
      PlaySound(SE_CYBERSPACE_WARP);
      g->frames = 64;
      g->unk_006 = 0x1000;
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (g->frames > 32) {
        g->frames--;
        gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;
      } else {
        g->frames = 0;
        g->mode[2]++;
      }
      break;
    }
    case 4: {
      if (g->frames < 64) {
        g->frames++;
        gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = (g->frames >> 1) + 32;
        break;
      }
      if (g->mode[3] == 0) {
        SET_FLAG(gRunProgress.progress.flags, IN_CYBERSPACE);
        if (gScore.missionPoint - 5 > 0) {
          gScore.missionPoint -= 5;
        } else {
          gScore.missionPoint = 0;
        }
        EnableCyberSpaceColorFilter();
      } else {
        s32* bound;
        s32 val;
        CLEAR_FLAG(gRunProgress.progress.flags, IN_CYBERSPACE);
        DisableCyberSpaceColorFilter();
        if ((gWorld.map.id & 0x7F) != ST_AREA_X2) {
          bound = &CAM->boundsX.max;
          val = PIXEL(15360);
        } else {
          bound = &CAM->boundsX.min;
          val = 0;
        }
        *bound = val;
      }
      Player_ResetSatelliteElfPosition(pZero2);
      gIsUsingDoor3D = FALSE;
      SET_FACING_2(pZero2, TRUE);
      pZero2->mode[1] = ZERO_CYBER, pZero2->mode[2] = CYBER_DOOR_STEP_2, pZero2->mode[3] = 0;
      RestoreGraphicState(g);
      ResumeAllPaletteAnimations();
      Spawn_Update(&CAM->pos);
      UpdateColliderEntities(gSolidHeaderPtr);
      UpdateColliderEntities(gEnemyHeaderPtr);
      g->frames = 8;
      g->mode[2]++;
      break;
    }
    case 5: {
      if (--g->frames == 0) {
        g->frames = 64;
        g->mode[2]++;
      }
      break;
    }
    case 6: {
      if (g->frames != 0) {
        g->frames--;
        gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = (g->frames >> 1) + 32;
      } else if (ZERO_B4(pZero2)->prevMode == ZERO_CYBER && pZero2->mode[1] == ZERO_GROUND) {
        gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
        SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_FIELD, 0, 0));
      }
      break;
    }
  }

  if (g->mode[2] == 3 || g->mode[2] == 4) {
    if (g->mode[3] == 0) {
      g->unk_006++;
    } else {
      g->unk_006--;
    }
    Bg_LoadMap(USE_BG1, gBgMapOffsets, BG_OP_ANIM1 + ((g->unk_006 >> 1) & 3), 0, (g->unk_006 & 1) * 32);
    SHADOW_BGVOFS(1) = (g->unk_006 & 1) ? 0 : 256;
  } else {
    Renderer* r = &(g->rendererMain);
    Renderer_Clear(r);
    Hitbox_ClearAll();
    gMatrixCount = 0;
    MemFill32(0, gWhitePaintFlags, 32);
    StageRun_Update(TRUE);
    UpdateEntities(gZeroHeaderPtr);
    UpdateColliderEntities(gElfHeaderPtr);
    UpdateVFXs();
    DrawCollidableEntity(gSolidHeaderPtr, r);
    DrawCollidableEntity(gBossHeaderPtr, r);
    DrawCollidableEntity(gEnemyHeaderPtr, r);
    DrawCollidableEntity(gZeroHeaderPtr, r);
    DrawEntity(gElfHeaderPtr, r);
    DrawWeapon(r);
    DrawEntity(gProjectileHeaderPtr, r);
    DrawEntity(gVFXHeaderPtr, r);
    DrawCollidableEntity(gPickupHeaderPtr, r);
    StageRun_Render(TRUE);
    DrawHUD(g);
    MsgWin_Update();
  }
}

/**
 * @brief ランの終了 (ミッションクリア、プレイヤー死亡、エスケープ、フリーランでボスがいた部屋に到着) 後の処理
 * @note 0x080EF400
 */
// 残差は ST_SUB_ARCADIA のときの StageRun_Load(ST_BASE, 7) が, 原典では分岐の直後に残って外側の失敗がそこへ飛ぶのに, こちらでは末尾の写しにまとめられる (crossjump の残し方) だけ, 命令数と r6/r7 は一致
// MID3 と AREAX2 を入れ子にすると CSE の経路が 1 本ぶん長くなって原典どおり stageID を読み直す, Tier A-C は試済 (if-else と return の形, && の並べ方, 死亡時の mode 変数), 未: 外側の既定の写しの数と置き方
NON_MATCH static void Play_EndRun(GameState* g) {
#ifdef NONMATCHING_C
  StageRun_End();
  if (FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    ExitProcess();
    return;
  }
  if (gStageRun.missionStatus & MISSION_PLAYER_DEAD) {
    if ((gScore.total)->extraLife == 0) {
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_GAME_OVER, 0, 0));
    } else {
      if (gScore.retryCount < 99) gScore.retryCount++;
      (gScore.total)->extraLife--;
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
    }
    return;
  }

  if ((g->save).stageID == ST_BASE && gStageRun.checkpoint == 12) {
    (g->save).stageID = ST_MISSILE_FACTORY;
    StageRun_Init(ST_MISSILE_FACTORY);
  } else if ((g->save).stageID == ST_BASE && gStageRun.checkpoint == 19) {
    (g->save).stageID = ST_SUB_ARCADIA;
    StageRun_Init(ST_SUB_ARCADIA);
  } else if (!IS_MISSION) {
    (g->save).stageID = ST_BASE;
    StageRun_Load(ST_BASE, 9);
  } else if ((g->save).stageID == ST_SPACECRAFT) {
    (g->save).stageID = ST_BASE;
    StageRun_Load(ST_BASE, 3);
  } else if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    if (!FLAG(gRunProgress.progress.flags, FLAG_MISSILE_DONE)) {
      if ((g->save).stageID != ST_BASE) {
        (g->save).stageID = ST_BASE;
        StageRun_Load(ST_BASE, 4);
      } else {
        (g->save).stageID = ST_MISSILE_FACTORY;
        StageRun_Init(ST_MISSILE_FACTORY);
      }
    } else if ((g->save).stageID == ST_MISSILE_FACTORY) {
      (g->save).stageID = ST_BASE;
      StageRun_Load(ST_BASE, 13);
    } else if (FLAG(gRunProgress.progress.flags, FLAG_MID3_DONE)) {
      if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
        if ((g->save).stageID == ST_AREA_X2) {
          (g->save).stageID = ST_BASE;
          StageRun_Load(ST_BASE, 15);
        } else if (FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE)) {
          if (!FLAG(gRunProgress.progress.flags, FLAG_SUBARCADIA_DONE)) {
            if ((g->save).stageID != ST_BASE) {
              (g->save).stageID = ST_BASE;
              StageRun_Load(ST_BASE, 16);
            } else {
              (g->save).stageID = ST_SUB_ARCADIA;
              StageRun_Init(ST_SUB_ARCADIA);
            }
          } else if ((g->save).stageID == ST_SUB_ARCADIA) {
            (g->save).stageID = ST_BASE;
            StageRun_Load(ST_BASE, 7);
          } else if ((g->save).stageID == ST_WEILS_LABO) {
            SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_UNLOCK_MINIGAME, 0, 0));
            return;
          } else {
            (g->save).stageID = ST_BASE;
            StageRun_Load(ST_BASE, 7);
          }
        } else {
          (g->save).stageID = ST_BASE;
          StageRun_Load(ST_BASE, 7);
        }
      } else {
        (g->save).stageID = ST_BASE;
        StageRun_Load(ST_BASE, 7);
      }
    } else {
      (g->save).stageID = ST_BASE;
      StageRun_Load(ST_BASE, 7);
    }
  } else {
    (g->save).stageID = ST_BASE;
    StageRun_Load(ST_BASE, 7);
  }
  SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
#else
  INCFUNC("asm/func/Play_EndRun.inc");
#endif
}

/**
 * @note 0x080EF580
 */
static void Play_GameOver(GameState* g) {
  switch (g->mode[2]) {
    case 0: {
      s16 i;
      g->mode[3] = FALSE;
      for (i = 0; i < GAME_SECTOR_NUM; i++) {
        if (Sram_ValidateSector(i, sizeof(GameSaveData))) g->mode[3] = TRUE;
      }
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= DISPCNT_WIN0_ON | DISPCNT_OBJ_ON | DISPCNT_BG3_ON | DISPCNT_BG2_ON | DISPCNT_BG0_ON;
      SHADOW_BGCNT(2) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(4);
      SET_SHADOW_BGOFS(2, 0, 0);
      SHADOW_BGCNT(3) = BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(6);
      SET_SHADOW_BGOFS(3, 0, 0);
      LoadGraphic(&gGraphic_GameOverString, (void*)BG_CHAR_OFFSET(1));
      LoadPalette(&gPalette_GameOverString, 0);
      Bg_LoadMap(USE_BG2, gBgMapOffsets, BG_GAMEOVER_KATAKANA, 0, 0);
      Bg_LoadMap(USE_BG3, gBgMapOffsets, BG_GAMEOVER_PATTERN, 0, 0);
      TextPrinter_LoadAsciiFont();
      TextPrinter_LoadBigFontPalette();
      g->frames = 0;
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      g->frames++;
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;
      if (g->frames < FILTER_NONE) {
        break;
      }
      PlayBGM(BGM_GUARDER_ROOM);
      g->unk_006 = 0;
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      if (gInput[0].repeat & DPAD_UP) {
        PlaySound(SE_CURSOR);
        g->unk_006 = (g->unk_006 + 2) % 3;
        if ((g->unk_006 == 1) && (g->mode[3] == 0)) g->unk_006--;
      }
      if (gInput[0].repeat & DPAD_DOWN) {
        PlaySound(SE_CURSOR);
        g->unk_006 = (g->unk_006 + 1) % 3;
        if ((g->unk_006 == 1) && (g->mode[3] == 0)) g->unk_006++;
      }
      if (gInput[0].repeat & (A_BUTTON | START_BUTTON)) {
        PlaySound(SE_YES);
        FadeOutBGM(BGM_GUARDER_ROOM);
        g->frames = FILTER_NONE;
        g->mode[2]++;
      }
      break;
    }

    case 3: {
      g->frames--;
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;
      if (g->frames != 0) {
        break;
      }
      gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
      g->frames = 96;
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      g->frames--;
      if (g->frames == -1 || !_isSoundPlaying(BGM_GUARDER_ROOM)) {
        if (g->unk_006 == 0) {
          (gScore.total)->extraLife = 2;
          (gScore.total)->rank = (g->save).savedRank;
          MemCopy32(&(g->save).playerAsset, &(g->save).status, sizeof(PlayerAsset));
          Progress_Load((g->save).stageID, &(g->save).savedProgress);
          Progress_Store(&(g->save).progress);
          MemCopy32((g->save).savedDisk, (g->save).disk, sizeof((g->save).disk));
          MemCopy32((g->save).savedElf, (g->save).elf, sizeof((g->save).elf));
          StageRun_Init((g->save).stageID);
          SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
        } else if (g->unk_006 == 1) {
          SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_CONTINUE, 0, 0));
        } else {
          ExitProcess();
        }
      }
      break;
    }
  }
  // sGameOver
  TextPrinter_Print(STRING((g->unk_006 != 0) ? STR_GAMEOVER_MENU(1) : STR_GAMEOVER_MENU(0)), 0, 8);   // コンティニュー
  TextPrinter_Print(STRING((g->unk_006 != 1) ? STR_GAMEOVER_MENU(3) : STR_GAMEOVER_MENU(2)), 0, 10);  // セーブした場所からやりなおす
  TextPrinter_Print(STRING((g->unk_006 != 2) ? STR_GAMEOVER_MENU(5) : STR_GAMEOVER_MENU(4)), 0, 12);  // ゲームをやめる
  if (gProcessManager.masterFrame & 1) {
    SHADOW_BGHOFS(3)++;
    SHADOW_BGVOFS(3)--;
  }
}

static void Play_Nop10(GameState* _) {}

/**
 * @brief ゲームをクリアしたあと, 条件を満たしたハードモード, アルティメットモード, ミニゲームを 1 つずつ知らせながら解禁し, 次の周回を用意してセーブ画面へ進む
 * @note PLAY_STATE_UNLOCK_MINIGAME, mode[2] が解禁を調べる段で, メッセージを閉じるまで次の段へ進まない
 */
static void Play_UnlockMinigame(GameState* g) {
  switch (g->mode[2]) {
    case 0: {
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
      gPaletteManager.post_process = NULL;
      RemoveAllPaletteAnimations();
      gBlendRegBuffer.bldcnt = 0;
      gWindowRegBuffer.dispcnt = 0;
      gWindowRegBuffer.winin[2] = 0xFF;
      gMOSAIC = 0;
      gPaletteManager.buf[0] = RGB_BLACK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      TextPrinter_LoadAsciiFont();
      TextPrinter_LoadBigFontPalette();
      MsgWin_Reset(gGameState.bg0);
      if (gSystemSaveData.keys[0] != (gSineTable[8] & 0xFF)) {
        PlaySound(SE_NOTIFICATION);
        gSystemSaveData.keys[0] = gSineTable[8];
        SystemData_Save();
        MsgWin_ShowMessage(MSG_HARD_MODE_UNLOCKED);
      }
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (IS_MSG_OPEN()) break;
      if (gSystemSaveData.keys[1] != (gSineTable[9] & 0xFF) && SecretDisk_AllFound()) {
        PlaySound(SE_NOTIFICATION);
        gSystemSaveData.keys[1] = gSineTable[9];
        SystemData_Save();
        MsgWin_ShowMessage(MSG_ULTIMATE_MODE_UNLOCKED);
      }
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      if (IS_MSG_OPEN()) break;
      if (gSystemSaveData.keys[2 + MINIGAME_ZERO] != (gSineTable[10 + MINIGAME_ZERO] & 0xFF)) {
        PlaySound(SE_NOTIFICATION);
        gSystemSaveData.keys[2 + MINIGAME_ZERO] = gSineTable[10 + MINIGAME_ZERO];
        SystemData_Save();
        MsgWin_ShowMessage(MSG_MINIGAME_UNLOCKED(MINIGAME_ZERO));
      }
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (IS_MSG_OPEN()) break;
      if (gSystemSaveData.keys[2 + MINIGAME_CIEL] != (gSineTable[10 + MINIGAME_CIEL] & 0xFF) && (gScore.total)->rank == RANK_S) {
        PlaySound(SE_NOTIFICATION);
        gSystemSaveData.keys[2 + MINIGAME_CIEL] = gSineTable[10 + MINIGAME_CIEL];
        SystemData_Save();
        MsgWin_ShowMessage(MSG_MINIGAME_UNLOCKED(MINIGAME_CIEL));
      }
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      if (IS_MSG_OPEN()) break;
      if (gSystemSaveData.keys[2 + MINIGAME_COPY_X] != (gSineTable[10 + MINIGAME_COPY_X] & 0xFF) && (&(g->save))->gameMode == GAMEMODE_HARD) {
        PlaySound(SE_NOTIFICATION);
        gSystemSaveData.keys[2 + MINIGAME_COPY_X] = gSineTable[10 + MINIGAME_COPY_X];
        SystemData_Save();
        MsgWin_ShowMessage(MSG_MINIGAME_UNLOCKED(MINIGAME_COPY_X));
      }
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (IS_MSG_OPEN()) break;
      if (gSystemSaveData.keys[2 + MINIGAME_FEFNIR] != (gSineTable[10 + MINIGAME_FEFNIR] & 0xFF) && (gScore.total)->scoreSum / (gScore.total)->clearCount == 100) {
        PlaySound(SE_NOTIFICATION);
        gSystemSaveData.keys[2 + MINIGAME_FEFNIR] = gSineTable[10 + MINIGAME_FEFNIR];
        SystemData_Save();
        MsgWin_ShowMessage(MSG_MINIGAME_UNLOCKED(MINIGAME_FEFNIR));
      }
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      if (IS_MSG_OPEN()) break;
      if (gSystemSaveData.keys[2 + MINIGAME_LEVIATHAN] != (gSineTable[10 + MINIGAME_LEVIATHAN] & 0xFF) && (gScore.total)->scoreSum / (gScore.total)->clearCount == 100) {
        PlaySound(SE_NOTIFICATION);
        gSystemSaveData.keys[2 + MINIGAME_LEVIATHAN] = gSineTable[10 + MINIGAME_LEVIATHAN];
        SystemData_Save();
        MsgWin_ShowMessage(MSG_MINIGAME_UNLOCKED(MINIGAME_LEVIATHAN));
      }
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (IS_MSG_OPEN()) break;
      if (gSystemSaveData.keys[2 + MINIGAME_HARPUIA] != (gSineTable[10 + MINIGAME_HARPUIA] & 0xFF) && (gScore.total)->rank == RANK_S && FLAG(gRunProgress.progress.flags, FLAG_SABER_ONLY)) {
        PlaySound(SE_NOTIFICATION);
        gSystemSaveData.keys[2 + MINIGAME_HARPUIA] = gSineTable[10 + MINIGAME_HARPUIA];
        SystemData_Save();
        MsgWin_ShowMessage(MSG_MINIGAME_UNLOCKED(MINIGAME_HARPUIA));
      }
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      if (IS_MSG_OPEN()) break;
      if (gSystemSaveData.keys[2 + MINIGAME_PHANTOM] != (gSineTable[10 + MINIGAME_PHANTOM] & 0xFF) && (gScore.total)->rank == RANK_S && FLAG(gRunProgress.progress.flags, FLAG_BUSTER_ONLY)) {
        PlaySound(SE_NOTIFICATION);
        gSystemSaveData.keys[2 + MINIGAME_PHANTOM] = gSineTable[10 + MINIGAME_PHANTOM];
        SystemData_Save();
        MsgWin_ShowMessage(MSG_MINIGAME_UNLOCKED(MINIGAME_PHANTOM));
      }
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      TotalScore* total;
      u32 playTime;
      if (IS_MSG_OPEN()) break;
      if ((&(g->save))->lap < 99) (&(g->save))->lap++;
      Progress_Init(&(g->save).progress);
      if ((&(g->save))->gameMode == GAMEMODE_HARD) {
        SET_FLAG((g->save).progress.flags, FLAG_HARD);
      } else if ((&(g->save))->gameMode == GAMEMODE_ULTIMATE) {
        SET_FLAG((g->save).progress.flags, FLAG_ULTIMATE);
      }
      if (FLAG(gRunProgress.progress.flags, PUTITE_ENABLED)) SET_FLAG((&(g->save).progress)->flags, PUTITE_ENABLED);
      if (FLAG(gRunProgress.progress.flags, DYLPHINA_ENABLED)) SET_FLAG((&(g->save).progress)->flags, DYLPHINA_ENABLED);
      if (FLAG(gRunProgress.progress.flags, BYSE_ENABLED)) SET_FLAG((&(g->save).progress)->flags, BYSE_ENABLED);
      Progress_Load(ST_SPACECRAFT, &(g->save).progress);
      total = &(g->save).totalScore;
      playTime = total->playTime;
      TotalScore_Clear(total);
      total->playTime = playTime;
      (gScore.total)->extraLife = 2;
      StoreZeroStatus(g->z2, &(g->save).status);
      ResetZeroStatusForNextLap(&(g->save).status);
      LoadZeroStatus(g->z2, &(g->save).status);
      SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_SYSTEM_SAVE_SCREEN, 0, 0));
      break;
    }
  }
  MsgWin_Update();
}

/**
 * @brief 暗転した画面でセーブするかを聞き, スロットを選んでセーブしてからステージへ戻る (バイル研究所のあとならタイトルへ戻る)
 * @note PLAY_STATE_SYSTEM_SAVE_SCREEN, g->frames はカーソル位置で, 暗転して閉じる前に出していた文字列の番号も入れる
 */
static void Play_SystemSaveScreen(GameState* g) {
  s32 i;
  switch (g->mode[2]) {
    case 0: {
      (*(u16*)(&gPaletteManager.buf[0])) = RGB_BLACK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      SET_SHADOW_BGOFS(0, 0, 0);
      TextPrinter_LoadAsciiFont();
      g->unk_006 = 0;
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      g->unk_006++;
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->unk_006;
      TextPrinter_Print(STRING(STR_SAVE_CONFIRM), 9, 7);
      if (g->unk_006 >= FILTER_NONE) {
        g->frames = 0;
        g->mode[2]++;
      }
      break;
    }
    case 2: {
      if (gInput[0].repeat & (DPAD_UP | DPAD_DOWN)) {
        PlaySound(SE_CURSOR);
        g->frames ^= 1;
      }
      TextPrinter_Print(STRING(STR_SAVE_CONFIRM), 9, 7);
      TextPrinter_Print(STRING(STR_CURSOR), 9, g->frames * 2 + 9);
      if (gInput[0].pressed & A_BUTTON) {
        PlaySound(SE_YES);
        if (g->frames == 0) {
          g->mode[2]++;
        } else {
          g->frames = STR_SAVE_CONFIRM;
          g->mode[2] = 9;
        }
      }
      break;
    }
    case 3: {
      for (i = 0; i < GAME_SECTOR_NUM; i++) {
        if (!Sram_ValidateSector(i, sizeof(GameSaveData))) {
          gSaveScreenSlotExists[i] = FALSE;
        } else {
          TotalScore* score;
          gSaveScreenSlotExists[i] = TRUE;
          Sram_StartRead(i, &gSaveScreenReadBuffer, sizeof(GameSaveData));
          do {
            do {
              Sram_Update();
            } while (gSramState.mode == 1);
          } while (gSramState.readResult == 0);
          score = &gSaveScreenReadBuffer.totalScore;
          gSaveScreenSlotPlayTime[i] = score->playTime;
          gSaveScreenSlotRank[i] = score->rank;
          gSaveScreenSlotLap[i] = gSaveScreenReadBuffer.lap;
          gSaveScreenSlotMode[i] = gSaveScreenReadBuffer.gameMode;
        }
      }
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      g->frames = 0;
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      TextPrinter_Print(STRING(STR_SAVE_SELECT_SLOT), 9, 3);
      if (gInput[0].repeat & DPAD_DOWN) {
        PlaySound(SE_CURSOR);
        g->frames = (g->frames + 1) % GAME_SECTOR_NUM;
      }
      if (gInput[0].repeat & DPAD_UP) {
        PlaySound(SE_CURSOR);
        g->frames = (g->frames + GAME_SECTOR_NUM - 1) % GAME_SECTOR_NUM;
      }
      for (i = 0; i < GAME_SECTOR_NUM; i++) {
        if (!gSaveScreenSlotExists[i]) {
          TextPrinter_Print(STRING(STR_NUMBER(i + 1)), 7, i * 2 + 7);
          TextPrinter_Print(STRING(STR_NO_DATA), 9, i * 2 + 7);
        } else {
          Play_PrintSaveDataRow(i, gSaveScreenSlotRank[i], gSaveScreenSlotPlayTime[i], gSaveScreenSlotLap[i], gSaveScreenSlotMode[i], i * 2 + 7);
        }
      }
      TextPrinter_Print(STRING(STR_CURSOR), 5, g->frames * 2 + 7);
      if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        g->frames = 0;
        g->mode[2] = 2;
      } else if (gInput[0].pressed & A_BUTTON) {
        PlaySound(SE_YES);
        if (!gSaveScreenSlotExists[g->frames]) {
          Progress_Store(&(g->save).progress);
          StoreZeroStatus(g->z2, &(g->save).status);
          SET_FLAG(gRunProgress.progress.flags, FLAG_RESUME_SAVED_STAGE);
          SET_FLAG((g->save).progress.flags, FLAG_RESUME_SAVED_STAGE);
          Sram_StartWrite(g->frames, &g->save, sizeof(GameSaveData));
          g->mode[2] = 7;
        } else {
          g->unk_008[1] = 1;
          g->mode[2]++;
        }
      }
      break;
    }
    case 6: {
      Play_PrintSaveDataRow(g->frames, gSaveScreenSlotRank[g->frames], gSaveScreenSlotPlayTime[g->frames], gSaveScreenSlotLap[g->frames], gSaveScreenSlotMode[g->frames], 6);
      if (gInput[0].repeat & (DPAD_UP | DPAD_DOWN)) {
        PlaySound(SE_CURSOR);
        g->unk_008[1] ^= 1;
      }
      TextPrinter_Print(STRING(STR_OVERWRITE_CONFIRM), 9, 9);
      TextPrinter_Print(STRING(STR_CURSOR), 9, g->unk_008[1] * 2 + 11);
      if (gInput[0].pressed & B_BUTTON) {
        PlaySound(SE_NO);
        g->mode[2] = 5;
      } else if (gInput[0].pressed & A_BUTTON) {
        PlaySound(SE_YES);
        if (g->unk_008[1] == 0) {
          Progress_Store(&(g->save).progress);
          StoreZeroStatus(g->z2, &(g->save).status);
          SET_FLAG(gRunProgress.progress.flags, FLAG_RESUME_SAVED_STAGE);
          SET_FLAG((g->save).progress.flags, FLAG_RESUME_SAVED_STAGE);
          Sram_StartWrite(g->frames, &g->save, sizeof(GameSaveData));
          g->mode[2]++;
        } else {
          g->mode[2] = 5;
        }
      }
      break;
    }
    case 7: {
      if (gSramState.mode == 2) break;
      if (gSramState.writeResult == 0) break;
      g->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      TextPrinter_Print(STRING(STR_SAVED), 10, 9);
      if (gInput[0].pressed & (A_BUTTON | B_BUTTON)) {
        PlaySound(SE_YES);
        g->frames = STR_SAVED;
        g->mode[2]++;
      }
      break;
    }
    case 9: {
      g->unk_006--;
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->unk_006;
      if (g->frames == STR_SAVED) {
        TextPrinter_Print(STRING(STR_SAVED), 10, 9);
      } else {
        TextPrinter_Print(STRING(STR_SAVE_CONFIRM), 9, 7);
      }
      if (g->unk_006 == 0) {
        CLEAR_FLAG(gRunProgress.progress.flags, FLAG_RESUME_SAVED_STAGE);
        CLEAR_FLAG((g->save).progress.flags, FLAG_RESUME_SAVED_STAGE);
        if ((g->save).stageID == ST_WEILS_LABO) ExitProcess();
        SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
      }
      break;
    }
  }
}

/**
 * @brief ハードモードかアルティメットモードでゲームを始めた時に通知を鳴らしてゲームを開始させる
 */
static void Play_StartSpecialMode(GameState* g) {
  switch (g->mode[2]) {
    case 0: {
      PlaySound(SE_NOTIFICATION);
      g->frames = 7200;
      g->mode[2]++;
      break;
    }
    case 1: {
      g->frames--;
      if ((g->frames == 0) || (!isSoundPlaying(SE_NOTIFICATION))) {
        SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
      }
      break;
    }
  }
}

/**
 * @brief ゲームをデモプレイ用の状態で初期化
 * @note 0x080F033C
 */
static void Play_StartDemoPlay(GameState* g) {
  PlayerStatus *status, *status2;
  u16 stageID;
  GameSaveData* s = &g->save;

  s->gameMode = GAMEMODE_NORMAL;
  gGameState.z2 = gGameState.z3 = gPlayers;
  Progress_Init(&(g->save).progress);
  TotalScore_Clear(&(g->save).totalScore);
  SecretDisk_ClearAll((g->save).disk);
  CyberElf_ResetFlags((g->save).elf);
  status = &(g->save).status;
  ClearZeroStatus(status);
  SET_FLAG(gRunProgress.progress.flags, DEMO_PLAY);
  SET_FLAG((g->save).progress.flags, DEMO_PLAY);

  (status->keyConfig).keys.jump = A_BUTTON;
  (status->keyConfig).keys.dash = L_BUTTON;
  (status->keyConfig).keys.main = B_BUTTON;
  (status->keyConfig).keys.sub = R_BUTTON;

  (g->save).status.keyConfig.btnMode = BTN_MODE_TYPE_A;
  (g->save).status.keyConfig.attackMode = ATTACK_MODE_TYPE_B;
  (g->save).status.keyConfig.typeCWeapon = 0;

  status2 = &gGameState.save.status;
  status2->unlockedWeapon |= (1 << WEAPON_ROD);
  status2->unlockedWeapon |= (1 << WEAPON_SHIELD);

  if ((g->save).stageID == ST_VOLCANO) {
    status2->weapons[0] = WEAPON_ROD, status2->weapons[1] = WEAPON_SABER;

  } else if ((g->save).stageID == ST_OCEAN) {
    status2->weapons[0] = WEAPON_BUSTER, status2->weapons[1] = WEAPON_SABER;

  } else if ((g->save).stageID == ST_REPAIR_FACTORY) {
    status2->weapons[0] = WEAPON_SABER, status2->weapons[1] = WEAPON_ROD;

  } else {
    status2->weapons[0] = WEAPON_SHIELD, status2->weapons[1] = WEAPON_SABER;
    status2->body = BODY_CHIP_FLAME;
    status2->element = ELEMENT_FLAME;
  }

  StageRun_Init((g->save).stageID);
  SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
}

/**
 * @note 0x080F0464
 */
static void Play_SkipEvent(GameState* g) {
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
  gPaletteManager.post_process = NULL;
  RemoveAllPaletteAnimations();
  gBlendRegBuffer.bldcnt = 0;
  gWindowRegBuffer.dispcnt = 0;
  gWindowRegBuffer.winin[2] = 0xFF;
  gMOSAIC = 0;
  gPaletteManager.buf[0] = RGB_BLACK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
  TextPrinter_LoadAsciiFont();
  SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_ENTER_FIELD, 0, 0));
}
