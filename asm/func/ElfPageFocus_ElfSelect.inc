	push {r4, r5, r6, r7, lr}
	mov r7, r8
	push {r7}
	adds r6, r0, #0
	ldr r1, _080F6D38 @ =0x000064AC
	adds r0, r6, r1
	ldr r7, [r0]
	ldr r0, _080F6D3C @ =0x00000E17
	adds r4, r6, r0
	ldrb r0, [r4]
	cmp r0, #0
	bne _080F6CFA
	movs r0, #0x4f
	movs r1, #0
	bl StartPaletteAnimation
	movs r0, #0x4f
	bl StepPaletteAnimation
	movs r0, #0x4f
	bl RemovePaletteAnimation
	ldrb r0, [r4]
	adds r0, #1
	strb r0, [r4]
_080F6CFA:
	ldr r1, _080F6D40 @ =0x00000DFC
	adds r3, r6, r1
	ldrb r5, [r3, #0xd]
	lsls r1, r5, #0x18
	lsrs r0, r1, #0x18
	cmp r0, #0x90
	bhi _080F6D1A
	lsrs r0, r1, #0x1c
	ldr r2, _080F6D44 @ =gWindowRegBuffer
	lsls r0, r0, #0xc
	movs r1, #0x90
	orrs r0, r1
	strh r0, [r2, #8]
	adds r0, r5, #0
	adds r0, #8
	strb r0, [r3, #0xd]
_080F6D1A:
	ldrb r0, [r3, #6]
	mov r8, r0
	ldrb r0, [r4]
	cmp r0, #1
	bhi _080F6D26
	b _080F6E94
_080F6D26:
	adds r1, r0, #0
	cmp r1, #3
	beq _080F6DBA
	cmp r1, #3
	bgt _080F6D48
	cmp r1, #2
	beq _080F6D64
	b _080F6E94
	.align 2, 0
_080F6D38: .4byte 0x000064AC
_080F6D3C: .4byte 0x00000E17
_080F6D40: .4byte 0x00000DFC
_080F6D44: .4byte gWindowRegBuffer
_080F6D48:
	cmp r1, #5
	ble _080F6D4E
	b _080F6E94
_080F6D4E:
	ldr r0, _080F6D60 @ =gInput
	ldrh r0, [r0, #4]
	cmp r0, #0
	bne _080F6D58
	b _080F6E94
_080F6D58:
	movs r0, #1
	strb r0, [r4]
	b _080F6E94
	.align 2, 0
_080F6D60: .4byte gInput
_080F6D64:
	ldr r0, _080F6D74 @ =gInput
	ldrh r2, [r0, #4]
	ands r1, r2
	cmp r1, #0
	beq _080F6D78
	movs r0, #1
	strb r0, [r4]
	b _080F702C
	.align 2, 0
_080F6D74: .4byte gInput
_080F6D78:
	movs r5, #1
	movs r1, #1
	ands r1, r2
	cmp r1, #0
	beq _080F6D92
	ldrb r0, [r3, #0xe]
	cmp r0, #0
	beq _080F6D8C
	strb r5, [r4]
	b _080F702C
_080F6D8C:
	movs r0, #3
	strb r0, [r4]
	b _080F70CA
_080F6D92:
	ldrb r4, [r3, #0xe]
	ldrh r2, [r0, #6]
	movs r0, #0x20
	ands r0, r2
	cmp r0, #0
	beq _080F6DA0
	strb r1, [r3, #0xe]
_080F6DA0:
	movs r0, #0x10
	ands r0, r2
	cmp r0, #0
	beq _080F6DAA
	strb r5, [r3, #0xe]
_080F6DAA:
	ldrb r3, [r3, #0xe]
	cmp r4, r3
	bne _080F6DB2
	b _080F70CA
_080F6DB2:
	movs r0, #1
	bl PlaySound
	b _080F70CA
_080F6DBA:
	ldrb r0, [r3, #9]
	adds r0, r3, r0
	ldrb r4, [r0]
	ldr r1, _080F6DF0 @ =gElfBreedInfo
	lsls r0, r4, #2
	adds r5, r0, r1
	ldrb r1, [r5]
	lsls r1, r1, #0x1d
	ldr r0, _080F6DF4 @ =gElfFlags
	ldr r0, [r0]
	adds r0, r0, r4
	ldr r0, [r0]
	lsls r2, r0, #0x1b
	lsrs r1, r1, #0x1d
	lsrs r0, r2, #0x1e
	cmp r1, r0
	beq _080F6DFC
	ldr r3, _080F6DF8 @ =gElfEcCosts
	adds r1, r0, #0
	adds r1, #1
	ldrb r2, [r5, #3]
	lsls r0, r2, #1
	adds r0, r0, r2
	adds r0, r0, r1
	lsls r0, r0, #1
	adds r0, r0, r3
	b _080F6E08
	.align 2, 0
_080F6DF0: .4byte gElfBreedInfo
_080F6DF4: .4byte gElfFlags
_080F6DF8: .4byte gElfEcCosts
_080F6DFC:
	ldr r2, _080F6E4C @ =gElfEcCosts
	ldrb r1, [r5, #3]
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r0, r0, #1
	adds r0, r0, r2
_080F6E08:
	ldrh r2, [r0]
	adds r1, r7, #0
	adds r1, #0xb4
	ldrh r0, [r1, #6]
	subs r0, r0, r2
	strh r0, [r1, #6]
	movs r0, #0x28
	bl PlaySound
	ldr r1, _080F6E50 @ =gElfBreedInfo
	lsls r0, r4, #2
	adds r0, r0, r1
	ldrb r5, [r0]
	lsls r1, r5, #0x1d
	ldr r0, _080F6E54 @ =gElfFlags
	ldr r0, [r0]
	adds r3, r0, r4
	ldr r0, [r3]
	lsls r2, r0, #0x1b
	lsrs r1, r1, #0x1d
	lsrs r0, r2, #0x1e
	cmp r1, r0
	beq _080F6E58
	adds r1, r0, #0
	adds r1, #1
	movs r0, #3
	ands r1, r0
	lsls r1, r1, #3
	ldrb r2, [r3]
	movs r0, #0x19
	rsbs r0, r0, #0
	ands r0, r2
	b _080F6E7A
	.align 2, 0
_080F6E4C: .4byte gElfEcCosts
_080F6E50: .4byte gElfBreedInfo
_080F6E54: .4byte gElfFlags
_080F6E58:
	lsls r0, r5, #0x1a
	lsrs r0, r0, #0x1d
	cmp r0, #1
	bne _080F6E76
	ldrb r1, [r3]
	movs r0, #4
	ands r0, r1
	cmp r0, #0
	beq _080F6E72
	movs r0, #5
	rsbs r0, r0, #0
	ands r0, r1
	b _080F6E7C
_080F6E72:
	movs r0, #4
	b _080F6E7A
_080F6E76:
	ldrb r0, [r3]
	movs r1, #4
_080F6E7A:
	orrs r0, r1
_080F6E7C:
	strb r0, [r3]
	adds r0, r6, #0
	bl ElfPage_BuildList
	ldr r0, _080F6E90 @ =0x00000E17
	adds r1, r6, r0
	movs r0, #1
	strb r0, [r1]
	b _080F70CA
	.align 2, 0
_080F6E90: .4byte 0x00000E17
_080F6E94:
	ldr r5, _080F6EC4 @ =gInput
	ldrh r1, [r5, #4]
	movs r4, #1
	adds r3, r4, #0
	ands r3, r1
	cmp r3, #0
	bne _080F6EA4
	b _080F6FFC
_080F6EA4:
	ldr r0, _080F6EC8 @ =0x00000DFC
	adds r1, r6, r0
	ldrb r0, [r1, #9]
	adds r0, r1, r0
	ldrb r4, [r0]
	cmp r4, #0xff
	bne _080F6EB4
	b _080F6FF4
_080F6EB4:
	ldrb r0, [r1, #7]
	cmp r0, #1
	beq _080F6EF0
	cmp r0, #1
	bgt _080F6ECC
	cmp r0, #0
	beq _080F6ED6
	b _080F6FD8
	.align 2, 0
_080F6EC4: .4byte gInput
_080F6EC8: .4byte 0x00000DFC
_080F6ECC:
	cmp r0, #2
	beq _080F6F0C
	cmp r0, #3
	beq _080F6F30
	b _080F6FD8
_080F6ED6:
	adds r1, r7, #0
	adds r1, #0xb4
	ldrb r2, [r1]
	cmp r2, r4
	bne _080F6EE4
	movs r0, #0xff
	b _080F6FD6
_080F6EE4:
	ldrb r0, [r1, #1]
	cmp r0, r4
	bne _080F6EEC
	strb r2, [r1, #1]
_080F6EEC:
	strb r4, [r1]
	b _080F6FD8
_080F6EF0:
	adds r1, r7, #0
	adds r1, #0xb4
	ldrb r2, [r1, #1]
	cmp r2, r4
	bne _080F6F00
	movs r0, #0xff
	strb r0, [r1, #1]
	b _080F6FD8
_080F6F00:
	ldrb r0, [r1]
	cmp r0, r4
	bne _080F6F08
	strb r2, [r1]
_080F6F08:
	strb r4, [r1, #1]
	b _080F6FD8
_080F6F0C:
	movs r0, #0x23
	bl PlaySound
	ldr r1, _080F6F28 @ =0x00000121
	adds r0, r7, r1
	strb r4, [r0]
	ldr r1, _080F6F2C @ =0x00000E1C
	adds r0, r6, r1
	strb r4, [r0]
	movs r0, #3
	strb r0, [r6, #1]
	strb r0, [r6, #2]
	b _080F70CA
	.align 2, 0
_080F6F28: .4byte 0x00000121
_080F6F2C: .4byte 0x00000E1C
_080F6F30:
	ldr r1, _080F6F60 @ =gElfBreedInfo
	lsls r0, r4, #2
	adds r5, r0, r1
	ldrb r1, [r5]
	lsls r1, r1, #0x1d
	ldr r0, _080F6F64 @ =gElfFlags
	ldr r0, [r0]
	adds r0, r0, r4
	ldr r0, [r0]
	lsls r2, r0, #0x1b
	lsrs r1, r1, #0x1d
	lsrs r0, r2, #0x1e
	cmp r1, r0
	beq _080F6F6C
	ldr r3, _080F6F68 @ =gElfEcCosts
	adds r1, r0, #0
	adds r1, #1
	ldrb r2, [r5, #3]
	lsls r0, r2, #1
	adds r0, r0, r2
	adds r0, r0, r1
	lsls r0, r0, #1
	adds r0, r0, r3
	b _080F6F78
	.align 2, 0
_080F6F60: .4byte gElfBreedInfo
_080F6F64: .4byte gElfFlags
_080F6F68: .4byte gElfEcCosts
_080F6F6C:
	ldr r2, _080F6F9C @ =gElfEcCosts
	ldrb r1, [r5, #3]
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r0, r0, #1
	adds r0, r0, r2
_080F6F78:
	ldrh r2, [r0]
	adds r1, r7, #0
	adds r1, #0xb4
	ldrb r0, [r1]
	cmp r0, r4
	beq _080F6F8A
	ldrb r0, [r1, #1]
	cmp r0, r4
	bne _080F6FA4
_080F6F8A:
	movs r0, #4
	bl PlaySound
	ldr r0, _080F6FA0 @ =0x00000E17
	adds r1, r6, r0
	movs r0, #5
	strb r0, [r1]
	b _080F70CA
	.align 2, 0
_080F6F9C: .4byte gElfEcCosts
_080F6FA0: .4byte 0x00000E17
_080F6FA4:
	ldrh r0, [r1, #6]
	cmp r0, r2
	bhs _080F6FC0
	movs r0, #4
	bl PlaySound
	ldr r0, _080F6FBC @ =0x00000E17
	adds r1, r6, r0
	movs r0, #4
	strb r0, [r1]
	b _080F70CA
	.align 2, 0
_080F6FBC: .4byte 0x00000E17
_080F6FC0:
	adds r0, r6, #0
	movs r1, #5
	bl CreateTriangleCursor
	ldr r0, _080F6FEC @ =0x00000DFC
	adds r1, r6, r0
	movs r0, #0
	strb r0, [r1, #0xe]
	ldr r0, _080F6FF0 @ =0x00000E17
	adds r1, r6, r0
	movs r0, #2
_080F6FD6:
	strb r0, [r1]
_080F6FD8:
	ldr r1, _080F6FEC @ =0x00000DFC
	adds r0, r6, r1
	ldrb r0, [r0, #7]
	cmp r0, #3
	bhi _080F70CA
	movs r0, #2
	bl PlaySound
	b _080F70CA
	.align 2, 0
_080F6FEC: .4byte 0x00000DFC
_080F6FF0: .4byte 0x00000E17
_080F6FF4:
	movs r0, #4
	bl PlaySound
	b _080F70CA
_080F6FFC:
	movs r0, #2
	ands r0, r1
	cmp r0, #0
	bne _080F7022
	ldr r0, _080F7034 @ =0x00000DFC
	adds r2, r6, r0
	ldrb r1, [r2, #0xf]
	adds r0, r4, #0
	ands r0, r1
	cmp r0, #0
	bne _080F703C
	ldrb r0, [r2, #9]
	cmp r0, #0
	bne _080F703C
	ldrh r1, [r5, #6]
	movs r0, #0x40
	ands r0, r1
	cmp r0, #0
	beq _080F706E
_080F7022:
	movs r0, #2
	strb r0, [r6, #3]
	ldr r1, _080F7038 @ =0x00000E17
	adds r0, r6, r1
	strb r3, [r0]
_080F702C:
	movs r0, #3
	bl PlaySound
	b _080F70CA
	.align 2, 0
_080F7034: .4byte 0x00000DFC
_080F7038: .4byte 0x00000E17
_080F703C:
	ldr r0, _080F7060 @ =gInput
	ldrh r1, [r0, #6]
	movs r0, #0x40
	ands r0, r1
	cmp r0, #0
	beq _080F706E
	ldr r0, _080F7064 @ =0x00000DFC
	adds r1, r6, r0
	ldrb r0, [r1, #6]
	subs r0, #1
	strb r0, [r1, #6]
	ldrb r0, [r1, #9]
	cmp r0, #0
	beq _080F7068
	subs r0, #1
	strb r0, [r1, #9]
	b _080F706E
	.align 2, 0
_080F7060: .4byte gInput
_080F7064: .4byte 0x00000DFC
_080F7068:
	adds r0, r6, #0
	bl ElfPage_BuildList
_080F706E:
	ldr r0, _080F709C @ =gInput
	ldrh r1, [r0, #6]
	movs r0, #0x80
	ands r0, r1
	cmp r0, #0
	beq _080F70BA
	ldr r1, _080F70A0 @ =0x00000DFC
	adds r2, r6, r1
	ldrb r1, [r2, #9]
	cmp r1, #4
	bhi _080F70A4
	ldrb r0, [r2, #9]
	adds r0, #1
	adds r0, r2, r0
	ldrb r0, [r0]
	cmp r0, #0xff
	beq _080F70BA
	ldrb r0, [r2, #6]
	adds r0, #1
	strb r0, [r2, #6]
	adds r0, r1, #1
	strb r0, [r2, #9]
	b _080F70BA
	.align 2, 0
_080F709C: .4byte gInput
_080F70A0: .4byte 0x00000DFC
_080F70A4:
	ldrb r1, [r2, #0xf]
	movs r0, #2
	ands r0, r1
	cmp r0, #0
	beq _080F70BA
	ldrb r0, [r2, #6]
	adds r0, #1
	strb r0, [r2, #6]
	adds r0, r6, #0
	bl ElfPage_BuildList
_080F70BA:
	ldr r1, _080F70D4 @ =0x00000DFC
	adds r0, r6, r1
	ldrb r0, [r0, #6]
	cmp r8, r0
	beq _080F70CA
	movs r0, #1
	bl PlaySound
_080F70CA:
	pop {r3}
	mov r8, r3
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080F70D4: .4byte 0x00000DFC
