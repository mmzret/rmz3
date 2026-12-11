#include "spawn.h"

#include "binary_literal.h"
#include "global.h"
#include "pickup_id.h"
#include "solid_id.h"

// gResistanceBaseEntity の index
#define DOOR 1
#define CMD_EXIT 2
#define CIEL 3
#define CMD_FLOATING 4
#define ROUGE 5
#define JOAN 6
#define MISSION_LOCATION 7
#define CERVEAU 8
#define DISK_099 20
#define SEAGULLS 45
#define CAT_46 46
#define CAT_47 47
#define POTTED_PLANT 48
#define FLOWER 49
#define DOOR_ANDREW1UP 56
#define ELPIZO_ELF 57
#define PHANTOM_ELF 58

const SpawnTemplate gResistanceBaseEntity[64] =
    {
        [0] = {0},
        [1] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_3D, 1, 0),
               },
        [2] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_3D, 0, 1),
               },
        [3] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MAIN_NPC, 1, 0),
               },
        [4] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_ACTOR, ACTOR_TRANS_SERVER, 0),
               },
        [5] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_ACTOR, ACTOR_OPERATOR, 0),
               },
        [6] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_ACTOR, ACTOR_OPERATOR, 1),
               },
        [7] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_VFX, 71, 4, 0),
               },
        [8] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MAIN_NPC, 2, 0),
               },
        [9] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MAIN_NPC, 3, 0),
               },
        [10] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 0, 0),
               },
        [11] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 1, 0),
               },
        [12] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 2, 0),
               },
        [13] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 3, 0),
               },
        [14] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 4, 0),
               },
        [15] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 5, 0),
               },
        [16] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 6, 0),
               },
        [17] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 7, 0),
               },
        [18] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 8, 0),
               },
        [19] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 9, 0),
               },
        [20] =
            {
               .flag = SF_FLAG_1,
               .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 99, 2),
               },
        [21] =
            {
               .flag = SF_FLAG_1,
               .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 106, 2),
               },
        [22] =
            {
               .flag = SF_FLAG_1,
               .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 165, 2),
               },
        [23] =
            {
               .flag = SF_FLAG_1,
               .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 166, 2),
               },
        [24] =
            {
               .flag = SF_FLAG_1,
               .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 170, 2),
               },
        [25] =
            {
               .flag = SF_FLAG_1,
               .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 171, 2),
               },
        [26] =
            {
               .flag = SF_FLAG_1,
               .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 172, 2),
               },
        [27] =
            {
               .flag = SF_FLAG_1,
               .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 176, 2),
               },
        [28] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_CIEL_COMPUTER, 0, 0),
               },
        [29] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 10, 0),
               },
        [30] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 11, 0),
               },
        [31] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 23, 0),
               },
        [32] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 24, 0),
               },
        [33] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 22, 0),
               },
        [34] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 12, 0),
               },
        [35] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 13, 0),
               },
        [36] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 14, 0),
               },
        [37] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 15, 0),
               },
        [38] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 16, 0),
               },
        [39] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 20, 0),
               },
        [40] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 21, 0),
               },
        [41] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 17, 0),
               },
        [42] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 18, 0),
               },
        [43] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 19, 0),
               },
        [44] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_FLYING_FISH, 0, 0),
               },
        [45] =
            {
               .flag = SF_NO_CULLING,  // なんで?
                .kind = SpawnEntity(ENTITY_SOLID, SOLID_SEAGULLS, 0, 0),
               },
        [46] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_CAT, 0, 0),
               },
        [47] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_CAT, 1, 0),
               },
        [48] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOD_PLANT, 0, 0),
               },
        [49] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOD_PLANT, 1, 0),
               },
        [50] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_GRAFFITI, 0, 0),
               },
        [51] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_GRAFFITI, 1, 0),
               },
        [52] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_GRAFFITI, 2, 0),
               },
        [53] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_GRAFFITI, 3, 0),
               },
        [54] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_GRAFFITI, 4, 0),
               },
        [55] =
            {
               .flag = SF_FLAG_1,
               .kind = SpawnEntity(ENTITY_ITEM, ITEM_GENERAL, ITEM_EXLIFE, 2),
               },
        [56] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_3D, 3, 0),
               },
        [57] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOD_ELF, 0, 0),
               },
        [58] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOD_ELF, 1, 0),
               },
        [59] =
            {
               .flag = SF_FLAG_1,
               .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 168, 2),
               },
        [60] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MOB_NPC, 25, 0),
               },
        [61] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_3D, 5, 0),
               },
        [62] =
            {
               .flag = SF_RESPAWN,
               .kind = SpawnEntity(ENTITY_SOLID, SOLID_MAIN_NPC, 5, 0),
               },
        [63] =
            {
               .flag = 0xF,
               .kind = SpawnEntity(15, 255, 255, 255),
               },
};  // 0x0834BE6C

const PreloadEntity gResistanceBaseObjectPreloads[41] = {
    {
     OM216_CAT_1, 254,
     832, 7,
     3, 3,
     0, },
    {
     OM217_CAT_2, 254,
     860, 7,
     3, 3,
     0, },
    {
     OM231_PLANT, 254,
     877, 5,
     3, 3,
     0, },
    {
     OM163_GRAFFITI_ZERO1, B8(11011110),
     891, 8,
     3, 3,
     },
    {
     OM164_GRAFFITI_CIEL, 222,
     921, 9,
     3, 3,
     0, },
    {
     OM167_LIFE_ENERGY, 254,
     442, 11,
     3, 3,
     0, },
    {
     OM201_OPERATOR, 1,
     544, 5,
     3, 3,
     0, },
    {
     OM202_TRANS_SERVER, 1,
     565, 6,
     3, 3,
     1, },
    {
     OM204_MISSION_SELECT, 1,
     996, 7,
     3, 3,
     0, },
    {
     OM115_ELEVATOR, 0,
     528, 4,
     3, 3,
     1, },
    {
     OM137_ELEVATOR_WOOD, 0,
     528, 4,
     3, 3,
     1, },
    {
     OM138_ELEVATOR_MMX, 0,
     528, 4,
     3, 3,
     1, },
    {
     OM190_HIRONDELLE, 2,
     612, 5,
     3, 3,
     0, },
    {
     OM196_ANDREW, 2,
     624, 5,
     3, 3,
     0, },
    {
     OM195_HIBOU, 2,
     664, 5,
     3, 3,
     0, },
    {
     OM198_PERROQUIET, 2,
     705, 6,
     3, 3,
     0, },
    {
     OM189_FAUCON, 2,
     729, 5,
     3, 3,
     0, },
    {
     OM218_SEAGULL, 2,
     749, 5,
     3, 3,
     0, },
    {
     OM179_SNOW, 6,
     796, 5,
     3, 3,
     1, },
    {
     OM197_MENART, 4,
     612, 6,
     3, 3,
     0, },
    {
     OM130_PROLOGUE_RESISTANCE, 4,
     628, 5,
     3, 3,
     0, },
    {
     OM189_FAUCON, 4,
     682, 5,
     3, 3,
     0, },
    {
     OM230_FLYING_FISH, 4,
     702, 5,
     3, 3,
     },
    {
     OM187_ALOUETTE, 8,
     512, 7,
     3, 3,
     0, },
    {
     OM144_CIEL_COMP_0, 0,
     569, 4,
     3, 3,
     1, },
    {
     OM145_CIEL_COMP_1, 0,
     569, 4,
     3, 3,
     1, },
    {
     OM146_CIEL_COMP_2, 0,
     569, 4,
     3, 3,
     1, },
    {
     OM147_CIEL_COMP_3, 0,
     569, 4,
     3, 3,
     1, },
    {
     OM148_CIEL_COMP_4, 0,
     569, 4,
     3, 3,
     1, },
    {
     OM194_CERVEAU, 16,
     512, 5,
     3, 3,
     0, },
    {
     OM192_ROCINOLLE, 16,
     576, 4,
     3, 3,
     0, },
    {
     OM193_DOIGT, 32,
     512, 4,
     3, 3,
     0, },
    {
     OM199_PIC, 32,
     527, 4,
     3, 3,
     0, },
    {
     OM191_AUTRUCHE, 32,
     540, 4,
     3, 3,
     0, },
    {
     OM189_FAUCON, 32,
     555, 4,
     3, 3,
     0, },
    {
     OM188_KISS, 32,
     575, 4,
     3, 3,
     0, },
    {
     OM130_PROLOGUE_RESISTANCE, 32,
     591, 4,
     3, 3,
     0, },
    {
     OM162_PAINTING_MMBN, (1 << 5),
     645, 6,
     3, 3,
     },
    {
     OM166_PAINTING_CIEL, 32,
     662, 9,
     3, 3,
     0, },
    {
     OM165_GRAFFITI_ZERO2, 32,
     680, 8,
     3, 3,
     0, },
    {
     255, 255,
     4095, 15,
     1, 3,
     1, },
};

// clang-format off
const SpawnPoint gResistanceBaseEntityCoord[241] = {
  [0] = { -0x80000000, -0x8000, 0 },
  [1] = { 0x0000000F, 0x001C, CMD_EXIT },
  [2] = { 0x0000000F, 0x0030, CMD_EXIT },
  [3] = { 0x0000000F, 0x0058, CMD_EXIT },
  [4] = { 0x0000000F, 0x006B, CMD_EXIT },
  [5] = { 0x0000000F, 0x0080, CMD_EXIT },
  [6] = { 0x00000011, 0x002B, 50 },
  [7] = { 0x00000011, 0x0080, POTTED_PLANT },
  [8] = { 0x00000012, 0x001A, ROUGE },
  [9] = { 0x00000012, 0x001A, MISSION_LOCATION },
  [10] = { 0x00000012, 0x0058, CAT_47 },
  [11] = { 0x00000012, 0x006B, POTTED_PLANT },
  [12] = { 0x00000012, 0x0080, FLOWER },
  [13] = { 0x00000013, 0x0058, CAT_46 },
  [14] = { 0x00000013, 0x006B, FLOWER },
  [15] = { 0x00000014, 0x001C, CIEL },
  [16] = { 0x00000014, 0x0030, CAT_46 },
  [17] = { 0x00000014, 0x0058, CAT_47 },
  [18] = { 0x00000014, 0x006B, DOOR },
  [19] = { 0x00000014, 0x0080, CAT_46 },
  [20] = { 0x00000015, 0x0058, CAT_46 },
  [21] = { 0x00000016, 0x001C, CMD_FLOATING },
  [22] = { 0x00000016, 0x0058, CAT_46 },
  [23] = { 0x00000017, 0x0058, CAT_46 },
  [24] = { 0x00000017, 0x0080, CAT_47 },
  [25] = { 0x00000018, 0x0030, CAT_47 },
  [26] = { 0x00000018, 0x0058, CAT_46 },
  [27] = { 0x00000018, 0x006B, CAT_46 },
  [28] = { 0x00000019, 0x0058, 60 },
  [29] = { 0x0000001A, 0x001A, JOAN },
  [30] = { 0x0000001A, 0x0030, 55 },
  [31] = { 0x0000001A, 0x0058, FLOWER },
  [32] = { 0x0000001A, 0x006B, DOOR },
  [33] = { 0x0000001A, 0x007B, 50 },
  [34] = { 0x0000001B, 0x0030, POTTED_PLANT },
  [35] = { 0x0000001B, 0x0058, 25 },
  [36] = { 0x0000001B, 0x0080, 36 },
  [37] = { 0x0000001C, 0x0030, FLOWER },
  [38] = { 0x0000001C, 0x0058, POTTED_PLANT },
  [39] = { 0x0000001D, 0x001C, CMD_EXIT },
  [40] = { 0x0000001D, 0x006B, POTTED_PLANT },
  [41] = { 0x0000001E, 0x006B, CAT_47 },
  [42] = { 0x00000020, 0x006B, DOOR },
  [43] = { 0x00000023, 0x006B, FLOWER },
  [44] = { 0x00000024, 0x006A, 50 },
  [45] = { 0x00000024, 0x006B, CAT_46 },
  [46] = { 0x00000026, 0x006B, DOOR },
  [47] = { 0x0000002A, 0x006B, 39 },
  [48] = { 0x0000002D, 0x0080, CMD_EXIT },
  [49] = { 0x00000031, 0x0080, CAT_47 },
  [50] = { 0x00000032, 0x0035, SEAGULLS },
  [51] = { 0x00000033, 0x0080, CAT_46 },
  [52] = { 0x00000035, 0x0039, 15 },
  [53] = { 0x00000035, 0x0080, 37 },
  [54] = { 0x00000038, 0x007B, 50 },
  [55] = { 0x00000039, 0x0080, POTTED_PLANT },
  [56] = { 0x0000003A, 0x0039, CAT_46 },
  [57] = { 0x0000003A, 0x0080, FLOWER },
  [58] = { 0x0000003C, 0x006B, CMD_EXIT },
  [59] = { 0x0000003E, 0x006B, POTTED_PLANT },
  [60] = { 0x0000003F, 0x0039, FLOWER },
  [61] = { 0x0000003F, 0x006B, FLOWER },
  [62] = { 0x00000040, 0x0039, FLOWER },
  [63] = { 0x00000041, 0x0039, FLOWER },
  [64] = { 0x00000041, 0x006B, DOOR },
  [65] = { 0x00000044, 0x004D, FLOWER },
  [66] = { 0x00000044, 0x006B, CAT_46 },
  [67] = { 0x00000045, 0x004D, FLOWER },
  [68] = { 0x00000045, 0x0057, POTTED_PLANT },
  [69] = { 0x00000045, 0x006B, CAT_47 },
  [70] = { 0x00000047, 0x004D, DOOR },
  [71] = { 0x00000047, 0x006B, DOOR },
  [72] = { 0x00000049, 0x0057, DOOR },
  [73] = { 0x0000004A, 0x0043, 10 },
  [74] = { 0x0000004A, 0x006B, CAT_46 },
  [75] = { 0x0000004B, 0x004D, CAT_46 },
  [76] = { 0x0000004B, 0x006A, 50 },
  [77] = { 0x0000004B, 0x0080, CMD_EXIT },
  [78] = { 0x0000004C, 0x0057, CAT_46 },
  [79] = { 0x0000004D, 0x0025, 21 },
  [80] = { 0x0000004D, 0x0039, DOOR },
  [81] = { 0x0000004D, 0x0043, DOOR_ANDREW1UP },
  [82] = { 0x0000004D, 0x006B, DOOR },
  [83] = { 0x0000004F, 0x004D, 12 },
  [84] = { 0x00000050, 0x006B, POTTED_PLANT },
  [85] = { 0x00000050, 0x0080, CAT_46 },
  [86] = { 0x00000051, 0x0043, CAT_47 },
  [87] = { 0x00000051, 0x006B, FLOWER },
  [88] = { 0x00000052, 0x0080, CAT_47 },
  [89] = { 0x00000053, 0x001B, 29 },
  [90] = { 0x00000053, 0x006B, DOOR },
  [91] = { 0x00000054, 0x002F, CAT_46 },
  [92] = { 0x00000054, 0x0057, 17 },
  [93] = { 0x00000054, 0x0080, 38 },
  [94] = { 0x00000055, 0x0043, FLOWER },
  [95] = { 0x00000055, 0x006B, CAT_47 },
  [96] = { 0x00000056, 0x0043, FLOWER },
  [97] = { 0x00000056, 0x007B, 50 },
  [98] = { 0x00000057, 0x004D, DOOR },
  [99] = { 0x00000057, 0x006B, 43 },
  [100] = { 0x00000057, 0x0080, POTTED_PLANT },
  [101] = { 0x00000058, 0x0057, CAT_47 },
  [102] = { 0x00000058, 0x0080, FLOWER },
  [103] = { 0x00000059, 0x0025, CAT_46 },
  [104] = { 0x00000059, 0x0039, CAT_46 },
  [105] = { 0x00000059, 0x004D, CAT_47 },
  [106] = { 0x0000005A, 0x0022, PHANTOM_ELF },
  [107] = { 0x0000005B, 0x002F, POTTED_PLANT },
  [108] = { 0x0000005B, 0x0043, CAT_46 },
  [109] = { 0x0000005D, 0x0039, CAT_47 },
  [110] = { 0x0000005E, 0x0025, CAT_46 },
  [111] = { 0x0000005E, 0x002F, CAT_47 },
  [112] = { 0x00000060, 0x0051, 51 },
  [113] = { 0x00000065, 0x001E, CAT_47 },
  [114] = { 0x00000069, 0x0033, 52 },
  [115] = { 0x00000069, 0x006C, CMD_EXIT },
  [116] = { 0x00000069, 0x0080, CMD_EXIT },
  [117] = { 0x0000006B, 0x004D, CAT_47 },
  [118] = { 0x0000006B, 0x006C, POTTED_PLANT },
  [119] = { 0x0000006C, 0x004D, CAT_46 },
  [120] = { 0x0000006C, 0x006C, FLOWER },
  [121] = { 0x0000006E, 0x006C, CAT_46 },
  [122] = { 0x0000006E, 0x0080, CAT_46 },
  [123] = { 0x0000006F, 0x0043, CAT_47 },
  [124] = { 0x00000070, 0x002F, POTTED_PLANT },
  [125] = { 0x00000070, 0x0080, CAT_47 },
  [126] = { 0x00000071, 0x002F, POTTED_PLANT },
  [127] = { 0x00000071, 0x0039, 9 },
  [128] = { 0x00000072, 0x0025, CAT_47 },
  [129] = { 0x00000072, 0x0080, 31 },
  [130] = { 0x00000074, 0x0025, CAT_46 },
  [131] = { 0x00000074, 0x007B, 50 },
  [132] = { 0x00000074, 0x0080, FLOWER },
  [133] = { 0x00000075, 0x002F, CAT_46 },
  [134] = { 0x00000075, 0x0057, POTTED_PLANT },
  [135] = { 0x00000075, 0x006C, CAT_47 },
  [136] = { 0x00000075, 0x0080, DISK_099 },
  [137] = { 0x00000076, 0x0038, 62 },
  [138] = { 0x00000076, 0x0039, 61 },
  [139] = { 0x00000076, 0x0043, 34 },
  [140] = { 0x00000076, 0x004D, 35 },
  [141] = { 0x00000076, 0x0080, POTTED_PLANT },
  [142] = { 0x00000078, 0x0057, CAT_47 },
  [143] = { 0x00000078, 0x006C, FLOWER },
  [144] = { 0x00000079, 0x006C, POTTED_PLANT },
  [145] = { 0x0000007A, 0x0039, CAT_46 },
  [146] = { 0x0000007B, 0x0057, DOOR },
  [147] = { 0x0000007C, 0x0039, DOOR },
  [148] = { 0x0000007C, 0x0043, DOOR },
  [149] = { 0x0000007D, 0x006C, CAT_46 },
  [150] = { 0x0000007E, 0x001B, 30 },
  [151] = { 0x0000007F, 0x0037, ELPIZO_ELF },
  [152] = { 0x0000007F, 0x004D, DOOR },
  [153] = { 0x00000080, 0x0039, POTTED_PLANT },
  [154] = { 0x00000080, 0x0043, POTTED_PLANT },
  [155] = { 0x00000081, 0x0039, FLOWER },
  [156] = { 0x00000082, 0x004D, CAT_46 },
  [157] = { 0x00000083, 0x006C, 19 },
  [158] = { 0x00000084, 0x004D, FLOWER },
  [159] = { 0x00000085, 0x006C, 26 },
  [160] = { 0x00000087, 0x0080, CMD_EXIT },
  [161] = { 0x0000008A, 0x0080, CAT_46 },
  [162] = { 0x0000008B, 0x0080, FLOWER },
  [163] = { 0x0000008C, 0x0057, 13 },
  [164] = { 0x0000008C, 0x0080, FLOWER },
  [165] = { 0x0000008D, 0x0080, CAT_46 },
  [166] = { 0x0000008F, 0x0080, CAT_47 },
  [167] = { 0x00000090, 0x0057, POTTED_PLANT },
  [168] = { 0x00000091, 0x0080, 40 },
  [169] = { 0x00000093, 0x0080, POTTED_PLANT },
  [170] = { 0x00000094, 0x0080, POTTED_PLANT },
  [171] = { 0x00000096, 0x006C, CMD_EXIT },
  [172] = { 0x00000097, 0x0057, CAT_46 },
  [173] = { 0x0000009A, 0x0057, CAT_47 },
  [174] = { 0x0000009A, 0x006C, CAT_46 },
  [175] = { 0x0000009E, 0x006C, 59 },
  [176] = { 0x000000A0, 0x006C, FLOWER },
  [177] = { 0x000000A1, 0x006C, POTTED_PLANT },
  [178] = { 0x000000A2, 0x0059, 44 },
  [179] = { 0x000000A3, 0x0069, 50 },
  [180] = { 0x000000A3, 0x006C, CAT_47 },
  [181] = { 0x000000A5, 0x0080, CMD_EXIT },
  [182] = { 0x000000A7, 0x006C, 33 },
  [183] = { 0x000000AA, 0x006C, 46 },
  [184] = { 0x000000AA, 0x0080, 41 },
  [185] = { 0x000000B3, 0x006C, CMD_EXIT },
  [186] = { 0x000000B4, 0x0012, CMD_EXIT },
  [187] = { 0x000000B4, 0x0026, CMD_EXIT },
  [188] = { 0x000000B5, 0x0039, FLOWER },
  [189] = { 0x000000B6, 0x0012, 28 },
  [190] = { 0x000000B6, 0x0026, POTTED_PLANT },
  [191] = { 0x000000B6, 0x0039, POTTED_PLANT },
  [192] = { 0x000000B7, 0x0026, FLOWER },
  [193] = { 0x000000BA, 0x0026, 14 },
  [194] = { 0x000000BA, 0x0039, DOOR },
  [195] = { 0x000000BB, 0x0012, 11 },
  [196] = { 0x000000BC, 0x0026, CAT_46 },
  [197] = { 0x000000BD, 0x0012, 22 },
  [198] = { 0x000000BF, 0x0026, CAT_47 },
  [199] = { 0x000000C0, 0x0026, 24 },
  [200] = { 0x000000C3, 0x0033, 53 },
  [201] = { 0x000000C3, 0x0058, CMD_EXIT },
  [202] = { 0x000000C3, 0x006C, CMD_EXIT },
  [203] = { 0x000000C3, 0x0080, CMD_EXIT },
  [204] = { 0x000000C5, 0x0055, 50 },
  [205] = { 0x000000C5, 0x006C, CAT_46 },
  [206] = { 0x000000C6, 0x0039, 18 },
  [207] = { 0x000000C7, 0x0058, CAT_47 },
  [208] = { 0x000000C8, 0x006C, CAT_47 },
  [209] = { 0x000000C8, 0x0080, CAT_47 },
  [210] = { 0x000000CA, 0x0058, 16 },
  [211] = { 0x000000CA, 0x0080, CAT_46 },
  [212] = { 0x000000CB, 0x006C, 32 },
  [213] = { 0x000000CC, 0x0058, 27 },
  [214] = { 0x000000CD, 0x0058, CAT_46 },
  [215] = { 0x000000CE, 0x0038, 50 },
  [216] = { 0x000000CE, 0x0067, 50 },
  [217] = { 0x000000CE, 0x007B, 50 },
  [218] = { 0x000000CE, 0x0080, 42 },
  [219] = { 0x000000CF, 0x0058, POTTED_PLANT },
  [220] = { 0x000000CF, 0x006C, POTTED_PLANT },
  [221] = { 0x000000CF, 0x0080, FLOWER },
  [222] = { 0x000000D0, 0x0039, DOOR },
  [223] = { 0x000000D0, 0x0058, FLOWER },
  [224] = { 0x000000D0, 0x006C, FLOWER },
  [225] = { 0x000000D0, 0x0080, POTTED_PLANT },
  [226] = { 0x000000D2, 0x0026, CMD_EXIT },
  [227] = { 0x000000D4, 0x0026, POTTED_PLANT },
  [228] = { 0x000000D4, 0x0038, 54 },
  [229] = { 0x000000D5, 0x0010, ROUGE },
  [230] = { 0x000000D5, 0x0026, FLOWER },
  [231] = { 0x000000D6, 0x0026, CAT_47 },
  [232] = { 0x000000D6, 0x0039, DOOR },
  [233] = { 0x000000D8, 0x0026, CAT_46 },
  [234] = { 0x000000D9, 0x0012, CMD_FLOATING },
  [235] = { 0x000000DA, 0x0039, POTTED_PLANT },
  [236] = { 0x000000DB, 0x0039, FLOWER },
  [237] = { 0x000000DD, 0x0010, JOAN },
  [238] = { 0x000000DD, 0x0026, CERVEAU },
  [239] = { 0x000000DF, 0x0026, 23 },
  [240] = { 0x7FFFFFFF, 0x7FFF, 0 },
};
// clang-format on

#undef DOOR
#undef CIEL
#undef FLOWER
#undef ROUGE
#undef CERVEAU