#include "global.h"
#include "stage/anatre_forest.h"
#include "stagerun.h"
#include "world.h"

// gStageRun.checkpoint
enum AnatreForestCheckpoint {
  AFCP_LOADING,        // ステージ読み込み中
  AFCP_MISSION_START,  // ミッション開始の演出中
  AFCP_START,          // スタート地点
  AFCP_MIDPOINT,       // 中間地点
  AFCP_GUARDER_ROOM,   // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  AFCP_BOSS,           // ボス戦の始まりの演出中
};

// gStageRun.stageEventPhase
enum AnatreForestEventPhase {
  AFPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  AFPHASE_MISSION_START,       // ミッション開始の演出が終わったら, チェックポイントを AFCP_START にする
  AFPHASE_TO_MIDPOINT,         // 中間地点まで
  AFPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  AFPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  AFPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  AFPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを AFCP_GUARDER_ROOM にする
  AFPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  AFPHASE_CLEAR,               // ボスを倒した
};

// ミッションで来たアナトレーの森の進行, チェックポイントに応じたスクリプトを流し, ボス部屋の前で BGM を切り替え, ボスを倒したらクリアのスクリプトを流す
s16 AnatreForest_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == AFPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    if (gStageRun.checkpoint == AFCP_LOADING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][0]);
      StageRun_SetCheckpoint(AFCP_MISSION_START);
      p->stageEventPhase = AFPHASE_MISSION_START;
    } else if (gStageRun.checkpoint == AFCP_MISSION_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][1]);
      StageRun_SetCheckpoint(AFCP_START);
      p->stageEventPhase = AFPHASE_TO_MIDPOINT;
    } else if (gStageRun.checkpoint == AFCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][2]);
      p->stageEventPhase = AFPHASE_TO_MIDPOINT;
    } else if (gStageRun.checkpoint == AFCP_MIDPOINT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][3]);
      p->stageEventPhase = AFPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == AFCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][4]);
      p->stageEventPhase = AFPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == AFCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][7]);
      p->stageEventPhase = AFPHASE_BOSS_START;
    }
  } else if (p->stageEventPhase == AFPHASE_MISSION_START) {
    StageRun_SetCheckpoint(AFCP_START);
    p->stageEventPhase = AFPHASE_TO_MIDPOINT;
  } else if (p->stageEventPhase == AFPHASE_TO_MIDPOINT && (z->pos.x >= PIXEL(2640))) {
    StageRun_SetCheckpoint(AFCP_MIDPOINT);
    p->stageEventPhase = AFPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == AFPHASE_TO_GUARDER_ROOM) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(7184)) {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(7216)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = AFPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == AFPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(7440))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][5]);
    StageRun_SetCheckpoint(AFCP_BOSS);
    p->stageEventPhase = AFPHASE_BOSS_START;
  } else if (p->stageEventPhase == AFPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(7440))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][6]);
    StageRun_SetCheckpoint(AFCP_BOSS);
    p->stageEventPhase = AFPHASE_BOSS_START;
  } else if (p->stageEventPhase == AFPHASE_BOSS_START) {
    StageRun_SetCheckpoint(AFCP_GUARDER_ROOM);
    p->stageEventPhase = AFPHASE_BOSS;
  } else if (p->stageEventPhase == AFPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][8]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    p->stageEventPhase = AFPHASE_CLEAR;
  }
  return 0;
}

// ミッション外で来たアナトレーの森の進行, チェックポイントに応じたスクリプトを流し, 森の奥で敵を消してから最後のスクリプトでランを終える
s16 AnatreForest_FreeUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == AFPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    if (gStageRun.checkpoint == AFCP_LOADING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][9]);
      StageRun_SetCheckpoint(AFCP_MISSION_START);
      p->stageEventPhase = AFPHASE_MISSION_START;
    } else if (gStageRun.checkpoint == AFCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][2]);
      p->stageEventPhase = AFPHASE_TO_MIDPOINT;
    } else if (gStageRun.checkpoint == AFCP_MIDPOINT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][3]);
      p->stageEventPhase = AFPHASE_TO_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == AFPHASE_MISSION_START) {
    StageRun_SetCheckpoint(AFCP_START);
    p->stageEventPhase = AFPHASE_TO_MIDPOINT;
  } else if (p->stageEventPhase == AFPHASE_TO_MIDPOINT && (z->pos.x >= PIXEL(2640))) {
    StageRun_SetCheckpoint(AFCP_MIDPOINT);
    p->stageEventPhase = AFPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == AFPHASE_TO_GUARDER_ROOM) {
    if (z->pos.x >= PIXEL(7184)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      p->stageEventPhase = AFPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == AFPHASE_GUARDER_ROOM) {
    if (z->pos.x >= PIXEL(7440)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ANATRE_FOREST][10]);
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = AFPHASE_BOSS_START;  // ミッション外ではボス戦がなく, ここでランを終える
    }
  }
}
