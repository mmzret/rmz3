#include "gba/gba.h"
#include "global.h"
#include "world.h"

static void Stage0_Init(Coords32* _) { return; }
static void Stage0_Update(Coords32* _) { return; }
static void Stage0_Draw(Coords32* _) { return; }
static void Stage0_Exit(Coords32* _) { return; }

static const MapFunc sStage0MapRoutine[4] = {
    Stage0_Init,
    Stage0_Update,
    Stage0_Draw,
    Stage0_Exit,
};  // 0x0833A330

static const MapLayerRoutine sStage0LayerRoutine[2] = {
    [0] =
        {
             [LAYER_UPDATE] = NULL,
             [LAYER_DRAW] = NULL,
             [LAYER_EXIT] = NULL,
             },
    [1] =
        {
             [LAYER_UPDATE] = NULL,
             [LAYER_DRAW] = MapLayer_DrawGeneral,
             [LAYER_EXIT] = NULL,
             },
};

// MapDef とそれが指すチャンクマップなどのデータ定義, ROM 上のデータの並びを保つためにこの位置で include する必要がある
#include "map_data.h"
