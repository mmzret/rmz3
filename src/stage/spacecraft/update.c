#include "entity.h"
#include "global.h"
#include "player.h"
#include "progress.h"
#include "quake.h"
#include "sound.h"
#include "stage/spacecraft.h"
#include "stagerun.h"
#include "vm.h"
#include "world.h"

// gStageRun.checkpoint (ミッションのとき)
enum SpacecraftCheckpoint {
  SCCP_LOADING,           // ステージ読み込み中
  SCCP_RECAP,             // あらすじの演出中
  SCCP_PROLOGUE,          // プロローグの演出中
  SCCP_START,             // スタート地点
  SCCP_OMEGA_CALL,        // オメガの呼びかけの演出中
  SCCP_AFTER_OMEGA_CALL,  // オメガの呼びかけの後
  SCCP_BOSS,              // ボス戦の始まりの演出中
  SCCP_GUARDER_ROOM,      // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  SCCP_END,               // ボスを倒した後, すぐにランを終える
};

// gStageRun.stageEventPhase (ミッションのとき)
enum SpacecraftEventPhase {
  SCPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  SCPHASE_RECAP,               // あらすじが終わったら, プロローグを流してチェックポイントを SCCP_PROLOGUE にする
  SCPHASE_PROLOGUE,            // プロローグが終わったら, 始まりのスクリプトを流してチェックポイントを SCCP_START にする
  SCPHASE_TO_OMEGA_CALL,       // オメガの呼びかけの場所まで
  SCPHASE_OMEGA_CALL,          // オメガの呼びかけの演出を流してチェックポイントを SCCP_OMEGA_CALL にする
  SCPHASE_OMEGA_CALL_END,      // オメガの呼びかけが終わったら, 当たり判定を戻してチェックポイントを SCCP_AFTER_OMEGA_CALL にする
  SCPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  SCPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  SCPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを SCCP_GUARDER_ROOM にする
  SCPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  SCPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  SCPHASE_CLEAR,               // ボスを倒した
  SCPHASE_DEMO = 20,           // デモプレイ, あらすじが終わったらプロローグを流してランを終える
  SCPHASE_DEMO_END,            // デモプレイを終えた
};

// gStageRun.checkpoint (ミッション外のとき)
enum SpacecraftFreerunCheckpoint {
  SCFCP_LOADING,   // ステージ読み込み中
  SCFCP_START,     // スタート地点
  SCFCP_MIDPOINT,  // ボス部屋の手前の中間地点
};

// gStageRun.stageEventPhase (ミッション外のとき)
enum SpacecraftFreerunEventPhase {
  SCFPHASE_INIT,             // チェックポイントに応じたスクリプトを流す
  SCFPHASE_TO_MIDPOINT,      // 中間地点まで, 着いたらカメラの左端を固めてチェックポイントを SCFCP_MIDPOINT にする
  SCFPHASE_TO_GUARDER_ROOM,  // ボス部屋の扉まで, 扉で敵を消す
  SCFPHASE_GUARDER_ROOM,     // ガーダールームの奥まで進んだら, 最後のスクリプトを流してランを終える
};

// ミッションで来た壊れた宇宙船の進行, あらすじとプロローグとオメガの呼びかけの演出を流し, ボスを倒したらクリアのスクリプトを流す, デモプレイではプロローグを流して終える
s16 Spacecraft_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  // ボス部屋のまわりでは, 宇宙船がときどき揺れる
  if (p->stageEventPhase == SCPHASE_TO_GUARDER_ROOM || p->stageEventPhase == SCPHASE_GUARDER_ROOM || p->stageEventPhase == SCPHASE_BOSS_START) {
    if ((RANDOM(gRng) & 0x7F) == 0) {
      if (!isSoundPlaying(SE_RUMBLE)) {
        PlaySound(SE_RUMBLE);
      }
      AppendQuake(4, &z->pos);
    }
  }
  if (p->stageEventPhase == SCPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][0]);
      p->stageEventPhase = SCPHASE_DEMO;
    } else if (gStageRun.checkpoint == SCCP_LOADING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][0]);
      StageRun_SetCheckpoint(SCCP_RECAP);
      p->stageEventPhase = SCPHASE_RECAP;
    } else if (gStageRun.checkpoint == SCCP_RECAP) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][1]);
      StageRun_SetCheckpoint(SCCP_PROLOGUE);
      p->stageEventPhase = SCPHASE_PROLOGUE;
    } else if (gStageRun.checkpoint == SCCP_PROLOGUE) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][2]);
      StageRun_SetCheckpoint(SCCP_START);
      p->stageEventPhase = SCPHASE_TO_OMEGA_CALL;
    } else if (gStageRun.checkpoint == SCCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][3]);
      p->stageEventPhase = SCPHASE_TO_OMEGA_CALL;
    } else if (gStageRun.checkpoint == SCCP_OMEGA_CALL) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][5]);
      p->stageEventPhase = SCPHASE_OMEGA_CALL_END;
    } else if (gStageRun.checkpoint == SCCP_AFTER_OMEGA_CALL) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][6]);
      p->stageEventPhase = SCPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == SCCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][10]);
      p->stageEventPhase = SCPHASE_BOSS_START;
    } else if (gStageRun.checkpoint == SCCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][7]);
      CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
      StageRun_SetCheckpoint(SCCP_BOSS);
      p->stageEventPhase = SCPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == SCCP_END) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][12]);
      gStageRun.missionStatus |= STOP_TIME_COUNT;
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = SCPHASE_CLEAR;
    }
  } else if (p->stageEventPhase == SCPHASE_RECAP) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][1]);
    StageRun_SetCheckpoint(SCCP_PROLOGUE);
    p->stageEventPhase = SCPHASE_PROLOGUE;
  } else if (p->stageEventPhase == SCPHASE_PROLOGUE) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][2]);
    StageRun_SetCheckpoint(SCCP_START);
    p->stageEventPhase = SCPHASE_TO_OMEGA_CALL;
  } else if (p->stageEventPhase == SCPHASE_TO_OMEGA_CALL && (z->pos.x >= PIXEL(3184))) {
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    p->stageEventPhase = SCPHASE_OMEGA_CALL;
  } else if (p->stageEventPhase == SCPHASE_OMEGA_CALL) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][4]);
    StageRun_SetCheckpoint(SCCP_OMEGA_CALL);
    p->stageEventPhase = SCPHASE_OMEGA_CALL_END;
  } else if (p->stageEventPhase == SCPHASE_OMEGA_CALL_END) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    StageRun_SetCheckpoint(SCCP_AFTER_OMEGA_CALL);
    p->stageEventPhase = SCPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == SCPHASE_TO_GUARDER_ROOM && (z->pos.y < PIXEL(320))) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(3584)) {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(3616)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = SCPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == SCPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(3808))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][8]);
    StageRun_SetCheckpoint(SCCP_BOSS);
    p->stageEventPhase = SCPHASE_BOSS_START;
  } else if (p->stageEventPhase == SCPHASE_BOSS_START) {
    StageRun_SetCheckpoint(SCCP_GUARDER_ROOM);
    p->stageEventPhase = SCPHASE_BOSS;
  } else if (p->stageEventPhase == SCPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(3840))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][9]);
    p->stageEventPhase = SCPHASE_BOSS_START;
  } else if (p->stageEventPhase == SCPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][11]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    StageRun_SetResultCheckpoint(SCCP_END);
    p->stageEventPhase = SCPHASE_CLEAR;
  } else if (p->stageEventPhase == SCPHASE_DEMO) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][1]);
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    gStageRun.missionStatus &= ~MISSION_STAY;
    p->stageEventPhase = SCPHASE_DEMO_END;
  }
  return 0;
}

// ミッション外で来た壊れた宇宙船の進行, 中間地点でカメラの左端を固め, ボス部屋の扉で敵を消してから最後のスクリプトでランを終える
s16 Spacecraft_FreeUpdate(StageRun* p) {
  Player* z = (Player*)(p->vm).actors[0].entity;
  if (p->stageEventPhase == SCFPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);

    if (gStageRun.checkpoint == SCFCP_LOADING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][13]);
      StageRun_SetCheckpoint(SCFCP_START);
      p->stageEventPhase = SCFPHASE_TO_MIDPOINT;

    } else if (gStageRun.checkpoint == SCFCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][3]);
      p->stageEventPhase = SCFPHASE_TO_MIDPOINT;

    } else if (gStageRun.checkpoint == SCFCP_MIDPOINT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][6]);
      p->stageEventPhase = SCFPHASE_TO_GUARDER_ROOM;
    }

  } else if (p->stageEventPhase == SCFPHASE_TO_MIDPOINT && (PIXEL(3480) <= z->pos.x)) {
    *(&CAM->boundsX.min) = PIXEL(3360);
    StageRun_SetCheckpoint(SCFCP_MIDPOINT);
    p->stageEventPhase = SCFPHASE_TO_GUARDER_ROOM;

  } else if (p->stageEventPhase == SCFPHASE_TO_GUARDER_ROOM && (z->pos.y < PIXEL(320))) {
    if (z->pos.x >= PIXEL(3584)) {
      gHitboxManager.sweep |= (1 << FACTION_ENEMY);
    }
    if (z->pos.x >= PIXEL(3616)) {
      gHitboxManager.sweep = 0;
      p->stageEventPhase = SCFPHASE_GUARDER_ROOM;
    }

  } else if (p->stageEventPhase == SCFPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(3840))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SPACECRAFT][14]);
    gStageRun.missionStatus &= ~MISSION_STAY;
  }
  return 0;
}
