#include "boss_id.h"
#include "global.h"
#include "progress.h"
#include "stage/twilight_desert.h"
#include "stagerun.h"
#include "world.h"

// gStageRun.checkpoint
enum TwilightDesertCheckpoint {
  TDCP_LOADING,        // ステージ読み込み中
  TDCP_MISSION_START,  // ミッション開始の演出中
  TDCP_START,          // スタート地点
  TDCP_AFTER_MIDBOSS,  // 中ボス (BOSS_WORMER) を倒した後
  TDCP_GUARDER_ROOM,   // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  TDCP_BOSS,           // ボス戦の始まりの演出中
};

// gStageRun.stageEventPhase
enum TwilightDesertEventPhase {
  TDPHASE_INIT,                   // チェックポイントに応じたスクリプトを流す
  TDPHASE_MISSION_START,          // ミッション開始の演出が終わったら, チェックポイントを TDCP_START にする
  TDPHASE_TO_MIDBOSS,             // 中ボスの場所まで
  TDPHASE_MIDBOSS_START,          // 中ボス戦のスクリプトを流す
  TDPHASE_MIDBOSS,                // 中ボス戦, 中ボスを倒すのを待つ
  TDPHASE_MIDBOSS_CLEARED,        // 中ボスを倒した直後, 当たり判定を戻してチェックポイントを TDCP_AFTER_MIDBOSS にする
  TDPHASE_TO_GUARDER_ROOM,        // ボス部屋の手前まで, 着いたら BGM を止めて敵を消す
  TDPHASE_GUARDER_ROOM,           // ボス戦の始まりの演出を流す, ミッション外では最後のスクリプトを流してランを終える
  TDPHASE_TO_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス部屋の手前まで
  TDPHASE_GUARDER_ROOM_RETRY,     // ガーダールームからのリトライ, ボス戦の始まりの演出を流す
  TDPHASE_BOSS_START,             // ボス戦の始まりの演出が終わったら, チェックポイントを TDCP_GUARDER_ROOM にする
  TDPHASE_BOSS,                   // ボス戦, ボスを倒すのを待つ
  TDPHASE_CLEAR,                  // ボスを倒した, ミッション外ではランを終えた
};

// 夕闇の砂漠の進行, 中ボス戦を流し, ボス部屋の手前で BGM を止めて敵を消してからボス戦を始め, ボスを倒したらクリアのスクリプトを流す, ミッション外ではボス戦の手前でランを終える
s16 TwilightDesert_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == TDPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    if (gStageRun.checkpoint == TDCP_LOADING) {
      if (IS_MISSION) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][0]);
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][11]);
      }
      StageRun_SetCheckpoint(TDCP_MISSION_START);
      p->stageEventPhase = TDPHASE_MISSION_START;
    } else if (gStageRun.checkpoint == TDCP_MISSION_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][1]);
      StageRun_SetCheckpoint(TDCP_START);
      p->stageEventPhase = TDPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == TDCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][2]);
      p->stageEventPhase = TDPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == TDCP_AFTER_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][5]);
      p->stageEventPhase = TDPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == TDCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][6]);
      p->stageEventPhase = TDPHASE_TO_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == TDCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][9]);
      p->stageEventPhase = TDPHASE_BOSS_START;
    }
  } else if (p->stageEventPhase == TDPHASE_MISSION_START) {
    StageRun_SetCheckpoint(TDCP_START);
    p->stageEventPhase = TDPHASE_TO_MIDBOSS;
  } else if (p->stageEventPhase == TDPHASE_TO_MIDBOSS && (z->pos.x >= PIXEL(4352))) {
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    p->stageEventPhase = TDPHASE_MIDBOSS_START;
  } else if (p->stageEventPhase == TDPHASE_MIDBOSS_START) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][3]);
    p->stageEventPhase = TDPHASE_MIDBOSS;
  } else if (p->stageEventPhase == TDPHASE_MIDBOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][4]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = TDPHASE_MIDBOSS_CLEARED;
  } else if (p->stageEventPhase == TDPHASE_MIDBOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    StageRun_SetCheckpoint(TDCP_AFTER_MIDBOSS);
    p->stageEventPhase = TDPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == TDPHASE_TO_GUARDER_ROOM) {
    if (z->pos.x >= PIXEL(8640)) {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      p->stageEventPhase = TDPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == TDPHASE_GUARDER_ROOM) {
    gHitboxManager.sweep = 0;
    if (IS_MISSION) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][7]);
      StageRun_SetCheckpoint(TDCP_BOSS);
      p->stageEventPhase = TDPHASE_BOSS_START;
    } else {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][12]);
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = TDPHASE_CLEAR;
    }
  } else if (p->stageEventPhase == TDPHASE_TO_GUARDER_ROOM_RETRY) {
    if (z->pos.x >= PIXEL(8640)) {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      p->stageEventPhase = TDPHASE_GUARDER_ROOM_RETRY;
    }
  } else if (p->stageEventPhase == TDPHASE_GUARDER_ROOM_RETRY) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][8]);
    StageRun_SetCheckpoint(TDCP_BOSS);
    p->stageEventPhase = TDPHASE_BOSS_START;
  } else if (p->stageEventPhase == TDPHASE_BOSS_START) {
    StageRun_SetCheckpoint(TDCP_GUARDER_ROOM);
    p->stageEventPhase = TDPHASE_BOSS;
  } else if (p->stageEventPhase == TDPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_TWILIGHT_DESERT][10]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    p->stageEventPhase = TDPHASE_CLEAR;
  }
  return 0;
}

s16 TwilightDesert_FreeUpdate(StageRun* p) { return TwilightDesert_MissionUpdate(p); }
