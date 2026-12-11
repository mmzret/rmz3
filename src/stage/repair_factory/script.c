#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"
#include "solid_id.h"

static const CameraTemplate Camera_0835023c = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x0835023C

static const CameraTemplate Camera_08350268 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(7016), PIXEL(7312)},
  boundsY : {0,           MAX_Y      },
};  // 0x08350268

static const ScriptActorTemplate Entity_08350294 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(1248)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083502a4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(3712), PIXEL(928)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083502b4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(4432), PIXEL(928)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083502c4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(6832), PIXEL(928)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083502d4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(7064), PIXEL(928)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083502e4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(4512), PIXEL(464)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_083502f4 = {
  kind : {ENTITY_BOSS, BOSS_BEE_SERVER, 0, 0},
  coords : {PIXEL(3960), PIXEL(928)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_08350304 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 0},
  coords : {PIXEL(7208), PIXEL(928)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_08350314 = {
  kind : {ENTITY_BOSS, BOSS_HELLBAT, 0, 0},
  coords : {PIXEL(7208), PIXEL(928)},
  xflip : DIR_LEFT,
};

static const ScriptCmd Script_08350324[] = {
    CUTSCENE_START(CS_REFACTORY_MISSION),
    SPAWN(0, Entity_08350294),
    RESET_CAMERA(Camera_0835023c),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    HIDE_ENTITY(0),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_MISSION_INSTRUCTION),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT(60),
    MESSAGE(MSG_REPAIR_FACTORY(0)),
    WAIT_MSGBOX_END(),
    STOP_BGM(),
    WAIT(15),
    CUTSCENE_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(BGM_REBORN_FACTORY),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083503e4[] = {
    SPAWN(0, Entity_08350294),
    RESET_CAMERA(Camera_0835023c),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(173),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08350444[] = {
    SPAWN(0, Entity_08350294),
    RESET_CAMERA(Camera_0835023c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(173),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0835049c[] = {
    SPAWN(0, Entity_083502a4),
    RESET_CAMERA(Camera_0835023c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(173),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_083504f4[] = {
    SPAWN(1, Entity_083502f4),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    WAIT(8),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    STOP_BGM(),
    WAIT(120),
    SIGNAL_BOSS_INTRO(1),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_MIDDLE_BOSS),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0835056c[] = {
    LOCK_INPUT(),
    STOP_BGM(),
    WAIT(120),
    WAIT_VM_FLAG_SET(1),
    DESTROY_ENTITY(1),
    PLAY_BGM(173),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_083505b4[] = {
    SPAWN(0, Entity_083502b4),
    RESET_CAMERA(Camera_0835023c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(173),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0835060c[] = {
    SPAWN(0, Entity_083502c4),
    RESET_CAMERA(Camera_0835023c),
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

static const ScriptCmd Script_08350664[] = {
    SPAWN(3, Entity_08350304),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_REFACTORY_BOSS),
    WALK_TO(PIXEL(7064)),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(1796096),
    SET_CAMERA_RIGHT(1871872),
    WAIT(75),
    MESSAGE(MSG_REPAIR_FACTORY(2)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_08350314),
    WAIT(60),
    DESTROY_ENTITY(3),
    SET_PENDING_MESSAGE(0, MSG_REPAIR_FACTORY(4)),
    MESSAGE(MSG_REPAIR_FACTORY(3)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(1781760),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0835078c[] = {
    SPAWN(1, Entity_08350314),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_REFACTORY_BOSS),
    WALK_TO(PIXEL(7064)),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(1796096),
    SET_CAMERA_RIGHT(1871872),
    WAIT(60),
    CUTSCENE_END(),
    SET_PENDING_MESSAGE(0, MSG_REPAIR_FACTORY(4)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(1781760),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08350864[] = {
    SPAWN(0, Entity_083502d4),
    SPAWN(1, Entity_08350314),
    RESET_CAMERA(Camera_08350268),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_REPAIR_FACTORY(4)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(1781760),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_08350904[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    MESSAGE(MSG_REPAIR_FACTORY(5)),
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

static const ScriptCmd Script_083509c4[] = {
    SPAWN(0, Entity_083502e4),
    RESET_CAMERA(Camera_0835023c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    PLAY_BGM(173),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08350a04[] = {
    SPAWN(0, Entity_08350294),
    RESET_CAMERA(Camera_0835023c),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(173),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_08350a7c[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    WALK_TO(PIXEL(7136)),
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

const ScriptCmd* const gRepairFactoryScriptList[] = {
    [0] = Script_08350324,
    [1] = Script_083503e4,
    [2] = Script_08350444,
    [3] = Script_0835049c,
    [4] = Script_083504f4,
    [5] = Script_0835056c,
    [6] = Script_083505b4,
    [7] = Script_0835060c,
    [8] = Script_08350664,
    [9] = Script_0835078c,
    [10] = Script_08350864,
    [11] = Script_08350904,
    [12] = Script_083509c4,
    [13] = Script_08350a04,
    [14] = Script_08350a7c,
};  // 0x08350B04
