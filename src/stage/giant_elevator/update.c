#include "enemy.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "stage/giant_elevator.h"
#include "stagerun.h"
#include "world.h"

struct Cattatank* CreateCattatank(const Coords32*, u8);
struct Shotloid* CreateShotloidInElevator(s32, s32, bool8);
struct PantheonFist* CreatePantheonFistInElevator(s32, s32, bool8);
Solid* CreateGiantElevatorPlatform(u8);

// sGiantElevatorEnemyRush1/2 の [0], 雑魚を出す側 (sGiantElevatorEnemyRushCoords の idx)
enum GiantElevatorEnemySide {
  GE_ENEMY_LEFT,   // 左
  GE_ENEMY_RIGHT,  // 右
};

// sGiantElevatorEnemyRush1/2 の [1], 雑魚の種類
enum GiantElevatorEnemyKind {
  GE_ENEMY_CATTATANK,      // キャタタンク
  GE_ENEMY_SHOTLOID,       // ショットロイド
  GE_ENEMY_PANTHEON_FIST,  // パンテオンフィスト
};

// sGiantElevatorEnemyRush1/2 の [3], 次の行をどう扱うか
enum GiantElevatorEnemyLink {
  GE_ENEMY_WAIT_CLEAR = 0,   // 1 回分の終わり, 出した雑魚を全部倒すまで待つ
  GE_ENEMY_NEXT = 1,         // 続けて次の行を出す
  GE_ENEMY_RUSH_END = 0xFF,  // 表の終わり
};

// エレベーターで 1 回目に襲ってくる雑魚の並び
// 1 行が雑魚 1 体, {出す側, 種類, 次を出すまでの待ちフレーム, 次の行の扱い}
// clang-format off
const u8 sGiantElevatorEnemyRush1[19][4] = {
  {GE_ENEMY_LEFT,  GE_ENEMY_CATTATANK, 0,  GE_ENEMY_WAIT_CLEAR},
  {GE_ENEMY_RIGHT, GE_ENEMY_CATTATANK, 0,  GE_ENEMY_WAIT_CLEAR},
  {GE_ENEMY_LEFT,  GE_ENEMY_CATTATANK, 0,  GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_CATTATANK, 60, GE_ENEMY_WAIT_CLEAR},
  {GE_ENEMY_LEFT,  GE_ENEMY_SHOTLOID,  0,  GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,  30, GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_SHOTLOID,  30, GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,  30, GE_ENEMY_WAIT_CLEAR},
  {GE_ENEMY_LEFT,  GE_ENEMY_CATTATANK, 0,  GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_CATTATANK, 0,  GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_SHOTLOID,  60, GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,  0,  GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_SHOTLOID,  0,  GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,  0,  GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_CATTATANK, 0,  GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_CATTATANK, 0,  GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_SHOTLOID,  0,  GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,  0,  GE_ENEMY_WAIT_CLEAR},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,  0,  GE_ENEMY_RUSH_END},
};  // 0x0834CEE4
// clang-format on

// エレベーターで 2 回目に襲ってくる雑魚の並び, 書式は sGiantElevatorEnemyRush1 と同じ
// clang-format off
const u8 sGiantElevatorEnemyRush2[33][4] = {
  {GE_ENEMY_LEFT,  GE_ENEMY_SHOTLOID,      0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,      0,   GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_CATTATANK,     30,  GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_CATTATANK,     0,   GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_SHOTLOID,      0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,      0,   GE_ENEMY_WAIT_CLEAR},
  {GE_ENEMY_RIGHT, GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_PANTHEON_FIST, 60,  GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_PANTHEON_FIST, 120, GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_PANTHEON_FIST, 60,  GE_ENEMY_WAIT_CLEAR},
  {GE_ENEMY_LEFT,  GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_SHOTLOID,      60,  GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,      0,   GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_CATTATANK,     0,   GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_CATTATANK,     0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_WAIT_CLEAR},
  {GE_ENEMY_LEFT,  GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_CATTATANK,     0,   GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_PANTHEON_FIST, 30,  GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,      30,  GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_CATTATANK,     0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_CATTATANK,     0,   GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_SHOTLOID,      0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,      0,   GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_NEXT},
  {GE_ENEMY_LEFT,  GE_ENEMY_CATTATANK,     0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_NEXT},
  {GE_ENEMY_RIGHT, GE_ENEMY_PANTHEON_FIST, 0,   GE_ENEMY_WAIT_CLEAR},
  {GE_ENEMY_RIGHT, GE_ENEMY_SHOTLOID,      0,   GE_ENEMY_RUSH_END},
};  // 0x0834CF30
// clang-format on

const Coords32 sGiantElevatorEnemyRushCoords[2] = {
    {PIXEL(3696), PIXEL(1712)},
    {PIXEL(3984), PIXEL(1712)},
};  // 0x0834CFB4

// バイル研究所のボスラッシュで, 扉の先のボス (WeilLaboBossRushSubPhase - 1) を倒したことを表すフラグ
const u16 gBossRushFlags[8] = {
    FLAG_BOSS_RUSH_0,
    FLAG_BOSS_RUSH_1,
    FLAG_BOSS_RUSH_2,
    FLAG_BOSS_RUSH_3,
    FLAG_BOSS_RUSH_4,
    FLAG_BOSS_RUSH_5,
    FLAG_BOSS_RUSH_6,
    FLAG_BOSS_RUSH_7,
};  // 0x0834CFC4

// gStageRun.checkpoint
enum GiantElevatorCheckpoint {
  GECP_LOADING,          // ステージ読み込み中
  GECP_MISSION_START,    // ミッション開始の演出中
  GECP_START,            // スタート地点
  GECP_BEFORE_ELEVATOR,  // エレベーター前
  GECP_AFTER_ELEVATOR,   // エレベーターを降りた先
  GECP_GUARDER_ROOM,     // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  GECP_BOSS,             // ボス戦の始まりの演出中
};

// gStageRun.stageEventPhase
enum GiantElevatorEventPhase {
  GEPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  GEPHASE_MISSION_START,       // ミッション開始の演出が終わったら, チェックポイントを GECP_START にする
  GEPHASE_TO_ELEVATOR,         // エレベーターまで, ゼロのいる場所に合わせてカメラの範囲を区切る
  GEPHASE_ELEVATOR,            // エレベーター, gWorld.state[0] に合わせて雑魚を 2 回襲わせる
  GEPHASE_AFTER_ELEVATOR,      // エレベーターを降りてから, 先へ進んだらチェックポイントを GECP_AFTER_ELEVATOR にする
  GEPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  GEPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  GEPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  GEPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを GECP_GUARDER_ROOM にする
  GEPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
};

// ミッションで来た巨大エレベーターの進行, ゼロのいる場所に合わせてカメラの範囲を区切り, エレベーターで雑魚を 2 回襲わせ, ボスを倒したらクリアのスクリプトを流す
s16 GiantElevator_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == GEPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    if (gStageRun.checkpoint == GECP_LOADING) {
      if (IS_MISSION) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][0]);
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][13]);
      }
      StageRun_SetCheckpoint(GECP_MISSION_START);
      p->stageEventPhase = GEPHASE_MISSION_START;
    } else if (gStageRun.checkpoint == GECP_MISSION_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][1]);
      StageRun_SetCheckpoint(GECP_START);
      p->stageEventPhase = GEPHASE_TO_ELEVATOR;
    } else if (gStageRun.checkpoint == GECP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][2]);
      p->stageEventPhase = GEPHASE_TO_ELEVATOR;
    } else if (gStageRun.checkpoint == GECP_BEFORE_ELEVATOR) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][3]);
      p->stageEventPhase = GEPHASE_ELEVATOR;
    } else if (gStageRun.checkpoint == GECP_AFTER_ELEVATOR) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][7]);
      p->stageEventPhase = GEPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == GECP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][8]);
      p->stageEventPhase = GEPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == GECP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][11]);
      p->stageEventPhase = GEPHASE_BOSS_START;
    }
  } else if (p->stageEventPhase == GEPHASE_MISSION_START) {
    StageRun_SetCheckpoint(GECP_START);
    p->stageEventPhase = GEPHASE_TO_ELEVATOR;
  } else if (p->stageEventPhase == GEPHASE_TO_ELEVATOR) {
    // ゼロのいる場所に合わせて, カメラが動ける範囲を区切る
    if (z->pos.x < PIXEL(1312)) {
      if (z->pos.y > PIXEL(416)) {
        if (z->pos.x < PIXEL(960)) {
          *(&CAM->boundsX.max) = PIXEL(960);
        } else {
          *(&CAM->boundsX.min) = PIXEL(960);
        }
      } else {
        *(&CAM->boundsX.min) = 0;
        *(&CAM->boundsX.max) = MAX_X;
      }
    } else if (z->pos.x < PIXEL(1712)) {
      if (z->pos.y > PIXEL(448)) {
        if (z->pos.x < PIXEL(1568)) {
          *(&CAM->boundsX.max) = PIXEL(1568);
        } else {
          *(&CAM->boundsX.min) = PIXEL(1568);
        }
      } else {
        *(&CAM->boundsX.min) = 0;
        *(&CAM->boundsX.max) = MAX_X;
      }
    } else if (z->pos.x < PIXEL(2096)) {
      if (z->pos.y > PIXEL(448)) {
        if (z->pos.x < PIXEL(1968)) {
          *(&CAM->boundsX.max) = PIXEL(1968);
        } else {
          *(&CAM->boundsX.min) = PIXEL(1968);
        }
      } else {
        *(&CAM->boundsX.min) = 0;
        *(&CAM->boundsX.max) = MAX_X;
      }
    } else if (z->pos.x < PIXEL(2880)) {
      if ((z->pos.y > PIXEL(432)) && (z->pos.y < PIXEL(800))) {
        if (z->pos.x < PIXEL(2736)) {
          *(&CAM->boundsX.max) = PIXEL(2736);
        } else {
          *(&CAM->boundsX.min) = PIXEL(2736);
        }
      } else {
        *(&CAM->boundsX.min) = 0;
        *(&CAM->boundsX.max) = MAX_X;
      }
    }
    if (z->pos.x >= PIXEL(3360)) {
      StageRun_SetCheckpoint(GECP_BEFORE_ELEVATOR);
      p->stageEventPhase = GEPHASE_ELEVATOR;
    }
  } else if (p->stageEventPhase == GEPHASE_ELEVATOR) {
    // エレベーター
    switch (gWorld.state[0]) {
      case 0: {
        if (z->pos.x >= PIXEL(3744)) {
          *(&CAM->boundsX.min) = PIXEL(3632);
          *(&CAM->boundsX.max) = PIXEL(4048);
          gWorld.state[0]++;
          p->stageEventSubPhase = 0;
        }
        break;
      }
      case 4: {
        switch (p->stageEventSubPhase) {
          case 0: {
            CreateGiantElevatorPlatform(0);
            CreateGiantElevatorPlatform(1);
            p->data = 60;
            p->stageEventSubPhase++;
            FALLTHROUGH;
          }
          case 1: {
            if (p->data != 0) {
              p->data--;
              break;
            }
            p->data = 0;
            p->work32 = 0;
            p->stageEventSubPhase++;
            FALLTHROUGH;
          }
          case 2: {
            if (p->data != 0) {
              p->data--;
              break;
            }
            do {
              if (gEnemyHeaderPtr->length - gEnemyHeaderPtr->remaining > 3) return 0;
              if (sGiantElevatorEnemyRush1[p->work32][1] == GE_ENEMY_CATTATANK) {
                CreateCattatank(&sGiantElevatorEnemyRushCoords[sGiantElevatorEnemyRush1[p->work32][0]], sGiantElevatorEnemyRush1[p->work32][0]);
              } else if (sGiantElevatorEnemyRush1[p->work32][1] == GE_ENEMY_SHOTLOID) {
                CreateShotloidInElevator(sGiantElevatorEnemyRushCoords[sGiantElevatorEnemyRush1[p->work32][0]].x, sGiantElevatorEnemyRushCoords[sGiantElevatorEnemyRush1[p->work32][0]].y, sGiantElevatorEnemyRush1[p->work32][0]);
              } else {
                CreatePantheonFistInElevator(sGiantElevatorEnemyRushCoords[sGiantElevatorEnemyRush1[p->work32][0]].x, sGiantElevatorEnemyRushCoords[sGiantElevatorEnemyRush1[p->work32][0]].y, sGiantElevatorEnemyRush1[p->work32][0]);
              }
              p->work32++;
              p->data = sGiantElevatorEnemyRush1[p->work32 - 1][2];
            } while ((p->data == 0) && (sGiantElevatorEnemyRush1[p->work32 - 1][3] != GE_ENEMY_WAIT_CLEAR));
            if (sGiantElevatorEnemyRush1[p->work32 - 1][3] == GE_ENEMY_WAIT_CLEAR) p->stageEventSubPhase++;
            break;
          }
          case 3: {
            if (gEnemyHeaderPtr->remaining >= gEnemyHeaderPtr->length) {
              if (sGiantElevatorEnemyRush1[p->work32][3] != GE_ENEMY_RUSH_END) {
                p->stageEventSubPhase = 2;
              } else {
                p->stageEventSubPhase = 0;
                gWorld.state[0]++;
              }
            }
            break;
          }
        }
        break;
      }
      case 6: {
        switch (p->stageEventSubPhase) {
          case 0: {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][4]);
            p->stageEventSubPhase++;
            FALLTHROUGH;
          }
          case 1: {
            if (gStageRun.missionStatus & MISSION_SUCCESS) {
              gHitboxManager.disabled |= HITBOXMAN_DISABLED;
              gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
              VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][5]);
              gStageRun.missionStatus &= ~MISSION_SUCCESS;
              gStageRun.vm.active &= ~VM_FLAG1;
              gStageRun.missionStatus |= MISSION_STAY;
              p->stageEventSubPhase++;
            }
            break;
          }
          case 2: {
            gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
            gHitboxManager.sweep = 0;
            p->stageEventSubPhase = 0;
            gWorld.state[0]++;
            break;
          }
        }
        break;
      }
      case 8: {
        switch (p->stageEventSubPhase) {
          case 0: {
            p->data = 60;
            p->stageEventSubPhase++;
            FALLTHROUGH;
          }
          case 1: {
            if (p->data != 0) {
              p->data--;
              break;
            }
            p->data = 0;
            p->work32 = 0;
            p->stageEventSubPhase++;
            FALLTHROUGH;
          }
          case 2: {
            if (p->data != 0) {
              p->data--;
              break;
            }
            do {
              if (gEnemyHeaderPtr->length - gEnemyHeaderPtr->remaining > 3) return 0;
              if (sGiantElevatorEnemyRush2[p->work32][1] == GE_ENEMY_CATTATANK) {
                CreateCattatank(&sGiantElevatorEnemyRushCoords[sGiantElevatorEnemyRush2[p->work32][0]], sGiantElevatorEnemyRush2[p->work32][0]);
              } else if (sGiantElevatorEnemyRush2[p->work32][1] == GE_ENEMY_SHOTLOID) {
                CreateShotloidInElevator(sGiantElevatorEnemyRushCoords[sGiantElevatorEnemyRush2[p->work32][0]].x, sGiantElevatorEnemyRushCoords[sGiantElevatorEnemyRush2[p->work32][0]].y, sGiantElevatorEnemyRush2[p->work32][0]);
              } else {
                CreatePantheonFistInElevator(sGiantElevatorEnemyRushCoords[sGiantElevatorEnemyRush2[p->work32][0]].x, sGiantElevatorEnemyRushCoords[sGiantElevatorEnemyRush2[p->work32][0]].y, sGiantElevatorEnemyRush2[p->work32][0]);
              }
              p->work32++;
              p->data = sGiantElevatorEnemyRush2[p->work32 - 1][2];
            } while ((p->data == 0) && (sGiantElevatorEnemyRush2[p->work32 - 1][3] != GE_ENEMY_WAIT_CLEAR));
            if (sGiantElevatorEnemyRush2[p->work32 - 1][3] == GE_ENEMY_WAIT_CLEAR) p->stageEventSubPhase++;
            break;
          }
          case 3: {
            if (gEnemyHeaderPtr->remaining >= gEnemyHeaderPtr->length) {
              if (sGiantElevatorEnemyRush2[p->work32][3] != GE_ENEMY_RUSH_END) {
                p->stageEventSubPhase = 2;
              } else {
                VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][6]);
                p->stageEventSubPhase++;
              }
            }
            break;
          }
          case 4: {
            break;
          }
        }
        break;
      }
      case 11: {
        p->stageEventPhase = GEPHASE_AFTER_ELEVATOR;
        break;
      }
    }
  } else if (p->stageEventPhase == GEPHASE_AFTER_ELEVATOR) {
    if (z->pos.x >= PIXEL(4080)) {
      StageRun_SetCheckpoint(GECP_AFTER_ELEVATOR);
      p->stageEventSubPhase = 0;
      p->stageEventPhase = GEPHASE_TO_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == GEPHASE_TO_GUARDER_ROOM) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(4784)) {
      if (IS_MISSION) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
      } else {
        gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
        p->stageEventPhase = GEPHASE_GUARDER_ROOM;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(4816)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = GEPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == GEPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(5040))) {
    gHitboxManager.sweep = 0;
    if (IS_MISSION) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][9]);
    } else {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][14]);
      gStageRun.missionStatus &= ~MISSION_STAY;
    }
    StageRun_SetCheckpoint(GECP_BOSS);
    p->stageEventPhase = GEPHASE_BOSS_START;
  } else if (p->stageEventPhase == GEPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(5040))) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][10]);
    StageRun_SetCheckpoint(GECP_BOSS);
    p->stageEventPhase = GEPHASE_BOSS_START;
  } else if (p->stageEventPhase == GEPHASE_BOSS_START) {
    StageRun_SetCheckpoint(GECP_GUARDER_ROOM);
    p->stageEventPhase = GEPHASE_BOSS;
  } else if (p->stageEventPhase == GEPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_GIANT_ELEVATOR][12]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    p->stageEventPhase = GEPHASE_GUARDER_ROOM;  // GEPHASE_BOSS の次ではなく GEPHASE_GUARDER_ROOM に戻している (原典のまま)
  }
  return 0;
}

s16 GiantElevator_FreeUpdate(StageRun* p) { return GiantElevator_MissionUpdate(p); }
