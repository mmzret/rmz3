#include "global.h"
#include "stage/snowy_plains.h"
#include "stagerun.h"
#include "world.h"

// gStageRun.checkpoint
enum SnowyPlainsCheckpoint {
  SPCP_LOADING,        // ステージ読み込み中
  SPCP_BRIEFING,       // ブリーフィング中
  SPCP_START,          // スタート地点
  SPCP_AFTER_MIDBOSS,  // 中ボスを倒した後
  SPCP_GUARDER_ROOM,   // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  SPCP_BOSS,           // ボス戦の始まりの演出中
  SPCP_END,            // ボスを倒した後, すぐにランを終える
};

// gStageRun.stageEventPhase
enum SnowyPlainsEventPhase {
  SPPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  SPPHASE_BRIEFING,            // ブリーフィングが終わったら, チェックポイントを SPCP_START にする
  SPPHASE_TO_MIDBOSS,          // 中ボスの場所まで
  SPPHASE_MIDBOSS_START,       // 中ボス戦のスクリプトを流す
  SPPHASE_MIDBOSS,             // 中ボス戦, 中ボスを倒すのを待つ
  SPPHASE_MIDBOSS_CLEARED,     // 中ボスを倒した直後, 当たり判定を戻してチェックポイントを SPCP_AFTER_MIDBOSS にする
  SPPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  SPPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  SPPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  SPPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを SPCP_GUARDER_ROOM にする
  SPPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  SPPHASE_BOSS_CLEARED,        // ボスを倒した後の演出が終わったら, 最後のスクリプトを流してランを終える
  SPPHASE_END,                 // ランを終えた
};

// ミッションで来た雪原の進行, 中ボス戦を流し, ボスを倒したらクリアのスクリプトを流してランを終える
s16 SnowyPlains_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == SPPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    if (gStageRun.checkpoint == SPCP_LOADING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][0]);
      StageRun_SetCheckpoint(SPCP_BRIEFING);
      p->stageEventPhase = SPPHASE_BRIEFING;
    } else if (gStageRun.checkpoint == SPCP_BRIEFING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][1]);
      StageRun_SetCheckpoint(SPCP_START);
      p->stageEventPhase = SPPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == SPCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][2]);
      p->stageEventPhase = SPPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == SPCP_AFTER_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][5]);
      p->stageEventPhase = SPPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == SPCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][6]);
      p->stageEventPhase = SPPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == SPCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][9]);
      p->stageEventPhase = SPPHASE_BOSS_START;
    } else if (gStageRun.checkpoint == SPCP_END) {
      gStageRun.missionStatus |= STOP_TIME_COUNT;
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = SPPHASE_END;
    }
  } else if (p->stageEventPhase == SPPHASE_BRIEFING) {
    StageRun_SetCheckpoint(SPCP_START);
    p->stageEventPhase = SPPHASE_TO_MIDBOSS;
  } else if (p->stageEventPhase == SPPHASE_TO_MIDBOSS && (z->pos.x >= PIXEL(8192))) {
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    p->stageEventPhase = SPPHASE_MIDBOSS_START;
  } else if (p->stageEventPhase == SPPHASE_MIDBOSS_START) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][3]);
    p->stageEventPhase = SPPHASE_MIDBOSS;
  } else if (p->stageEventPhase == SPPHASE_MIDBOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][4]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = SPPHASE_MIDBOSS_CLEARED;
  } else if (p->stageEventPhase == SPPHASE_MIDBOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    StageRun_SetCheckpoint(SPCP_AFTER_MIDBOSS);
    p->stageEventPhase = SPPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == SPPHASE_TO_GUARDER_ROOM) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(13184)) {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(13216)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = SPPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == SPPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(13440))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][7]);
    StageRun_SetCheckpoint(SPCP_BOSS);
    p->stageEventPhase = SPPHASE_BOSS_START;
  } else if (p->stageEventPhase == SPPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(13440))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][8]);
    StageRun_SetCheckpoint(SPCP_BOSS);
    p->stageEventPhase = SPPHASE_BOSS_START;
  } else if (p->stageEventPhase == SPPHASE_BOSS_START) {
    StageRun_SetCheckpoint(SPCP_GUARDER_ROOM);
    p->stageEventPhase = SPPHASE_BOSS;
  } else if (p->stageEventPhase == SPPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][10]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = SPPHASE_BOSS_CLEARED;
  } else if (p->stageEventPhase == SPPHASE_BOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][11]);
    StageRun_SetCheckpoint(SPCP_END);
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    gStageRun.missionStatus &= ~MISSION_STAY;
    p->stageEventPhase = SPPHASE_END;
  }
  return 0;
}

// ミッション外で来た雪原の進行, 中ボス戦を流し, ボス部屋の前で敵を消してから最後のスクリプトでランを終える
s16 SnowyPlains_FreeUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == SPPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    if (gStageRun.checkpoint == SPCP_LOADING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][12]);  // 0x0835653c
      StageRun_SetCheckpoint(SPCP_BRIEFING);
      p->stageEventPhase = SPPHASE_BRIEFING;
    } else if (gStageRun.checkpoint == SPCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][2]);  // 0x08355f04
      p->stageEventPhase = SPPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == SPCP_AFTER_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][5]);  // 0x0835603c
      p->stageEventPhase = SPPHASE_TO_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == SPPHASE_BRIEFING) {
    StageRun_SetCheckpoint(SPCP_START);
    p->stageEventPhase = SPPHASE_TO_MIDBOSS;
  } else if (p->stageEventPhase == SPPHASE_TO_MIDBOSS && (z->pos.x >= PIXEL(8192))) {
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    p->stageEventPhase = SPPHASE_MIDBOSS_START;
  } else if (p->stageEventPhase == SPPHASE_MIDBOSS_START) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][3]);  // 0x08355f5c
    p->stageEventPhase = SPPHASE_MIDBOSS;
  } else if (p->stageEventPhase == SPPHASE_MIDBOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][4]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = SPPHASE_MIDBOSS_CLEARED;
  } else if (p->stageEventPhase == SPPHASE_MIDBOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    StageRun_SetCheckpoint(SPCP_AFTER_MIDBOSS);
    p->stageEventPhase = SPPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == SPPHASE_TO_GUARDER_ROOM) {
    if (z->pos.x >= PIXEL(13184)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      p->stageEventPhase = SPPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == SPPHASE_GUARDER_ROOM) {
    if (z->pos.x >= PIXEL(13440)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SNOWY_PLAINS][13]);  // 0x083565b4
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = SPPHASE_BOSS_START;  // ミッション外ではボス戦がなく, ここでランを終える
    }
  }
  return 0;
}
