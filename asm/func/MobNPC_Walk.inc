	push {r4, r5, lr}
	adds r4, r0, #0
	ldrb r0, [r4, #0xe]
	cmp r0, #0
	bne _080D9656
	adds r0, r4, #0
	adds r0, #0xc0
	ldrh r1, [r0]
	adds r0, r4, #0
	bl Entity_SetMotion
	ldrb r1, [r4, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _080D9622
	adds r1, r4, #0
	adds r1, #0xbc
	movs r2, #0
	ldrsh r0, [r1, r2]
	b _080D962C
_080D9622:
	adds r1, r4, #0
	adds r1, #0xbc
	movs r2, #0
	ldrsh r0, [r1, r2]
	rsbs r0, r0, #0
_080D962C:
	str r0, [r4, #0x5c]
	movs r0, #0
	ldrsh r2, [r1, r0]
	asrs r2, r2, #2
	ldr r3, _080D96A0 @ =gRng
	ldr r1, [r3]
	ldr r0, _080D96A4 @ =0x000343FD
	muls r0, r1, r0
	ldr r1, _080D96A8 @ =0x00269EC3
	adds r0, r0, r1
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r3]
	lsrs r0, r0, #0x11
	movs r1, #0x3f
	ands r0, r1
	adds r2, r2, r0
	strb r2, [r4, #0x12]
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_080D9656:
	adds r0, r4, #0
	bl Entity_UpdateMotion
	ldrb r1, [r4, #0xa]
	movs r0, #0x10
	ands r0, r1
	lsls r0, r0, #0x18
	lsrs r5, r0, #0x18
	cmp r5, #0
	beq _080D96AC
	ldr r0, [r4, #0x54]
	movs r2, #0xa0
	lsls r2, r2, #4
	adds r0, r0, r2
	ldr r1, [r4, #0x58]
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080D9694
	adds r1, r4, #0
	adds r1, #0xb4
	adds r0, r4, #0
	adds r0, #0xb8
	ldrb r0, [r0]
	lsls r0, r0, #8
	ldr r1, [r1]
	adds r1, r1, r0
	ldr r2, [r4, #0x54]
	cmp r2, r1
	ble _080D96E0
_080D9694:
	movs r1, #0
	movs r0, #2
	strb r0, [r4, #0xd]
	strb r1, [r4, #0xe]
	b _080D972C
	.align 2, 0
_080D96A0: .4byte gRng
_080D96A4: .4byte 0x000343FD
_080D96A8: .4byte 0x00269EC3
_080D96AC:
	ldr r0, [r4, #0x54]
	ldr r1, _080D96DC @ =0xFFFFF600
	adds r0, r0, r1
	ldr r1, [r4, #0x58]
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080D96D4
	adds r1, r4, #0
	adds r1, #0xb4
	adds r0, r4, #0
	adds r0, #0xb8
	ldrb r0, [r0]
	lsls r0, r0, #8
	ldr r1, [r1]
	subs r1, r1, r0
	ldr r2, [r4, #0x54]
	cmp r2, r1
	bge _080D96E0
_080D96D4:
	movs r0, #2
	strb r0, [r4, #0xd]
	strb r5, [r4, #0xe]
	b _080D972C
	.align 2, 0
_080D96DC: .4byte 0xFFFFF600
_080D96E0:
	ldrb r0, [r4, #0x12]
	subs r0, #1
	strb r0, [r4, #0x12]
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0xff
	bne _080D9726
	ldr r2, _080D9710 @ =gRng
	ldr r1, [r2]
	ldr r0, _080D9714 @ =0x000343FD
	muls r0, r1, r0
	ldr r1, _080D9718 @ =0x00269EC3
	adds r0, r0, r1
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r2]
	lsrs r0, r0, #0x11
	movs r1, #1
	ands r0, r1
	cmp r0, #0
	beq _080D971C
	movs r0, #0
	b _080D971E
	.align 2, 0
_080D9710: .4byte gRng
_080D9714: .4byte 0x000343FD
_080D9718: .4byte 0x00269EC3
_080D971C:
	movs r0, #2
_080D971E:
	strb r0, [r4, #0xd]
	movs r0, #0
	strb r0, [r4, #0xe]
	b _080D972C
_080D9726:
	ldr r0, [r4, #0x5c]
	adds r0, r2, r0
	str r0, [r4, #0x54]
_080D972C:
	pop {r4, r5}
	pop {r0}
	bx r0
