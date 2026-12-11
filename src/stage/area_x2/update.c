#include "global.h"
#include "player.h"
#include "progress.h"
#include "spawn.h"
#include "stage/area_x2.h"
#include "stagerun.h"
#include "world.h"

// gStageRun.checkpoint
enum AreaX2Checkpoint {
  AX2CP_LOADING,        // ステージ読み込み中
  AX2CP_MISSION_START,  // ミッション開始の演出中
  AX2CP_START,          // スタート地点
  AX2CP_MIDPOINT,       // 中間地点
  AX2CP_GUARDER_ROOM,   // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  AX2CP_BOSS,           // ボス戦の始まりの演出中
  AX2CP_BOSS_CLEARED,   // ボスを倒した後の演出中
  AX2CP_END,            // 最後のスクリプトを流した後, すぐにランを終える
};

// gStageRun.stageEventPhase
enum AreaX2EventPhase {
  AX2PHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  AX2PHASE_MISSION_START,       // ミッション開始の演出が終わったら, チェックポイントを AX2CP_START にする
  AX2PHASE_TO_MIDPOINT,         // 中間地点まで
  AX2PHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  AX2PHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  AX2PHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  AX2PHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを AX2CP_GUARDER_ROOM にする
  AX2PHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  AX2PHASE_BOSS_CLEARED,        // ボスを倒した後の演出が終わったら, 最後のスクリプトを流してランを終える
  AX2PHASE_END,                 // ランを終えた
};

s16 AreaX2_MissionUpdate(StageRun* p) {
  Player* z = (Player*)(p->vm).actors[0].entity;

  if (p->stageEventPhase == AX2PHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;

    if (gStageRun.checkpoint == AX2CP_LOADING) {
      if (IS_MISSION) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][0]);
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][11]);
      }
      StageRun_SetCheckpoint(AX2CP_MISSION_START);
      p->stageEventPhase = AX2PHASE_MISSION_START;

    } else if (gStageRun.checkpoint == AX2CP_MISSION_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][1]);
      StageRun_SetCheckpoint(AX2CP_START);
      p->stageEventPhase = AX2PHASE_TO_MIDPOINT;

    } else if (gStageRun.checkpoint == AX2CP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][2]);
      p->stageEventPhase = AX2PHASE_TO_MIDPOINT;

    } else if (gStageRun.checkpoint == AX2CP_MIDPOINT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][3]);
      p->stageEventPhase = AX2PHASE_TO_GUARDER_ROOM;

    } else if (gStageRun.checkpoint == AX2CP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][4]);
      p->stageEventPhase = AX2PHASE_GUARDER_ROOM_RETRY;

    } else if (gStageRun.checkpoint == AX2CP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][7]);
      p->stageEventPhase = AX2PHASE_BOSS_START;

    } else if (gStageRun.checkpoint == AX2CP_BOSS_CLEARED) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][9]);
      p->stageEventPhase = AX2PHASE_BOSS_CLEARED;

    } else if (gStageRun.checkpoint == AX2CP_END) {
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = AX2PHASE_END;
    }

  } else if (p->stageEventPhase == AX2PHASE_MISSION_START) {
    StageRun_SetCheckpoint(AX2CP_START);
    p->stageEventPhase = AX2PHASE_TO_MIDPOINT;

  } else if (p->stageEventPhase == AX2PHASE_TO_MIDPOINT && z->pos.y <= PIXEL(2080)) {
    StageRun_SetCheckpoint(AX2CP_MIDPOINT);
    p->stageEventPhase = AX2PHASE_TO_GUARDER_ROOM;

  } else if (p->stageEventPhase == AX2PHASE_TO_GUARDER_ROOM && z->pos.y < PIXEL(480)) {
    // Enter Boss door
    if (z->pos.x >= PIXEL(3824)) {
      if (IS_MISSION) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
      } else {
        Spawn_ClipRange(gSpawnManager.boundsY.min, PIXEL(480));
        gHitboxManager.sweep |= (1 << FACTION_ENEMY);
        p->stageEventPhase = AX2PHASE_GUARDER_ROOM;
      }
    }

    // Leave Boss door (= into Guarder room)
    if (z->pos.x >= PIXEL(3856)) {
      Spawn_ClipRange(gSpawnManager.boundsY.min, PIXEL(480));
      gHitboxManager.sweep |= (1 << FACTION_ENEMY);
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = AX2PHASE_GUARDER_ROOM;
    }

  } else if (p->stageEventPhase == AX2PHASE_GUARDER_ROOM && z->pos.x >= PIXEL(4080)) {
    gHitboxManager.sweep = 0;
    if (IS_MISSION) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][5]);
    } else {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][12]);
      gStageRun.missionStatus &= ~MISSION_STAY;
    }
    StageRun_SetCheckpoint(AX2CP_BOSS);
    p->stageEventPhase = AX2PHASE_BOSS_START;

  } else if (p->stageEventPhase == AX2PHASE_GUARDER_ROOM_RETRY && z->pos.x >= PIXEL(4080)) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][6]);
    StageRun_SetCheckpoint(AX2CP_BOSS);
    p->stageEventPhase = AX2PHASE_BOSS_START;

  } else if (p->stageEventPhase == AX2PHASE_BOSS_START) {
    StageRun_SetCheckpoint(AX2CP_GUARDER_ROOM);
    p->stageEventPhase = AX2PHASE_BOSS;

  } else if (p->stageEventPhase == AX2PHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= (1 << FACTION_ENEMY);
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][8]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    gStageRun.missionStatus |= MISSION_STAY;
    StageRun_SetResultCheckpoint(AX2CP_BOSS_CLEARED);
    p->stageEventPhase = AX2PHASE_BOSS_CLEARED;

  } else if (p->stageEventPhase == AX2PHASE_BOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_AREA_X2][10]);
    StageRun_SetCheckpoint(AX2CP_END);
    gStageRun.missionStatus &= ~MISSION_STAY;
    p->stageEventPhase = AX2PHASE_END;
  }

  return 0;
}

s16 AreaX2_FreeUpdate(StageRun* p) { return AreaX2_MissionUpdate(p); }
