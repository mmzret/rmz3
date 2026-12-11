	push {r4, r5, r6, lr}
	adds r6, r0, #0
	ldr r1, _08069A24 @ =gEnemyFnTable
	ldrb r0, [r6, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #1
	str r1, [r6, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #4]
	str r0, [r6, #0x14]
	ldrb r0, [r6, #0x10]
	cmp r0, #2
	bls _08069A28
	subs r0, #3
	strb r0, [r6, #0x10]
	strb r1, [r6, #0x11]
	b _08069A2C
	.align 2, 0
_08069A24: .4byte gEnemyFnTable
_08069A28:
	movs r0, #0
	strb r0, [r6, #0x11]
_08069A2C:
	ldr r1, _08069A84 @ =sShrimporinInitModes
	ldrb r0, [r6, #0x10]
	adds r0, r0, r1
	ldrb r0, [r0]
	movs r4, #0
	movs r5, #0
	strb r0, [r6, #0xd]
	ldrb r0, [r6, #0x10]
	cmp r0, #2
	beq _08069AB4
	adds r1, r6, #0
	adds r1, #0xb8
	ldr r0, [r6, #0x54]
	str r0, [r1]
	ldr r0, [r6, #0x54]
	ldr r1, [r6, #0x58]
	bl Collision_FindFloorYTilesOnly
	str r0, [r6, #0x58]
	ldr r0, _08069A88 @ =gSystemSaveData
	ldrb r1, [r0, #0x14]
	movs r0, #4
	ands r0, r1
	cmp r0, #0
	beq _08069A94
	ldr r0, _08069A8C @ =gRunProgress
	ldrb r1, [r0, #4]
	movs r0, #0x40
	ands r0, r1
	cmp r0, #0
	bne _08069A94
	ldrb r0, [r6, #0xa]
	movs r1, #4
	orrs r0, r1
	strb r0, [r6, #0xa]
	adds r4, r6, #0
	adds r4, #0x74
	ldr r1, _08069A90 @ =sShrimporinHitboxDefs
	adds r2, r6, #0
	adds r2, #0x54
	adds r0, r4, #0
	movs r3, #0xc
	b _08069ACA
	.align 2, 0
_08069A84: .4byte sShrimporinInitModes
_08069A88: .4byte gSystemSaveData
_08069A8C: .4byte gRunProgress
_08069A90: .4byte sShrimporinHitboxDefs
_08069A94:
	ldrb r1, [r6, #0xa]
	movs r0, #4
	movs r5, #0
	orrs r0, r1
	strb r0, [r6, #0xa]
	adds r4, r6, #0
	adds r4, #0x74
	ldr r1, _08069AB0 @ =sShrimporinHitboxDefs
	adds r2, r6, #0
	adds r2, #0x54
	adds r0, r4, #0
	movs r3, #8
	b _08069ACA
	.align 2, 0
_08069AB0: .4byte sShrimporinHitboxDefs
_08069AB4:
	ldrb r0, [r6, #0xa]
	movs r1, #4
	orrs r0, r1
	strb r0, [r6, #0xa]
	adds r4, r6, #0
	adds r4, #0x74
	ldr r1, _08069B04 @ =sShrimporinHitboxDefs
	adds r2, r6, #0
	adds r2, #0x54
	adds r0, r4, #0
	movs r3, #1
_08069ACA:
	bl Hitbox_InitBody
	str r6, [r4, #0x2c]
	str r5, [r4, #0x24]
	adds r1, r6, #0
	adds r1, #0xb4
	movs r0, #0
	str r0, [r1]
	ldrb r1, [r6, #0xa]
	movs r0, #2
	orrs r0, r1
	movs r1, #1
	orrs r0, r1
	strb r0, [r6, #0xa]
	adds r0, r6, #0
	bl Entity_InitSprite
	ldrb r0, [r6, #0x11]
	adds r1, r6, #0
	adds r1, #0x22
	strb r0, [r1]
	ldr r0, _08069B08 @ =nop_08069874
	str r0, [r4, #0x24]
	adds r0, r6, #0
	bl Shrimporin_Update
	pop {r4, r5, r6}
	pop {r0}
	bx r0
	.align 2, 0
_08069B04: .4byte sShrimporinHitboxDefs
_08069B08: .4byte nop_08069874
