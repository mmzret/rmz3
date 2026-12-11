#ifndef __INCLUDE_SIO_CORE_H__
#define __INCLUDE_SIO_CORE_H__

#include "gba/gba.h"
#include "types.h"

// 受信データ, 通信モードの設定 (sSioModeConfigs) で gSioState.unk_38 と unk_3c に入り, 受け取ったパケットがここに写される
typedef struct SioRecvData {
  u32 magic;       // 0x0
  u16 field1_0x4;  // 0x4
  u16 _;           // 0x6, padding
} SioRecvData;
static_assert(sizeof(SioRecvData) == 8);

extern SioRecvData gSioRecvData0;   // 0x02000DB0, gSioState.unk_38
extern SioRecvData gSioRecvData1;   // 0x02000DC0, 通信モード 1 以外の gSioState.unk_3c
extern u8 gSioRecvData1Large[256];  // 0x02000EB0, 通信モード 1 の gSioState.unk_3c
extern u8 gSioSendData[256];        // 0x02000FB0, 送信データ, gSioState.unk_34, パケットに 16 バイトずつ写して送る
extern u16 gECardSendData[512];     // 0x020010C0, カードe に送るデータ, ECard_BuildHandshakePacket が雛形を作り, 16 バイトずつ gSioSendData に写す

// エグゼ4 とカードe の通信が使う作業領域, どちらも通信の初期化で消す
typedef struct SioLinkWork {
  u8 unk_00[0x10];  // 0x00
  u16 unk_10;       // 0x10, ECard_VerifyCardData がカードから読んだ値を入れる, 失敗すると 0xFFFF
  u16 unk_12;       // 0x12, ECard_VerifyCardData がカードから読んだ値を入れる, 失敗すると 0xFFFF
  union {
    u32 all;
    struct {
      u16 lo;
      u16 hi;
    } half;
  } unk_14;      // 0x14, エグゼ4 から受け取る値, gSystemSaveData.mmbn4 に (lo | (hi << 9)) で詰めて保存する
  u8 unk_18[8];  // 0x18
} SioLinkWork;
static_assert(sizeof(SioLinkWork) == 32);

// asm と同じく固定アドレスで参照する (gSioLinkWork を直接使うとオフセットがシンボルに畳まれて目標の命令にならない)
extern u8 gSioLinkWork[];  // 0x020014C0
#define SIO_LINK_WORK ((SioLinkWork*)gSioLinkWork)

// SIO（シリアルI/O）制御構造体
typedef struct SioState {
  u8 unk_00;  // 0x00
  u8 unk_01;
  u8 unk_02;
  u8 unk_03;
  u8 unk_04;
  u8 unk_05;
  u8 shouldAdvanceLinkState;  // 0x06, (LinkMain1 の第1引数であることから) pret/pokefirered の gShouldAdvanceLinkState に相当
  u8 unk_07;
  u8 unk_08;
  u8 unk_09;
  u16 unk_0a;
  u16 unk_0c;
  u16 unk_0e;
  u16 unk_10[6];
  u32 unk_1c;
  u32 unk_20;
  u32 unk_24;
  u32 unk_28;
  u32 unk_2c;
  u32 unk_30;
  u32 unk_34;
  u32 unk_38;
  u32 unk_3c;
  u32 unk_40;
  u32 unk_44;
  u32 linkStatus;  // 0x48, LinkMain1 の戻り値, pret/pokefirered の gLinkStatus に相当
  u32 unk_4c;      // 0x4C
  u32 unk_50;      // 0x50
  u32 unk_54;      // 0x54
} SioState;
static_assert(sizeof(SioState) == 88);

extern SioState gSioState;  // 0x02000D50

u8 Sio_IsSessionIdle(void);

/**
 * @brief 通信セッションを終了状態にする
 * @note 0x0800100C
 * @note gSioState.unk_0e を 0 にし, unk_00 と unk_01 を 8, unk_0c を 0x10 にする (後半は Sio_ResetSession)
 */
void Sio_SendDisconnect(void);
/**
 * @brief gLinkSendCmds の 1 スロットに値を書き込む
 * @note 0x08000EAC
 * @note gLinkSendCmds を 1 行 4 つの u16 の 2 次元配列として, [recvCmdIndex][playerIdx] に書く, レジスタは r0..r7 をすべて保存する
 * @param recvCmd 書き込む値
 * @param playerIdx 列 (プレイヤー番号, 0..3)
 * @param recvCmdIndex 行
 */
void Sio_08000eac(u16 recvCmd, u32 playerIdx, u32 recvCmdIndex);

#endif  // __INCLUDE_SIO_CORE_H__
