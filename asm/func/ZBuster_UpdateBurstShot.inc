	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #4
	adds r7, r0, #0
	ldrb r0, [r7, #0xd]
	cmp r0, #0
	bne _08037D2C
	ldrb r1, [r7, #0x1e]
	lsls r1, r1, #8
	adds r0, r7, #0
	adds r0, #0x70
	ldrb r0, [r0]
	orrs r0, r1
	ldr r1, _08037C90 @ =0x00005303
	cmp r0, r1
	bne _08037C6E
	adds r0, r7, #0
	adds r0, #0x73
	ldrb r0, [r0]
	cmp r0, #3
	bne _08037C6E
	movs r1, #0xa2
	lsls r1, r1, #7
	adds r0, r7, #0
	bl Entity_SetMotion
_08037C6E:
	ldr r0, [r7, #0x54]
	ldr r1, [r7, #0x5c]
	adds r0, r0, r1
	str r0, [r7, #0x54]
	adds r0, r7, #0
	bl ZBuster_ShouldDelete
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	cmp r4, #2
	bne _08037C98
	ldr r1, _08037C94 @ =gWeaponFnTable
	ldrb r0, [r7, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	str r4, [r7, #0xc]
	b _08037E1C
	.align 2, 0
_08037C90: .4byte 0x00005303
_08037C94: .4byte gWeaponFnTable
_08037C98:
	adds r0, r7, #0
	bl ZBuster_IsBlocked
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _08037CBE
	adds r0, r7, #0
	adds r0, #0x54
	ldrb r2, [r7, #0xa]
	lsrs r2, r2, #4
	movs r1, #1
	ands r2, r1
	movs r1, #6
	bl CreatePlayerVFX
	movs r0, #0x2b
	bl PlaySound
	movs r4, #1
_08037CBE:
	adds r5, r7, #0
	adds r5, #0x8c
	cmp r4, #0
	bne _08037CE0
	ldrb r0, [r7, #0x12]
	subs r0, #1
	strb r0, [r7, #0x12]
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0xff
	beq _08037CE0
	ldr r0, [r5]
	movs r1, #4
	ands r0, r1
	cmp r0, #0
	bne _08037CE0
	b _08037E22
_08037CE0:
	ldrb r0, [r7, #0xd]
	adds r0, #1
	movs r2, #0
	strb r0, [r7, #0xd]
	str r2, [r7, #0x5c]
	ldr r3, _08037D20 @ =gRng
	ldr r1, [r3]
	ldr r0, _08037D24 @ =0x000343FD
	muls r0, r1, r0
	ldr r1, _08037D28 @ =0x00269EC3
	adds r0, r0, r1
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r3]
	lsrs r0, r0, #0x11
	strb r0, [r7, #0x12]
	strb r2, [r7, #0x13]
	ldrb r1, [r7, #0xa]
	movs r0, #0xfe
	ands r0, r1
	strb r0, [r7, #0xa]
	str r2, [r5]
	adds r0, r7, #0
	adds r0, #0x90
	str r2, [r0]
	adds r0, #4
	strb r2, [r0]
	ldrb r1, [r7, #0xa]
	movs r0, #0xfb
	ands r0, r1
	strb r0, [r7, #0xa]
	b _08037E22
	.align 2, 0
_08037D20: .4byte gRng
_08037D24: .4byte 0x000343FD
_08037D28: .4byte 0x00269EC3
_08037D2C:
	adds r0, r7, #0
	adds r0, #0xb4
	ldr r0, [r0]
	mov sl, r0
	ldrb r4, [r7, #0x12]
	ldr r3, [r7, #0x5c]
	mov r8, r3
	movs r0, #0xa7
	lsls r0, r0, #1
	bl PlaySound
	ldr r6, _08037E34 @ =gRng
	ldr r0, [r6]
	ldr r1, _08037E38 @ =0x000343FD
	adds r2, r0, #0
	muls r2, r1, r2
	ldr r3, _08037E3C @ =0x00269EC3
	adds r2, r2, r3
	lsls r2, r2, #1
	lsrs r0, r2, #1
	str r0, [r6]
	lsrs r2, r2, #0x11
	movs r0, #1
	mov sb, r0
	ands r2, r0
	ldr r5, _08037E40 @ =gSineTable
	adds r0, r4, #0
	adds r0, #0x40
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r5
	movs r1, #0
	ldrsh r0, [r0, r1]
	mov r3, r8
	muls r3, r0, r3
	asrs r3, r3, #8
	lsls r4, r4, #1
	adds r4, r4, r5
	movs r1, #0
	ldrsh r0, [r4, r1]
	mov r4, r8
	muls r4, r0, r4
	adds r0, r4, #0
	asrs r0, r0, #8
	str r0, [sp]
	mov r0, sl
	adds r1, r7, #0
	bl CreateBurstShot
	ldrb r1, [r7, #0x12]
	adds r1, #0x80
	lsls r1, r1, #0x18
	ldr r0, [r6]
	ldr r3, _08037E38 @ =0x000343FD
	adds r2, r0, #0
	muls r2, r3, r2
	ldr r4, _08037E3C @ =0x00269EC3
	adds r2, r2, r4
	lsls r2, r2, #1
	lsrs r0, r2, #1
	str r0, [r6]
	lsrs r2, r2, #0x11
	mov r0, sb
	ands r2, r0
	movs r3, #0x80
	lsls r3, r3, #0x17
	adds r0, r1, r3
	lsrs r0, r0, #0x17
	adds r0, r0, r5
	movs r4, #0
	ldrsh r0, [r0, r4]
	mov r3, r8
	muls r3, r0, r3
	asrs r3, r3, #8
	lsrs r1, r1, #0x17
	adds r1, r1, r5
	movs r4, #0
	ldrsh r0, [r1, r4]
	mov r1, r8
	muls r1, r0, r1
	adds r0, r1, #0
	asrs r0, r0, #8
	str r0, [sp]
	mov r0, sl
	adds r1, r7, #0
	bl CreateBurstShot
	ldr r0, [r7, #0x5c]
	movs r3, #0xc0
	lsls r3, r3, #1
	adds r0, r0, r3
	str r0, [r7, #0x5c]
	ldrb r2, [r7, #0x12]
	adds r2, #0x20
	ldr r0, [r6]
	ldr r4, _08037E38 @ =0x000343FD
	muls r0, r4, r0
	ldr r1, _08037E3C @ =0x00269EC3
	adds r0, r0, r1
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r6]
	lsrs r0, r0, #0x11
	movs r1, #0xf
	ands r0, r1
	adds r2, r2, r0
	strb r2, [r7, #0x12]
	ldrb r0, [r7, #0x13]
	adds r1, r0, #1
	strb r1, [r7, #0x13]
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0xf
	bls _08037E22
	ldr r1, _08037E44 @ =gWeaponFnTable
	ldrb r0, [r7, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r7, #0xc]
_08037E1C:
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r7, #0x14]
_08037E22:
	add sp, #4
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08037E34: .4byte gRng
_08037E38: .4byte 0x000343FD
_08037E3C: .4byte 0x00269EC3
_08037E40: .4byte gSineTable
_08037E44: .4byte gWeaponFnTable
