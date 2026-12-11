	push {r4, r5, lr}
	adds r4, r0, #0
	ldrb r5, [r4, #0xe]
	cmp r5, #0
	beq _08063F60
	cmp r5, #1
	beq _08063F82
	b _08063FD2
_08063F60:
	movs r1, #0xa0
	lsls r1, r1, #5
	adds r0, r4, #0
	bl Entity_SetMotion
	adds r0, r4, #0
	adds r0, #0x74
	ldr r1, _08063FB8 @ =sPantheonGuardianHitboxDefs
	bl Hitbox_SetDefs
	str r5, [r4, #0x60]
	str r5, [r4, #0x5c]
	movs r0, #0x20
	strb r0, [r4, #0x12]
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_08063F82:
	ldr r0, [r4, #0x54]
	ldr r1, [r4, #0x58]
	bl Collision_FindFloorY
	str r0, [r4, #0x58]
	adds r0, r4, #0
	bl Entity_UpdateMotion
	ldrb r0, [r4, #0x12]
	subs r0, #1
	strb r0, [r4, #0x12]
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _08063FD2
	ldrb r0, [r4, #0xa]
	lsrs r2, r0, #4
	movs r3, #1
	ands r2, r3
	adds r0, r4, #0
	adds r0, #0xbc
	ldr r1, [r0]
	ldr r0, _08063FBC @ =0x00005FFF
	cmp r1, r0
	bhi _08063FC0
	cmp r2, r3
	bne _08063FC4
	b _08063FCA
	.align 2, 0
_08063FB8: .4byte sPantheonGuardianHitboxDefs
_08063FBC: .4byte 0x00005FFF
_08063FC0:
	cmp r2, #0
	beq _08063FCA
_08063FC4:
	movs r1, #0
	movs r0, #1
	b _08063FCE
_08063FCA:
	movs r1, #0
	movs r0, #2
_08063FCE:
	strb r0, [r4, #0xd]
	strb r1, [r4, #0xe]
_08063FD2:
	pop {r4, r5}
	pop {r0}
	bx r0
