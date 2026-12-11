#include "spawn.h"

#include "enemy_id.h"
#include "global.h"
#include "pickup_id.h"
#include "solid_id.h"

const SpawnTemplate gSunkenLibraryEntity[37] = {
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
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_2D_BLUE, 1, 0),
           },
    [7] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_2D_GRAY_V, 0, 0),
           },
    [8] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_2D_GRAY_V, 1, 0),
           },
    [9] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_2D_GRAY_V, 2, 0),
           },
    [10] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_3D, 2, 0),
           },
    [11] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_DOOR_3D, 2, 1),
           },
    [12] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_TURTLOID_S, 0, 1),
           },
    [13] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 33, 2),
           },
    [14] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 51, 2),
           },
    [15] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 125, 2),
           },
    [16] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 10, 2),
           },
    [17] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 16, 2),
           },
    [18] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 17, 2),
           },
    [19] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 18, 2),
           },
    [20] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 0, 94),
           },
    [21] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 0, 254),
           },
    [22] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 0, 255),
           },
    [23] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CYBERSPACE_DOOR, 0, 0),
           },
    [24] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CYBERSPACE_DOOR, 1, 0),
           },
    [25] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_CLAVEKER, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 2,
           },
    [26] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_SHELLUNO, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 3,
           },
    [27] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_SHARKSEAL_X, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 3,
           .virusID = VIRUS_PUFFY,
           },
    [28] =
        {
           .flag = SF_NO_CULLING,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_LEMMINGLES_NEST, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           },
    [29] =
        {
           .flag = SF_NO_CULLING,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_LEMMINGLES_NEST, 1, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           },
    [30] =
        {
           .flag = SF_NO_CULLING,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_LEMMINGLES_NEST, 4, 0),
           .attr = SA_KNIGHT,
           },
    [31] =
        {
           .flag = SF_NO_CULLING,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_LEMMINGLES_NEST, 5, 0),
           .attr = SA_KNIGHT,
           },
    [32] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_CANNON_HOPPER, 1, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           },
    [33] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_MAIN_NPC, 4, 0),
           },
    [34] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 2, 43),
           },
    [35] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 96, 2),
           },
    [36] =
        {
           .flag = 0xF,
           .kind = SpawnEntity(15, 255, 255, 255),
           },
};  // 0x0834AE4C

const PreloadEntity gSunkenLibraryObjectPreloads[12] = {
    {
     OM121_TURTLOID_S, 1,
     512,    4,
     3,                     3,
     0, },
    {
     117,               1,
     681,    5,
     1,                   3,
     0, },
    {
     53,               1,
     724,  6,
     1,                    3,
     0, },
    {
     24,               2,
     512,   4,
     1,                 1,
     0, },
    {
     29, 2,
     602,5,
     1,  3,
     0, },
    {
     30,                 2,
     682,  6,
     1,                  3,
     0, },
    {
     220,               2,
     703, 7,
     1, 3,
     0, },
    {
     61,                2,
     512,     13,
     1,                2,
     0, },
    {
     65,              2,
     541,      4,
     1,                    2,
     0, },
    {
     66,               2,
     759,    8,
     1,                     2,
     0, },
    {
     221,               127,
     681,     5,
     2,                   3,
     0, },
    {
     255,               255,
     4095,  15,
     1,                    3,
     1, },
};

// clang-format off
const SpawnPoint gSunkenLibraryEntityCoord[99] = {
    [0] = { -0x80000000, -0x8000, 0 },
    [1] = { 0x0000000F, 0x004E, 11 },
    [2] = { 0x0000001D, 0x004E, 9 },
    [3] = { 0x00000029, 0x004E, 16 },
    [4] = { 0x00000034, 0x0015, 25 },
    [5] = { 0x00000039, 0x001E, 23 },
    [6] = { 0x0000003C, 0x004E, 11 },
    [7] = { 0x00000049, 0x0023, 12 },
    [8] = { 0x0000004A, 0x004E, 9 },
    [9] = { 0x0000004E, 0x0026, 26 },
    [10] = { 0x0000004E, 0x004E, 17 },
    [11] = { 0x00000053, 0x0023, 12 },
    [12] = { 0x00000059, 0x0026, 26 },
    [13] = { 0x0000005B, 0x0019, 1 },
    [14] = { 0x0000005D, 0x0023, 12 },
    [15] = { 0x0000005E, 0x0019, 15 },
    [16] = { 0x00000066, 0x0026, 1 },
    [17] = { 0x00000069, 0x004E, 11 },
    [18] = { 0x0000006C, 0x0026, 26 },
    [19] = { 0x0000006D, 0x0023, 12 },
    [20] = { 0x00000073, 0x0026, 14 },
    [21] = { 0x00000074, 0x001C, 25 },
    [22] = { 0x00000077, 0x004E, 9 },
    [23] = { 0x00000079, 0x0026, 26 },
    [24] = { 0x0000007B, 0x0023, 12 },
    [25] = { 0x0000007F, 0x004E, 18 },
    [26] = { 0x0000008A, 0x0026, 26 },
    [27] = { 0x00000096, 0x0040, 11 },
    [28] = { 0x00000099, 0x001F, 25 },
    [29] = { 0x000000A4, 0x0040, 9 },
    [30] = { 0x000000A7, 0x0044, 19 },
    [31] = { 0x000000AC, 0x001F, 25 },
    [32] = { 0x000000BF, 0x001F, 25 },
    [33] = { 0x000000C3, 0x004E, 11 },
    [34] = { 0x000000D1, 0x004E, 9 },
    [35] = { 0x000000D9, 0x001F, 25 },
    [36] = { 0x000000DD, 0x0046, 27 },
    [37] = { 0x000000DF, 0x0048, 3 },
    [38] = { 0x000000E8, 0x0024, 34 },
    [39] = { 0x000000F0, 0x0040, 11 },
    [40] = { 0x000000F3, 0x001F, 25 },
    [41] = { 0x000000F8, 0x0026, 13 },
    [42] = { 0x000000FE, 0x0040, 9 },
    [43] = { 0x00000104, 0x0023, 12 },
    [44] = { 0x00000109, 0x0027, 24 },
    [45] = { 0x0000010A, 0x0044, 27 },
    [46] = { 0x0000010C, 0x0046, 1 },
    [47] = { 0x0000010E, 0x0023, 12 },
    [48] = { 0x00000118, 0x0023, 12 },
    [49] = { 0x0000011D, 0x004E, 11 },
    [50] = { 0x00000128, 0x0023, 12 },
    [51] = { 0x0000012A, 0x0029, 20 },
    [52] = { 0x0000012B, 0x004E, 9 },
    [53] = { 0x00000135, 0x0041, 27 },
    [54] = { 0x00000135, 0x0049, 27 },
    [55] = { 0x00000135, 0x004B, 3 },
    [56] = { 0x00000137, 0x0045, 3 },
    [57] = { 0x00000138, 0x000F, 35 },
    [58] = { 0x00000138, 0x0027, 26 },
    [59] = { 0x0000013A, 0x001C, 7 },
    [60] = { 0x00000149, 0x001C, 7 },
    [61] = { 0x0000014A, 0x0040, 11 },
    [62] = { 0x00000151, 0x001C, 33 },
    [63] = { 0x00000158, 0x001C, 9 },
    [64] = { 0x00000158, 0x0040, 9 },
    [65] = { 0x00000167, 0x001C, 9 },
    [66] = { 0x00000170, 0x0018, 32 },
    [67] = { 0x00000176, 0x001C, 32 },
    [68] = { 0x0000017F, 0x001C, 32 },
    [69] = { 0x00000184, 0x0018, 32 },
    [70] = { 0x0000018C, 0x001A, 32 },
    [71] = { 0x00000197, 0x002F, 27 },
    [72] = { 0x0000019F, 0x002D, 10 },
    [73] = { 0x0000019F, 0x0031, 10 },
    [74] = { 0x0000019F, 0x0035, 10 },
    [75] = { 0x0000019F, 0x0039, 10 },
    [76] = { 0x000001A4, 0x002D, 10 },
    [77] = { 0x000001A4, 0x0031, 10 },
    [78] = { 0x000001A4, 0x0035, 10 },
    [79] = { 0x000001A4, 0x0039, 10 },
    [80] = { 0x000001A9, 0x002D, 10 },
    [81] = { 0x000001A9, 0x0031, 10 },
    [82] = { 0x000001A9, 0x0035, 10 },
    [83] = { 0x000001A9, 0x0039, 10 },
    [84] = { 0x000001AE, 0x002D, 10 },
    [85] = { 0x000001AE, 0x0031, 10 },
    [86] = { 0x000001AE, 0x0035, 10 },
    [87] = { 0x000001AE, 0x0039, 10 },
    [88] = { 0x000001B3, 0x002D, 10 },
    [89] = { 0x000001B3, 0x0031, 10 },
    [90] = { 0x000001B3, 0x0035, 10 },
    [91] = { 0x000001B3, 0x0039, 10 },
    [92] = { 0x000001B8, 0x002D, 10 },
    [93] = { 0x000001B8, 0x0031, 10 },
    [94] = { 0x000001B8, 0x0035, 10 },
    [95] = { 0x000001B8, 0x0039, 10 },
    [96] = { 0x000001C0, 0x0034, 27 },
    [97] = { 0x000001C2, 0x002E, 27 },
    [98] = { 0x7FFFFFFF, 0x7FFF, 0 },
};
// clang-format on
