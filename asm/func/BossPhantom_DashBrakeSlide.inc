	push {r4, lr}
	adds r4, r0, #0
	adds r0, #0x71
	ldrb r0, [r0]
	lsls r0, r0, #0x18
	asrs r0, r0, #0x18
	cmp r0, #0
	bne _0805F320
	adds r0, r4, #0
	adds r0, #0x72
	ldrb r0, [r0]
	lsls r0, r0, #0x18
	asrs r0, r0, #0x18
	subs r0, #2
	cmp r0, #0
	ble _0805F330
	lsls r1, r0, #5
	ldr r0, [r4, #0x5c]
	muls r1, r0, r1
	adds r0, r4, #0
	bl BossPhantom_MoveX
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _0805F330
	adds r0, r4, #0
	movs r1, #2
	movs r2, #0
	movs r3, #1
	bl BossPhantom_GotoAnim
	b _0805F330
_0805F320:
	adds r0, r4, #0
	adds r0, #0x73
	ldrb r0, [r0]
	cmp r0, #2
	bne _0805F330
	movs r0, #0
	strb r0, [r4, #0xd]
	strh r0, [r4, #0xe]
_0805F330:
	pop {r4}
	pop {r0}
	bx r0
	.align 2, 0
