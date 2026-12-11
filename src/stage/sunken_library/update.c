#include "game.h"
#include "global.h"
#include "msg_window.h"
#include "progress.h"
#include "score.h"
#include "stage/sunken_library.h"
#include "stagerun.h"
#include "world.h"

static const Coords32 sSunkenLibInnerRooms[8];
static const Coords32 sSunkenLibOuterRooms[16];
extern const DiskIDu8 gSunkenDataFileIdxs[4];
extern const MsgID gSunkenDataMsgIDs[4];
extern const MsgID gSunkenDataFileMsgIDs[4];
extern const MsgID gSunkenDataAnalyzeMsgIDs[4];
extern const s32 gSunkenLibBossTriggerX[4];
static void SunkenLibrary_CalcDiskRoom(StageRun*);

// gStageRun.checkpoint
enum SunkenLibCheckpoint {
  SLCP_LOADING,          // ステージ読み込み中
  SLCP_BRIEFING,         // ブリーフィング
  SLCP_START,            // スタートポイント
  SLCP_DATA_ROOM,        // データルーム
  SLCP_DATA_ROOM_RETRY,  // データルーム (リトライ時用？)
  SLCP_GUARDER_ROOM,     // ボス部屋ガーダールーム
  SLCP_BOSS,             // ボス戦
};

// gStageRun.stageEventPhase
enum SunkenLibEventPhase {
  SLPHASE_INIT,               // チェックポイントに応じた初期化処理
  SLPHASE_BRIEFING,           // ブリーフィング中
  SLPHASE_TO_SEARCH_ROOM,     // ミッション開始後から検索ルームまで, データのある部屋を決める乱数シードは毎フレーム変わり, 次のフェーズに移る直前に 1 度だけ部屋を決める
  SLPHASE_SEARCH_ROOM_ENTER,  // 検索ルームに入った直後
  SLPHASE_SEARCH_ROOM,        // 検索ルーム以降, 3D ドアの先の部屋でデータを拾うのを待つ
  SLPHASE_GUARDER_ROOM,       // ガーダールームからのリトライ, 最後のデータの部屋でボス戦の位置まで進むのを待つ
  SLPHASE_BOSS_START,         // ボス戦のスクリプトを流した直後
  SLPHASE_BOSS,               // ボス戦, ボスを倒すのを待つ
  SLPHASE_CLEAR,              // ボスを倒した
};

// ミッションで来た水没した図書館の進行, 検索ルームの 3D ドアの先で 4 つのデータを集めさせ, 最後のデータの部屋でボス戦を始め, ボスを倒したらクリアのスクリプトを流す
// データ検索処理は 080F2620 で行われる
s16 SunkenLibrary_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == SLPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (gStageRun.checkpoint == SLCP_LOADING) {
      if (!FLAG(gRunProgress.progress.flags, IS_FREERUN)) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][0]);
        LOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_FILE_D));
        LOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_FILE_K));
        LOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_FILE_J));
        LOCK_DISK(gStageDiskManager.disk, DISK_ID(DISK_FILE_L));
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][24]);
      }
      StageRun_SetCheckpoint(SLCP_BRIEFING);
      p->data = 0;
      p->stageEventPhase = SLPHASE_BRIEFING;
    } else if (gStageRun.checkpoint == SLCP_BRIEFING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][1]);
      StageRun_SetCheckpoint(SLCP_START);
      p->stageEventPhase = SLPHASE_TO_SEARCH_ROOM;
    } else if (gStageRun.checkpoint == SLCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][2]);
      p->stageEventPhase = SLPHASE_TO_SEARCH_ROOM;
    } else if (gStageRun.checkpoint == SLCP_DATA_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][4]);
      p->stageEventPhase = SLPHASE_SEARCH_ROOM_ENTER;
    } else if (gStageRun.checkpoint == SLCP_DATA_ROOM_RETRY) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][5]);
      p->stageEventPhase = SLPHASE_SEARCH_ROOM;
    } else if (gStageRun.checkpoint == SLCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][7 + p->work32]);
      p->stageEventPhase = SLPHASE_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == SLCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][19 + p->work32]);
      SET_FLAG(gRunProgress.progress.flags, FLAG_2);
      p->stageEventPhase = SLPHASE_BOSS_START;
    }
  } else if (p->stageEventPhase == SLPHASE_BRIEFING) {
    StageRun_SetCheckpoint(SLCP_START);
    p->stageEventPhase = SLPHASE_TO_SEARCH_ROOM;
  } else if (p->stageEventPhase == SLPHASE_TO_SEARCH_ROOM) {
    gStageRun.stage.sunkenLib.rng = LCG(gStageRun.stage.sunkenLib.rng);
    if (z->pos.x > PIXEL(5280)) {
      if (!FLAG(gRunProgress.progress.flags, IS_FREERUN)) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][3]);
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][25]);
        gStageRun.missionStatus &= ~MISSION_STAY;
      }
      SunkenLibrary_CalcDiskRoom(p);
      StageRun_SetCheckpoint(SLCP_DATA_ROOM);
      p->stageEventPhase = SLPHASE_SEARCH_ROOM_ENTER;
    }
  } else if (p->stageEventPhase == SLPHASE_SEARCH_ROOM_ENTER) {
    StageRun_SetCheckpoint(SLCP_DATA_ROOM_RETRY);
    p->stageEventPhase = SLPHASE_SEARCH_ROOM;
  } else if (p->stageEventPhase == SLPHASE_SEARCH_ROOM) {
    s16 i;
    if ((z->pos.x >= PIXEL(5376)) && (z->pos.x < PIXEL(5424)) && (z->pos.y < PIXEL(480))) {
      if ((!IS_MSG_OPEN()) && (gGameState.mode[2] == 0)) {
        MsgWin_ShowChoice(0xF02);
      }
    } else if ((z->pos.x >= PIXEL(5280)) && (z->pos.x < PIXEL(5520)) && (z->pos.y < PIXEL(480))) {
      if (IS_MSG_OPEN()) {
        MSG->flags |= MSG_FLAG_TERMINATE;
      }
    }
    if ((z->pos.y >= PIXEL(960)) && (z->pos.x <= PIXEL(2880))) {
      for (i = 0; i < 4; i++) {
        if (!(p->data & (1 << i))) {
          if (IS_DISK_UNLOCKED(gStageDiskManager.disk, gSunkenDataFileIdxs[i])) break;
        }
      }
      if (p->data == 0xF) {
        SET_FLAG(gRunProgress.progress.flags, FLAG_2);
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][11 + p->work32]);
        StageRun_SetCheckpoint(SLCP_BOSS);
        p->stageEventPhase = SLPHASE_BOSS_START;
      } else if (i <= 3) {
        p->data |= (1 << i);
        p->work32 = i;
        MsgWin_Show(gSunkenDataMsgIDs[i], 90);
        (p->vm).pendingMsgIDs[0] = gSunkenDataFileMsgIDs[i];
        (p->vm).pendingMsgIDs[1] = gSunkenDataAnalyzeMsgIDs[i];
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][6]);
      }
    }
  } else if (p->stageEventPhase == SLPHASE_GUARDER_ROOM && (z->pos.x >= gSunkenLibBossTriggerX[p->work32])) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][15 + p->work32]);
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    StageRun_SetCheckpoint(SLCP_BOSS);
    p->stageEventPhase = SLPHASE_BOSS_START;
  } else {
    switch (p->stageEventPhase) {
      case SLPHASE_BOSS: {
        if (gStageRun.missionStatus & MISSION_SUCCESS) {
          gHitboxManager.disabled |= HITBOXMAN_DISABLED;
          gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
          VM_SetScript(&gStageRun.vm, gStageScriptList[ST_SUNKEN_LIBRARY][23]);
          gStageRun.missionStatus &= ~MISSION_SUCCESS;
          gStageRun.vm.active &= ~VM_FLAG1;
          gStageRun.missionStatus |= STOP_TIME_COUNT;
          p->stageEventPhase = SLPHASE_CLEAR;
        }
        break;
      }
      case SLPHASE_BOSS_START: {
        StageRun_SetCheckpoint(SLCP_GUARDER_ROOM);
        p->stageEventPhase = SLPHASE_BOSS;
        break;
      }
    }
  }
  return 0;
}

s16 SunkenLibrary_FreeUpdate(StageRun* p) { return SunkenLibrary_MissionUpdate(p); }

// 0x0801F6DC
// idx 番目の部屋の座標を返す, idx 0..7 は内側の 8 部屋, 8..23 は外周の 16 部屋を並べ替えた順で引く
Coords32* SunkenLibrary_GetRoomCoord(u8 idx) {
  if (idx < 8) {
    return (Coords32*)&sSunkenLibInnerRooms[*(gStageRun.stage.sunkenLib.diskRoomIdxs + idx)];
  }
  return (Coords32*)&sSunkenLibOuterRooms[*(gStageRun.stage.sunkenLib.diskRoomIdxs + idx) - 8];
}

static const Coords32 sSunkenLibDoorDestinations[8];
Coords32* SunkenLibrary_GetRoomCoord(u8 idx);

// 3D ドアから入った先のワープ先を返す, 入った座標の部屋がデータのある部屋ならその部屋へ, そうでなければ外れの部屋へ送ってミッションポイントを 2 減らし, 入った座標を戻り先として覚えておく
Coords32* SunkenLibrary_GetDoorDestination(Coords32* c) {
  s32 i;
  Coords32* room;
  for (i = 0; i < 24; i++) {
    room = SunkenLibrary_GetRoomCoord(i);
    if (!(((room->x - c->x) >= -PIXEL(24)) && ((room->x - c->x) < PIXEL(24)))) continue;
    if (!(((room->y - c->y) >= -PIXEL(16)) && ((room->y - c->y) < PIXEL(16)))) continue;
    break;
  }
  if (i == 24) {
    i = 4;
  }
  if (i > 3) {
    i = ((i - 4) & 3) + 4;
    if (gScore.missionPoint - 2 > 0) {
      gScore.missionPoint -= 2;
    } else {
      gScore.missionPoint = 0;
    }
  }
  (&gStageRun.stage.sunkenLib.doorReturnCoord)->x = c->x;
  (&gStageRun.stage.sunkenLib.doorReturnCoord)->y = c->y;
  return (Coords32*)&sSunkenLibDoorDestinations[i];
}

// 3D ドアで部屋から出るときの戻り先 (入ったときに覚えた座標)
Coords32* SunkenLibrary_GetReturnCoord(Coords32* _) { return &gStageRun.stage.sunkenLib.doorReturnCoord; }

// データのある部屋を決める, 内側の 8 部屋と外周の 16 部屋をそれぞれ乱数で並べ替える
// 残差は入れ替えのループで定数をレジスタに置くかどうか (原典はループ 1 で & 7 の 7 を毎回作り, ループ 2 は gStageRun を基底に添字を gStageRun + 乱数 + 412 で作る)
// Tier A-C は試済 (初期化を昇順にすると逆向きのループで一致, SWAP マクロ, 添字を局所変数で受ける, % 8 / % 16), 未: Tier C の残り
NON_MATCH static void SunkenLibrary_CalcDiskRoom(StageRun* p) {
#ifdef NONMATCHING_C
  s32 i;
  for (i = 0; i < 24; i++) {
    gStageRun.stage.sunkenLib.diskRoomIdxs[i] = i;
  }
  for (i = 0; i < 32; i++) {
    u8* a = &gStageRun.stage.sunkenLib.diskRoomIdxs[RANDOM(gStageRun.stage.sunkenLib.rng) & 7];
    u8 tmp = *a;
    *a = gStageRun.stage.sunkenLib.diskRoomIdxs[0];
    gStageRun.stage.sunkenLib.diskRoomIdxs[0] = tmp;
  }
  for (i = 0; i < 32; i++) {
    u8* a = &gStageRun.stage.sunkenLib.diskRoomIdxs[8 + (RANDOM(gStageRun.stage.sunkenLib.rng) & 15)];
    u8 tmp = *a;
    *a = gStageRun.stage.sunkenLib.diskRoomIdxs[8];
    gStageRun.stage.sunkenLib.diskRoomIdxs[8] = tmp;
  }
#else
  INCFUNC("asm/func/SunkenLibrary_CalcDiskRoom.inc");
#endif
}

// clang-format off
/*
  水没した図書館の部屋一覧の座標(SunkenLib data room coords)
    08 09 10 11 12 13
    14 00 01 02 03 15
    16 04 05 06 07 17
    18 19 20 21 22 23
*/
static const Coords32 sSunkenLibInnerRooms[8] = {
    {PIXEL(6736), PIXEL(799)}, {PIXEL(6816), PIXEL(799)}, {PIXEL(6896), PIXEL(799)}, {PIXEL(6976), PIXEL(799)},
    {PIXEL(6736), PIXEL(863)}, {PIXEL(6816), PIXEL(863)}, {PIXEL(6896), PIXEL(863)}, {PIXEL(6976), PIXEL(863)},
};

static const Coords32 sSunkenLibOuterRooms[16] = {
    {PIXEL(6656), PIXEL(735)}, {PIXEL(6736), PIXEL(735)}, {PIXEL(6816), PIXEL(735)}, {PIXEL(6896), PIXEL(735)},
    {PIXEL(6976), PIXEL(735)}, {PIXEL(7056), PIXEL(735)}, {PIXEL(6656), PIXEL(799)}, {PIXEL(7056), PIXEL(799)},
    {PIXEL(6656), PIXEL(863)}, {PIXEL(7056), PIXEL(863)}, {PIXEL(6656), PIXEL(927)}, {PIXEL(6736), PIXEL(927)},
    {PIXEL(6816), PIXEL(927)}, {PIXEL(6896), PIXEL(927)}, {PIXEL(6976), PIXEL(927)}, {PIXEL(7056), PIXEL(927)},
};
// clang-format on

const DiskIDu8 gSunkenDataFileIdxs[4] = {DISK_ID(DISK_FILE_D), DISK_ID(DISK_FILE_K), DISK_ID(DISK_FILE_J), DISK_ID(DISK_FILE_L)};

const MsgID gSunkenDataMsgIDs[4] = {0x0F11, 0x0F12, 0x0F13, 0x0F14};

const MsgID gSunkenDataFileMsgIDs[4] = {0x0F15, 0x0F17, 0x0F19, 0x0F1B};

const MsgID gSunkenDataAnalyzeMsgIDs[4] = {0x0F16, 0x0F18, 0x0F1A, 0x0F1C};

const s32 gSunkenLibBossTriggerX[4] = {PIXEL(480), PIXEL(1920), PIXEL(1200), PIXEL(2640)};

// 3D ドアのワープ先, 0..3 は 4 つのデータの部屋, 4..7 は外れの部屋
// clang-format off
static const Coords32 sSunkenLibDoorDestinations[8] = {
    {PIXEL(272), PIXEL(1248)}, {PIXEL(1712), PIXEL(1248)}, {PIXEL(992), PIXEL(1248)}, {PIXEL(2432), PIXEL(1024)},
    {PIXEL(3152), PIXEL(1248)}, {PIXEL(3872), PIXEL(1024)}, {PIXEL(4592), PIXEL(1248)}, {PIXEL(5312), PIXEL(1024)},
};
// clang-format on
