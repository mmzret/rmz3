	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x3c
	mov r8, r0
	str r1, [sp]
	str r2, [sp, #4]
	movs r0, #0
	str r0, [sp, #0x18]
	ldr r3, [r1]
	movs r2, #0x10
	adds r1, r3, #0
	ands r1, r2
	mov r7, r8
	ldr r4, [r7]
	adds r0, r4, #0
	ands r0, r2
	cmp r1, r0
	beq _08005106
	cmp r3, r4
	ble _080050F4
	movs r0, #0x88
	lsls r0, r0, #1
	adds r0, r3, r0
	str r0, [sp, #8]
	ldr r1, [sp]
	ldr r0, [r1, #4]
	adds r2, r0, #0
	subs r2, #0x10
	str r2, [sp, #0xc]
	adds r4, r0, #0
	b _0800510E
_080050F4:
	subs r3, #0x20
	str r3, [sp, #8]
	ldr r3, [sp]
	ldr r0, [r3, #4]
	adds r4, r0, #0
	subs r4, #0x10
	str r4, [sp, #0xc]
	adds r4, r0, #0
	b _0800510E
_08005106:
	movs r7, #1
	str r7, [sp, #0x18]
	ldr r0, [sp]
	ldr r4, [r0, #4]
_0800510E:
	adds r3, r4, #0
	movs r2, #0x10
	adds r1, r3, #0
	ands r1, r2
	mov r7, r8
	ldr r5, [r7, #4]
	adds r0, r5, #0
	ands r0, r2
	cmp r1, r0
	beq _08005142
	cmp r3, r5
	ble _08005134
	ldr r1, [sp]
	ldr r0, [r1]
	subs r0, #0x20
	str r0, [sp, #0x10]
	adds r3, #0xb0
	str r3, [sp, #0x14]
	b _0800514A
_08005134:
	ldr r2, [sp]
	ldr r0, [r2]
	subs r0, #0x20
	str r0, [sp, #0x10]
	subs r4, #0x10
	str r4, [sp, #0x14]
	b _0800514A
_08005142:
	movs r0, #2
	ldr r3, [sp, #0x18]
	orrs r3, r0
	str r3, [sp, #0x18]
_0800514A:
	ldr r4, [sp, #8]
	cmp r4, #0
	bge _08005154
	movs r7, #0
	str r7, [sp, #8]
_08005154:
	ldr r0, [sp, #0xc]
	cmp r0, #0
	bge _0800515E
	movs r1, #0
	str r1, [sp, #0xc]
_0800515E:
	ldr r2, [sp, #0x10]
	cmp r2, #0
	bge _08005168
	movs r3, #0
	str r3, [sp, #0x10]
_08005168:
	ldr r4, [sp, #0x14]
	cmp r4, #0
	bge _08005172
	movs r7, #0
	str r7, [sp, #0x14]
_08005172:
	movs r0, #1
	ldr r1, [sp, #0x18]
	ands r0, r1
	cmp r0, #0
	beq _0800517E
	b _0800535A
_0800517E:
	ldr r2, [sp, #8]
	mov sl, r2
	adds r0, r2, #0
	movs r1, #0xf0
	bl __divsi3
	adds r4, r0, #0
	adds r4, #4
	mov r3, r8
	ldr r6, [r3, #0x14]
	adds r4, r6, r4
	ldr r5, [sp, #0xc]
	adds r0, r5, #0
	movs r1, #0xa0
	bl __divsi3
	ldrb r1, [r6]
	muls r0, r1, r0
	adds r4, r4, r0
	mov sb, r4
	ldr r0, [sp, #8]
	movs r1, #0xf0
	bl __modsi3
	lsls r0, r0, #0xc
	lsrs r0, r0, #0x10
	str r0, [sp, #0x1c]
	adds r0, r5, #0
	movs r1, #0xa0
	bl __modsi3
	lsls r0, r0, #0xc
	ldrb r2, [r4]
	lsls r1, r2, #2
	adds r1, r1, r2
	lsls r2, r1, #4
	subs r2, r2, r1
	lsls r2, r2, #2
	mov r4, r8
	ldr r3, [r4, #0x10]
	adds r2, r3, r2
	ldr r7, [sp, #0x1c]
	lsls r1, r7, #0x10
	asrs r1, r1, #0xf
	adds r2, r2, r1
	lsrs r1, r0, #0x10
	str r1, [sp, #0x20]
	asrs r0, r0, #0x10
	lsls r1, r0, #4
	subs r1, r1, r0
	lsls r1, r1, #1
	adds r5, r2, r1
	movs r7, #0
	movs r1, #0xa
	subs r1, r1, r0
	str r6, [sp, #0x38]
	str r3, [sp, #0x34]
	cmp r7, r1
	bge _08005250
	mov r2, sp
	ldrh r3, [r2, #0xc]
	strh r3, [r2, #0x24]
	ldr r0, [sp, #8]
	asrs r4, r0, #3
	movs r0, #0x1e
	ands r4, r0
	adds r0, #0xe2
	mov r2, sl
	ands r2, r0
	lsls r2, r2, #3
	mov ip, r2
	mov r3, r8
	ldr r3, [r3, #0xc]
	mov sl, r3
	adds r6, r1, #0
_08005214:
	lsls r2, r7, #0x10
	asrs r2, r2, #0x10
	lsls r0, r2, #4
	mov r7, sp
	ldrh r7, [r7, #0x24]
	adds r0, r7, r0
	ldrh r3, [r5]
	lsls r3, r3, #3
	add r3, sl
	lsls r0, r0, #0x10
	asrs r0, r0, #0xe
	movs r1, #0xf0
	lsls r1, r1, #2
	ands r0, r1
	adds r0, r0, r4
	lsls r0, r0, #1
	ldr r1, [sp, #4]
	adds r0, r0, r1
	add r0, ip
	ldr r1, [r3]
	str r1, [r0]
	ldr r1, [r3, #4]
	str r1, [r0, #0x40]
	adds r5, #0x1e
	adds r2, #1
	lsls r2, r2, #0x10
	lsrs r7, r2, #0x10
	asrs r2, r2, #0x10
	cmp r2, r6
	blt _08005214
_08005250:
	ldr r2, [sp, #0x38]
	ldrb r0, [r2]
	add sb, r0
	mov r3, sb
	ldrb r0, [r3]
	lsls r1, r0, #2
	adds r1, r1, r0
	lsls r0, r1, #4
	subs r0, r0, r1
	lsls r0, r0, #2
	ldr r4, [sp, #0x34]
	adds r0, r4, r0
	ldr r1, [sp, #0x1c]
	lsls r2, r1, #0x10
	asrs r1, r2, #0xf
	adds r5, r0, r1
	lsls r3, r7, #0x10
	asrs r0, r3, #0x10
	str r2, [sp, #0x2c]
	cmp r0, #0xc
	bgt _080052E6
	subs r0, #0xa
	ldr r2, [sp, #0x20]
	lsls r6, r2, #0x10
	asrs r1, r6, #0x10
	adds r0, r0, r1
	cmp r0, #9
	bgt _080052E6
	mov r4, sp
	ldrh r4, [r4, #0xc]
	mov ip, r4
	ldr r7, [sp, #8]
	asrs r4, r7, #3
	movs r0, #0x1e
	ands r4, r0
	adds r0, #0xe2
	adds r1, r7, #0
	ands r0, r1
	lsls r0, r0, #3
	mov sl, r0
_080052A0:
	asrs r3, r3, #0x10
	lsls r0, r3, #4
	add r0, ip
	ldrh r1, [r5]
	lsls r1, r1, #3
	mov r7, r8
	ldr r2, [r7, #0xc]
	adds r2, r2, r1
	lsls r0, r0, #0x10
	asrs r0, r0, #0xe
	movs r1, #0xf0
	lsls r1, r1, #2
	ands r0, r1
	adds r0, r0, r4
	lsls r0, r0, #1
	ldr r1, [sp, #4]
	adds r0, r0, r1
	add r0, sl
	ldr r1, [r2]
	str r1, [r0]
	ldr r1, [r2, #4]
	str r1, [r0, #0x40]
	adds r5, #0x1e
	adds r3, #1
	lsls r3, r3, #0x10
	lsrs r7, r3, #0x10
	lsls r3, r7, #0x10
	asrs r0, r3, #0x10
	cmp r0, #0xc
	bgt _080052E6
	subs r0, #0xa
	asrs r1, r6, #0x10
	adds r0, r0, r1
	cmp r0, #9
	ble _080052A0
_080052E6:
	ldr r2, [sp, #0x38]
	ldrb r0, [r2]
	add sb, r0
	mov r3, sb
	ldrb r0, [r3]
	lsls r1, r0, #2
	adds r1, r1, r0
	lsls r0, r1, #4
	subs r0, r0, r1
	lsls r0, r0, #2
	ldr r4, [sp, #0x34]
	adds r0, r4, r0
	ldr r2, [sp, #0x2c]
	asrs r1, r2, #0xf
	adds r5, r0, r1
	lsls r2, r7, #0x10
	asrs r0, r2, #0x10
	cmp r0, #0xc
	bgt _0800535A
	mov r3, sp
	ldrh r3, [r3, #0xc]
	mov sb, r3
	ldr r7, [sp, #8]
	asrs r4, r7, #3
	movs r0, #0x1e
	ands r4, r0
	adds r0, #0xe2
	adds r1, r7, #0
	ands r0, r1
	lsls r7, r0, #3
	mov r3, r8
	ldr r6, [r3, #0xc]
_08005326:
	asrs r3, r2, #0x10
	lsls r0, r3, #4
	add r0, sb
	ldrh r2, [r5]
	lsls r2, r2, #3
	adds r2, r6, r2
	lsls r0, r0, #0x10
	asrs r0, r0, #0xe
	movs r1, #0xf0
	lsls r1, r1, #2
	ands r0, r1
	adds r0, r0, r4
	lsls r0, r0, #1
	ldr r1, [sp, #4]
	adds r0, r0, r1
	adds r0, r7, r0
	ldr r1, [r2]
	str r1, [r0]
	ldr r1, [r2, #4]
	str r1, [r0, #0x40]
	adds r5, #0x1e
	adds r3, #1
	lsls r2, r3, #0x10
	asrs r0, r2, #0x10
	cmp r0, #0xc
	ble _08005326
_0800535A:
	movs r0, #2
	ldr r2, [sp, #0x18]
	ands r2, r0
	cmp r2, #0
	beq _08005366
	b _08005554
_08005366:
	ldr r0, [sp, #0x10]
	movs r1, #0xf0
	bl __divsi3
	adds r4, r0, #0
	adds r4, #4
	mov r3, r8
	ldr r5, [r3, #0x14]
	adds r4, r5, r4
	ldr r6, [sp, #0x14]
	adds r0, r6, #0
	movs r1, #0xa0
	bl __divsi3
	ldrb r1, [r5]
	muls r0, r1, r0
	adds r4, r4, r0
	mov sb, r4
	ldr r0, [sp, #0x10]
	movs r1, #0xf0
	bl __modsi3
	lsls r0, r0, #0xc
	lsrs r0, r0, #0x10
	str r0, [sp, #0x1c]
	adds r0, r6, #0
	movs r1, #0xa0
	bl __modsi3
	lsls r0, r0, #0xc
	ldrb r2, [r4]
	lsls r1, r2, #2
	adds r1, r1, r2
	lsls r2, r1, #4
	subs r2, r2, r1
	lsls r2, r2, #2
	mov r7, r8
	ldr r4, [r7, #0x10]
	adds r2, r4, r2
	ldr r1, [sp, #0x1c]
	lsls r3, r1, #0x10
	asrs r3, r3, #0x10
	lsls r1, r3, #1
	adds r2, r2, r1
	lsrs r7, r0, #0x10
	str r7, [sp, #0x20]
	asrs r0, r0, #0x10
	lsls r1, r0, #4
	subs r1, r1, r0
	lsls r1, r1, #1
	adds r5, r2, r1
	movs r7, #0
	movs r0, #0xf
	subs r1, r0, r3
	str r4, [sp, #0x34]
	cmp r7, r1
	bge _08005436
	mov r0, sp
	ldrh r2, [r0, #0x10]
	strh r2, [r0, #0x28]
	ldr r3, [sp, #0x14]
	lsls r6, r3, #2
	movs r0, #0xf0
	lsls r0, r0, #2
	ands r6, r0
	mov r4, r8
	ldr r4, [r4, #0xc]
	mov ip, r4
	mov sl, r1
_080053F0:
	lsls r3, r7, #0x10
	asrs r3, r3, #0x10
	lsls r2, r3, #4
	mov r7, sp
	ldrh r7, [r7, #0x28]
	adds r2, r7, r2
	ldrh r4, [r5]
	lsls r4, r4, #3
	add r4, ip
	lsls r2, r2, #0x10
	asrs r1, r2, #0x13
	movs r0, #0x1e
	ands r1, r0
	adds r1, r6, r1
	movs r7, #0x80
	lsls r7, r7, #1
	lsls r0, r7, #0x10
	ands r0, r2
	asrs r0, r0, #0x10
	lsls r0, r0, #3
	lsls r1, r1, #1
	ldr r2, [sp, #4]
	adds r1, r1, r2
	adds r0, r0, r1
	ldr r1, [r4]
	str r1, [r0]
	ldr r1, [r4, #4]
	str r1, [r0, #0x40]
	adds r5, #2
	adds r3, #1
	lsls r3, r3, #0x10
	lsrs r7, r3, #0x10
	asrs r3, r3, #0x10
	cmp r3, sl
	blt _080053F0
_08005436:
	movs r3, #1
	add sb, r3
	mov r4, sb
	ldrb r1, [r4]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r1, r0, #4
	subs r1, r1, r0
	lsls r1, r1, #2
	ldr r0, [sp, #0x34]
	adds r1, r0, r1
	ldr r2, [sp, #0x20]
	lsls r3, r2, #0x10
	asrs r2, r3, #0x10
	lsls r0, r2, #4
	subs r0, r0, r2
	lsls r0, r0, #1
	adds r5, r1, r0
	lsls r4, r7, #0x10
	asrs r0, r4, #0x10
	str r3, [sp, #0x30]
	cmp r0, #0x13
	bgt _080054D6
	subs r0, #0xf
	ldr r3, [sp, #0x1c]
	lsls r3, r3, #0x10
	mov ip, r3
	asrs r1, r3, #0x10
	adds r0, r0, r1
	cmp r0, #0xe
	bgt _080054D6
	mov r7, sp
	ldrh r7, [r7, #0x10]
	mov sl, r7
	ldr r0, [sp, #0x14]
	lsls r6, r0, #2
	movs r0, #0xf0
	lsls r0, r0, #2
	ands r6, r0
_08005484:
	asrs r4, r4, #0x10
	lsls r2, r4, #4
	add r2, sl
	ldrh r0, [r5]
	lsls r0, r0, #3
	mov r1, r8
	ldr r3, [r1, #0xc]
	adds r3, r3, r0
	lsls r2, r2, #0x10
	asrs r1, r2, #0x13
	movs r0, #0x1e
	ands r1, r0
	adds r1, r6, r1
	movs r7, #0x80
	lsls r7, r7, #1
	lsls r0, r7, #0x10
	ands r0, r2
	asrs r0, r0, #0x10
	lsls r0, r0, #3
	lsls r1, r1, #1
	ldr r2, [sp, #4]
	adds r1, r1, r2
	adds r0, r0, r1
	ldr r1, [r3]
	str r1, [r0]
	ldr r1, [r3, #4]
	str r1, [r0, #0x40]
	adds r5, #2
	adds r4, #1
	lsls r4, r4, #0x10
	lsrs r7, r4, #0x10
	lsls r4, r7, #0x10
	asrs r0, r4, #0x10
	cmp r0, #0x13
	bgt _080054D6
	subs r0, #0xf
	mov r3, ip
	asrs r1, r3, #0x10
	adds r0, r0, r1
	cmp r0, #0xe
	ble _08005484
_080054D6:
	mov r4, sb
	ldrb r1, [r4, #1]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r1, r0, #4
	subs r1, r1, r0
	lsls r1, r1, #2
	ldr r0, [sp, #0x34]
	adds r1, r0, r1
	ldr r3, [sp, #0x30]
	asrs r2, r3, #0x10
	lsls r0, r2, #4
	subs r0, r0, r2
	lsls r0, r0, #1
	adds r5, r1, r0
	lsls r2, r7, #0x10
	asrs r0, r2, #0x10
	cmp r0, #0x13
	bgt _08005554
	mov r4, sp
	ldrh r4, [r4, #0x10]
	mov sb, r4
	ldr r7, [sp, #0x14]
	lsls r6, r7, #2
	movs r0, #0xf0
	lsls r0, r0, #2
	ands r6, r0
	movs r0, #0x80
	lsls r0, r0, #1
	mov sl, r0
	mov r1, r8
	ldr r1, [r1, #0xc]
	mov ip, r1
_08005518:
	asrs r4, r2, #0x10
	lsls r2, r4, #4
	add r2, sb
	ldrh r3, [r5]
	lsls r3, r3, #3
	add r3, ip
	lsls r2, r2, #0x10
	asrs r1, r2, #0x13
	movs r0, #0x1e
	ands r1, r0
	adds r1, r6, r1
	mov r7, sl
	lsls r0, r7, #0x10
	ands r0, r2
	asrs r0, r0, #0x10
	lsls r0, r0, #3
	lsls r1, r1, #1
	ldr r2, [sp, #4]
	adds r1, r1, r2
	adds r0, r0, r1
	ldr r1, [r3]
	str r1, [r0]
	ldr r1, [r3, #4]
	str r1, [r0, #0x40]
	adds r5, #2
	adds r4, #1
	lsls r2, r4, #0x10
	asrs r0, r2, #0x10
	cmp r0, #0x13
	ble _08005518
_08005554:
	ldr r4, [sp]
	ldr r3, [r4]
	ldr r2, _08005580 @ =0x000001FF
	adds r0, r3, #0
	ands r0, r2
	mov r7, r8
	strh r0, [r7, #8]
	ldr r1, [r4, #4]
	adds r0, r1, #0
	ands r0, r2
	strh r0, [r7, #0xa]
	str r3, [r7]
	str r1, [r7, #4]
	add sp, #0x3c
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08005580: .4byte 0x000001FF
