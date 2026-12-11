#include "global.h"
#include "progress.h"
#include "score.h"
#include "stage/ocean.h"
#include "stagerun.h"
#include "world.h"

// 押さなかったボタン (FLAG_OCEAN_BTN_1〜4) の数
#define UNPRESSED_BUTTON_COUNT() (!FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_1) + !FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_2) + !FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_3) + !FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_4))

// gStageRun.checkpoint
enum OceanCheckpoint {
  OCCP_LOADING,              // ステージ読み込み中
  OCCP_BRIEFING,             // ブリーフィング中
  OCCP_START,                // スタート地点
  OCCP_CHILDRE_EVENT,        // チルドレと出会う演出中
  OCCP_AFTER_CHILDRE_EVENT,  // チルドレと出会った後
  OCCP_MIDBOSS_ROOM,         // 中ボスの部屋, 中ボス戦が始まってからのリトライもここ
  OCCP_MIDBOSS,              // 中ボス (改造パンテオンアクア) が現れる演出中
  OCCP_AFTER_MIDBOSS,        // 中ボスを倒した後
  OCCP_GUARDER_ROOM,         // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  OCCP_BOSS,                 // ボス戦の始まりの演出中
};

// gStageRun.stageEventPhase
enum OceanEventPhase {
  OCPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  OCPHASE_BRIEFING,            // ブリーフィングが終わったら, チェックポイントを OCCP_START にする
  OCPHASE_TO_CHILDRE_EVENT,    // チルドレと出会う場所まで
  OCPHASE_CHILDRE_EVENT,       // チルドレと出会う演出が終わったら, チェックポイントを OCCP_AFTER_CHILDRE_EVENT にする
  OCPHASE_TO_MIDBOSS_ROOM,     // 中ボスの部屋まで, 電脳空間ではカメラの右端を区切る
  OCPHASE_MIDBOSS_ROOM,        // 中ボスの部屋で中ボスが現れる位置まで進むのを待つ
  OCPHASE_MIDBOSS_ROOM_RETRY,  // 中ボスの部屋からのリトライ, 中ボスが現れる位置まで進むのを待つ
  OCPHASE_MIDBOSS_START,       // 中ボスが現れる演出が終わったら, チェックポイントを OCCP_MIDBOSS_ROOM にする
  OCPHASE_MIDBOSS,             // 中ボス戦, 中ボスを倒すのを待つ
  OCPHASE_MIDBOSS_CLEARED,     // 中ボスを倒した直後, 当たり判定を戻す
  OCPHASE_TO_AFTER_MIDBOSS,    // 先へ進んだらチェックポイントを OCCP_AFTER_MIDBOSS にする
  OCPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  OCPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  OCPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  OCPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを OCCP_GUARDER_ROOM にする
  OCPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  OCPHASE_CLEAR,               // ボスを倒した
  OCPHASE_DEMO = 20,           // デモプレイ, work32 のフレームが過ぎたら暗転を始める
  OCPHASE_DEMO_FADE_OUT,       // デモプレイの暗転が終わったらランを終える
  OCPHASE_DEMO_END,            // デモプレイを終えた
};

// ミッションで来た海上のハイウェイ跡地の進行, チルドレとの出会いと中ボス戦の演出を流し, ボスを倒したら押さなかったボタンの数だけミッションポイントを減らしてクリアのスクリプトを流す, デモプレイでは一定時間で暗転して終える
s16 Ocean_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == OCPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][17]);
      p->work32 = 1800;
      p->stageEventPhase = OCPHASE_DEMO;
    } else if (gStageRun.checkpoint == OCCP_LOADING) {
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_1);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_2);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_3);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_4);
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][0]);
      StageRun_SetCheckpoint(OCCP_BRIEFING);
      p->stageEventPhase = OCPHASE_BRIEFING;
    } else if (gStageRun.checkpoint == OCCP_BRIEFING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][1]);
      StageRun_SetCheckpoint(OCCP_START);
      p->stageEventPhase = OCPHASE_TO_CHILDRE_EVENT;
    } else if (gStageRun.checkpoint == OCCP_START) {
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_1);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_2);
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][2]);
      p->stageEventPhase = OCPHASE_TO_CHILDRE_EVENT;
    } else if (gStageRun.checkpoint == OCCP_CHILDRE_EVENT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][4]);
      StageRun_SetCheckpoint(OCCP_AFTER_CHILDRE_EVENT);
      p->stageEventPhase = OCPHASE_TO_MIDBOSS_ROOM;
    } else if (gStageRun.checkpoint == OCCP_AFTER_CHILDRE_EVENT) {
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_1);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_2);
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][5]);
      p->stageEventPhase = OCPHASE_TO_MIDBOSS_ROOM;
    } else if (gStageRun.checkpoint == OCCP_MIDBOSS_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][6]);
      p->stageEventPhase = OCPHASE_MIDBOSS_ROOM_RETRY;
    } else if (gStageRun.checkpoint == OCCP_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][9]);
      SET_FLAG(gRunProgress.progress.flags, FLAG_2);
      p->stageEventPhase = OCPHASE_MIDBOSS_START;
    } else if (gStageRun.checkpoint == OCCP_AFTER_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][11]);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_3);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_4);
      p->stageEventPhase = OCPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == OCCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][12]);
      p->stageEventPhase = OCPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == OCCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][15]);
      p->stageEventPhase = OCPHASE_BOSS_START;
    }
  } else if (p->stageEventPhase == OCPHASE_BRIEFING) {
    StageRun_SetCheckpoint(OCCP_START);
    p->stageEventPhase = OCPHASE_TO_CHILDRE_EVENT;
  } else if (p->stageEventPhase == OCPHASE_TO_CHILDRE_EVENT && (z->pos.x >= PIXEL(960))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][3]);
    StageRun_SetCheckpoint(OCCP_CHILDRE_EVENT);
    p->stageEventPhase = OCPHASE_CHILDRE_EVENT;
  } else if (p->stageEventPhase == OCPHASE_CHILDRE_EVENT) {
    StageRun_SetCheckpoint(OCCP_AFTER_CHILDRE_EVENT);
    p->stageEventPhase = OCPHASE_TO_MIDBOSS_ROOM;
  } else if (p->stageEventPhase == OCPHASE_TO_MIDBOSS_ROOM) {
    if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
      *(&CAM->boundsX.max) = PIXEL(6280);
    } else {
      *(&CAM->boundsX.max) = MAX_X;
    }
    if (z->pos.x >= PIXEL(6480)) {
      p->stageEventPhase = OCPHASE_MIDBOSS_ROOM;
    }
  } else if (p->stageEventPhase == OCPHASE_MIDBOSS_ROOM && (z->pos.x >= PIXEL(6736))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][7]);
    StageRun_SetCheckpoint(OCCP_MIDBOSS);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = OCPHASE_MIDBOSS_START;
  } else if (p->stageEventPhase == OCPHASE_MIDBOSS_ROOM_RETRY && (z->pos.x >= PIXEL(6736))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][8]);
    StageRun_SetCheckpoint(OCCP_MIDBOSS);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = OCPHASE_MIDBOSS_START;
  } else if (p->stageEventPhase == OCPHASE_MIDBOSS_START) {
    StageRun_SetCheckpoint(OCCP_MIDBOSS_ROOM);
    p->stageEventPhase = OCPHASE_MIDBOSS;
  } else if (p->stageEventPhase == OCPHASE_MIDBOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][10]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = OCPHASE_MIDBOSS_CLEARED;
  } else if (p->stageEventPhase == OCPHASE_MIDBOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    p->stageEventPhase = OCPHASE_TO_AFTER_MIDBOSS;
  } else if (p->stageEventPhase == OCPHASE_TO_AFTER_MIDBOSS && (z->pos.x >= PIXEL(6976))) {
    StageRun_SetCheckpoint(OCCP_AFTER_MIDBOSS);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = OCPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == OCPHASE_TO_GUARDER_ROOM) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(11024)) {
      VM_DeleteEntity(3);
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
      p->stageEventPhase = OCPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == OCPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(11280))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][13]);
    StageRun_SetCheckpoint(OCCP_BOSS);
    p->stageEventPhase = OCPHASE_BOSS_START;
  } else if (p->stageEventPhase == OCPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(11280))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][14]);
    StageRun_SetCheckpoint(OCCP_BOSS);
    p->stageEventPhase = OCPHASE_BOSS_START;
  } else if (p->stageEventPhase == OCPHASE_BOSS_START) {
    StageRun_SetCheckpoint(OCCP_GUARDER_ROOM);
    p->stageEventPhase = OCPHASE_BOSS;
  } else if (p->stageEventPhase == OCPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    // 押さなかったボタン 1 つにつき, ミッションポイントを 5 減らす
    if (gScore.missionPoint - UNPRESSED_BUTTON_COUNT() * 5 > 0) {
      gScore.missionPoint = gScore.missionPoint - UNPRESSED_BUTTON_COUNT() * 5;
    } else {
      gScore.missionPoint = 0;
    }
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][16]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    p->stageEventPhase = OCPHASE_CLEAR;
  } else if (p->stageEventPhase == OCPHASE_DEMO) {
    if (p->work32 != 0) {
      p->work32--;
    } else {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
      gStageRun.vm.transition = TRANSITION_OUT;
      p->stageEventPhase = OCPHASE_DEMO_FADE_OUT;
    }
  } else if (p->stageEventPhase == OCPHASE_DEMO_FADE_OUT) {
    if (gStageRun.vm.transition == TRANSITION_NONE) {
      gStageRun.missionStatus |= STOP_TIME_COUNT;
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = OCPHASE_DEMO_END;
    }
  }
  return 0;
}

// ミッション外で来た海上のハイウェイ跡地の進行, チルドレとの出会いを飛ばして中ボスを倒させ, ボス部屋の前で敵を消してから最後のスクリプトでランを終える
s16 Ocean_FreeUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == OCPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (gStageRun.checkpoint == OCCP_LOADING) {
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_1);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_2);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_3);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_4);
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][18]);
      StageRun_SetCheckpoint(OCCP_BRIEFING);
      p->stageEventPhase = OCPHASE_BRIEFING;
    } else if (gStageRun.checkpoint == OCCP_START) {
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_1);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_2);
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][2]);
      p->stageEventPhase = OCPHASE_TO_MIDBOSS_ROOM;
    } else if (gStageRun.checkpoint == OCCP_MIDBOSS_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][6]);
      p->stageEventPhase = OCPHASE_MIDBOSS_ROOM_RETRY;
    } else if (gStageRun.checkpoint == OCCP_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][9]);
      SET_FLAG(gRunProgress.progress.flags, FLAG_2);
      p->stageEventPhase = OCPHASE_MIDBOSS_START;
    } else if (gStageRun.checkpoint == OCCP_AFTER_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][11]);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_3);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_4);
      p->stageEventPhase = OCPHASE_TO_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == OCPHASE_BRIEFING) {
    StageRun_SetCheckpoint(OCCP_START);
    p->stageEventPhase = OCPHASE_TO_MIDBOSS_ROOM;
  } else if (p->stageEventPhase == OCPHASE_TO_MIDBOSS_ROOM) {
    if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
      *(&CAM->boundsX.max) = PIXEL(6280);
    } else {
      *(&CAM->boundsX.max) = MAX_X;
    }
    if (z->pos.x >= PIXEL(6480)) {
      p->stageEventPhase = OCPHASE_MIDBOSS_ROOM_RETRY;
    }
  } else if (p->stageEventPhase == OCPHASE_MIDBOSS_ROOM_RETRY && (z->pos.x >= PIXEL(6736))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][8]);
    StageRun_SetCheckpoint(OCCP_MIDBOSS);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = OCPHASE_MIDBOSS_START;
  } else if (p->stageEventPhase == OCPHASE_MIDBOSS_START) {
    StageRun_SetCheckpoint(OCCP_MIDBOSS_ROOM);
    p->stageEventPhase = OCPHASE_MIDBOSS;
  } else if (p->stageEventPhase == OCPHASE_MIDBOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][10]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = OCPHASE_MIDBOSS_CLEARED;
  } else if (p->stageEventPhase == OCPHASE_MIDBOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    p->stageEventPhase = OCPHASE_TO_AFTER_MIDBOSS;
  } else if (p->stageEventPhase == OCPHASE_TO_AFTER_MIDBOSS && (z->pos.x >= PIXEL(6976))) {
    StageRun_SetCheckpoint(OCCP_AFTER_MIDBOSS);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    p->stageEventPhase = OCPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == OCPHASE_TO_GUARDER_ROOM) {
    if (z->pos.x >= PIXEL(11024)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      p->stageEventPhase = OCPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == OCPHASE_GUARDER_ROOM) {
    if (z->pos.x >= PIXEL(11280)) {
      gHitboxManager.sweep = 0;
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_OCEAN][19]);
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = OCPHASE_GUARDER_ROOM_RETRY;  // ミッション外ではボス戦がなく, ここでランを終える
    }
  }
  return 0;
}
