	push {r4, r5, r6, lr}
	adds r4, r0, #0
	ldrb r0, [r4, #0xe]
	cmp r0, #0
	beq _0806E298
	cmp r0, #1
	beq _0806E330
	b _0806E3A6
_0806E298:
	ldrb r0, [r4, #0x10]
	cmp r0, #3
	bls _0806E2D6
	adds r0, r4, #0
	adds r0, #0x74
	ldr r1, _0806E2C8 @ =sLemminglesNestHitboxDefs+(24*2)
	bl Hitbox_SetDefs
	ldrb r0, [r4, #0xa]
	movs r2, #0xfe
	ands r2, r0
	strb r2, [r4, #0xa]
	movs r1, #0
	ldrb r0, [r4, #0x10]
	cmp r0, #5
	bne _0806E2BA
	movs r1, #1
_0806E2BA:
	adds r3, r1, #0
	cmp r3, #0
	beq _0806E2CC
	movs r1, #0x10
	adds r0, r2, #0
	orrs r0, r1
	b _0806E2D0
	.align 2, 0
_0806E2C8: .4byte sLemminglesNestHitboxDefs+(24*2)
_0806E2CC:
	movs r0, #0xef
	ands r0, r2
_0806E2D0:
	strb r0, [r4, #0xa]
	adds r1, r3, #0
	b _0806E306
_0806E2D6:
	ldr r1, _0806E2F8 @ =0x00001E14
	adds r0, r4, #0
	bl Entity_SetMotion
	movs r1, #0
	ldrb r0, [r4, #0x10]
	cmp r0, #1
	bne _0806E2E8
	movs r1, #1
_0806E2E8:
	adds r2, r1, #0
	cmp r2, #0
	beq _0806E2FC
	ldrb r1, [r4, #0xa]
	movs r0, #0x10
	orrs r0, r1
	b _0806E302
	.align 2, 0
_0806E2F8: .4byte 0x00001E14
_0806E2FC:
	ldrb r1, [r4, #0xa]
	movs r0, #0xef
	ands r0, r1
_0806E302:
	strb r0, [r4, #0xa]
	adds r1, r2, #0
_0806E306:
	adds r0, r4, #0
	adds r0, #0x4c
	strb r1, [r0]
	adds r3, r4, #0
	adds r3, #0x4a
	lsls r1, r1, #4
	ldrb r2, [r3]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
	adds r1, r4, #0
	adds r1, #0x25
	movs r0, #0x17
	strb r0, [r1]
	movs r0, #1
	strb r0, [r4, #0x12]
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_0806E330:
	ldrb r0, [r4, #0x12]
	cmp r0, #0
	beq _0806E33C
	subs r0, #1
	strb r0, [r4, #0x12]
	b _0806E3A0
_0806E33C:
	ldr r2, _0806E35C @ =pZero2
	ldr r0, [r2]
	ldrb r0, [r0, #0xa]
	lsrs r3, r0, #4
	movs r6, #1
	ands r3, r6
	ldrb r1, [r4, #0xa]
	movs r0, #0x10
	ands r0, r1
	adds r5, r1, #0
	cmp r0, #0
	beq _0806E360
	cmp r3, r6
	bne _0806E364
	b _0806E3A0
	.align 2, 0
_0806E35C: .4byte pZero2
_0806E360:
	cmp r3, #0
	beq _0806E3A0
_0806E364:
	ldr r0, [r2]
	ldr r1, [r0, #0x54]
	ldr r0, [r4, #0x54]
	subs r1, r1, r0
	movs r0, #0x10
	ands r0, r5
	lsls r0, r0, #0x18
	lsrs r2, r0, #0x18
	cmp r2, #0
	bne _0806E390
	cmp r1, #0
	bge _0806E3A0
	ldr r0, _0806E38C @ =0xFFFF8800
	cmp r1, r0
	ble _0806E3A0
	movs r0, #2
	strb r0, [r4, #0xd]
	strb r2, [r4, #0xe]
	b _0806E3A0
	.align 2, 0
_0806E38C: .4byte 0xFFFF8800
_0806E390:
	subs r1, #1
	ldr r0, _0806E3AC @ =0x000077FE
	cmp r1, r0
	bhi _0806E3A0
	movs r1, #0
	movs r0, #2
	strb r0, [r4, #0xd]
	strb r1, [r4, #0xe]
_0806E3A0:
	adds r0, r4, #0
	bl Entity_UpdateMotion
_0806E3A6:
	pop {r4, r5, r6}
	pop {r0}
	bx r0
	.align 2, 0
_0806E3AC: .4byte 0x000077FE
