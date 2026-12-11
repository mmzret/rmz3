#include "global.h"
#include "stage/missile_factory.h"
#include "stagerun.h"
#include "world.h"

// gStageRun.checkpoint
enum MissileFactoryCheckpoint {
  MFCP_LOADING,        // ステージ読み込み中
  MFCP_MISSION_START,  // ミッション開始の演出中
  MFCP_START,          // スタート地点
  MFCP_LAUNCH,         // ミサイル発射の演出中
  MFCP_AFTER_LAUNCH,   // ミサイル発射の後
  MFCP_GUARDER_ROOM,   // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  MFCP_BOSS,           // ボス戦の始まりの演出中
  MFCP_BOSS_CLEARED,   // ボスを倒した後の演出中
  MFCP_END,            // 最後のスクリプトを流した後, すぐにランを終える
};

// gStageRun.stageEventPhase
enum MissileFactoryEventPhase {
  MFPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  MFPHASE_MISSION_START,       // ミッション開始の演出が終わったら, チェックポイントを MFCP_START にする
  MFPHASE_TO_LAUNCH,           // ミサイル発射の場所まで
  MFPHASE_LAUNCH,              // ミサイル発射の演出を流す
  MFPHASE_LAUNCH_END,          // ミサイル発射の演出が終わったら, チェックポイントを MFCP_AFTER_LAUNCH にする
  MFPHASE_TO_QUAKE,            // 揺れの演出の場所まで左へ戻る
  MFPHASE_QUAKE,               // 揺れの演出を流す
  MFPHASE_FALL,                // 下へ落ちるのを待ち, 落ちたらカメラの追い方と範囲を変える
  MFPHASE_AFTER_FALL,          // 落ちた先, 先へ進んだらカメラの左端を固める
  MFPHASE_TO_AREA1,            // 区画 1 まで
  MFPHASE_AREA1,               // 区画 1, 抜けたら gWorld.state[1] を 0 に戻す
  MFPHASE_TO_AREA2,            // 区画 2 まで
  MFPHASE_AREA2,               // 区画 2, 抜けたら gWorld.state[1] を 0 に戻す
  MFPHASE_TO_AREA3,            // 区画 3 まで
  MFPHASE_AREA3,               // 区画 3, 抜けたら gWorld.state[1] を 0 に戻す
  MFPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  MFPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  MFPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  MFPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを MFCP_GUARDER_ROOM にする
  MFPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  MFPHASE_BOSS_CLEARED,        // ボスを倒した後の演出が終わったら, 最後のスクリプトを流してランを終える
  MFPHASE_END,                 // ランを終えた
};

// ミッションで来たミサイル工場の進行, ミサイル発射と揺れの演出を流し, 落ちた先では区画ごとにカメラの左端を固めながら進ませ, ボスを倒したらクリアのスクリプトを流してランを終える
s16 MissileFactory_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == MFPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    if (gStageRun.checkpoint == MFCP_LOADING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][0]);
      StageRun_SetCheckpoint(MFCP_MISSION_START);
      p->stageEventPhase = MFPHASE_MISSION_START;
    } else if (gStageRun.checkpoint == MFCP_MISSION_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][1]);
      StageRun_SetCheckpoint(MFCP_START);
      p->stageEventPhase = MFPHASE_TO_LAUNCH;
    } else if (gStageRun.checkpoint == MFCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][2]);
      p->stageEventPhase = MFPHASE_TO_LAUNCH;
    } else if (gStageRun.checkpoint == MFCP_LAUNCH) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][4]);
      StageRun_SetCheckpoint(MFCP_AFTER_LAUNCH);
      p->stageEventPhase = MFPHASE_TO_QUAKE;
    } else if (gStageRun.checkpoint == MFCP_AFTER_LAUNCH) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][5]);
      p->stageEventPhase = MFPHASE_TO_QUAKE;
    } else if (gStageRun.checkpoint == MFCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][7]);
      p->stageEventPhase = MFPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == MFCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][10]);
      p->stageEventPhase = MFPHASE_BOSS_START;
    } else if (gStageRun.checkpoint == MFCP_BOSS_CLEARED) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][12]);
      p->stageEventPhase = MFPHASE_BOSS_CLEARED;
    } else if (gStageRun.checkpoint == MFCP_END) {
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = MFPHASE_END;
    }
  } else if (p->stageEventPhase == MFPHASE_MISSION_START) {
    StageRun_SetCheckpoint(MFCP_START);
    p->stageEventPhase = MFPHASE_TO_LAUNCH;
  } else if (p->stageEventPhase == MFPHASE_TO_LAUNCH && (z->pos.x >= PIXEL(1992)) && (z->pos.y < PIXEL(304))) {
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    p->stageEventPhase = MFPHASE_LAUNCH;
  } else if (p->stageEventPhase == MFPHASE_LAUNCH) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][3]);
    StageRun_SetCheckpoint(MFCP_LAUNCH);
    p->stageEventPhase = MFPHASE_LAUNCH_END;
  } else if (p->stageEventPhase == MFPHASE_LAUNCH_END) {
    StageRun_SetCheckpoint(MFCP_AFTER_LAUNCH);
    p->stageEventPhase = MFPHASE_TO_QUAKE;
  } else if (p->stageEventPhase == MFPHASE_TO_QUAKE && (z->pos.x <= PIXEL(4112))) {
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    p->stageEventPhase = MFPHASE_QUAKE;
  } else if (p->stageEventPhase == MFPHASE_QUAKE) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][6]);
    p->stageEventPhase = MFPHASE_FALL;
  } else if (p->stageEventPhase == MFPHASE_FALL && (z->pos.y > PIXEL(1632))) {
    Camera_SetMode(CAM, CM6);
    CAM->chaseMode = CHASE_MODE_B2;
    CAM->counter = 0;
    CAM->boundsX.max = MAX_X;
    CAM->boundsY.min = PIXEL(1568);
    p->stageEventPhase = MFPHASE_AFTER_FALL;
  } else if (p->stageEventPhase == MFPHASE_AFTER_FALL) {
    if (z->pos.x >= PIXEL(4200)) {
      *(&CAM->boundsX.min) = PIXEL(4080);
      gWorld.state[1] = 0;
      p->stageEventPhase = MFPHASE_TO_AREA1;
    }
  } else if (p->stageEventPhase == MFPHASE_TO_AREA1) {
    if (z->pos.x >= PIXEL(4688)) {
      *(&CAM->boundsX.min) = PIXEL(4568);
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      gWorld.state[1] = 1;
      p->stageEventPhase = MFPHASE_AREA1;
    }
  } else if (p->stageEventPhase == MFPHASE_AREA1) {
    gHitboxManager.sweep = 0;
    if (z->pos.x >= PIXEL(4920)) {
      *(&CAM->boundsX.min) = PIXEL(4800);
      gWorld.state[1] = 0;
      p->stageEventPhase = MFPHASE_TO_AREA2;
    }
  } else if (p->stageEventPhase == MFPHASE_TO_AREA2) {
    if (z->pos.x >= PIXEL(5408)) {
      *(&CAM->boundsX.min) = PIXEL(5288);
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      gWorld.state[1] = 2;
      p->stageEventPhase = MFPHASE_AREA2;
    }
  } else if (p->stageEventPhase == MFPHASE_AREA2) {
    gHitboxManager.sweep = 0;
    if (z->pos.x >= PIXEL(5640)) {
      *(&CAM->boundsX.min) = PIXEL(5520);
      gWorld.state[1] = 0;
      p->stageEventPhase = MFPHASE_TO_AREA3;
    }
  } else if (p->stageEventPhase == MFPHASE_TO_AREA3) {
    if (z->pos.x >= PIXEL(6128)) {
      *(&CAM->boundsX.min) = PIXEL(6008);
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      gWorld.state[1] = 3;
      p->stageEventPhase = MFPHASE_AREA3;
    }
  } else if (p->stageEventPhase == MFPHASE_AREA3) {
    gHitboxManager.sweep = 0;
    if (z->pos.x >= PIXEL(6360)) {
      *(&CAM->boundsX.min) = PIXEL(6240);
      gWorld.state[1] = 0;
      p->stageEventPhase = MFPHASE_TO_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == MFPHASE_TO_GUARDER_ROOM) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(6464)) {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(6496)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = MFPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == MFPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(6720))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][8]);
    StageRun_SetCheckpoint(MFCP_BOSS);
    p->stageEventPhase = MFPHASE_BOSS_START;
  } else if (p->stageEventPhase == MFPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(6720))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][9]);
    StageRun_SetCheckpoint(MFCP_BOSS);
    p->stageEventPhase = MFPHASE_BOSS_START;
  } else if (p->stageEventPhase == MFPHASE_BOSS_START) {
    StageRun_SetCheckpoint(MFCP_GUARDER_ROOM);
    p->stageEventPhase = MFPHASE_BOSS;
  } else if (p->stageEventPhase == MFPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][11]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    gStageRun.missionStatus |= MISSION_STAY;
    StageRun_SetResultCheckpoint(MFCP_BOSS_CLEARED);
    p->stageEventPhase = MFPHASE_BOSS_CLEARED;
  } else if (p->stageEventPhase == MFPHASE_BOSS_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][13]);
    StageRun_SetCheckpoint(MFCP_END);
    gStageRun.missionStatus &= ~MISSION_STAY;
    p->stageEventPhase = MFPHASE_END;
  }
  return 0;
}

s16 MissileFactory_FreeUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == MFPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    if (gStageRun.checkpoint == MFCP_LOADING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][14]);
      StageRun_SetCheckpoint(MFCP_MISSION_START);
      p->stageEventPhase = MFPHASE_MISSION_START;
    } else if (gStageRun.checkpoint == MFCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][2]);
      p->stageEventPhase = MFPHASE_TO_LAUNCH;
    }

  } else if (p->stageEventPhase == MFPHASE_MISSION_START) {
    StageRun_SetCheckpoint(MFCP_START);
    p->stageEventPhase = MFPHASE_TO_LAUNCH;

  } else if (p->stageEventPhase == MFPHASE_TO_LAUNCH) {
    if (z->pos.x >= PIXEL(1920)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_MISSILE_FACTORY][15]);
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = MFPHASE_LAUNCH;  // ミッション外ではミサイル発射がなく, ここでランを終える
    }
  }
  return 0;
}
