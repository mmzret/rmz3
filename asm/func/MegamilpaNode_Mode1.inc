	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #8
	adds r5, r0, #0
	adds r0, #0xb4
	ldr r6, [r0]
	ldrb r0, [r5, #0xe]
	cmp r0, #1
	beq _080659DE
	cmp r0, #1
	bgt _080659AA
	cmp r0, #0
	beq _080659B6
	b _08065CA8
_080659AA:
	cmp r0, #2
	beq _08065A00
	cmp r0, #3
	bne _080659B4
	b _08065B0A
_080659B4:
	b _08065CA8
_080659B6:
	adds r0, r5, #0
	adds r0, #0x74
	ldr r1, _080659F4 @ =gMegamilpaNodeHitbox+(24*1)
	bl Hitbox_SetDefs
	ldrb r1, [r5, #0xa]
	movs r0, #0xfe
	ands r0, r1
	strb r0, [r5, #0xa]
	adds r0, r5, #0
	adds r0, #0xb8
	ldrb r1, [r0]
	lsls r0, r1, #4
	adds r0, r0, r1
	adds r1, r5, #0
	adds r1, #0xba
	strh r0, [r1]
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
_080659DE:
	adds r1, r5, #0
	adds r1, #0xba
	ldrh r2, [r1]
	movs r3, #0
	ldrsh r0, [r1, r3]
	cmp r0, #0
	beq _080659F8
	subs r0, r2, #1
	strh r0, [r1]
	b _08065CA8
	.align 2, 0
_080659F4: .4byte gMegamilpaNodeHitbox+(24*1)
_080659F8:
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
	b _08065CA8
_08065A00:
	adds r0, r5, #0
	adds r0, #0x74
	ldr r1, _08065A34 @ =gMegamilpaNodeHitbox
	bl Hitbox_SetDefs
	movs r0, #0
	strb r0, [r5, #0x12]
	ldrb r1, [r5, #0xa]
	movs r0, #1
	movs r7, #0
	adds r3, r1, #0
	orrs r3, r0
	strb r3, [r5, #0xa]
	adds r0, r5, #0
	adds r0, #0xb8
	ldrb r0, [r0]
	cmp r0, #0
	bne _08065A7A
	adds r0, r6, #0
	adds r0, #0xbe
	ldrb r2, [r0]
	cmp r2, #0
	beq _08065A38
	movs r0, #0x10
	orrs r3, r0
	b _08065A3C
	.align 2, 0
_08065A34: .4byte gMegamilpaNodeHitbox
_08065A38:
	movs r0, #0xef
	ands r3, r0
_08065A3C:
	strb r3, [r5, #0xa]
	movs r1, #1
	ands r1, r2
	adds r0, r5, #0
	adds r0, #0x4c
	strb r1, [r0]
	adds r3, r5, #0
	adds r3, #0x4a
	lsls r1, r1, #4
	ldrb r2, [r3]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
	adds r0, r6, #0
	adds r0, #0xbf
	ldrb r2, [r0]
	cmp r2, #0
	beq _08065A6C
	ldrb r0, [r5, #0xa]
	movs r1, #0x20
	orrs r0, r1
	b _08065A72
_08065A6C:
	ldrb r1, [r5, #0xa]
	movs r0, #0xdf
	ands r0, r1
_08065A72:
	strb r0, [r5, #0xa]
	movs r0, #1
	ands r0, r2
	b _08065AD6
_08065A7A:
	adds r0, r6, #0
	adds r0, #0xbe
	adds r2, r6, #0
	adds r2, #0xbf
	ldrb r1, [r0]
	ldrb r0, [r2]
	adds r4, r0, #0
	eors r4, r1
	mov r8, r2
	cmp r4, #0
	beq _08065A96
	movs r0, #0x10
	orrs r3, r0
	b _08065A9A
_08065A96:
	movs r0, #0xef
	ands r3, r0
_08065A9A:
	strb r3, [r5, #0xa]
	movs r1, #1
	ands r1, r4
	adds r0, r5, #0
	adds r0, #0x4c
	strb r1, [r0]
	adds r2, r5, #0
	adds r2, #0x4a
	lsls r1, r1, #4
	ldrb r3, [r2]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r3
	orrs r0, r1
	strb r0, [r2]
	mov r7, r8
	ldrb r4, [r7]
	adds r3, r2, #0
	cmp r4, #0
	beq _08065ACA
	ldrb r0, [r5, #0xa]
	movs r1, #0x20
	orrs r0, r1
	b _08065AD0
_08065ACA:
	ldrb r1, [r5, #0xa]
	movs r0, #0xdf
	ands r0, r1
_08065AD0:
	strb r0, [r5, #0xa]
	movs r0, #1
	ands r0, r4
_08065AD6:
	adds r1, r5, #0
	adds r1, #0x4d
	strb r0, [r1]
	lsls r0, r0, #5
	ldrb r2, [r3]
	movs r1, #0x21
	rsbs r1, r1, #0
	ands r1, r2
	orrs r1, r0
	strb r1, [r3]
	movs r2, #0xc0
	str r2, [r5, #0x5c]
	adds r3, r6, #0
	adds r3, #0xbe
	ldrb r1, [r3]
	lsls r1, r1, #1
	movs r0, #1
	subs r0, r0, r1
	muls r0, r2, r0
	str r0, [r5, #0x5c]
	ldrb r0, [r3]
	lsls r0, r0, #0xf
	str r0, [r5, #0x60]
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
_08065B0A:
	ldr r3, _08065B84 @ =gSineTable
	ldr r4, [r5, #0x60]
	asrs r2, r4, #8
	adds r0, r2, #0
	adds r0, #0x40
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r3
	movs r7, #0
	ldrsh r1, [r0, r7]
	lsls r0, r1, #3
	adds r0, r0, r1
	lsls r0, r0, #3
	str r0, [r5, #0x54]
	adds r1, r6, #0
	adds r1, #0xb4
	ldr r1, [r1]
	adds r0, r0, r1
	str r0, [r5, #0x54]
	lsls r2, r2, #0x18
	lsrs r2, r2, #0x17
	adds r2, r2, r3
	movs r0, #0
	ldrsh r1, [r2, r0]
	rsbs r1, r1, #0
	lsls r0, r1, #3
	adds r0, r0, r1
	lsls r0, r0, #3
	str r0, [r5, #0x58]
	adds r1, r6, #0
	adds r1, #0xb8
	ldr r1, [r1]
	adds r0, r0, r1
	str r0, [r5, #0x58]
	ldrb r0, [r5, #0x12]
	movs r1, #0xb8
	adds r1, r1, r5
	mov sb, r1
	adds r7, r6, #0
	adds r7, #0xbe
	mov ip, r3
	cmp r0, #0
	bne _08065C1E
	ldr r1, _08065B88 @ =0x00000BA3
	mov r2, sb
	ldrb r0, [r2]
	muls r1, r0, r1
	ldr r3, _08065B8C @ =0x00000666
	adds r1, r1, r3
	ldrb r0, [r7]
	cmp r0, #0
	beq _08065B78
	movs r0, #0x80
	lsls r0, r0, #8
	subs r1, r0, r1
_08065B78:
	ldrb r0, [r7]
	cmp r4, r1
	ble _08065B90
	cmp r0, #1
	bne _08065B98
	b _08065B94
	.align 2, 0
_08065B84: .4byte gSineTable
_08065B88: .4byte 0x00000BA3
_08065B8C: .4byte 0x00000666
_08065B90:
	cmp r0, #0
	bne _08065B98
_08065B94:
	cmp r4, r1
	bne _08065C1E
_08065B98:
	movs r0, #1
	strb r0, [r5, #0x12]
	ldr r0, [r5, #0x60]
	asrs r4, r0, #8
	movs r1, #0x80
	subs r4, r1, r4
	lsls r0, r4, #2
	adds r4, r0, r4
	adds r0, r4, #0
	cmp r4, #0
	bge _08065BB0
	adds r0, #0x7f
_08065BB0:
	asrs r4, r0, #7
	lsls r4, r4, #5
	subs r3, r1, r4
	movs r0, #0xbf
	adds r0, r0, r6
	mov r8, r0
	ldrb r0, [r0]
	cmp r0, #0
	beq _08065BC4
	adds r3, #0x80
_08065BC4:
	ldr r1, [r5, #0x54]
	str r1, [sp]
	adds r0, r3, #0
	adds r0, #0x40
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	add r0, ip
	movs r2, #0
	ldrsh r1, [r0, r2]
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r0, r0, #2
	ldr r1, [r5, #0x54]
	adds r0, r0, r1
	str r0, [sp]
	ldr r2, [r5, #0x58]
	str r2, [sp, #4]
	lsls r0, r3, #0x18
	lsrs r0, r0, #0x17
	add r0, ip
	movs r3, #0
	ldrsh r1, [r0, r3]
	rsbs r1, r1, #0
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r0, r0, #2
	adds r0, r0, r2
	str r0, [sp, #4]
	movs r0, #0x2c
	bl PlaySound
	mov r1, r8
	ldrb r0, [r1]
	ldr r1, _08065C40 @ =0xFFFFFE00
	cmp r0, #0
	beq _08065C10
	movs r1, #0x80
	lsls r1, r1, #2
_08065C10:
	adds r2, r4, #0
	subs r2, #0x80
	lsls r2, r2, #0x18
	lsrs r2, r2, #0x18
	mov r0, sp
	bl CreateLemon
_08065C1E:
	ldr r0, [r5, #0x60]
	ldr r1, [r5, #0x5c]
	adds r2, r0, r1
	str r2, [r5, #0x60]
	movs r1, #0xfe
	lsls r1, r1, #7
	ldrb r0, [r7]
	cmp r0, #0
	beq _08065C34
	movs r1, #0x80
	lsls r1, r1, #1
_08065C34:
	ldrb r0, [r7]
	cmp r2, r1
	ble _08065C44
	cmp r0, #1
	bne _08065C4E
	b _08065C48
	.align 2, 0
_08065C40: .4byte 0xFFFFFE00
_08065C44:
	cmp r0, #0
	bne _08065C4E
_08065C48:
	ldr r0, [r5, #0x60]
	cmp r0, r1
	bne _08065C56
_08065C4E:
	str r1, [r5, #0x60]
	movs r0, #0
	strb r0, [r5, #0xd]
	strb r0, [r5, #0xe]
_08065C56:
	ldr r0, [r5, #0x60]
	asrs r4, r0, #8
	ldrb r2, [r7]
	movs r0, #0
	mov r7, sb
	ldrb r3, [r7]
	cmp r3, #0
	bne _08065C72
	adds r0, r6, #0
	adds r0, #0xbf
	ldrb r1, [r0]
	rsbs r0, r1, #0
	orrs r0, r1
	lsrs r0, r0, #0x1f
_08065C72:
	cmp r2, r0
	beq _08065C7A
	movs r0, #0x80
	subs r4, r0, r4
_08065C7A:
	lsls r0, r4, #2
	adds r4, r0, r4
	adds r0, r4, #0
	cmp r4, #0
	bge _08065C86
	adds r0, #0x7f
_08065C86:
	asrs r4, r0, #7
	cmp r4, #4
	ble _08065C8E
	movs r4, #4
_08065C8E:
	cmp r3, #0
	bne _08065C94
	adds r4, #5
_08065C94:
	ldr r0, _08065CB8 @ =sMegamilpaNodeMotions
	lsls r1, r4, #1
	adds r1, r1, r0
	ldrh r1, [r1]
	adds r0, r5, #0
	bl Entity_SetMotion
	adds r0, r5, #0
	bl FUN_0801779c
_08065CA8:
	add sp, #8
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08065CB8: .4byte sMegamilpaNodeMotions
