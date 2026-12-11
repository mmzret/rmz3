
#include "global.h"
#include "link.h"
#include "sio/core.h"

u16 gLinkRecvCmds[MAX_LINK_PLAYERS][CMD_LENGTH] = {};  // 0x02000CD0 (LinkMain1 の第3引数であることから) pret/pokefirered の gRecvCmds に相当
u16 gLinkSendCmds[MAX_LINK_PLAYERS][CMD_LENGTH] = {};  // 0x02000D10
ALIGNED(16) SioState gSioState = {};                   // 0x02000D50
ALIGNED(16) SioRecvData gSioRecvData0 = {};            // 0x02000DB0
ALIGNED(16) SioRecvData gSioRecvData1 = {};            // 0x02000DC0
ALIGNED(16) u8 unused_02000dd0[224] = {};              // 0x02000DD0, 参照なし
u8 gSioRecvData1Large[256] = {};                       // 0x02000EB0
u8 gSioSendData[256] = {};                             // 0x02000FB0
u16 gLinkSendCmd[CMD_LENGTH] = {};                     // 0x020010B0, LinkMain1 の第2引数, pret/pokefirered の gSendCmd に相当
u16 gECardSendData[512] = {};                          // 0x020010C0

// SioLinkWork gSioLinkWork = {};                         // 0x020014C0
