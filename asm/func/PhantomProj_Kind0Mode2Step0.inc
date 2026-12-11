	push {r4, r5, r6, r7, lr}
	adds r6, r0, #0
	ldrb r1, [r6, #0xa]
	movs r0, #4
	movs r7, #0
	movs r5, #0
	orrs r0, r1
	strb r0, [r6, #0xa]
	adds r4, r6, #0
	adds r4, #0x74
	ldr r1, _080AF570 @ =sPhantomProjHitboxDefs+(24*2)
	adds r2, r6, #0
	adds r2, #0x54
	adds r0, r4, #0
	movs r3, #0
	bl Hitbox_InitBody
	str r6, [r4, #0x2c]
	str r5, [r4, #0x24]
	movs r4, #1
	strb r4, [r6, #0xe]
	movs r1, #0x86
	lsls r1, r1, #8
	adds r0, r6, #0
	bl Entity_SetMotion
	ldr r0, [r6, #0x28]
	ldr r5, [r0, #0x54]
	ldr r1, [r0, #0x58]
	mov ip, r1
	ldrb r0, [r0, #0xa]
	lsrs r3, r0, #4
	ands r3, r4
	movs r1, #0
	cmp r3, #0
	bne _080AF562
	movs r1, #1
_080AF562:
	adds r2, r1, #0
	cmp r2, #0
	beq _080AF574
	ldrb r0, [r6, #0xa]
	movs r1, #0x10
	orrs r0, r1
	b _080AF57A
	.align 2, 0
_080AF570: .4byte sPhantomProjHitboxDefs+(24*2)
_080AF574:
	ldrb r1, [r6, #0xa]
	movs r0, #0xef
	ands r0, r1
_080AF57A:
	strb r0, [r6, #0xa]
	adds r1, r2, #0
	adds r0, r6, #0
	adds r0, #0x4c
	strb r1, [r0]
	adds r4, r6, #0
	adds r4, #0x4a
	lsls r1, r1, #4
	ldrb r2, [r4]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r4]
	movs r0, #1
	rsbs r0, r0, #0
	cmp r3, #0
	beq _080AF5A0
	movs r0, #1
_080AF5A0:
	adds r3, r0, #0
	lsls r0, r3, #5
	adds r0, r0, r3
	lsls r0, r0, #8
	adds r0, r5, r0
	str r0, [r6, #0x54]
	ldr r0, _080AF5C8 @ =0xFFFFF200
	add r0, ip
	str r0, [r6, #0x58]
	lsls r0, r3, #0xa
	str r0, [r6, #0x5c]
	movs r0, #0
	str r0, [r6, #0x60]
	lsls r0, r3, #6
	rsbs r0, r0, #0
	str r0, [r6, #0x64]
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080AF5C8: .4byte 0xFFFFF200
