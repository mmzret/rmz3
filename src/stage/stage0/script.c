#include "global.h"
#include "player_id.h"
#include "script_macros.h"

static const CameraTemplate Camera_0834d1d8 = {
  mode : CM6,
  chaseMode : CHASE_MODE_B3,
  boundsX : {0, PIXEL(15360)},
  boundsY : {0, PIXEL(10240)},
};

static const ScriptActorTemplate Entity_0834d204 = {
  kind : {ENTITY_PLAYER, PLAYER_ZERO, 0, 0},
  coords : {PIXEL(2336), PIXEL(288)},
  xflip : DIR_LEFT,
};

static const ScriptCmd Script_Stage0[] = {
    SPAWN(0, Entity_0834d204),
    RESET_CAMERA(Camera_0834d1d8),
    LOCK_INPUT(),
    Z_WIPE_IN(),
    WAIT_TRANSITION_END(),
    SHOW_MISSION_START(),
    WAIT_INDICATOR_END(),
    RELEASE_INPUT(),
    RESUME(0),
    END(),
};  // 0x0834D214

const ScriptCmd* const gStage0ScriptList[] = {
    [0] = Script_Stage0,
};  // 0x0834D264
