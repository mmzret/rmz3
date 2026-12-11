#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"
#include "solid_id.h"

static const CameraTemplate Camera_08356674 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x08356674

// 検索部屋に入ってきたときの座標
static const ScriptActorTemplate Entity_083566a0 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(448)},
  xflip : DIR_RIGHT,
};  // 0x083566A0

// 検索画面から戻ってきた時の座標
static const ScriptActorTemplate Entity_083566b0 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(5328), PIXEL(448)},
  xflip : DIR_RIGHT,
};  // 0x083566B0

static const ScriptActorTemplate Entity_083566c0 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(5392), PIXEL(448)},
  xflip : DIR_RIGHT,
};  // 0x083566C0

static const ScriptActorTemplate Entity_083566d0 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(1248)},
  xflip : DIR_RIGHT,
};  // 0x083566D0

static const ScriptActorTemplate Entity_083566e0 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(1792), PIXEL(1248)},
  xflip : DIR_RIGHT,
};  // 0x083566E0

static const ScriptActorTemplate Entity_083566f0 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(1072), PIXEL(1248)},
  xflip : DIR_RIGHT,
};  // 0x083566F0

static const ScriptActorTemplate Entity_08356700 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(2512), PIXEL(1024)},
  xflip : DIR_RIGHT,
};  // 0x08356700

static const ScriptActorTemplate Entity_08356710 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(528), PIXEL(1248)},
  xflip : DIR_RIGHT,
};  // 0x08356710

static const ScriptActorTemplate Entity_08356720 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(1968), PIXEL(1248)},
  xflip : DIR_RIGHT,
};  // 0x08356720

static const ScriptActorTemplate Entity_08356730 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(1248), PIXEL(1248)},
  xflip : DIR_RIGHT,
};  // 0x08356730

static const ScriptActorTemplate Entity_08356740 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(2688), PIXEL(1024)},
  xflip : DIR_RIGHT,
};  // 0x08356740

static const ScriptActorTemplate Entity_08356750 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 23},
  coords : {PIXEL(672), PIXEL(1248)},
  xflip : DIR_LEFT,
};  // 0x08356750

static const ScriptActorTemplate Entity_08356760 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 23},
  coords : {PIXEL(2112), PIXEL(1248)},
  xflip : DIR_LEFT,
};  // 0x08356760

static const ScriptActorTemplate Entity_08356770 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 23},
  coords : {PIXEL(1392), PIXEL(1248)},
  xflip : DIR_LEFT,
};  // 0x08356770

static const ScriptActorTemplate Entity_08356780 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 23},
  coords : {PIXEL(2832), PIXEL(1088)},
  xflip : DIR_LEFT,
};  // 0x08356780

static const ScriptActorTemplate Entity_08356790 = {
  kind : {ENTITY_BOSS, BOSS_VOLTEEL, 0, 0},
  coords : {PIXEL(672), PIXEL(1248)},
  xflip : DIR_LEFT,
};  // 0x08356790

static const ScriptActorTemplate Entity_083567a0 = {
  kind : {ENTITY_BOSS, BOSS_VOLTEEL, 0, 0},
  coords : {PIXEL(2112), PIXEL(1248)},
  xflip : DIR_LEFT,
};  // 0x083567A0

static const ScriptActorTemplate Entity_083567b0 = {
  kind : {ENTITY_BOSS, BOSS_VOLTEEL, 0, 0},
  coords : {PIXEL(1392), PIXEL(1248)},
  xflip : DIR_LEFT,
};  // 0x083567B0

static const ScriptActorTemplate Entity_083567c0 = {
  kind : {ENTITY_BOSS, BOSS_VOLTEEL, 0, 0},
  coords : {PIXEL(2832), PIXEL(1088)},
  xflip : DIR_LEFT,
};  // 0x083567C0

static const ScriptCmd Script_0_083567d0[] = {
    CUTSCENE_START(CS_SUNKEN_LIB_MISSION),
    SPAWN(0, Entity_083566a0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    HIDE_ENTITY(0),
    WAIT_TRANSITION_END(),
    PLAY_BGM(331),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT(60),
    MESSAGE(MSG_SUNKEN_LIB(0)),
    WAIT_MSGBOX_END(),
    STOP_BGM(),
    WAIT(15),
    CUTSCENE_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(182),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083567D0

static const ScriptCmd Script_1_08356890[] = {
    SPAWN(0, Entity_083566a0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(182),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08356890

static const ScriptCmd Script_2_083568f0[] = {
    SPAWN(0, Entity_083566a0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(182),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083568F0

static const ScriptCmd Script_3_08356948[] = {
    CUTSCENE_START(CS_SUNKEN_LIB_SEARCH),
    FORCE_KEY_INPUT(0x0010),
    WAIT_AREA_CHANGE(),
    WALK_TO(PIXEL(5328)),
    LOCK_INPUT(),
    MESSAGE(MSG_SUNKEN_LIB(1)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    CUTSCENE_END(),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};  // 0x08356948

static const ScriptCmd Script_4_083569a8[] = {
    SPAWN(0, Entity_083566b0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(182),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083569A8

static const ScriptCmd Script_5_083569f0[] = {
    SPAWN(0, Entity_083566c0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(182),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083569F0

static const ScriptCmd Script_6_08356a48[] = {
    HOLD_ZERO_POSITION(),
    LOCK_INPUT(),
    WAIT_MSGBOX_END(),
    WAIT(15),
    WAIT_ZERO_IDLE(),
    SHOW_PENDING_MESSAGE(0),
    WAIT_MSGBOX_END(),
    WAIT(15),
    SHOW_PENDING_MESSAGE(1),
    WAIT_MSGBOX_END(),
    WAIT(15),
    RELEASE_INPUT(),
    RELEASE_ZERO_POSITION(),
    RESUME(1),
    END(),
};  // 0x08356A48

static const ScriptCmd Script_7_08356ac0[] = {
    SPAWN(0, Entity_083566d0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08356AC0

static const ScriptCmd Script_8_08356b18[] = {
    SPAWN(0, Entity_083566e0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08356B18

static const ScriptCmd Script_9_08356b70[] = {
    SPAWN(0, Entity_083566f0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08356B70

static const ScriptCmd Script_10_08356bc8[] = {
    SPAWN(0, Entity_08356700),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08356BC8

static const ScriptCmd Script_11_08356c20[] = {
    CUTSCENE_START(CS_SUNKEN_LIB_BOSS),
    STOP_BGM(),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(60),
    WALK_TO(PIXEL(528)),
    TURN_RIGHT(0),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    WAIT(16),
    TURN_RIGHT(0),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SPAWN(3, Entity_08356750),
    WAIT(60),
    MESSAGE(MSG_SUNKEN_LIB(12)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_08356790),
    WAIT(60),
    DESTROY_ENTITY(3),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    MESSAGE(MSG_SUNKEN_LIB(13)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_TOP(PIXEL(1088)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08356C20

static const ScriptCmd Script_12_08356d58[] = {
    CUTSCENE_START(CS_SUNKEN_LIB_BOSS),
    STOP_BGM(),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(60),
    WALK_TO(PIXEL(1968)),
    TURN_RIGHT(0),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    WAIT(16),
    TURN_RIGHT(0),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SPAWN(3, Entity_08356760),
    WAIT(60),
    MESSAGE(MSG_SUNKEN_LIB(12)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_083567a0),
    WAIT(60),
    DESTROY_ENTITY(3),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    MESSAGE(MSG_SUNKEN_LIB(13)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_TOP(PIXEL(1088)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08356D58

static const ScriptCmd Script_13_08356e90[] = {
    CUTSCENE_START(CS_SUNKEN_LIB_BOSS),
    STOP_BGM(),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(60),
    WALK_TO(PIXEL(1248)),
    TURN_RIGHT(0),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    WAIT(16),
    TURN_RIGHT(0),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SPAWN(3, Entity_08356770),
    WAIT(60),
    MESSAGE(MSG_SUNKEN_LIB(12)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_083567b0),
    WAIT(60),
    DESTROY_ENTITY(3),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    MESSAGE(MSG_SUNKEN_LIB(13)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_TOP(PIXEL(1088)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08356E90

static const ScriptCmd Script_14_08356fc8[] = {
    CUTSCENE_START(CS_SUNKEN_LIB_BOSS),
    STOP_BGM(),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(60),
    WALK_TO(PIXEL(2688)),
    TURN_RIGHT(0),
    LOCK_INPUT(),
    HOLD_ZERO_POSITION(),
    WAIT(16),
    TURN_RIGHT(0),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SPAWN(3, Entity_08356780),
    WAIT(60),
    MESSAGE(MSG_SUNKEN_LIB(12)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_083567c0),
    WAIT(60),
    DESTROY_ENTITY(3),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    MESSAGE(MSG_SUNKEN_LIB(13)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_BOTTOM(PIXEL(1152)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08356FC8

static const ScriptCmd Script_15_08357100[] = {
    SPAWN(1, Entity_08356790),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_SUNKEN_LIB_BOSS),
    WALK_TO(PIXEL(528)),
    LOCK_INPUT(),
    CUTSCENE_END(),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_TOP(PIXEL(1088)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08357100

static const ScriptCmd Script_16_08357198[] = {
    SPAWN(1, Entity_083567a0),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_SUNKEN_LIB_BOSS),
    WALK_TO(PIXEL(1968)),
    LOCK_INPUT(),
    CUTSCENE_END(),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_TOP(PIXEL(1088)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08357198

static const ScriptCmd Script_17_08357230[] = {
    SPAWN(1, Entity_083567b0),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_SUNKEN_LIB_BOSS),
    WALK_TO(PIXEL(1248)),
    LOCK_INPUT(),
    CUTSCENE_END(),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_TOP(PIXEL(1088)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08357230

static const ScriptCmd Script_18_083572c8[] = {
    SPAWN(1, Entity_083567c0),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_SUNKEN_LIB_BOSS),
    WALK_TO(PIXEL(2688)),
    LOCK_INPUT(),
    CUTSCENE_END(),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_BOTTOM(PIXEL(1152)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x083572C8

static const ScriptCmd Script_19_08357360[] = {
    SPAWN(0, Entity_08356710),
    SPAWN(1, Entity_08356790),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    SIGNAL_BOSS_INTRO(1),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_TOP(PIXEL(1088)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08357360

static const ScriptCmd Script_20_083573f8[] = {
    SPAWN(0, Entity_08356720),
    SPAWN(1, Entity_083567a0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    SIGNAL_BOSS_INTRO(1),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_TOP(PIXEL(1088)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x083573F8

static const ScriptCmd Script_21_08357490[] = {
    SPAWN(0, Entity_08356730),
    SPAWN(1, Entity_083567b0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    SIGNAL_BOSS_INTRO(1),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_TOP(PIXEL(1088)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08357490

static const ScriptCmd Script_22_08357528[] = {
    SPAWN(0, Entity_08356740),
    SPAWN(1, Entity_083567c0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_SUNKEN_LIB(14)),
    SIGNAL_BOSS_INTRO(1),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_BOTTOM(PIXEL(1152)),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08357528

static const ScriptCmd Script_23_083575c0[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    MESSAGE(MSG_SUNKEN_LIB(15)),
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
};  // 0x083575C0

static const ScriptCmd Script_24_08357680[] = {
    SPAWN(0, Entity_083566a0),
    RESET_CAMERA(Camera_08356674),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(182),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08357680

static const ScriptCmd Script_25_083576f8[] = {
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
};  // 0x083576F8

const ScriptCmd* const gSunkenLibraryScriptList[] = {
    [0] = Script_0_083567d0,    // 0x083567D0
    [1] = Script_1_08356890,    // 0x08356890
    [2] = Script_2_083568f0,    // 0x083568F0
    [3] = Script_3_08356948,    // 0x08356948
    [4] = Script_4_083569a8,    // 0x083569A8
    [5] = Script_5_083569f0,    // 0x083569F0
    [6] = Script_6_08356a48,    // 0x08356A48
    [7] = Script_7_08356ac0,    // 0x08356AC0
    [8] = Script_8_08356b18,    // 0x08356B18
    [9] = Script_9_08356b70,    // 0x08356B70
    [10] = Script_10_08356bc8,  // 0x08356BC8
    [11] = Script_11_08356c20,  // 0x08356C20
    [12] = Script_12_08356d58,  // 0x08356D58
    [13] = Script_13_08356e90,  // 0x08356E90
    [14] = Script_14_08356fc8,  // 0x08356FC8
    [15] = Script_15_08357100,  // 0x08357100
    [16] = Script_16_08357198,  // 0x08357198
    [17] = Script_17_08357230,  // 0x08357230
    [18] = Script_18_083572c8,  // 0x083572C8
    [19] = Script_19_08357360,  // 0x08357360
    [20] = Script_20_083573f8,  // 0x083573F8
    [21] = Script_21_08357490,  // 0x08357490
    [22] = Script_22_08357528,  // 0x08357528
    [23] = Script_23_083575c0,  // 0x083575C0
    [24] = Script_24_08357680,  // 0x08357680
    [25] = Script_25_083576f8,  // 0x083576F8
};  // 0x08357788
