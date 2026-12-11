#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"

static const CameraTemplate Camera_0835416c = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x0835416C

static const CameraTemplate Camera_08354198 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(8520), MAX_X},
  boundsY : {0,           MAX_Y},
};  // 0x08354198

static const ScriptActorTemplate Entity_083541c4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(768)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083541d4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(6112), PIXEL(928)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083541e4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(8272), PIXEL(448)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083541f4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(8568), PIXEL(448)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08354204 = {
  kind : {ENTITY_BOSS, BOSS_BLIZZACK, 0, 0},
  coords : {PIXEL(8712), PIXEL(432)},
  xflip : DIR_LEFT,
};

static const ScriptCmd Script_08354214[] = {
    SPAWN(0, Entity_083541c4),
    RESET_CAMERA(Camera_0835416c),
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
    PLAY_BGM(178),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0835429c[] = {
    SPAWN(0, Entity_083541c4),
    RESET_CAMERA(Camera_0835416c),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(178),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083542fc[] = {
    SPAWN(0, Entity_083541c4),
    RESET_CAMERA(Camera_0835416c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(178),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08354354[] = {
    SPAWN(0, Entity_083541d4),
    RESET_CAMERA(Camera_0835416c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(178),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083543ac[] = {
    SET_SPAWN_BOTTOM(PIXEL(480)),
    SPAWN(0, Entity_083541e4),
    RESET_CAMERA(Camera_0835416c),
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

static const ScriptCmd Script_0835440c[] = {
    SPAWN(1, Entity_08354204),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_ICEBASE_BOSS),
    WALK_TO(PIXEL(8568)),
    LOCK_INPUT(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(8520)),
    WAIT(75),
    SET_PENDING_MESSAGE(0, MSG_ICE_BASE(1)),
    MESSAGE(MSG_ICE_BASE(0)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(90),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(8400)),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_083544e4[] = {
    SPAWN(1, Entity_08354204),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_ICEBASE_BOSS),
    WALK_TO(PIXEL(8568)),
    LOCK_INPUT(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(8520)),
    WAIT(75),
    SET_PENDING_MESSAGE(0, MSG_ICE_BASE(1)),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(90),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(8400)),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_083545ac[] = {
    SET_SPAWN_BOTTOM(PIXEL(480)),
    SPAWN(0, Entity_083541f4),
    SPAWN(1, Entity_08354204),
    RESET_CAMERA(Camera_08354198),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_ICE_BASE(1)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(90),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(8400)),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08354654[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    MESSAGE(MSG_ICE_BASE(2)),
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
    WAIT(90),
    START_RESULT_SCREEN(),
    WAIT_RESULT_SCREEN_END(),
    END(),
};

static const ScriptCmd Script_08354714[] = {
    SPAWN(0, Entity_083541c4),
    RESET_CAMERA(Camera_0835416c),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(178),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0835478c[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    WALK_TO(PIXEL(8640)),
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
const ScriptCmd* const gIceBaseScriptList[] = {
    [0] = Script_08354214,
    [1] = Script_0835429c,
    [2] = Script_083542fc,
    [3] = Script_08354354,
    [4] = Script_083543ac,
    [5] = Script_0835440c,
    [6] = Script_083544e4,
    [7] = Script_083545ac,
    [8] = Script_08354654,
    [9] = Script_08354714,
    [10] = Script_0835478c,
};  // 0x08354814
