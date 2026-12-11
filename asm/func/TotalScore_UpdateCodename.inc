	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x54
	ldr r0, _08019974 @ =gScore
	ldr r1, [r0]
	mov r8, r1
	ldrb r5, [r1, #1]
	ldrb r1, [r0, #0x17]
	cmp r1, #0x13
	bls _08019978
	movs r0, #4
	b _08019A06
	.align 2, 0
_08019974: .4byte gScore
_08019978:
	cmp r1, #0x11
	bls _08019980
	movs r0, #3
	b _08019A0E
_08019980:
	cmp r1, #0
	bne _08019988
	movs r0, #5
	b _080199F6
_08019988:
	ldr r2, _080199BC @ =gScore
	ldrb r0, [r2, #0x18]
	cmp r0, #0xf
	bne _080199C4
	ldr r1, _080199C0 @ =gEnemyCountTable
	ldrb r0, [r2, #4]
	lsls r0, r0, #2
	adds r0, r0, r1
	ldr r0, [r0]
	lsls r4, r0, #2
	adds r4, r4, r0
	lsls r4, r4, #1
	ldrh r0, [r2, #0xc]
	ldrh r1, [r2, #0x14]
	adds r1, #1
	bl __divsi3
	adds r1, r0, #0
	adds r0, r4, #0
	bl __divsi3
	cmp r0, #5
	bgt _080199C4
	movs r0, #6
	b _08019A0E
	.align 2, 0
_080199BC: .4byte gScore
_080199C0: .4byte gEnemyCountTable
_080199C4:
	ldr r1, _080199D0 @ =gScore
	ldrb r0, [r1, #0x19]
	cmp r0, #0xd
	bls _080199D4
	movs r0, #7
	b _08019A06
	.align 2, 0
_080199D0: .4byte gScore
_080199D4:
	cmp r0, #5
	bhi _080199DC
	movs r0, #8
	b _08019A0E
_080199DC:
	ldr r1, _080199E8 @ =gScore
	ldrb r0, [r1, #0x1a]
	cmp r0, #0xf
	bne _080199EC
	movs r0, #9
	b _08019A06
	.align 2, 0
_080199E8: .4byte gScore
_080199EC:
	ldr r3, _080199FC @ =gScore
	ldrb r0, [r3, #0x16]
	cmp r0, #0x14
	bne _08019A00
	movs r0, #1
_080199F6:
	mov r1, r8
	strb r0, [r1, #4]
	b _08019A12
	.align 2, 0
_080199FC: .4byte gScore
_08019A00:
	cmp r0, #0
	bne _08019A0C
	movs r0, #2
_08019A06:
	mov r2, r8
	strb r0, [r2, #4]
	b _08019A12
_08019A0C:
	movs r0, #0
_08019A0E:
	mov r3, r8
	strb r0, [r3, #4]
_08019A12:
	cmp r5, #6
	bne _08019A1E
	movs r4, #0
	mov r0, r8
	strb r4, [r0, #4]
	b _08019A60
_08019A1E:
	ldr r1, _08019A44 @ =gScore
	ldrh r4, [r1, #0x1c]
	ldrh r5, [r1, #0x1e]
	adds r1, r5, r4
	ldr r2, _08019A44 @ =gScore
	ldrh r6, [r2, #0x20]
	adds r1, r1, r6
	ldrh r7, [r2, #0x22]
	adds r1, r1, r7
	lsls r0, r1, #3
	subs r0, r0, r1
	movs r1, #0xa
	bl __divsi3
	cmp r4, r0
	blt _08019A48
	movs r4, #1
	b _08019A60
	.align 2, 0
_08019A44: .4byte gScore
_08019A48:
	cmp r5, r0
	blt _08019A50
	movs r4, #2
	b _08019A60
_08019A50:
	cmp r6, r0
	blt _08019A58
	movs r4, #3
	b _08019A60
_08019A58:
	movs r4, #5
	cmp r7, r0
	blt _08019A60
	movs r4, #4
_08019A60:
	mov r3, r8
	ldrb r0, [r3, #2]
	strb r0, [r3, #3]
	movs r3, #0
	lsls r0, r4, #0x10
	mov sl, r0
	mov r1, r8
	adds r1, #0x34
	mov r2, r8
	adds r2, #0x20
	str r2, [sp, #0x10]
	movs r0, #0x3c
	add r0, r8
	mov sb, r0
	movs r2, #0x21
	add r2, r8
	mov ip, r2
	mov r0, r8
	adds r0, #0x22
	str r0, [sp, #0x14]
	mov r2, r8
	adds r2, #0x23
	str r2, [sp, #0x18]
	adds r0, #2
	str r0, [sp, #0x1c]
	adds r2, #2
	str r2, [sp, #0x20]
	adds r0, #2
	str r0, [sp, #0x24]
	adds r2, #2
	str r2, [sp, #0x28]
	adds r0, #2
	str r0, [sp, #0x2c]
	adds r2, #2
	str r2, [sp, #0x30]
	adds r0, #2
	str r0, [sp, #0x34]
	adds r2, #2
	str r2, [sp, #0x38]
	adds r0, #2
	str r0, [sp, #0x3c]
	adds r2, #2
	str r2, [sp, #0x40]
	adds r0, #2
	str r0, [sp, #0x44]
	adds r2, #2
	str r2, [sp, #0x48]
	adds r0, #2
	str r0, [sp, #0x4c]
	mov r2, sp
	adds r2, #8
	str r2, [sp, #0x50]
	mov r0, sl
	asrs r6, r0, #0x10
	adds r5, r1, #0
	movs r7, #0
_08019AD0:
	lsls r0, r3, #0x10
	asrs r2, r0, #0x10
	adds r3, r0, #0
	cmp r2, r6
	beq _08019AE0
	adds r0, r5, r2
	strb r7, [r0]
	b _08019AEC
_08019AE0:
	adds r2, r5, r2
	ldrb r0, [r2]
	cmp r0, #6
	bhi _08019AEC
	adds r0, #1
	strb r0, [r2]
_08019AEC:
	movs r2, #0x80
	lsls r2, r2, #9
	adds r0, r3, r2
	lsrs r3, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #5
	ble _08019AD0
	lsls r0, r4, #0x10
	asrs r0, r0, #0x10
	adds r1, r1, r0
	lsls r0, r0, #3
	ldrb r1, [r1]
	adds r0, r0, r1
	ldr r3, _08019C60 @ =gCodeNameSuffixs
	adds r0, r0, r3
	ldrb r0, [r0]
	movs r2, #0
	mov r1, r8
	strb r0, [r1, #2]
	ldrb r1, [r1, #2]
	ldr r3, [sp, #0x10]
	adds r1, r3, r1
	ldrb r0, [r1]
	adds r0, #1
	strb r0, [r1]
	mov r0, r8
	ldrb r1, [r0, #4]
	add r1, sb
	ldrb r0, [r1]
	adds r0, #1
	strb r0, [r1]
	mov r1, r8
	strb r2, [r1, #9]
	movs r4, #0
	mov r5, sb
_08019B32:
	mov r2, r8
	ldrb r1, [r2, #9]
	adds r1, r5, r1
	lsls r0, r4, #0x10
	asrs r3, r0, #0x10
	adds r2, r5, r3
	ldrb r0, [r1]
	ldrb r2, [r2]
	cmp r0, r2
	bhs _08019B4A
	mov r0, r8
	strb r4, [r0, #9]
_08019B4A:
	adds r0, r3, #1
	lsls r0, r0, #0x10
	lsrs r4, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #9
	ble _08019B32
	mov r2, sp
	ldr r3, [sp, #0x14]
	ldrb r1, [r3]
	mov r0, ip
	ldrb r0, [r0]
	adds r1, r1, r0
	ldr r3, [sp, #0x18]
	ldrb r0, [r3]
	adds r0, r0, r1
	ldr r1, [sp, #0x1c]
	ldrb r1, [r1]
	adds r0, r0, r1
	strb r0, [r2]
	ldr r3, [sp, #0x24]
	ldrb r1, [r3]
	ldr r0, [sp, #0x20]
	ldrb r0, [r0]
	adds r1, r1, r0
	ldr r3, [sp, #0x28]
	ldrb r0, [r3]
	adds r0, r0, r1
	strb r0, [r2, #1]
	ldr r0, [sp, #0x30]
	ldrb r1, [r0]
	ldr r3, [sp, #0x2c]
	ldrb r3, [r3]
	adds r1, r1, r3
	ldr r3, [sp, #0x34]
	ldrb r0, [r3]
	adds r0, r0, r1
	strb r0, [r2, #2]
	ldr r0, [sp, #0x3c]
	ldrb r1, [r0]
	ldr r3, [sp, #0x38]
	ldrb r3, [r3]
	adds r1, r1, r3
	ldr r3, [sp, #0x40]
	ldrb r0, [r3]
	adds r0, r0, r1
	strb r0, [r2, #3]
	ldr r0, [sp, #0x48]
	ldrb r1, [r0]
	ldr r3, [sp, #0x44]
	ldrb r3, [r3]
	adds r1, r1, r3
	ldr r3, [sp, #0x4c]
	ldrb r0, [r3]
	adds r0, r0, r1
	strb r0, [r2, #4]
	mov r1, sp
	ldr r2, [sp, #0x10]
	ldrb r0, [r2]
	strb r0, [r1, #5]
	movs r4, #0
	ldr r2, [sp, #0x50]
_08019BC4:
	lsls r0, r4, #0x10
	asrs r0, r0, #0x10
	adds r1, r2, r0
	strb r4, [r1]
	adds r0, #1
	lsls r0, r0, #0x10
	lsrs r4, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #5
	ble _08019BC4
	movs r4, #0
_08019BDA:
	movs r3, #5
	lsls r0, r4, #0x10
	asrs r1, r0, #0x10
	mov sl, r0
	cmp r3, r1
	ble _08019C1A
	ldr r0, [sp, #0x50]
	mov sb, r0
	mov ip, r1
	adds r7, r0, #0
	add r7, ip
_08019BF0:
	ldrb r6, [r7]
	mov r1, sp
	adds r2, r1, r6
	lsls r0, r3, #0x10
	asrs r5, r0, #0x10
	mov r3, sb
	adds r4, r3, r5
	ldrb r3, [r4]
	adds r1, r1, r3
	ldrb r0, [r2]
	ldrb r1, [r1]
	cmp r0, r1
	bhs _08019C0E
	strb r3, [r7]
	strb r6, [r4]
_08019C0E:
	subs r0, r5, #1
	lsls r0, r0, #0x10
	lsrs r3, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, ip
	bgt _08019BF0
_08019C1A:
	movs r0, #0x80
	lsls r0, r0, #9
	add r0, sl
	lsrs r4, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #4
	ble _08019BDA
	ldr r1, [sp, #0x50]
	ldrb r0, [r1]
	cmp r0, #0
	bne _08019C64
	mov r2, r8
	strb r0, [r2, #9]
	movs r0, #1
	strb r0, [r2, #8]
	movs r4, #0
	ldr r5, _08019C60 @ =gCodeNameSuffixs
	ldr r1, [sp, #0x10]
_08019C3E:
	lsls r0, r4, #0x10
	asrs r3, r0, #0x10
	adds r0, r3, r5
	ldrb r2, [r0]
	adds r0, r1, r2
	ldrb r0, [r0]
	cmp r0, #0
	beq _08019C52
	mov r0, r8
	strb r2, [r0, #8]
_08019C52:
	adds r0, r3, #1
	lsls r0, r0, #0x10
	lsrs r4, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #7
	ble _08019C3E
	b _08019D0A
	.align 2, 0
_08019C60: .4byte gCodeNameSuffixs
_08019C64:
	ldr r1, _08019C80 @ =gScore
	ldr r0, [r1]
	ldrb r1, [r0, #7]
	movs r0, #0xf0
	ands r0, r1
	cmp r0, #0
	beq _08019C84
	movs r0, #0xa
	mov r2, r8
	strb r0, [r2, #9]
	movs r0, #0x12
	strb r0, [r2, #8]
	b _08019D0A
	.align 2, 0
_08019C80: .4byte gScore
_08019C84:
	ldr r3, _08019CA0 @ =gScore
	movs r1, #0x1b
	ldrsb r1, [r3, r1]
	movs r0, #0x1e
	rsbs r0, r0, #0
	cmp r1, r0
	bge _08019CA4
	movs r0, #0xb
	mov r1, r8
	strb r0, [r1, #9]
	movs r0, #0x11
	strb r0, [r1, #8]
	b _08019D0A
	.align 2, 0
_08019CA0: .4byte gScore
_08019CA4:
	mov r2, r8
	ldrb r1, [r2, #7]
	movs r0, #0xf
	ands r0, r1
	cmp r0, #0
	beq _08019CBA
	movs r0, #0xb
	strb r0, [r2, #9]
	movs r0, #0x13
	strb r0, [r2, #8]
	b _08019D0A
_08019CBA:
	mov r3, r8
	ldrb r0, [r3, #6]
	cmp r0, #0
	beq _08019CCC
	movs r0, #0xb
	strb r0, [r3, #9]
	movs r0, #0x12
	strb r0, [r3, #8]
	b _08019D0A
_08019CCC:
	ldr r1, [sp, #0x50]
	ldrb r0, [r1]
	lsls r0, r0, #3
	ldr r2, _08019D1C @ =gCodeNameSuffixs
	adds r0, r0, r2
	ldrb r0, [r0]
	mov r3, r8
	strb r0, [r3, #8]
	movs r4, #0
	adds r6, r2, #0
	ldr r5, [sp, #0x50]
	ldr r1, [sp, #0x10]
_08019CE4:
	lsls r0, r4, #0x10
	asrs r3, r0, #0x10
	ldrb r0, [r5]
	lsls r0, r0, #3
	adds r0, r3, r0
	adds r0, r0, r6
	ldrb r2, [r0]
	adds r0, r1, r2
	ldrb r0, [r0]
	cmp r0, #0
	beq _08019CFE
	mov r0, r8
	strb r2, [r0, #8]
_08019CFE:
	adds r0, r3, #1
	lsls r0, r0, #0x10
	lsrs r4, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #7
	ble _08019CE4
_08019D0A:
	add sp, #0x54
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08019D1C: .4byte gCodeNameSuffixs
