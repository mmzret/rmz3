#include "spawn.h"

#include "enemy_id.h"
#include "global.h"
#include "pickup_id.h"
#include "solid_id.h"

const SpawnTemplate gOldResidentialEntity[37] = {
    [0] = {0},
    [1] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_GENERAL, ITEM_LIFE_M, 2),
           },
    [2] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_GENERAL, ITEM_LIFE_L, 2),
           },
    [3] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_GENERAL, ITEM_EC_L, 2),
           },
    [4] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_GENERAL, ITEM_EXLIFE, 2),
           },
    [5] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_2D_BLUE, 0, 0),
           },
    [6] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_2D_BLUE, 2, 0),
           },
    [7] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_2D_GRAY_V, 2, 0),
           },
    [8] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_2D_GRAY_V, 0, 0),
           },
    [9] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_2D_GRAY_V, 1, 0),
           },
    [10] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_3D, 0, 0),
           },
    [11] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_3D, 0, 1),
           },
    [12] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_BURNABLE_WOOD, 0, 0),
           },
    [13] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CRUMBLING_ROCK, 0, 0),
           },
    [14] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CRUMBLING_ROCK, 1, 0),
           },
    [15] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CRUMBLING_ROCK, 2, 0),
           },
    [16] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_UNK_011, 0, 0),
           },
    [17] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_P_HUNTER, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           .virusID = VIRUS_BEETANK,
           },
    [18] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_PILLER_CANNON, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           },
    [19] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_PILLER_CANNON, 1, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           },
    [20] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_GYRO_CANNON, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 2,
           .virusID = VIRUS_SWORDY,
           },
    [21] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_MELLNET, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 2,
           },
    [22] =
        {
           .flag = SF_NO_CULLING,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_SEIMERAN, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           },
    [23] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_P_BOMBER, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           },
    [24] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_GENERAL, ITEM_SUBTANK1, 2),
           },
    [25] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 1, 2),
           },
    [26] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 13, 2),
           },
    [27] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 48, 2),
           },
    [28] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 74, 2),
           },
    [29] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 112, 2),
           },
    [30] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 1, 28),
           },
    [31] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 1, 39),
           },
    [32] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 1, 254),
           },
    [33] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 1, 255),
           },
    [34] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CYBERSPACE_DOOR, 0, 0),
           },
    [35] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CYBERSPACE_DOOR, 1, 0),
           },
    [36] =
        {
           .flag = 0xF,
           .kind = SpawnEntity(15, 255, 255, 255),
           },
};  // 0x08348A3C

const PreloadEntity gOldResidentialObjectPreloads[15] = {
    {
     48,  0,
     640,     7,
     3,         3,
     0, },
    {
     19,  7,
     512,      4,
     1,       1,
     0, },
    {
     68,  7,
     642,   5,
     3,        3,
     1, },
    {
     72,  7,
     674,    5,
     3,     3,
     1, },
    {
     32, 7,
     682,6,
     3,  3,
     0, },
    {
     119,    7,
     744,   7,
     1,      3,
     0, },
    {
     61,  7,
     512,  13,
     1, 2,
     0, },
    {
     62,   7,
     541,      4,
     1,    2,
     0, },
    {
     23, 1,
     807,       8,
     1,        1,
     0, },
    {
     63,  1,
     807,     8,
     1,         2,
     0, },
    {
     229,  2,
     807,      8,
     3,       3,
     0, },
    {
     105,  6,
     877,   9,
     1,        3,
     0, },
    {
     8,  4,
     807,    8,
     1,     3,
     0, },
    {
     221, 127,
     512,4,
     2,3,
     0, },
    {
     255,    255,
     4095, 15,
     1,  3,
     1, },
};

// clang-format off
const SpawnPoint gOldResidentialEntityCoord[159] = {
    [0] = { -0x80000000, -0x8000, 0 },
    [1] = { 0x0000000F, 0x004E, 11 },
    [2] = { 0x00000014, 0x004B, 16 },
    [3] = { 0x00000014, 0x004D, 16 },
    [4] = { 0x0000001C, 0x004E, 32 },
    [5] = { 0x0000001D, 0x004D, 16 },
    [6] = { 0x00000028, 0x004E, 31 },
    [7] = { 0x0000002C, 0x002F, 17 },
    [8] = { 0x00000037, 0x002F, 17 },
    [9] = { 0x00000039, 0x002F, 34 },
    [10] = { 0x0000003C, 0x004E, 11 },
    [11] = { 0x00000043, 0x004E, 3 },
    [12] = { 0x00000044, 0x002F, 17 },
    [13] = { 0x0000004A, 0x0049, 1 },
    [14] = { 0x0000004E, 0x004E, 17 },
    [15] = { 0x00000050, 0x0021, 3 },
    [16] = { 0x00000050, 0x0026, 3 },
    [17] = { 0x00000051, 0x004D, 16 },
    [18] = { 0x00000052, 0x002F, 10 },
    [19] = { 0x00000056, 0x0028, 20 },
    [20] = { 0x00000056, 0x0049, 25 },
    [21] = { 0x0000005A, 0x0023, 17 },
    [22] = { 0x0000005F, 0x001F, 12 },
    [23] = { 0x0000005F, 0x0021, 12 },
    [24] = { 0x0000005F, 0x0023, 10 },
    [25] = { 0x00000067, 0x0025, 20 },
    [26] = { 0x00000069, 0x004E, 11 },
    [27] = { 0x0000006D, 0x001B, 16 },
    [28] = { 0x0000006F, 0x0012, 10 },
    [29] = { 0x00000073, 0x001B, 16 },
    [30] = { 0x00000074, 0x0049, 17 },
    [31] = { 0x00000075, 0x0010, 17 },
    [32] = { 0x00000076, 0x0049, 29 },
    [33] = { 0x00000077, 0x0026, 22 },
    [34] = { 0x00000078, 0x000F, 16 },
    [35] = { 0x00000079, 0x001C, 17 },
    [36] = { 0x0000007D, 0x0015, 12 },
    [37] = { 0x0000007D, 0x0027, 16 },
    [38] = { 0x0000007D, 0x0029, 16 },
    [39] = { 0x0000007D, 0x002B, 16 },
    [40] = { 0x0000007D, 0x002D, 16 },
    [41] = { 0x0000007E, 0x000F, 16 },
    [42] = { 0x00000081, 0x002E, 10 },
    [43] = { 0x00000087, 0x0012, 22 },
    [44] = { 0x00000087, 0x004E, 11 },
    [45] = { 0x0000008D, 0x001B, 4 },
    [46] = { 0x00000090, 0x004D, 16 },
    [47] = { 0x00000092, 0x0011, 12 },
    [48] = { 0x00000092, 0x0019, 12 },
    [49] = { 0x00000092, 0x0049, 3 },
    [50] = { 0x00000093, 0x0011, 12 },
    [51] = { 0x00000093, 0x0049, 3 },
    [52] = { 0x00000094, 0x0049, 3 },
    [53] = { 0x0000009E, 0x000D, 12 },
    [54] = { 0x000000A3, 0x000E, 20 },
    [55] = { 0x000000A4, 0x0012, 35 },
    [56] = { 0x000000A5, 0x0030, 11 },
    [57] = { 0x000000AF, 0x0030, 17 },
    [58] = { 0x000000B3, 0x0012, 8 },
    [59] = { 0x000000B6, 0x003A, 28 },
    [60] = { 0x000000B7, 0x003A, 4 },
    [61] = { 0x000000BA, 0x0030, 17 },
    [62] = { 0x000000BC, 0x003A, 17 },
    [63] = { 0x000000BF, 0x0031, 12 },
    [64] = { 0x000000C0, 0x0031, 12 },
    [65] = { 0x000000C2, 0x0012, 8 },
    [66] = { 0x000000D1, 0x0012, 8 },
    [67] = { 0x000000D2, 0x0023, 11 },
    [68] = { 0x000000D2, 0x0057, 11 },
    [69] = { 0x000000D7, 0x0049, 27 },
    [70] = { 0x000000D8, 0x0049, 2 },
    [71] = { 0x000000DA, 0x0049, 17 },
    [72] = { 0x000000DE, 0x004F, 3 },
    [73] = { 0x000000DF, 0x004F, 3 },
    [74] = { 0x000000E6, 0x000D, 10 },
    [75] = { 0x000000EE, 0x0010, 17 },
    [76] = { 0x000000F2, 0x0016, 13 },
    [77] = { 0x000000F2, 0x001B, 13 },
    [78] = { 0x000000F2, 0x0023, 14 },
    [79] = { 0x000000F2, 0x0026, 1 },
    [80] = { 0x000000F2, 0x0027, 13 },
    [81] = { 0x000000F2, 0x0037, 15 },
    [82] = { 0x000000F4, 0x0016, 14 },
    [83] = { 0x000000F4, 0x001B, 14 },
    [84] = { 0x000000F4, 0x0023, 15 },
    [85] = { 0x000000F4, 0x0027, 14 },
    [86] = { 0x000000F4, 0x002C, 13 },
    [87] = { 0x000000F4, 0x0039, 13 },
    [88] = { 0x000000F6, 0x0016, 14 },
    [89] = { 0x000000F6, 0x001B, 15 },
    [90] = { 0x000000F6, 0x0020, 13 },
    [91] = { 0x000000F6, 0x0027, 15 },
    [92] = { 0x000000F6, 0x002C, 15 },
    [93] = { 0x000000F6, 0x0039, 15 },
    [94] = { 0x000000F8, 0x0011, 13 },
    [95] = { 0x000000F8, 0x0016, 15 },
    [96] = { 0x000000F8, 0x001F, 3 },
    [97] = { 0x000000F8, 0x0020, 15 },
    [98] = { 0x000000F8, 0x0032, 13 },
    [99] = { 0x000000F8, 0x0037, 13 },
    [100] = { 0x000000FA, 0x0011, 14 },
    [101] = { 0x000000FA, 0x0016, 13 },
    [102] = { 0x000000FA, 0x002D, 13 },
    [103] = { 0x000000FA, 0x0032, 15 },
    [104] = { 0x000000FA, 0x0037, 14 },
    [105] = { 0x000000FB, 0x0015, 3 },
    [106] = { 0x000000FC, 0x000E, 20 },
    [107] = { 0x000000FC, 0x0011, 15 },
    [108] = { 0x000000FC, 0x0016, 15 },
    [109] = { 0x000000FC, 0x001E, 13 },
    [110] = { 0x000000FC, 0x0023, 14 },
    [111] = { 0x000000FC, 0x0027, 20 },
    [112] = { 0x000000FC, 0x002D, 14 },
    [113] = { 0x000000FC, 0x0036, 3 },
    [114] = { 0x000000FC, 0x0037, 15 },
    [115] = { 0x000000FD, 0x0036, 3 },
    [116] = { 0x0000012E, 0x0018, 24 },
    [117] = { 0x0000012F, 0x002C, 17 },
    [118] = { 0x00000131, 0x0018, 3 },
    [119] = { 0x00000134, 0x0030, 22 },
    [120] = { 0x00000138, 0x0022, 23 },
    [121] = { 0x0000013A, 0x0044, 34 },
    [122] = { 0x0000013D, 0x0030, 17 },
    [123] = { 0x0000013F, 0x0020, 23 },
    [124] = { 0x00000143, 0x003C, 17 },
    [125] = { 0x00000147, 0x002B, 1 },
    [126] = { 0x00000147, 0x0036, 17 },
    [127] = { 0x00000151, 0x0020, 23 },
    [128] = { 0x00000156, 0x0022, 30 },
    [129] = { 0x0000015B, 0x0022, 22 },
    [130] = { 0x0000015F, 0x0035, 17 },
    [131] = { 0x0000015F, 0x003A, 17 },
    [132] = { 0x00000161, 0x004D, 26 },
    [133] = { 0x00000166, 0x0017, 1 },
    [134] = { 0x00000168, 0x003F, 18 },
    [135] = { 0x0000016F, 0x0021, 16 },
    [136] = { 0x0000016F, 0x0030, 22 },
    [137] = { 0x00000170, 0x0019, 10 },
    [138] = { 0x00000170, 0x0024, 23 },
    [139] = { 0x00000170, 0x004D, 10 },
    [140] = { 0x00000171, 0x0021, 16 },
    [141] = { 0x00000173, 0x0021, 16 },
    [142] = { 0x00000174, 0x0020, 2 },
    [143] = { 0x00000176, 0x0024, 23 },
    [144] = { 0x00000176, 0x0040, 18 },
    [145] = { 0x00000179, 0x002E, 17 },
    [146] = { 0x0000017C, 0x002E, 17 },
    [147] = { 0x0000017E, 0x003D, 18 },
    [148] = { 0x00000186, 0x003E, 18 },
    [149] = { 0x00000191, 0x0044, 22 },
    [150] = { 0x0000019A, 0x0044, 17 },
    [151] = { 0x000001A3, 0x0042, 17 },
    [152] = { 0x000001A7, 0x0042, 35 },
    [153] = { 0x000001B0, 0x0040, 17 },
    [154] = { 0x000001C1, 0x0044, 5 },
    [155] = { 0x000001D0, 0x0012, 5 },
    [156] = { 0x000001D0, 0x0044, 6 },
    [157] = { 0x000001DF, 0x0044, 6 },
    [158] = { 0x7FFFFFFF, 0x7FFF, 0 },
};
// clang-format on
