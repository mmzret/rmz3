@ 通信の基盤 (0x080006c8..0x08001024)
@
@ link.c の LinkMain1 / GetLinkState の上で, gSioState を使って通信セッションを管理する
@ - 初期化 (sSioModeConfigs から通信モードごとのバッファを選ぶ), 送受信バッファの消去
@ - 状態ごとのジャンプテーブルで通信を進める (Sio_PollAndDispatch)
@ - パケットの受信と検証, gLinkSendCmds への送信コマンドの読み書き, セッションの終了
@ mmbn4.s, ecard.s と C (intro.c, link.c) から呼ばれる, こちらからそれらは呼ばない
@
@ 手書きのアセンブリ, 関数の間で r4..r7 を使って値を受け渡したり, 戻り値を Z フラグで返したりするので C では書けない

	.include "asm/macros.inc"

	.syntax unified

	.section .rodata
	.align 2, 0

@ 通信モードごとの設定 (Sio_08000738 が r1 で選んで gSioState+0x34, +0x38, +0x3c と gSioState.unk_00, unk_01 に写す)
@ { バッファ 0, バッファ 1, バッファ 2, u8 初期値, パディング 3 バイト }
sSioModeConfigs: @ 0x080006c8
	.4byte gSioSendData, gSioRecvData0, gSioRecvData1
	.byte 4, 0, 0, 0
	.4byte gSioSendData, gSioRecvData0, gSioRecvData1Large
	.byte 0, 0, 0, 0
	.4byte gSioSendData, gSioRecvData0, gSioRecvData1
	.byte 4, 0, 0, 0
	.4byte gSioSendData, gSioRecvData0, gSioRecvData1
	.byte 0, 0, 0, 0
	.4byte gSioSendData, gSioRecvData0, gSioRecvData1
	.byte 4, 0, 0, 0

	.text

	thumb_func_start Sio_ClearMemory16
Sio_ClearMemory16:
	push {r0, r1, r2, r3, lr}
	ldr r2, _08000734 @ =0x01000000
	lsrs r1, r1, #1
	orrs r2, r1
	adds r1, r0, #0
	sub sp, #4
	movs r0, #0
	str r0, [sp]
	mov r0, sp
	bl CpuSet
	add sp, #4
	pop {r0, r1, r2, r3, pc}
	.align 2, 0
_08000734: .4byte 0x01000000

@ gSioState に対して送受信バッファサイズ・通信速度・コールバックテーブルポインタなどをまとめてセットし、受信カードIDスロットを 0xFFFF でクリアするSIOコアの初期化関数です。
	thumb_func_start Sio_08000738
Sio_08000738:
	push {r4, r5, r6, r7, lr}
	ldr r7, _08000794 @ =gSioState
	str r0, [r7, #0x20]
	str r0, [r7, #0x24]
	strb r2, [r7, #3]
	strb r3, [r7, #2]
	ldr r0, _08000770 @ =sSioModeConfigs
	lsls r1, r1, #4
	adds r0, r0, r1
	ldr r1, [r0]
	str r1, [r7, #0x34]
	ldr r1, [r0, #4]
	str r1, [r7, #0x38]
	ldr r1, [r0, #8]
	str r1, [r7, #0x3c]
	ldrb r1, [r0, #0xc]
	strb r1, [r7]
	strb r1, [r7, #1]
	movs r1, #0
	strb r1, [r7, #5]
	strb r1, [r7, #8]
	strh r1, [r7, #0x18]
	mvns r1, r1
	strh r1, [r7, #0x10]
	strh r1, [r7, #0x12]
	strh r1, [r7, #0x14]
	strh r1, [r7, #0x16]
	pop {r4, r5, r6, r7, pc}
	.align 2, 0
_08000770: .4byte sSioModeConfigs

@ gSioState の +0x1c（送信バッファアドレス）、+0x0a（送信長）、+0x0e（フラグ）を設定するだけのセッター。
	thumb_func_start Sio_SetTransmitParams
Sio_SetTransmitParams:
	push {r7, lr}
	ldr r7, _08000780 @ =gSioState
	str r0, [r7, #0x1c]
	strh r1, [r7, #0xa]
	strh r2, [r7, #0xe]
	pop {r7, pc}
	.align 2, 0
_08000780: .4byte gSioState

@ 自分のプレイヤー番号（0〜3）を返すだけのゲッター
@ 0x08000784
	thumb_func_start Sio_GetLocalPlayerId
Sio_GetLocalPlayerId:
	push {r7, lr}
	ldr r7, _08000794 @ =gSioState
	ldr r0, [r7, #0x48]
	movs r1, #3
	ands r0, r1
	movs r0, r0
	tst r0, r0
	pop {r7, pc}
	.align 2, 0
_08000794: .4byte gSioState

	

@ gSioState（0x58バイト）・DAT_08000880（0x10バイト）・gLinkRecvCmds（0x40バイト）の3領域を ClearMemory16 でゼロクリアします。通信セッション初期化の最初のステップとして毎回呼ばれます。
	thumb_func_start Sio_ClearAllBuffers
Sio_ClearAllBuffers: @ 0x08000798
	push {lr}
	ldr r0, _0800087C @ =gSioState
	movs r1, #0x58
	bl Sio_ClearMemory16
	ldr r0, _08000880 @ =gLinkSendCmd
	movs r1, #0x10
	bl Sio_ClearMemory16
	ldr r0, _08000884 @ =gLinkRecvCmds
	movs r1, #0x40
	bl Sio_ClearMemory16
	pop {pc}

@ SIOメインループ処理（ポーリング）
@ LinkMain1（GBAリンクライブラリのコア関数）を呼んでSIOステータスを取得し、GetLinkState でリンク状態を確認してコマンドキューを処理します。戻り値は現在のSIOモードコード（2=通信中、4=完了、など）
	thumb_func_start Sio_PollAndDispatch
Sio_PollAndDispatch: @ 0x080007B4
	push {r4, r5, r6, r7, lr}
	movs r6, #0
	ldr r7, _0800087C @ =gSioState
	adds r0, r7, #6
	ldr r1, _08000880 @ =gLinkSendCmd
	ldr r2, _08000884 @ =gLinkRecvCmds
	bl LinkMain1
	str r0, [r7, #0x48]
	sub sp, #0x10
	str r0, [sp]
	bl GetLinkState
	cmp r0, #1
	bne _080007D8
	movs r1, #1
	strb r1, [r7, #6]
	b _080007F0
_080007D8:
	cmp r0, #2
	bne _080007F0
	ldrb r2, [r7, #7]
	cmp r2, #2
	bne _080007E8
	movs r0, #0xff
	strb r0, [r7, #7]
	b _080007F0
_080007E8:
	strb r0, [r7, #7]
	movs r1, #1
	strb r1, [r7, #6]
	b _080007F0
_080007F0:
	ldr r0, [sp]
	movs r1, #3
	ands r0, r1
	movs r0, r0
	str r0, [sp, #4]
	ldr r0, [sp]
	movs r1, #0x1c
	ands r0, r1
	lsrs r0, r0, #2
	str r0, [sp, #8]
	strb r0, [r7, #4]
	ldr r0, [sp]
	movs r1, #0x20
	ands r0, r1
	beq _08000858
	ldr r0, [sp, #8]
	cmp r0, #2
	blt _0800081C
	ldr r0, [sp]
	movs r1, #0x40
	ands r0, r1
	bne _0800082A
_0800081C:
	ldr r0, [sp]
	movs r1, #0x20
	lsls r1, r1, #0x10
	ands r0, r1
	beq _08000860
	movs r6, #4
	b _08000866
_0800082A:
	ldr r0, [sp]
	ldr r1, [sp, #4]
	ldr r2, [sp, #8]
	bl Sio_08000888
	adds r6, r0, #0
	cmp r6, #2
	bne _08000866
	ldr r7, [sp, #8]
	bl Sio_CallJt_0800980
	tst r0, r0
	beq _08000866
	cmp r0, #2
	bne _0800084C
	movs r6, #0x10
	b _08000866
_0800084C:
	cmp r0, #0x20
	bne _08000854
	movs r6, #4
	b _08000866
_08000854:
	movs r6, #8
	b _08000866
_08000858:
	ldr r0, [sp]
	movs r1, #0x40
	ands r0, r1
	bne _0800082A
_08000860:
	movs r0, #3
	bl Sio_08000f64
_08000866:
	add sp, #0x10
	cmp r6, #4
	bne _08000876
	ldr r0, _0800087C @ =gSioState
	ldrb r1, [r0, #5]
	tst r1, r1
	beq _08000876
	movs r6, #4
_08000876:
	adds r0, r6, #0
	pop {r4, r5, r6, r7, pc}
	.align 2, 0
_0800087C: .4byte gSioState
_08000880: .4byte gLinkSendCmd
_08000884: .4byte gLinkRecvCmds

	thumb_func_start Sio_08000888
Sio_08000888: @ 0x08000888
	push {r4, r5, r6, r7, lr}
	bl Sio_CallJt_080008f0
	bl Sio_08000e28
	movs r1, #0x7f
	ands r1, r0
	bne _080008A8
	movs r1, #0x80
	ands r1, r0
	beq _080008B2
	movs r6, #8
	movs r0, #0
	bl Sio_08000f64
	b _080008C8
_080008A8:
	movs r6, #4
	movs r0, #1
	bl Sio_08000f64
	b _080008C8
_080008B2:
	movs r0, #2
	bl Sio_08000f64
	movs r6, #2
	movs r0, #4
	bl Sio_08000ef4
	tst r1, r1
	bne _080008C8
	bl Sio_08000f28
_080008C8:
	adds r0, r6, #0
	pop {r4, r5, r6, r7, pc}

	thumb_func_start Sio_CallJt_080008f0
Sio_CallJt_080008f0: @ 0x080008CC
	push {r0, r4, r5, r6, r7, lr}
	mov r0, r8
	mov r3, sb
	push {r0, r3}
	ldr r5, _08000900 @ =gLinkSendCmd
	ldr r7, _08000904 @ =gSioState
	ldr r1, _080008EC @ =0x080008F0
	ldrb r0, [r7]
	ldr r0, [r1, r0]
	mov lr, pc
	bx r0
  pop {r0, r3}
  mov r8, r0
  mov r9, r3
  pop {r0, r4, r5, r6, r7, pc}
  .align 2, 0
_080008EC: .4byte _080008F0
_080008F0:
	.4byte Sio_08000908
	.4byte Sio_08000920
	.4byte Sio_08000934
	.4byte Sio_08000944
_08000900: .4byte gLinkSendCmd
_08000904: .4byte gSioState

	thumb_func_start Sio_08000908
Sio_08000908: @ 0x08000908
	push {lr}
	ldr r0, [r7, #0x1c]
	str r0, [r5, #4]
	ldrh r0, [r7, #0xa]
	strh r0, [r5, #2]
	ldr r0, [r7, #0x44]
	str r0, [r5, #0xc]
	ldr r0, [r7, #0x20]
	str r0, [r5, #8]
	movs r0, #0x60
	strh r0, [r5]
	pop {pc}

	thumb_func_start Sio_08000920
Sio_08000920: @ 0x08000920
	push {lr}
	ldr r0, [r7, #0x34]
	movs r4, #0x10
	movs r2, #0
_08000928:
	ldrh r3, [r0, r2]
	strh r3, [r5, r2]
	adds r2, #2
	cmp r2, r4
	blt _08000928
	pop {pc}

	thumb_func_start Sio_08000934
Sio_08000934: @ 0x08000934
	push {lr}
	ldrh r0, [r7, #0xa]
	strh r0, [r5, #2]
	ldrh r0, [r7, #0x1c]
	strh r0, [r5, #4]
	movs r0, #0x62
	strh r0, [r5]
	pop {pc}

	thumb_func_start Sio_08000944
Sio_08000944: @ 0x08000944
	push {lr}
	ldr r0, [r7, #0x54]
	subs r0, #1
	str r0, [r7, #0x54]
	bne _08000952
	movs r0, #4
	strb r0, [r7]
_08000952:
	ldr r0, [r7, #0x34]
	movs r4, #0x10
	movs r2, #0
_08000958:
	movs r3, #0
	strh r3, [r5, r2]
	adds r2, #2
	cmp r2, r4
	blt _08000958
	pop {pc}

	thumb_func_start Sio_CallJt_0800980
Sio_CallJt_0800980: @ 0x08000964
	push {r4, r5, r6, r7, lr}
	ldr r5, _0800098C @ =gLinkRecvCmds
	ldr r6, _08000990 @ =gSioState
	movs r0, #1
	strb r0, [r6, #5]
	ldr r1, _0800097C @ =0x08000980
	ldrb r0, [r6, #1]
	ldr r0, [r1, r0]
	mov lr, pc
	bx r0
_08000978:
	.byte 0xF0, 0xBD, 0x00, 0x00
_0800097C: .4byte _08000980
_08000980:
	.4byte Sio_08000994
	.4byte Sio_08000c64
	.4byte Sio_08000de0
_0800098C: .4byte gLinkRecvCmds
_08000990: .4byte gSioState

	thumb_func_start Sio_08000994
Sio_08000994: @ 0x08000994
	push {lr}
	ldrb r0, [r6, #2]
	lsls r0, r0, #2
	ldr r1, _080009A4 @ =0x080009A8
	ldr r0, [r1, r0]
	mov lr, pc
	bx r0
_080009A2:
	.byte 0x00, 0xBD
_080009A4: .4byte _080009A8
_080009A8:
	.4byte Sio_Nop_080009b8
	.4byte Sio_CallJt_080009d4
	.4byte Sio_08000b2c
	.4byte Sio_Nop_080009b8

	thumb_func_start Sio_Nop_080009b8
Sio_Nop_080009b8: @ 0x080009B8
	push {lr}
	pop {pc}

	thumb_func_start Sio_CallJt_080009d4
Sio_CallJt_080009d4: @ 0x080009BC
	push {r4, r5, r6, r7, lr}
	ldr r4, _080009CC @ =gSioLinkWork
	ldrb r0, [r4, #1]
	ldr r1, _080009D0 @ =0x080009D4
	ldr r0, [r1, r0]
	mov lr, pc
	bx r0
_080009CA:
	.byte 0xF0, 0xBD
_080009CC: .4byte gSioLinkWork
_080009D0: .4byte _080009D4
_080009D4:
	.4byte Sio_080009dc
	.4byte Sio_08000a78

	thumb_func_start Sio_080009dc
Sio_080009dc: @ 0x080009DC
	push {lr}
	movs r3, #2
	movs r0, #4
	muls r3, r0, r3
	sub sp, #0x10
	str r3, [sp]
	str r4, [sp, #4]
	str r5, [sp, #8]
	str r6, [sp, #0xc]
	bl Sio_08000ffc
	bgt _08000A68
	adds r4, r5, #0
	adds r2, r7, #0
	movs r1, #0
	muls r1, r3, r1
_080009FC:
	ldrh r0, [r4, r1]
	cmp r0, #0x62
	beq _08000A5E
	cmp r0, #0x60
	bne _08000A68
	adds r4, #2
	subs r2, #1
	bgt _080009FC
	adds r4, r5, #0
	adds r2, r7, #0
	movs r1, #1
	muls r1, r3, r1
	ldr r5, _08000A70 @ =0x08000A74
	movs r6, #0
_08000A18:
	ldrh r0, [r4, r1]
	ldrh r3, [r5, r6]
	ands r3, r0
	beq _08000A68
	adds r4, #2
	adds r6, #2
	subs r2, #1
	bgt _08000A18
	ldr r1, [sp, #4]
	strh r0, [r1, #4]
	ldr r5, [sp, #8]
	ldr r6, [sp, #0xc]
	adds r4, r5, #0
	adds r2, r7, #0
	movs r1, #2
	ldr r3, [sp]
	muls r1, r3, r1
_08000A3A:
	push {r1}
	ldrh r0, [r4, r1]
	adds r1, r1, r3
	ldrh r1, [r4, r1]
	lsls r1, r1, #0x10
	orrs r0, r1
	ldr r1, [r6, #0x1c]
	cmp r0, r1
	pop {r1}
	bne _08000A68
	adds r4, #2
	subs r2, #1
	bgt _08000A3A
	movs r0, #1
	strh r0, [r6, #0xe]
_08000A58:
	add sp, #0x10
	movs r0, #0
	pop {pc}
_08000A5E:
	movs r0, #8
	strb r0, [r6]
	bl Sio_SendDisconnect
	b _08000A58
_08000A68:
	add sp, #0x10
	movs r0, #1
	pop {pc}
	.align 2, 0
_08000A70: .4byte _08000A74
_08000A74:
	.byte 0x00, 0x20, 0x00, 0x10

	thumb_func_start Sio_08000a78
Sio_08000a78: @ 0x08000A78
	push {lr}
	movs r3, #2
	movs r0, #4
	muls r3, r0, r3
	sub sp, #0x10
	str r3, [sp]
	str r4, [sp, #4]
	str r5, [sp, #8]
	str r6, [sp, #0xc]
	adds r4, r5, #0
	adds r2, r7, #0
	movs r1, #0
	muls r1, r3, r1
_08000A92:
	ldrh r0, [r4, r1]
	cmp r0, #0x62
	beq _08000B16
	cmp r0, #0x60
	bne _08000B20
	adds r4, #2
	subs r2, #1
	bgt _08000A92
	adds r4, r5, #0
	adds r2, r7, #0
	movs r1, #1
	muls r1, r3, r1
_08000AAA:
	ldrh r0, [r4, r1]
	ldr r3, _08000B28 @ =0x00001000
	ands r0, r3
	beq _08000B20
	adds r4, #2
	subs r2, #1
	bgt _08000AAA
	adds r4, r5, #0
	adds r2, r7, #0
	movs r1, #2
	ldr r3, [sp]
	muls r1, r3, r1
_08000AC2:
	push {r1}
	ldrh r0, [r4, r1]
	adds r1, r1, r3
	ldrh r1, [r4, r1]
	lsls r1, r1, #0x10
	orrs r0, r1
	ldr r1, [r6, #0x1c]
	cmp r0, r1
	pop {r1}
	bne _08000B20
	adds r4, #2
	subs r2, #1
	bgt _08000AC2
	adds r4, r5, #0
	movs r1, #4
	muls r1, r3, r1
	adds r4, #2
	ldrh r0, [r4, r1]
	adds r1, r1, r3
	ldrh r1, [r4, r1]
	lsls r1, r1, #0x10
	orrs r0, r1
	str r0, [r6, #0x20]
	adds r4, r5, #0
	movs r1, #6
	muls r1, r3, r1
	adds r4, #2
	ldrh r0, [r4, r1]
	adds r1, r1, r3
	ldrh r1, [r4, r1]
	lsls r1, r1, #0x10
	orrs r0, r1
	str r0, [r6, #0x40]
	ldrb r0, [r6, #1]
	adds r0, #4
	strb r0, [r6, #1]
	strb r0, [r6]
	movs r0, #2
	strh r0, [r6, #0xe]
_08000B10:
	add sp, #0x10
	movs r0, #0
	pop {pc}
_08000B16:
	movs r0, #8
	strb r0, [r6]
	bl Sio_SendDisconnect
	b _08000B10
_08000B20:
	add sp, #0x10
	movs r0, #1
	pop {pc}
	.align 2, 0
_08000B28: .4byte 0x00001000

	thumb_func_start Sio_08000b2c
Sio_08000b2c: @ 0x08000B2C
	push {r4, r5, r6, r7, lr}
	ldr r4, _08000B3C @ =gSioLinkWork
	ldrb r0, [r4, #1]
	ldr r1, _08000B40 @ =0x08000B44
	ldr r0, [r1, r0]
	mov lr, pc
	bx r0
_08000B3A:
	.byte 0xF0, 0xBD
_08000B3C: .4byte gSioLinkWork
_08000B40: .4byte _08000B44
_08000B44: .4byte Sio_ReceiveAndValidatePacket

@ ロックマンエグゼ4との通信で、受信したデータパケットを検証し、正当なら内部状態に取り込む関数です。
	thumb_func_start Sio_ReceiveAndValidatePacket
Sio_ReceiveAndValidatePacket: @ 0x08000B48
	push {r4, r5, r6, r7, lr}
	movs r3, #2
	movs r0, #4
	muls r3, r0, r3
	sub sp, #0x14
	str r7, [sp]
	str r4, [sp, #4]
	str r5, [sp, #8]
	str r6, [sp, #0xc]
	str r3, [sp, #0x10]
	movs r4, #0
	movs r7, #0
_08000B60:
	adds r0, r4, #0
	bl SioLink_GetPlayerStatus
	cmp r0, #1
	bne _08000B6C
	adds r7, #1
_08000B6C:
	cmp r0, #0
	beq _08000C4E
	adds r4, #1
	ldr r0, [sp]
	cmp r4, r0
	blt _08000B60
	cmp r7, #2
	bne _08000C4E
	ldr r7, [sp]
	adds r4, r5, #0
	movs r1, #0
	ldr r3, [sp, #0x10]
	muls r1, r3, r1
	movs r2, #0
_08000B88:
	adds r0, r2, #0
	bl Sio_08000e94
	beq _08000B9A
	ldrh r0, [r4, r1]
	cmp r0, #0x62
	beq _08000C44
	cmp r0, #0x60
	bne _08000C4E
_08000B9A:
	adds r4, #2
	adds r2, #1
	cmp r2, r7
	blt _08000B88
	adds r4, r5, #0
	movs r1, #2
	ldr r3, [sp, #0x10]
	muls r1, r3, r1
	movs r2, #0
_08000BAC:
	adds r0, r2, #0
	bl Sio_08000e94
	beq _08000BC8
	push {r1}
	ldrh r0, [r4, r1]
	adds r1, r1, r3
	ldrh r1, [r4, r1]
	lsls r1, r1, #0x10
	orrs r0, r1
	ldr r1, [r6, #0x1c]
	cmp r0, r1
	pop {r1}
	bne _08000C4E
_08000BC8:
	adds r4, #2
	adds r2, #1
	cmp r2, r7
	blt _08000BAC
	adds r4, r5, #0
	adds r2, r7, #0
	movs r1, #1
	ldr r3, [sp, #0x10]
	muls r1, r3, r1
	movs r2, #0
_08000BDC:
	adds r0, r2, #0
	bl Sio_08000e94
	beq _08000BEC
	ldrh r0, [r4, r1]
	ldrh r3, [r6, #0xa]
	cmp r0, r3
	bne _08000C54
_08000BEC:
	adds r4, #2
	adds r2, #1
	cmp r2, r7
	blt _08000BDC
	adds r4, r5, #0
	movs r1, #4
	ldr r3, [sp, #0x10]
	muls r1, r3, r1
	adds r0, r4, #0
	bl Sio_FindPlayerDataOffset
	adds r4, r0, #0
	ldrh r0, [r4, r1]
	adds r1, r1, r3
	ldrh r1, [r4, r1]
	lsls r1, r1, #0x10
	orrs r0, r1
	str r0, [r6, #0x20]
	adds r4, r5, #0
	movs r1, #6
	ldr r3, [sp, #0x10]
	muls r1, r3, r1
	adds r0, r4, #0
	bl Sio_FindPlayerDataOffset
	adds r4, r0, #0
	ldrh r0, [r4, r1]
	adds r1, r1, r3
	ldrh r1, [r4, r1]
	lsls r1, r1, #0x10
	orrs r0, r1
	str r0, [r6, #0x40]
	ldrb r0, [r6, #1]
	adds r0, #4
	strb r0, [r6, #1]
	strb r0, [r6]
	movs r0, #2
	strh r0, [r6, #0xe]
	movs r0, #0
	strh r0, [r6, #0x1c]
	str r0, [r6, #0x30]
	add sp, #0x14
	movs r0, #0
	pop {r4, r5, r6, r7, pc}
_08000C44:
	movs r0, #8
	strb r0, [r6]
	bl Sio_SendDisconnect
	b _08000BDC
_08000C4E:
	add sp, #0x14
	movs r0, #1
	pop {r4, r5, r6, r7, pc}
_08000C54:
	add sp, #0x14
	movs r0, #2
	pop {r4, r5, r6, r7, pc}
	.align 2, 0
_08000C5C: .4byte _08000C60
_08000C60: .byte 0x00, 0x20, 0x00, 0x10

	thumb_func_start Sio_08000c64
Sio_08000c64: @ 0x08000C64
	push {lr}
	ldrb r0, [r6, #2]
	lsls r0, r0, #2
	ldr r1, _08000C74 @ =0x08000C78
	ldr r0, [r1, r0]
	mov lr, pc
	bx r0
_08000C72:
	.byte 0x00, 0xBD
_08000C74: .4byte _08000C78
_08000C78:
	.4byte Sio_08000c88
	.4byte Sio_08000ce0
	.4byte Sio_08000d70
	.4byte Sio_08000c88

	thumb_func_start Sio_08000c88
Sio_08000c88: @ 0x08000C88
	push {r4, r5, r6, r7, lr}
	sub sp, #0x10
	movs r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	str r0, [sp, #8]
	movs r1, #0
	movs r2, #4
_08000C98:
	ldr r0, [sp]
	adds r0, #1
	str r0, [sp]
	bl Sio_08000e94
	beq _08000CB0
	cmp r2, #4
	bne _08000CAC
	str r1, [sp, #4]
	b _08000CAE
_08000CAC:
	str r1, [sp, #8]
_08000CAE:
	adds r2, #4
_08000CB0:
	adds r1, #2
	cmp r1, #8
	blt _08000C98
	ldr r3, [r6, #0x38]
	ldr r4, [r6, #0x3c]
	ldr r7, [r6, #0x20]
	movs r0, #2
	movs r1, #4
	muls r0, r1, r0
_08000CC2:
	ldr r1, [sp, #4]
	ldrh r2, [r5, r1]
	strh r2, [r3]
	ldr r1, [sp, #8]
	ldrh r2, [r5, r1]
	strh r2, [r4]
	adds r5, r5, r0
	adds r3, #2
	adds r4, #2
	subs r7, #2
	bgt _08000CC2
	add sp, #0x10
	movs r0, #0
	pop {r4, r5, r6, r7, pc}
	.align 2, 0

	thumb_func_start Sio_08000ce0
Sio_08000ce0: @ 0x08000CE0
	push {r4, r5, r6, r7, lr}
	ldr r4, _08000D4C @ =gSioLinkWork
	ldrb r0, [r4]
	tst r0, r0
	bne _08000D46
	adds r5, #2
	ldrb r0, [r4, #2]
	tst r0, r0
	bne _08000D04
	ldrh r2, [r5]
	cmp r2, #0x61
	bne _08000D46
	movs r0, #1
	strb r0, [r4, #2]
	movs r0, #0
	str r0, [r4, #8]
	movs r0, #0
	str r0, [r6, #0x28]
_08000D04:
	movs r1, #0x38
	adds r1, r1, r6
	ldr r2, [r1]
	movs r1, #0xe
	ldr r7, [r6, #0x28]
	movs r3, #2
	movs r0, #4
	muls r3, r0, r3
	adds r5, r5, r3
_08000D16:
	bl Sio_08000d50
	adds r5, r5, r3
	adds r7, #2
	subs r1, #2
	bgt _08000D16
	str r7, [r6, #0x28]
	ldr r0, [r6, #0x20]
	cmp r7, r0
	blt _08000D46
	ldr r0, [r6, #0x40]
	ldr r1, [r4, #8]
	cmp r0, r1
	beq _08000D3E
	movs r0, #8
	strb r0, [r6, #1]
	movs r0, #4
	strh r0, [r6, #0xe]
	movs r0, #1
	pop {r4, r5, r6, r7, pc}
_08000D3E:
	movs r0, #8
	strb r0, [r6, #1]
	movs r0, #4
	strh r0, [r6, #0xe]
_08000D46:
	movs r0, #0
	pop {r4, r5, r6, r7, pc}
	.align 2, 0
_08000D4C: .4byte gSioLinkWork

	thumb_func_start Sio_08000d50
Sio_08000d50: @ 0x08000D50
	push {r0, r1, r2, r3, r4, r5, r6, r7, lr}
	movs r3, #0
	ldr r0, [r6, #0x28]
	tst r0, r0
	bne _08000D5C
	ldrb r0, [r5, r3]
_08000D5C:
	ldrb r0, [r5, r3]
	strb r0, [r2, r7]
	ldr r1, [r4, #8]
	adds r1, r1, r0
	str r1, [r4, #8]
	adds r7, #1
	adds r3, #1
	cmp r3, #2
	blt _08000D5C
	pop {r0, r1, r2, r3, r4, r5, r6, r7, pc}

	thumb_func_start Sio_08000d70
Sio_08000d70: @ 0x08000D70
	push {r4, r5, r6, r7, lr}
	adds r0, r5, #0
	bl Sio_FindPlayerDataOffset
	adds r5, r0, #0
	ldr r7, _08000DD8 @ =gSioLinkWork
	ldrb r0, [r7, #2]
	tst r0, r0
	bne _08000D96
	ldrh r2, [r5]
	cmp r2, #0x61
	beq _08000D8C
	movs r0, #0
	b _08000DD6
_08000D8C:
	movs r0, #1
	strb r0, [r7, #2]
	movs r0, #0
	str r0, [r7, #8]
	str r0, [r6, #0x28]
_08000D96:
	movs r4, #0x38
	bl Sio_GetLocalPlayerId
	tst r0, r0
	beq _08000DA2
	movs r4, #0x3c
_08000DA2:
	adds r1, r4, r6
	ldr r2, [r1]
	movs r1, #0xe
	ldr r7, [r6, #0x28]
	movs r3, #2
	movs r0, #4
	muls r3, r0, r3
	adds r5, r5, r3
	ldr r4, _08000DD8 @ =gSioLinkWork
_08000DB4:
	bl Sio_08000d50
	adds r5, r5, r3
	adds r7, #2
	subs r1, #2
	bgt _08000DB4
	movs r2, #0
	ldr r0, [r6, #0x40]
	ldr r1, [r4, #8]
	cmp r0, r1
	beq _08000DCC
	movs r2, #0x20
_08000DCC:
	adds r0, r2, #0
	movs r0, #8
	strb r0, [r6, #1]
	movs r0, #4
	strh r0, [r6, #0xe]
_08000DD6:
	pop {r4, r5, r6, r7, pc}
	.align 2, 0
_08000DD8: .4byte gSioLinkWork

	thumb_func_start Sio_08000ddc
Sio_08000ddc: @ 0x08000DDC
	push {lr}
	pop {pc}

	thumb_func_start Sio_08000de0
Sio_08000de0: @ 0x08000DE0
	push {lr}
	sub sp, #0x10
	movs r0, #0
	str r0, [sp]
	ldrb r0, [r6, #8]
	tst r0, r0
	bne _08000E16
	movs r3, #2
	movs r1, #4
	muls r3, r1, r3
_08000DF4:
	adds r2, r5, #0
	ldr r0, [sp]
	adds r0, #1
	bl Sio_08000e94
	beq _08000E06
	ldrh r0, [r2]
	cmp r0, #0x62
	bne _08000E20
_08000E06:
	ldr r0, [sp]
	adds r0, #1
	str r0, [sp]
	adds r5, #2
	subs r7, #1
	bgt _08000DF4
	movs r0, #1
	strb r0, [r6, #8]
_08000E16:
	ldrh r0, [r6, #0xc]
	tst r0, r0
	beq _08000E20
	subs r0, #1
	strh r0, [r6, #0xc]
_08000E20:
	add sp, #0x10
	movs r0, #0
	pop {pc}
	.align 2, 0

	thumb_func_start Sio_08000e28
Sio_08000e28: @ 0x08000E28
	push {r4, r5, r6, r7, lr}
	adds r4, r0, #0
	movs r6, #0
	movs r1, #1
	lsls r1, r1, #8
	ands r1, r4
	beq _08000E3A
	movs r0, #0x80
	orrs r6, r0
_08000E3A:
	movs r1, #0x40
	lsls r1, r1, #0x10
	ands r1, r4
	beq _08000E46
	movs r0, #0x40
	orrs r6, r0
_08000E46:
	movs r1, #2
	lsls r1, r1, #0x10
	ands r1, r4
	beq _08000E52
	movs r0, #2
	orrs r6, r0
_08000E52:
	movs r1, #1
	lsls r1, r1, #0x10
	ands r1, r4
	beq _08000E5E
	movs r0, #1
	orrs r6, r0
_08000E5E:
	movs r1, #4
	lsls r1, r1, #0x10
	ands r1, r4
	beq _08000E6A
	movs r0, #4
	orrs r6, r0
_08000E6A:
	movs r1, #8
	lsls r1, r1, #0x10
	ands r1, r4
	beq _08000E76
	movs r0, #8
	orrs r6, r0
_08000E76:
	movs r1, #0x10
	lsls r1, r1, #0x10
	ands r1, r4
	beq _08000E82
	movs r0, #0x10
	orrs r6, r0
_08000E82:
	movs r1, #0x20
	lsls r1, r1, #0x10
	ands r1, r4
	beq _08000E8E
	movs r0, #0x20
	orrs r6, r0
_08000E8E:
	adds r0, r6, #0
	pop {r4, r5, r6, r7, pc}
	.align 2, 0

	thumb_func_start Sio_08000e94
Sio_08000e94: @ 0x08000E94
	push {r0, r1, r2, r3, lr}
	subs r0, #1
	bl SioLink_GetPlayerStatus
	cmp r0, #2
	beq _08000EA8
	cmp r0, #0xff
	beq _08000EA8
	movs r0, #1
	tst r0, r0
_08000EA8:
	pop {r0, r1, r2, r3, pc}
	.align 2, 0

	thumb_func_start Sio_08000eac
Sio_08000eac: @ 0x08000EAC
	push {r0, r1, r2, r3, r4, r5, r6, r7, lr}
	ldr r4, _08000ED0 @ =gLinkSendCmds
	movs r3, #4
	lsls r3, r3, #1
	muls r2, r3, r2
	lsls r1, r1, #1
	adds r1, r1, r2
	strh r0, [r4, r1]
	pop {r0, r1, r2, r3, r4, r5, r6, r7, pc}
	.align 2, 0

@ gLinkSendCmds の4スロット（各2バイト）を決まった順序で読み出して返します。FUN_080015a8（ECard_LoadSendCmds）から呼ばれ、eカードの受信データ照合に使う期待値を供給します。
	thumb_func_start Sio_ReadSendCmdSlots
Sio_ReadSendCmdSlots: @ 0x08000EC0
	push {r4, lr}
	ldr r4, _08000ED0 @ =gLinkSendCmds
	ldrh r0, [r4]
	ldrh r1, [r4, #2]
	ldrh r2, [r4, #4]
	ldrh r3, [r4, #6]
	pop {r4, pc}
	.align 2, 0
_08000ED0: .4byte gLinkSendCmds

	thumb_func_start Sio_08000ed4
Sio_08000ed4: @ 0x08000ED4
	push {r4, lr}
	adds r4, r0, #0
	bl Sio_GetLocalPlayerId
	ldr r1, _08000F18 @ =0x08000F24
	ldrb r0, [r1, r0]
	cmp r0, #0xff
	beq _08000EEE
	ldr r4, _08000F20 @ =gSioState
	ldrh r2, [r4, #0x10]
	ldrh r0, [r4, #0x16]
	movs r1, #0
	b _08000EF2
_08000EEE:
	movs r1, #1
	movs r0, #0
_08000EF2:
	pop {r4, pc}

	thumb_func_start Sio_08000ef4
Sio_08000ef4: @ 0x08000EF4
	push {r4, lr}
	adds r4, r0, #0
	bl Sio_GetLocalPlayerId
	ldr r1, _08000F18 @ =0x08000F24
	ldrb r0, [r1, r0]
	cmp r0, #0xff
	beq _08000F12
	movs r1, #8
	muls r1, r4, r1
	adds r1, r1, r0
	ldr r4, _08000F1C @ =gLinkSendCmds
	ldrh r0, [r4, r1]
	movs r1, #0
	b _08000F16
_08000F12:
	movs r1, #1
	movs r0, #0
_08000F16:
	pop {r4, pc}
	.align 2, 0
_08000F18: .4byte _08000F24
_08000F1C: .4byte gLinkSendCmds
_08000F20: .4byte gSioState
_08000F24: .byte 0x02, 0xFF, 0xFF, 0x04

	thumb_func_start Sio_08000f28
Sio_08000f28: @ 0x08000F28
	push {r4, lr}
	ldr r4, _08000F60 @ =gSioState
	ldrh r1, [r4, #0x14]
	cmp r0, r1
	beq _08000F38
	strh r0, [r4, #0x14]
	movs r1, #0
	strh r1, [r4, #0x18]
_08000F38:
	ldrh r1, [r4, #0x18]
	cmp r1, #8
	beq _08000F44
	adds r1, #1
	strh r1, [r4, #0x18]
	b _08000F5C
_08000F44:
	ldrh r1, [r4, #0x12]
	tst r1, r1
	bne _08000F52
	strh r0, [r4, #0x16]
	strh r0, [r4, #0x10]
	strh r0, [r4, #0x12]
	b _08000F5C
_08000F52:
	ldrh r1, [r4, #0x10]
	strh r1, [r4, #0x12]
	strh r0, [r4, #0x10]
	movs r0, #0
	strh r0, [r4, #0x16]
_08000F5C:
	pop {r4, pc}
	.align 2, 0
_08000F60: .4byte gSioState

	thumb_func_start Sio_08000f64
Sio_08000f64: @ 0x08000F64
	push {r4, lr}
	adds r3, r0, #0
	ldr r4, _08000F78 @ =0x08000F7C
	lsls r3, r3, #2
	ldr r4, [r4, r3]
	ldrb r1, [r4]
	ldrb r2, [r4, #1]
	adds r0, r4, #2
	pop {r4, pc}
	.align 2, 0
_08000F78: .4byte _08000F7C
_08000F7C:
	.4byte _08000f8c
	.4byte _08000f97
	.4byte _08000fa4
	.4byte _08000fad
_08000f8c:
	.byte 0x00, 0x03
	.asciz "SIO WAIT"
_08000f97:
	.byte 0x00, 0x03
	.asciz "SIO ERROR2"
_08000fa4:
	.byte 0x00, 0x03
	.asciz "SIO ON"
_08000fad:
	.byte 0x00, 0x03
	.asciz "SIO OFF"
	.align 2, 0

@ SIOセッションのビジー確認
@ gSioState[1] と [0] がともに 0x08（= Sio_ResetSession がセットする値）であることを確認し、SIOレジスタ（+0x48）のビットを調べて送受信が完了しているか確認します。
@ 戻り値: true = まだビジー、false = アイドル
	thumb_func_start Sio_IsSessionIdle
Sio_IsSessionIdle: @ 0x08000FB8
	push {r4, r7, lr}
	movs r4, #1
	ldr r7, _08000FEC @ =gSioState
	ldrb r0, [r7, #1]
	cmp r0, #8
	bne _08000FE6
	ldrb r0, [r7]
	cmp r0, #8
	bne _08000FE6
	ldr r0, [r7, #0x48]
	bl Sio_08000e28
	movs r1, #0x7f
	tst r1, r0
	beq _08000FDE
	ldrh r0, [r7, #0xc]
	cmp r0, #8
	blt _08000FE4
	b _08000FE6
_08000FDE:
	ldrh r0, [r7, #0xc]
	tst r0, r0
	bne _08000FE6
_08000FE4:
	movs r4, #0
_08000FE6:
	adds r0, r4, #0
	pop {r4, r7, pc}
	.align 2, 0
_08000FEC: .4byte gSioState

	thumb_func_start Sio_ResetSession
Sio_ResetSession: @ 0x08000FF0
	push {lr}
	movs r1, #8
	strb r1, [r0]
	movs r1, #0x10
	strh r1, [r0, #0xc]
	pop {pc}

	thumb_func_start Sio_08000ffc
Sio_08000ffc: @ 0x08000FFC
	push {lr}
	ldr r2, _08001008 @ =gSioState
	ldrb r0, [r2, #4]
	ldrb r1, [r2, #3]
	cmp r0, r1
	pop {pc}
	.align 2, 0
_08001008: .4byte gSioState

@ 0x62（切断コマンド）受信時に呼ばれ、自セッションをリセットして切断を相手に通知する
	thumb_func_start Sio_SendDisconnect
Sio_SendDisconnect: @ 0x0800100C
	push {lr}
	ldr r6, _08001020 @ =gSioState
	movs r0, #0
	strh r0, [r6, #0xe]
	movs r0, #8
	strb r0, [r6, #1]
	adds r0, r6, #0
	bl Sio_ResetSession
	pop {pc}
	.align 2, 0
_08001020: .4byte gSioState

@ 受信バッファ内で自分のプレイヤーIDに対応するデータ領域のオフセットを計算して返す
	thumb_func_start Sio_FindPlayerDataOffset
Sio_FindPlayerDataOffset: @ 0x08001024
	push {r1, r2, r3, r4, r5, r6, r7, lr}
	adds r7, r0, #0
	movs r6, #1
_0800102A:
	adds r0, r6, #0
	bl Sio_08000e94
	beq _08001044
_08001032:
	bl Sio_GetLocalPlayerId
	subs r1, r6, #1
	cmp r0, r1
	bne _08001044
	adds r6, #1
	cmp r6, #4
	ble _0800102A
	b _08001048
_08001044:
	lsls r1, r1, #1
	adds r7, r7, r1
_08001048:
	adds r0, r7, #0
	pop {r1, r2, r3, r4, r5, r6, r7, pc}

	.align 2, 0
