#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"
#include "solid_id.h"

static const CameraTemplate Camera_0834ecfc = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x0834ECFC

static const ScriptActorTemplate Entity_0834ed28 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(608)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834ed38 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(7744), PIXEL(448)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834ed48 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(8512), PIXEL(928)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834ed58 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(8992), PIXEL(928)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834ed68 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(11392), PIXEL(448)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834ed78 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(11568), PIXEL(448)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834ed88 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(4640), PIXEL(560)},
  xflip : DIR_RIGHT,
};

static const ScriptActorTemplate Entity_0834ed98 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 2},
  coords : {PIXEL(11712), PIXEL(448)},
  xflip : DIR_LEFT,
};

static const ScriptActorTemplate Entity_0834eda8 = {
  kind : {ENTITY_BOSS, BOSS_BLAZIN, 0, 0},
  coords : {PIXEL(11712), PIXEL(448)},
  xflip : DIR_LEFT,
};

static const ScriptCmd Script_0834edb8[] = {
    CUTSCENE_START(CS_VOLCANO_MISSION),
    SPAWN(0, Entity_0834ed28),
    RESET_CAMERA(Camera_0834ecfc),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    HIDE_ENTITY(0),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_MISSION_INSTRUCTION),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT(60),
    MESSAGE(MSG_VOLCANO(0)),
    WAIT_MSGBOX_END(),
    STOP_BGM(),
    WAIT(15),
    CUTSCENE_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(BGM_VOLCANO),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834ee78[] = {
    SPAWN(0, Entity_0834ed28),
    RESET_CAMERA(Camera_0834ecfc),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(BGM_VOLCANO),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834eed8[] = {
    SPAWN(0, Entity_0834ed28),
    RESET_CAMERA(Camera_0834ecfc),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_VOLCANO),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834ef30[] = {
    SPAWN(0, Entity_0834ed38),
    RESET_CAMERA(Camera_0834ecfc),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_VOLCANO),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834ef88[] = {
    SPAWN(0, Entity_0834ed48),
    RESET_CAMERA(Camera_0834ecfc),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_VOLCANO),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834efe0[] = {
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    WAIT(8),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    STOP_BGM(),
    WAIT(120),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_MIDDLE_BOSS),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834f038[] = {
    LOCK_INPUT(),
    WAIT(30),
    PLAY_BGM(BGM_VOLCANO),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};

static const ScriptCmd Script_0834f068[] = {
    SPAWN(0, Entity_0834ed58),
    RESET_CAMERA(Camera_0834ecfc),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_VOLCANO),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834f0c0[] = {
    SPAWN(0, Entity_0834ed68),
    RESET_CAMERA(Camera_0834ecfc),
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

static const ScriptCmd Script_0834f118[] = {
    PLAY_SE(SE_UNK_e0),
    SPAWN(3, Entity_0834ed98),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_VOLCANO_BOSS),
    WALK_TO(PIXEL(11568)),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(75),
    MESSAGE(MSG_VOLCANO(2)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_0834eda8),
    WAIT(60),
    DESTROY_ENTITY(3),
    SET_PENDING_MESSAGE(0, MSG_VOLCANO(4)),
    MESSAGE(MSG_VOLCANO(3)),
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

static const ScriptCmd Script_0834f208[] = {
    PLAY_SE(SE_UNK_e0),
    SPAWN(1, Entity_0834eda8),
    FORCE_KEY_INPUT(DPAD_RIGHT),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_VOLCANO_BOSS),
    WALK_TO(PIXEL(11568)),
    LOCK_INPUT(),
    CUTSCENE_END(),
    SET_PENDING_MESSAGE(0, MSG_VOLCANO(4)),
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

static const ScriptCmd Script_0834f298[] = {
    PLAY_SE(SE_UNK_e0),
    SPAWN(0, Entity_0834ed78),
    SPAWN(1, Entity_0834eda8),
    RESET_CAMERA(Camera_0834ecfc),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_VOLCANO(4)),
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

static const ScriptCmd Script_0834f320[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    MESSAGE(MSG_VOLCANO(5)),
    WAIT_MSGBOX_END(),
    SIGNAL_BOSS_DEATH(1),
    WAIT_VM_FLAG_SET(1),
    ZERO_TELEPORT_POSE(),
    WAIT(8),
    TELEPORT_ZERO_OUT(),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    WAIT(32),
    FADEOUT_SE(90, SE_UNK_e0),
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

static const ScriptCmd Script_0834f3e8[] = {
    SPAWN(0, Entity_0834ed88),
    RESET_CAMERA(Camera_0834ecfc),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    PLAY_BGM(BGM_VOLCANO),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834f428[] = {
    SPAWN(0, Entity_0834ed28),
    RESET_CAMERA(Camera_0834ecfc),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_VOLCANO),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};

static const ScriptCmd Script_0834f4a0[] = {
    PLAY_SE(SE_UNK_e0), FORCE_KEY_INPUT(0xFFFF), STOP_BGM(), WAIT_AREA_CHANGE(), WALK_TO(PIXEL(11640)),   LOCK_INPUT(),    WAIT(16), ZERO_TELEPORT_POSE(), WAIT(30), TELEPORT_ZERO_OUT(), FADEOUT_SE(120, SE_UNK_e0), WAIT(60),
    FADE_OUT(),         WAIT_TRANSITION_END(),   WAIT(30),   DESTROY_ENTITY(0),  RELEASE_ZERO_POSITION(), RELEASE_INPUT(), END(),
};

const ScriptCmd* const gVolcanoScriptList[] = {
    [0] = Script_0834edb8,
    [1] = Script_0834ee78,
    [2] = Script_0834eed8,
    [3] = Script_0834ef30,
    [4] = Script_0834ef88,
    [5] = Script_0834efe0,
    [6] = Script_0834f038,
    [7] = Script_0834f068,
    [8] = Script_0834f0c0,
    [9] = Script_0834f118,
    [10] = Script_0834f208,
    [11] = Script_0834f298,
    [12] = Script_0834f320,
    [13] = Script_0834f3e8,
    [14] = Script_0834f428,
    [15] = Script_0834f4a0,
};  // 0x0834F538
