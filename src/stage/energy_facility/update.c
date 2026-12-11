#include "global.h"
#include "progress.h"
#include "stage/energy_facility.h"
#include "stagerun.h"
#include "world.h"

// gStageRun.checkpoint
enum EnergyFacilityCheckpoint {
  EFCP_LOADING,        // ステージ読み込み中
  EFCP_MISSION_START,  // ミッション開始の演出中
  EFCP_START,          // スタート地点
  EFCP_AREA2,          // 区画 2
  EFCP_AREA3,          // 区画 3
  EFCP_GUARDER_ROOM,   // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  EFCP_BOSS,           // ボス戦の始まりの演出中
};

// gStageRun.stageEventPhase
enum EnergyFacilityEventPhase {
  EFPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  EFPHASE_MISSION_START,       // ミッション開始の演出が終わったら, チェックポイントを EFCP_START にする
  EFPHASE_TO_AREA1_TASK,       // 区画 1 の目標の場所まで
  EFPHASE_AREA1_TASK,          // 区画 1 の目標を果たすのを待つ
  EFPHASE_AREA1_DONE,          // 区画 1 の目標を果たした直後, 当たり判定を戻す
  EFPHASE_LEAVE_AREA1,         // 画面が区画 2 へ進むのを待つ
  EFPHASE_TO_AREA2_TASK,       // 区画 2 の目標の場所まで
  EFPHASE_AREA2_TASK,          // 区画 2 の目標を果たすのを待つ
  EFPHASE_AREA2_DONE,          // 区画 2 の目標を果たした直後, 当たり判定を戻す
  EFPHASE_LEAVE_AREA2,         // 画面が区画 3 へ進むのを待つ
  EFPHASE_TO_AREA3_TASK,       // 区画 3 の目標の場所まで
  EFPHASE_AREA3_TASK,          // 区画 3 の目標を果たすのを待つ
  EFPHASE_AREA3_DONE,          // 区画 3 の目標を果たした直後, 当たり判定を戻す
  EFPHASE_LEAVE_AREA3,         // 画面が先へ進むのを待つ
  EFPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  EFPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  EFPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  EFPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを EFCP_GUARDER_ROOM にする
  EFPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
};

// ミッションで来たエネルギー施設の進行, 区画ごとにスクリプトを流して目標を果たすたびに次の区画へ進ませ, ボス部屋の前で BGM を切り替え, ボスを倒したらクリアのスクリプトを流す
s16 EnergyFacility_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == EFPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (gStageRun.checkpoint == EFCP_LOADING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][0]);
      gRunProgress.progress.eFacilityLitAreas &= ~0x3F;
      StageRun_SetCheckpoint(EFCP_MISSION_START);
      p->stageEventPhase = EFPHASE_MISSION_START;
    } else if (gStageRun.checkpoint == EFCP_MISSION_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][1]);
      gRunProgress.progress.eFacilityLitAreas &= ~0x3F;
      StageRun_SetCheckpoint(EFCP_START);
      p->stageEventPhase = EFPHASE_TO_AREA1_TASK;
    } else if (gStageRun.checkpoint == EFCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][2]);
      gRunProgress.progress.eFacilityLitAreas &= ~0x3F;
      p->stageEventPhase = EFPHASE_TO_AREA1_TASK;
    } else if (gStageRun.checkpoint == EFCP_AREA2) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][5]);
      p->stageEventPhase = EFPHASE_TO_AREA2_TASK;
    } else if (gStageRun.checkpoint == EFCP_AREA3) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][8]);
      p->stageEventPhase = EFPHASE_TO_AREA3_TASK;
    } else if (gStageRun.checkpoint == EFCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][11]);
      p->stageEventPhase = EFPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == EFCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][14]);
      p->stageEventPhase = EFPHASE_BOSS_START;
    }
  } else if (p->stageEventPhase == EFPHASE_MISSION_START) {
    StageRun_SetCheckpoint(EFCP_START);
    p->stageEventPhase = EFPHASE_TO_AREA1_TASK;
  } else if (p->stageEventPhase == EFPHASE_TO_AREA1_TASK && (z->pos.x >= PIXEL(3604))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][3]);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = EFPHASE_AREA1_TASK;
  } else if (p->stageEventPhase == EFPHASE_AREA1_TASK && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][4]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = EFPHASE_AREA1_DONE;
  } else if (p->stageEventPhase == EFPHASE_AREA1_DONE) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    p->stageEventPhase = EFPHASE_LEAVE_AREA1;
  } else if (p->stageEventPhase == EFPHASE_LEAVE_AREA1 && ((&CAM->pos)->x >= PIXEL(3960))) {
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    VM_DeleteEntity(1);
    p->stageEventPhase = EFPHASE_TO_AREA2_TASK;
  } else if (p->stageEventPhase == EFPHASE_TO_AREA2_TASK && (z->pos.x >= PIXEL(5524))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][6]);
    StageRun_SetCheckpoint(EFCP_AREA2);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = EFPHASE_AREA2_TASK;
  } else if (p->stageEventPhase == EFPHASE_AREA2_TASK && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][7]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = EFPHASE_AREA2_DONE;
  } else if (p->stageEventPhase == EFPHASE_AREA2_DONE) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    p->stageEventPhase = EFPHASE_LEAVE_AREA2;
  } else if (p->stageEventPhase == EFPHASE_LEAVE_AREA2 && ((&CAM->pos)->x >= PIXEL(5880))) {
    StageRun_SetCheckpoint(EFCP_AREA3);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    VM_DeleteEntity(1);
    p->stageEventPhase = EFPHASE_TO_AREA3_TASK;
  } else if (p->stageEventPhase == EFPHASE_TO_AREA3_TASK && (z->pos.x >= PIXEL(8404))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][9]);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = EFPHASE_AREA3_TASK;
  } else if (p->stageEventPhase == EFPHASE_AREA3_TASK && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][10]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = EFPHASE_AREA3_DONE;
  } else if (p->stageEventPhase == EFPHASE_AREA3_DONE) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    p->stageEventPhase = EFPHASE_LEAVE_AREA3;
  } else if (p->stageEventPhase == EFPHASE_LEAVE_AREA3 && ((&CAM->pos)->x >= PIXEL(8760))) {
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    VM_DeleteEntity(1);
    p->stageEventPhase = EFPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == EFPHASE_TO_GUARDER_ROOM) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(11024)) {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(11056)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = EFPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == EFPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(11280))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][12]);
    StageRun_SetCheckpoint(EFCP_BOSS);
    p->stageEventPhase = EFPHASE_BOSS_START;
  } else if (p->stageEventPhase == EFPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(11280))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][13]);
    StageRun_SetCheckpoint(EFCP_BOSS);
    p->stageEventPhase = EFPHASE_BOSS_START;
  } else if (p->stageEventPhase == EFPHASE_BOSS_START) {
    StageRun_SetCheckpoint(EFCP_GUARDER_ROOM);
    p->stageEventPhase = EFPHASE_BOSS;
  } else if (p->stageEventPhase == EFPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][15]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    p->stageEventPhase = EFPHASE_AREA1_DONE;  // EFPHASE_BOSS の次ではなく EFPHASE_AREA1_DONE に戻している (原典のまま)
  }
  return 0;
}

// ミッション外で来たエネルギー施設の進行, 区画ごとにスクリプトを流し, 目標を果たして画面が先へ進んだら枠 1 の Entity を消し, 最奥でランを終える
s16 EnergyFacility_FreeUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == EFPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (gStageRun.checkpoint == EFCP_LOADING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][16]);
      gRunProgress.progress.eFacilityLitAreas &= ~0x3F;
      StageRun_SetCheckpoint(EFCP_MISSION_START);
      p->stageEventPhase = EFPHASE_MISSION_START;
    } else if (gStageRun.checkpoint == EFCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][2]);
      gRunProgress.progress.eFacilityLitAreas &= ~0x3F;
      p->stageEventPhase = EFPHASE_TO_AREA1_TASK;
    } else if (gStageRun.checkpoint == EFCP_AREA2) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][5]);
      p->stageEventPhase = EFPHASE_TO_AREA2_TASK;
    } else if (gStageRun.checkpoint == EFCP_AREA3) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][8]);
      p->stageEventPhase = EFPHASE_TO_AREA3_TASK;
    }
  } else if (p->stageEventPhase == EFPHASE_MISSION_START) {
    StageRun_SetCheckpoint(EFCP_START);
    p->stageEventPhase = EFPHASE_TO_AREA1_TASK;
  } else if (p->stageEventPhase == EFPHASE_TO_AREA1_TASK && (z->pos.x >= PIXEL(3604))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][3]);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = EFPHASE_AREA1_TASK;
  } else if (p->stageEventPhase == EFPHASE_AREA1_TASK && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][4]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = EFPHASE_AREA1_DONE;
  } else if (p->stageEventPhase == EFPHASE_AREA1_DONE) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    p->stageEventPhase = EFPHASE_LEAVE_AREA1;
  } else if (p->stageEventPhase == EFPHASE_LEAVE_AREA1 && ((&CAM->pos)->x >= PIXEL(3960))) {
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    VM_DeleteEntity(1);
    p->stageEventPhase = EFPHASE_TO_AREA2_TASK;
  } else if (p->stageEventPhase == EFPHASE_TO_AREA2_TASK && (z->pos.x >= PIXEL(5524))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][6]);
    StageRun_SetCheckpoint(EFCP_AREA2);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = EFPHASE_AREA2_TASK;
  } else if (p->stageEventPhase == EFPHASE_AREA2_TASK && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][7]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = EFPHASE_AREA2_DONE;
  } else if (p->stageEventPhase == EFPHASE_AREA2_DONE) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    p->stageEventPhase = EFPHASE_LEAVE_AREA2;
  } else if (p->stageEventPhase == EFPHASE_LEAVE_AREA2 && ((&CAM->pos)->x >= PIXEL(5880))) {
    StageRun_SetCheckpoint(EFCP_AREA3);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    VM_DeleteEntity(1);
    p->stageEventPhase = EFPHASE_TO_AREA3_TASK;
  } else if (p->stageEventPhase == EFPHASE_TO_AREA3_TASK && (z->pos.x >= PIXEL(8404))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][9]);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = EFPHASE_AREA3_TASK;
  } else if (p->stageEventPhase == EFPHASE_AREA3_TASK && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][10]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = EFPHASE_AREA3_DONE;
  } else if (p->stageEventPhase == EFPHASE_AREA3_DONE) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    p->stageEventPhase = EFPHASE_LEAVE_AREA3;
  } else if (p->stageEventPhase == EFPHASE_LEAVE_AREA3 && ((&CAM->pos)->x >= PIXEL(8760))) {
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    VM_DeleteEntity(1);
    p->stageEventPhase = EFPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == EFPHASE_TO_GUARDER_ROOM) {
    if (z->pos.x >= PIXEL(11024)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      p->stageEventPhase = EFPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == EFPHASE_GUARDER_ROOM) {
    if (z->pos.x >= PIXEL(11280)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_E_FACILITY][17]);
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = EFPHASE_BOSS_START;  // ミッション外ではボス戦がなく, ここでランを終える
    }
  }
  return 0;
}
