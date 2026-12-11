@ ロックマンエグゼ4 との通信 (0x0800104c..0x08001328)
@
@ ゲーム内のコンピュータ (FieldEvent_Computer) から呼ばれる
@ core.s の通信の基盤を使い, gSioSendData / gSioLinkWork の作業領域で "JW4B" (0x4234574A, エグゼ4 の B4WJ) のヘッダを付けたデータをやりとりする
@ ヘッダを書いたり確かめたりする下請けは, ROM の並び順のため ecard.s の末尾 (ECard_0800165c..ECard_08001748) にあり, そちらを呼ぶ
@
@ 手書きのアセンブリ, tst を使い, cmp を挟まずに演算のフラグで分岐し, 引数のレジスタ (r0..r3) まで push するので C では書けない

	.include "asm/macros.inc"

	.syntax unified

	.text

	thumb_func_start Mmbn4_0800104c
Mmbn4_0800104c: @ 0x0800104C
	push {lr}
	ldr r0, _08001088 @ =gSioLinkWork
	movs r1, #0x20
	bl Sio_ClearMemory16
	bl Sio_ClearAllBuffers
	ldr r0, _08001080 @ =0x4234574A
	ldr r1, _08001084 @ =0x00000200
	movs r2, #0
	bl Sio_SetTransmitParams
	movs r0, #0x10
	movs r1, #3
	movs r2, #2
	movs r3, #2
	bl Sio_08000738
	ldr r0, _0800108C @ =0x10000000
	bl Mmbn4_080010e8
	ldr r0, _08001090 @ =gLinkHandshake
	ldr r1, _08001094 @ =0x0000A3D0
	strh r1, [r0]
	pop {pc}
	.align 2, 0
_08001080: .4byte 0x4234574A
_08001084: .4byte 0x00000200
_08001088: .4byte gSioLinkWork
_0800108C: .4byte 0x10000000
_08001090: .4byte gLinkHandshake
_08001094: .4byte 0x0000A3D0

	thumb_func_start Mmbn4_08001098
Mmbn4_08001098: @ 0x08001098
	push {lr}
	ldr r0, _080010D8 @ =gSioLinkWork
	movs r1, #0x20
	bl Sio_ClearMemory16
	bl Sio_ClearAllBuffers
	ldr r0, _080010D0 @ =0x4234574A
	ldr r1, _080010D4 @ =0x00000200
	movs r2, #0
	bl Sio_SetTransmitParams
	movs r0, #0x10
	movs r1, #0
	movs r2, #2
	movs r3, #3
	bl Sio_08000738
	movs r0, #0xff
	movs r1, #4
	ldr r2, _080010D4 @ =0x00000200
	bl ECard_08001670
	ldr r0, _080010E0 @ =gLinkHandshake
	ldr r1, _080010E4 @ =0x0000A3D0
	strh r1, [r0]
	pop {pc}
	.align 2, 0
_080010D0: .4byte 0x4234574A
_080010D4: .4byte 0x00000200
_080010D8: .4byte gSioLinkWork
_080010DC:
	.byte 0x00, 0x00, 0x00, 0x10
_080010E0: .4byte gLinkHandshake
_080010E4: .4byte 0x0000A3D0

	thumb_func_start Mmbn4_080010e8
Mmbn4_080010e8: @ 0x080010E8
	push {r4, r5, r6, r7, lr}
	ldr r7, _0800112C @ =gSioSendData
	push {r0}
	adds r0, r7, #0
	movs r1, #0x10
	bl Sio_ClearMemory16
	pop {r0}
	ldr r6, _08001130 @ =gSioState
	str r7, [r6, #0x4c]
	movs r5, #0
	movs r4, #0
	movs r1, #0x61
	strh r1, [r7, r5]
	adds r5, #2
	strh r0, [r7, r5]
	adds r5, #2
	lsrs r1, r0, #0x10
	strh r1, [r7, r5]
	adds r5, #2
	movs r3, #4
	movs r1, #0xff
_08001114:
	adds r2, r0, #0
	ands r2, r1
	adds r4, r4, r2
	lsrs r0, r0, #8
	subs r3, #1
	bgt _08001114
	str r4, [r6, #0x44]
	movs r0, #0xe
	str r0, [r6, #0x20]
	str r0, [r6, #0x24]
	pop {r4, r5, r6, r7, pc}
	.align 2, 0
_0800112C: .4byte gSioSendData
_08001130: .4byte gSioState

	thumb_func_start Mmbn4_08001134
Mmbn4_08001134: @ 0x08001134
	push {r5, r7, lr}
	bl Sio_PollAndDispatch
	adds r7, r0, #0
	cmp r7, #2
	bne _0800114C
	bl Sio_GetLocalPlayerId
	ldr r5, _08001150 @ =gSioLinkWork
	strb r0, [r5]
	bl Mmbn4_080012ec
_0800114C:
	adds r0, r7, #0
	pop {r5, r7, pc}
	.align 2, 0
_08001150: .4byte gSioLinkWork

	thumb_func_start Mmbn4_08001154
Mmbn4_08001154: @ 0x08001154
	push {r4, r6, r7, lr}
	movs r6, #0
	bl Sio_PollAndDispatch
	adds r7, r0, #0
	cmp r7, #8
	beq _0800119E
	cmp r7, #4
	bne _0800116E
	movs r6, #2
_08001168:
	bl DisableSerial
	b _080011AA
_0800116E:
	movs r0, #1
	bl ECard_080016c8
	cmp r0, #0xff
	beq _0800119E
	ldrh r1, [r0, #6]
	cmp r1, #1
	bne _08001190
	ldr r4, _080011B8 @ =gSioLinkWork
	ldrh r1, [r0, #8]
	lsrs r2, r1, #9
	strh r2, [r4, #0x16]
	lsls r2, r2, #9
	bics r1, r2
	strh r1, [r4, #0x14]
	movs r6, #1
	b _0800119E
_08001190:
	cmp r1, #2
	bne _0800119E
	movs r6, #4
	ldrh r1, [r0, #8]
	cmp r1, #3
	beq _08001168
	movs r6, #0
_0800119E:
	ldr r0, _080011B4 @ =gUnkMmbn4
	ldr r0, [r0]
	movs r1, #1
	ldr r2, _080011B0 @ =0x00000200
	bl ECard_08001670
_080011AA:
	adds r0, r6, #0
	pop {r4, r6, r7, pc}
	.align 2, 0
_080011B0: .4byte 0x00000200
_080011B4: .4byte gUnkMmbn4
_080011B8: .4byte gSioLinkWork

	thumb_func_start Mmbn4_080011bc
Mmbn4_080011bc: @ 0x080011BC
	push {r4, r6, r7, lr}
	movs r6, #0
	bl Sio_PollAndDispatch
	adds r7, r0, #0
	cmp r7, #8
	beq _08001204
	cmp r7, #4
	bne _080011D6
	movs r6, #2
	bl DisableSerial
	b _08001204
_080011D6:
	movs r0, #1
	bl ECard_080016c8
	cmp r0, #0xff
	beq _080011F4
	ldrh r1, [r0, #6]
	cmp r1, #2
	bne _080011F4
	ldrh r1, [r0, #8]
	tst r1, r1
	beq _080011F4
	movs r6, #4
	cmp r1, #1
	bne _080011F4
	movs r6, #1
_080011F4:
	movs r0, #1
	movs r1, #2
	ldr r2, _08001208 @ =0x00000200
	bl ECard_08001670
	ldr r0, _0800120C @ =gSioLinkWork
	movs r1, #0x3c
	strh r1, [r0, #0x18]
_08001204:
	adds r0, r6, #0
	pop {r4, r6, r7, pc}
	.align 2, 0
_08001208: .4byte 0x00000200
_0800120C: .4byte gSioLinkWork

	thumb_func_start Mmbn4_08001210
Mmbn4_08001210: @ 0x08001210
	push {r4, r6, r7, lr}
	movs r6, #0
	bl Sio_PollAndDispatch
	adds r7, r0, #0
	cmp r7, #8
	beq _08001258
	cmp r7, #4
	bne _0800122A
	movs r6, #2
	bl DisableSerial
	b _08001258
_0800122A:
	movs r0, #1
	bl ECard_080016c8
	cmp r0, #0xff
	beq _0800124E
	ldrh r1, [r0, #6]
	cmp r1, #3
	bne _08001258
	push {r0}
	bl Sio_GetLocalPlayerId
	tst r0, r0
	pop {r0}
	beq _0800124C
	ldrh r1, [r0, #0xa]
	ldr r4, _08001260 @ =gSioLinkWork
	strh r1, [r4, #0x18]
_0800124C:
	movs r6, #1
_0800124E:
	movs r0, #0
	movs r1, #3
	ldr r2, _0800125C @ =0x00000200
	bl ECard_08001670
_08001258:
	adds r0, r6, #0
	pop {r4, r6, r7, pc}
	.align 2, 0
_0800125C: .4byte 0x00000200
_08001260: .4byte gSioLinkWork

	thumb_func_start Mmbn4_08001264
Mmbn4_08001264: @ 0x08001264
	push {r4, r6, r7, lr}
	movs r6, #0
	bl Sio_PollAndDispatch
	adds r7, r0, #0
	cmp r7, #8
	beq _0800128E
	cmp r7, #4
	bne _0800127E
	movs r6, #2
	bl DisableSerial
	b _0800128E
_0800127E:
	ldr r4, _08001294 @ =gSioLinkWork
	ldrh r1, [r4, #0x18]
	subs r1, #1
	strh r1, [r4, #0x18]
	bne _0800128E
	movs r0, #0x40
	strh r0, [r4, #0x18]
	movs r6, #1
_0800128E:
	adds r0, r6, #0
	pop {r4, r6, r7, pc}
	.align 2, 0
_08001294: .4byte gSioLinkWork

	thumb_func_start Mmbn4_08001298
Mmbn4_08001298: @ 0x08001298
	push {r4, r6, r7, lr}
	movs r6, #0
	bl Sio_PollAndDispatch
	adds r7, r0, #0
	cmp r7, #8
	beq _080012C2
	cmp r7, #4
	bne _080012B2
	movs r6, #2
	bl DisableSerial
	b _080012C2
_080012B2:
	ldr r4, _080012C8 @ =gSioLinkWork
	ldrh r1, [r4, #0x18]
	subs r1, #1
	strh r1, [r4, #0x18]
	bne _080012C2
	bl DisableSerial
	movs r6, #1
_080012C2:
	adds r0, r6, #0
	pop {r4, r6, r7, pc}
	.align 2, 0
_080012C8: .4byte gSioLinkWork

	thumb_func_start Mmbn4_080012cc
Mmbn4_080012cc: @ 0x080012CC
	push {r4, r6, r7, lr}
	ldr r4, _080012E8 @ =gSioLinkWork
	ldrh r0, [r4, #0x14]
	ldrh r1, [r4, #0x16]
	ldr r4, _080012E8 @ =gSioLinkWork
	ldrh r0, [r4, #0x14]
	movs r1, #0
	movs r2, #9
	movs r3, #4
	ldrh r0, [r4, #0x16]
	movs r1, #0
	movs r2, #0xa
	movs r3, #4
	pop {r4, r6, r7, pc}
	.align 2, 0
_080012E8: .4byte gSioLinkWork

	thumb_func_start Mmbn4_080012ec
Mmbn4_080012ec: @ 0x080012EC
	push {r5, r6, r7, lr}
	ldr r6, _08001324 @ =gSioState
	ldrb r0, [r6, #1]
	cmp r0, #4
	bne _08001322
	ldr r1, [r6, #0x2c]
	ldr r0, [r6, #0x24]
	cmp r1, r0
	blt _08001304
	bl Mmbn4_08001328
	b _08001322
_08001304:
	movs r2, #0
	ldr r7, [r6, #0x34]
	ldr r5, [r6, #0x4c]
	ldr r1, [r6, #0x30]
_0800130C:
	ldrh r0, [r5, r1]
	strh r0, [r7, r2]
	adds r1, #2
	adds r2, #2
	cmp r2, #0x10
	blt _0800130C
	str r1, [r6, #0x30]
	movs r0, #0xe
	ldr r1, [r6, #0x2c]
	adds r1, r1, r0
	str r1, [r6, #0x2c]
_08001322:
	pop {r5, r6, r7, pc}
	.align 2, 0
_08001324: .4byte gSioState

	thumb_func_start Mmbn4_08001328
Mmbn4_08001328: @ 0x08001328
	push {r7, lr}
	ldr r7, _08001338 @ =gSioState
	movs r0, #8
	strb r0, [r7]
	movs r0, #0x10
	strh r0, [r7, #0xc]
	pop {r7, pc}
	.align 2, 0
_08001338: .4byte gSioState

	.align 2, 0
