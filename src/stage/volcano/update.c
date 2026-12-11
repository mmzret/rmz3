#include "global.h"
#include "graphics/object.h"
#include "hud.h"
#include "progress.h"
#include "stage/volcano.h"
#include "stagerun.h"
#include "world.h"

struct Crossbyne* CreateCrossbyne(s32, s32, u8);

// gStageRun.checkpoint
enum VolcanoCheckpoint {
  VOCP_LOADING,         // ステージ読み込み中
  VOCP_BRIEFING,        // ブリーフィング中
  VOCP_START,           // スタート地点
  VOCP_BEFORE_MIDBOSS,  // 中ボス部屋の前
  VOCP_MIDBOSS,         // 中ボス部屋, クロスバインを倒すイベントの最中
  VOCP_AFTER_MIDBOSS,   // 中ボス部屋を抜けた直後
  VOCP_GUARDER_ROOM,    // ボス部屋ガーダールーム, ボス戦が始まってからのリトライもここ
  VOCP_BOSS,            // ボス戦の始まりの演出中
};

// gStageRun.stageEventPhase
enum VolcanoEventPhase {
  VOPHASE_INIT,                // チェックポイントに応じたスクリプトを流す
  VOPHASE_BRIEFING,            // ブリーフィングが終わったら, チェックポイントを VOCP_START にする
  VOPHASE_TO_MIDBOSS,          // 中ボス部屋の前まで, ゼロのいる高さに合わせてカメラの右端を区切る
  VOPHASE_MIDBOSS,             // 中ボス部屋, stageEventSubPhase で進む
  VOPHASE_AFTER_MIDBOSS,       // 中ボス部屋を抜けたら, チェックポイントを VOCP_AFTER_MIDBOSS にする
  VOPHASE_TO_GUARDER_ROOM,     // ボス部屋の扉まで, 扉で BGM を切り替える
  VOPHASE_GUARDER_ROOM,        // ガーダールームでボス戦の位置まで進むのを待つ
  VOPHASE_GUARDER_ROOM_RETRY,  // ガーダールームからのリトライ, ボス戦の位置まで進むのを待つ
  VOPHASE_BOSS_START,          // ボス戦の始まりの演出が終わったら, チェックポイントを VOCP_GUARDER_ROOM にする
  VOPHASE_BOSS,                // ボス戦, ボスを倒すのを待つ
  VOPHASE_CLEAR,               // ボスを倒した
  VOPHASE_DEMO = 20,           // デモプレイ, work32 のフレームが過ぎたら暗転を始める
  VOPHASE_DEMO_FADE_OUT,       // デモプレイの暗転が終わったらランを終える
  VOPHASE_DEMO_END,            // デモプレイを終えた
};

// VOPHASE_MIDBOSS での gStageRun.stageEventSubPhase, 30 秒のあいだに出てくるクロスバインを 25 体倒すイベント
enum VolcanoMidbossSubPhase {
  VOMB_START,   // イベントを始める, クロスバインのグラフィックを読み込み, 残り時間を HUD に出す
  VOMB_BATTLE,  // クロスバインを出し続ける, 時間切れか 25 体倒したら終える
  VOMB_FINISH,  // 終えた後, 残り時間を点滅させながら少し待ってから, 終わりのスクリプトを流す
  VOMB_END,     // 終わりのスクリプトが終わったら, 当たり判定と HUD を戻す
};

// 火山基地の進行, 中ボス部屋で 30 秒のあいだにクロスバインを 25 体倒すイベントを流し, ボスを倒したらクリアのスクリプトを流す, 決まった場所ではカメラをゼロの進む先へずらす
s16 Volcano_MissionUpdate(StageRun* p) {
  Entity* z = (p->vm).actors[0].entity;
  if (p->stageEventPhase == VOPHASE_INIT) {
    gStageRun.missionStatus |= MISSION_STAY;
    CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
    if (FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][13]);
      p->work32 = 1800;
      p->stageEventPhase = VOPHASE_DEMO;
    } else if (gStageRun.checkpoint == VOCP_LOADING) {
      // リコイルで動かす棺桶のコンテナの位置を戻す
      gRunProgress.progress.vars[PVAR_VOLCANO_CONTAINER] = 0;
      gRunProgress.progress.vars[PVAR_VOLCANO_CONTAINER + 1] = 0;
      if (IS_MISSION) {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][0]);
      } else {
        VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][14]);
      }
      StageRun_SetCheckpoint(VOCP_BRIEFING);
      p->stageEventPhase = VOPHASE_BRIEFING;
    } else if (gStageRun.checkpoint == VOCP_BRIEFING) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][1]);
      StageRun_SetCheckpoint(VOCP_START);
      p->stageEventPhase = VOPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == VOCP_START) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][2]);
      p->stageEventPhase = VOPHASE_TO_MIDBOSS;
    } else if (gStageRun.checkpoint == VOCP_BEFORE_MIDBOSS) {
      gRunProgress.progress.vars[PVAR_VOLCANO_CONTAINER] = 0;
      gRunProgress.progress.vars[PVAR_VOLCANO_CONTAINER + 1] = 0;
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][3]);
      p->stageEventPhase = VOPHASE_MIDBOSS;
    } else if (gStageRun.checkpoint == VOCP_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][4]);
      p->stageEventPhase = VOPHASE_MIDBOSS;
    } else if (gStageRun.checkpoint == VOCP_AFTER_MIDBOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][7]);
      SET_FLAG(gRunProgress.progress.flags, FLAG_2);
      p->stageEventPhase = VOPHASE_TO_GUARDER_ROOM;
    } else if (gStageRun.checkpoint == VOCP_GUARDER_ROOM) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][8]);
      p->stageEventPhase = VOPHASE_GUARDER_ROOM_RETRY;
    } else if (gStageRun.checkpoint == VOCP_BOSS) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][11]);
      p->stageEventPhase = VOPHASE_BOSS_START;
    }
  } else if (p->stageEventPhase == VOPHASE_BRIEFING) {
    StageRun_SetCheckpoint(VOCP_START);
    p->stageEventPhase = VOPHASE_TO_MIDBOSS;
  } else if (p->stageEventPhase == VOPHASE_TO_MIDBOSS) {
    if (z->pos.x >= PIXEL(7680)) {
      if (z->pos.y < PIXEL(800)) {
        *(&CAM->boundsX.max) = PIXEL(8400);
      } else {
        *(&CAM->boundsX.max) = MAX_X;
      }
    }
    if (z->pos.x >= PIXEL(8416)) {
      StageRun_SetCheckpoint(VOCP_BEFORE_MIDBOSS);
      p->stageEventPhase = VOPHASE_MIDBOSS;
    }
  } else if (p->stageEventPhase == VOPHASE_MIDBOSS) {
    if (z->pos.x >= PIXEL(8656)) {
      switch (p->stageEventSubPhase) {
        case VOMB_START: {
          VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][5]);
          SET_FLAG(gRunProgress.progress.flags, FLAG_2);
          LOAD_OBJECT_GRAPHIC(OM067_CROSSBYNE);
          p->data = 0;
          p->work32 = 0;
          gStageRun.stage.volcano[0].crossbyneKillCount = 0;
          p->remainingTimeFrame = 1800;
          gHUD.timeLeft = &p->remainingTimeFrame;
          StageRun_SetCheckpoint(VOCP_MIDBOSS);
          p->stageEventSubPhase++;
          break;
        }
        case VOMB_BATTLE: {
          s16 i;
          // 45 フレームごとにクロスバインを 1 体ずつ出す
          if (p->work32 < 45) {
            p->work32++;
          } else if (p->data < 1000) {
            struct Crossbyne* c = CreateCrossbyne((RANDOM(gRng) % PIXEL(88)) * 2 + PIXEL(8672), RANDOM(gRng) % PIXEL(96) + PIXEL(832), !(p->data & 1));
            gStageRun.stage.volcano[p->data + 1].crossbyne = c;
            if (c != NULL) {
              p->work32 = 0;
              p->data++;
            }
          }
          // 倒されたクロスバインを数える
          for (i = 0; i < p->data; i++) {
            Entity* c = (Entity*)gStageRun.stage.volcano[i + 1].crossbyne;
            if (c != NULL) {
              if (c->mode[0] > ENTITY_DIE) {
                gStageRun.stage.volcano[i + 1].crossbyne = NULL;
              } else if (c->mode[0] >= ENTITY_DIE) {
                gStageRun.stage.volcano[i + 1].crossbyne = NULL;
                gStageRun.stage.volcano[0].crossbyneKillCount++;
              }
            }
          }
          if ((--p->remainingTimeFrame <= 0) || (gStageRun.stage.volcano[0].crossbyneKillCount >= 25)) {
            gHitboxManager.disabled |= HITBOXMAN_DISABLED;
            gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
            if (gStageRun.vm.bgm != MUS_NONE) {
              FadeOutBGM(gStageRun.vm.bgm);
              gStageRun.vm.bgm = MUS_NONE;
            }
            p->work32 = 90;
            p->stageEventSubPhase++;
          }
          break;
        }
        case VOMB_FINISH: {
          if (p->work32 & 0xC) {
            gHUD.timeLeft = &p->remainingTimeFrame;
          } else {
            gHUD.timeLeft = NULL;
          }
          if (p->work32 != 0) {
            p->work32--;
          } else {
            VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][6]);
            gHUD.timeLeft = &p->remainingTimeFrame;
            p->stageEventSubPhase++;
          }
          break;
        }
        case VOMB_END: {
          gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
          gHitboxManager.sweep = 0;
          CLEAR_FLAG(gRunProgress.progress.flags, FLAG_2);
          gHUD.timeLeft = NULL;
          p->stageEventSubPhase = VOMB_START;
          p->stageEventPhase = VOPHASE_AFTER_MIDBOSS;
          break;
        }
      }
    }
  } else if (p->stageEventPhase == VOPHASE_AFTER_MIDBOSS && (z->pos.x >= PIXEL(8896))) {
    SET_FLAG(gRunProgress.progress.flags, FLAG_2);
    StageRun_SetCheckpoint(VOCP_AFTER_MIDBOSS);
    p->stageEventPhase = VOPHASE_TO_GUARDER_ROOM;
  } else if (p->stageEventPhase == VOPHASE_TO_GUARDER_ROOM) {
    *(&CAM->boundsX.min) = PIXEL(8400);
    // ボス部屋の扉に入る
    if (z->pos.x >= PIXEL(11264)) {
      if (IS_MISSION) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
      } else {
        gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
        p->stageEventPhase = VOPHASE_GUARDER_ROOM;
      }
    }
    // ボス部屋の扉を抜ける
    if (z->pos.x >= PIXEL(11296)) {
      gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
      if (gStageRun.vm.bgm != BGM_GUARDER_ROOM) {
        if (gStageRun.vm.bgm != MUS_NONE) {
          FadeOutBGM(gStageRun.vm.bgm);
          gStageRun.vm.bgm = MUS_NONE;
        }
        PlayBGM(BGM_GUARDER_ROOM);
        gStageRun.vm.bgm = BGM_GUARDER_ROOM;
      }
      p->stageEventPhase = VOPHASE_GUARDER_ROOM;
    }
  } else if (p->stageEventPhase == VOPHASE_GUARDER_ROOM && (z->pos.x >= PIXEL(11520))) {
    gHitboxManager.sweep = 0;
    if (IS_MISSION) {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][9]);
    } else {
      VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][15]);
      gStageRun.missionStatus &= ~MISSION_STAY;
    }
    StageRun_SetCheckpoint(VOCP_BOSS);
    p->stageEventPhase = VOPHASE_BOSS_START;
  } else if (p->stageEventPhase == VOPHASE_GUARDER_ROOM_RETRY && (z->pos.x >= PIXEL(11520))) {
    gHitboxManager.sweep = 0;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][10]);
    StageRun_SetCheckpoint(VOCP_BOSS);
    p->stageEventPhase = VOPHASE_BOSS_START;
  } else if (p->stageEventPhase == VOPHASE_BOSS_START) {
    StageRun_SetCheckpoint(VOCP_GUARDER_ROOM);
    p->stageEventPhase = VOPHASE_BOSS;
  } else if (p->stageEventPhase == VOPHASE_BOSS && (gStageRun.missionStatus & MISSION_SUCCESS)) {
    gHitboxManager.disabled |= HITBOXMAN_DISABLED;
    gHitboxManager.sweep |= SWEEP_ALL_ENEMY;
    VM_SetScript(&gStageRun.vm, gStageScriptList[ST_VOLCANO][12]);
    gStageRun.missionStatus &= ~MISSION_SUCCESS;
    gStageRun.vm.active &= ~VM_FLAG1;
    gStageRun.missionStatus |= STOP_TIME_COUNT;
    p->stageEventPhase = VOPHASE_CLEAR;
  } else if (p->stageEventPhase == VOPHASE_DEMO) {
    if (p->work32 != 0) {
      p->work32--;
    } else {
      if (gStageRun.vm.bgm != MUS_NONE) {
        FadeOutBGM(gStageRun.vm.bgm);
        gStageRun.vm.bgm = MUS_NONE;
      }
      gStageRun.vm.transition = TRANSITION_OUT;
      p->stageEventPhase = VOPHASE_DEMO_FADE_OUT;
    }
  } else if (p->stageEventPhase == VOPHASE_DEMO_FADE_OUT) {
    if (gStageRun.vm.transition == TRANSITION_NONE) {
      gStageRun.missionStatus |= STOP_TIME_COUNT;
      gStageRun.missionStatus &= ~MISSION_STAY;
      p->stageEventPhase = VOPHASE_DEMO_END;
    }
  }

  // 決まった場所ではカメラをゼロの進む先へずらす
  if ((z->pos.x >= PIXEL(6288)) && (z->pos.x <= PIXEL(7232))) {
    if (*(&CAM->dx) == 0) {
      if (z->pos.x < PIXEL(6736)) {
        *(&CAM->dx) = PIXEL(64);
      } else {
        *(&CAM->dx) = -PIXEL(64);
      }
      CAM->chaseMode = CHASE_MODE_B2;
      CAM->counter = 0;
    }
  } else if ((z->pos.x >= PIXEL(9648)) && (z->pos.x <= PIXEL(10752))) {
    if (*(&CAM->dx) == 0) {
      if (z->pos.x < PIXEL(10096)) {
        *(&CAM->dx) = PIXEL(64);
      } else {
        *(&CAM->dx) = -PIXEL(64);
      }
      CAM->chaseMode = CHASE_MODE_B2;
      CAM->counter = 0;
    }
  } else if (*(&CAM->dx) != 0) {
    *(&CAM->dx) = 0;
    CAM->chaseMode = CHASE_MODE_B2;
    CAM->counter = 0;
  }
  return 0;
}

s16 Volcano_FreeUpdate(StageRun* p) { return Volcano_MissionUpdate(p); }
