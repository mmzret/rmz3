	push {r4, r5, lr}
	adds r5, r0, #0
	ldr r3, _080CBBB0 @ =gSolidFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r3
	movs r2, #1
	str r2, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #4]
	str r0, [r5, #0x14]
	ldr r0, _080CBBB4 @ =gRunProgress
	ldrb r1, [r0, #9]
	lsls r1, r1, #0x18
	lsrs r4, r1, #0x19
	ands r4, r2
	lsrs r0, r1, #0x1a
	ands r0, r2
	adds r4, r4, r0
	lsrs r0, r1, #0x1b
	ands r0, r2
	adds r4, r4, r0
	lsrs r1, r1, #0x1c
	ands r1, r2
	adds r4, r4, r1
	ldrb r1, [r5, #0x10]
	subs r0, r1, #3
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #1
	bhi _080CBB6A
	cmp r4, #2
	bgt _080CBB78
_080CBB6A:
	subs r0, r1, #5
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #1
	bhi _080CBBB8
	cmp r4, #2
	bgt _080CBBB8
_080CBB78:
	ldrb r1, [r5, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r2, #0
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r5, #0xa]
	adds r0, r5, #0
	adds r0, #0x8c
	str r2, [r0]
	adds r0, #4
	str r2, [r0]
	adds r0, #4
	strb r2, [r0]
	ldrb r1, [r5, #0xa]
	movs r0, #0xfb
	ands r0, r1
	strb r0, [r5, #0xa]
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r3
	movs r1, #3
	str r1, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #0xc]
	str r0, [r5, #0x14]
	b _080CBC06
	.align 2, 0
_080CBBB0: .4byte gSolidFnTable
_080CBBB4: .4byte gRunProgress
_080CBBB8:
	ldrb r0, [r5, #0x10]
	cmp r0, #0
	beq _080CBBC6
	cmp r0, #3
	beq _080CBBC6
	cmp r0, #5
	bne _080CBBCA
_080CBBC6:
	movs r0, #0
	b _080CBBCC
_080CBBCA:
	movs r0, #1
_080CBBCC:
	strb r0, [r5, #0xd]
	ldrb r1, [r5, #0xa]
	movs r0, #2
	orrs r0, r1
	movs r1, #1
	orrs r0, r1
	strb r0, [r5, #0xa]
	adds r0, r5, #0
	bl Entity_InitSprite
	ldrb r1, [r5, #0xa]
	movs r0, #4
	orrs r0, r1
	strb r0, [r5, #0xa]
	adds r4, r5, #0
	adds r4, #0x74
	ldr r1, _080CBC0C @ =sIronStarHitboxDefs
	adds r2, r5, #0
	adds r2, #0x54
	adds r0, r4, #0
	movs r3, #1
	bl Hitbox_InitBody
	str r5, [r4, #0x2c]
	ldr r0, _080CBC10 @ =IronStar_OnHit
	str r0, [r4, #0x24]
	adds r0, r5, #0
	bl IronStar_Update
_080CBC06:
	pop {r4, r5}
	pop {r0}
	bx r0
	.align 2, 0
_080CBC0C: .4byte sIronStarHitboxDefs
_080CBC10: .4byte IronStar_OnHit
