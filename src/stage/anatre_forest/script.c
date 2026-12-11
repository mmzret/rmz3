#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"

static const CameraTemplate Camera_08353a80 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x08353A80

static const CameraTemplate Camera_08353aac = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(7480), MAX_X},
  boundsY : {0,           MAX_Y},
};  // 0x08353AAC

static const ScriptActorTemplate Entity_08353ad8 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(608)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08353ae8 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(2752), PIXEL(608)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08353af8 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(7312), PIXEL(288)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08353b08 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(7528), PIXEL(288)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08353b18 = {
  kind : {ENTITY_BOSS, BOSS_HANUMACHINE, 0, 0},
  coords : {PIXEL(7672), PIXEL(288)},
  xflip : DIR_LEFT,
};

static const ScriptCmd Script_08353b28[] = {
    SPAWN(0, Entity_08353ad8),
    RESET_CAMERA(Camera_08353a80),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    HIDE_ENTITY(0),
    WAIT_TRANSITION_END(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT(15),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(BGM_FOREST),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08353bb0[] = {
    SPAWN(0, Entity_08353ad8),
    RESET_CAMERA(Camera_08353a80),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(BGM_FOREST),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08353c10[] = {
    SPAWN(0, Entity_08353ad8),
    RESET_CAMERA(Camera_08353a80),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_FOREST),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08353c68[] = {
    SPAWN(0, Entity_08353ae8),
    RESET_CAMERA(Camera_08353a80),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_FOREST),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08353cc0[] = {
    SPAWN(0, Entity_08353af8),
    RESET_CAMERA(Camera_08353a80),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08353d18[] = {
    SPAWN(1, Entity_08353b18),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_ANATRE_BOSS),
    WALK_TO(PIXEL(7528)),
    LOCK_INPUT(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(7480)),
    SET_CAMERA_RIGHT(PIXEL(7760)),
    WAIT(75),
    SET_PENDING_MESSAGE(0, MSG_ANATRE_FOREST(1)),
    MESSAGE(MSG_ANATRE_FOREST(0)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(60),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(7440)),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08353e00[] = {
    SPAWN(1, Entity_08353b18),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_ANATRE_BOSS),
    WALK_TO(PIXEL(7528)),
    LOCK_INPUT(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(7480)),
    SET_CAMERA_RIGHT(PIXEL(7760)),
    WAIT(75),
    SET_PENDING_MESSAGE(0, MSG_ANATRE_FOREST(1)),  // セイギは、われら
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(60),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(7440)),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08353ed8[] = {
    SPAWN(0, Entity_08353b08),
    SPAWN(1, Entity_08353b18),
    SIGNAL_BOSS_INTRO(1),
    RESET_CAMERA(Camera_08353aac),
    SET_CAMERA_RIGHT(PIXEL(7760)),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_ANATRE_FOREST(1)),
    SIGNAL_BOSS_INTRO(1),
    WAIT(60),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(7440)),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08353f80[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    MESSAGE(MSG_ANATRE_FOREST(2)),
    WAIT_MSGBOX_END(),
    SIGNAL_BOSS_DEATH(1),
    WAIT_VM_FLAG_SET(1),
    ZERO_TELEPORT_POSE(),
    WAIT(8),
    TELEPORT_ZERO_OUT(),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    WAIT(32),
    DESTROY_ENTITY(1),
    DESTROY_ENTITY(0),
    LOAD_COMMON_GRAPHICS(),
    STOP_CAMERA(),
    BACKDROP_COLOR(0xFFFF),
    FADE_IN_FROM_WHITE(),
    WAIT(60),
    START_RESULT_SCREEN(),
    WAIT_RESULT_SCREEN_END(),
    END(),
};

static const ScriptCmd Script_08354040[] = {
    SPAWN(0, Entity_08353ad8),
    RESET_CAMERA(Camera_08353a80),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_FOREST),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083540b8[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    WALK_TO(PIXEL(7600)),
    LOCK_INPUT(),
    WAIT(16),
    ZERO_TELEPORT_POSE(),
    WAIT(30),
    TELEPORT_ZERO_OUT(),
    WAIT(60),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    WAIT(30),
    DESTROY_ENTITY(0),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    END(),
};

// len is 11
const ScriptCmd* const gAnatreForestScriptList[] = {
    [0] = Script_08353b28,
    [1] = Script_08353bb0,
    [2] = Script_08353c10,
    [3] = Script_08353c68,
    [4] = Script_08353cc0,
    [5] = Script_08353d18,
    [6] = Script_08353e00,
    [7] = Script_08353ed8,
    [8] = Script_08353f80,
    [9] = Script_08354040,
    [10] = Script_083540b8,
};  // 0x08354140
