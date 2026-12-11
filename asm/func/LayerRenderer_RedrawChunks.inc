	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x44
	str r0, [sp]
	str r1, [sp, #4]
	str r2, [sp, #8]
	ldr r0, [r1]
	ldr r1, [r1, #4]
	str r0, [sp, #0x10]
	str r1, [sp, #0x14]
	ldr r2, [sp, #4]
	ldr r0, [r2]
	subs r0, #0x20
	cmp r0, #0
	ble _08005A98
	str r0, [sp, #0x10]
	b _08005A9C
_08005A98:
	movs r3, #0
	str r3, [sp, #0x10]
_08005A9C:
	ldr r1, [sp, #4]
	ldr r0, [r1, #4]
	subs r0, #0x10
	cmp r0, #0
	ble _08005AAA
	str r0, [sp, #0x14]
	b _08005AAE
_08005AAA:
	movs r2, #0
	str r2, [sp, #0x14]
_08005AAE:
	ldr r0, [sp, #0x10]
	movs r1, #0xf0
	bl __divsi3
	adds r4, r0, #0
	adds r4, #4
	ldr r3, [sp]
	ldr r6, [r3, #0x14]
	adds r4, r6, r4
	ldr r5, [sp, #0x14]
	adds r0, r5, #0
	movs r1, #0xa0
	bl __divsi3
	ldrb r1, [r6]
	muls r0, r1, r0
	adds r4, r4, r0
	str r4, [sp, #0xc]
	ldr r0, [sp, #0x10]
	movs r1, #0xf0
	bl __modsi3
	adds r4, r0, #0
	lsls r4, r4, #0xc
	lsrs r4, r4, #0x10
	adds r0, r5, #0
	movs r1, #0xa0
	bl __modsi3
	lsls r0, r0, #0xc
	ldr r1, [sp, #0xc]
	ldrb r2, [r1]
	lsls r1, r2, #2
	adds r1, r1, r2
	lsls r2, r1, #4
	subs r2, r2, r1
	lsls r2, r2, #2
	ldr r1, [sp]
	ldr r3, [r1, #0x10]
	adds r2, r3, r2
	lsls r4, r4, #0x10
	asrs r4, r4, #0x10
	lsls r5, r4, #1
	adds r2, r2, r5
	asrs r0, r0, #0x10
	lsls r1, r0, #4
	subs r1, r1, r0
	lsls r1, r1, #1
	adds r7, r2, r1
	movs r2, #0
	mov r8, r2
	movs r1, #0
	str r1, [sp, #0x18]
	mov ip, r1
	str r6, [sp, #0x40]
	str r3, [sp, #0x3c]
	str r0, [sp, #0x20]
	movs r0, #0xa
	ldr r3, [sp, #0x20]
	subs r0, r0, r3
	str r0, [sp, #0x24]
	str r4, [sp, #0x28]
	str r5, [sp, #0x1c]
	movs r0, #0xf
	subs r0, r0, r4
	str r0, [sp, #0x2c]
_08005B32:
	movs r1, #0
	mov r3, r8
	lsls r3, r3, #0x10
	str r3, [sp, #0x34]
	lsls r2, r2, #0x10
	str r2, [sp, #0x38]
	asrs r2, r2, #0x10
	mov sb, r2
_08005B42:
	ldr r0, [sp, #0x34]
	lsrs r6, r0, #0x10
	lsls r1, r1, #0x10
	mov r8, r1
	mov r1, sb
	cmp r1, #0
	bne _08005B60
	lsls r0, r6, #0x10
	asrs r1, r0, #0x10
	adds r2, r0, #0
	ldr r3, [sp, #0x24]
	cmp r1, r3
	blt _08005B5E
	b _08005C6E
_08005B5E:
	b _08005B88
_08005B60:
	mov r0, sb
	cmp r0, #1
	bne _08005B7E
	lsls r0, r6, #0x10
	asrs r1, r0, #0x10
	adds r2, r0, #0
	cmp r1, #0xc
	bgt _08005C6E
	adds r0, r1, #0
	subs r0, #0xa
	ldr r1, [sp, #0x20]
	adds r0, r0, r1
	cmp r0, #9
	bgt _08005C6E
	b _08005B88
_08005B7E:
	lsls r0, r6, #0x10
	asrs r1, r0, #0x10
	adds r2, r0, #0
	cmp r1, #0xc
	bgt _08005C6E
_08005B88:
	asrs r0, r2, #0xc
	ldr r2, [sp, #0x14]
	adds r0, r2, r0
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	mov sl, r0
	ldr r3, [sp, #0x18]
	lsls r0, r3, #0x10
	lsrs r1, r0, #0x10
	mov ip, r1
	str r0, [sp, #0x30]
	mov r2, r8
	cmp r2, #0
	bne _08005BB0
	lsls r0, r1, #0x10
	asrs r0, r0, #0x10
	ldr r3, [sp, #0x2c]
	cmp r0, r3
	bge _08005C3C
	b _08005BD8
_08005BB0:
	mov r1, r8
	asrs r0, r1, #0x10
	cmp r0, #1
	bne _08005BCE
	mov r2, ip
	lsls r0, r2, #0x10
	asrs r0, r0, #0x10
	cmp r0, #0x13
	bgt _08005C3C
	subs r0, #0xf
	ldr r3, [sp, #0x28]
	adds r0, r0, r3
	cmp r0, #0xe
	bgt _08005C3C
	b _08005BD8
_08005BCE:
	mov r1, ip
	lsls r0, r1, #0x10
	asrs r0, r0, #0x10
	cmp r0, #0x13
	bgt _08005C3C
_08005BD8:
	mov r2, ip
	lsls r4, r2, #0x10
	asrs r4, r4, #0x10
	lsls r2, r4, #4
	ldr r3, [sp, #0x10]
	adds r2, r3, r2
	ldrh r0, [r7]
	lsls r0, r0, #3
	ldr r1, [sp]
	ldr r5, [r1, #0xc]
	adds r5, r5, r0
	mov r0, sl
	lsls r3, r0, #0x10
	asrs r3, r3, #0xe
	movs r0, #0xf0
	lsls r0, r0, #2
	ands r3, r0
	lsls r2, r2, #0x10
	asrs r1, r2, #0x10
	asrs r2, r2, #0x13
	movs r0, #0x1e
	ands r2, r0
	adds r3, r3, r2
	movs r0, #0x80
	lsls r0, r0, #1
	ands r1, r0
	lsls r1, r1, #0x10
	asrs r1, r1, #0x10
	lsls r1, r1, #3
	lsls r3, r3, #1
	ldr r2, [sp, #8]
	adds r3, r3, r2
	adds r1, r1, r3
	ldr r0, [r5]
	str r0, [r1]
	ldr r0, [r5, #4]
	str r0, [r1, #0x40]
	adds r7, #2
	adds r4, #1
	lsls r4, r4, #0x10
	lsrs r4, r4, #0x10
	mov ip, r4
	mov r3, r8
	cmp r3, #0
	bne _08005BB0
	lsls r0, r4, #0x10
	asrs r0, r0, #0x10
	ldr r1, [sp, #0x2c]
	cmp r0, r1
	blt _08005BD8
_08005C3C:
	mov r2, ip
	lsls r0, r2, #0x10
	asrs r0, r0, #0x10
	ldr r3, [sp, #0x30]
	asrs r1, r3, #0x10
	subs r0, r0, r1
	movs r1, #0xf
	subs r0, r1, r0
	lsls r0, r0, #1
	adds r7, r7, r0
	lsls r0, r6, #0x10
	movs r2, #0x80
	lsls r2, r2, #9
	adds r0, r0, r2
	lsrs r6, r0, #0x10
	mov r3, sb
	cmp r3, #0
	beq _08005C62
	b _08005B60
_08005C62:
	lsls r0, r6, #0x10
	asrs r1, r0, #0x10
	adds r2, r0, #0
	ldr r0, [sp, #0x24]
	cmp r1, r0
	blt _08005B88
_08005C6E:
	mov r1, ip
	str r1, [sp, #0x18]
	mov r3, r8
	asrs r0, r3, #0x10
	cmp r0, #2
	beq _08005CC4
	ldr r0, [sp, #0xc]
	adds r0, #1
	str r0, [sp, #0xc]
	mov r1, sb
	cmp r1, #0
	bne _08005CA2
	ldrb r1, [r0]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r1, r0, #4
	subs r1, r1, r0
	lsls r1, r1, #2
	ldr r3, [sp, #0x3c]
	adds r1, r3, r1
	ldr r3, [sp, #0x20]
	lsls r0, r3, #4
	subs r0, r0, r3
	lsls r0, r0, #1
	adds r7, r1, r0
	b _08005CB4
_08005CA2:
	ldr r1, [sp, #0xc]
	ldrb r0, [r1]
	lsls r1, r0, #2
	adds r1, r1, r0
	lsls r0, r1, #4
	subs r0, r0, r1
	lsls r0, r0, #2
	ldr r3, [sp, #0x3c]
	adds r7, r3, r0
_08005CB4:
	movs r0, #0x80
	lsls r0, r0, #9
	add r0, r8
	lsrs r1, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #2
	bgt _08005CC4
	b _08005B42
_08005CC4:
	ldr r0, [sp, #0x38]
	asrs r3, r0, #0x10
	cmp r3, #2
	beq _08005D02
	ldr r1, [sp, #0x40]
	ldrb r0, [r1]
	ldr r1, [sp, #0xc]
	adds r0, r1, r0
	subs r0, #2
	str r0, [sp, #0xc]
	ldrb r0, [r0]
	lsls r1, r0, #2
	adds r1, r1, r0
	lsls r0, r1, #4
	subs r0, r0, r1
	lsls r0, r0, #2
	ldr r1, [sp, #0x3c]
	adds r0, r1, r0
	ldr r1, [sp, #0x1c]
	adds r7, r0, r1
	lsrs r2, r2, #0x10
	mov r8, r2
	movs r2, #0
	str r2, [sp, #0x18]
	adds r0, r3, #1
	lsls r0, r0, #0x10
	lsrs r2, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #2
	bgt _08005D02
	b _08005B32
_08005D02:
	ldr r0, [sp, #4]
	ldr r3, [r0]
	ldr r2, _08005D30 @ =0x000001FF
	adds r0, r3, #0
	ands r0, r2
	ldr r1, [sp]
	strh r0, [r1, #8]
	ldr r0, [sp, #4]
	ldr r1, [r0, #4]
	adds r0, r1, #0
	ands r0, r2
	ldr r2, [sp]
	strh r0, [r2, #0xa]
	str r3, [r2]
	str r1, [r2, #4]
	add sp, #0x44
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08005D30: .4byte 0x000001FF
