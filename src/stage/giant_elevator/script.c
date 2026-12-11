#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"

static const CameraTemplate Camera_083577f0 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x083577F0

static const CameraTemplate Camera_0835781c = {
  mode : CM1,
  chaseMode : CHASE_MODE_B3,
  target : {PIXEL(5280), PIXEL(3120)},
  boundsX : {0,           MAX_X      },
  boundsY : {0,           MAX_Y      },
};  // 0x0835781C

static const ScriptActorTemplate Entity_08357848 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(608)},
  xflip : DIR_RIGHT,
};  // 0x08357848

static const ScriptActorTemplate Entity_08357858 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(3552), PIXEL(1856)},
  xflip : DIR_RIGHT,
};  // 0x08357858

static const ScriptActorTemplate Entity_08357868 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(4432), PIXEL(1856)},
  xflip : DIR_RIGHT,
};  // 0x08357868

static const ScriptActorTemplate Entity_08357878 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(4912), PIXEL(3168)},
  xflip : DIR_RIGHT,
};  // 0x08357878

static const ScriptActorTemplate Entity_08357888 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(5208), PIXEL(3168)},
  xflip : DIR_RIGHT,
};  // 0x08357888

static const ScriptActorTemplate Entity_08357898 = {
  kind : {ENTITY_BOSS, BOSS_SPEAROOK, 0, 0},
  coords : {PIXEL(3912), PIXEL(1712)},
  xflip : DIR_LEFT,
};  // 0x08357898

static const ScriptActorTemplate Entity_083578a8 = {
  kind : {ENTITY_BOSS, BOSS_TRETISTA, 0, 0},
  coords : {PIXEL(5352), PIXEL(3168)},
  xflip : DIR_LEFT,
};  // 0x083578A8

static const ScriptActorTemplate Entity_083578b8 = {
  kind : {ENTITY_BOSS, BOSS_TRETISTA, 1, 0},
  coords : {PIXEL(5352), PIXEL(3168)},
  xflip : DIR_LEFT,
};  // 0x083578B8

static const ScriptCmd Script_0_083578c8[] = {
    SPAWN(0, Entity_08357848),
    RESET_CAMERA(Camera_083577f0),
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
    PLAY_BGM(183),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083578C8

static const ScriptCmd Script_1_08357950[] = {
    SPAWN(0, Entity_08357848),
    RESET_CAMERA(Camera_083577f0),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(183),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08357950

static const ScriptCmd Script_2_083579b0[] = {
    SPAWN(0, Entity_08357848),
    RESET_CAMERA(Camera_083577f0),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(183),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083579B0

static const ScriptCmd Script_3_08357a08[] = {
    SPAWN(0, Entity_08357858),
    RESET_CAMERA(Camera_083577f0),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(183),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08357A08

static const ScriptCmd Script_4_08357a60[] = {
    SPAWN(1, Entity_08357898),
    WAIT_ZERO_IDLE(),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    CHANGE_CAMERA_MODE(1),
    SET_CHASE_MODE(4),
    SET_CAMERA_TARGET_X(PIXEL(3840)),
    WAIT(60),
    WALK_TO(PIXEL(3768)),
    TURN_RIGHT(0),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    RELEASE_INPUT(),
    PLAY_BGM(189),
    RESUME(1),
    END(),
};  // 0x08357A60

static const ScriptCmd Script_5_08357af8[] = {
    STOP_BGM(),
    WAIT(120),
    WAIT_VM_FLAG_SET(1),
    DESTROY_ENTITY(1),
    PLAY_BGM(183),
    RESUME(1),
    END(),
};  // 0x08357AF8

static const ScriptCmd Script_6_08357b30[] = {
    WAIT_ZERO_IDLE(),
    LOCK_INPUT(),
    WALK_TO(PIXEL(3920)),
    TURN_RIGHT(0),
    SET_STAGE_STATE(0, 9),
    WAIT(600),
    SET_CAMERA_RIGHT(PIXEL(15360)),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};  // 0x08357B30

static const ScriptCmd Script_7_08357b80[] = {
    SPAWN(0, Entity_08357868),
    RESET_CAMERA(Camera_083577f0),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(183),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};  // 0x08357B80

static const ScriptCmd Script_8_08357bd8[] = {
    SPAWN(0, Entity_08357878),
    RESET_CAMERA(Camera_083577f0),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};  // 0x08357BD8

static const ScriptCmd Script_9_08357c30[] = {
    SPAWN(1, Entity_083578a8),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_GELEVATOR_BOSS),
    WALK_TO(PIXEL(5208)),
    EMOTION_BUBBLE(0, 16, -40, 0),
    CHANGE_CAMERA_MODE(1),
    SET_CHASE_MODE(4),
    SET_CAMERA_TARGET_X(PIXEL(5312)),
    WAIT(60),
    SIGNAL_BOSS_INTRO(1),
    WAIT(300),
    CHANGE_CAMERA_MODE(1),
    SET_CHASE_MODE(4),
    SET_CAMERA_TARGET_X(PIXEL(5280)),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_GIANT_ELEVATOR(2)),
    MESSAGE(MSG_GIANT_ELEVATOR(1)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SET_STAGE_STATE(1, 1),
    WARNING_INDICATOR(),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(2),
    SET_CAMERA_LEFT(PIXEL(5064)),
    SET_CAMERA_RIGHT(PIXEL(5496)),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08357C30

static const ScriptCmd Script_10_08357d40[] = {
    SPAWN(1, Entity_083578b8),
    SIGNAL_BOSS_INTRO(1),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_GELEVATOR_BOSS),
    WALK_TO(PIXEL(5208)),
    CHANGE_CAMERA_MODE(1),
    SET_CHASE_MODE(4),
    SET_CAMERA_TARGET_X(PIXEL(5280)),
    WAIT(60),
    CUTSCENE_END(),
    SET_PENDING_MESSAGE(0, MSG_GIANT_ELEVATOR(2)),
    SET_STAGE_STATE(1, 1),
    WARNING_INDICATOR(),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(2),
    SET_CAMERA_LEFT(PIXEL(5064)),
    SET_CAMERA_RIGHT(PIXEL(5496)),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08357D40

static const ScriptCmd Script_11_08357e10[] = {
    SPAWN(0, Entity_08357888),
    SPAWN(1, Entity_083578b8),
    SIGNAL_BOSS_INTRO(1),
    RESET_CAMERA(Camera_0835781c),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_GIANT_ELEVATOR(2)),
    SET_STAGE_STATE(1, 1),
    WARNING_INDICATOR(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_FOCUS(0),
    SET_CHASE_MODE(2),
    SET_CAMERA_LEFT(PIXEL(5064)),
    SET_CAMERA_RIGHT(PIXEL(5496)),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08357E10

static const ScriptCmd Script_12_08357ec0[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    MESSAGE(MSG_GIANT_ELEVATOR(3)),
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
};  // 0x08357EC0

static const ScriptCmd Script_13_08357f80[] = {
    SPAWN(0, Entity_08357848),
    RESET_CAMERA(Camera_083577f0),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(183),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08357F80

static const ScriptCmd Script_14_08357ff8[] = {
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
};  // 0x08357FF8

const ScriptCmd* const gGiantElevatorScriptList[] = {
    [0] = Script_0_083578c8,    // 0x083578C8
    [1] = Script_1_08357950,    // 0x08357950
    [2] = Script_2_083579b0,    // 0x083579B0
    [3] = Script_3_08357a08,    // 0x08357A08
    [4] = Script_4_08357a60,    // 0x08357A60
    [5] = Script_5_08357af8,    // 0x08357AF8
    [6] = Script_6_08357b30,    // 0x08357B30
    [7] = Script_7_08357b80,    // 0x08357B80
    [8] = Script_8_08357bd8,    // 0x08357BD8
    [9] = Script_9_08357c30,    // 0x08357C30
    [10] = Script_10_08357d40,  // 0x08357D40
    [11] = Script_11_08357e10,  // 0x08357E10
    [12] = Script_12_08357ec0,  // 0x08357EC0
    [13] = Script_13_08357f80,  // 0x08357F80
    [14] = Script_14_08357ff8,  // 0x08357FF8
};  // 0x08358088
