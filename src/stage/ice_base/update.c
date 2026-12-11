#include "global.h"
#include "progress.h"
#include "spawn.h"
#include "stage/ice_base.h"
#include "stagerun.h"
#include "world.h"

// gStageRun.checkpoint
enum IceBaseCheckpoint {
  IBCP_LOADING,        // ステージ読み込み中
  IBCP_MISSION_START,  // ミッション開始の演出中
  IBCP_START,          // スタート地点
  IBCP_MIDPOINT,       // 中間地点
  IBCP_GUARDER_ROOM,   // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  IBCP_BOSS,           // ボス戦の始まりの演出中
};

// gStageRun.stageEventPhase
enum IceBaseEventPhase {
  IBPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  IBPHASE_MISSION_START,       // ミッション開始の演出が終わったら, チェックポイントを IBCP_START にする
  IBPHASE_TO_MIDPOINT,         // 中間地点まで
  IBPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  IBPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  IBPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  IBPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを IBCP_GUARDER_ROOM にする
  IBPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  IBPHASE_CLEAR,               // ボスを倒した
};

// ミッションで来た氷の前線基地の進行, チェックポイントに応じたスクリプトを流し, ボス部屋の扉で BGM を切り替え, ボスを倒したらクリアのスクリプトを流す
s16 IceBase_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == IBPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    if (gStageRun.checkpoint == IBCP_LOADING) {
      if (IS_MISSION) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][0]);
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][9]);
      }
      StageRun_SetCheckpoint(IBCP_MISSION_START);
      p->stageEventPhase = IBPHASE_MISSION_START;
    } else if (gStageRun.checkpoint == IBCP_MISSION_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][1]);
      StageRun_SetCheckpoint(IBCP_START);
      p->stageEventPhase = IBPHASE_TO_MIDPOINT;
    } else if (gStageRun.checkpoint == IBCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][2]);
      p->stageEventPhase = IBPHASE_TO_MIDPOINT;
    } else if (gStageRun.checkpoint == IBCP_MIDPOINT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][3]);
      p->stageEventPhase = IBPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == IBCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][4]);
      p->stageEventPhase = IBPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == IBCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][7]);
      p->stageEventPhase = IBPHASE_BOSS_START;
    }
  } else if (p->stageEventPhase == IBPHASE_MISSION_START) {
    StageRun_SetCheckpoint(IBCP_START);
    p->stageEventPhase = IBPHASE_TO_MIDPOINT;
  } else if (p->stageEventPhase == IBPHASE_TO_MIDPOINT && (z->pos.x >= PIXEL(6000))) {
    StageRun_SetCheckpoint(IBCP_MIDPOINT);
    p->stageEventPhase = IBPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == IBPHASE_TO_GUARDER_ROOM && (z->pos.y < PIXEL(480))) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(8144)) {
      if (IS_MISSION) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
      } else {
        Spawn_ClipRange(gSpawnManager.boundsY.min, PIXEL(480));
        gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
        p->stageEventPhase = IBPHASE_GUARDER_ROOM;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(8176)) {
      Spawn_ClipRange(gSpawnManager.boundsY.min, PIXEL(480));
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = IBPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == IBPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(8400))) {
    gHitboxManager.sweep = 0;
    if (IS_MISSION) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][5]);
    } else {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][10]);
      gStageRun.missionStatus &= ~MISSION_STAY;
    }
    StageRun_SetCheckpoint(IBCP_BOSS);
    p->stageEventPhase = IBPHASE_BOSS_START;
  } else if (p->stageEventPhase == IBPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(8400))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][6]);
    StageRun_SetCheckpoint(IBCP_BOSS);
    p->stageEventPhase = IBPHASE_BOSS_START;
  } else if (p->stageEventPhase == IBPHASE_BOSS_START) {
    StageRun_SetCheckpoint(IBCP_GUARDER_ROOM);
    p->stageEventPhase = IBPHASE_BOSS;
  } else if (p->stageEventPhase == IBPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_ICE_BASE][8]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    p->stageEventPhase = IBPHASE_CLEAR;
  }
  return 0;
}

s16 IceBase_FreeUpdate(StageRun* p) { return IceBase_MissionUpdate(p); }
