#include "global.h"
#include "progress.h"
#include "score.h"
#include "stage/repair_factory.h"
#include "stagerun.h"
#include "world.h"

// 壊さなかったアイキャノン (FLAG_EYE_CANNON_0〜3_DESTROYED) の数
#define INTACT_EYE_CANNON_COUNT() \
  (!FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_0_DESTROYED) + !FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_1_DESTROYED) + !FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_2_DESTROYED) + !FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_3_DESTROYED))

// gStageRun.checkpoint
enum RepairFactoryCheckpoint {
  RFCP_LOADING,        // ステージ読み込み中
  RFCP_BRIEFING,       // ブリーフィング中
  RFCP_START,          // スタート地点
  RFCP_MIDBOSS,        // 中ボス (ビーサーバー) 戦
  RFCP_AFTER_MIDBOSS,  // 中ボスを倒した後
  RFCP_GUARDER_ROOM,   // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  RFCP_BOSS,           // ボス戦の始まりの演出中
};

// gStageRun.stageEventPhase
enum RepairFactoryEventPhase {
  RFPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  RFPHASE_BRIEFING,            // ブリーフィングが終わったら, チェックポイントを RFCP_START にする
  RFPHASE_TO_MIDBOSS,          // 中ボスの場所まで
  RFPHASE_MIDBOSS,             // 中ボス戦, 中ボスを倒すのを待つ
  RFPHASE_MIDBOSS_CLEARED,     // 中ボスを倒した直後, 当たり判定を戻す
  RFPHASE_TO_AFTER_MIDBOSS,    // 先へ進んだらチェックポイントを RFCP_AFTER_MIDBOSS にする
  RFPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  RFPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  RFPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  RFPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを RFCP_GUARDER_ROOM にする
  RFPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  RFPHASE_DEMO = 20,           // デモプレイ, work32 のフレームが過ぎたら暗転を始める
  RFPHASE_DEMO_FADE_OUT,       // デモプレイの暗転が終わったらランを終える
  RFPHASE_DEMO_END,            // デモプレイを終えた
};

// 兵器再生工場の進行, 中ボス (ビーサーバー) 戦を流し, ボスを倒したら壊さなかったアイキャノンの数だけミッションポイントを減らしてクリアのスクリプトを流す, デモプレイでは一定時間で暗転して終える
s16 RepairFactory_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == RFPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][12]);
      p->work32 = 1800;
      p->stageEventPhase = RFPHASE_DEMO;
    } else if (gStageRun.checkpoint == RFCP_LOADING) {
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_0_DESTROYED);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_1_DESTROYED);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_2_DESTROYED);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_EYE_CANNON_3_DESTROYED);
      if (IS_MISSION) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][0]);
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][13]);
      }
      StageRun_SetCheckpoint(RFCP_BRIEFING);
      p->stageEventPhase = RFPHASE_BRIEFING;
    } else if (gStageRun.checkpoint == RFCP_BRIEFING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][1]);
      StageRun_SetCheckpoint(RFCP_START);
      p->stageEventPhase = RFPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == RFCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][2]);
      p->stageEventPhase = RFPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == RFCP_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][3]);
      p->stageEventPhase = RFPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == RFCP_AFTER_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][6]);
      p->stageEventPhase = RFPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == RFCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][7]);
      p->stageEventPhase = RFPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == RFCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][10]);
      p->stageEventPhase = RFPHASE_BOSS_START;
    }
  } else if (p->stageEventPhase == RFPHASE_BRIEFING) {
    StageRun_SetCheckpoint(RFCP_START);
    p->stageEventPhase = RFPHASE_TO_MIDBOSS;
  } else if (p->stageEventPhase == RFPHASE_TO_MIDBOSS && (z->pos.x >= PIXEL(3856))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][4]);
    StageRun_SetCheckpoint(RFCP_MIDBOSS);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = RFPHASE_MIDBOSS;
  } else if (p->stageEventPhase == RFPHASE_MIDBOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][5]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = RFPHASE_MIDBOSS_CLEARED;
  } else if (p->stageEventPhase == RFPHASE_MIDBOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    p->stageEventPhase = RFPHASE_TO_AFTER_MIDBOSS;
  } else if (p->stageEventPhase == RFPHASE_TO_AFTER_MIDBOSS && (z->pos.x >= PIXEL(4096))) {
    StageRun_SetCheckpoint(RFCP_AFTER_MIDBOSS);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = RFPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == RFPHASE_TO_GUARDER_ROOM) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(6704)) {
      if (IS_MISSION) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
      } else {
        gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
        p->stageEventPhase = RFPHASE_GUARDER_ROOM;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(6736)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = RFPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == RFPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(6960))) {
    gHitboxManager.sweep = 0;
    if (IS_MISSION) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][8]);
    } else {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][14]);
      gStageRun.missionStatus &= ~MISSION_STAY;
    }
    StageRun_SetCheckpoint(RFCP_BOSS);
    p->stageEventPhase = RFPHASE_BOSS_START;
  } else if (p->stageEventPhase == RFPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(6960))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][9]);
    StageRun_SetCheckpoint(RFCP_BOSS);
    p->stageEventPhase = RFPHASE_BOSS_START;
  } else if (p->stageEventPhase == RFPHASE_BOSS_START) {
    StageRun_SetCheckpoint(RFCP_GUARDER_ROOM);
    p->stageEventPhase = RFPHASE_BOSS;
  } else if (p->stageEventPhase == RFPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    // 壊さなかったアイキャノン 1 台につき, ミッションポイントを 5 減らす
    if (gScore.missionPoint - INTACT_EYE_CANNON_COUNT() * 5 > 0) {
      gScore.missionPoint = gScore.missionPoint - INTACT_EYE_CANNON_COUNT() * 5;
    } else {
      gScore.missionPoint = 0;
    }
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_REPAIR_FACTORY][11]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    p->stageEventPhase = RFPHASE_BOSS_START;  // RFPHASE_BOSS の次ではなく RFPHASE_BOSS_START に戻している (原典のまま)
    return 0;
  } else if (p->stageEventPhase == RFPHASE_DEMO) {
    if (p->work32 != 0) {
      p->work32--;
    } else {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
      gStageRun.vm.transition = TRANSITION_OUT;
      p->stageEventPhase = RFPHASE_DEMO_FADE_OUT;
    }
  } else if (p->stageEventPhase == RFPHASE_DEMO_FADE_OUT) {
    if (gStageRun.vm.transition == TRANSITION_NONE) {
      gStageRun.missionStatus |= STOP_TIME_COUNT;
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = RFPHASE_DEMO_END;
    }
  }
  return 0;
}

s16 RepairFactory_FreeUpdate(StageRun* p) { return RepairFactory_MissionUpdate(p); }
