#include "global.h"
#include "progress.h"
#include "stage/old_residential.h"
#include "stagerun.h"
#include "world.h"

// gStageRun.checkpoint
enum OldResidentialCheckpoint {
  ORCP_LOADING,               // ステージ読み込み中
  ORCP_BRIEFING,              // ブリーフィング中
  ORCP_START,                 // スタート地点
  ORCP_BABY_ELF_EVENT,        // ベビーエルフを見つける演出中
  ORCP_AFTER_BABY_ELF_EVENT,  // ベビーエルフを見つけた後
  ORCP_AFTER_MIDBOSS,         // 中ボスを倒した後
  ORCP_GUARDER_ROOM,          // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  ORCP_BOSS,                  // ボス戦の始まりの演出中
  ORCP_END,                   // ボスを倒した後, すぐにランを終える
};

// gStageRun.stageEventPhase
enum OldResidentialEventPhase {
  ORPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  ORPHASE_BRIEFING,            // ブリーフィングが終わったら, チェックポイントを ORCP_START にする
  ORPHASE_TO_BABY_ELF_EVENT,   // ベビーエルフを見つける場所まで, ミッション外では演出を飛ばす
  ORPHASE_BABY_ELF_EVENT,      // ベビーエルフを見つける演出が終わったら, チェックポイントを ORCP_AFTER_BABY_ELF_EVENT にする
  ORPHASE_TO_MIDBOSS,          // 中ボスの場所まで
  ORPHASE_MIDBOSS,             // 中ボス戦, 中ボスを倒すのを待つ
  ORPHASE_MIDBOSS_CLEARED,     // 中ボスを倒した直後, 当たり判定を戻す
  ORPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  ORPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  ORPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  ORPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを ORCP_GUARDER_ROOM にする
  ORPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  ORPHASE_BOSS_CLEARED,        // ボスを倒した後の演出が終わったら, 最後のスクリプトを流してランを終える
  ORPHASE_END,                 // ランを終えた
  ORPHASE_DEMO = 20,           // デモプレイ, work32 のフレームが過ぎたら暗転を始める
  ORPHASE_DEMO_FADE_OUT,       // デモプレイの暗転が終わったらランを終える
  ORPHASE_DEMO_END,            // デモプレイを終えた
};

// 旧居住区の進行, ベビーエルフを見つける演出と中ボス戦を流し, ボスを倒したらクリアのスクリプトを流してランを終える, ミッション外ではボス戦の手前でランを終え, デモプレイでは一定時間で暗転して終える
s16 OldResidential_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == ORPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][15]);
      p->work32 = 1800;
      p->stageEventPhase = ORPHASE_DEMO;
    } else if (gStageRun.checkpoint == ORCP_LOADING) {
      if (IS_MISSION) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][0]);
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][16]);
      }
      StageRun_SetCheckpoint(ORCP_BRIEFING);
      p->stageEventPhase = ORPHASE_BRIEFING;
    } else if (gStageRun.checkpoint == ORCP_BRIEFING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][1]);
      StageRun_SetCheckpoint(ORCP_START);
      p->stageEventPhase = ORPHASE_TO_BABY_ELF_EVENT;
    } else if (gStageRun.checkpoint == ORCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][2]);
      p->stageEventPhase = ORPHASE_TO_BABY_ELF_EVENT;
    } else if (gStageRun.checkpoint == ORCP_BABY_ELF_EVENT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][4]);
      StageRun_SetCheckpoint(ORCP_AFTER_BABY_ELF_EVENT);
      p->stageEventPhase = ORPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == ORCP_AFTER_BABY_ELF_EVENT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][5]);
      p->stageEventPhase = ORPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == ORCP_AFTER_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][8]);
      p->stageEventPhase = ORPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == ORCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][9]);
      p->stageEventPhase = ORPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == ORCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][12]);
      p->stageEventPhase = ORPHASE_BOSS_START;
    } else if (gStageRun.checkpoint == ORCP_END) {
      gStageRun.missionStatus |= STOP_TIME_COUNT;
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = ORPHASE_END;
    }
  } else if (p->stageEventPhase == ORPHASE_BRIEFING) {
    StageRun_SetCheckpoint(ORCP_START);
    p->stageEventPhase = ORPHASE_TO_BABY_ELF_EVENT;
  } else if (p->stageEventPhase == ORPHASE_TO_BABY_ELF_EVENT && (z->pos.x >= PIXEL(3120)) && (z->pos.y < PIXEL(320))) {
    if (IS_MISSION) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][3]);
      StageRun_SetCheckpoint(ORCP_BABY_ELF_EVENT);
      p->stageEventPhase = ORPHASE_BABY_ELF_EVENT;
    } else {
      StageRun_SetCheckpoint(ORCP_AFTER_BABY_ELF_EVENT);
      p->stageEventPhase = ORPHASE_TO_MIDBOSS;
    }
  } else if (p->stageEventPhase == ORPHASE_BABY_ELF_EVENT) {
    StageRun_SetCheckpoint(ORCP_AFTER_BABY_ELF_EVENT);
    p->stageEventPhase = ORPHASE_TO_MIDBOSS;
  } else if (p->stageEventPhase == ORPHASE_TO_MIDBOSS && (z->pos.x >= PIXEL(4576))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][6]);
    p->stageEventPhase = ORPHASE_MIDBOSS;
  } else if (p->stageEventPhase == ORPHASE_MIDBOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][7]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= MISSION_STAY;
    StageRun_SetCheckpoint(ORCP_AFTER_MIDBOSS);
    p->stageEventPhase = ORPHASE_MIDBOSS_CLEARED;
  } else if (p->stageEventPhase == ORPHASE_MIDBOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    p->stageEventPhase = ORPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == ORPHASE_TO_GUARDER_ROOM) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(7184)) {
      if (IS_MISSION) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
      } else {
        gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
        CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
        p->stageEventPhase = ORPHASE_GUARDER_ROOM;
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
      p->stageEventPhase = ORPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == ORPHASE_GUARDER_ROOM) {
    if (IS_MISSION) {
      if (z->pos.x >= PIXEL(7408)) {
        gHitboxManager.sweep = 0;
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][10]);
        StageRun_SetCheckpoint(ORCP_BOSS);
        p->stageEventPhase = ORPHASE_BOSS_START;
      }
    } else {
      if (z->pos.x >= PIXEL(7440)) {
        gHitboxManager.sweep = 0;
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][17]);
        gStageRun.missionStatus &= ~MISSION_STAY;
        p->stageEventPhase = ORPHASE_END;
      }
    }
  } else if (p->stageEventPhase == ORPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(7440))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][11]);
    StageRun_SetCheckpoint(ORCP_BOSS);
    p->stageEventPhase = ORPHASE_BOSS_START;
  } else if (p->stageEventPhase == ORPHASE_BOSS_START) {
    StageRun_SetCheckpoint(ORCP_GUARDER_ROOM);
    p->stageEventPhase = ORPHASE_BOSS;
  } else if (p->stageEventPhase == ORPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][13]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = ORPHASE_BOSS_CLEARED;
  } else if (p->stageEventPhase == ORPHASE_BOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OLD_RESIDENTIAL][14]);
    StageRun_SetCheckpoint(ORCP_END);
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    gStageRun.missionStatus &= ~MISSION_STAY;
    p->stageEventPhase = ORPHASE_END;
  } else if (p->stageEventPhase == ORPHASE_DEMO) {
    if (p->work32 != 0) {
      p->work32--;
    } else {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
      gStageRun.vm.transition = TRANSITION_OUT;
      p->stageEventPhase = ORPHASE_DEMO_FADE_OUT;
    }
  } else if (p->stageEventPhase == ORPHASE_DEMO_FADE_OUT) {
    if (gStageRun.vm.transition == TRANSITION_NONE) {
      gStageRun.missionStatus |= STOP_TIME_COUNT;
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = ORPHASE_DEMO_END;
    }
  }
  return 0;
}

s16 OldResidential_FreeUpdate(StageRun* p) { return OldResidential_MissionUpdate(p); }
