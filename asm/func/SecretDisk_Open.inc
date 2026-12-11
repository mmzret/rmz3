	push {r4, r5, r6, lr}
	lsls r1, r1, #0x18
	lsrs r5, r1, #0x18
	lsls r2, r2, #0x18
	ldr r1, _080F8AD8 @ =0x000064AC
	adds r0, r0, r1
	ldr r4, [r0]
	cmp r2, #0
	beq _080F8AA4
	subs r0, r5, #6
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0xd
	bls _080F8B6C
	cmp r5, #0x6d
	bhi _080F8B6C
_080F8AA4:
	ldr r0, _080F8ADC @ =gStageDiskManager
	ldr r1, [r0]
	lsrs r0, r5, #2
	adds r6, r1, r0
	ldrb r2, [r6]
	movs r3, #3
	ands r3, r5
	adds r1, r3, #4
	adds r0, r2, #0
	asrs r0, r1
	movs r1, #1
	ands r0, r1
	cmp r0, #0
	bne _080F8B6C
	movs r0, #0x10
	lsls r0, r3
	orrs r2, r0
	strb r2, [r6]
	cmp r5, #5
	bhi _080F8B48
	lsls r0, r5, #2
	ldr r1, _080F8AE0 @ =_080F8AE4
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080F8AD8: .4byte 0x000064AC
_080F8ADC: .4byte gStageDiskManager
_080F8AE0: .4byte _080F8AE4
_080F8AE4: @ jump table
	.4byte _080F8AFC @ case 0
	.4byte _080F8B06 @ case 1
	.4byte _080F8B10 @ case 2
	.4byte _080F8B1E @ case 3
	.4byte _080F8B28 @ case 4
	.4byte _080F8B32 @ case 5
_080F8AFC:
	adds r2, r4, #0
	adds r2, #0xb4
	ldrb r1, [r2, #0x17]
	movs r0, #4
	b _080F8B18
_080F8B06:
	adds r2, r4, #0
	adds r2, #0xb4
	ldrb r1, [r2, #0x17]
	movs r0, #2
	b _080F8B18
_080F8B10:
	adds r2, r4, #0
	adds r2, #0xb4
	ldrb r1, [r2, #0x17]
	movs r0, #8
_080F8B18:
	orrs r0, r1
	strb r0, [r2, #0x17]
	b _080F8B3E
_080F8B1E:
	adds r2, r4, #0
	adds r2, #0xb4
	ldrb r1, [r2, #0x19]
	movs r0, #0x40
	b _080F8B3A
_080F8B28:
	adds r2, r4, #0
	adds r2, #0xb4
	ldrb r1, [r2, #0x19]
	movs r0, #2
	b _080F8B3A
_080F8B32:
	adds r2, r4, #0
	adds r2, #0xb4
	ldrb r1, [r2, #0x19]
	movs r0, #0x80
_080F8B3A:
	orrs r0, r1
	strb r0, [r2, #0x19]
_080F8B3E:
	ldr r1, _080F8B44 @ =0x0000017B
	b _080F8B84
	.align 2, 0
_080F8B44: .4byte 0x0000017B
_080F8B48:
	cmp r5, #0x13
	bls _080F8B6C
	cmp r5, #0x5d
	bhi _080F8B68
	ldr r0, _080F8B64 @ =gElfFlags
	ldr r1, [r0]
	adds r1, r5, r1
	subs r1, #0x14
	ldrb r0, [r1]
	movs r2, #1
	orrs r0, r2
	strb r0, [r1]
	b _080F8B82
	.align 2, 0
_080F8B64: .4byte gElfFlags
_080F8B68:
	cmp r5, #0x6d
	bls _080F8B70
_080F8B6C:
	movs r0, #0
	b _080F8B86
_080F8B70:
	ldr r1, _080F8B8C @ =sDiskECrystalAmounts
	adds r0, r5, #0
	subs r0, #0x5e
	lsls r0, r0, #1
	adds r0, r0, r1
	ldrh r1, [r0]
	adds r0, r4, #0
	bl Player_AddECrystal
_080F8B82:
	ldr r1, _080F8B90 @ =0x0000010D
_080F8B84:
	adds r0, r5, r1
_080F8B86:
	pop {r4, r5, r6}
	pop {r1}
	bx r1
	.align 2, 0
_080F8B8C: .4byte sDiskECrystalAmounts
_080F8B90: .4byte 0x0000010D
