#ifndef __INCLUDE_SIO_MMBN4_H__
#define __INCLUDE_SIO_MMBN4_H__

// ゲーム内のコンピュータから使う, ロックマンエグゼ4 との通信機能 (src/sio/mmbn4.s)

#include "gba/gba.h"
#include "sio/core.h"
#include "types.h"

extern u32 gUnkMmbn4;

void Mmbn4_0800104c(void);
void Mmbn4_08001098(void);
u8 Mmbn4_08001134(void);
u8 Mmbn4_08001154(void);
u8 Mmbn4_080011bc(void);
u8 Mmbn4_08001210(void);
u8 Mmbn4_08001264(void);
u8 Mmbn4_08001298(void);

#endif  // __INCLUDE_SIO_MMBN4_H__
