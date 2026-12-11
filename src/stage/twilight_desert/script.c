#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"

static const CameraTemplate Camera_0835320c = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x0835320C

static const CameraTemplate Camera_08353238 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(4176), MAX_X},
  boundsY : {0,           MAX_Y},
};  // 0x08353238

static const CameraTemplate Camera_08353264 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(8400), MAX_X},
  boundsY : {0,           MAX_Y},
};  // 0x08353264

static const CameraTemplate Camera_08353290 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(8640), PIXEL(8880)},
  boundsY : {PIXEL(480),  MAX_Y      },
};  // 0x08353290

static const ScriptActorTemplate Entity_083532bc = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(608)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083532cc = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(4288), PIXEL(512)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083532dc = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(8512), PIXEL(608)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083532ec = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(8688), PIXEL(608)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083532fc = {
  kind : {ENTITY_BOSS, BOSS_WORMER, 0, 0},
  coords : {PIXEL(4536), PIXEL(608)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_0835330c = {
  kind : {ENTITY_BOSS, BOSS_ANUBIS, 0, 0},
  coords : {PIXEL(8832), PIXEL(608)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_0835331c = {
  kind : {ENTITY_BOSS, BOSS_ANUBIS, 2, 0},
  coords : {PIXEL(8832), PIXEL(608)},
  xflip : DIR_LEFT,
};

static const ScriptCmd Script_0835332c[] = {
    SPAWN(0, Entity_083532bc),
    RESET_CAMERA(Camera_0835320c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT(1),
    HIDE_ENTITY(0),
    WAIT_TRANSITION_END(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT(15),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(176),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083533b4[] = {
    SPAWN(0, Entity_083532bc),
    RESET_CAMERA(Camera_0835320c),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(176),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08353414[] = {
    SPAWN(0, Entity_083532bc),
    RESET_CAMERA(Camera_0835320c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(176),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0835346c[] = {
    SPAWN(1, Entity_083532fc),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    WAIT_ZERO_IDLE(),
    RELEASE_ZERO_POSITION(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(4320)),
    SET_CAMERA_RIGHT(PIXEL(4560)),
    SET_CAMERA_TOP(PIXEL(480)),
    EMOTION_BUBBLE(0, 16, -40, 0),
    STOP_BGM(),
    WAIT(120),
    SIGNAL_BOSS_INTRO(1),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_MIDDLE_BOSS),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_083534fc[] = {
    STOP_BGM(),
    WAIT(120),
    WAIT_VM_FLAG_SET(1),
    DESTROY_ENTITY(1),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(4176)),
    SET_CAMERA_RIGHT(PIXEL(15360)),
    SET_CAMERA_TOP(0),
    PLAY_BGM(176),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0835355c[] = {
    SPAWN(0, Entity_083532cc),
    RESET_CAMERA(Camera_08353238),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(176),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083535b4[] = {
    SPAWN(0, Entity_083532dc),
    RESET_CAMERA(Camera_08353264),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(176),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0835360c[] = {
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    WAIT_ZERO_IDLE(),
    CUTSCENE_START(CS_DESERT_BOSS),
    TURN_RIGHT(0),
    RELEASE_ZERO_POSITION(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(8640)),
    SET_CAMERA_RIGHT(PIXEL(8880)),
    SET_CAMERA_TOP(PIXEL(480)),
    SET_TIME(0),
    WALK_TO(PIXEL(8688)),
    TURN_RIGHT(0),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    SPAWN(1, Entity_0835330c),
    WAIT_ABS(120),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(240),
    SET_PENDING_MESSAGE(0, MSG_TWILIGHT_DESERT(1)),
    MESSAGE(MSG_TWILIGHT_DESERT(0)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(60),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08353714[] = {
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    WAIT_ZERO_IDLE(),
    CUTSCENE_START(CS_DESERT_BOSS),
    TURN_RIGHT(0),
    RELEASE_ZERO_POSITION(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(8640)),
    SET_CAMERA_RIGHT(PIXEL(8880)),
    SET_CAMERA_TOP(PIXEL(480)),
    SET_TIME(0),
    WALK_TO(PIXEL(8688)),
    TURN_RIGHT(0),
    LOCK_INPUT(),
    SPAWN(1, Entity_0835330c),
    WAIT_ABS(120),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(240),
    SET_PENDING_MESSAGE(0, MSG_TWILIGHT_DESERT(1)),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(60),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08353804[] = {
    SPAWN(0, Entity_083532ec),
    SPAWN(1, Entity_0835331c),
    RESET_CAMERA(Camera_08353290),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_TWILIGHT_DESERT(1)),
    SIGNAL_BOSS_INTRO(1),
    WAIT(60),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0835387c[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    MESSAGE(MSG_TWILIGHT_DESERT(2)),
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
    STOP_CAMERA(),
    WAIT(90),
    START_RESULT_SCREEN(),
    WAIT_RESULT_SCREEN_END(),
    END(),
};

static const ScriptCmd Script_08353944[] = {
    SPAWN(0, Entity_083532bc),
    RESET_CAMERA(Camera_0835320c),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(176),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083539bc[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    FORCE_KEY_INPUT(0x0010),
    WAIT(46),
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

// len is 13
const ScriptCmd* const gTwilightDesertScriptList[] = {
    [0] = Script_0835332c,
    [1] = Script_083533b4,
    [2] = Script_08353414,
    [3] = Script_0835346c,
    [4] = Script_083534fc,
    [5] = Script_0835355c,
    [6] = Script_083535b4,
    [7] = Script_0835360c,
    [8] = Script_08353714,
    [9] = Script_08353804,
    [10] = Script_0835387c,
    [11] = Script_08353944,
    [12] = Script_083539bc,
};  // 0x08353A4C
