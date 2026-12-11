#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "player_id.h"
#include "script_macros.h"
#include "solid_id.h"

static const CameraTemplate Camera_083580c4 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x083580C4

static const CameraTemplate Camera_083580f0 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(1800), PIXEL(2040)},
  boundsY : {0,           MAX_Y      },
};  // 0x083580F0

static const CameraTemplate Camera_0835811c = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(3712), PIXEL(3952)},
  boundsY : {0,           MAX_Y      },
};  // 0x0835811C

static const ScriptActorTemplate Entity_08358148 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(352), PIXEL(288)},
  xflip : DIR_RIGHT,
};  // 0x08358148

static const ScriptActorTemplate Entity_08358158 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(432), PIXEL(1088)},
  xflip : DIR_LEFT,
};  // 0x08358158

static const ScriptActorTemplate Entity_08358168 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(1848), PIXEL(432)},
  xflip : DIR_RIGHT,
};  // 0x08358168

static const ScriptActorTemplate Entity_08358178 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(432), PIXEL(1088)},
  xflip : DIR_RIGHT,
};  // 0x08358178

static const ScriptActorTemplate Entity_08358188 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(1552), PIXEL(1648)},
  xflip : DIR_RIGHT,
};  // 0x08358188

static const ScriptActorTemplate Entity_08358198 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(3472), PIXEL(3312)},
  xflip : DIR_RIGHT,
};  // 0x08358198

static const ScriptActorTemplate Entity_083581a8 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(3760), PIXEL(3312)},
  xflip : DIR_RIGHT,
};  // 0x083581A8

static const ScriptActorTemplate Entity_083581b8 = {
  kind : {ENTITY_BOSS, BOSS_PHANTOM, 0, 0},
  coords : {PIXEL(1992), PIXEL(432)},
  xflip : DIR_LEFT,
};  // 0x083581B8

static const Coords32 Coord_083581c8 = {PIXEL(432), PIXEL(1088)};  // 0x083581C8

static const ScriptActorTemplate Entity_083581d0 = {
  kind : {ENTITY_BOSS, BOSS_BABY_ELF, 2, 0},
  coords : {PIXEL(3904), PIXEL(3312)},
  xflip : DIR_LEFT,
};  // 0x083581D0

static const ScriptActorTemplate Entity_083581e0 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_SUB_ARCADIA_WEIL, 0},
  coords : {PIXEL(3832), PIXEL(3312)},
  xflip : DIR_LEFT,
};  // 0x083581E0

static const ScriptCmd Script_0_083581f0[] = {
    SPAWN(0, Entity_08358148),
    RESET_CAMERA(Camera_083580c4),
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
    PLAY_BGM(184),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083581F0

static const ScriptCmd Script_1_08358278[] = {
    SPAWN(0, Entity_08358148),
    RESET_CAMERA(Camera_083580c4),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START_VOICE(),
    WAIT(45),
    PLAY_BGM(184),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08358278

static const ScriptCmd Script_2_083582d8[] = {
    SPAWN(0, Entity_08358148),
    RESET_CAMERA(Camera_083580c4),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(184),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083582D8

static const ScriptCmd Script_3_08358330[] = {
    SPAWN(0, Entity_08358158),
    RESET_CAMERA(Camera_083580c4),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT(1),
    ENTER_CYBERSPACE(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(184),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08358330

static const ScriptCmd Script_4_08358398[] = {
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_SUBARCADIA_46),
    RESET_CAMERA(Camera_083580f0),
    WAIT(1),
    SPAWN(1, Entity_083581b8),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(90),
    SET_PENDING_MESSAGE(0, MSG_SUB_ARCADIA(16)),
    MESSAGE(MSG_SUB_ARCADIA(15)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    WAIT(60),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08358398

static const ScriptCmd Script_5_08358440[] = {
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    RESET_CAMERA(Camera_083580f0),
    WAIT(1),
    SPAWN(1, Entity_083581b8),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(90),
    SET_PENDING_MESSAGE(0, MSG_SUB_ARCADIA(16)),
    SIGNAL_BOSS_INTRO(1),
    WAIT(60),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08358440

static const ScriptCmd Script_6_083584c8[] = {
    SPAWN(0, Entity_08358168),
    SPAWN(1, Entity_083581b8),
    RESET_CAMERA(Camera_083580f0),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    ENTER_CYBERSPACE(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_SUB_ARCADIA(16)),
    SIGNAL_BOSS_INTRO(1),
    WAIT(80),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x083584C8

static const ScriptCmd Script_7_08358550[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    WAIT_ZERO_IDLE(),
    CLEAR_PENDING_MESSAGE(0),
    MESSAGE(MSG_SUB_ARCADIA(17)),
    WAIT_MSGBOX_END(),
    ACTOR_SIGNAL(1, 7, TRUE),
    WAIT_VM_FLAG_SET(1),
    WAIT(60),
    ZERO_TELEPORT_POSE(),
    WAIT(8),
    TELEPORT_ZERO_OUT(),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    WAIT(32),
    DESTROY_ENTITY(1),
    LOAD_COMMON_GRAPHICS(),
    STOP_CAMERA(),
    BACKDROP_COLOR(0xFFFF),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    BACKDROP_COLOR(0),
    SET_ENTITY_COORDS(0, Coord_083581c8),
    TURN_LEFT(0),
    RESET_CAMERA(Camera_083580c4),
    FADE_IN(),
    WAIT(1),
    TELEPORT_ZERO_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(184),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};  // 0x08358550

static const ScriptCmd Script_8_08358668[] = {
    SPAWN(0, Entity_08358178),
    RESET_CAMERA(Camera_083580c4),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(184),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08358668

static const ScriptCmd Script_9_083586c0[] = {
    SPAWN(0, Entity_08358188),
    RESET_CAMERA(Camera_083580c4),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(184),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083586C0

static const ScriptCmd Script_10_08358718[] = {
    SPAWN(0, Entity_08358198),
    RESET_CAMERA(Camera_083580c4),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08358718

static const ScriptCmd Script_11_08358770[] = {
    SPAWN(3, Entity_083581e0),
    FORCE_KEY_INPUT(0x0010),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_SUBARCADIA_47),
    WALK_TO(PIXEL(3688)),
    LOCK_INPUT(),
    EMOTION_BUBBLE(0, 16, -40, 0),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(3640)),
    SET_CAMERA_RIGHT(PIXEL(3952)),
    WAIT(60),
    PLAY_BGM(166),
    WAIT(15),
    MESSAGE(MSG_SUB_ARCADIA(1)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(60),
    MESSAGE(MSG_SUB_ARCADIA(2)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(30),
    ACTOR_SIGNAL(3, 1, TRUE),
    WAIT(30),
    FORCE_KEY_INPUT(0x4010),
    WAIT(15),
    WALK_TO(PIXEL(3760)),
    WAIT(60),
    MESSAGE(MSG_SUB_ARCADIA(3)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    DESTROY_ENTITY(3),
    SPAWN(1, Entity_083581d0),
    EMOTION_BUBBLE(0, 16, -40, 0),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(3712)),
    WAIT(60),
    PLAY_SE(276),
    ACTOR_SIGNAL(1, 6, TRUE),
    WAIT(30),
    ACTOR_SIGNAL(1, 6, FALSE),
    WAIT(15),
    MESSAGE(MSG_SUB_ARCADIA(4)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    PLAY_SE(277),
    ACTOR_SIGNAL(1, 7, TRUE),
    WAIT(30),
    ACTOR_SIGNAL(1, 7, FALSE),
    WAIT(15),
    MESSAGE(MSG_SUB_ARCADIA(5)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    PLAY_SE(276),
    ACTOR_SIGNAL(1, 6, TRUE),
    WAIT(30),
    ACTOR_SIGNAL(1, 6, FALSE),
    WAIT(15),
    MESSAGE(MSG_SUB_ARCADIA(6)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    PLAY_SE(277),
    ACTOR_SIGNAL(1, 7, TRUE),
    WAIT(30),
    ACTOR_SIGNAL(1, 7, FALSE),
    WAIT(15),
    MESSAGE(MSG_SUB_ARCADIA(7)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    SET_PENDING_MESSAGE(0, MSG_SUB_ARCADIA(8)),
    CUTSCENE_END(),
    ACTOR_SIGNAL(1, 0, TRUE),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WALK_TO(PIXEL(3832)),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08358770

static const ScriptCmd Script_12_08358a20[] = {
    FORCE_KEY_INPUT(0x0010),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_SUBARCADIA_47),
    WAIT(10),
    SPAWN(1, Entity_083581d0),
    WALK_TO(PIXEL(3760)),
    LOCK_INPUT(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(3712)),
    SET_CAMERA_RIGHT(PIXEL(3952)),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_SUB_ARCADIA(8)),
    CUTSCENE_END(),
    ACTOR_SIGNAL(1, 0, TRUE),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WALK_TO(PIXEL(3832)),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08358A20

static const ScriptCmd Script_13_08358ae0[] = {
    SPAWN(0, Entity_083581a8),
    SPAWN(1, Entity_083581d0),
    RESET_CAMERA(Camera_0835811c),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SET_PENDING_MESSAGE(0, MSG_MISSILE(10)),
    ACTOR_SIGNAL(1, 0, TRUE),
    WAIT(120),
    WARNING_INDICATOR(),
    WALK_TO(PIXEL(3832)),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08358AE0

static const ScriptCmd Script_14_08358b60[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    WALK_TO(PIXEL(3832)),
    WAIT(15),
    TURN_RIGHT(0),
    WAIT(60),
    PLAY_BGM(169),
    PLAY_SE(276),
    WAIT(45),
    MESSAGE(MSG_SUB_ARCADIA(9)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    PLAY_SE(277),
    WAIT(45),
    MESSAGE(MSG_SUB_ARCADIA(10)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    PLAY_SE(276),
    WAIT(45),
    MESSAGE(MSG_SUB_ARCADIA(11)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    PLAY_SE(277),
    WAIT(45),
    MESSAGE(MSG_SUB_ARCADIA(12)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    STOP_BGM(),
    ACTOR_SIGNAL(1, 7, TRUE),
    WAIT_VM_FLAG_SET(1),
    WAIT(120),
    PLAY_BGM(BGM_ANTAN),
    MESSAGE(MSG_SUB_ARCADIA(13)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    START_TALK(),
    WAIT(45),
    MESSAGE(MSG_SUB_ARCADIA(14)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    STOP_BGM(),
    TELEPORT_ZERO_OUT(),
    WAIT(60),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    STOP_CAMERA(),
    WAIT(60),
    DESTROY_ENTITY(0),
    START_RESULT_SCREEN(),
    WAIT_RESULT_SCREEN_END(),
    END(),
};  // 0x08358B60

static const ScriptCmd Script_15_08358d08[] = {
    SPAWN(0, Entity_08358148),
    RESET_CAMERA(Camera_083580c4),
    LOCK_INPUT(),
    WAIT(1),
    HIDE_ENTITY(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(184),
    SHOW_MISSION_START(),
    WAIT(15),
    TELEPORT_ZERO_IN(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08358D08

static const ScriptCmd Script_16_08358d80[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT_AREA_CHANGE(),
    WALK_TO(PIXEL(3832)),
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
};  // 0x08358D80

const ScriptCmd* const gSubArcadiaScriptList[] = {
    [0] = Script_0_083581f0,    // 0x083581F0
    [1] = Script_1_08358278,    // 0x08358278
    [2] = Script_2_083582d8,    // 0x083582D8
    [3] = Script_3_08358330,    // 0x08358330
    [4] = Script_4_08358398,    // 0x08358398
    [5] = Script_5_08358440,    // 0x08358440
    [6] = Script_6_083584c8,    // 0x083584C8
    [7] = Script_7_08358550,    // 0x08358550
    [8] = Script_8_08358668,    // 0x08358668
    [9] = Script_9_083586c0,    // 0x083586C0
    [10] = Script_10_08358718,  // 0x08358718
    [11] = Script_11_08358770,  // 0x08358770
    [12] = Script_12_08358a20,  // 0x08358A20
    [13] = Script_13_08358ae0,  // 0x08358AE0
    [14] = Script_14_08358b60,  // 0x08358B60
    [15] = Script_15_08358d08,  // 0x08358D08
    [16] = Script_16_08358d80,  // 0x08358D80
};  // 0x08358E08
