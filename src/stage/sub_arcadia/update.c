#include "game/play.h"
#include "global.h"
#include "progress.h"
#include "score.h"
#include "stage/sub_arcadia.h"
#include "stagerun.h"
#include "world.h"

static Coords32 sPhantomDropCoord = {PIXEL(352), PIXEL(1056)};  // 0x080FECDC

// gStageRun.checkpoint
enum SubArcadiaCheckpoint {
  SACP_LOADING,        // ステージ読み込み中
  SACP_BRIEFING,       // ブリーフィング中
  SACP_START,          // スタート地点
  SACP_PHANTOM_ROOM,   // サイバー空間のファントムの部屋, ファントム戦が始まってからのリトライもここ
  SACP_PHANTOM,        // ファントムが現れる演出中
  SACP_AFTER_PHANTOM,  // ファントムを倒した後
  SACP_MIDPOINT,       // 中間地点
  SACP_GUARDER_ROOM,   // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  SACP_BOSS,           // ボス戦の始まりの演出中
};

// gStageRun.stageEventPhase
enum SubArcadiaEventPhase {
  SAPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  SAPHASE_BRIEFING,            // ブリーフィングが終わったら, チェックポイントを SACP_START にする
  SAPHASE_FROM_START,          // スタート地点から, ファントムの部屋か中間地点まで
  SAPHASE_PHANTOM,             // サイバー空間でのファントム戦, stageEventSubPhase で進む
  SAPHASE_TO_MIDPOINT,         // 中間地点まで
  SAPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  SAPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  SAPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  SAPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを SACP_GUARDER_ROOM にする
  SAPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  SAPHASE_CLEAR,               // ボスを倒した
};

// SAPHASE_PHANTOM での gStageRun.stageEventSubPhase
enum SubArcadiaPhantomSubPhase {
  SAPHANTOM_INTRO,        // ファントムが現れる演出を流す
  SAPHANTOM_INTRO_RETRY,  // リトライのときの短い演出を流す
  SAPHANTOM_START,        // 演出が終わったら, チェックポイントを SACP_PHANTOM_ROOM にする
  SAPHANTOM_BATTLE,       // ファントム戦, ファントムを倒すのを待つ
  SAPHANTOM_CLEARED,      // ファントムを倒した直後, アイテムを落として当たり判定を戻す
  SAPHANTOM_LEAVE,        // 先へ進んだら, チェックポイントを SACP_AFTER_PHANTOM にする
  SAPHANTOM_END,          // ファントム戦を終えた
};

// アンダー・アルカディアの進行, サイバー空間でのファントム戦と中間地点を経て, ボスを倒したらクリアのスクリプトを流す, ミッション外ではボス戦の手前でランを終える
s16 SubArcadia_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == SAPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (gStageRun.checkpoint == SACP_LOADING) {
      if (IS_MISSION) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][0]);
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][15]);
      }
      StageRun_SetCheckpoint(SACP_BRIEFING);
      p->stageEventSubPhase = 0;
      p->stageEventPhase = SAPHASE_BRIEFING;
    } else if (gStageRun.checkpoint == SACP_BRIEFING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][1]);
      StageRun_SetCheckpoint(SACP_START);
      p->stageEventSubPhase = 0;
      p->stageEventPhase = SAPHASE_FROM_START;
    } else if (gStageRun.checkpoint == SACP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][2]);
      p->stageEventSubPhase = 0;
      p->stageEventPhase = SAPHASE_FROM_START;
    } else if (gStageRun.checkpoint == SACP_PHANTOM_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][3]);
      SET_FLAG(gRunProgress.progress.flags, IN_CYBERSPACE);
      EnableCyberSpaceColorFilter();
      p->stageEventSubPhase = SAPHANTOM_INTRO_RETRY;
      p->stageEventPhase = SAPHASE_FROM_START;
    } else if (gStageRun.checkpoint == SACP_PHANTOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][6]);
      SET_FLAG(gRunProgress.progress.flags, IN_CYBERSPACE);
      EnableCyberSpaceColorFilter();
      p->stageEventSubPhase = SAPHANTOM_START;
      p->stageEventPhase = SAPHASE_PHANTOM;
    } else if (gStageRun.checkpoint == SACP_AFTER_PHANTOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][8]);
      p->stageEventPhase = SAPHASE_TO_MIDPOINT;
    } else if (gStageRun.checkpoint == SACP_MIDPOINT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][9]);
      p->stageEventPhase = SAPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == SACP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][10]);
      p->stageEventPhase = SAPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == SACP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][13]);
      p->stageEventPhase = SAPHASE_BOSS_START;
    }
  } else if (p->stageEventPhase == SAPHASE_BRIEFING) {
    StageRun_SetCheckpoint(SACP_START);
    p->stageEventPhase = SAPHASE_FROM_START;
  } else if (p->stageEventPhase == SAPHASE_FROM_START) {
    if (z->pos.x >= PIXEL(1680)) {
      StageRun_SetCheckpoint(SACP_PHANTOM);
      p->stageEventPhase = SAPHASE_PHANTOM;
    } else if (z->pos.x >= PIXEL(1440)) {
      p->stageEventPhase = SAPHASE_TO_MIDPOINT;
    }
  } else if (p->stageEventPhase == SAPHASE_PHANTOM) {
    if (p->stageEventSubPhase == SAPHANTOM_INTRO) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][4]);
      p->stageEventSubPhase = SAPHANTOM_START;
    } else if (p->stageEventSubPhase == SAPHANTOM_INTRO_RETRY) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][5]);
      p->stageEventSubPhase = SAPHANTOM_START;
    } else if (p->stageEventSubPhase == SAPHANTOM_START) {
      StageRun_SetCheckpoint(SACP_PHANTOM_ROOM);
      p->stageEventSubPhase = SAPHANTOM_BATTLE;
    } else if (p->stageEventSubPhase == SAPHANTOM_BATTLE) {
      if (gStageRun.missionStatus & MISSION_SUCCESS) {
        gHitboxManager.disabled |= HITBOXMAN_DISABLED;
        gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][7]);
        gStageRun.missionStatus &= ~MISSION_SUCCESS;
        gStageRun.vm.active &= ~VM_FLAG1;
        gStageRun.missionStatus |= MISSION_STAY;
        SET_FLAG(gRunProgress.progress.flags, FLAG_PHANTOM_DEFEATED);
        SET_FLAG(gRunProgress.progress.flags, FLAG_2);
        // ファントムを倒すと, サイバー空間に入った減点を取り戻せる
        if (gScore.missionPoint + 5 > 0) {
          gScore.missionPoint += 5;
        } else {
          gScore.missionPoint = 0;
        }
        p->stageEventSubPhase = SAPHANTOM_CLEARED;
      }
    } else if (p->stageEventSubPhase == SAPHANTOM_CLEARED) {
      Coords32 c = sPhantomDropCoord;
      TryDropItem(15, &c);
      gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
      gHitboxManager.sweep = 0;
      p->stageEventSubPhase = SAPHANTOM_LEAVE;
    } else if (p->stageEventSubPhase == SAPHANTOM_LEAVE) {
      if (IS_DISK_UNLOCKED(gStageDiskManager.disk, DISK_ID(DISK_ULTIMA_FOOT))) {
        CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
      }
      if (z->pos.x >= PIXEL(480)) {
        StageRun_SetCheckpoint(SACP_AFTER_PHANTOM);
        p->stageEventSubPhase = SAPHANTOM_END;
        p->stageEventPhase = SAPHASE_TO_MIDPOINT;
      }
    }
  } else if (p->stageEventPhase == SAPHASE_TO_MIDPOINT) {
    if (z->pos.x >= PIXEL(1440)) {
      StageRun_SetCheckpoint(SACP_MIDPOINT);
      p->stageEventPhase = SAPHASE_TO_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == SAPHASE_TO_GUARDER_ROOM) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(3344)) {
      if (IS_MISSION) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
      } else {
        gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
        p->stageEventPhase = SAPHASE_GUARDER_ROOM;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(3376)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = SAPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == SAPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(3600))) {
    gHitboxManager.sweep = 0;
    if (IS_MISSION) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][11]);
    } else {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][16]);
      gStageRun.missionStatus &= ~MISSION_STAY;
    }
    StageRun_SetCheckpoint(SACP_BOSS);
    p->stageEventPhase = SAPHASE_BOSS_START;
  } else if (p->stageEventPhase == SAPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(3600))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][12]);
    StageRun_SetCheckpoint(SACP_BOSS);
    p->stageEventPhase = SAPHASE_BOSS_START;
  } else if (p->stageEventPhase == SAPHASE_BOSS_START) {
    StageRun_SetCheckpoint(SACP_GUARDER_ROOM);
    p->stageEventPhase = SAPHASE_BOSS;
  } else if (p->stageEventPhase == SAPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUB_ARCADIA][14]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    p->stageEventPhase = SAPHASE_CLEAR;
  }
}

s16 SubArcadia_FreeUpdate(StageRun* p) { return SubArcadia_MissionUpdate(p); }
