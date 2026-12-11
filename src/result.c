#include "result.h"

#include "bg.h"
#include "blend.h"
#include "cyberelf_collection.h"
#include "entity_system.h"
#include "game.h"
#include "gfx.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/object.h"
#include "memory.h"
#include "msg_window.h"
#include "palette.h"
#include "palette_animation.h"
#include "player.h"
#include "player/zero.h"
#include "progress.h"
#include "score.h"
#include "sprite.h"
#include "stagerun.h"
#include "strings.h"
#include "text.h"
#include "widget.h"
#include "widget/cursor_square.h"
#include "window.h"

#define STAGE_CHIP_NONE 0
#define STAGE_CHIP_HEAD 1
#define STAGE_CHIP_BODY 2
#define STAGE_CHIP_FOOT 3

extern const u8 gCodenamePrefixTiles[12][2];
extern const u8 gCodenameSuffixTiles[20][2];

static const u8 sStageChipTypes[STAGE_COUNT];
static const u8 sStageChipIDs[STAGE_COUNT];
static const MsgID sUnlockEquipMsgIDs[STAGE_COUNT];
static const u32 sStageRewardExSkills[STAGE_COUNT];
static const MsgID sUnlockExSkillMsgIDs[STAGE_COUNT];

static void ResultScreen_PrintNumber(s32 n, u8 x8, u8 y8);
static void ResultScreen_PrintRank(u8 rank);
static void ResultScreen_PrintCodenameFirst(ResultState* p);
static void ResultScreen_PrintCodenameSecond(ResultState* p);
static bool32 ResultScreen_CountUpScore(s32 score, s16 step, u8 se_interval, u8 x8, u8 y8);

static void ResultScreen_InitWidget(void);
static void ResultScreen_UpdateAndRenderWidget(void);

bool8 SecretDisk_AllFound(void);
void CalcMissionScore(void);

void CreateDiskIcon(Coords32* pos, DiskIDu8 id, u8 r2);

void ResultScreen_Init(ResultState* p) {
  u8 i;
  Coords32 pos;

  ResultScreen_InitWidget();
  gWindowRegBuffer.dispcnt = 0;
  gWindowRegBuffer.winin[2] = 0xFF;
  gBlendRegBuffer.bldcnt = 0;
  LOAD_OBJECT_GRAPHIC(OM014_CHIPICON);
  LOAD_OBJECT_GRAPHIC(OM127_DISABLED_DISK);
  pos.y = PIXEL(114);
  for (i = 0; i < gStageDiskManager.stageDiskCount; i++) {
    pos.x = i * PIXEL(16) + PIXEL(48);
    CreateDiskIcon(&pos, gStageDiskManager.stageDiskIDs[i], 0);
  }
  p->state.u8[0] = p->state.u8[1] = p->state.u8[2] = p->state.u8[3] = 0;
  p->frame = p->subCount = p->unk_08 = p->unk_0a = 0;
  p->unk_0c = 0;
}

static bool32 ResultScreen_PrintScores(ResultState*);
static bool32 ResultScreen_GetRewardChip(ResultState*);
static bool32 ResultScreen_GetRewardExSkill(ResultState*);
static bool32 ResultScreen_AnalyzeDisks(ResultState*);

/**
 * @brief リザルト画面のときに毎フレーム実行される
 * @return まだリザルト画面かどうか (TRUE: まだリザルト画面, FALSE: リザルト画面が終了)
 * @note 0x0802400C
 */
// 残差は MUS_NONE の -1 だけ, 原典は gScore.elfPenalty += CyberElf_CalcPenalty() の加算と書き込みの間で r7 に -1 を作り, 後の BGM の比較と代入で使い回す (スケジューラはないので, 原典はその位置で -1 を作る式を評価している)
// 1 つ目の LoadGraphic の引数を CHAR_BASE(1) にして残りは解消, Tier A (BGM まわりの書き方) は未
NON_MATCH bool32 ResultScreen_Update(ResultState* p) {
#ifdef NONMATCHING_C
  switch (p->state.u8[0]) {
    case 0: {
      p->rank = (gScore.total)->rank;
      if (CyberElf_AreAllUnlocked(gGameState.z2)) {
        (gScore.total)->allElvesCollected = TRUE;
        if (CyberElf_AreAllGrown(gGameState.z2)) (gScore.total)->allElvesBred = TRUE;
      }
      if (SecretDisk_AllFound()) (gScore.total)->allDisksFound = TRUE;
      gScore.elfPenalty += CyberElf_CalcPenalty(gGameState.z2);
      CalcMissionScore();
      SHADOW_BGCNT(1) = BGCNT_CHARBASE(1) | BGCNT_SCREENBASE(2);  // 0x204
      SET_SHADOW_BGOFS(1, 0, 0);
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= (DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_OBJ_ON);
      LoadGraphic(&gGraphic_MiscMenu, CHAR_BASE(1));
      LoadPalette(&gPalette_MiscMenu, 0);
      LoadGraphic(BG_GRAPHIC(BG_CODENAME), CHAR_BASE(1));
      LoadPalette(BG_PALETTE(BG_CODENAME), 0);
      Menu_CopyBgMap(SCREEN_ADDR(1), SELF_REL_PTR(&gBgMapOffsets[BG_RESULT]), 0, 0);
      PauseAllPaletteAnimations();
      StartPaletteAnimation(PANIM_64, 0);
      gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
      if (gStageRun.vm.bgm != BGM_RESULT) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm & 0xFFFF);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_RESULT);
        gStageRun.vm.bgm = BGM_RESULT;
      }
      gStageRun.vm.transition = TRANSITION_Z | TRANSITION_IN;
      p->state.u8[0]++;
      FALLTHROUGH;
    }
    case 1: {
      StepPaletteAnimation(PANIM_64);
      if (gStageRun.vm.transition == TRANSITION_NONE) {
        gPaletteManager.buf[0] = RGB_BLACK;
        p->state.u8[1] = 0;
        p->state.u8[0]++;
      }
      break;
    }
    case 2: {
      StepPaletteAnimation(PANIM_64);
      if (ResultScreen_PrintScores(p) != TRUE) {
        p->state.u8[1] = 0;
        p->state.u8[0]++;
      }
      break;
    }
    case 3: {
      StepPaletteAnimation(PANIM_64);
      if (ResultScreen_GetRewardChip(p) != TRUE) {
        p->state.u8[1] = 0;
        p->state.u8[0]++;
      }
      break;
    }
    case 4: {
      StepPaletteAnimation(PANIM_64);
      if (ResultScreen_GetRewardExSkill(p) != TRUE) {
        p->state.u8[1] = 0;
        p->state.u8[0]++;
      }
      break;
    }
    case 5: {
      StepPaletteAnimation(PANIM_64);
      if (ResultScreen_AnalyzeDisks(p) != TRUE) {
        p->state.u8[1] = 0;
        p->state.u8[0]++;
      }
      break;
    }
    case 6: {
      StepPaletteAnimation(PANIM_64);
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm & 0xFFFF);
        gStageRun.vm.bgm = MUS_NONE;
      }
      gStageRun.vm.transition = TRANSITION_Z | TRANSITION_OUT;
      p->state.u8[0]++;
      break;
    }
    case 7: {
      StepPaletteAnimation(PANIM_64);
      if (gStageRun.vm.transition != TRANSITION_NONE) {
        break;
      }
      gVideoRegBuffer.dispcnt &= ~(DISPCNT_OBJ_ON | DISPCNT_BG1_ON);  // &= 0xEDFF
      RemovePaletteAnimation(PANIM_64);
      ResumeAllPaletteAnimations();
      p->frame = 60;
      p->state.u8[0]++;
      FALLTHROUGH;
    }
    case 8: {
      if (p->frame == 0) {
        (gScore.total)->fusionCount = 0;
        StoreZeroStatus(gGameState.z2, &gGameState.save.status);
        ResultScreen_UpdateAndRenderWidget();
        return FALSE;
      }
      p->frame--;
      break;
    }
  }
  ResultScreen_UpdateAndRenderWidget();
  return TRUE;
#else
  INCFUNC("asm/func/ResultScreen_Update.inc");
#endif
}

// リザルト画面のスコアを項目ごとに数え上げて出し, 最後にランクと称号を出す
static bool32 ResultScreen_PrintScores(ResultState* p) {
  bool32 skip = FALSE;

  // A, B, START で待ちを飛ばして一気に出す
  if (gInput[0].held & (A_BUTTON | B_BUTTON | START_BUTTON)) {
    skip = TRUE;
    p->frame = 20001;
  }

  switch (p->state.u8[1]) {
    case 0: {
      ResultScreen_PrintNumber(gScore.missionPoint * 5, 16, 2);
      if (!skip) PlaySound(SE_RESULT);
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 1: {
      if (++p->frame <= 7) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 2: {
      p->frame++;
      if (ResultScreen_CountUpScore(gScore.eachScore[0], p->frame, 3, 24, 2) == TRUE) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 3: {
      if (++p->frame <= 14) break;
      ResultScreen_PrintNumber(gScore.clearTime / 3600, 14, 3);
      ResultScreen_PrintNumber(gScore.clearTime / 60 % 60, 17, 3);
      ResultScreen_PrintNumber(0, 16, 3);
      if (!skip) PlaySound(SE_RESULT);
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 4: {
      if (++p->frame <= 7) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 5: {
      p->frame++;
      if (ResultScreen_CountUpScore(gScore.eachScore[1], p->frame, 3, 24, 3) == TRUE) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 6: {
      if (++p->frame <= 14) break;
      ResultScreen_PrintNumber(gScore.enemyCount, 17, 4);
      if (!skip) PlaySound(SE_RESULT);
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 7: {
      if (++p->frame <= 7) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 8: {
      p->frame++;
      if (ResultScreen_CountUpScore(gScore.eachScore[2], p->frame, 3, 24, 4) == TRUE) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 9: {
      if (++p->frame <= 14) break;
      ResultScreen_PrintNumber(gScore.totalDamage, 17, 5);
      if (!skip) PlaySound(SE_RESULT);
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 10: {
      if (++p->frame <= 7) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 11: {
      p->frame++;
      if (ResultScreen_CountUpScore(gScore.eachScore[3], p->frame, 3, 24, 5) == TRUE) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 12: {
      if (++p->frame <= 14) break;
      ResultScreen_PrintNumber(gScore.retryCount, 17, 6);
      if (!skip) PlaySound(SE_RESULT);
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 13: {
      if (++p->frame <= 7) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 14: {
      p->frame++;
      if (ResultScreen_CountUpScore(gScore.eachScore[4], p->frame, 3, 24, 6) == TRUE) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 15: {
      if (++p->frame <= 14) break;
      ResultScreen_PrintNumber((gScore.total)->fusionCount, 17, 7);
      if (!skip) PlaySound(SE_RESULT);
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 16: {
      if (++p->frame <= 7) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 17: {
      p->frame++;
      if (ResultScreen_CountUpScore((s8)gScore.eachScore[5], p->frame, 3, 24, 7) == TRUE) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 18: {
      if (++p->frame <= 14) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 19: {
      p->frame++;
      if (ResultScreen_CountUpScore(gScore.resultScore, p->frame, 3, 24, 9) == TRUE) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 20: {
      if (++p->frame <= 14) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 21: {
      p->frame++;
      if (ResultScreen_CountUpScore((gScore.total)->scoreSum / (gScore.total)->clearCount, p->frame, 3, 24, 10) == TRUE) break;
      p->frame = 0;
      p->state.u8[1]++;
    }
    case 22: {
      if (++p->frame <= 29) break;
      ResultScreen_PrintRank((gScore.total)->rank);
      PlaySound(SE_CUTSCENE);
      p->subCount = 0;
      p->state.u8[1]++;
    }
    case 23: {
      if (++p->subCount <= 59) break;
      if (gStageRun.id != ST_WEILS_LABO) {
        p->codenamePrefix = (gScore.total)->codenamePrefix;
        p->codenameSuffix = (gScore.total)->codenameSuffix;
      } else {
        p->codenamePrefix = (gScore.total)->clearCodenamePrefix;
        p->codenameSuffix = (gScore.total)->clearCodenameSuffix;
      }
      ResultScreen_PrintCodenameFirst(p);
      ResultScreen_PrintCodenameSecond(p);
      PlaySound(SE_UNK_c7);
      return FALSE;
    }
  }
  return TRUE;
}

#define PLAYER_STATE(z) (&ZERO_B4D(z))

/**
 * @brief ステージ報酬のチップを獲得する
 * @return TRUE: get new chip, FALSE: already have chip or no chip
 * @note 0x08024780
 */
static bool32 ResultScreen_GetRewardChip(ResultState* p) {
  GameState* g = &gGameState;
  Player* player = g->z2;

  if (p->state.u8[1] == 0) {
    if (sStageChipTypes[gStageRun.id] != STAGE_CHIP_NONE) {
      switch (sStageChipTypes[gStageRun.id]) {
        case STAGE_CHIP_HEAD: {
          u8 unlocked = (PLAYER_STATE(player)->status).unlockedHead;
          u32 chip_id = sStageChipIDs[gStageRun.id];
          if ((unlocked & (1 << chip_id)) >> chip_id) {
            return FALSE;
          }
          (PLAYER_STATE(player)->status).unlockedHead |= (1 << chip_id);
          break;
        }
        case STAGE_CHIP_BODY: {
          u8 unlocked = (PLAYER_STATE(player)->status).unlockedBody;
          u32 chip_id = sStageChipIDs[gStageRun.id];
          if ((unlocked & (1 << chip_id)) >> chip_id) {
            return FALSE;
          }
          (PLAYER_STATE(player)->status).unlockedBody |= (1 << chip_id);
          break;
        }
        case STAGE_CHIP_FOOT: {
          u8 unlocked = (PLAYER_STATE(player)->status).unlockedFoot;
          u32 chip_id = sStageChipIDs[gStageRun.id];
          if ((unlocked & (1 << chip_id)) >> chip_id) {
            return FALSE;
          }
          (PLAYER_STATE(player)->status).unlockedFoot |= (1 << chip_id);
          break;
        }
      }
      MsgWin_ShowResult(sUnlockEquipMsgIDs[gStageRun.id], 0);
      p->state.u8[1]++;
    }
  }

  if (IS_MSG_OPEN()) {
    return TRUE;
  }
  return FALSE;
}

static bool32 ResultScreen_GetRewardExSkill(ResultState* p) {
  GameState* g = &gGameState;
  Player* player = g->z2;

  if ((PLAYER_STATE(player)->status).playerGameMode == GAMEMODE_HARD) return FALSE;

  if (p->state.u8[1] == 0) {
    u32 id = sStageRewardExSkills[gStageRun.id];
    if ((id != EXSKILL_ID_NONE) && (p->rank >= RANK_A)) {
      if (((PLAYER_STATE(player)->status).unlockedExSkill & (1 << id)) >> id) {
        return FALSE;
      }
      (PLAYER_STATE(player)->status).unlockedExSkill |= (1 << id);
      MsgWin_ShowResult(sUnlockExSkillMsgIDs[gStageRun.id], 0);
      p->unk_0c = 1;
    }
    p->state.u8[1]++;
  }

  if (IS_MSG_OPEN()) {
    return TRUE;
  }
  return FALSE;
}

#undef PLAYER_STATE

// 0x080248F0
// そのステージで拾ったシークレットディスクを一覧から選んでその場で解析させる
static bool32 ResultScreen_AnalyzeDisks(ResultState* p) {
  u16 result;

  if (p->state.u8[1] == 0) {
    p->cursor = (SquareCursorWidget*)CreateSquareCursor((GameState*)p, FALSE, 0);
    p->cursor->px = 24;
    p->cursor->py = 114;
    p->subCount = 0;
    p->state.u8[1]++;
  }

  if (IS_MSG_OPEN()) {
    return TRUE;
  }

  result = 0;
  p->frame = p->subCount;
  if (gStageDiskManager.stageDiskCount != 0) {
    if (gInput[0].repeat & DPAD_LEFT) {
      if (p->subCount != 0) {
        p->subCount--;
      } else {
        p->subCount = gStageDiskManager.stageDiskCount;
      }
    }
    if (gInput[0].repeat & DPAD_RIGHT) {
      p->subCount++;
      if (p->subCount > gStageDiskManager.stageDiskCount) p->subCount = 0;
    }
  }
  if (p->frame != p->subCount) PlaySound(SE_CURSOR);

  if (p->subCount != 0) {
    if (gInput[0].pressed & A_BUTTON) {
      u8 id = gStageDiskManager.stageDiskIDs[p->subCount - 1];
      if (!(IS_DISK_ANALYZED(gStageDiskManager.disk, id))) {
        result = SecretDisk_Open(&gGameState, id, TRUE);
        if (result == 0) result = 0x101;
      } else {
        PlaySound(SE_NOT_ALLOWED);
      }
    } else if (gInput[0].pressed & (B_BUTTON | START_BUTTON)) {
      p->subCount = 0;
    }
    p->cursor->px = p->subCount * 16 + 32;
  } else {
    p->cursor->px = 24;
    if (gInput[0].pressed & (A_BUTTON | B_BUTTON | START_BUTTON)) {
      return FALSE;
    }
  }

  if (result != 0) {
    if (result == 0x101) {
      MsgWin_ShowResult(result, TRUE);
    } else {
      MsgWin_ShowResult(result, FALSE);
    }
  } else {
    TextPrinter_Print(STRING(STR_DISK_ANALYSIS_GUIDE), 1, 18);
  }
  return TRUE;
}

/*
  リザルト画面用の数値描画関数
  数値nを(8*x px, 8*y px)に描画
*/
// 残差はレジスタ割り当て, 原典は x8 / y8 を入口でスタックに退避し digits / pow のレジスタが逆, 長さの計算は if/else, 転送サイズと x8 - len, y8 * 32 はループ前に計算 (ループ変数が len のレジスタを使い回すため)
// Tier A (三項演算子 / if-else, for / while, i-- の位置, x / y / size を先に計算) は試済, Tier C は未
NON_MATCH static void ResultScreen_PrintNumber(s32 n, u8 x8, u8 y8) {
#ifdef NONMATCHING_C
  u32 a, pow, i;
  u16 digits, len;
  BgMapEntry* m;

  a = n;
  if (n < 0) a = -n;
  digits = 1;
  for (pow = 10; a >= pow; pow *= 10) digits++;
  if (n < 0) {
    len = digits + 1;
  } else {
    len = digits;
  }

  m = Malloc(len * 2);
  if (m != NULL) {
    s32 size = len * 2;
    s32 x = x8 - len;
    s32 y = y8 * 32;
    i = len;
    while (i > (n < 0)) {
      m[i - 1] = (BGMAP_PAL(5) | 0x167) + a % 10;
      i--;
      a /= 10;
    }
    if (n < 0) m[0] = BGMAP_PAL(5) | 0x174;
    RequestBgMapTransfer(m, (void*)SCREEN_BASE(1) + (x + y + 1) * 2, size);
  }
#else
  INCFUNC("asm/func/ResultScreen_PrintNumber.inc");
#endif
}

// 0x08024B54
static void ResultScreen_PrintRank(u8 rank) {
  BgMapEntry* m = Malloc(2);
  if (m != NULL) {
    *m = (BGMAP_PAL(5) | 0x166) - rank;
    RequestBgMapTransfer(m, (void*)SCREEN_BASE(1) + 738, 2);
  }
}

// 0x08024B98
static void ResultScreen_PrintCodenameFirst(ResultState* p) {
  s16 i;
  BgMapEntry* m = Malloc(16);
  if (m != NULL) {
    if (p->codenamePrefix == 0) {  // no prefix
      for (i = 0; i < 8; i++) {
        m[i] = (BGMAP_PAL(15) | 0x300) + gCodenameSuffixTiles[p->codenameSuffix][0] + i;
      }
    } else {
      for (i = 0; i < 8; i++) {
        m[i] = (BGMAP_PAL(15) | 0x300) + gCodenamePrefixTiles[p->codenamePrefix][0] + i;
      }
      // 残りのコードネームは ResultScreen_PrintCodenameSecond で描画する
    }
    RequestBgMapTransfer(m, (void*)SCREEN_BASE(1) + 802, 16);
  }
}

// 0x08024C48
// 称号が AAのBB みたいに 2つに分かれている場合に、BBの方を描画する (別れていないならこの関数では何もしない)
static void ResultScreen_PrintCodenameSecond(ResultState* p) {
  s16 i;
  u8 len, x;
  BgMapEntry* m;
  if (p->codenamePrefix != 0) {
    len = gCodenameSuffixTiles[p->codenameSuffix][1];
    m = Malloc(len * 2);
    if (m != NULL) {
      for (i = 0; i < len; i++) {
        m[i] = (BGMAP_PAL(15) | 0x300) + gCodenameSuffixTiles[p->codenameSuffix][0] + i;
      }
      x = gCodenamePrefixTiles[p->codenamePrefix][1];
      if (x + len > 9) x -= x + len - 9;
      if (len == 8) x++;
      RequestBgMapTransfer(m, (void*)SCREEN_BASE(1) + (x + 433) * 2, len * 2);
    }
  }
}

// リザルトスコアをカウントアップさせる演出
// 残差はレジスタ割り当て (原典は score を r7, se_interval を r5 に置く), そのせいで se_interval == 0 と得点が大きすぎるときの 2 つの Menu_PrintNumber(score) の呼び出しが引数の取り方の違いで末尾だけ合流し, 原典は se_interval == 0 の処理を先に置いている
// Tier A (early return / 入れ子, turbo の if-else / 三項演算子, 最後の比較の向き, 掛け算の左右) は試済, Tier C は未
NON_MATCH static bool32 ResultScreen_CountUpScore(s32 score, s16 step, u8 se_interval, u8 x8, u8 y8) {
#ifdef NONMATCHING_C
  s32 n, turbo;

  // スコアが大きいときはカウントアップを速くする
  if (score >> 4) {
    turbo = score >> 4;
  } else {
    turbo = 1;
  }

  if (se_interval == 0) {
    ResultScreen_PrintNumber(score, x8, y8);
    return FALSE;
  }

  n = step / se_interval;
  if (n * se_interval == step) {
    PlaySound(SE_RESULT);
  }
  n *= turbo;
  if (abs(n) <= abs(score)) {
    ResultScreen_PrintNumber(n, x8, y8);
    return TRUE;
  }
  ResultScreen_PrintNumber(score, x8, y8);
  return FALSE;
#else
  INCFUNC("asm/func/ResultScreen_CountUpScore.inc");
#endif
}

/**
 * @brief Widgetのアロケータ + それを描画する Renderer の初期化
 * @note 0x08024DB4
 */
static void ResultScreen_InitWidget(void) {
  Coords32* pos = &gGameState.unk_0dc4;
  pos->x = PIXEL(DISPLAY_WIDTH / 2), pos->y = PIXEL(DISPLAY_HEIGHT / 2);
  ViewCenter_Init(&gGameState.viewCenterUI, pos, 0, 0);
  Renderer_Init(&gGameState.rendererUI);
  Renderer_SetViewCenter(&gGameState.rendererUI, &gGameState.viewCenterUI);
  InitWidgetHeader(&gGameState.entityHeaders[ENTITY_WIDGET], gWidgets, ARRAY_COUNT(gWidgets));
}

/**
 * @brief Widgetを更新して描画する
 * @note 0x08024E0C
 */
static void ResultScreen_UpdateAndRenderWidget(void) {
  Coords32* pos = &gGameState.unk_0dc4;
  pos->x = PIXEL(SHADOW_BGHOFS(1) & 0x1FF) + PIXEL(DISPLAY_WIDTH / 2);
  Renderer_Clear(&gGameState.rendererUI);
  UpdateEntities(gWidgetHeaderPtr);
  DrawEntity(gWidgetHeaderPtr, &gGameState.rendererUI);
  Renderer_Flush(&gGameState.rendererUI);
}

static const u8 sStageChipTypes[STAGE_COUNT] = {
    STAGE_CHIP_NONE,
    STAGE_CHIP_NONE,
    STAGE_CHIP_BODY,
    STAGE_CHIP_BODY,
    STAGE_CHIP_BODY,
    STAGE_CHIP_BODY,
    STAGE_CHIP_NONE,
    STAGE_CHIP_NONE,
    STAGE_CHIP_NONE,
    STAGE_CHIP_NONE,
    STAGE_CHIP_FOOT,
    STAGE_CHIP_FOOT,
    STAGE_CHIP_FOOT,
    STAGE_CHIP_FOOT,
    STAGE_CHIP_BODY,
    STAGE_CHIP_NONE,
    STAGE_CHIP_NONE,
    STAGE_CHIP_NONE,
};  // 0x0835DBA8, ステージクリアしたときの報酬としてもらえるチップ

static const u8 sStageChipIDs[STAGE_COUNT] = {0, 0, 4, 5, 3, 1, 0, 0, 0, 0, 4, 2, 5, 3, 2, 0, 0, 0};  // 0x0835DBBA, sStageChipTypes[i] が BODY, sStageChipIDs[i] が4 ならBODYの4 つまり フレイムチップ

static const MsgID sUnlockEquipMsgIDs[STAGE_COUNT] = {
    0x0000,
    0x0000,
    0x0118,
    0x0117,
    0x0119,
    0x0116,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x011E,
    0x011C,
    0x011D,
    0x011B,
    0x011A,
    0x0000,
    0x0000,
    0x0000,
};  // 0x0835DBCC

static const u32 sStageRewardExSkills[STAGE_COUNT] = {
    EXSKILL_ID_NONE,
    EXSKILL_ID_NONE,
    EXSKILL_ID_BURST,
    EXSKILL_ID_THROW,
    EXSKILL_ID_SMASH,
    EXSKILL_ID_THOUSAND,
    EXSKILL_ID_NONE,
    EXSKILL_ID_SWEEP,
    EXSKILL_ID_SPLIT,
    EXSKILL_ID_BLIZZ,
    EXSKILL_ID_LASER,
    EXSKILL_ID_SOUL,
    EXSKILL_ID_ORBIT,
    EXSKILL_ID_VSHOT,
    EXSKILL_ID_GALE,
    EXSKILL_ID_NONE,
    EXSKILL_ID_NONE,
    EXSKILL_ID_NONE,
};  // 0x0835DBF0, ステージクリア報酬としてもらえるExSkill

static const MsgID sUnlockExSkillMsgIDs[STAGE_COUNT] = {
    0x0000,
    0x0000,
    0x010C,
    0x010B,
    0x010D,
    0x010A,
    0x0000,
    0x0113,
    0x010F,
    0x010E,
    0x0111,
    0x0114,
    0x0110,
    0x0115,
    0x0112,
    0x0000,
    0x0000,
    0x0000,
};  // 0x0835DC38
