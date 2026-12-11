#include "global.h"
#include "script_macros.h"

extern const ScriptCmd* const gStage0ScriptList[];
extern const ScriptCmd* const gSpacecraftScriptList[];
extern const ScriptCmd* const gVolcanoScriptList[];
extern const ScriptCmd* const gOceanScriptList[];
extern const ScriptCmd* const gRepairFactoryScriptList[];
extern const ScriptCmd* const gOldResidentialScriptList[];
extern const ScriptCmd* const gMissileFactoryScriptList[];
extern const ScriptCmd* const gTwilightDesertScriptList[];
extern const ScriptCmd* const gAnatreForestScriptList[];
extern const ScriptCmd* const gIceBaseScriptList[];
extern const ScriptCmd* const gAreaX2ScriptList[];
extern const ScriptCmd* const gEnergyFacilityScriptList[];
extern const ScriptCmd* const gSnowyPlainsScriptList[];
extern const ScriptCmd* const gSunkenLibraryScriptList[];
extern const ScriptCmd* const gGiantElevatorScriptList[];
extern const ScriptCmd* const gSubArcadiaScriptList[];
extern const ScriptCmd* const gWeilLaboScriptList[];
extern const ScriptCmd* const gResistanceBaseScriptList[];

const ScriptCmd* const* const gStageScriptList[STAGE_COUNT] = {
    [ST_NONE] = gStage0ScriptList,
    [ST_SPACECRAFT] = gSpacecraftScriptList,
    [ST_VOLCANO] = gVolcanoScriptList,
    [ST_OCEAN] = gOceanScriptList,
    [ST_REPAIR_FACTORY] = gRepairFactoryScriptList,
    [ST_OLD_RESIDENTIAL] = gOldResidentialScriptList,
    [ST_MISSILE_FACTORY] = gMissileFactoryScriptList,
    [ST_TWILIGHT_DESERT] = gTwilightDesertScriptList,
    [ST_ANATRE_FOREST] = gAnatreForestScriptList,
    [ST_ICE_BASE] = gIceBaseScriptList,
    [ST_AREA_X2] = gAreaX2ScriptList,
    [ST_E_FACILITY] = gEnergyFacilityScriptList,
    [ST_SNOWY_PLAINS] = gSnowyPlainsScriptList,
    [ST_SUNKEN_LIBRARY] = gSunkenLibraryScriptList,
    [ST_GIANT_ELEVATOR] = gGiantElevatorScriptList,
    [ST_SUB_ARCADIA] = gSubArcadiaScriptList,
    [ST_WEILS_LABO] = gWeilLaboScriptList,
    [ST_BASE] = gResistanceBaseScriptList,
};  // 0x0834D06C

const ScriptCmd Script_MissionFail[] = {
    FORCE_KEY_INPUT(0xFFFF),
    KILL_MESSAGE(),
    STOP_BGM(),
    WAIT(SECOND(1)),
    SHOW_PENDING_MESSAGE(0),
    WAIT(SECOND(1)),
    WAIT_MSGBOX_END(),
    WAIT_INDICATOR_END(),
    FAILED_OR_GAMEOVER_INDICATOR(),
    WAIT_INDICATOR_END(),
    FADEOUT_SE(SECOND(1), SE_IN_SEA),
    Z_WIPE_OUT(),
    WAIT_TRANSITION_END(),
    WAIT(SECOND(1)),
    END(),
};  // 0x0834D0B4

const ScriptCmd Script_MissionFail2[] = {
    FORCE_KEY_INPUT(0xFFFF),
    KILL_MESSAGE(),
    STOP_BGM(),
    WAIT_TRANSITION_END(),
    FADE_IN(),
    WAIT(SECOND(1)),
    SHOW_PENDING_MESSAGE(0),
    WAIT(SECOND(1)),
    WAIT_MSGBOX_END(),
    WAIT_INDICATOR_END(),
    FAILED_OR_GAMEOVER_INDICATOR(),
    WAIT_INDICATOR_END(),
    FADEOUT_SE(SECOND(1), SE_IN_SEA),
    Z_WIPE_OUT(),
    WAIT_TRANSITION_END(),
    WAIT(SECOND(1)),
    END(),
};  // 0x0834D12C

const MsgID CielGoodluckMsgIDs[STAGE_COUNT] = {
    [ST_SPACECRAFT] = 0x0059,
    [ST_VOLCANO] = 0x005A,
    [ST_OCEAN] = 0x005B,
    [ST_REPAIR_FACTORY] = 0x005C,
    [ST_OLD_RESIDENTIAL] = 0x005D,
    [ST_TWILIGHT_DESERT] = 0x005E,
    [ST_ANATRE_FOREST] = 0x005F,
    [ST_ICE_BASE] = 0x0060,
    [ST_AREA_X2] = 0x1334,
    [ST_E_FACILITY] = 0x0061,
    [ST_SNOWY_PLAINS] = 0x0062,
    [ST_SUNKEN_LIBRARY] = 0x0063,
    [ST_GIANT_ELEVATOR] = 0x0064,
    [ST_SUB_ARCADIA] = 0x0065,
};  // 0x0834D1B4
