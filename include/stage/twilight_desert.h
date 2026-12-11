#ifndef __INCLUDE_STAGE_TWILIGHT_DESERT_H__
#define __INCLUDE_STAGE_TWILIGHT_DESERT_H__

#include "gba/gba.h"
#include "types.h"

// 0x0202F228
typedef struct TwilightDesertState {
  u8 sandShape;        // 0x000, アヌビスが変える砂の地形, 0 で平ら
  bool8 sandShifting;  // 0x001, 砂の地形を変えている途中
  u8 sandLevel;        // 0x002, 今の砂の地形, Layer3Update が地形を変え終えると sandShape に合わせて 1, 2, 4 にし (3 は流砂へ変わる途中), Layer4Draw はこれで砂の BG の高さを決める
  u8 unk_003;
  u8 carrybeeCount;  // 0x004, 出ているキャリービーの数
  u8 unk_005;
  u8 unk_006[258];
} TwilightDesertState;
static_assert(sizeof(TwilightDesertState) == 264);

// --------------------------------------------

struct StageRun;

s16 TwilightDesert_MissionUpdate(struct StageRun* p);
s16 TwilightDesert_FreeUpdate(struct StageRun* p);
void TwilightDesert_ShiftSand(u8 val);
u16 TwilightDesert_IsSandShifting(void);

#endif  // __INCLUDE_STAGE_TWILIGHT_DESERT_H__
