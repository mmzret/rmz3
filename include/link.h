#ifndef __INCLUDE_LINK_H__
#define __INCLUDE_LINK_H__

#include "gba/gba.h"
#include "types.h"

#define LINKCMD_NONE 0xEFFF

#define LINK_SLAVE 0
#define LINK_MASTER 8

#define MAX_LINK_PLAYERS 4
#define CMD_LENGTH 8
#define QUEUE_CAPACITY 30

// LinkMain1 の戻り値 (リンクの状態ビット)
#define LINK_STAT_PLAYER_COUNT_SHIFT 2
#define LINK_STAT_MASTER (1 << 5)
#define LINK_STAT_CONN_ESTABLISHED (1 << 6)
#define LINK_STAT_RECEIVED_NOTHING_SHIFT 8
#define LINK_STAT_FIELD_11_SHIFT 9
#define LINK_STAT_HARDWARE_ERROR_SHIFT 16
#define LINK_STAT_BAD_CHECKSUM_SHIFT 17
#define LINK_STAT_QUEUE_FULL_SHIFT 18
#define LINK_STAT_LAG_SHIFT 20
#define LINK_STAT_INVALID_ID (1 << 22)

enum {
  LINK_STATE_START0,
  LINK_STATE_START1,
  LINK_STATE_HANDSHAKE,
  LINK_STATE_INIT_TIMER,
  LINK_STATE_CONN_ESTABLISHED,
};

enum {
  QUEUE_FULL_NONE,
  QUEUE_FULL_SEND,
  QUEUE_FULL_RECV,
};

enum {
  LAG_NONE,
  LAG_MASTER,
  LAG_SLAVE,
};

typedef struct SendQueue {
  u16 data[CMD_LENGTH][QUEUE_CAPACITY];  // 0x00
  u8 pos;                                // 0x1E0
  u8 count;                              // 0x1E1
} SendQueue;
static_assert(sizeof(SendQueue) == 484);

typedef struct RecvQueue {
  u16 data[MAX_LINK_PLAYERS][CMD_LENGTH][QUEUE_CAPACITY];  // 0x00
  u8 pos;                                                  // 0x780
  u8 count;                                                // 0x781
} RecvQueue;
static_assert(sizeof(RecvQueue) == 1924);

typedef struct Link {
  u8 isMaster;                        // 0x00, 0: slave, 8: master
  u8 state;                           // 0x01
  u8 localId;                         // 0x02, local multi-player ID
  u8 playerCount;                     // 0x03
  u16 tempRecvBuffer[4];              // 0x04
  bool8 receivedNothing;              // 0x0C
  u8 serialIntrCounter;               // 0x0D
  u16 padding_E;                      // 0x0E, 謎パディング (もしかしてこれ以降は構造体？)
  bool8 handshakeAsMaster;            // 0x10
  u8 link_field_11;                   // 0x11, pret/pokefirered の link_field_F に相当
  bool8 hardwareError;                // 0x12
  bool8 badChecksum;                  // 0x13
  u8 queueFull;                       // 0x14
  u8 lag;                             // 0x15
  u16 checksum;                       // 0x16
  u16 unk_18[MAX_LINK_PLAYERS];       // 0x18
  u16 unk_20[MAX_LINK_PLAYERS];       // 0x20
  u8 sendCmdIndex;                    // 0x28
  u8 recvCmdIndex;                    // 0x29
  u8 playerStatus[MAX_LINK_PLAYERS];  // 0x2A, ハンドシェイクで決まる各プレイヤーの状態, 0xFF: いない, 1: 通常の相手, 2: 0xFFC6 を返した相手
  SendQueue sendQueue;                // 0x30
  RecvQueue recvQueue;                // 0x214
} Link;
static_assert(sizeof(Link) == 2456);

void DisableSerial(void);

extern u8 gLastSendQueueCount;
extern u8 gLastRecvQueueCount;
extern u8 u8_ARRAY_020014fc[4];
extern u16 gLinkHandshake;
extern u8 u8_02001500;
extern Link gLink;

void LinkVSync(void);

#endif  // __INCLUDE_LINK_H__
