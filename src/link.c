#include "link.h"

#include "global.h"
#include "sio/core.h"

static u16 gLinkSavedIme;
static u8 sNumVBlanksWithoutSerialIntr;
static bool8 sSendBufferEmpty;
static u8 sHandshakePlayerCount;
static u8 sChecksumAvailable;
static u16 sSendNonzeroCheck;
static u16 sRecvNonzeroCheck;

COMMON_DATA ALIGNED(16) u8 gLastSendQueueCount = 0;  // 0x020014F0
COMMON_DATA ALIGNED(4) u16 gLinkHandshake = 0;       // 0x020014F4
COMMON_DATA ALIGNED(4) u8 gLastRecvQueueCount = 0;
COMMON_DATA ALIGNED(4) u8 u8_ARRAY_020014fc[4] = {};
COMMON_DATA u8 u8_02001500 = 0;
COMMON_DATA ALIGNED(16) Link gLink = {};  // 0x02001510

#define MASTER_HANDSHAKE 0x8FFF

static void CheckMasterOrSlave(void);
static void InitTimer(void);
static void EnqueueSendCmd(u16*);
static void DequeueRecvCmds(u16 (*)[MAX_LINK_PLAYERS]);
static void StopTimer(void);
static void StartTransfer(void);

static void DoRecv(void);
static void DoSend(void);
static void SendRecvDone(void);
static bool8 DoHandshake(void);

#define SIO_MULTI_CNT ((struct SioMultiCnt*)REG_ADDR_SIOCNT)

void DisableSerial(void) {
  gLinkSavedIme = REG_IME;
  REG_IME = 0;
  REG_IE &= ~(INTR_FLAG_TIMER3 | INTR_FLAG_SERIAL);
  REG_IME = gLinkSavedIme;

  REG_SIOCNT = SIO_MULTI_MODE;
  REG_TM3CNT_H = 0;
  REG_IF = INTR_FLAG_TIMER3 | INTR_FLAG_SERIAL;
  CpuFill32(0, &gLink, sizeof(gLink));
  CpuFill16(0, u8_ARRAY_020014fc, 4);
  u8_ARRAY_020014fc[1] = 0;
}

static void EnableSerial(void) {
  gLinkSavedIme = REG_IME;
  REG_IME = 0;
  REG_IE &= ~(INTR_FLAG_TIMER3 | INTR_FLAG_SERIAL);
  REG_IME = gLinkSavedIme;

  REG_RCNT = 0;

  REG_SIOCNT = SIO_MULTI_MODE;
  REG_SIOCNT |= SIO_INTR_ENABLE | SIO_115200_BPS;

  gLinkSavedIme = REG_IME;
  REG_IME = 0;
  REG_IE |= INTR_FLAG_SERIAL;
  REG_IME = gLinkSavedIme;

  REG_SIOMLT_SEND = 0;
  REG_SIOMLT_RECV = 0;

  CpuFill32(0, &gLink, sizeof(gLink));
  CpuFill16(0, u8_ARRAY_020014fc, 4);

  sNumVBlanksWithoutSerialIntr = 0;
  sSendBufferEmpty = 0;
  sHandshakePlayerCount = 0;
  gLastSendQueueCount = 0;
  gLastRecvQueueCount = 0;
  sChecksumAvailable = FALSE;
  sSendNonzeroCheck = 0;
  sRecvNonzeroCheck = 0;
}

void ResetSerial(void) {
  EnableSerial();
  DisableSerial();
}

// リンクの状態を進めてコマンドを送受信し, 状態ビット (LINK_STAT_*) を返す
u32 LinkMain1(u8* shouldAdvanceLinkState, u16* sendCmd, u16 (*recvCmds)[MAX_LINK_PLAYERS]) {
  u32 retVal;

  switch (gLink.state) {
    case LINK_STATE_START0: {
      DisableSerial();
      gLink.state = LINK_STATE_START1;
      break;
    }
    case LINK_STATE_START1: {
      if (*shouldAdvanceLinkState == 1) {
        EnableSerial();
        gLink.state = LINK_STATE_HANDSHAKE;
      }
      break;
    }
    case LINK_STATE_HANDSHAKE: {
      switch (*shouldAdvanceLinkState) {
        default: {
          CheckMasterOrSlave();
          break;
        }
        case 1: {
          if (gLink.isMaster && gLink.playerCount > 1) {
            gLink.handshakeAsMaster = TRUE;
          }
          break;
        }
        case 2: {
          gLink.state = LINK_STATE_START0;
          REG_SIOMLT_SEND = 0;
          break;
        }
      }
      break;
    }
    case LINK_STATE_INIT_TIMER: {
      InitTimer();
      gLink.state = LINK_STATE_CONN_ESTABLISHED;
      FALLTHROUGH;
    }
    case LINK_STATE_CONN_ESTABLISHED: {
      EnqueueSendCmd(sendCmd);
      DequeueRecvCmds(recvCmds);
      break;
    }
  }

  *shouldAdvanceLinkState = 0;

  retVal = gLink.localId;
  retVal |= gLink.playerCount << LINK_STAT_PLAYER_COUNT_SHIFT;
  if (gLink.isMaster == LINK_MASTER) {
    retVal |= LINK_STAT_MASTER;
  }

  {
    u32 receivedNothing = gLink.receivedNothing << LINK_STAT_RECEIVED_NOTHING_SHIFT;
    u32 field11 = gLink.link_field_11 << LINK_STAT_FIELD_11_SHIFT;
    u32 hardwareError = gLink.hardwareError << LINK_STAT_HARDWARE_ERROR_SHIFT;
    u32 badChecksum = gLink.badChecksum << LINK_STAT_BAD_CHECKSUM_SHIFT;
    u32 queueFull = gLink.queueFull << LINK_STAT_QUEUE_FULL_SHIFT;
    u32 lag = gLink.lag << LINK_STAT_LAG_SHIFT;
    u32 val;

    if (gLink.state == LINK_STATE_CONN_ESTABLISHED) {
      val = LINK_STAT_CONN_ESTABLISHED;
      val |= receivedNothing;
      val |= retVal;
      val |= field11;
      val |= hardwareError;
      val |= badChecksum;
      val |= queueFull;
      val |= lag;
    } else {
      val = retVal;
      val |= receivedNothing;
      val |= field11;
      val |= hardwareError;
      val |= badChecksum;
      val |= queueFull;
      val |= lag;
    }
    retVal = val;
  }

  if (gLink.localId >= MAX_LINK_PLAYERS) {
    retVal |= LINK_STAT_INVALID_ID;
  }
  return retVal;
}

static void CheckMasterOrSlave(void) {
  u32 terminals;

  terminals = *(vu32*)REG_ADDR_SIOCNT & (SIO_MULTI_SD | SIO_MULTI_SI);
  if (terminals == SIO_MULTI_SD && gLink.localId == 0)
    gLink.isMaster = LINK_MASTER;
  else
    gLink.isMaster = LINK_SLAVE;
}

static void InitTimer(void) {
  if (gLink.isMaster) {
    REG_TM3CNT_L = 0xFF7C;
    REG_TM3CNT_H = TIMER_64CLK | TIMER_INTR_ENABLE;
    gLinkSavedIme = REG_IME;
    REG_IME = 0;
    REG_IE |= INTR_FLAG_TIMER3;
    REG_IME = gLinkSavedIme;
  }
}

static void EnqueueSendCmd(u16* sendCmd) {
  u8 i;
  u8 offset;

  gLinkSavedIme = REG_IME;
  REG_IME = 0;
  if (gLink.sendQueue.count < QUEUE_CAPACITY) {
    offset = gLink.sendQueue.pos + gLink.sendQueue.count;
    if (offset >= QUEUE_CAPACITY) offset -= QUEUE_CAPACITY;

    for (i = 0; i < CMD_LENGTH; i++) {
      sSendNonzeroCheck |= *sendCmd;
      gLink.sendQueue.data[i][offset] = *sendCmd;
      *sendCmd = 0;
      sendCmd++;
    }
  } else {
    gLink.queueFull |= QUEUE_FULL_SEND;
  }
  if (sSendNonzeroCheck) {
    gLink.sendQueue.count++;
    sSendNonzeroCheck = 0;
  }
  REG_IME = gLinkSavedIme;
  gLastSendQueueCount = gLink.sendQueue.count;
}

static void DequeueRecvCmds(u16 (*recvCmds)[MAX_LINK_PLAYERS]) {
  u8 i, j;

  gLinkSavedIme = REG_IME;
  REG_IME = 0;
  if (gLink.recvQueue.count == 0) {
    for (i = 0; i < CMD_LENGTH; i++) {
      for (j = 0; j < gLink.playerCount; j++) {
        recvCmds[i][j] = 0;
      }
    }
    gLink.receivedNothing = TRUE;
  } else {
    for (i = 0; i < CMD_LENGTH; i++) {
      for (j = 0; j < gLink.playerCount; j++) {
        recvCmds[i][j] = gLink.recvQueue.data[j][i][gLink.recvQueue.pos];
      }
    }
    gLink.recvQueue.count--;
    gLink.recvQueue.pos++;
    if (gLink.recvQueue.pos >= QUEUE_CAPACITY) {
      gLink.recvQueue.pos = 0;
    }
    gLink.receivedNothing = FALSE;
  }
  REG_IME = gLinkSavedIme;
}

void LinkVSync(void) {
  if (gLink.isMaster) {
    switch (gLink.state) {
      case LINK_STATE_CONN_ESTABLISHED: {
        if (gLink.serialIntrCounter < 9) {
          if (gLink.hardwareError == FALSE) {
            gLink.lag = LAG_MASTER;
            return;
          }
        } else {
          if (gLink.lag != LAG_NONE) {
            return;
          }
          gLink.serialIntrCounter = 0;
        }

        FALLTHROUGH;
      }

      case LINK_STATE_HANDSHAKE: {
        StartTransfer();
        if ((u8_02001500 == 2) && (++sNumVBlanksWithoutSerialIntr > 6)) {
          gLink.lag = LAG_SLAVE;
          gLink.localId = 0;
          gLink.playerCount = 0;
          gLink.link_field_11 = FALSE;
        }
        break;
      }
    }
    return;
  }

  if (gLink.state == LINK_STATE_CONN_ESTABLISHED || gLink.state == LINK_STATE_HANDSHAKE) {
    if (++sNumVBlanksWithoutSerialIntr > 6) {
      if (gLink.state == LINK_STATE_CONN_ESTABLISHED) {
        gLink.lag = LAG_SLAVE;
      }
      if (gLink.state == LINK_STATE_HANDSHAKE) {
        gLink.localId = 0;
        gLink.playerCount = 0;
        gLink.link_field_11 = FALSE;
      }
    }
  }
}

void Timer3Intr(void) {
  StopTimer();
  StartTransfer();
}

void SerialCB(void) {
  u8 i;
  struct SioMultiCnt cnt = *SIO_MULTI_CNT;
  gLink.localId = cnt.id;

  switch (gLink.state) {
    case LINK_STATE_CONN_ESTABLISHED: {
      if (cnt.error) {
        gLink.hardwareError = TRUE;
      }
      DoRecv();
      DoSend();
      SendRecvDone();
      break;
    }
    case LINK_STATE_HANDSHAKE: {
      if (DoHandshake()) {
        if (gLink.isMaster) {
          gLink.state = LINK_STATE_INIT_TIMER;
          gLink.serialIntrCounter = 8;
        } else {
          gLink.state = LINK_STATE_CONN_ESTABLISHED;
        }
        break;
      }
      for (i = 0; i < MAX_LINK_PLAYERS; i++) {
        gLink.playerStatus[i] = 0xFF;
      }
      break;
    }
  }
  gLink.serialIntrCounter++;
  sNumVBlanksWithoutSerialIntr = 0;
  if (gLink.serialIntrCounter == 8) {
    gLastRecvQueueCount = gLink.recvQueue.count;
  }
}

static void StartTransfer(void) { REG_SIOCNT |= SIO_START; }

// 受信したハンドシェイク値から接続中のプレイヤーを数え, 全員がそろって親機の合図が届いたら TRUE を返す
static bool8 DoHandshake(void) {
  u8 i;
  u8 playerCount = 0;
  u16 minRecv = 0xFFFF;

  if (u8_02001500 == 0 || u8_02001500 == 2) {
    if (gLink.handshakeAsMaster == TRUE) {
      REG_SIOMLT_SEND = MASTER_HANDSHAKE;
    } else {
      REG_SIOMLT_SEND = gLinkHandshake;
    }
    gLink.handshakeAsMaster = FALSE;
    for (i = 0; i < MAX_LINK_PLAYERS; i++) {
      gLink.playerStatus[i] |= 0xFF;
    }
    *(u64*)gLink.tempRecvBuffer = REG_SIOMLT_RECV;

    for (i = 0; i < MAX_LINK_PLAYERS; i++) {
      if ((gLinkHandshake & ~3) == (gLink.tempRecvBuffer[i] & ~3) || gLink.tempRecvBuffer[i] == MASTER_HANDSHAKE || gLink.tempRecvBuffer[i] == 0xFFC6) {
        if (gLink.tempRecvBuffer[i] == 0xFFC6) {
          gLink.playerStatus[i] = 2;
        } else {
          gLink.playerStatus[i] = 1;
        }
        playerCount++;
        if (minRecv > gLink.tempRecvBuffer[i] && gLink.tempRecvBuffer[i] != 0) {
          minRecv = gLink.tempRecvBuffer[i];
        }
      } else if (gLink.tempRecvBuffer[i] != 0xFFFF) {
        gLink.playerStatus[i] = 0xFF;
        playerCount = 0;
        break;
      } else if (i == gLink.localId) {
        playerCount = 0;
      }
    }

    gLink.playerCount = playerCount;
    if (gLink.playerCount > 1 && gLink.playerCount == sHandshakePlayerCount && gLink.tempRecvBuffer[0] == MASTER_HANDSHAKE) {
      return TRUE;
    }
    if (gLink.playerCount > 1) {
      gLink.link_field_11 = (minRecv & 3) + 1;
    } else {
      gLink.link_field_11 = 0;
    }
    sHandshakePlayerCount = gLink.playerCount;
  } else {
    if (gLink.handshakeAsMaster == TRUE) {
      REG_SIOMLT_SEND = MASTER_HANDSHAKE;
    } else {
      REG_SIOMLT_SEND = gLinkHandshake;
    }
    gLink.handshakeAsMaster = FALSE;
    *(u64*)gLink.tempRecvBuffer = REG_SIOMLT_RECV;
  }
  return FALSE;
}

static void DoRecv(void) {
  u16 recv[4];
  u8 i;
  u8 index;

  *(u64*)recv = REG_SIOMLT_RECV;

  for (i = 0; i < 4; i++) {
    Sio_08000eac(recv[i], i, gLink.recvCmdIndex);
  }

  if (gLink.sendCmdIndex == 0) {
    for (i = 0; i < gLink.playerCount; i++) {
      if (gLink.playerStatus[i] == 1) {
        if (gLink.checksum != recv[i] && sChecksumAvailable) gLink.badChecksum = TRUE;
      } else if (gLink.playerStatus[i] == 2) {
        if (recv[i] == 0xFFC6) gLink.unk_20[i] = 0;
      }
    }
    gLink.checksum = 0;
    sChecksumAvailable = TRUE;
  } else {
    index = gLink.recvQueue.pos + gLink.recvQueue.count;
    if (index >= QUEUE_CAPACITY) index -= QUEUE_CAPACITY;

    if (gLink.recvQueue.count < QUEUE_CAPACITY) {
      for (i = 0; i < gLink.playerCount; i++) {
        if (gLink.playerStatus[i] == 1) {
          gLink.checksum += recv[i];
          sRecvNonzeroCheck |= recv[i];
          gLink.recvQueue.data[i][gLink.recvCmdIndex][index] = recv[i];

        } else if (gLink.playerStatus[i] == 2) {
          if (gLink.sendCmdIndex == 4) {
            gLink.unk_18[i] = recv[i];

          } else if (gLink.sendCmdIndex == 3) {
            gLink.unk_20[i] += (1 + recv[i]);

          } else if (gLink.sendCmdIndex == 5) {
            gLink.unk_20[i] += recv[i];
          }
        }
      }
    } else {
      gLink.queueFull |= QUEUE_FULL_RECV;
    }
    gLink.recvCmdIndex++;
    if (gLink.recvCmdIndex == CMD_LENGTH && sRecvNonzeroCheck) {
      gLink.recvQueue.count++;
      sRecvNonzeroCheck = 0;
    }
  }
}

static void DoSend(void) {
  if (gLink.sendCmdIndex == CMD_LENGTH) {
    REG_SIOMLT_SEND = gLink.checksum;
    if (!sSendBufferEmpty) {
      gLink.sendQueue.count--;
      gLink.sendQueue.pos++;
      if (gLink.sendQueue.pos >= QUEUE_CAPACITY) {
        gLink.sendQueue.pos = 0;
      }
    } else {
      sSendBufferEmpty = FALSE;
    }
  } else {
    if (gLink.sendCmdIndex == 0 && gLink.sendQueue.count == 0) {
      sSendBufferEmpty = TRUE;
    }
    if (sSendBufferEmpty) {
      REG_SIOMLT_SEND = 0;
    } else {
      REG_SIOMLT_SEND = gLink.sendQueue.data[gLink.sendCmdIndex][gLink.sendQueue.pos];
    }
    gLink.sendCmdIndex++;
  }
}

static void StopTimer(void) {
  if (gLink.isMaster) {
    REG_TM3CNT_H &= ~TIMER_ENABLE;
    REG_TM3CNT_L = 0xFF7C;
  }
}

static void SendRecvDone(void) {
  if (gLink.recvCmdIndex == CMD_LENGTH) {
    gLink.sendCmdIndex = 0;
    gLink.recvCmdIndex = 0;
  } else if (gLink.isMaster) {
    REG_TM3CNT_H |= TIMER_ENABLE;
  }
}

void ResetSendBuffer(void) {
  u8 i, j;
  gLink.sendQueue.count = 0;
  gLink.sendQueue.pos = 0;
  for (i = 0; i < CMD_LENGTH; i++) {
    for (j = 0; j < QUEUE_CAPACITY; j++) {
      gLink.sendQueue.data[i][j] = LINKCMD_NONE;
    }
  }
}

void ResetRecvBuffer(void) {
  u8 i, j, k;
  gLink.recvQueue.count = 0;
  gLink.recvQueue.pos = 0;
  for (i = 0; i < MAX_LINK_PLAYERS; i++) {
    for (j = 0; j < CMD_LENGTH; j++) {
      for (k = 0; k < QUEUE_CAPACITY; k++) {
        gLink.recvQueue.data[i][j][k] = LINKCMD_NONE;
      }
    }
  }
}

u8 GetLinkState(void) { return gLink.state; }

// 0x08003084
static u8 unused_GetRecvCmdIndex(void) { return gLink.recvCmdIndex; }

// 0x08003090
static void unused_Set0x02001500(u8 val) { u8_02001500 = val; }

u8 SioLink_GetPlayerStatus(u8 idx) { return gLink.playerStatus[idx]; }

u8 GetLastSendQueueCount(void) { return gLastSendQueueCount; }
u8 GetLastRecvQueueCount(void) { return gLastRecvQueueCount; }

static bool8 unused_080030c8(void) {
  if ((gLastSendQueueCount < 6) && (gLastRecvQueueCount < 6)) {
    return FALSE;
  } else {
    return TRUE;
  }
}
