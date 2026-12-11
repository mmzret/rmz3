@ カードe (改造カード) の読み取り (0x0800133c..0x08001778)
@
@ タイトル画面 (intro) から呼ばれる
@ core.s の通信の基盤を使い, "J3ZB" (0x425A334A, このゲーム自身の BZ3J) でハンドシェイクしてから, カードのデータを gSioLinkWork の作業領域に受け取って確かめる
@ 末尾の ECard_0800165c..ECard_08001748 は "JW4B" (0x4234574A) のヘッダを書いたり確かめたりする下請けで, mmbn4.s からも呼ばれる
@
@ 手書きのアセンブリ, 戻り値を Z フラグで返す関数があるので C では書けない

	.include "asm/macros.inc"

	.syntax unified

	.text

@ ハンドシェイク初期化
@ バッファクリア→ FUN_08000798（SIOコントローラ初期化）→ Sio_SetTransmitParams（送信パラメータ設定）→ Sio_08000738（SIOレジスタ設定、0x800=通信速度？）→ FUN_08001384（受信割り込み設定）の順で初期化します。
	thumb_func_start ECard_InitHandshake
ECard_InitHandshake: @ 0x0800133C
	push {lr}
	ldr r0, _08001378 @ =gSioLinkWork
	movs r1, #0x20
	bl Sio_ClearMemory16
	bl Sio_ClearAllBuffers
	ldr r0, _08001370 @ =0x425A334A
	ldr r1, _08001374 @ =0x00002000
	movs r2, #0
	bl Sio_SetTransmitParams
	movs r0, #0x80
	lsls r0, r0, #4
	movs r1, #1
	movs r2, #2
	movs r3, #1
	bl Sio_08000738
	bl ECard_BuildHandshakePacket
	ldr r0, _0800137C @ =gLinkHandshake
	ldr r1, _08001380 @ =0x0000A380
	strh r1, [r0]
	pop {pc}
	.align 2, 0
_08001370: .4byte 0x425A334A
_08001374: .4byte 0x00002000
_08001378: .4byte gSioLinkWork
_0800137C: .4byte gLinkHandshake
_08001380: .4byte 0x0000A380

@ ハンドシェイク送信バッファの初期化
@ 送信バッファ先頭に 0x0061（= eカードリーダーへのハンドシェイク開始コマンド）を書き込み、以降のスロットに 1〜7 のシーケンス番号を順番に書き込みます。ハンドシェイクパケットの雛形を構築する処理です。
	thumb_func_start ECard_BuildHandshakePacket
ECard_BuildHandshakePacket: @ 0x08001384
	push {r4, r6, r7, lr}
	ldr r4, _080013A4 @ =gECardSendData
	movs r7, #0
	movs r1, #0
	movs r3, #0
	movs r0, #0x61
	strh r0, [r4, r1]
	movs r6, #0
_08001394:
	adds r1, #2
	adds r6, #2
	adds r3, #1
	strh r3, [r4, r1]
	cmp r6, #0xe
	blt _08001394
	pop {r4, r6, r7, pc}
	.align 2, 0
_080013A4: .4byte gECardSendData

@ 接続確立を待つポーリング処理、成功/失敗を返す
	thumb_func_start ECard_WaitForConnect
ECard_WaitForConnect: @ 0x080013A8
	push {r6, r7, lr}
	bl ECard_CheckModeAndCachePlayerId
	bne _080013C0
	bl Sio_IsSessionIdle
	beq _080013C0
	bl DisableSerial
	bl ECard_ResetAndReinit
	b _080013CA
_080013C0:
	bl ECard_GetTransmitFlags
	beq _080013CA
	movs r0, #1
	b _080013CC
_080013CA:
	movs r0, #0
_080013CC:
	pop {r6, r7, pc}
	.align 2, 0

@ ハンドシェイクの完了をポーリング、完了で1を返す
	thumb_func_start ECard_HandshakePoll
ECard_HandshakePoll: @ 0x080013D0
	push {r6, r7, lr}
	movs r6, #0
	bl ECard_CheckModeAndCachePlayerId
	bne _080013EA
	bl Sio_IsSessionIdle
	beq _080013EA
	bl DisableSerial
	bl ECard_ResetAndReinit
	movs r6, #1
_080013EA:
	adds r0, r6, #0
	pop {r6, r7, pc}
	.align 2, 0

@ データ受信の最終確認、完了で1を返す
	thumb_func_start ECard_ConfirmReceipt
ECard_ConfirmReceipt: @ 0x080013F0
	push {r6, r7, lr}
	bl ECard_CheckModeAndCachePlayerId
	beq _08001402
	bl Sio_IsSessionIdle
	beq _08001402
	movs r0, #0
	b _0800140C
_08001402:
	bl DisableSerial
	bl ECard_ResetAndReinit
	movs r0, #1
_0800140C:
	pop {r6, r7, pc}
	.align 2, 0

	thumb_func_start ECard_ReadCardType
ECard_ReadCardType: @ 0x08001410
	push {r6, r7, lr}
	bl ECard_CheckModeAndCachePlayerId
	bne _08001426
	bl Sio_IsSessionIdle
	beq _0800142C
	bl DisableSerial
	movs r0, #0
	b _08001436
_08001426:
	bl Sio_IsSessionIdle
	bne _08001434
_0800142C:
	bl DisableSerial
	movs r0, #1
	b _08001436
_08001434:
	movs r0, #2
_08001436:
	pop {r6, r7, pc}

@ SIOモード確認と自プレイヤーID記録
@ Sio_PollAndDispatch でSIOの現在モードを取得し、モード4なら即リターン、モード2（リンクケーブル通信中）なら Sio_GetLocalPlayerId を呼んでIDを記録します。
	thumb_func_start ECard_CheckModeAndCachePlayerId
ECard_CheckModeAndCachePlayerId: @ 0x08001438
	push {r5, r7, lr}
	ldr r5, _08001468 @ =gSioLinkWork
	movs r7, #1
	bl Sio_PollAndDispatch
	push {r0}
	movs r1, #0
	movs r2, #6
	movs r3, #2
	pop {r0}
	cmp r0, #4
	bne _08001454
	movs r7, #0
	b _08001462
_08001454:
	cmp r0, #2
	bne _08001462
	bl Sio_GetLocalPlayerId
	strb r0, [r5]
	bl ECard_CopyReceivedChunk
_08001462:
	adds r0, r7, #0
	tst r0, r0
	pop {r5, r7, pc}
	.align 2, 0
_08001468: .4byte gSioLinkWork

@ SIOリセット後の再初期化
@ FUN_08000798（バッファクリア）→ ResetSerial（SIOハードウェアリセット）→ Sio_SetTransmitParams（送信パラメータ再設定）→ Sio_08000738（SIOレジスタ再設定）の順で通信系を完全リセットします。エラー検出後の復帰処理として各所から呼ばれています。
	thumb_func_start ECard_ResetAndReinit
ECard_ResetAndReinit: @ 0x0800146C
	push {lr}
	bl Sio_ClearAllBuffers
	bl ResetSerial
	ldr r0, _08001490 @ =0x425A334A
	ldr r1, _08001494 @ =0x00002000
	movs r2, #0
	bl Sio_SetTransmitParams
	movs r0, #0x80
	lsls r0, r0, #4
	movs r1, #1
	movs r2, #2
	movs r3, #1
	bl Sio_08000738
	pop {pc}
	.align 2, 0
_08001490: .4byte 0x425A334A
_08001494: .4byte 0x00002000

@ SIO送信フラグの読み取り
@ bool8: CPSR.Z
@ 0x08001498
	thumb_func_start ECard_GetTransmitFlags
ECard_GetTransmitFlags:
	push {lr}
	ldr r1, _080014A4 @ =gSioState
	ldrh r0, [r1, #0xe]
	tst r0, r0
	pop {pc}
	.align 2, 0
_080014A4: .4byte gSioState

@ 受信バッファへの逐次コピー
@ 0x080014A8
	thumb_func_start ECard_CopyReceivedChunk
ECard_CopyReceivedChunk:
	push {r4, r5, r6, r7, lr}
	ldr r6, _080014E8 @ =gSioState
	ldrb r0, [r6, #1]
	cmp r0, #4
	bne _080014DE
	ldr r1, [r6, #0x2c]
	ldr r0, [r6, #0x20]
	cmp r1, r0
	blt _080014C2
	adds r0, r6, #0
	bl Sio_ResetSession
	b _080014DE
_080014C2:
	ldr r1, [r6, #0x30]
	movs r2, #0
	ldr r7, _080014E0 @ =gSioSendData
	ldr r5, _080014E4 @ =gECardSendData
_080014CA:
	ldrh r0, [r5, r1]
	strh r0, [r7, r2]
	adds r1, #2
	adds r2, #2
	cmp r2, #0x10
	blt _080014CA
	movs r0, #0xe
	ldr r1, [r6, #0x2c]
	adds r1, r1, r0
	str r1, [r6, #0x2c]
_080014DE:
	pop {r4, r5, r6, r7, pc}
	.align 2, 0
_080014E0: .4byte gSioSendData
_080014E4: .4byte gECardSendData
_080014E8: .4byte gSioState

@ カード読み取りシーケンスの第2段階を開始する
@ 0x080014EC
	thumb_func_start ECard_BeginCardRead
ECard_BeginCardRead:
	push {lr}
	ldr r0, _08001504 @ =0x425A334A
	ldr r1, _08001508 @ =0x08001510
	ldrh r1, [r1]
	movs r2, #0
	bl Sio_SetTransmitParams
	ldr r0, _0800150C @ =gSioLinkWork
	movs r1, #4
	strb r1, [r0, #1]
	pop {pc}
	.align 2, 0
_08001504: .4byte 0x425A334A
_08001508: .4byte _08001510
_0800150C: .4byte gSioLinkWork
_08001510:
	.byte 0x10, 0x10, 0x00, 0x00

@ 受信バッファからカードIDコードを取り出して返す
@ 0x08001514
	thumb_func_start ECard_GetCardId
ECard_GetCardId:
	push {r4, r6, lr}
	ldr r4, _08001530 @ =gSioLinkWork
	movs r1, #0x38
	ldrb r0, [r4]
	tst r0, r0
	beq _08001522
	movs r1, #0x3c
_08001522:
	ldr r6, _08001534 @ =gSioState
	ldr r2, [r6, r1]
	ldrh r0, [r2]
	ldrh r0, [r2, r0]
	movs r1, #0xff
	ands r0, r1
	pop {r4, r6, pc}
	.align 2, 0
_08001530: .4byte gSioLinkWork
_08001534: .4byte gSioState

@ カードデータ本体の受信セッションを開始する
@ 0x08001538
	thumb_func_start ECard_InitDataReceive
ECard_InitDataReceive:
	push {lr}
	ldr r0, _0800156C @ =gSioLinkWork
	movs r1, #0x20
	bl Sio_ClearMemory16
	bl Sio_ClearAllBuffers
	movs r0, #0x10
	movs r1, #2
	movs r2, #4
	movs r3, #0
	bl Sio_08000738
	movs r0, #0
	movs r1, #0
	ldr r2, _08001564 @ =0x00004000
	bl ECard_0800165c
	ldr r0, _08001568 @ =gSioState
	movs r1, #0x3c
	strh r1, [r0, #0xc]
	pop {pc}
	.align 2, 0
_08001564: .4byte 0x00004000
_08001568: .4byte gSioState
_0800156C: .4byte gSioLinkWork

@ 受信データのチェックサム照合・保存データとの整合性検証
@ 0x08001570
	thumb_func_start ECard_VerifyCardData
ECard_VerifyCardData:
	push {r5, r6, r7, lr}
	movs r6, #2
	bl ECard_CheckAllPlayersConnected
	bne _0800159C
	bl ECard_LoadSendCmds
	beq _0800159C
	bl ECard_ValidateAndStoreCardId
	bne _080015A0
	ldr r5, _080015A4 @ =gSioLinkWork
	ldrh r0, [r5, #0x10]
	movs r1, #0
	movs r2, #0xa
	movs r3, #4
	ldrh r0, [r5, #0x12]
	movs r1, #0
	movs r2, #0xb
	movs r3, #4
	movs r6, #0
	b _080015A0
_0800159C:
	movs r6, #1
	mov r8, r8
_080015A0:
	adds r0, r6, #0
	pop {r5, r6, r7, pc}
	.align 2, 0
_080015A4: .4byte gSioLinkWork

@ 送信コマンドバッファの読み出し
@ 0x080015a8
	thumb_func_start ECard_LoadSendCmds
ECard_LoadSendCmds:
	push {r4, lr}
	bl Sio_ReadSendCmdSlots
	ldr r4, _080015C0 @ =0x0000A380
	cmp r0, r4
	beq _080015BE
	cmp r1, r4
	beq _080015BE
	cmp r2, r4
	beq _080015BE
	cmp r3, r4
_080015BE:
	pop {r4, pc}
	.align 2, 0
_080015C0: .4byte 0x0000A380

@ bool8: CPSR.Z
	thumb_func_start ECard_ValidateAndStoreCardId
ECard_ValidateAndStoreCardId:
	push {r5, lr}
	ldr r5, _080015E4 @ =gSioLinkWork
	movs r0, #4
	bl Sio_08000ed4
	tst r1, r1
	bne _080015D8
	strh r2, [r5, #0x10]
	strh r0, [r5, #0x12]
	pop {r5, pc}
_080015D8:
	movs r0, #0
	mvns r0, r0
	strh r0, [r5, #0x12]
	strh r0, [r5, #0x10]
	pop {r5, pc}
	.align 2, 0
_080015E4: .4byte gSioLinkWork

@ 接続プレイヤー状態の集計
@ 4プレイヤー分の SioLink_GetPlayerStatus を呼び出してステータスを配列に記録し、SIO制御ブロック（gSioState+0x48）から期待接続数を取得して一致するか確認します。「eカードリーダー側（プレイヤー1/2）が接続済みか」を判定しているのがポイントです。
@ 0x080015e8
	thumb_func_start ECard_CheckAllPlayersConnected
ECard_CheckAllPlayersConnected:
	push {r4, r5, r6, r7, lr}
	movs r6, #2
	bl Sio_PollAndDispatch
	cmp r0, #2
	beq _080015FA
	cmp r0, #4
	beq _0800164A
	b _0800164C
_080015FA:
	movs r0, #0
	bl ECard_08001690
	cmp r0, #0xff
	beq _0800164C
	ldr r4, _08001654 @ =gSioLinkWork
	movs r3, #0xc
	movs r7, #0
	movs r5, #0
_0800160C:
	adds r0, r7, #0
	bl SioLink_GetPlayerStatus
	strb r0, [r4, r3]
	cmp r0, #2
	bne _08001626
	cmp r7, #1
	beq _08001620
	cmp r7, #2
	bne _08001634
_08001620:
	adds r5, #1
	movs r6, #0
	b _08001634
_08001626:
	cmp r0, #1
	bne _08001634
	cmp r7, #0
	beq _08001632
	cmp r7, #3
	bne _08001634
_08001632:
	adds r5, #1
_08001634:
	adds r3, #1
	adds r7, #1
	cmp r7, #4
	blt _0800160C
	ldr r1, _08001658 @ =gSioState
	ldr r0, [r1, #0x48]
	movs r1, #0x1c
	ands r0, r1
	lsrs r0, r0, #2
	cmp r5, r0
	beq _0800164C
_0800164A:
	movs r6, #1
_0800164C:
	adds r0, r6, #0
	tst r6, r6
	pop {r4, r5, r6, r7, pc}
	.align 2, 0
_08001654: .4byte gSioLinkWork
_08001658: .4byte gSioState

	thumb_func_start ECard_0800165c
ECard_0800165c:
	push {r4, lr}
	ldr r4, _08001688 @ =gSioSendData
	strh r0, [r4, #8]
	strh r1, [r4, #6]
	strh r2, [r4, #4]
	ldr r0, _0800168C @ =0x4234574A
	str r0, [r4]
	movs r0, #0x3c
	strh r0, [r4, #0xa]
	pop {r4, pc}

	thumb_func_start ECard_08001670
ECard_08001670:
	push {r4, lr}
	bl ECard_0800165c
	ldr r4, _08001688 @ =gSioSendData
	bl GetLastSendQueueCount
	strh r0, [r4, #0xc]
	bl GetLastRecvQueueCount
	strh r0, [r4, #0xe]
	pop {r4, pc}
	.align 2, 0
_08001688: .4byte gSioSendData
_0800168C: .4byte 0x4234574A

	thumb_func_start ECard_08001690
ECard_08001690:
	push {r4, r6, r7, lr}
	lsls r0, r0, #2
	adds r7, r0, #0
	bl Sio_GetLocalPlayerId
	beq _0800169E
	movs r0, #1
_0800169E:
	ldr r4, _08001728 @ =gSioLinkWork
	strb r0, [r4]
	ldr r1, _0800172C @ =0x08001730
	ldr r6, [r1, #4]
	tst r0, r0
	beq _080016AC
	ldr r6, [r1]
_080016AC:
	ldr r0, [r6]
	ldr r1, _08001738 @ =0x4234574A
	cmp r0, r1
	bne _080016C2
	ldrh r0, [r6, #4]
	ldr r1, _0800173C @ =0x08001740
	ldr r1, [r1, r7]
	cmp r0, r1
	bne _080016C2
	adds r0, r6, #0
	b _080016C4
_080016C2:
	movs r0, #0xff
_080016C4:
	pop {r4, r6, r7, pc}
	.align 2, 0

	thumb_func_start ECard_080016c8
ECard_080016c8:
	push {r4, r5, r6, r7, lr}
	lsls r0, r0, #2
	adds r7, r0, #0
	bl Sio_GetLocalPlayerId
	beq _080016D6
	movs r0, #1
_080016D6:
	ldr r4, _08001728 @ =gSioLinkWork
	strb r0, [r4]
	movs r5, #0
_080016DC:
	ldr r1, _0800172C @ =0x08001730
	ldr r6, [r1, #4]
	tst r5, r5
	bne _080016E6
	ldr r6, [r1]
_080016E6:
	ldr r0, [r6]
	ldr r1, _08001738 @ =0x4234574A
	cmp r0, r1
	bne _080016FC
	ldrh r0, [r6, #4]
	ldr r1, _0800173C @ =0x08001740
	ldr r1, [r1, r7]
	cmp r0, r1
	bne _080016FC
	bl ECard_08001748
_080016FC:
	adds r5, #1
	cmp r5, #2
	blt _080016DC
	ldr r1, _0800172C @ =0x08001730
	ldr r6, [r1, #4]
	ldrb r5, [r4]
	tst r5, r5
	beq _0800170E
	ldr r6, [r1]
_0800170E:
	ldr r0, [r6]
	ldr r1, _08001738 @ =0x4234574A
	cmp r0, r1
	bne _08001724
	ldrh r0, [r6, #4]
	ldr r1, _0800173C @ =0x08001740
	ldr r1, [r1, r7]
	cmp r0, r1
	bne _08001724
	adds r0, r6, #0
	b _08001726
_08001724:
	movs r0, #0xff
_08001726:
	pop {r4, r5, r6, r7, pc}
	.align 2, 0
_08001728: .4byte gSioLinkWork
_0800172C: .4byte _08001730
_08001730: .4byte gSioRecvData0, gSioRecvData1
_08001738: .4byte 0x4234574A
_0800173C: .4byte _08001740
_08001740:
	.byte 0x00, 0x40, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00

	thumb_func_start ECard_08001748
ECard_08001748:
	push {r4, lr}
	ldrb r1, [r6, #0xc]
	cmp r1, #5
	bgt _08001756
	ldrb r1, [r6, #0xe]
	cmp r1, #5
	ble _08001770
_08001756:
	ldr r4, _08001774 @ =gSioState
	adds r0, r1, #0
	cmp r1, r2
	bge _08001760
	adds r0, r2, #0
_08001760:
	adds r0, #8
	ldr r1, [r4, #0x54]
	cmp r0, r1
	bge _0800176A
	adds r0, r1, #0
_0800176A:
	str r0, [r4, #0x54]
	movs r0, #0xc
	strb r0, [r4]
_08001770:
	pop {r4, pc}
	.align 2, 0
_08001774: .4byte gSioState

	thumb_func_start ECard_AbortSession
ECard_AbortSession:
	push {lr}
	bl DisableSerial
	pop {pc}

	.align 2, 0
