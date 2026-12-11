#include "stagerun.h"

#include "boss_id.h"
#include "camera.h"
#include "game.h"
#include "game/play.h"
#include "gfx.h"
#include "global.h"
#include "hitbox.h"
#include "hud.h"
#include "palette.h"
#include "palette_animation.h"
#include "player.h"
#include "player/zero.h"
#include "progress.h"
#include "quake.h"
#include "renderer.h"
#include "score.h"
#include "spawn.h"
#include "stage/anatre_forest.h"
#include "stage/area_x2.h"
#include "stage/energy_facility.h"
#include "stage/giant_elevator.h"
#include "stage/ice_base.h"
#include "stage/missile_factory.h"
#include "stage/ocean.h"
#include "stage/old_residential.h"
#include "stage/repair_factory.h"
#include "stage/resistance_base.h"
#include "stage/snowy_plains.h"
#include "stage/spacecraft.h"
#include "stage/sub_arcadia.h"
#include "stage/sunken_library.h"
#include "stage/twilight_desert.h"
#include "stage/volcano.h"
#include "stage/weil_labo.h"
#include "vm.h"
#include "world.h"

StageRun gStageRun;  // 0x0x0202FE60

extern const ScriptCmd Script_MissionFail[];
extern const ScriptCmd Script_MissionFail2[];

void SecretDisk_ClearStageDisks(void);

static bool32 CheckMissionFail(StageRun*);
static void trySkipEventScene(void*);

const u8 gStageID8s[STAGE_COUNT] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17};
const u32 gStageID32s[STAGE_COUNT] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17};

const StageRunFunc gMissionUpdate[STAGE_COUNT] = {
    Stage0_MissionUpdate,
    Spacecraft_MissionUpdate,
    Volcano_MissionUpdate,
    Ocean_MissionUpdate,
    RepairFactory_MissionUpdate,
    OldResidential_MissionUpdate,
    MissileFactory_MissionUpdate,
    TwilightDesert_MissionUpdate,
    AnatreForest_MissionUpdate,
    IceBase_MissionUpdate,
    AreaX2_MissionUpdate,
    EnergyFacility_MissionUpdate,
    SnowyPlains_MissionUpdate,
    SunkenLibrary_MissionUpdate,
    GiantElevator_MissionUpdate,
    SubArcadia_MissionUpdate,
    WeilLabo_MissionUpdate,
    ResistanceBase_StageRunUpdate,
};

const StageRunFunc gFreerunUpdate[STAGE_COUNT] = {
    Stage0_MissionUpdate,
    Spacecraft_FreeUpdate,
    Volcano_FreeUpdate,
    Ocean_FreeUpdate,
    RepairFactory_FreeUpdate,
    OldResidential_FreeUpdate,
    MissileFactory_FreeUpdate,
    TwilightDesert_FreeUpdate,
    AnatreForest_FreeUpdate,
    IceBase_FreeUpdate,
    AreaX2_FreeUpdate,
    EnergyFacility_FreeUpdate,
    SnowyPlains_FreeUpdate,
    SunkenLibrary_FreeUpdate,
    GiantElevator_FreeUpdate,
    SubArcadia_FreeUpdate,
    WeilLabo_MissionUpdate,
    ResistanceBase_StageRunUpdate,
};

static const u8 gStageMissionBitTable[STAGE_COUNT] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17};

static const CameraTemplate gDefaultCameraTemplate = {};

void StageRun_Init(u8 stageID) { StageRun_Load(stageID, 0); }

void StageRun_Load(u8 stageID, u8 checkPoint) {
  gStageRun.id = stageID;
  gStageRun.checkpoint = checkPoint;
  gStageRun.checkpointResultScreen = 0xFF;
  gStageRun.unk_0a = 0;
  FUN_080322c4(&gGameState.save.status);
  MissionScore_Reset(stageID, &gGameState.save.totalScore);

  if (!(gClearedMissions & (1 << gStageMissionBitTable[stageID]))) {
    CLEAR_FLAG(gGameState.save.progress.flags, IS_FREERUN);
  } else {
    SET_FLAG(gGameState.save.progress.flags, IS_FREERUN);
  }

  Progress_Load(stageID, &gGameState.save.progress);
  SecretDisk_ClearStageDisks();

  MemCopy32(&gGameState.save.status, &gGameState.save.playerAsset, sizeof(PlayerAsset));

  gGameState.save.savedRank = (gScore.total)->rank;
  Progress_Store(&gGameState.save.savedProgress);

  MemCopy32(gGameState.save.disk, gGameState.save.savedDisk, sizeof(gGameState.save.disk));
  MemCopy32(gGameState.save.elf, gGameState.save.savedElf, sizeof(gGameState.save.elf));
}

void StageRun_Clear(Renderer* r) {
  const u8 id = gStageRun.id;
  gStageRun.checkpointResultScreen = 0xFF;
  gStageRun.frame = 0;
  gStageRun.renderer = r;
  gStageRun.missionStatus = 0;
  gStageRun.stageEventSubPhase = 0;
  gStageRun.stageEventPhase = 0;
  gStageRun.remainingTimeFrame = -1;
  ClearQuakeManager();
  Camera_Reset(CAM, &gDefaultCameraTemplate, r);
  World_Reset(gStageID32s[id], &CAM->pos);

  if (!(gClearedMissions & (1 << gStageMissionBitTable[id]))) {
    Spawn_Init(gStageID8s[id], FALSE);
  } else {
    Spawn_Init(gStageID8s[id], TRUE);
  }
  VM_Init(&gStageRun.vm, id);
}

// 0x0801A068
bool32 StageRun_Update(bool8 paused) {
  bool32 exit = FALSE;
  bool32 running = FALSE;
  if (paused) {
    return FALSE;
  }

  {
    bool32 cameraEnabled;
    gStageRun.frame++;

    cameraEnabled = CAM->mode != CM0_DISABLED;
    do {
      if (!CheckMissionFail(&gStageRun)) {
        if (!(gStageRun.vm.active & VM_ACTIVE)) {
          if (FLAG(gRunProgress.progress.flags, IS_FREERUN)) {
            (gFreerunUpdate[gStageRun.id])(&gStageRun);
          } else {
            (gMissionUpdate[gStageRun.id])(&gStageRun);
          }
        } else {
          running = TRUE;
        }
      }

      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        exit = !(gStageRun.missionStatus & MISSION_STAY);
      }

      if (VM_Update(&gStageRun.vm)) {
        exit = !(gStageRun.missionStatus & MISSION_STAY);
      } else {
        running = FALSE;
        trySkipEventScene(&gStageRun);
      }
    } while (running);

    if (!paused) {  // paused が TRUE のときは早期リターンしてるので、 ここでは paused は絶対 FALSE なので、条件は常に真
      Camera_Update(CAM);
      // Update objects
      MemCopy32(gWorld.map.colliders, gWorld.map.collidersPrev, gWorld.map.colliderLen * sizeof(Collider));
      gWorld.map.colliderLenPrev = gWorld.map.colliderLen;
      gWorld.map.colliderLen = 0;
      if (CAM->mode != CM0_DISABLED) World_Update(&CAM->pos);
    }
    StageRun_ApplyGiantElf(&gStageRun);
    if (cameraEnabled && (CAM->mode != CM0_DISABLED)) Spawn_Update(&CAM->pos);
  }
  return exit;
}

/**
 * @note 0x0801A1E8
 */
void StageRun_Render(bool8 paused) {
  Renderer* r = gStageRun.renderer;

  if (!paused) {
    Camera_Shake(CAM);
  }
  if (CAM->mode != CM0_DISABLED) {
    World_Draw(r);  // -> RenderTask_World
  }
  VM_Render(&gStageRun.vm);  // wipe by "Z" and print string (if any)
  Camera_Render(CAM);
}

// ミッションの終了状況を見てフラグを立てる
// Play_EndRun からのみ呼び出される
void StageRun_End(void) {
  World_Exit();
  VM_Exit(&gStageRun.vm);
  RemoveAllPaletteAnimations();

  if (!(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    if (gClearedMissions & (1 << ST_SPACECRAFT)) {
      SET_FLAG(gRunProgress.progress.flags, FLAG_SPACECRAFT_DONE);
    }
    if ((gClearedMissions & ((1 << ST_OLD_RESIDENTIAL) | (1 << ST_REPAIR_FACTORY) | (1 << ST_OCEAN) | (1 << ST_VOLCANO))) == ((1 << ST_OLD_RESIDENTIAL) | (1 << ST_REPAIR_FACTORY) | (1 << ST_OCEAN) | (1 << ST_VOLCANO))) {
      SET_FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE);  // First 4 missions
    }
    if (gClearedMissions & (1 << ST_MISSILE_FACTORY)) {
      SET_FLAG(gRunProgress.progress.flags, FLAG_MISSILE_DONE);
    }
    if ((gClearedMissions & ((1 << ST_ICE_BASE) | (1 << ST_ANATRE_FOREST) | (1 << ST_TWILIGHT_DESERT))) == ((1 << ST_ICE_BASE) | (1 << ST_ANATRE_FOREST) | (1 << ST_TWILIGHT_DESERT))) {
      SET_FLAG(gRunProgress.progress.flags, FLAG_MID3_DONE);  // Medium 3 missions
    }
    if (gClearedMissions & (1 << ST_AREA_X2)) {
      SET_FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE);
    }
    if ((gClearedMissions & ((1 << ST_GIANT_ELEVATOR) | (1 << ST_SUNKEN_LIBRARY) | (1 << ST_SNOWY_PLAINS) | (1 << ST_E_FACILITY))) == ((1 << ST_GIANT_ELEVATOR) | (1 << ST_SUNKEN_LIBRARY) | (1 << ST_SNOWY_PLAINS) | (1 << ST_E_FACILITY))) {
      SET_FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE);  // Later 4 missions
    }
    if (gClearedMissions & (1 << ST_SUB_ARCADIA)) {
      SET_FLAG(gRunProgress.progress.flags, FLAG_SUBARCADIA_DONE);
    }
    Progress_Store(&gGameState.save.progress);
  } else {
    Progress_Load((u8)gStageRun.id, &gGameState.save.progress);
  }
  StoreZeroStatus(gGameState.z2, &gGameState.save.status);
  FUN_080322c4(&gGameState.save.status);
}

void StageRun_SetCheckpoint(u8 cp) {
  gStageRun.checkpoint = cp;
  gStageRun.checkpointResultScreen = 0xFF;
  Progress_Store(&gGameState.save.progress);
  StoreZeroStatus(gGameState.z2, &gGameState.save.status);
}

// リザルト画面の前にカットシーンがある場合、カットシーンをスキップすると後続のリザルト画面を呼ぶコマンドもスキップしてしまうので、それを防ぐための(割と強引な)処理と思われる
void StageRun_SetResultCheckpoint(u8 cp) {
  gStageRun.checkpointResultScreen = cp;
  Progress_Store(&gGameState.save.progress);
  StoreZeroStatus(gGameState.z2, &gGameState.save.status);
}

// ハンマーガなどのサイバーエルフの適用(ついでにストパーラ系のエルフの適用終了)
void StageRun_ApplyGiantElf(StageRun* p) {
  Boss* boss = (Boss*)(p->vm).actors[1].entity;
  if (boss != NULL) {
    if (gTimeElfTimer != 0) {
      CLEAR_FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED);
      TurnUpBGM();
      gTimeElfTimer = 0;
    }
    StopSound(SE_TIME_ELF);
    StopSound(SE_TIME_ELF_HURRY);

    if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE) && FLAG(gRunProgress.progress.flags, GIANT_ELF_ENABLED)) {
      if (boss->kind == ENTITY_BOSS) {
        const u8 id = boss->id;
        if (id != BOSS_MEGAMILPA) {
          if (id != BOSS_WORMER) {
            if (id != BOSS_BEE_SERVER) {
              if (id != BOSS_PANTHEON_AQUA_MOD) {
                if (id != BOSS_LOCOMO_IF) {
                  if (id != BOSS_PHANTOM) {
                    if (id != BOSS_REACTOR_CORE) {
                      if (id != BOSS_SPEAROOK) {
                        if (boss->flags & HAS_HITBOX) {
                          (boss->body).hp = ((u16)(boss->body).hp + 1) >> 1;
                          CLEAR_FLAG(gRunProgress.progress.flags, GIANT_ELF_ENABLED);
                          CLEAR_FLAG((&gGameState.save.progress)->flags, GIANT_ELF_ENABLED);
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }
}

static bool32 CheckMissionFail(StageRun* p) {
  const ScriptCmd* c;
  Player* z = (Player*)(p->vm).actors[0].entity;
  if ((z != NULL) && ((((z->body).status & BODY_STATUS_DEAD) || ((z->body).hp == 0)))) {
    gStageRun.missionStatus &= ~MISSION_STAY;
    gStageRun.missionStatus |= MISSION_PLAYER_DEAD;
  }

  if (!(gStageRun.missionStatus & MISSION_STAY)) {
    if (gStageRun.missionStatus & MISSION_PLAYER_DEAD) {
      gHitboxManager.disabled |= HITBOXMAN_DISABLED;
      gHUD.timeLeft = NULL;
      c = (p->vm).start;
      if ((c != Script_MissionFail) && (c != Script_MissionFail2)) {
        if (gStageRun.vm.transition != TRANSITION_NONE) {
          VM_SetScript(&gStageRun.vm, Script_MissionFail2);
        } else {
          VM_SetScript(&gStageRun.vm, Script_MissionFail);
        }
      }
      return TRUE;
    }
  }
  return FALSE;
}

static void trySkipEventScene(void* _) {
  GameState* g = &gGameState;

  if ((gInput[0].pressed & START_BUTTON) && (gStageRun.missionStatus & SKIPPABLE_CUTSCENE)) {
    if (gStageRun.checkpointResultScreen != 0xFF) {
      gStageRun.checkpoint = gStageRun.checkpointResultScreen;
    }
    CopyPlayerMaxHPChargeOnSkipEventScene(g->z2, &(g->save).status);
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_BLACK;
    SetGameMode(g, GAMEMODE(SCENE_PLAY, PLAY_STATE_SKIP_EVENT, 0, 0));
  }
}

s16 Stage0_MissionUpdate(StageRun* p) {
  if (p->stageEventPhase == 0) {
    gStageRun.missionStatus |= MISSION_STAY;
    VM_SetScript(&gStageRun.vm, *gStageScriptList[p->id]);
    p->stageEventPhase = 1;
  }
  return 0;
}
