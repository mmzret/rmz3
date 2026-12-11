#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"
#include "solid_id.h"

static const CameraTemplate Camera_08355c70 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x08355C70

static const CameraTemplate Camera_08355c9c = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(8160), MAX_X},
  boundsY : {0,           MAX_Y},
};  // 0x08355C9C

static const CameraTemplate Camera_08355cc8 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(13504), PIXEL(13808)},
  boundsY : {0,            MAX_Y       },
};  // 0x08355CC8

static const ScriptActorTemplate Entity_08355cf4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(288)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08355d04 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(8400), PIXEL(1504)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08355d14 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(13312), PIXEL(2368)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08355d24 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(13552), PIXEL(2368)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08355d34 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_RESISTANCE_MOB_58, 0},
  coords : {PIXEL(432), PIXEL(288)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08355d44 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_RESISTANCE_MOB_58, 1},
  coords : {PIXEL(432), PIXEL(288)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_08355d54 = {
  kind : {ENTITY_BOSS, BOSS_WORMER, 1, 0},
  coords : {PIXEL(8280), PIXEL(1552)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_08355d64 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 20},
  coords : {PIXEL(13696), PIXEL(2368)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_08355d74 = {
  kind : {ENTITY_BOSS, BOSS_GLACIERLE, 0, 0},
  coords : {PIXEL(13696), PIXEL(2368)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_08355d84 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_RESISTANCE_MOB_59, 0},
  coords : {PIXEL(13632), PIXEL(2368)},
  xflip : DIR_LEFT,
};

static const ScriptCmd Script_08355d94[] = {
    CUTSCENE_START(CS_SNOWY_PLAINS_MISSION),
    SPAWN(0, Entity_08355cf4),
    SPAWN(3, Entity_08355d34),
    RESET_CAMERA(Camera_08355c70),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    HIDE_ENTITY(0),
    WAIT_TRANSITION_END(),
    PLAY_BGM(331),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT(60),
    EMOTION_BUBBLE(3, 16, -40, 0),
    WAIT(75),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(45),
    MESSAGE(MSG_SNOWY_PLAINS(0)),
    WAIT_MSGBOX_END(),
    STOP_BGM(),
    WAIT(15),
    ACTOR_SIGNAL(3, 1, TRUE),
    WAIT(30),
    CUTSCENE_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(181),
    WAIT_INDICATOR_END(),
    DETACH_ENTITY(3),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08355e94[] = {
    SPAWN(0, Entity_08355cf4),
    SPAWN(3, Entity_08355d44),
    DETACH_ENTITY(3),
    RESET_CAMERA(Camera_08355c70),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(181),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08355f04[] = {
    SPAWN(0, Entity_08355cf4),
    RESET_CAMERA(Camera_08355c70),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(181),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08355f5c[] = {
    SPAWN(1, Entity_08355d54),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    WAIT_ZERO_IDLE(),
    TURN_RIGHT(0),
    RELEASE_ZERO_POSITION(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(8160)),
    SET_CAMERA_RIGHT(PIXEL(8400)),
    EMOTION_BUBBLE(0, 16, -40, 0),
    STOP_BGM(),
    WAIT(120),
    SIGNAL_BOSS_INTRO(1),
    RELEASE_INPUT(),
    PLAY_BGM(189),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08355fec[] = {
    STOP_BGM(),
    WAIT(120),
    WAIT_VM_FLAG_SET(1),
    DESTROY_ENTITY(1),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_RIGHT(PIXEL(15360)),
    PLAY_BGM(181),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0835603c[] = {
    SPAWN(0, Entity_08355d04),
    RESET_CAMERA(Camera_08355c9c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(181),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08356094[] = {
    SPAWN(0, Entity_08355d14),
    RESET_CAMERA(Camera_08355c70),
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

static const ScriptCmd Script_083560ec[] = {
    FORCE_KEY_INPUT(0x0010),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_SNOWY_PLAINS_BOSS),
    WALK_TO(PIXEL(13552)),
    LOCK_INPUT(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(13504)),
    SET_CAMERA_RIGHT(PIXEL(13808)),
    WAIT(75),
    MESSAGE(MSG_SNOWY_PLAINS(1)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(75),
    SPAWN(3, Entity_08355d64),
    WAIT(60),
    MESSAGE(MSG_SNOWY_PLAINS(2)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_08355d74),
    WAIT(60),
    DESTROY_ENTITY(3),
    SET_PENDING_MESSAGE(0, MSG_SNOWY_PLAINS(4)),
    MESSAGE(MSG_SNOWY_PLAINS(3)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(13440)),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0835623c[] = {
    SPAWN(1, Entity_08355d74),
    FORCE_KEY_INPUT(0x0010),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_SNOWY_PLAINS_BOSS),
    WALK_TO(PIXEL(13552)),
    LOCK_INPUT(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(13504)),
    SET_CAMERA_RIGHT(PIXEL(13808)),
    WAIT(60),
    CUTSCENE_END(),
    SET_PENDING_MESSAGE(0, MSG_SNOWY_PLAINS(4)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(13440)),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0835630c[] = {
    SPAWN(1, Entity_08355d74),
    SPAWN(0, Entity_08355d24),
    RESET_CAMERA(Camera_08355cc8),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_SNOWY_PLAINS(4)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(13440)),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_083563ac[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    MESSAGE(MSG_SNOWY_PLAINS(5)),
    WAIT_MSGBOX_END(),
    SIGNAL_BOSS_DEATH(1),
    WAIT_VM_FLAG_SET(1),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    WAIT(32),
    DESTROY_ENTITY(1),
    LOAD_COMMON_GRAPHICS(),
    STOP_CAMERA(),
    BACKDROP_COLOR(0xFFFF),
    FADE_IN_FROM_WHITE(),
    WAIT(90),
    START_RESULT_SCREEN(),
    WAIT_RESULT_SCREEN_END(),
    DESTROY_ENTITY(0),
    WAIT(2),
    LOCK_MENU(),
    END(),
};

static const ScriptCmd Script_08356464[] = {
    UNLOCK_MENU(),
    CUTSCENE_START(CS_SNOWY_PLAINS_AFTER_BOSS),
    SPAWN(0, Entity_08355d24),
    RESET_CAMERA(Camera_08355cc8),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_ANTAN),
    SPAWN(3, Entity_08355d84),
    WAIT(150),
    MESSAGE(MSG_SNOWY_PLAINS(6)),
    WAIT_MSGBOX_END(),
    WAIT(30),
    MESSAGE(MSG_SNOWY_PLAINS(7)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    STOP_BGM(),
    ZERO_TELEPORT_POSE(),
    WAIT(30),
    TELEPORT_ZERO_OUT(),
    WAIT(60),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    CUTSCENE_END(),
    DESTROY_ENTITY(3),
    DESTROY_ENTITY(0),
    END(),
};

static const ScriptCmd Script_0835653c[] = {
    SPAWN(0, Entity_08355cf4),
    RESET_CAMERA(Camera_08355c70),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(181),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083565b4[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    WALK_TO(PIXEL(13624)),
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

const ScriptCmd* const gSnowyPlainsScriptList[] = {
    [0] = Script_08355d94,
    [1] = Script_08355e94,
    [2] = Script_08355f04,
    [3] = Script_08355f5c,
    [4] = Script_08355fec,
    [5] = Script_0835603c,
    [6] = Script_08356094,
    [7] = Script_083560ec,
    [8] = Script_0835623c,
    [9] = Script_0835630c,
    [10] = Script_083563ac,
    [11] = Script_08356464,
    [12] = Script_0835653c,
    [13] = Script_083565b4,
};  // 0x0835663C
