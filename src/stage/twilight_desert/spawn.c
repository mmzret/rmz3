#include "spawn.h"

#include "enemy_id.h"
#include "global.h"
#include "pickup_id.h"
#include "solid_id.h"

const SpawnTemplate gTwilightDesertEntity[31] = {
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
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_P_HUNTER, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           .virusID = VIRUS_BEETANK,
           },
    [11] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_FLOPPER, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 2,
           .virusID = VIRUS_SWORDY,
           },
    [12] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_FLOPPER, 1, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 2,
           .virusID = VIRUS_SWORDY,
           },
    [13] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_FLOPPER, 2, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 2,
           .virusID = VIRUS_SWORDY,
           },
    [14] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_FLOPPER, 3, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 2,
           .virusID = VIRUS_SWORDY,
           },
    [15] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_SHRIMPORIN, 3, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           },
    [16] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_SHRIMPORIN, 4, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           },
    [17] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_PURPLE_NERPLE, 0, 0),
           .attr = SA_KNIGHT,
           .mettaurID = 1,
           .virusID = VIRUS_SWORDY,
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
           .kind = SpawnEntity(ENTITY_ENEMY, ENEMY_CARRYBEE_G, 0, 0),
           .mettaurID = 2,
           },
    [21] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 22, 2),
           },
    [22] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 31, 2),
           },
    [23] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 105, 2),
           },
    [24] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_ITEM, ITEM_DISK, 118, 2),
           },
    [25] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 1, 85),
           },
    [26] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 1, 254),
           },
    [27] =
        {
           .flag = SF_FLAG_1,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CONTAINER, 1, 255),
           },
    [28] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CYBERSPACE_DOOR, 0, 0),
           },
    [29] =
        {
           .flag = SF_RESPAWN,
           .kind = SpawnEntity(ENTITY_SOLID, SOLID_CYBERSPACE_DOOR, 1, 0),
           },
    [30] =
        {
           .flag = 0xF,
           .kind = SpawnEntity(15, 255, 255, 255),
           },
};  // 0x083494EC

const PreloadEntity gTwilightDesertObjectPreloads[13] = {
    {
     19,  3,
     512,    4,
     1,        1,
     0, },
    {
     61,  3,
     512,     13,
     1,      2,
     0, },
    {
     62,  3,
     541,  4,
     1,       2,
     0, },
    {
     63,  3,
     641,   5,
     1,    2,
     0, },
    {
     22, 1,
     632,5,
     1,  1,
     0, },
    {
     13,    1,
     717,  6,
     3,     3,
     0, },
    {
     42,  2,
     632, 5,
     3, 1,
     0, },
    {
     8,   2,
     717,     6,
     3,   3,
     0, },
    {
     110, 2,
     787,      7,
     3,       3,
     0, },
    {
     111,   2,
     987,    8,
     3,        3,
     0, },
    {
     42,  128,
     832,    8,
     3,      3,
     0, },
    {
     221,  127,
     512,  4,
     2,      3,
     0, },
    {
     255,  255,
     4095,   15,
     1,    3,
     1, },
};

// clang-format off
const SpawnPoint gTwilightDesertEntityCoord[59] = {
    [0] = { -0x80000000, -0x8000, 0 },
    [1] = { 0x0000002E, 0x0027, 15 },
    [2] = { 0x0000003B, 0x0023, 26 },
    [3] = { 0x0000003F, 0x0022, 10 },
    [4] = { 0x00000042, 0x0022, 10 },
    [5] = { 0x00000052, 0x0027, 15 },
    [6] = { 0x0000005F, 0x0025, 28 },
    [7] = { 0x00000060, 0x0026, 16 },
    [8] = { 0x00000074, 0x0025, 10 },
    [9] = { 0x00000078, 0x0024, 10 },
    [10] = { 0x0000007C, 0x0022, 10 },
    [11] = { 0x00000085, 0x0020, 26 },
    [12] = { 0x0000008B, 0x0022, 15 },
    [13] = { 0x0000008F, 0x001F, 11 },
    [14] = { 0x00000097, 0x0022, 11 },
    [15] = { 0x0000009C, 0x0022, 11 },
    [16] = { 0x000000AD, 0x0021, 15 },
    [17] = { 0x000000BE, 0x0022, 11 },
    [18] = { 0x000000C7, 0x0024, 26 },
    [19] = { 0x000000CC, 0x0024, 10 },
    [20] = { 0x000000CE, 0x0022, 11 },
    [21] = { 0x000000D8, 0x0024, 10 },
    [22] = { 0x000000E0, 0x001E, 29 },
    [23] = { 0x000000E5, 0x0022, 11 },
    [24] = { 0x000000FA, 0x001B, 11 },
    [25] = { 0x00000101, 0x001C, 11 },
    [26] = { 0x00000103, 0x0020, 25 },
    [27] = { 0x00000135, 0x0018, 17 },
    [28] = { 0x0000013B, 0x0021, 26 },
    [29] = { 0x0000013D, 0x0018, 17 },
    [30] = { 0x00000144, 0x0018, 17 },
    [31] = { 0x0000014D, 0x001F, 22 },
    [32] = { 0x0000014D, 0x0023, 19 },
    [33] = { 0x00000151, 0x001D, 17 },
    [34] = { 0x00000153, 0x0021, 18 },
    [35] = { 0x00000154, 0x001C, 2 },
    [36] = { 0x0000015B, 0x001D, 17 },
    [37] = { 0x0000015F, 0x0022, 28 },
    [38] = { 0x00000160, 0x001A, 21 },
    [39] = { 0x00000166, 0x001D, 17 },
    [40] = { 0x0000016B, 0x0021, 10 },
    [41] = { 0x0000016E, 0x0022, 10 },
    [42] = { 0x00000175, 0x001F, 20 },
    [43] = { 0x00000180, 0x0024, 10 },
    [44] = { 0x0000018B, 0x0018, 24 },
    [45] = { 0x0000018B, 0x001C, 18 },
    [46] = { 0x00000190, 0x001B, 23 },
    [47] = { 0x0000019F, 0x001F, 17 },
    [48] = { 0x000001A6, 0x001F, 17 },
    [49] = { 0x000001B0, 0x001D, 17 },
    [50] = { 0x000001C3, 0x0025, 10 },
    [51] = { 0x000001C5, 0x001F, 20 },
    [52] = { 0x000001DA, 0x001D, 17 },
    [53] = { 0x000001E5, 0x001D, 17 },
    [54] = { 0x000001ED, 0x001D, 17 },
    [55] = { 0x000001F0, 0x0025, 10 },
    [56] = { 0x000001F4, 0x0025, 10 },
    [57] = { 0x000001FF, 0x001F, 29 },
    [58] = { 0x7FFFFFFF, 0x7FFF, 0 },
};
// clang-format on
