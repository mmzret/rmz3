	push {r4, r5, r6, r7, lr}
	adds r6, r0, #0
	bl Entity_InitSprite
	adds r0, r6, #0
	bl Entity_InitCharaSprite
	ldrb r1, [r6, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r5, #0
	movs r1, #2
	orrs r0, r1
	movs r7, #0
	movs r1, #4
	orrs r0, r1
	strb r0, [r6, #0xa]
	adds r4, r6, #0
	adds r4, #0x74
	ldr r1, _0807E34C @ =sHellBouncerHitboxDefs
	adds r2, r6, #0
	adds r2, #0x54
	adds r0, r4, #0
	movs r3, #0x40
	bl Hitbox_InitBody
	str r6, [r4, #0x2c]
	str r5, [r4, #0x24]
	adds r1, r6, #0
	adds r1, #0xb4
	movs r0, #0x40
	str r0, [r1]
	ldr r0, _0807E350 @ =nop_0807fd1c
	str r0, [r4, #0x24]
	ldrb r0, [r6, #0xb]
	movs r4, #0x10
	orrs r0, r4
	strb r0, [r6, #0xb]
	ldr r1, [r6, #0x28]
	ldrb r0, [r1, #0x1c]
	strb r0, [r6, #0x1d]
	ldrb r3, [r6, #0x10]
	cmp r3, #1
	bne _0807E378
	ldrb r0, [r1, #0xa]
	lsrs r2, r0, #4
	ands r2, r3
	cmp r2, #0
	beq _0807E354
	ldrb r0, [r6, #0xa]
	orrs r0, r4
	b _0807E35A
	.align 2, 0
_0807E34C: .4byte sHellBouncerHitboxDefs
_0807E350: .4byte nop_0807fd1c
_0807E354:
	ldrb r1, [r6, #0xa]
	movs r0, #0xef
	ands r0, r1
_0807E35A:
	strb r0, [r6, #0xa]
	movs r1, #1
	ands r1, r2
	adds r0, r6, #0
	adds r0, #0x4c
	strb r1, [r0]
	adds r3, r6, #0
	adds r3, #0x4a
	lsls r1, r1, #4
	ldrb r2, [r3]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
_0807E378:
	movs r2, #0
	str r2, [r6, #0x60]
	str r2, [r6, #0x5c]
	adds r0, r6, #0
	adds r0, #0xbc
	str r2, [r0]
	subs r0, #3
	strb r2, [r0]
	ldrb r1, [r6, #0x11]
	subs r0, #1
	strb r1, [r0]
	adds r0, #3
	strb r2, [r0]
	adds r0, #6
	strb r2, [r0]
	adds r0, #1
	strb r2, [r0]
	ldrb r3, [r6, #0x10]
	cmp r3, #1
	bne _0807E3B8
	ldr r1, _0807E3B4 @ =gEnemyFnTable
	ldrb r0, [r6, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	str r3, [r6, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #4]
	str r0, [r6, #0x14]
	strb r2, [r6, #0xd]
	b _0807E3CE
	.align 2, 0
_0807E3B4: .4byte gEnemyFnTable
_0807E3B8:
	ldr r1, _0807E3F8 @ =gEnemyFnTable
	ldrb r0, [r6, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #1
	str r1, [r6, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #4]
	str r0, [r6, #0x14]
	movs r0, #2
	strb r0, [r6, #0xd]
_0807E3CE:
	strb r2, [r6, #0xe]
	strb r2, [r6, #0xf]
	adds r0, r6, #0
	bl IsFrozen
	cmp r0, #0
	beq _0807E3EA
	ldr r1, _0807E3FC @ =0x0000AB1B
	adds r0, r6, #0
	bl Entity_SetMotion
	adds r0, r6, #0
	bl Entity_UpdateMotion
_0807E3EA:
	adds r0, r6, #0
	bl HellBouncer_Update
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_0807E3F8: .4byte gEnemyFnTable
_0807E3FC: .4byte 0x0000AB1B
