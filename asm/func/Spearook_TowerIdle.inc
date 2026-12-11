	push {r4, r5, r6, lr}
	adds r4, r0, #0
	ldr r5, [r4, #0x28]
	ldrb r0, [r4, #0xe]
	cmp r0, #0
	beq _080624C2
	cmp r0, #1
	beq _080624D2
	b _08062580
_080624C2:
	strb r0, [r4, #0x12]
	ldr r1, _0806253C @ =0x0000D601
	adds r0, r4, #0
	bl Entity_SetMotion
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_080624D2:
	ldrb r0, [r5, #0xd]
	cmp r0, #1
	beq _080624E2
	adds r0, r4, #0
	adds r0, #0x74
	ldr r1, _08062540 @ =sSpearookHitboxDefs+72
	bl Hitbox_SetDefs
_080624E2:
	ldrb r0, [r4, #0x12]
	adds r0, #1
	strb r0, [r4, #0x12]
	ldrb r0, [r4, #0x12]
	movs r1, #0xf
	bl __umodsi3
	strb r0, [r4, #0x12]
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _08062504
	movs r1, #0xa0
	lsls r1, r1, #5
	ldr r2, _08062544 @ =0xFFFFCF00
	adds r0, r4, #0
	bl Spearook_CreateTiltedSmoke
_08062504:
	adds r0, r4, #0
	bl Entity_UpdateMotion
	ldr r6, [r5, #0x54]
	str r6, [r4, #0x54]
	ldr r0, [r5, #0x58]
	ldr r1, _08062548 @ =0xFFFFEE00
	adds r0, r0, r1
	str r0, [r4, #0x58]
	adds r2, r5, #0
	adds r2, #0xbc
	ldr r0, [r2]
	movs r1, #2
	ands r0, r1
	cmp r0, #0
	bne _08062562
	ldrb r0, [r4, #0xa]
	lsrs r1, r0, #4
	movs r3, #1
	ands r1, r3
	ldr r0, _0806254C @ =pZero2
	ldr r0, [r0]
	ldr r0, [r0, #0x54]
	cmp r6, r0
	bge _08062550
	cmp r1, r3
	bne _08062554
	b _08062562
	.align 2, 0
_0806253C: .4byte 0x0000D601
_08062540: .4byte sSpearookHitboxDefs+72
_08062544: .4byte 0xFFFFCF00
_08062548: .4byte 0xFFFFEE00
_0806254C: .4byte pZero2
_08062550:
	cmp r1, #0
	beq _08062562
_08062554:
	ldr r0, [r2]
	movs r1, #1
	orrs r0, r1
	str r0, [r2]
	movs r1, #0
	movs r0, #5
	b _0806257C
_08062562:
	ldr r2, [r2]
	movs r1, #4
	ands r1, r2
	cmp r1, #0
	beq _08062572
	movs r1, #0
	movs r0, #8
	b _0806257C
_08062572:
	movs r0, #0x20
	ands r2, r0
	cmp r2, #0
	beq _08062580
	movs r0, #0xa
_0806257C:
	strb r0, [r4, #0xd]
	strb r1, [r4, #0xe]
_08062580:
	pop {r4, r5, r6}
	pop {r0}
	bx r0
	.align 2, 0
