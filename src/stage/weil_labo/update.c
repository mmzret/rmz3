#include "bg.h"
#include "boss_id.h"
#include "global.h"
#include "intr.h"
#include "progress.h"
#include "spawn.h"
#include "stage/weil_labo.h"
#include "stagerun.h"
#include "text.h"
#include "vm.h"
#include "world.h"

extern const u16 gBossRushFlags[8];

// gStageRun.checkpoint
enum WeilLaboCheckpoint {
  WLCP_LOADING,             // ステージ読み込み中
  WLCP_BRIEFING,            // ブリーフィング中
  WLCP_START,               // スタート地点
  WLCP_BOSS_RUSH_1,         // 1 つ目のボスラッシュの部屋 (扉を選ぶ部屋)
  WLCP_BOSS_RUSH_1_BATTLE,  // 1 つ目のボスラッシュの部屋で扉に入り, 扉の先のボス戦の始まりの演出中
  WLCP_AFTER_BOSS_RUSH_1,   // 1 つ目のボスラッシュを終えた後
  WLCP_BOSS_RUSH_2,         // 2 つ目のボスラッシュの部屋 (扉を選ぶ部屋)
  WLCP_BOSS_RUSH_2_BATTLE,  // 2 つ目のボスラッシュの部屋で扉に入り, 扉の先のボス戦の始まりの演出中
  WLCP_AFTER_BOSS_RUSH_2,   // 2 つ目のボスラッシュを終えた後
  WLCP_GUARDER_ROOM,        // ボス部屋ガーダールーム, オメガ戦が始まってからのリトライもここ
  WLCP_OMEGA_1,             // オメガ (BOSS_OMEGA1G) 戦の始まりの演出中
  WLCP_OMEGA_2,             // オメガの第 2 形態 (BOSS_OMEGA_ZX) 戦の始まりの演出中
  WLCP_OMEGA_3,             // オメガの最終形態 (BOSS_OMEGA_ZERO) 戦の始まりの演出中
  WLCP_AFTER_OMEGA,         // オメガを倒した後の演出中
  WLCP_ENDING,              // エンディング中
  WLCP_STAFF_ROLL,          // スタッフロール中
};

// gStageRun.stageEventPhase
enum WeilLaboEventPhase {
  WLPHASE_INIT,                 // チェックポイントに応じたスクリプトを流す
  WLPHASE_BRIEFING,             // ブリーフィングが終わったら, チェックポイントを WLCP_START にする
  WLPHASE_TO_BOSS_RUSH_1,       // 1 つ目のボスラッシュの部屋まで
  WLPHASE_ENTER_BOSS_RUSH_1,    // 1 つ目のボスラッシュの部屋に入ったら, カメラの範囲を区切る
  WLPHASE_BOSS_RUSH_1,          // 1 つ目のボスラッシュ, stageEventSubPhase で進む
  WLPHASE_BOSS_RUSH_1_CLEARED,  // 1 つ目のボスラッシュを終えた直後, 当たり判定を戻す
  WLPHASE_LEAVE_BOSS_RUSH_1,    // 1 つ目のボスラッシュの部屋を出たら, カメラの範囲を戻す
  WLPHASE_TO_BOSS_RUSH_2,       // 2 つ目のボスラッシュの部屋まで
  WLPHASE_ENTER_BOSS_RUSH_2,    // 2 つ目のボスラッシュの部屋に入ったら, カメラの範囲を区切る
  WLPHASE_BOSS_RUSH_2,          // 2 つ目のボスラッシュ, stageEventSubPhase で進む
  WLPHASE_BOSS_RUSH_2_CLEARED,  // 2 つ目のボスラッシュを終えた直後, 当たり判定を戻す
  WLPHASE_LEAVE_BOSS_RUSH_2,    // 2 つ目のボスラッシュの部屋を出たら, カメラの範囲を戻す
  WLPHASE_TO_GUARDER_ROOM,      // ボス部屋の扉まで, 扉で BGM を切り替える
  WLPHASE_GUARDER_ROOM,         // ガーダールームでオメガ戦の位置まで進むのを待つ
  WLPHASE_OMEGA_1_START,        // オメガ戦の始まりの演出が終わったら, チェックポイントを WLCP_GUARDER_ROOM にする
  WLPHASE_OMEGA_1,              // オメガ戦, 倒すのを待つ
  WLPHASE_OMEGA_2_START,        // 第 2 形態の始まりの演出が終わったら, チェックポイントを WLCP_GUARDER_ROOM にする
  WLPHASE_OMEGA_2,              // 第 2 形態との戦い, 倒すのを待つ
  WLPHASE_OMEGA_3_START,        // 最終形態の始まりの演出が終わったら, チェックポイントを WLCP_GUARDER_ROOM にする
  WLPHASE_OMEGA_3,              // 最終形態との戦い, 倒すのを待つ
  WLPHASE_OMEGA_CLEARED,        // オメガを倒した直後, オメガを倒した後の演出を流す
  WLPHASE_AFTER_OMEGA,          // オメガを倒した後の演出が終わるのを待つ
  WLPHASE_ENDING,               // エンディングを流す
  WLPHASE_STAFF_ROLL,           // スタッフロールを流す
  WLPHASE_STAFF_ROLL_END,       // スタッフロールが終わったら, ランを終える
  WLPHASE_END,                  // ランを終えた
};

// WLPHASE_BOSS_RUSH_1/2 での gStageRun.stageEventSubPhase, 扉を選ぶ部屋で今どのボスと戦っているか
enum WeilLaboBossRushSubPhase {
  WLBR_SELECT,        // 扉を選ぶ
  WLBR_DEATHTANZ,     // BOSS_DEATHTANZ
  WLBR_HELLBAT,       // BOSS_HELLBAT
  WLBR_CHILDRE,       // BOSS_CHILDRE
  WLBR_BLAZIN,        // BOSS_BLAZIN
  WLBR_TRETISTA,      // BOSS_TRETISTA
  WLBR_VOLTEEL,       // BOSS_VOLTEEL
  WLBR_GLACIERLE,     // BOSS_GLACIERLE
  WLBR_CUBIT,         // BOSS_CUBIT
  WLBR_CLEARED = 10,  // ボスを倒した直後
};

// バイル研究所の進行, 2 つの部屋の扉の先で 4 体ずつボスと戦わせ, オメガの 3 つの形態を倒したらエンディングとスタッフロールを流してランを終える
s16 WeilLabo_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == WLPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (gStageRun.checkpoint == WLCP_LOADING) {
      // ボスラッシュで倒したボスの記録を消す
      s16 i;
      for (i = 0; i < 8; i++) {
        CLEAR_FLAG(gRunProgress.progress.flags, gBossRushFlags[i]);
      }
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][0]);
      StageRun_SetCheckpoint(WLCP_BRIEFING);
      p->stageEventPhase = WLPHASE_BRIEFING;
    } else if (gStageRun.checkpoint == WLCP_BRIEFING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][1]);
      StageRun_SetCheckpoint(WLCP_START);
      p->stageEventPhase = WLPHASE_TO_BOSS_RUSH_1;
    } else if (gStageRun.checkpoint == WLCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][2]);
      p->stageEventPhase = WLPHASE_TO_BOSS_RUSH_1;
    } else if (gStageRun.checkpoint == WLCP_BOSS_RUSH_1) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][3]);
      p->stageEventPhase = WLPHASE_BOSS_RUSH_1;
    } else if (gStageRun.checkpoint == WLCP_BOSS_RUSH_1_BATTLE) {
      // unk_0a の上位バイトに覚えておいた扉のボスとの戦いを, 短い方の演出からやり直す
      gStageRun.vm.transition = TRANSITION_IN;
      p->stageEventSubPhase = gStageRun.unk_0a >> 8;
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][p->stageEventSubPhase * 2 + 4]);
      p->stageEventPhase = WLPHASE_BOSS_RUSH_1;
    } else if (gStageRun.checkpoint == WLCP_AFTER_BOSS_RUSH_1) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][13]);
      p->stageEventPhase = WLPHASE_TO_BOSS_RUSH_2;
    } else if (gStageRun.checkpoint == WLCP_BOSS_RUSH_2) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][14]);
      p->stageEventPhase = WLPHASE_BOSS_RUSH_2;
    } else if (gStageRun.checkpoint == WLCP_BOSS_RUSH_2_BATTLE) {
      // unk_0a の上位バイトに覚えておいた扉のボスとの戦いを, 短い方の演出からやり直す
      gStageRun.vm.transition = TRANSITION_IN;
      p->stageEventSubPhase = gStageRun.unk_0a >> 8;
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][p->stageEventSubPhase * 2 + 7]);
      p->stageEventPhase = WLPHASE_BOSS_RUSH_2;
    } else if (gStageRun.checkpoint == WLCP_AFTER_BOSS_RUSH_2) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][24]);
      p->stageEventPhase = WLPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == WLCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][25]);
      p->stageEventPhase = WLPHASE_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == WLCP_OMEGA_1) {
      // オメガ戦からのリトライでは短い方の演出を流す, unk_0a の bit0〜2 は各形態の長い演出を見たかどうか
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][28]);
      gStageRun.unk_0a |= 1;
      StageRun_SetCheckpoint(WLCP_GUARDER_ROOM);
      p->stageEventPhase = WLPHASE_OMEGA_1;
    } else if (gStageRun.checkpoint == WLCP_OMEGA_2) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][31]);
      gStageRun.unk_0a |= 2;
      StageRun_SetCheckpoint(WLCP_GUARDER_ROOM);
      p->stageEventPhase = WLPHASE_OMEGA_2;
    } else if (gStageRun.checkpoint == WLCP_OMEGA_3) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][34]);
      gStageRun.unk_0a |= 4;
      StageRun_SetCheckpoint(WLCP_GUARDER_ROOM);
      p->stageEventPhase = WLPHASE_OMEGA_3;
    } else if (gStageRun.checkpoint == WLCP_AFTER_OMEGA) {
      // エンディングから再開する, エンディングでは敵を出さない
      gStageRun.missionStatus |= STOP_TIME_COUNT;
      gSpawnManager.spawnDisabled |= 1;
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][38]);
      StageRun_SetCheckpoint(WLCP_ENDING);
      p->stageEventPhase = WLPHASE_STAFF_ROLL;
    } else if (gStageRun.checkpoint == WLCP_ENDING) {
      // スタッフロールから再開する
      gStageRun.missionStatus |= DISABLE_MENU;
      gIntrManager.vblanksPerFrame = 2;
      TextPrinter_LoadAsciiFont();
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][39]);
      StageRun_SetCheckpoint(WLCP_STAFF_ROLL);
      p->stageEventPhase = WLPHASE_STAFF_ROLL_END;
    } else if (gStageRun.checkpoint == WLCP_STAFF_ROLL) {
      gIntrManager.vblanksPerFrame = 1;
      gStageRun.missionStatus &= ~DISABLE_MENU;
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = WLPHASE_END;
    }
  } else if (p->stageEventPhase == WLPHASE_BRIEFING) {
    StageRun_SetCheckpoint(WLCP_START);
    p->stageEventPhase = WLPHASE_TO_BOSS_RUSH_1;
  } else if (p->stageEventPhase == WLPHASE_TO_BOSS_RUSH_1 && (z->pos.x >= PIXEL(2640))) {
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    StageRun_SetCheckpoint(WLCP_BOSS_RUSH_1);
    p->stageEventPhase = WLPHASE_ENTER_BOSS_RUSH_1;
  } else if (p->stageEventPhase == WLPHASE_ENTER_BOSS_RUSH_1 && (z->pos.x >= PIXEL(2880)) && !(gStageRun.vm.areaChange & AREA_CHANGE_DOOR)) {
    gHitboxManager.sweep = 0;
    *(&CAM->boundsY.min) = PIXEL(416);
    *(&CAM->boundsY.max) = PIXEL(672);
    gStageRun.unk_0a = 0;
    p->stageEventSubPhase = WLBR_SELECT;
    p->stageEventPhase = WLPHASE_BOSS_RUSH_1;
  } else if (p->stageEventPhase == WLPHASE_BOSS_RUSH_1) {
    if (gStageRun.missionStatus & MISSION_SUCCESS) {
      // 扉の先のボスを倒した, 倒したことをフラグに残し, この部屋の 4 体をすべて倒したらボスラッシュを終える
      gHitboxManager.disabled |= HITBOXMAN_DISABLED;
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      gStageRun.missionStatus &= ~MISSION_B1;
      gStageRun.missionStatus &= ~MISSION_SUCCESS;
      gStageRun.vm.active &= ~VM_FLAG1;
      gStageRun.missionStatus |= MISSION_STAY;
      SET_FLAG(gRunProgress.progress.flags, gBossRushFlags[p->stageEventSubPhase - 1]);
      p->stageEventSubPhase = WLBR_CLEARED;
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][4]);
      // FLAG_BOSS_RUSH_0〜3 がすべて立った
      if ((gRunProgress.progress.flags[FLAG_BOSS_RUSH_0 >> 3] & 0x0F) == 0x0F) {
        CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
        p->stageEventPhase = WLPHASE_BOSS_RUSH_1_CLEARED;
      }
    } else {
      // ボスを倒した後の演出が終わったら, また扉を選べるようにする
      if (p->stageEventSubPhase == WLBR_CLEARED) {
        gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
        gHitboxManager.sweep = 0;
        StageRun_SetCheckpoint(WLCP_BOSS_RUSH_1);
        p->stageEventSubPhase = WLBR_SELECT;
      }
      // ボス戦の始まりの演出が終わったら, チェックポイントを扉を選ぶ部屋に戻す
      if (p->stageEventSubPhase != WLBR_SELECT) {
        if (gStageRun.checkpoint == WLCP_BOSS_RUSH_1_BATTLE) {
          StageRun_SetCheckpoint(WLCP_BOSS_RUSH_1);
        }
      } else if (z->pos.y >= PIXEL(800)) {
        // ゼロのいる位置で入った扉を決める, その扉に初めて入るなら長い演出を, 入ったことがあれば短い演出を流し,
        // unk_0a の下位バイトに入った扉のビットを, 上位バイトに扉のボスを覚える
        if ((z->pos.x < PIXEL(480)) && (z->pos.y < PIXEL(1120))) {
          // 左上の扉
          if (!(gStageRun.unk_0a & 1)) {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][5]);
          } else {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][6]);
          }
          p->stageEventSubPhase = WLBR_DEATHTANZ;
          gStageRun.unk_0a = (gStageRun.unk_0a & 0xFF) | 1 | (p->stageEventSubPhase << 8);
          StageRun_SetCheckpoint(WLCP_BOSS_RUSH_1_BATTLE);
        } else if ((z->pos.x > PIXEL(480)) && (z->pos.y > PIXEL(1120))) {
          // 右下の扉
          if (!(gStageRun.unk_0a & 2)) {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][7]);
          } else {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][8]);
          }
          p->stageEventSubPhase = WLBR_HELLBAT;
          gStageRun.unk_0a = (gStageRun.unk_0a & 0xF) | 2 | (p->stageEventSubPhase << 8);
          StageRun_SetCheckpoint(WLCP_BOSS_RUSH_1_BATTLE);
          return 0;
        } else if ((z->pos.x > PIXEL(480)) && (z->pos.y < PIXEL(1120))) {
          // 右上の扉
          if (!(gStageRun.unk_0a & 4)) {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][9]);
          } else {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][10]);
          }
          p->stageEventSubPhase = WLBR_CHILDRE;
          gStageRun.unk_0a = (gStageRun.unk_0a & 0xF) | 4 | (p->stageEventSubPhase << 8);
          StageRun_SetCheckpoint(WLCP_BOSS_RUSH_1_BATTLE);
          return 0;
        } else if ((z->pos.x < PIXEL(480)) && (z->pos.y > PIXEL(1120))) {
          // 左下の扉
          if (!(gStageRun.unk_0a & 8)) {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][11]);
          } else {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][12]);
          }
          p->stageEventSubPhase = WLBR_BLAZIN;
          gStageRun.unk_0a = (gStageRun.unk_0a & 0xF) | 8 | (p->stageEventSubPhase << 8);
          StageRun_SetCheckpoint(WLCP_BOSS_RUSH_1_BATTLE);
          return 0;
        }
      }
    }
  } else if (p->stageEventPhase == WLPHASE_BOSS_RUSH_1_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    StageRun_SetCheckpoint(WLCP_AFTER_BOSS_RUSH_1);
    p->stageEventPhase = WLPHASE_LEAVE_BOSS_RUSH_1;
  } else if (p->stageEventPhase == WLPHASE_LEAVE_BOSS_RUSH_1 && (z->pos.x > PIXEL(3120))) {
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    StageRun_SetCheckpoint(WLCP_AFTER_BOSS_RUSH_1);
    *(&CAM->boundsY.min) = 0;
    *(&CAM->boundsY.max) = PIXEL(10240);
    p->stageEventPhase = WLPHASE_TO_BOSS_RUSH_2;
  } else if (p->stageEventPhase == WLPHASE_TO_BOSS_RUSH_2 && (z->pos.x >= PIXEL(5520))) {
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    StageRun_SetCheckpoint(WLCP_BOSS_RUSH_2);
    p->stageEventPhase = WLPHASE_ENTER_BOSS_RUSH_2;
  } else if (p->stageEventPhase == WLPHASE_ENTER_BOSS_RUSH_2 && (z->pos.x > PIXEL(5760)) && !(gStageRun.vm.areaChange & AREA_CHANGE_DOOR)) {
    gHitboxManager.sweep = 0;
    *(&CAM->boundsY.min) = PIXEL(256);
    *(&CAM->boundsY.max) = PIXEL(512);
    gStageRun.unk_0a = 0;
    p->stageEventSubPhase = WLBR_SELECT;
    p->stageEventPhase = WLPHASE_BOSS_RUSH_2;
  } else if (p->stageEventPhase == WLPHASE_BOSS_RUSH_2) {
    if (gStageRun.missionStatus & MISSION_SUCCESS) {
      // 扉の先のボスを倒した, 倒したことをフラグに残し, この部屋の 4 体をすべて倒したらボスラッシュを終える
      gHitboxManager.disabled |= HITBOXMAN_DISABLED;
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      gStageRun.missionStatus &= ~MISSION_B1;
      gStageRun.missionStatus &= ~MISSION_SUCCESS;
      gStageRun.vm.active &= ~VM_FLAG1;
      gStageRun.missionStatus |= MISSION_STAY;
      SET_FLAG(gRunProgress.progress.flags, gBossRushFlags[p->stageEventSubPhase - 1]);
      p->stageEventSubPhase = WLBR_CLEARED;
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][15]);
      // FLAG_BOSS_RUSH_4〜7 がすべて立った
      if ((gRunProgress.progress.flags[FLAG_BOSS_RUSH_4 >> 3] & 0xF0) == 0xF0) {
        CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
        p->stageEventPhase = WLPHASE_BOSS_RUSH_2_CLEARED;
      }
    } else {
      // ボスを倒した後の演出が終わったら, また扉を選べるようにする
      if (p->stageEventSubPhase == WLBR_CLEARED) {
        gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
        gHitboxManager.sweep = 0;
        StageRun_SetCheckpoint(WLCP_BOSS_RUSH_2);
        p->stageEventSubPhase = WLBR_SELECT;
      }
      // ボス戦の始まりの演出が終わったら, チェックポイントを扉を選ぶ部屋に戻す
      if (p->stageEventSubPhase != WLBR_SELECT) {
        if (gStageRun.checkpoint == WLCP_BOSS_RUSH_2_BATTLE) {
          StageRun_SetCheckpoint(WLCP_BOSS_RUSH_2);
        }
      } else if (z->pos.y >= PIXEL(640)) {
        // ゼロのいる位置で入った扉を決める, 覚え方は 1 つ目の部屋と同じ
        if ((z->pos.x < PIXEL(1920)) && (z->pos.y < PIXEL(1120))) {
          // 左上の扉
          if (!(gStageRun.unk_0a & 1)) {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][16]);
          } else {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][17]);
          }
          p->stageEventSubPhase = WLBR_TRETISTA;
          gStageRun.unk_0a = (gStageRun.unk_0a & 0xFF) | 1 | (p->stageEventSubPhase << 8);
          StageRun_SetCheckpoint(WLCP_BOSS_RUSH_2_BATTLE);
        } else if ((z->pos.x > PIXEL(1920)) && (z->pos.y > PIXEL(1120))) {
          // 右下の扉
          if (!(gStageRun.unk_0a & 2)) {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][18]);
          } else {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][19]);
          }
          p->stageEventSubPhase = WLBR_VOLTEEL;
          gStageRun.unk_0a = (gStageRun.unk_0a & 0xFF) | 2 | (p->stageEventSubPhase << 8);
          StageRun_SetCheckpoint(WLCP_BOSS_RUSH_2_BATTLE);
          return 0;
        } else if ((z->pos.x < PIXEL(1920)) && (z->pos.y > PIXEL(1120))) {
          // 左下の扉
          if (!(gStageRun.unk_0a & 4)) {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][20]);
          } else {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][21]);
          }
          p->stageEventSubPhase = WLBR_GLACIERLE;
          gStageRun.unk_0a = (gStageRun.unk_0a & 0xFF) | 4 | (p->stageEventSubPhase << 8);
          StageRun_SetCheckpoint(WLCP_BOSS_RUSH_2_BATTLE);
          return 0;
        } else if ((z->pos.x > PIXEL(1920)) && (z->pos.y < PIXEL(1120))) {
          // 右上の扉
          if (!(gStageRun.unk_0a & 8)) {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][22]);
          } else {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][23]);
          }
          p->stageEventSubPhase = WLBR_CUBIT;
          gStageRun.unk_0a = (gStageRun.unk_0a & 0xFF) | 8 | (p->stageEventSubPhase << 8);
          StageRun_SetCheckpoint(WLCP_BOSS_RUSH_2_BATTLE);
          return 0;
        }
      }
    }
  } else if (p->stageEventPhase == WLPHASE_BOSS_RUSH_2_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    StageRun_SetCheckpoint(WLCP_AFTER_BOSS_RUSH_2);
    p->stageEventPhase = WLPHASE_LEAVE_BOSS_RUSH_2;
  } else if (p->stageEventPhase == WLPHASE_LEAVE_BOSS_RUSH_2 && (z->pos.x > PIXEL(6000))) {
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    StageRun_SetCheckpoint(WLCP_AFTER_BOSS_RUSH_2);
    *(&CAM->boundsY.min) = 0;
    *(&CAM->boundsY.max) = PIXEL(10240);
    p->stageEventPhase = WLPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == WLPHASE_TO_GUARDER_ROOM) {
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(6944)) {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(6976)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      gStageRun.unk_0a = 0;
      p->stageEventPhase = WLPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == WLPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(7200))) {
    gHitboxManager.sweep = 0;
    // オメガ戦の始まりの演出を見たことがあれば短い方を流す
    if (!(gStageRun.unk_0a & 1)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][26]);
    } else {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][27]);
    }
    StageRun_SetCheckpoint(WLCP_OMEGA_1);
    p->stageEventPhase = WLPHASE_OMEGA_1_START;
  } else if (p->stageEventPhase == WLPHASE_OMEGA_1_START) {
    gStageRun.unk_0a |= 1;
    StageRun_SetCheckpoint(WLCP_GUARDER_ROOM);
    p->stageEventPhase = WLPHASE_OMEGA_1;
  } else if (p->stageEventPhase == WLPHASE_OMEGA_1) {
    CLEAR_FLAG(gRunProgress.progress.flags, METTAUR_ENABLED);
    if (gStageRun.missionStatus & MISSION_SUCCESS) {
      gHitboxManager.disabled |= HITBOXMAN_DISABLED;
      if (!(gStageRun.unk_0a & 2)) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][29]);
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][30]);
      }
      gStageRun.missionStatus &= ~MISSION_SUCCESS;
      gStageRun.vm.active &= ~VM_FLAG1;
      gStageRun.missionStatus |= MISSION_STAY;
      StageRun_SetResultCheckpoint(WLCP_OMEGA_2);
      p->stageEventPhase = WLPHASE_OMEGA_2_START;
    }
  } else if (p->stageEventPhase == WLPHASE_OMEGA_2_START) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gStageRun.unk_0a |= 2;
    StageRun_SetCheckpoint(WLCP_GUARDER_ROOM);
    p->stageEventPhase = WLPHASE_OMEGA_2;
  } else if (p->stageEventPhase == WLPHASE_OMEGA_2 && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    CLEAR_FLAG(gRunProgress.progress.flags, METTAUR_ENABLED);
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    if (!(gStageRun.unk_0a & 4)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][32]);
    } else {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][33]);
    }
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= MISSION_STAY;
    StageRun_SetResultCheckpoint(WLCP_OMEGA_3);
    p->stageEventPhase = WLPHASE_OMEGA_3_START;
  } else if (p->stageEventPhase == WLPHASE_OMEGA_3_START) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gStageRun.unk_0a |= 4;
    StageRun_SetCheckpoint(WLCP_GUARDER_ROOM);
    p->stageEventPhase = WLPHASE_OMEGA_3;
  } else if (p->stageEventPhase == WLPHASE_OMEGA_3 && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][35]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = WLPHASE_OMEGA_CLEARED;
  } else if (p->stageEventPhase == WLPHASE_OMEGA_CLEARED) {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][36]);
    StageRun_SetCheckpoint(WLCP_AFTER_OMEGA);
    p->stageEventPhase = WLPHASE_AFTER_OMEGA;
  } else if (p->stageEventPhase == WLPHASE_AFTER_OMEGA && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][37]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    gStageRun.missionStatus |= MISSION_STAY;
    p->stageEventPhase = WLPHASE_ENDING;
  } else if (p->stageEventPhase == WLPHASE_ENDING) {
    // エンディングでは敵を出さない
    gSpawnManager.spawnDisabled |= 1;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][38]);
    StageRun_SetCheckpoint(WLCP_ENDING);
    p->stageEventPhase = WLPHASE_STAFF_ROLL;
  } else if (p->stageEventPhase == WLPHASE_STAFF_ROLL) {
    // スタッフロールはゲームを半分の速さで動かし, 文字のために ASCII フォントを読み込んで BG0 だけを表示する
    gIntrManager.vblanksPerFrame = 2;
    TextPrinter_LoadAsciiFont();
    gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
    gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_WEILS_LABO][39]);
    StageRun_SetCheckpoint(WLCP_STAFF_ROLL);
    p->stageEventPhase = WLPHASE_STAFF_ROLL_END;
  } else if (p->stageEventPhase == WLPHASE_STAFF_ROLL_END) {
    // ゲームの速さを戻してランを終える
    gIntrManager.vblanksPerFrame = 1;
    gStageRun.missionStatus &= ~DISABLE_MENU;
    gStageRun.missionStatus &= ~MISSION_STAY;
    p->stageEventPhase = WLPHASE_END;
  }
  return 0;
}
