	push {r4, r5, r6, r7, lr}
	mov r7, r8
	push {r7}
	adds r5, r0, #0
	ldr r1, _080F4C28 @ =0x000064AC
	adds r0, r5, r1
	ldr r7, [r0]
	movs r1, #0
	movs r2, #0
	movs r0, #0xbc
	adds r0, r0, r7
	mov r8, r0
	mov r4, r8
	ldr r0, _080F4C2C @ =0x00000DCC
	adds r3, r5, r0
_080F4BF2:
	adds r0, r4, r1
	ldrb r0, [r0]
	cmp r0, #0xff
	beq _080F4C06
	ldrb r0, [r3, #1]
	cmp r2, r0
	beq _080F4C4C
	adds r0, r2, #1
	lsls r0, r0, #0x18
	lsrs r2, r0, #0x18
_080F4C06:
	adds r0, r1, #1
	lsls r0, r0, #0x18
	lsrs r1, r0, #0x18
	cmp r1, #3
	bls _080F4BF2
_080F4C10:
	ldr r1, _080F4C30 @ =0x00000E17
	adds r0, r5, r1
	ldrb r1, [r0]
	adds r6, r0, #0
	cmp r1, #4
	bls _080F4C1E
	b _080F4E16
_080F4C1E:
	lsls r0, r1, #2
	ldr r1, _080F4C34 @ =_080F4C38
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080F4C28: .4byte 0x000064AC
_080F4C2C: .4byte 0x00000DCC
_080F4C30: .4byte 0x00000E17
_080F4C34: .4byte _080F4C38
_080F4C38: @ jump table
	.4byte _080F4C58 @ case 0
	.4byte _080F4C7C @ case 1
	.4byte _080F4CC0 @ case 2
	.4byte _080F4D98 @ case 3
	.4byte _080F4DF2 @ case 4
_080F4C4C:
	ldr r2, _080F4C54 @ =0x00000E1B
	adds r0, r5, r2
	strb r1, [r0]
	b _080F4C10
	.align 2, 0
_080F4C54: .4byte 0x00000E1B
_080F4C58:
	ldr r0, _080F4C70 @ =0x00000DCC
	adds r3, r5, r0
	ldr r2, _080F4C74 @ =0x00000E1D
	adds r1, r5, r2
	movs r2, #0
	movs r0, #1
	strb r0, [r1]
	str r2, [r3, #0x1c]
	ldr r0, _080F4C78 @ =0x00000E1A
	adds r1, r5, r0
	movs r0, #8
	b _080F4D12
	.align 2, 0
_080F4C70: .4byte 0x00000DCC
_080F4C74: .4byte 0x00000E1D
_080F4C78: .4byte 0x00000E1A
_080F4C7C:
	ldr r1, _080F4CB4 @ =0x00000DCC
	adds r4, r5, r1
	ldr r2, _080F4CB8 @ =0x00000E1D
	adds r1, r5, r2
	movs r0, #1
	strb r0, [r1]
	ldr r0, _080F4CBC @ =0x00000E1A
	adds r1, r5, r0
	ldrb r0, [r1]
	subs r0, #1
	strb r0, [r1]
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0xff
	beq _080F4C9C
	b _080F4E16
_080F4C9C:
	adds r0, r5, #0
	movs r1, #0
	movs r2, #0
	bl CreateSquareCursor
	str r0, [r4, #0x1c]
	adds r0, #0x76
	movs r2, #0
	movs r1, #0x68
	strh r1, [r0]
	strb r2, [r4, #1]
	b _080F4D14
	.align 2, 0
_080F4CB4: .4byte 0x00000DCC
_080F4CB8: .4byte 0x00000E1D
_080F4CBC: .4byte 0x00000E1A
_080F4CC0:
	ldr r2, _080F4CEC @ =gInput
	ldrh r1, [r2, #4]
	movs r4, #1
	ands r4, r1
	cmp r4, #0
	beq _080F4D20
	adds r0, r7, #0
	bl Player_GetMaxHP
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	adds r1, r7, #0
	adds r1, #0xa4
	movs r2, #0
	ldrsh r1, [r1, r2]
	cmp r0, r1
	bne _080F4CF0
	movs r0, #4
	bl PlaySound
	b _080F4E2A
	.align 2, 0
_080F4CEC: .4byte gInput
_080F4CF0:
	ldr r1, _080F4D08 @ =0x00000E1B
	adds r0, r5, r1
	ldrb r0, [r0]
	add r0, r8
	ldrb r0, [r0]
	cmp r0, #0
	bne _080F4D0C
	movs r0, #4
	bl PlaySound
	b _080F4E16
	.align 2, 0
_080F4D08: .4byte 0x00000E1B
_080F4D0C:
	ldr r2, _080F4D1C @ =0x00000E1A
	adds r1, r5, r2
	movs r0, #0
_080F4D12:
	strb r0, [r1]
_080F4D14:
	ldrb r0, [r6]
	adds r0, #1
	strb r0, [r6]
	b _080F4E16
	.align 2, 0
_080F4D1C: .4byte 0x00000E1A
_080F4D20:
	movs r0, #2
	ands r0, r1
	cmp r0, #0
	beq _080F4D54
	movs r0, #3
	bl PlaySound
	ldr r0, _080F4D4C @ =0x00000DCC
	adds r2, r5, r0
	ldr r0, [r2, #0x1c]
	adds r0, #0x78
	movs r1, #1
	strb r1, [r0]
	str r4, [r2, #0x1c]
	ldr r2, _080F4D50 @ =0x00000E1A
	adds r1, r5, r2
	movs r0, #8
	strb r0, [r1]
	ldrb r0, [r6]
	adds r0, #2
	strb r0, [r6]
	b _080F4E16
	.align 2, 0
_080F4D4C: .4byte 0x00000DCC
_080F4D50: .4byte 0x00000E1A
_080F4D54:
	ldr r0, _080F4D94 @ =0x00000DCC
	adds r4, r5, r0
	ldrb r7, [r4, #1]
	ldrh r6, [r2, #6]
	movs r0, #0x10
	ands r0, r6
	cmp r0, #0
	beq _080F4D6E
	adds r0, r7, #1
	ldrb r1, [r4, #0xe]
	bl __modsi3
	strb r0, [r4, #1]
_080F4D6E:
	movs r0, #0x20
	ands r0, r6
	cmp r0, #0
	beq _080F4D84
	ldrb r0, [r4, #1]
	subs r0, #1
	ldrb r1, [r4, #0xe]
	adds r0, r0, r1
	bl __modsi3
	strb r0, [r4, #1]
_080F4D84:
	ldrb r4, [r4, #1]
	cmp r7, r4
	beq _080F4E16
	movs r0, #1
	bl PlaySound
	b _080F4E16
	.align 2, 0
_080F4D94: .4byte 0x00000DCC
_080F4D98:
	ldr r2, _080F4DE0 @ =0x00000E1D
	adds r1, r5, r2
	movs r0, #1
	strb r0, [r1]
	ldr r0, _080F4DE4 @ =0x00000E1A
	adds r4, r5, r0
	ldrb r0, [r4]
	subs r0, #1
	strb r0, [r4]
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0xff
	bne _080F4E16
	ldr r1, _080F4DE8 @ =0x00000E1B
	adds r0, r5, r1
	ldrb r0, [r0]
	mov r2, r8
	adds r1, r2, r0
	ldrb r0, [r1]
	cmp r0, #0
	beq _080F4DD2
	subs r0, #1
	strb r0, [r1]
	adds r0, r7, #0
	bl Player_UseSubtank
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _080F4DEC
_080F4DD2:
	adds r0, r7, #0
	bl StatusPage_SortSubtanks
	movs r0, #2
	strb r0, [r6]
	b _080F4E16
	.align 2, 0
_080F4DE0: .4byte 0x00000E1D
_080F4DE4: .4byte 0x00000E1A
_080F4DE8: .4byte 0x00000E1B
_080F4DEC:
	movs r0, #3
	strb r0, [r4]
	b _080F4E16
_080F4DF2:
	ldr r0, _080F4E34 @ =0x00000E1D
	adds r1, r5, r0
	movs r0, #1
	strb r0, [r1]
	ldr r2, _080F4E38 @ =0x00000E1A
	adds r1, r5, r2
	ldrb r0, [r1]
	subs r0, #1
	strb r0, [r1]
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0xff
	bne _080F4E16
	adds r0, r7, #0
	bl StatusPage_SortSubtanks
	movs r0, #0
	strb r0, [r5, #3]
_080F4E16:
	ldr r1, _080F4E3C @ =0x00000DCC
	adds r0, r5, r1
	ldr r1, [r0, #0x1c]
	cmp r1, #0
	beq _080F4E2A
	ldrb r0, [r0, #1]
	lsls r0, r0, #4
	adds r0, #0x44
	adds r1, #0x74
	strh r0, [r1]
_080F4E2A:
	pop {r3}
	mov r8, r3
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080F4E34: .4byte 0x00000E1D
_080F4E38: .4byte 0x00000E1A
_080F4E3C: .4byte 0x00000DCC
