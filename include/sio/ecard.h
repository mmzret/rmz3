#ifndef __INCLUDE_SIO_ECARD_H__
#define __INCLUDE_SIO_ECARD_H__

// タイトル画面から使う, カードe (改造カード) を読む機能 (src/sio/ecard.s)

#include "gba/gba.h"
#include "sio/core.h"
#include "types.h"

/**
 * @brief ハンドシェイク用に通信を初期化する
 * @note 0x0800133C
 * @note 32バイトの作業領域 (gSioLinkWork) と送受信バッファを消し, 送信パラメータを (0x425A334A "J3ZB", 0x2000, 0), 通信モード 1 で初期化する
 * @note 0x020010C0 に送信パケット (0x0061, 1, 2, .., 7) を作り, gLinkHandshake を 0xA380 にする
 */
void ECard_InitHandshake(void);

/**
 * @brief 通信を 1 回進めて, 送信が始まったかを返す
 * @note 0x080013A8
 * @note Sio_PollAndDispatch が 4 を返し, かつ Sio_IsSessionIdle が 0 以外なら, 通信を止めて初期化し直す
 * @retval 1 gSioState.unk_0e が 0 以外 (送信中)
 * @retval 0 それ以外, または初期化し直したとき
 */
u8 ECard_WaitForConnect(void);

/**
 * @brief 通信を 1 回進めて, 初期化し直したかを返す
 * @note 0x080013D0
 * @retval 1 Sio_PollAndDispatch が 4 を返し, かつ Sio_IsSessionIdle が 0 以外だったので, 通信を止めて初期化し直した
 * @retval 0 それ以外
 */
u8 ECard_HandshakePoll(void);

/**
 * @brief 通信を 1 回進めて, 初期化し直したかを返す
 * @note 0x080013F0
 * @retval 1 Sio_PollAndDispatch が 4 を返した, または Sio_IsSessionIdle が 0 だったので, 通信を止めて初期化し直した
 * @retval 0 それ以外
 */
u8 ECard_ConfirmReceipt(void);

/**
 * @brief 通信を 1 回進めて, セッションの状態を 3 通りで返す
 * @note 0x08001410
 * @retval 2 Sio_PollAndDispatch が 4 以外で, Sio_IsSessionIdle が 0 以外 (通信を続ける)
 * @retval 1 Sio_IsSessionIdle が 0 だった (通信を止める)
 * @retval 0 Sio_PollAndDispatch が 4 で, Sio_IsSessionIdle が 0 以外だった (通信を止める)
 */
u8 ECard_ReadCardType(void);

/**
 * @brief データ受信の段階に切り替える
 * @note 0x080014EC
 * @note 送信パラメータを (0x425A334A "J3ZB", 0x1010, 0) にし, gSioLinkWork の作業領域の [1] を 4 にする
 */
void ECard_BeginCardRead(void);

/**
 * @brief 受信バッファから 1 バイトの値を取り出す
 * @note 0x08001514
 * @note gSioLinkWork の作業領域の [0] が 0 なら gSioState+0x38, それ以外なら +0x3c のバッファを使い, 先頭の u16 をオフセットとして読んだ u16 の下位 8 ビットを返す
 * @return 取り出した値 (0..0xFF)
 */
u16 ECard_GetCardId(void);

/**
 * @brief データ受信用に通信を初期化する
 * @note 0x08001538
 * @note gSioLinkWork の作業領域 (0x20 バイト) と送受信バッファを消し, 通信モード 2 で初期化する
 * @note 0x02000FB0 に "JW4B" (0x4234574A) のヘッダを書き, gSioState.unk_0c を 0x3c にする
 */
void ECard_InitDataReceive(void);

/**
 * @brief 受信したデータを確かめて, 結果を gSioLinkWork の作業領域に保存する
 * @note 0x08001570
 * @retval 0 確かめられた, 2 つの値を作業領域の +0x10 と +0x12 に保存した
 * @retval 1 ECard_CheckAllPlayersConnected が 0 以外, または gLinkSendCmds に 0xA380 が残っている (まだ受信できていない)
 * @retval 2 Sio_08000ed4 が失敗を返した, 作業領域の +0x10 と +0x12 を 0xFFFF にした
 */
u8 ECard_VerifyCardData(void);

/**
 * @brief 通信を 1 回進めて, 相手のデータと接続数を確かめる
 * @note 0x080015E8
 * @note Sio_PollAndDispatch が 2 のとき, 受信データが "JW4B" のヘッダを持つかを確かめ, 4 人ぶんの SioLink_GetPlayerStatus を作業領域の +0x0C..+0x0F に保存する
 * @note 戻り値と同じ値で Z フラグも立てる (アセンブリから呼ぶ側はフラグで分岐する)
 * @retval 0 接続数が gSioState.linkStatus の人数と一致し, プレイヤー 1 か 2 の状態が 2 だった
 * @retval 1 Sio_PollAndDispatch が 4 を返した, または接続数が一致しない
 * @retval 2 それ以外 (受信データのヘッダが違う, プレイヤー 1 と 2 の状態がどちらも 2 でない, など)
 */
u8 ECard_CheckAllPlayersConnected(void);

/**
 * @brief 通信を止める
 * @note 0x08001778
 * @note DisableSerial を呼ぶだけ
 */
void ECard_AbortSession(void);

#endif  // __INCLUDE_SIO_ECARD_H__
