#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"
#include "solid_id.h"

static const CameraTemplate Camera_0834f578 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x0834F578

static const CameraTemplate Camera_0834f5a4 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X     },
  boundsY : {0, PIXEL(480)},
};  // 0x0834F5A4

static const CameraTemplate Camera_0834f5d0 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(848), MAX_X},
  boundsY : {0,          MAX_Y},
};  // 0x0834F5D0

static const ScriptActorTemplate Entity_0834f5fc = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(448)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834f60c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(960), PIXEL(448)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834f61c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(6592), PIXEL(928)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834f62c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(6768), PIXEL(928)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834f63c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(7312), PIXEL(928)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834f64c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(11152), PIXEL(768)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834f65c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(11328), PIXEL(768)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834f66c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(2480), PIXEL(576)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834f67c = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_OCEAN_DARK_ELF, 0},
  coords : {PIXEL(320), PIXEL(352)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_0834f68c = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_OCEAN_CHILDRE, 0},
  coords : {PIXEL(1104), PIXEL(480)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834f69c = {
  kind : {ENTITY_SOLID, 55, 0, 0},
  coords : {PIXEL(1184), PIXEL(480)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_0834f6ac = {
  kind : {ENTITY_BOSS, BOSS_PANTHEON_AQUA_MOD, 0, 0},
  coords : {PIXEL(6840), PIXEL(928)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_0834f6bc = {
  kind : {ENTITY_BOSS, BOSS_PANTHEON_AQUA_MOD, 1, 0},
  coords : {PIXEL(6840), PIXEL(928)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_0834f6cc = {
  kind : {ENTITY_SOLID, 55, 1, 0},
  coords : {PIXEL(7360), PIXEL(480)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_0834f6dc = {
  kind : {ENTITY_BOSS, BOSS_CHILDRE, 0, 0},
  coords : {PIXEL(11472), PIXEL(768)},
  xflip : DIR_LEFT,
};

static const ScriptCmd Script_0834f6ec[] = {
    CUTSCENE_START(CS_OCEAN_MISSION),
    SPAWN(0, Entity_0834f5fc),
    RESET_CAMERA(Camera_0834f5a4),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    SPAWN(3, Entity_0834f67c),
    HIDE_ENTITY(0),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_MISSION_INSTRUCTION),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT(60),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(75),
    DESTROY_ENTITY(3),
    MESSAGE(MSG_OCEAN(0)),
    WAIT_MSGBOX_END(),
    STOP_BGM(),
    WAIT(15),
    CUTSCENE_END(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_BOTTOM(2621440),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(172),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834f7e4[] = {
    SPAWN(0, Entity_0834f5fc),
    RESET_CAMERA(Camera_0834f578),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(172),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834f844[] = {
    SPAWN(0, Entity_0834f5fc),
    RESET_CAMERA(Camera_0834f578),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(172),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834f89c[] = {
    CUTSCENE_START(CS_MEET_CHILDRE),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    WAIT_ZERO_IDLE(),
    RELEASE_ZERO_POSITION(),
    TURN_RIGHT(0),
    SPAWN(3, Entity_0834f69c),
    SPAWN(4, Entity_0834f68c),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(233472),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(75),
    EMOTION_BUBBLE(4, 16, -28, 0),
    WAIT(75),
    ACTOR_SIGNAL(4, 0, TRUE),
    WAIT(45),
    MESSAGE(MSG_OCEAN(3)),  // なんだ、オマエは？
    WAIT_MSGBOX_END(),
    WAIT(15),
    CHANGE_CAMERA_MODE(1),
    SET_CHASE_MODE(4),
    SET_CAMERA_TARGET_X(PIXEL(1120)),
    SET_CAMERA_TARGET_Y(PIXEL(480)),
    WAIT(60),
    ACTOR_SIGNAL(4, 0, FALSE),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    ACTOR_SIGNAL(3, 0, FALSE),
    WAIT(45),
    DESTROY_ENTITY(4),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(217088),
    WAIT(60),
    MESSAGE(MSG_OCEAN(4)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 1, TRUE),
    CUTSCENE_END(),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834f9f4[] = {
    SPAWN(0, Entity_0834f60c),
    RESET_CAMERA(Camera_0834f5d0),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SPAWN(3, Entity_0834f69c),
    PLAY_BGM(172),
    ACTOR_SIGNAL(3, 1, TRUE),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834fa4c[] = {
    SPAWN(0, Entity_0834f60c),
    RESET_CAMERA(Camera_0834f5d0),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(172),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    SPAWN(3, Entity_0834f69c),
    ACTOR_SIGNAL(3, 1, TRUE),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834fab4[] = {
    SPAWN(0, Entity_0834f61c),
    RESET_CAMERA(Camera_0834f578),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(172),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834fb0c[] = {
    DESTROY_ENTITY(3),
    SPAWN(1, Entity_0834f6ac),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_OCEAN_MIDBOSS),
    WALK_TO(1732608),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(75),
    PLAY_BGM(223),
    MESSAGE(MSG_OCEAN(8)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(1, 1, TRUE),
    WAIT(30),
    MESSAGE(MSG_OCEAN(9)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(1, 2, TRUE),
    WAIT(300),
    MESSAGE(MSG_OCEAN(10)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(1, 3, TRUE),
    STOP_BGM(),
    WAIT(120),
    PLAY_BGM(BGM_ANTAN),
    WAIT(190),
    FORCE_KEY_INPUT(0x00002000),
    WAIT(40),
    LOCK_INPUT(),
    WAIT(10),
    MESSAGE(MSG_OCEAN(11)),
    WAIT_MSGBOX_END(),
    STOP_BGM(),
    WAIT(60),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    WAIT(60),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_MIDDLE_BOSS),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834fc64[] = {
    SPAWN(1, Entity_0834f6bc),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_OCEAN_MIDBOSS),
    WALK_TO(PIXEL(6768)),
    LOCK_INPUT(),
    WAIT(60),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_MIDDLE_BOSS),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834fccc[] = {
    SPAWN(0, Entity_0834f62c),
    SPAWN(1, Entity_0834f6bc),
    RESET_CAMERA(Camera_0834f578),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SIGNAL_BOSS_INTRO(1),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_MIDDLE_BOSS),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834fd24[] = {
    LOCK_INPUT(),
    STOP_BGM(),
    WAIT(120),
    WAIT_VM_FLAG_SET(1),
    DESTROY_ENTITY(1),
    SPAWN(3, Entity_0834f6cc),
    ACTOR_SIGNAL(3, 1, TRUE),
    PLAY_BGM(172),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834fd7c[] = {
    SPAWN(0, Entity_0834f63c),
    RESET_CAMERA(Camera_0834f578),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(172),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    SPAWN(3, Entity_0834f6cc),
    ACTOR_SIGNAL(3, 1, TRUE),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834fde4[] = {
    SPAWN(0, Entity_0834f64c),
    RESET_CAMERA(Camera_0834f578),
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

static const ScriptCmd Script_0834fe3c[] = {
    SPAWN(1, Entity_0834f6dc),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_OCEAN_BOSS),
    WALK_TO(PIXEL(11328)),
    LOCK_INPUT(),
    WAIT(30),
    SET_PENDING_MESSAGE(0, MSG_OCEAN(13)),
    MESSAGE(MSG_OCEAN(12)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834fee4[] = {
    SPAWN(1, Entity_0834f6dc),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_OCEAN_BOSS),
    WALK_TO(PIXEL(11328)),
    LOCK_INPUT(),
    CUTSCENE_END(),
    SET_PENDING_MESSAGE(0, MSG_OCEAN(13)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834ff6c[] = {
    SPAWN(0, Entity_0834f65c),
    SPAWN(1, Entity_0834f6dc),
    RESET_CAMERA(Camera_0834f578),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_OCEAN(13)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834ffec[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    MESSAGE(MSG_OCEAN(14)),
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

static const ScriptCmd Script_083500ac[] = {
    SPAWN(0, Entity_0834f66c),
    RESET_CAMERA(Camera_0834f578),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    PLAY_BGM(172),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083500ec[] = {
    SPAWN(0, Entity_0834f5fc),
    RESET_CAMERA(Camera_0834f578),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(172),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08350164[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    WALK_TO(PIXEL(11400)),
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

// clang-format off
const ScriptCmd* const gOceanScriptList[] = {
    [0] = Script_0834f6ec,
    [1] = Script_0834f7e4,
    [2] = Script_0834f844,
    [3] = Script_0834f89c,
    [4] = Script_0834f9f4,
    [5] = Script_0834fa4c,
    [6] = Script_0834fab4,
    [7] = Script_0834fb0c,
    [8] = Script_0834fc64,
    [9] = Script_0834fccc,
    [10] = Script_0834fd24,
    [11] = Script_0834fd7c,
    [12] = Script_0834fde4,
    [13] = Script_0834fe3c,
    [14] = Script_0834fee4,
    [15] = Script_0834ff6c,
    [16] = Script_0834ffec,
    [17] = Script_083500ac,
    [18] = Script_083500ec,
    [19] = Script_08350164,
};  // 0x083501EC
// clang-format on
