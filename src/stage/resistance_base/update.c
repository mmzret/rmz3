#include "global.h"
#include "player.h"
#include "progress.h"
#include "solid.h"
#include "spawn.h"
#include "stage/resistance_base.h"
#include "stagerun.h"
#include "vm.h"

// gStageRun.checkpoint, 拠点ではどういう経緯でレジスタンスベースに入ったかを表す
enum ResistanceBaseCheckpoint {
  RBCP_ENTER,                        // 特にイベントのない入り方
  RBCP_CONTINUE,                     // コンティニューでセーブデータから再開した
  RBCP_LOAD_SAVE,                    // セーブデータから再開した (下のイベントの途中でないとき)
  RBCP_RETURN_FROM_SPACECRAFT,       // 壊れた宇宙船から帰ってきた
  RBCP_FIRST4_DONE,                  // 最初の 4 ミッションを終えて帰ってきた, ミサイル工場の報告へ続く
  RBCP_MISSION_TRANSPORT = 6,        // ミッションを発令して転送する
  RBCP_RETURN,                       // ミッションから帰ってきた
  RBCP_FREERUN_TRANSPORT,            // ミッション外でステージへ転送する
  RBCP_RETURN_FREERUN,               // ミッション外から帰ってきた
  RBCP_HARPUIA_EVENT,                // ハルピュイアの演出 (CS_HARPUIA_FIRED) の前, ミサイル工場の報告の後にセーブデータから再開したときもここ
  RBCP_MISSILE_ALERT,                // ミサイル警報の演出 (CS_MISSILE_ALERT) の前
  RBCP_TO_MISSILE_FACTORY,           // ランを終えてミサイル工場へ向かう
  RBCP_RETURN_FROM_MISSILE_FACTORY,  // ミサイル工場から帰ってきた, 強制通信の演出へ続く
  RBCP_FORCED_TRANSMISSION,          // 強制通信の演出 (CS_RBASE_24) の前にセーブデータから再開した
  RBCP_RETURN_FROM_AREA_X2,          // エリア X-2 から帰ってきた
  RBCP_LATER4_DONE,                  // 後半の 4 ミッションを終えて帰ってきた, ハルピュイアと話す演出へ続く
  RBCP_HARPUIA_TALK,                 // ハルピュイアと話す演出 (CS_RBASE_44) の前にセーブデータから再開した
  RBCP_AFTER_HARPUIA_TALK,           // ハルピュイアと話す演出の後
  RBCP_TO_SUB_ARCADIA,               // ランを終えてアンダー・アルカディアへ向かう
  RBCP_AFTER_FORCED_TRANSMISSION,    // 強制通信の演出の後
};

// gStageRun.stageEventPhase, 拠点で続けて流すイベントの段階
enum ResistanceBaseEventPhase {
  RBPHASE_INIT,                 // チェックポイントに応じたスクリプトを流す
  RBPHASE_MISSILE_REPORT,       // 帰ってきた演出が終わったら, ミサイル工場についての報告を流す
  RBPHASE_HARPUIA_EVENT,        // 報告が終わったら, ハルピュイアの演出を流してチェックポイントを RBCP_MISSILE_ALERT にする
  RBPHASE_MISSILE_ALERT,        // ハルピュイアの演出が終わったら, ミサイル警報の演出を流してランを終える
  RBPHASE_FORCED_TRANSMISSION,  // 強制通信の演出を流してチェックポイントを RBCP_AFTER_FORCED_TRANSMISSION にする
  RBPHASE_AFTER_AREA_X2,        // エリア X-2 から帰ってきた後のスクリプトを流す
  RBPHASE_AFTER_LATER4,         // 後半の 4 ミッションを終えて帰ってきた後のスクリプトを流す
  RBPHASE_TO_HARPUIA_TALK,      // ハルピュイアと話す場所まで進んだら, その演出を流してチェックポイントを RBCP_AFTER_HARPUIA_TALK にする
  RBPHASE_IDLE = 0xFF,          // 続けて流すイベントはない
};

static Solid* sResistanceBaseElevatorPtr;  // 0x02000030

static void ResistanceBase_UpdateElevator(StageRun* p);

// レジスタンスベースでの進行, 入ってきた経緯 (チェックポイント) に応じたスクリプトを流し, ストーリーの節目ではイベントを続けて流す
s16 ResistanceBase_StageRunUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  ResistanceBase_UpdateElevator(p);
  if (p->stageEventPhase == RBPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    if (gStageRun.checkpoint == RBCP_ENTER) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][0]);
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_CONTINUE) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][1]);
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_LOAD_SAVE) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][2]);
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_RETURN_FROM_SPACECRAFT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][3]);
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_FIRST4_DONE) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][7]);
      gStageRun.missionStatus |= DISABLE_MENU;
      p->stageEventPhase = RBPHASE_MISSILE_REPORT;
    } else if (gStageRun.checkpoint == RBCP_MISSION_TRANSPORT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][6]);
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_RETURN) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][7]);
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_FREERUN_TRANSPORT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][8]);
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_RETURN_FREERUN) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][9]);
      if (FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_BRAIN_CONTROL)) {
        p->stageEventPhase = RBPHASE_TO_HARPUIA_TALK;
      } else {
        p->stageEventPhase = RBPHASE_IDLE;
      }
    } else if (gStageRun.checkpoint == RBCP_HARPUIA_EVENT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][10]);
      gStageRun.missionStatus |= DISABLE_MENU;
      StageRun_SetCheckpoint(RBCP_MISSILE_ALERT);
      p->stageEventPhase = RBPHASE_MISSILE_ALERT;
    } else if (gStageRun.checkpoint == RBCP_MISSILE_ALERT) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][11]);
      gStageRun.missionStatus |= DISABLE_MENU;
      gStageRun.missionStatus &= ~MISSION_STAY;
      StageRun_SetCheckpoint(RBCP_TO_MISSILE_FACTORY);
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_TO_MISSILE_FACTORY) {
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_RETURN_FROM_MISSILE_FACTORY) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][12]);
      gStageRun.missionStatus |= DISABLE_MENU;
      p->stageEventPhase = RBPHASE_FORCED_TRANSMISSION;
    } else if (gStageRun.checkpoint == RBCP_FORCED_TRANSMISSION) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][13]);
      gStageRun.missionStatus |= DISABLE_MENU;
      p->stageEventPhase = RBPHASE_FORCED_TRANSMISSION;
    } else if (gStageRun.checkpoint == RBCP_RETURN_FROM_AREA_X2) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][7]);
      gStageRun.missionStatus |= DISABLE_MENU;
      p->stageEventPhase = RBPHASE_AFTER_AREA_X2;
    } else if (gStageRun.checkpoint == RBCP_LATER4_DONE) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][7]);
      gStageRun.missionStatus |= DISABLE_MENU;
      p->stageEventPhase = RBPHASE_AFTER_LATER4;
    } else if (gStageRun.checkpoint == RBCP_HARPUIA_TALK) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][2]);
      p->stageEventPhase = RBPHASE_TO_HARPUIA_TALK;
    } else if (gStageRun.checkpoint == RBCP_AFTER_HARPUIA_TALK) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][18]);
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_TO_SUB_ARCADIA) {
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = RBPHASE_IDLE;
    } else if (gStageRun.checkpoint == RBCP_AFTER_FORCED_TRANSMISSION) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_BASE][21]);
      p->stageEventPhase = RBPHASE_IDLE;
    }
  } else if (p->stageEventPhase == RBPHASE_MISSILE_REPORT) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][4]);
    p->stageEventPhase = RBPHASE_HARPUIA_EVENT;
  } else if (p->stageEventPhase == RBPHASE_HARPUIA_EVENT) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][10]);
    StageRun_SetCheckpoint(RBCP_MISSILE_ALERT);
    p->stageEventPhase = RBPHASE_MISSILE_ALERT;
  } else if (p->stageEventPhase == RBPHASE_MISSILE_ALERT) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][11]);
    gStageRun.missionStatus &= ~MISSION_STAY;
    StageRun_SetCheckpoint(RBCP_TO_MISSILE_FACTORY);
    p->stageEventPhase = RBPHASE_IDLE;
  } else if (p->stageEventPhase == RBPHASE_FORCED_TRANSMISSION) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][14]);
    SET_FLAG(gRunProgress.progress.flags, FLAG_13);
    StageRun_SetCheckpoint(RBCP_AFTER_FORCED_TRANSMISSION);
    p->stageEventPhase = RBPHASE_IDLE;
  } else if (p->stageEventPhase == RBPHASE_AFTER_AREA_X2) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][15]);
    p->stageEventPhase = RBPHASE_IDLE;
  } else if (p->stageEventPhase == RBPHASE_AFTER_LATER4) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][16]);
    p->stageEventPhase = RBPHASE_TO_HARPUIA_TALK;
  } else if (p->stageEventPhase == RBPHASE_TO_HARPUIA_TALK) {
    if (z->pos.x >= PIXEL(2880)) {
      if (z->pos.x < PIXEL(3120)) {
        if (z->pos.y >= PIXEL(480)) {
          if (z->pos.y < PIXEL(640)) {
            VM_SetScript(&gStageRun.vm, gStageScriptList[p->id][17]);
            StageRun_SetCheckpoint(RBCP_AFTER_HARPUIA_TALK);
            p->stageEventPhase = RBPHASE_IDLE;
          }
        }
      }
    }
  }
  return 0;
}

static void ResistanceBase_UpdateElevator(StageRun* p) {
  u8 level;
  Solid* lift;
  Player* z = (Player*)(p->vm).actors[0].entity;
  if (((z->pos.x > PIXEL(1424)) && (z->pos.x < PIXEL(1840))) && (z->pos.y < PIXEL(1440)) && ((6 >> gSpawnManager.area) & 1)) {
    if (p->unk_0a & 1) {
      return;
    }
    if (z->pos.y < PIXEL(640)) {
      level = 0;
    } else if (z->pos.y < PIXEL(800)) {
      level = 1;
    } else if (z->pos.y < PIXEL(960)) {
      level = 2;
    } else if (z->pos.y < PIXEL(1120)) {
      level = 3;
    } else if (z->pos.y < PIXEL(1280)) {
      level = 4;
    } else {
      level = 5;
    }
    sResistanceBaseElevatorPtr = CreateRBaseElevator(level);
    if (sResistanceBaseElevatorPtr != NULL) {
      p->unk_0a |= 1;
    }
    return;
  }

  if (!(p->unk_0a & 1)) {
    return;
  }

  lift = sResistanceBaseElevatorPtr;
  lift->flags &= ~DISPLAY;
  lift->flags &= ~FLIPABLE;
  EXIT_BODY(lift);
  SET_SOLID_ROUTINE(lift, ENTITY_DISAPPEAR);
  p->unk_0a ^= 1;
}
