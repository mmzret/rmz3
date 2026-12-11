#ifndef __INCLUDE_OAM_H__
#define __INCLUDE_OAM_H__

#include "gba/gba.h"

typedef struct OamManager {
  OamData buf[128];  // 0x0, OAM の写し, Oam_Flush が毎フレーム OAM に DMA で写す
  OamData* next;     // 0x400, buf の次に書く空きの枠, buf の直後にあるので &next が buf の終わりとして使われる
  u32 dispcnt;       // 0x404, Oam_Flush が REG_DISPCNT の DISPCNT_OBJ_ON を落としてから OR する値, Oam_Reset が DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON を入れる
} OamManager;
static_assert(sizeof(OamManager) == 1032);

extern OamManager gOamManager;  // 0x03002ED0

void Oam_Reset(void);
void Oam_Flush(void);

#endif  // __INCLUDE_OAM_H__
