#ifndef __INCLUDE_GAME_PLAY_FIELD_H__
#define __INCLUDE_GAME_PLAY_FIELD_H__

#include "game.h"
#include "gba/gba.h"
#include "sram.h"
#include "types.h"

void CheckItemGain(GameState* p);
void DrawHUD(GameState* _);
void RunFieldEvent(GameState* p);

void FieldEvent_ManageSaveData(GameState* g);
void FieldEvent_CmdRoomTalk(GameState* g);
void FieldEvent_CerveauTalk(GameState* g);
void FieldEvent_080f1fe4(GameState* g);
void FieldEvent_MissionSelect(GameState* g);
void FieldEvent_Computer(GameState* p);
void FieldEvent_SunkenLibrarySearch(GameState* g);
void FieldEvent_080f2c24(GameState* g);
void FieldEvent_AfterMissileTalk(GameState* g);
void FieldEvent_080f2e44(GameState* g);
void FieldEvent_080f2f44(GameState* g);
void FieldEvent_080f3044(GameState* g);
void FieldEvent_Save_080f3128(GameState* g);

s16 handleWrapTwoChoice(GameState* g);
s16 handleWrapThreeChoice(GameState* g);
void PrintSaveDataRow(u8 idx, u8 rank, u32 playTime, u8 lap, u8 mode, u8 y8);

#endif  // __INCLUDE_GAME_PLAY_FIELD_H__
