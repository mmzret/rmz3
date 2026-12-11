#include "boss_id.h"
#include "cutscene.h"
#include "global.h"
#include "messages.h"
#include "pickup_id.h"
#include "player_id.h"
#include "script_macros.h"
#include "solid_id.h"

static const CameraTemplate Camera_08358e4c = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, MAX_Y},
};  // 0x08358E4C

static const CameraTemplate Camera_08358e78 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0,          MAX_X     },
  boundsY : {PIXEL(416), PIXEL(672)},
};  // 0x08358E78

static const CameraTemplate Camera_08358ea4 = {
  mode : CM1,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, MAX_X},
  boundsY : {0, 0    },
};  // 0x08358EA4

static const CameraTemplate Camera_08358ed0 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0,          MAX_X     },
  boundsY : {PIXEL(256), PIXEL(512)},
};  // 0x08358ED0

static const CameraTemplate Camera_08358efc = {
  mode : CM1,
  chaseMode : CHASE_MODE_B3,
  target : {PIXEL(2880), PIXEL(1200)},
  boundsX : {0,           MAX_X      },
  boundsY : {0,           MAX_Y      },
};  // 0x08358EFC

static const CameraTemplate Camera_08358f28 = {
  mode : CM1,
  chaseMode : CHASE_MODE_B3,
  target : {PIXEL(2808), PIXEL(1200)},
  boundsX : {0,           MAX_X      },
  boundsY : {0,           MAX_Y      },
};  // 0x08358F28

static const CameraTemplate Camera_08358f54 = {
  mode : CM1,
  chaseMode : CHASE_MODE_B3,
  target : {PIXEL(1768), PIXEL(560)},
  boundsX : {0,           MAX_X     },
  boundsY : {0,           MAX_Y     },
};  // 0x08358F54

static const CameraTemplate Camera_08358f80 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {PIXEL(7440), PIXEL(7680)},
  boundsY : {0,           MAX_Y      },
};  // 0x08358F80

static const ScriptActorTemplate Zero_08358fac = {
  kind : {ENTITY_PLAYER, 0, 0, 0},
  coords : {PIXEL(352), PIXEL(448)},
  xflip : DIR_RIGHT,
};  // 0x08358FAC

static const ScriptActorTemplate Zero_08358fbc = {
  kind : {ENTITY_PLAYER, 0, 0, 0},
  coords : {PIXEL(3000), PIXEL(560)},
  xflip : DIR_RIGHT,
};  // 0x08358FBC

static const Coords32 Coord_08358fcc = {PIXEL(3000), PIXEL(640)};  // 0x08358FCC

static const ScriptActorTemplate Entity_08358fd4 = {
  kind : {7, 0, 0, 2},
  coords : {PIXEL(3056), PIXEL(560)},
  xflip : DIR_LEFT,
};  // 0x08358FD4

static const ScriptActorTemplate Entity_08358fe4 = {
  kind : {7, 0, 1, 2},
  coords : {PIXEL(2944), PIXEL(560)},
  xflip : DIR_LEFT,
};  // 0x08358FE4

static const ScriptActorTemplate Entity_08358ff4 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 3},
  coords : {PIXEL(432), PIXEL(1088)},
  xflip : DIR_LEFT,
};  // 0x08358FF4

static const ScriptActorTemplate Entity_08359004 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 0},
  coords : {PIXEL(968), PIXEL(1408)},
  xflip : DIR_LEFT,
};  // 0x08359004

static const ScriptActorTemplate Entity_08359014 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 1},
  coords : {PIXEL(912), PIXEL(1088)},
  xflip : DIR_LEFT,
};  // 0x08359014

static const ScriptActorTemplate Entity_08359024 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 2},
  coords : {PIXEL(432), PIXEL(1408)},
  xflip : DIR_LEFT,
};  // 0x08359024

static const ScriptActorTemplate Entity_Boss_Deathtanz = {
  kind : {ENTITY_BOSS, BOSS_DEATHTANZ, 0, 0},
  coords : {PIXEL(432), PIXEL(1088)},
  xflip : DIR_LEFT,
};  // 0x08359034

static const ScriptActorTemplate Entity_08359044 = {
  kind : {ENTITY_BOSS, BOSS_HELLBAT, 0, 0},
  coords : {PIXEL(968), PIXEL(1408)},
  xflip : DIR_LEFT,
};  // 0x08359044

static const ScriptActorTemplate Entity_Boss_Childre = {
  kind : {ENTITY_BOSS, BOSS_CHILDRE, 0, 0},
  coords : {PIXEL(912), PIXEL(1088)},
  xflip : DIR_LEFT,
};  // 0x08359054

static const ScriptActorTemplate Entity_Boss_Blazin = {
  kind : {ENTITY_BOSS, BOSS_BLAZIN, 0, 0},
  coords : {PIXEL(432), PIXEL(1408)},
  xflip : DIR_LEFT,
};  // 0x08359064

static const ScriptActorTemplate Entity_08359074 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(288), PIXEL(1072)},
  xflip : DIR_RIGHT,
};  // 0x08359074

static const ScriptActorTemplate Entity_08359084 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(824), PIXEL(1392)},
  xflip : DIR_RIGHT,
};  // 0x08359084

static const ScriptActorTemplate Entity_08359094 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(768), PIXEL(1072)},
  xflip : DIR_RIGHT,
};  // 0x08359094

static const ScriptActorTemplate Entity_083590a4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(288), PIXEL(1392)},
  xflip : DIR_RIGHT,
};  // 0x083590A4

static const ScriptActorTemplate Entity_083590b4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(3472), PIXEL(560)},
  xflip : DIR_RIGHT,
};  // 0x083590B4

static const ScriptActorTemplate Entity_083590c4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(5880), PIXEL(560)},
  xflip : DIR_RIGHT,
};  // 0x083590C4

static const Coords32 Coord_083590d4 = {PIXEL(5880), PIXEL(480)};  // 0x083590D4

static const ScriptActorTemplate Entity_083590dc = {
  kind : {ENTITY_ITEM, 0, 0, 2},
  coords : {PIXEL(5936), PIXEL(400)},
  xflip : DIR_LEFT,
};  // 0x083590DC

static const ScriptActorTemplate Entity_083590ec = {
  kind : {ENTITY_ITEM, 0, 1, 2},
  coords : {PIXEL(5824), PIXEL(400)},
  xflip : DIR_LEFT,
};  // 0x083590EC

static const ScriptActorTemplate Entity_083590fc = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 6},
  coords : {PIXEL(1752), PIXEL(1088)},
  xflip : DIR_LEFT,
};  // 0x083590FC

static const ScriptActorTemplate Entity_0835910c = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 7},
  coords : {PIXEL(2352), PIXEL(1408)},
  xflip : DIR_LEFT,
};  // 0x0835910C

static const ScriptActorTemplate Entity_0835911c = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 4},
  coords : {PIXEL(1688), PIXEL(1408)},
  xflip : DIR_LEFT,
};  // 0x0835911C

static const ScriptActorTemplate Entity_0835912c = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_BOSS_HUMAN, 5},
  coords : {PIXEL(2352), PIXEL(928)},
  xflip : DIR_LEFT,
};  // 0x0835912C

static const ScriptActorTemplate Entity_0835913c = {
  kind : {ENTITY_BOSS, BOSS_TRETISTA, 1, 0},
  coords : {PIXEL(1752), PIXEL(1088)},
  xflip : DIR_LEFT,
};  // 0x0835913C

static const ScriptActorTemplate Entity_0835914c = {
  kind : {ENTITY_BOSS, BOSS_VOLTEEL, 0, 0},
  coords : {PIXEL(2352), PIXEL(1408)},
  xflip : DIR_LEFT,
};  // 0x0835914C

static const ScriptActorTemplate Entity_0835915c = {
  kind : {ENTITY_BOSS, BOSS_GLACIERLE, 0, 0},
  coords : {PIXEL(1688), PIXEL(1408)},
  xflip : DIR_LEFT,
};  // 0x0835915C

static const ScriptActorTemplate Entity_Boss_Cubit = {
  kind : {ENTITY_BOSS, BOSS_CUBIT, 0, 0},
  coords : {PIXEL(2352), PIXEL(928)},
  xflip : DIR_LEFT,
};  // 0x0835916C

static const ScriptActorTemplate Entity_0835917c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(1608), PIXEL(1072)},
  xflip : DIR_RIGHT,
};  // 0x0835917C

static const ScriptActorTemplate Entity_0835918c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(2208), PIXEL(1392)},
  xflip : DIR_RIGHT,
};  // 0x0835918C

static const ScriptActorTemplate Entity_0835919c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(1544), PIXEL(1392)},
  xflip : DIR_RIGHT,
};  // 0x0835919C

static const ScriptActorTemplate Entity_083591ac = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(2208), PIXEL(912)},
  xflip : DIR_RIGHT,
};  // 0x083591AC

static const ScriptActorTemplate Entity_083591bc = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(6112), PIXEL(400)},
  xflip : DIR_RIGHT,
};  // 0x083591BC

static const ScriptActorTemplate Entity_083591cc = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(7072), PIXEL(1408)},
  xflip : DIR_RIGHT,
};  // 0x083591CC

static const ScriptActorTemplate Entity_083591dc = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_OMEGA_TELEPORT_IN, 0},
  coords : {PIXEL(7632), PIXEL(1376)},
  xflip : DIR_LEFT,
};  // 0x083591DC

static const ScriptActorTemplate Entity_083591ec = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_COLLAPSING_FLOOR, 0},
  coords : {PIXEL(7644), PIXEL(1376)},
  xflip : DIR_LEFT,
};  // 0x083591EC

static const ScriptActorTemplate Entity_083591fc = {
  kind : {ENTITY_BOSS, BOSS_OMEGA1G, 0, 0},
  coords : {PIXEL(7632), PIXEL(1376)},
  xflip : DIR_LEFT,
};  // 0x083591FC

static const ScriptActorTemplate Entity_0835920c = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_OMEGA_DEFEAT_FLASH, 0},
  coords : {PIXEL(7632), PIXEL(1536)},
  xflip : DIR_LEFT,
};  // 0x0835920C

static const ScriptActorTemplate Entity_0835921c = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(7488), PIXEL(1408)},
  xflip : DIR_RIGHT,
};  // 0x0835921C

static const ScriptActorTemplate Entity_0835922c = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_RISING_FLOOR, 0},
  coords : {PIXEL(7503), PIXEL(1376)},
  xflip : DIR_LEFT,
};  // 0x0835922C

static const ScriptActorTemplate Entity_0835923c = {
  kind : {ENTITY_BOSS, BOSS_OMEGA_ZX, 0, 0},
  coords : {PIXEL(7632), PIXEL(1376)},
  xflip : DIR_LEFT,
};  // 0x0835923C

static const Coords32 Coord_0835924c = {PIXEL(2808), PIXEL(960)};  // 0x0835924C

static const ScriptActorTemplate Entity_08359254 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_OMEGA_ZERO_LIGHT, 0},
  coords : {PIXEL(2952), PIXEL(1248)},
  xflip : DIR_LEFT,
};  // 0x08359254

static const ScriptActorTemplate Entity_08359264 = {
  kind : {ENTITY_BOSS, BOSS_OMEGA_ZERO, 0, 0},
  coords : {PIXEL(2952), PIXEL(1248)},
  xflip : DIR_LEFT,
};  // 0x08359264

static const ScriptActorTemplate Entity_08359274 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(2808), PIXEL(1248)},
  xflip : DIR_RIGHT,
};  // 0x08359274

static const ScriptActorTemplate Entity_08359284 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_ZERO_AFTER_OZ, 0},
  coords : {PIXEL(2736), PIXEL(1248)},
  xflip : DIR_RIGHT,
};  // 0x08359284

static const ScriptActorTemplate Entity_08359294 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_INJURED_OMEGA, 0},
  coords : {PIXEL(2880), PIXEL(1248)},
  xflip : DIR_LEFT,
};  // 0x08359294

static const ScriptActorTemplate Entity_083592a4 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_DARKELF_HEAL, 0},
  coords : {PIXEL(2880), PIXEL(1264)},
  xflip : DIR_LEFT,
};  // 0x083592A4

static const ScriptActorTemplate Entity_083592b4 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_LAST_HARPUIA, 0},
  coords : {PIXEL(2736), PIXEL(1264)},
  xflip : DIR_RIGHT,
};  // 0x083592B4

static const ScriptActorTemplate Entity_083592c4 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_LAST_FEFNIR, 0},
  coords : {PIXEL(2720), PIXEL(1264)},
  xflip : DIR_RIGHT,
};  // 0x083592C4

static const ScriptActorTemplate Entity_083592d4 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_LAST_LEVIATHAN, 0},
  coords : {PIXEL(2840), PIXEL(1264)},
  xflip : DIR_RIGHT,
};  // 0x083592D4

static const ScriptActorTemplate Entity_083592e4 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_LAST_X, 0},
  coords : {PIXEL(2784), PIXEL(1200)},
  xflip : DIR_LEFT,
};  // 0x083592E4

static const ScriptActorTemplate Entity_083592f4 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(2790) + 0x42, PIXEL(1248)},
  xflip : DIR_RIGHT,
};  // 0x083592F4

static const ScriptActorTemplate Entity_08359304 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_ENDING_ZERO, 0},
  coords : {PIXEL(1800), PIXEL(592)},
  xflip : DIR_LEFT,
};  // 0x08359304

static const ScriptActorTemplate Entity_08359314 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_ENDING_X, 0},
  coords : {PIXEL(1728), PIXEL(592)},
  xflip : DIR_RIGHT,
};  // 0x08359314

static const ScriptActorTemplate Entity_08359324 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_ENDING_CIEL, 0},
  coords : {PIXEL(1760), PIXEL(592)},
  xflip : DIR_RIGHT,
};  // 0x08359324

static const ScriptActorTemplate Entity_08359334 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_ENDING_CERVEAU, 0},
  coords : {PIXEL(1832), PIXEL(592)},
  xflip : DIR_LEFT,
};  // 0x08359334

static const ScriptActorTemplate Entity_08359344 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_ENDING_RESISTANCE, 0},
  coords : {PIXEL(1848), PIXEL(592)},
  xflip : DIR_LEFT,
};  // 0x08359344

static const ScriptActorTemplate Entity_08359354 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_ENDING_RESISTANCE, 1},
  coords : {PIXEL(1704), PIXEL(592)},
  xflip : DIR_RIGHT,
};  // 0x08359354

static const ScriptActorTemplate Entity_08359364 = {
  kind : {ENTITY_SOLID, SOLID_ACTOR, ACTOR_ENDING_DARK_ELF, 0},
  coords : {PIXEL(1768), PIXEL(496)},
  xflip : DIR_LEFT,
};  // 0x08359364

static const ScriptCmd Script_0_08359374[] = {
    SPAWN(0, Zero_08358fac),
    RESET_CAMERA(Camera_08358e4c),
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
    PLAY_BGM(185),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08359374

static const ScriptCmd Script_1_083593fc[] = {
    SPAWN(0, Zero_08358fac),
    RESET_CAMERA(Camera_08358e4c),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START(),
    WAIT(45),
    PLAY_BGM(185),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083593FC

static const ScriptCmd Script_2_0835945c[] = {
    SPAWN(0, Zero_08358fac),
    RESET_CAMERA(Camera_08358e4c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(185),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x0835945C

static const ScriptCmd Script_3_083594b4[] = {
    SPAWN(0, Zero_08358fbc),
    RESET_CAMERA(Camera_08358e78),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(185),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x083594B4

static const ScriptCmd Script_4_0835950c[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    WAIT_ZERO_IDLE(),
    CLEAR_PENDING_MESSAGE(0),
    SHOW_PENDING_MESSAGE(1),
    WAIT_MSGBOX_END(),
    CLEAR_PENDING_MESSAGE(1),
    SIGNAL_BOSS_DEATH(1),
    WAIT_VM_FLAG_SET(1),
    ZERO_TELEPORT_POSE(),
    WAIT(8),
    TELEPORT_ZERO_OUT(),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    WAIT(32),
    DESTROY_ENTITY(1),
    STOP_CAMERA(),
    BACKDROP_COLOR(0xFFFF),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    BACKDROP_COLOR(0),
    SET_ENTITY_COORDS(0, Coord_08358fcc),
    TURN_RIGHT(0),
    RESUME_CAMERA(),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_LEFT(0),
    SET_CAMERA_RIGHT(PIXEL(15360)),
    SET_CAMERA_TOP(PIXEL(416)),
    SET_CAMERA_BOTTOM(PIXEL(672)),
    ADJUST_CAMERA(15, 0, 0),
    FADE_IN(),
    WAIT(1),
    TELEPORT_ZERO_IN(),
    WAIT(1),
    SPAWN(6, Entity_08358fd4),
    DETACH_ENTITY(6),
    SPAWN(6, Entity_08358fe4),
    DETACH_ENTITY(6),
    WAIT_TRANSITION_END(),
    LOAD_COMMON_GRAPHICS(),
    PLAY_BGM(185),
    RELEASE_INPUT(),
    END(),
};  // 0x0835950C

static const ScriptCmd Script_5_08359674[] = {
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_WEIL_LABO_49),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(360)),
    SET_CAMERA_TARGET_Y(PIXEL(1040)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(3, Entity_08358ff4),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(11)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(12)),
    MESSAGE(MSG_WEIL_LABO(10)),  // 100年前のガラクタなど ... ギチギチギチギチィッ！
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_Boss_Deathtanz),
    WAIT(60),
    DESTROY_ENTITY(3),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(210),
    CHANGE_CAMERA_MODE(3),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08359674

static const ScriptCmd Script_6_08359784[] = {
    SPAWN(0, Entity_08359074),
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    RESET_CAMERA(Camera_08358ea4),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(360)),
    SET_CAMERA_TARGET_Y(PIXEL(1040)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(1, Entity_Boss_Deathtanz),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(11)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(12)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(210),
    CHANGE_CAMERA_MODE(3),
    SET_CAMERA_FOCUS(0),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08359784

static const ScriptCmd Script_7_0835985c[] = {
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_WEIL_LABO_50),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(896)),
    SET_CAMERA_TARGET_Y(PIXEL(1360)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(3, Entity_08359004),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(8)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(9)),
    MESSAGE(MSG_WEIL_LABO(7)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_08359044),
    WAIT(60),
    DESTROY_ENTITY(3),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_RIGHT(PIXEL(1072)),
    SET_CAMERA_TOP(0),
    SET_CAMERA_BOTTOM(PIXEL(9600)),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x0835985C

static const ScriptCmd Script_8_08359984[] = {
    SPAWN(0, Entity_08359084),
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    RESET_CAMERA(Camera_08358ea4),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(896)),
    SET_CAMERA_TARGET_Y(PIXEL(1360)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(1, Entity_08359044),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(8)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(9)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_FOCUS(0),
    SET_CAMERA_RIGHT(PIXEL(1072)),
    SET_CAMERA_TOP(0),
    SET_CAMERA_BOTTOM(PIXEL(9600)),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08359984

static const ScriptCmd Script_9_08359a74[] = {
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_WEIL_LABO_51),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(840)),
    SET_CAMERA_TARGET_Y(PIXEL(1040)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(3, Entity_08359014),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(5)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(6)),
    MESSAGE(MSG_WEIL_LABO(4)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_Boss_Childre),
    WAIT(60),
    DESTROY_ENTITY(3),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(3),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08359A74

static const ScriptCmd Script_10_08359b84[] = {
    SPAWN(0, Entity_08359094),
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    RESET_CAMERA(Camera_08358ea4),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(840)),
    SET_CAMERA_TARGET_Y(PIXEL(1040)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(1, Entity_Boss_Childre),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(5)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(6)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(3),
    SET_CAMERA_FOCUS(0),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08359B84

static const ScriptCmd Script_11_08359c5c[] = {
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_WEIL_LABO_52),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(360)),
    SET_CAMERA_TARGET_Y(PIXEL(1360)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(3, Entity_08359024),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(2)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(3)),
    MESSAGE(MSG_WEIL_LABO(1)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_Boss_Blazin),
    WAIT(60),
    DESTROY_ENTITY(3),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(3),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08359C5C

static const ScriptCmd Script_12_08359d6c[] = {
    SPAWN(0, Entity_083590a4),
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    RESET_CAMERA(Camera_08358ea4),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(360)),
    SET_CAMERA_TARGET_Y(PIXEL(1360)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(1, Entity_Boss_Blazin),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(2)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(3)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(3),
    SET_CAMERA_FOCUS(0),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x08359D6C

static const ScriptCmd Script_13_08359e44[] = {
    SPAWN(0, Entity_083590b4),
    RESET_CAMERA(Camera_08358e4c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(185),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08359E44

static const ScriptCmd Script_14_08359e9c[] = {
    SPAWN(0, Entity_083590c4),
    RESET_CAMERA(Camera_08358ed0),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(185),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x08359E9C

static const ScriptCmd Script_15_08359ef4[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    WAIT_ZERO_IDLE(),
    CLEAR_PENDING_MESSAGE(0),
    SHOW_PENDING_MESSAGE(1),
    WAIT_MSGBOX_END(),
    CLEAR_PENDING_MESSAGE(1),
    SIGNAL_BOSS_DEATH(1),
    WAIT_VM_FLAG_SET(1),
    ZERO_TELEPORT_POSE(),
    WAIT(8),
    TELEPORT_ZERO_OUT(),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    WAIT(32),
    SET_CAMERA_TOP(0),
    SET_CAMERA_RIGHT(PIXEL(15360)),
    DESTROY_ENTITY(1),
    STOP_CAMERA(),
    BACKDROP_COLOR(0xFFFF),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    BACKDROP_COLOR(0),
    SET_ENTITY_COORDS(0, Coord_083590d4),
    TURN_RIGHT(0),
    RESUME_CAMERA(),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_LEFT(0),
    SET_CAMERA_RIGHT(PIXEL(15360)),
    SET_CAMERA_TOP(PIXEL(256)),
    SET_CAMERA_BOTTOM(PIXEL(512)),
    ADJUST_CAMERA(15, 0, 0),
    FADE_IN(),
    WAIT(1),
    TELEPORT_ZERO_IN(),
    WAIT(1),
    SPAWN(6, Entity_083590dc),
    DETACH_ENTITY(6),
    SPAWN(6, Entity_083590ec),
    DETACH_ENTITY(6),
    WAIT_TRANSITION_END(),
    LOAD_COMMON_GRAPHICS(),
    PLAY_BGM(185),
    RELEASE_INPUT(),
    END(),
};  // 0x08359EF4

static const ScriptCmd Script_16_0835a06c[] = {
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_WEIL_LABO_53),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(1680)),
    SET_CAMERA_TARGET_Y(PIXEL(1040)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(3, Entity_083590fc),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(23)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(24)),
    MESSAGE(MSG_WEIL_LABO(22)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_0835913c),
    WAIT(60),
    DESTROY_ENTITY(3),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(60),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_LEFT(PIXEL(1464)),
    SET_CAMERA_RIGHT(PIXEL(1896)),
    SET_CAMERA_TOP(0),
    SET_CAMERA_BOTTOM(PIXEL(9600)),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x0835A06C

static const ScriptCmd Script_17_0835a19c[] = {
    SPAWN(0, Entity_0835917c),
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    RESET_CAMERA(Camera_08358ea4),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(1680)),
    SET_CAMERA_TARGET_Y(PIXEL(1040)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(1, Entity_0835913c),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(23)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(24)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(60),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_FOCUS(0),
    SET_CAMERA_LEFT(PIXEL(1464)),
    SET_CAMERA_RIGHT(PIXEL(1896)),
    SET_CAMERA_TOP(0),
    SET_CAMERA_BOTTOM(PIXEL(9600)),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x0835A19C

static const ScriptCmd Script_18_0835a294[] = {
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_WEIL_LABO_54),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(2280)),
    SET_CAMERA_TARGET_Y(PIXEL(1360)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(3, Entity_0835910c),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(20)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(21)),
    MESSAGE(MSG_WEIL_LABO(19)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_0835914c),
    WAIT(60),
    DESTROY_ENTITY(3),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_TOP(PIXEL(1248)),
    SET_CAMERA_BOTTOM(PIXEL(10240)),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x0835A294

static const ScriptCmd Script_19_0835a3b4[] = {
    SPAWN(0, Entity_0835918c),
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    RESET_CAMERA(Camera_08358ea4),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(2280)),
    SET_CAMERA_TARGET_Y(PIXEL(1360)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(1, Entity_0835914c),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(20)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(21)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_FOCUS(0),
    SET_CAMERA_TOP(PIXEL(1248)),
    SET_CAMERA_BOTTOM(PIXEL(10240)),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x0835A3B4

static const ScriptCmd Script_20_0835a49c[] = {
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_WEIL_LABO_55),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(1616)),
    SET_CAMERA_TARGET_Y(PIXEL(1360)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(3, Entity_0835911c),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(17)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(18)),
    MESSAGE(MSG_WEIL_LABO(16)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_0835915c),
    WAIT(60),
    DESTROY_ENTITY(3),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_RIGHT(PIXEL(1792)),
    SET_CAMERA_TOP(0),
    SET_CAMERA_BOTTOM(PIXEL(9600)),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x0835A49C

static const ScriptCmd Script_21_0835a5c4[] = {
    SPAWN(0, Entity_0835919c),
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    RESET_CAMERA(Camera_08358ea4),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(1616)),
    SET_CAMERA_TARGET_Y(PIXEL(1360)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(1, Entity_0835915c),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(17)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(18)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_FOCUS(0),
    SET_CAMERA_RIGHT(PIXEL(1792)),
    SET_CAMERA_TOP(0),
    SET_CAMERA_BOTTOM(PIXEL(9600)),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x0835A5C4

static const ScriptCmd Script_22_0835a6b4[] = {
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_WEIL_LABO_56),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(2280)),
    SET_CAMERA_TARGET_Y(PIXEL(880)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(3, Entity_0835912c),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(14)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(15)),
    MESSAGE(MSG_WEIL_LABO(13)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(90),
    SPAWN(1, Entity_Boss_Cubit),
    WAIT(60),
    DESTROY_ENTITY(3),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(3),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x0835A6B4

static const ScriptCmd Script_23_0835a7c4[] = {
    SPAWN(0, Entity_083591ac),
    STOP_BGM(),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    RESET_CAMERA(Camera_08358ea4),
    CHANGE_CAMERA_MODE(1),
    SET_CAMERA_TARGET_X(PIXEL(2280)),
    SET_CAMERA_TARGET_Y(PIXEL(880)),
    ADJUST_CAMERA(15, 0, 0),
    WAIT(1),
    SPAWN(1, Entity_Boss_Cubit),
    PLAY_BGM(BGM_GUARDER_ROOM),
    WAIT(60),
    SET_PENDING_MESSAGE(0, MSG_WEIL_LABO(14)),
    SET_PENDING_MESSAGE(1, MSG_WEIL_LABO(15)),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    CHANGE_CAMERA_MODE(3),
    SET_CAMERA_FOCUS(0),
    SET_CHASE_MODE(4),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_BOSS_BATTLE),
    RESUME(1),
    END(),
};  // 0x0835A7C4

static const ScriptCmd Script_24_0835a89c[] = {
    SPAWN(0, Entity_083591bc),
    RESET_CAMERA(Camera_08358e4c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(185),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x0835A89C

static const ScriptCmd Script_25_0835a8f4[] = {
    SPAWN(0, Entity_083591cc),
    RESET_CAMERA(Camera_08358e4c),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_GUARDER_ROOM),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x0835A8F4

static const ScriptCmd Script_26_0835a94c[] = {
    SET_STAGE_STATE(1, 0),
    LOCK_INPUT(),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_WEIL_LABO_57),
    WALK_TO(PIXEL(7488)),
    LOCK_INPUT(),
    STOP_BGM(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(7440)),
    WAIT(60),
    SET_STAGE_STATE(3, 1),
    PLAY_SE(298),
    WAIT(90),
    PLAY_BGM(166),
    WAIT(60),
    MESSAGE(MSG_WEIL_LABO(25)),
    WAIT_MSGBOX_END(),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    STOP_CAMERA(),
    SHOW_BG_IMAGE(BG_CS_WEIL_MONITOR),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    MESSAGE(MSG_WEIL_LABO(26)),
    WAIT_MSGBOX_END(),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    HIDE_BG_IMAGE(),
    RESUME_CAMERA(),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    WAIT(15),
    MESSAGE(MSG_WEIL_LABO(27)),
    WAIT_MSGBOX_END(),
    STOP_BGM(),
    WAIT(15),
    SPAWN(3, Entity_083591dc),
    WAIT(48),
    SPAWN(1, Entity_083591fc),
    WAIT(60),
    PLAY_BGM(165),
    DESTROY_ENTITY(3),
    WAIT(15),
    MESSAGE(MSG_WEIL_LABO(28)),
    WAIT_MSGBOX_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(187),
    RESUME(1),
    END(),
};  // 0x0835A94C

static const ScriptCmd Script_27_0835ab0c[] = {
    SET_STAGE_STATE(1, 0),
    SET_STAGE_STATE(3, 1),
    FORCE_KEY_INPUT(0x0010),
    WAIT_AREA_CHANGE(),
    CUTSCENE_START(CS_WEIL_LABO_57),
    WAIT(30),
    SPAWN(1, Entity_083591fc),
    WALK_TO(PIXEL(7488)),
    LOCK_INPUT(),
    CHANGE_CAMERA_MODE(6),
    SET_CHASE_MODE(4),
    SET_CAMERA_LEFT(PIXEL(7440)),
    WAIT(60),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(187),
    RESUME(1),
    END(),
};  // 0x0835AB0C

static const ScriptCmd Script_28_0835abc4[] = {
    SPAWN(0, Entity_0835921c),
    RESET_CAMERA(Camera_08358f80),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    SET_STAGE_STATE(3, 1),
    SPAWN(1, Entity_083591fc),
    WAIT_TRANSITION_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    PLAY_BGM(187),
    RESUME(1),
    END(),
};  // 0x0835ABC4

static const ScriptCmd Script_29_0835ac4c[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    SET_TIME(0),
    WAIT_ZERO_IDLE(),
    CUTSCENE_START(CS_WEIL_LABO_58),
    WALK_TO(PIXEL(7488)),
    TURN_RIGHT(0),
    LOCK_INPUT(),
    WAIT_ABS(120),
    PLAY_BGM(BGM_ANTAN),
    MESSAGE(MSG_WEIL_LABO(29)),
    WAIT_MSGBOX_END(),
    SIGNAL_BOSS_DEATH(1),
    WAIT(15),
    PLAY_SE(285),
    PLAY_SE(269),
    SPAWN(3, Entity_083591ec),
    SET_STAGE_STATE(3, 2),
    WAIT(15),
    WAIT(60),
    MESSAGE(MSG_WEIL_LABO(30)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    WAIT_VM_FLAG_SET(1),
    SPAWN(4, Entity_0835920c),
    WAIT(64),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    DESTROY_ENTITY(3),
    STOP_BGM(),
    WAIT(30),
    DESTROY_ENTITY(4),
    DESTROY_ENTITY(1),
    WAIT(2),
    SPAWN(3, Entity_0835922c),
    LOAD_COMMON_GRAPHICS(),
    CUTSCENE_END(),
    SET_STAGE_STATE(0, 1),
    SET_STAGE_STATE(1, 0),
    SPAWN(1, Entity_0835923c),
    FADE_IN_FROM_WHITE(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(192),
    SIGNAL_BOSS_INTRO(1),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};  // 0x0835AC4C

static const ScriptCmd Script_30_0835adf4[] = {
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    SET_TIME(0),
    WAIT_ZERO_IDLE(),
    CUTSCENE_START(CS_WEIL_LABO_58),
    WALK_TO(PIXEL(7488)),
    TURN_RIGHT(0),
    LOCK_INPUT(),
    WAIT_ABS(120),
    PLAY_BGM(BGM_ANTAN),
    SIGNAL_BOSS_DEATH(1),
    WAIT(15),
    PLAY_SE(285),
    PLAY_SE(269),
    SPAWN(3, Entity_083591ec),
    SET_STAGE_STATE(3, 2),
    WAIT(15),
    WAIT_VM_FLAG_SET(1),
    SPAWN(4, Entity_0835920c),
    WAIT(64),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    DESTROY_ENTITY(3),
    STOP_BGM(),
    WAIT(30),
    DESTROY_ENTITY(4),
    DESTROY_ENTITY(1),
    WAIT(2),
    SPAWN(3, Entity_0835922c),
    LOAD_COMMON_GRAPHICS(),
    CUTSCENE_END(),
    SET_STAGE_STATE(0, 1),
    SET_STAGE_STATE(1, 0),
    SPAWN(1, Entity_0835923c),
    FADE_IN_FROM_WHITE(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(192),
    SIGNAL_BOSS_INTRO(1),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};  // 0x0835ADF4

static const ScriptCmd Script_31_0835af6c[] = {
    FADE_IN_FROM_WHITE(),
    WAIT(1),
    SPAWN(0, Entity_0835921c),
    RESET_CAMERA(Camera_08358f80),
    LOCK_INPUT(),
    FADE_IN_FROM_WHITE(),
    WAIT(1),
    SET_STAGE_STATE(3, 2),
    SET_STAGE_STATE(0, 1),
    SET_STAGE_STATE(1, 0),
    PLAY_SE(269),
    SPAWN(1, Entity_0835923c),
    SPAWN(3, Entity_0835922c),
    WAIT_TRANSITION_END(),
    PLAY_BGM(192),
    SIGNAL_BOSS_INTRO(1),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    RESUME(1),
    END(),
};  // 0x0835AF6C

static const ScriptCmd Script_32_0835b024[] = {
    WAIT_ZERO_IDLE(),
    CUTSCENE_START(CS_WEIL_LABO_59),
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    WALK_TO(PIXEL(7488)),
    TURN_RIGHT(0),
    SIGNAL_BOSS_DEATH(1),
    WAIT(60),
    STOP_SE(269),
    PLAY_SE(284),
    WAIT_VM_FLAG_SET(1),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(240),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    ACTOR_SIGNAL(3, 1, TRUE),
    DESTROY_ENTITY(1),
    LOAD_COMMON_GRAPHICS(),
    WAIT(120),
    RESET_CAMERA(Camera_08358efc),
    FADE_IN_FROM_WHITE(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(193),
    WAIT(30),
    DESTROY_ENTITY(3),
    SET_ENTITY_COORDS(0, Coord_0835924c),
    TURN_RIGHT(0),
    RESET_SATELLITE_ELF(),
    WAIT(120),
    EMOTION_BUBBLE(0, 16, -40, 0),
    WAIT(75),
    MESSAGE(MSG_WEIL_LABO(31)),
    WAIT_MSGBOX_END(),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    STOP_CAMERA(),
    SHOW_BG_IMAGE_4BPP(BG_CS_FLASHBACK),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    WAIT(180),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    HIDE_BG_IMAGE(),
    RESET_CAMERA(Camera_08358efc),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    WAIT(15),
    START_TALK(),
    WAIT(45),
    MESSAGE(MSG_WEIL_LABO(32)),
    WAIT_MSGBOX_END(),
    WAIT(90),
    MESSAGE(MSG_WEIL_LABO(33)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    EMOTION_BUBBLE(0, 12, -40, 0),
    STOP_BGM(),
    WAIT(120),
    PLAY_SE(283),
    SPAWN(3, Entity_08359254),
    WAIT(64),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    WAIT(64),
    DESTROY_ENTITY(3),
    STOP_CAMERA(),
    PLAY_OMEGA_ZERO_APPEAR_MOVIE(MOVIE_SETUP),
    PLAY_BGM(BGM_OMEGAZERO_APPEAR),
    FADE_IN_FROM_WHITE(),
    PLAY_OMEGA_ZERO_APPEAR_MOVIE(MOVIE_PLAY),
    PLAY_OMEGA_ZERO_APPEAR_MOVIE(MOVIE_END),
    RESET_WORLD(16),
    RESET_CAMERA(Camera_08358efc),
    FADE_IN_FROM_WHITE(),
    WAIT(1),
    SPAWN(1, Entity_08359264),
    SET_STAGE_STATE(3, 100),
    WAIT_TRANSITION_END(),
    MESSAGE(MSG_WEIL_LABO(35)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    END_TALK(),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_FOCUS(0),
    SET_CHASE_MODE(4),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_CANNON_BALL),
    RESUME(1),
    END(),
};  // 0x0835B024

static const ScriptCmd Script_33_0835b33c[] = {
    WAIT_ZERO_IDLE(),
    CUTSCENE_START(CS_WEIL_LABO_59),
    FORCE_KEY_INPUT(0xFFFF),
    STOP_BGM(),
    WAIT(1),
    LOCK_INPUT(),
    WALK_TO(PIXEL(7488)),
    TURN_RIGHT(0),
    SIGNAL_BOSS_DEATH(1),
    WAIT(60),
    STOP_SE(269),
    PLAY_SE(284),
    WAIT_VM_FLAG_SET(1),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(240),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    ACTOR_SIGNAL(3, 1, TRUE),
    DESTROY_ENTITY(1),
    LOAD_COMMON_GRAPHICS(),
    WAIT(120),
    RESET_CAMERA(Camera_08358efc),
    FADE_IN_FROM_WHITE(),
    WAIT(1),
    SET_STAGE_STATE(3, 100),
    SPAWN(1, Entity_08359264),
    DESTROY_ENTITY(3),
    SET_ENTITY_COORDS(0, Coord_0835924c),
    TURN_RIGHT(0),
    RESET_SATELLITE_ELF(),
    WAIT_TRANSITION_END(),
    CUTSCENE_END(),
    SIGNAL_BOSS_INTRO(1),
    STOP_BGM(),
    WAIT(120),
    END_TALK(),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_FOCUS(0),
    SET_CHASE_MODE(4),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_CANNON_BALL),
    RESUME(1),
    END(),
};  // 0x0835B33C

static const ScriptCmd Script_34_0835b4b4[] = {
    SPAWN(0, Entity_08359274),
    SPAWN(1, Entity_08359264),
    RESET_CAMERA(Camera_08358efc),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    SET_STAGE_STATE(3, 100),
    WAIT_TRANSITION_END(),
    SIGNAL_BOSS_INTRO(1),
    WAIT(120),
    WARNING_INDICATOR(),
    WAIT(90),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_FOCUS(0),
    SET_CHASE_MODE(4),
    WAIT_INDICATOR_END(),
    RELEASE_ZERO_POSITION(),
    RELEASE_INPUT(),
    PLAY_BGM(BGM_CANNON_BALL),
    RESUME(1),
    END(),
};  // 0x0835B4B4

static const ScriptCmd Script_35_0835b55c[] = {
    FORCE_KEY_INPUT(0xFFFF), STOP_BGM(),           WAIT(1),  LOCK_INPUT(),          WAIT_ZERO_IDLE(),         SIGNAL_BOSS_DEATH(1),   WAIT_VM_FLAG_SET(1), WAIT(8), FADE_OUT_TO_WHITE(), WAIT_TRANSITION_END(), WAIT(32), DESTROY_ENTITY(0), DESTROY_ENTITY(1), STOP_CAMERA(),
    BACKDROP_COLOR(0xFFFF),  FADE_IN_FROM_WHITE(), WAIT(90), START_RESULT_SCREEN(), WAIT_RESULT_SCREEN_END(), LOAD_COMMON_GRAPHICS(), LOCK_MENU(),         END(),
};  // 0x0835B55C

static const ScriptCmd Script_36_0835b60c[] = {
    WAIT(15),
    CUTSCENE_START(CS_WEIL_LABO_AFTER_OZ_BATTLE),
    SPAWN(3, Entity_08359284),
    SPAWN(4, Entity_08359294),
    RESET_CAMERA(Camera_08358f28),
    LOCK_INPUT(),
    FADE_IN(),
    WAIT(1),
    SET_STAGE_STATE(3, 100),
    WAIT_TRANSITION_END(),
    PLAY_BGM(223),
    WAIT(60),
    EMOTION_BUBBLE(3, 16, -40, 0),
    WAIT(75),
    ACTOR_SIGNAL(4, 0, TRUE),
    WAIT(60),
    SPAWN(5, Entity_083592a4),
    WAIT(60),
    ACTOR_SIGNAL(4, 0, FALSE),
    WAIT(120),
    ACTOR_SIGNAL(5, 0, TRUE),
    WAIT(90),
    MESSAGE(MSG_WEIL_LABO(36)),
    WAIT_MSGBOX_END(),
    WAIT(24),
    ACTOR_SIGNAL(3, 0, TRUE),
    WAIT(32),
    ACTOR_SIGNAL(4, 1, TRUE),
    WAIT(120),
    MESSAGE(MSG_WEIL_LABO(37)),
    WAIT_MSGBOX_END(),
    WAIT(90),
    ACTOR_SIGNAL(4, 2, TRUE),
    WAIT(90),
    SPAWN(6, Entity_083592b4),
    WAIT(180),
    ACTOR_SIGNAL(4, 3, TRUE),
    WAIT(30),
    ACTOR_SIGNAL(4, 3, FALSE),
    WAIT(90),
    MESSAGE(MSG_WEIL_LABO(38)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    SPAWN(7, Entity_083592c4),
    WAIT(135),
    MESSAGE(MSG_WEIL_LABO(39)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    SPAWN(8, Entity_083592d4),
    WAIT(160),
    ACTOR_SIGNAL(4, 3, TRUE),
    ACTOR_SIGNAL(4, 4, TRUE),
    WAIT(120),
    MESSAGE(MSG_WEIL_LABO(40)),
    WAIT_MSGBOX_END(),
    ACTOR_SIGNAL(5, 1, TRUE),
    WAIT(15),
    MESSAGE(MSG_WEIL_LABO(41)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(5, 2, TRUE),
    WAIT(75),
    MESSAGE(MSG_WEIL_LABO(42)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    SPAWN(9, Entity_083592e4),
    WAIT(120),
    MESSAGE(MSG_WEIL_LABO(43)),
    WAIT_MSGBOX_END(),
    WAIT(30),
    ACTOR_SIGNAL(3, 1, TRUE),
    WAIT(3),
    SABER_ONLY(),
    SPAWN(0, Entity_083592f4),
    WAIT(1),
    DESTROY_ENTITY(3),
    WAIT(30),
    MESSAGE(MSG_WEIL_LABO(44)),
    WAIT_MSGBOX_END(),
    STOP_BGM(),
    WAIT(15),
    CHANGE_CAMERA_MODE(6),
    SET_CAMERA_FOCUS(0),
    SET_CAMERA_LEFT(PIXEL(2688)),
    SET_CAMERA_RIGHT(PIXEL(2928)),
    CUTSCENE_END(),
    RELEASE_INPUT(),
    LOCK_MENU(),
    RESUME(1),
    END(),
};  // 0x0835B60C

static const ScriptCmd Script_37_0835b8dc[] = {
    FORCE_KEY_INPUT(0xFFFF), STOP_BGM(),        WAIT(1),           LOCK_INPUT(),      WAIT_VM_FLAG_SET(1), WAIT(8),           FADE_OUT_TO_WHITE(), WAIT_TRANSITION_END(), WAIT(32), LOAD_COMMON_GRAPHICS(), DESTROY_ENTITY(0),
    DESTROY_ENTITY(4),       DESTROY_ENTITY(5), DESTROY_ENTITY(6), DESTROY_ENTITY(7), DESTROY_ENTITY(8),   DESTROY_ENTITY(9), WAIT(300),           LOCK_MENU(),           END(),
};  // 0x0835B8DC

static const ScriptCmd Script_38_0835b97c[] = {
    CUTSCENE_START(CS_ENDING),
    BACKDROP_COLOR(0xFFFF),
    RESET_WORLD(17),
    SPAWN(3, Entity_08359304),
    RESET_CAMERA(Camera_08358f54),
    FADE_IN_FROM_WHITE(),
    WAIT_TRANSITION_END(),
    PLAY_SE(316),
    WAIT(210),
    WAIT(60),
    PLAY_BGM(196),
    WAIT(60),
    PLAY_SE(317),
    SPAWN(4, Entity_08359314),
    ACTOR_SIGNAL(3, 0, TRUE),
    FADE_IN_FROM_WHITE(),
    WAIT_TRANSITION_END(),
    WAIT(30),
    MESSAGE(MSG_WEIL_LABO(46)),
    WAIT_MSGBOX_END(),
    WAIT(30),
    FADEOUT_SE(120, 317),
    FADE_OUT_TO_WHITE(),
    WAIT_TRANSITION_END(),
    WAIT(120),
    ACTOR_SIGNAL(3, 1, TRUE),
    DESTROY_ENTITY(4),
    SPAWN(4, Entity_08359324),
    LOOK_AT(4, 3),
    SPAWN(5, Entity_08359334),
    SPAWN(6, Entity_08359344),
    SPAWN(7, Entity_08359354),
    PLAY_SE(316),
    WAIT(120),
    FADE_IN_FROM_WHITE(),
    WAIT_TRANSITION_END(),
    WAIT(60),
    MESSAGE(MSG_WEIL_LABO(47)),
    WAIT_MSGBOX_END(),
    WAIT(120),
    ACTOR_SIGNAL(3, 2, TRUE),
    WAIT(120),
    MESSAGE(MSG_WEIL_LABO(48)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(7, 0, TRUE),
    WAIT(30),
    MESSAGE(MSG_WEIL_LABO(49)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(3, 3, TRUE),
    WAIT(60),
    MESSAGE(MSG_WEIL_LABO(50)),
    WAIT_MSGBOX_END(),
    WAIT(60),
    MESSAGE(MSG_WEIL_LABO(51)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    EMOTION_BUBBLE(3, 12, -40, 0),
    CHANGE_CAMERA_MODE(1),
    SET_CHASE_MODE(2),
    SET_CAMERA_TARGET_Y(PIXEL(536)),
    WAIT(75),
    ACTOR_SIGNAL(4, 0, TRUE),
    WAIT(60),
    SPAWN(8, Entity_08359364),
    WAIT(300),
    MESSAGE(MSG_WEIL_LABO(52)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(8, 0, TRUE),
    WAIT(300),
    MESSAGE(MSG_WEIL_LABO(53)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    CHANGE_CAMERA_MODE(1),
    SET_CHASE_MODE(2),
    SET_CAMERA_TARGET_Y(PIXEL(560)),
    WAIT(120),
    DESTROY_ENTITY(8),
    ACTOR_SIGNAL(4, 1, TRUE),
    WAIT(180),
    MESSAGE(MSG_WEIL_LABO(54)),
    WAIT_MSGBOX_END(),
    WAIT(15),
    ACTOR_SIGNAL(4, 2, TRUE),
    WAIT(120),
    ACTOR_SIGNAL(3, 4, TRUE),
    WAIT(210),
    ACTOR_SIGNAL(3, 5, TRUE),
    WAIT(90),
    MESSAGE(MSG_WEIL_LABO(55)),
    WAIT_MSGBOX_END(),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    STOP_CAMERA(),
    SHOW_BG_IMAGE(BG_CS_ENDING),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    WAIT(60),
    PRINT_MESSAGE(90, MSG_WEIL_LABO(56)),
    WAIT_MSGBOX_END(),
    STOP_BGM(),
    WAIT(60),
    FADE_OUT(),
    WAIT_TRANSITION_END(),
    HIDE_BG_IMAGE(),
    CUTSCENE_END(),
    END(),
};  // 0x0835B97C

static const ScriptCmd Script_39_0835bce4[] = {
    CUTSCENE_START(CS_STAFFROLL),
    BACKDROP_COLOR(0),
    FADE_IN(),
    WAIT_TRANSITION_END(),
    PLAY_BGM(BGM_ENDING),
    WAIT(120),
    SCROLL_TEXT(SCROLL_MODE_INIT, 0, 0),
    SCROLL_TEXT(SCROLL_MODE_CREDITS, 550, 2528),
    STOP_BGM(),
    FADE_OUT(),
    WAIT(90),
    CUTSCENE_END(),
    END(),
};  // 0x0835BCE4

const ScriptCmd* const gWeilLaboScriptList[] = {
    [0] = Script_0_08359374,    // 0x08359374
    [1] = Script_1_083593fc,    // 0x083593FC
    [2] = Script_2_0835945c,    // 0x0835945C
    [3] = Script_3_083594b4,    // 0x083594B4
    [4] = Script_4_0835950c,    // 0x0835950C
    [5] = Script_5_08359674,    // 0x08359674
    [6] = Script_6_08359784,    // 0x08359784
    [7] = Script_7_0835985c,    // 0x0835985C
    [8] = Script_8_08359984,    // 0x08359984
    [9] = Script_9_08359a74,    // 0x08359A74
    [10] = Script_10_08359b84,  // 0x08359B84
    [11] = Script_11_08359c5c,  // 0x08359C5C
    [12] = Script_12_08359d6c,  // 0x08359D6C
    [13] = Script_13_08359e44,  // 0x08359E44
    [14] = Script_14_08359e9c,  // 0x08359E9C
    [15] = Script_15_08359ef4,  // 0x08359EF4
    [16] = Script_16_0835a06c,  // 0x0835A06C
    [17] = Script_17_0835a19c,  // 0x0835A19C
    [18] = Script_18_0835a294,  // 0x0835A294
    [19] = Script_19_0835a3b4,  // 0x0835A3B4
    [20] = Script_20_0835a49c,  // 0x0835A49C
    [21] = Script_21_0835a5c4,  // 0x0835A5C4
    [22] = Script_22_0835a6b4,  // 0x0835A6B4
    [23] = Script_23_0835a7c4,  // 0x0835A7C4
    [24] = Script_24_0835a89c,  // 0x0835A89C
    [25] = Script_25_0835a8f4,  // 0x0835A8F4
    [26] = Script_26_0835a94c,  // 0x0835A94C
    [27] = Script_27_0835ab0c,  // 0x0835AB0C
    [28] = Script_28_0835abc4,  // 0x0835ABC4
    [29] = Script_29_0835ac4c,  // 0x0835AC4C
    [30] = Script_30_0835adf4,  // 0x0835ADF4
    [31] = Script_31_0835af6c,  // 0x0835AF6C
    [32] = Script_32_0835b024,  // 0x0835B024
    [33] = Script_33_0835b33c,  // 0x0835B33C
    [34] = Script_34_0835b4b4,  // 0x0835B4B4
    [35] = Script_35_0835b55c,  // 0x0835B55C
    [36] = Script_36_0835b60c,  // 0x0835B60C
    [37] = Script_37_0835b8dc,  // 0x0835B8DC
    [38] = Script_38_0835b97c,  // 0x0835B97C
    [39] = Script_39_0835bce4,  // 0x0835BCE4
};  // 0x0835BD4C
