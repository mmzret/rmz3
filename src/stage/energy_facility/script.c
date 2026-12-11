#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"
#include "solid_id.h"

static const CameraTemplate Camera_08355364 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x08355364

static const ScriptActorTemplate Entity_08355390 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(448)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083553a0 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(5392), PIXEL(448)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083553b0 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(6112), PIXEL(448)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083553c0 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(11152), PIXEL(288)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083553d0 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(11328), PIXEL(288)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083553e0 = {
  kind : {ENTITY_BOSS, BOSS_REACTOR_CORE, 0, 0},
  coords : {PIXEL(3720), PIXEL(720)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_083553f0 = {
  kind : {ENTITY_BOSS, BOSS_LOCOMO_IF, 0, 0},
  coords : {PIXEL(5640), PIXEL(400)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_08355400 = {
  kind : {ENTITY_BOSS, BOSS_REACTOR_CORE, 1, 0},
  coords : {PIXEL(8520), PIXEL(560)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_08355410 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 21},
  coords : {PIXEL(11472), PIXEL(288)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_08355420 = {
  kind : {ENTITY_BOSS, BOSS_CUBIT, 0, 0},
  coords : {PIXEL(11472), PIXEL(288)},
  xflip : DIR_LEFT,
};

static const ScriptCmd Script_08355430[] = {
    CUTSCENE_START(CS_EFACILITY_MISSION),
    SPAWN(0, Entity_08355390),
    RESET_CAMERA(Camera_08355364),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    HIDE_ENTITY(0),
    WAIT_TRANSITION_END(),
    PLAY_BGM(331),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT(60),
    MESSAGE(MSG_EFACILITY(0)),
    WAIT_MSGBOX_END(),
    STOP_BGM(),
    WAIT(15),
    CUTSCENE_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(BGM_ENERGY_FACTORY),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083554f0[] = {
    SPAWN(0, Entity_08355390),
    RESET_CAMERA(Camera_08355364),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(BGM_ENERGY_FACTORY),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08355550[] = {
    SPAWN(0, Entity_08355390),
    RESET_CAMERA(Camera_08355364),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_ENERGY_FACTORY),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083555a8[] = {
    SPAWN(1, Entity_083553e0),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    WAIT(8),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    SIGNAL_BOSS_INTRO(1),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08355600[] = {
    WAIT_VM_FLAG_SET(1),
    PLAY_SE(SE_UNK_91),
    ADD_QUAKE(2),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08355628[] = {
    SPAWN(0, Entity_083553a0),
    RESET_CAMERA(Camera_08355364),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_ENERGY_FACTORY),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08355680[] = {
    SPAWN(1, Entity_083553f0),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    WAIT(8),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    SIGNAL_BOSS_INTRO(1),
    WAIT(60),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_MIDDLE_BOSS),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_083556f0[] = {
    STOP_BGM(),
    WAIT(60),
    WAIT_VM_FLAG_SET(1),
    PLAY_BGM(BGM_ENERGY_FACTORY),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08355720[] = {
    SPAWN(0, Entity_083553b0),
    RESET_CAMERA(Camera_08355364),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_ENERGY_FACTORY),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08355778[] = {
    SPAWN(1, Entity_08355400),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    WAIT(8),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    SIGNAL_BOSS_INTRO(1),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_083557d0[] = {
    WAIT_VM_FLAG_SET(1),
    PLAY_SE(145),
    ADD_QUAKE(2),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_083557f8[] = {
    SPAWN(0, Entity_083553c0),
    RESET_CAMERA(Camera_08355364),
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

static const ScriptCmd Script_08355850[] = {
    FORCE_KEY_INPUT(0x0010),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_EFACILITY_BOSS),
    WALK_TO(PIXEL(11328)),
    LOCK_INPUT(),
    WAIT(15),
    MESSAGE(MSG_EFACILITY(1)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(75),
    SPAWN(3, Entity_08355410),
    WAIT(60),
    MESSAGE(MSG_EFACILITY(2)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_08355420),
    WAIT(60),
    DESTROY_ENTITY(3),
    SET_PENDING_MESSAGE(0, MSG_EFACILITY(4)),
    MESSAGE(MSG_EFACILITY(3)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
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

static const ScriptCmd Script_08355960[] = {
    SPAWN(1, Entity_08355420),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_GELEVATOR_BOSS),
    WALK_TO(PIXEL(11328)),
    LOCK_INPUT(),
    CUTSCENE_END(),
    SET_PENDING_MESSAGE(0, MSG_EFACILITY(4)),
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

static const ScriptCmd Script_083559e0[] = {
    SPAWN(0, Entity_083553d0),
    SPAWN(1, Entity_08355420),
    RESET_CAMERA(Camera_08355364),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_EFACILITY(4)),
    SIGNAL_BOSS_INTRO(1),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08355a60[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    MESSAGE(MSG_EFACILITY(5)),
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

static const ScriptCmd Script_08355b20[] = {
    SPAWN(0, Entity_08355390),
    RESET_CAMERA(Camera_08355364),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(180),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08355b98[] = {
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

// len is 18
const ScriptCmd* const gEnergyFacilityScriptList[] = {
    [0] = Script_08355430,
    [1] = Script_083554f0,
    [2] = Script_08355550,
    [3] = Script_083555a8,
    [4] = Script_08355600,
    [5] = Script_08355628,
    [6] = Script_08355680,
    [7] = Script_083556f0,
    [8] = Script_08355720,
    [9] = Script_08355778,
    [10] = Script_083557d0,
    [11] = Script_083557f8,
    [12] = Script_08355850,
    [13] = Script_08355960,
    [14] = Script_083559e0,
    [15] = Script_08355a60,
    [16] = Script_08355b20,
    [17] = Script_08355b98,
};  // 0x08355C28
