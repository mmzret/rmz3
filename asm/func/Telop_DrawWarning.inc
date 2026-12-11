	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x2c
	ldr r7, [r0, #8]
	ldrb r0, [r7, #0xc]
	cmp r0, #1
	bls _080B5BA6
	b _080B607C
_080B5BA6:
	ldrb r0, [r7, #0xf]
	cmp r0, #0
	bne _080B5BEA
	ldr r2, _080B5BFC @ =gVideoRegBuffer
	ldrh r1, [r2]
	movs r3, #0x80
	lsls r3, r3, #1
	adds r0, r3, #0
	orrs r0, r1
	strh r0, [r2]
	ldrb r1, [r7, #0x10]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #2
	ldr r4, _080B5C00 @ =gGraphic_Capcom+11*20
	adds r0, r0, r4
	ldrh r2, [r2, #4]
	movs r1, #0xc
	ands r1, r2
	lsls r1, r1, #0xc
	bl LoadGraphic
	ldrb r1, [r7, #0x10]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #2
	ldr r6, _080B5C04 @ =gPalette_Capcom+11*20
	adds r0, r0, r6
	movs r1, #0
	bl LoadPalette
	ldrb r0, [r7, #0xf]
	adds r0, #1
	strb r0, [r7, #0xf]
_080B5BEA:
	ldrb r0, [r7, #0xe]
	cmp r0, #5
	bls _080B5BF2
	b _080B607C
_080B5BF2:
	lsls r0, r0, #2
	ldr r1, _080B5C08 @ =_080B5C0C
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080B5BFC: .4byte gVideoRegBuffer
_080B5C00: .4byte gGraphic_Capcom+11*20
_080B5C04: .4byte gPalette_Capcom+11*20
_080B5C08: .4byte _080B5C0C
_080B5C0C: @ jump table
	.4byte _080B5C24 @ case 0
	.4byte _080B5CB8 @ case 1
	.4byte _080B5DDC @ case 2
	.4byte _080B5ED8 @ case 3
	.4byte _080B5FE0 @ case 4
	.4byte _080B607C @ case 5
_080B5C24:
	ldrb r0, [r7, #0x12]
	ldr r1, _080B5CB0 @ =sWarningFrames
	lsrs r0, r0, #2
	lsls r0, r0, #2
	adds r1, r0, r1
	ldr r1, [r1]
	ldrb r7, [r1]
	str r7, [sp]
	ldrb r1, [r1, #1]
	movs r2, #0
	lsls r1, r1, #0x10
	mov ip, r1
	asrs r1, r1, #0x10
	str r1, [sp, #0xc]
	str r0, [sp, #4]
_080B5C42:
	movs r1, #0
	mov sl, ip
	lsls r5, r2, #0x10
	ldr r2, [sp, #0xc]
	cmp r1, r2
	bge _080B5C9E
	asrs r6, r5, #0x10
	lsls r3, r6, #5
	mov sb, r3
	ldr r4, [sp]
	mov r8, r4
	ldr r0, _080B5CB0 @ =sWarningFrames
	ldr r7, [sp, #4]
	adds r0, r7, r0
	ldr r0, [r0]
	str r0, [sp, #0x24]
_080B5C62:
	lsls r2, r1, #0x10
	asrs r2, r2, #0x10
	mov r0, sb
	adds r3, r2, r0
	add r3, r8
	lsls r3, r3, #1
	ldr r1, _080B5CB4 @ =gGameState+16
	adds r3, r3, r1
	movs r4, #0xe0
	lsls r4, r4, #1
	adds r3, r3, r4
	mov r7, sl
	asrs r4, r7, #0x10
	adds r0, r6, #0
	muls r0, r4, r0
	adds r0, r2, r0
	ldr r1, [sp, #0x24]
	adds r0, r0, r1
	ldrb r0, [r0, #2]
	movs r7, #0x90
	lsls r7, r7, #5
	adds r1, r7, #0
	orrs r0, r1
	strh r0, [r3]
	adds r2, #1
	lsls r2, r2, #0x10
	lsrs r1, r2, #0x10
	asrs r2, r2, #0x10
	cmp r2, r4
	blt _080B5C62
_080B5C9E:
	movs r1, #0x80
	lsls r1, r1, #9
	adds r0, r5, r1
	lsrs r2, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #5
	ble _080B5C42
	b _080B607C
	.align 2, 0
_080B5CB0: .4byte sWarningFrames
_080B5CB4: .4byte gGameState+16
_080B5CB8:
	ldr r0, _080B5DC8 @ =sWarningFrames
	ldr r0, [r0, #0x18]
	ldrb r2, [r0]
	str r2, [sp]
	ldrb r1, [r0, #1]
	movs r2, #0
	lsls r1, r1, #0x10
	str r1, [sp, #0x10]
	asrs r3, r1, #0x10
	str r3, [sp, #0x14]
_080B5CCC:
	movs r1, #0
	ldr r4, [sp, #0x10]
	mov sl, r4
	lsls r5, r2, #0x10
	ldr r6, [sp, #0x14]
	cmp r1, r6
	bge _080B5D28
	asrs r0, r5, #0x10
	str r0, [sp, #0x28]
	lsls r0, r0, #5
	mov sb, r0
	ldr r2, [sp]
	mov r8, r2
	ldr r0, _080B5DC8 @ =sWarningFrames
	ldr r0, [r0, #0x18]
	mov ip, r0
_080B5CEC:
	lsls r2, r1, #0x10
	asrs r2, r2, #0x10
	mov r4, sb
	adds r3, r2, r4
	add r3, r8
	lsls r3, r3, #1
	ldr r6, _080B5DCC @ =gGameState+16
	adds r3, r3, r6
	movs r0, #0xe0
	lsls r0, r0, #1
	adds r3, r3, r0
	mov r1, sl
	asrs r4, r1, #0x10
	ldr r6, [sp, #0x28]
	adds r0, r6, #0
	muls r0, r4, r0
	adds r0, r2, r0
	add r0, ip
	ldrb r0, [r0, #2]
	movs r6, #0x90
	lsls r6, r6, #5
	adds r1, r6, #0
	orrs r0, r1
	strh r0, [r3]
	adds r2, #1
	lsls r2, r2, #0x10
	lsrs r1, r2, #0x10
	asrs r2, r2, #0x10
	cmp r2, r4
	blt _080B5CEC
_080B5D28:
	movs r1, #0x80
	lsls r1, r1, #9
	adds r0, r5, r1
	lsrs r2, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #5
	ble _080B5CCC
	movs r1, #0
	ldr r6, _080B5DD0 @ =sWarningBars
	movs r5, #0xd
_080B5D3C:
	lsls r2, r1, #0x10
	asrs r2, r2, #0x10
	lsls r3, r2, #1
	ldr r4, _080B5DCC @ =gGameState+16
	adds r3, r3, r4
	movs r0, #0xd1
	lsls r0, r0, #2
	adds r0, r0, r3
	mov r8, r0
	ldrb r0, [r7, #0x12]
	muls r0, r5, r0
	adds r0, r2, r0
	adds r0, r0, r6
	ldrb r0, [r0]
	movs r4, #0xb0
	lsls r4, r4, #5
	adds r1, r4, #0
	orrs r0, r1
	mov r1, r8
	strh r0, [r1]
	movs r4, #0xe1
	lsls r4, r4, #2
	adds r4, r4, r3
	mov r8, r4
	ldrb r0, [r7, #0x12]
	muls r0, r5, r0
	adds r0, r2, r0
	adds r0, r0, r6
	ldrb r0, [r0]
	movs r4, #0xf0
	lsls r4, r4, #5
	adds r1, r4, #0
	orrs r0, r1
	mov r1, r8
	strh r0, [r1]
	ldr r4, _080B5DD4 @ =0x0000035E
	adds r4, r4, r3
	mov r8, r4
	ldrb r0, [r7, #0x12]
	muls r0, r5, r0
	adds r0, #0xc
	subs r0, r0, r2
	adds r0, r0, r6
	ldrb r0, [r0]
	movs r4, #0x90
	lsls r4, r4, #5
	adds r1, r4, #0
	orrs r0, r1
	mov r1, r8
	strh r0, [r1]
	ldr r4, _080B5DD8 @ =0x0000039E
	adds r3, r3, r4
	ldrb r0, [r7, #0x12]
	muls r0, r5, r0
	adds r0, #0xc
	subs r0, r0, r2
	adds r0, r0, r6
	ldrb r0, [r0]
	movs r4, #0xd0
	lsls r4, r4, #5
	adds r1, r4, #0
	orrs r0, r1
	strh r0, [r3]
	adds r2, #1
	lsls r2, r2, #0x10
	lsrs r1, r2, #0x10
	asrs r2, r2, #0x10
	cmp r2, #0xc
	ble _080B5D3C
	b _080B607C
	.align 2, 0
_080B5DC8: .4byte sWarningFrames
_080B5DCC: .4byte gGameState+16
_080B5DD0: .4byte sWarningBars
_080B5DD4: .4byte 0x0000035E
_080B5DD8: .4byte 0x0000039E
_080B5DDC:
	ldr r0, _080B5EC4 @ =sWarningFrames
	ldr r0, [r0, #0x18]
	ldrb r6, [r0]
	str r6, [sp]
	ldrb r1, [r0, #1]
	movs r2, #0
	lsls r1, r1, #0x10
	str r1, [sp, #0x18]
	asrs r7, r1, #0x10
	str r7, [sp, #0x1c]
_080B5DF0:
	movs r1, #0
	ldr r0, [sp, #0x18]
	mov sl, r0
	lsls r5, r2, #0x10
	ldr r2, [sp, #0x1c]
	cmp r1, r2
	bge _080B5E4C
	asrs r6, r5, #0x10
	lsls r3, r6, #5
	mov sb, r3
	ldr r4, [sp]
	mov r8, r4
	ldr r0, _080B5EC4 @ =sWarningFrames
	ldr r0, [r0, #0x18]
	str r0, [sp, #0x24]
	movs r7, #0xe0
	lsls r7, r7, #1
	mov ip, r7
_080B5E14:
	lsls r2, r1, #0x10
	asrs r2, r2, #0x10
	mov r0, sb
	adds r3, r2, r0
	add r3, r8
	lsls r3, r3, #1
	ldr r1, _080B5EC8 @ =gGameState+16
	adds r3, r3, r1
	add r3, ip
	mov r7, sl
	asrs r4, r7, #0x10
	adds r0, r6, #0
	muls r0, r4, r0
	adds r0, r2, r0
	ldr r1, [sp, #0x24]
	adds r0, r0, r1
	ldrb r0, [r0, #2]
	movs r7, #0x90
	lsls r7, r7, #5
	adds r1, r7, #0
	orrs r0, r1
	strh r0, [r3]
	adds r2, #1
	lsls r2, r2, #0x10
	lsrs r1, r2, #0x10
	asrs r2, r2, #0x10
	cmp r2, r4
	blt _080B5E14
_080B5E4C:
	movs r1, #0x80
	lsls r1, r1, #9
	adds r0, r5, r1
	lsrs r2, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #5
	ble _080B5DF0
	movs r1, #0
	ldr r6, _080B5ECC @ =sWarningBars+25*13
_080B5E5E:
	lsls r3, r1, #0x10
	asrs r3, r3, #0x10
	lsls r4, r3, #1
	ldr r2, _080B5EC8 @ =gGameState+16
	adds r4, r4, r2
	movs r7, #0xd1
	lsls r7, r7, #2
	adds r5, r4, r7
	adds r2, r3, r6
	ldrb r0, [r2]
	movs r7, #0xb0
	lsls r7, r7, #5
	adds r1, r7, #0
	orrs r0, r1
	strh r0, [r5]
	movs r0, #0xe1
	lsls r0, r0, #2
	adds r5, r4, r0
	ldrb r0, [r2]
	movs r2, #0xf0
	lsls r2, r2, #5
	adds r1, r2, #0
	orrs r0, r1
	strh r0, [r5]
	ldr r7, _080B5ED0 @ =0x0000035E
	adds r5, r4, r7
	movs r2, #0xc
	subs r2, r2, r3
	adds r2, r2, r6
	ldrb r0, [r2]
	movs r7, #0x90
	lsls r7, r7, #5
	adds r1, r7, #0
	orrs r0, r1
	strh r0, [r5]
	ldr r0, _080B5ED4 @ =0x0000039E
	adds r4, r4, r0
	ldrb r0, [r2]
	movs r2, #0xd0
	lsls r2, r2, #5
	adds r1, r2, #0
	orrs r0, r1
	strh r0, [r4]
	adds r3, #1
	lsls r3, r3, #0x10
	lsrs r1, r3, #0x10
	asrs r3, r3, #0x10
	cmp r3, #0xc
	ble _080B5E5E
	b _080B607C
	.align 2, 0
_080B5EC4: .4byte sWarningFrames
_080B5EC8: .4byte gGameState+16
_080B5ECC: .4byte sWarningBars+25*13
_080B5ED0: .4byte 0x0000035E
_080B5ED4: .4byte 0x0000039E
_080B5ED8:
	ldrb r0, [r7, #0x12]
	ldr r1, _080B5FCC @ =sWarningFrames
	lsrs r0, r0, #2
	adds r0, #6
	lsls r0, r0, #2
	adds r1, r0, r1
	ldr r1, [r1]
	ldrb r3, [r1]
	str r3, [sp]
	ldrb r1, [r1, #1]
	movs r2, #0
	lsls r1, r1, #0x10
	mov ip, r1
	mov r4, ip
	asrs r4, r4, #0x10
	str r4, [sp, #0x20]
	str r0, [sp, #8]
_080B5EFA:
	movs r1, #0
	mov sl, ip
	lsls r5, r2, #0x10
	ldr r6, [sp, #0x20]
	cmp r1, r6
	bge _080B5F56
	asrs r6, r5, #0x10
	lsls r7, r6, #5
	mov sb, r7
	ldr r0, [sp]
	mov r8, r0
	ldr r0, _080B5FCC @ =sWarningFrames
	ldr r2, [sp, #8]
	adds r0, r2, r0
	ldr r0, [r0]
	str r0, [sp, #0x24]
_080B5F1A:
	lsls r2, r1, #0x10
	asrs r2, r2, #0x10
	mov r4, sb
	adds r3, r2, r4
	add r3, r8
	lsls r3, r3, #1
	ldr r7, _080B5FD0 @ =gGameState+16
	adds r3, r3, r7
	movs r0, #0xe0
	lsls r0, r0, #1
	adds r3, r3, r0
	mov r1, sl
	asrs r4, r1, #0x10
	adds r0, r6, #0
	muls r0, r4, r0
	adds r0, r2, r0
	ldr r7, [sp, #0x24]
	adds r0, r0, r7
	ldrb r0, [r0, #2]
	movs r7, #0x90
	lsls r7, r7, #5
	adds r1, r7, #0
	orrs r0, r1
	strh r0, [r3]
	adds r2, #1
	lsls r2, r2, #0x10
	lsrs r1, r2, #0x10
	asrs r2, r2, #0x10
	cmp r2, r4
	blt _080B5F1A
_080B5F56:
	movs r1, #0x80
	lsls r1, r1, #9
	adds r0, r5, r1
	lsrs r2, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #5
	ble _080B5EFA
	movs r1, #0
	ldr r6, _080B5FD4 @ =sWarningBars+25*13
_080B5F68:
	lsls r3, r1, #0x10
	asrs r3, r3, #0x10
	lsls r4, r3, #1
	ldr r2, _080B5FD0 @ =gGameState+16
	adds r4, r4, r2
	movs r7, #0xd1
	lsls r7, r7, #2
	adds r5, r4, r7
	adds r2, r3, r6
	ldrb r0, [r2]
	movs r7, #0xb0
	lsls r7, r7, #5
	adds r1, r7, #0
	orrs r0, r1
	strh r0, [r5]
	movs r0, #0xe1
	lsls r0, r0, #2
	adds r5, r4, r0
	ldrb r0, [r2]
	movs r2, #0xf0
	lsls r2, r2, #5
	adds r1, r2, #0
	orrs r0, r1
	strh r0, [r5]
	ldr r7, _080B5FD8 @ =0x0000035E
	adds r5, r4, r7
	movs r2, #0xc
	subs r2, r2, r3
	adds r2, r2, r6
	ldrb r0, [r2]
	movs r7, #0x90
	lsls r7, r7, #5
	adds r1, r7, #0
	orrs r0, r1
	strh r0, [r5]
	ldr r0, _080B5FDC @ =0x0000039E
	adds r4, r4, r0
	ldrb r0, [r2]
	movs r2, #0xd0
	lsls r2, r2, #5
	adds r1, r2, #0
	orrs r0, r1
	strh r0, [r4]
	adds r3, #1
	lsls r3, r3, #0x10
	lsrs r1, r3, #0x10
	asrs r3, r3, #0x10
	cmp r3, #0xc
	ble _080B5F68
	b _080B607C
	.align 2, 0
_080B5FCC: .4byte sWarningFrames
_080B5FD0: .4byte gGameState+16
_080B5FD4: .4byte sWarningBars+25*13
_080B5FD8: .4byte 0x0000035E
_080B5FDC: .4byte 0x0000039E
_080B5FE0:
	movs r1, #0
	ldr r3, _080B608C @ =sWarningBars
	mov r8, r3
	movs r6, #0x19
	movs r5, #0xd
_080B5FEA:
	lsls r2, r1, #0x10
	asrs r2, r2, #0x10
	lsls r3, r2, #1
	ldr r4, _080B6090 @ =gGameState+16
	adds r3, r3, r4
	movs r0, #0xd1
	lsls r0, r0, #2
	adds r0, r0, r3
	mov sb, r0
	ldrb r0, [r7, #0x12]
	subs r0, r6, r0
	muls r0, r5, r0
	adds r0, r2, r0
	add r0, r8
	ldrb r0, [r0]
	movs r4, #0xb0
	lsls r4, r4, #5
	adds r1, r4, #0
	orrs r0, r1
	mov r1, sb
	strh r0, [r1]
	movs r4, #0xe1
	lsls r4, r4, #2
	adds r4, r4, r3
	mov sb, r4
	ldrb r0, [r7, #0x12]
	subs r0, r6, r0
	muls r0, r5, r0
	adds r0, r2, r0
	add r0, r8
	ldrb r0, [r0]
	movs r4, #0xf0
	lsls r4, r4, #5
	adds r1, r4, #0
	orrs r0, r1
	mov r1, sb
	strh r0, [r1]
	ldr r4, _080B6094 @ =0x0000035E
	adds r4, r4, r3
	mov sb, r4
	ldrb r0, [r7, #0x12]
	subs r0, r6, r0
	muls r0, r5, r0
	adds r0, #0xc
	subs r0, r0, r2
	add r0, r8
	ldrb r0, [r0]
	movs r4, #0x90
	lsls r4, r4, #5
	adds r1, r4, #0
	orrs r0, r1
	mov r1, sb
	strh r0, [r1]
	ldr r4, _080B6098 @ =0x0000039E
	adds r3, r3, r4
	ldrb r0, [r7, #0x12]
	subs r0, r6, r0
	muls r0, r5, r0
	adds r0, #0xc
	subs r0, r0, r2
	add r0, r8
	ldrb r0, [r0]
	movs r4, #0xd0
	lsls r4, r4, #5
	adds r1, r4, #0
	orrs r0, r1
	strh r0, [r3]
	adds r2, #1
	lsls r2, r2, #0x10
	lsrs r1, r2, #0x10
	asrs r2, r2, #0x10
	cmp r2, #0xc
	ble _080B5FEA
_080B607C:
	add sp, #0x2c
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080B608C: .4byte sWarningBars
_080B6090: .4byte gGameState+16
_080B6094: .4byte 0x0000035E
_080B6098: .4byte 0x0000039E
