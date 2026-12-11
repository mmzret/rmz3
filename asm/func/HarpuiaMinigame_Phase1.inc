	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x30
	mov sb, r0
	ldr r7, _080FAC34 @ =0x00000DCC
	add r7, sb
	ldr r0, [r7, #0x18]
	adds r0, #1
	str r0, [r7, #0x18]
	ldr r2, _080FAC38 @ =0x00000DC4
	add r2, sb
	ldr r0, [r2]
	ldr r1, [r7, #0x34]
	adds r0, r0, r1
	str r0, [r2]
	ldr r0, [r7, #0x30]
	ldr r1, [r7, #0x34]
	adds r0, r0, r1
	str r0, [r7, #0x30]
	ldr r1, _080FAC3C @ =0x0003BFFF
	cmp r0, r1
	ble _080FAC44
	ldr r0, [r2]
	ldr r1, _080FAC40 @ =0xFFFC4000
	adds r0, r0, r1
	str r0, [r2]
	ldr r0, [r7, #0x30]
	adds r0, r0, r1
	str r0, [r7, #0x30]
	ldr r2, [r7, #0x14]
	ldr r0, [r2, #0x54]
	adds r0, r0, r1
	str r0, [r2, #0x54]
	movs r0, #1
	b _080FAC46
	.align 2, 0
_080FAC34: .4byte 0x00000DCC
_080FAC38: .4byte 0x00000DC4
_080FAC3C: .4byte 0x0003BFFF
_080FAC40: .4byte 0xFFFC4000
_080FAC44:
	movs r0, #0
_080FAC46:
	strb r0, [r7, #0xd]
	ldrh r0, [r7]
	adds r0, #1
	strh r0, [r7]
	ldr r0, [r7, #0x14]
	ldrb r0, [r0, #0xc]
	adds r1, r7, #0
	adds r1, #0x20
	str r1, [sp, #0x2c]
	add r2, sp, #8
	mov sl, r2
	cmp r0, #1
	bhi _080FAD1C
	movs r3, #0
	ldrsh r0, [r7, r3]
	mov r2, sb
	movs r3, #6
	ldrsh r1, [r2, r3]
	bl __modsi3
	cmp r0, #0
	bne _080FAD1C
	ldr r1, [r7, #0x30]
	ldr r0, _080FACFC @ =0x000365FF
	cmp r1, r0
	bgt _080FAD1C
	ldr r5, _080FAD00 @ =gGameState
	ldr r0, _080FAD04 @ =0x0000626C
	adds r5, r5, r0
	ldr r0, [r5]
	ldr r1, _080FAD08 @ =0x41C64E6D
	mov r8, r1
	mov r4, r8
	muls r4, r0, r4
	ldr r6, _080FAD0C @ =0x00003039
	adds r4, r4, r6
	str r4, [r5]
	lsrs r0, r4, #0x10
	movs r1, #0x28
	bl __umodsi3
	adds r0, #0x64
	mov r2, sb
	strh r0, [r2, #6]
	ldr r0, _080FAD10 @ =pZero2
	ldr r0, [r0]
	ldr r0, [r0, #0x54]
	movs r3, #0xfa
	lsls r3, r3, #8
	adds r0, r0, r3
	str r0, [sp, #0x14]
	mov r0, r8
	muls r0, r4, r0
	adds r0, r0, r6
	str r0, [r5]
	lsrs r0, r0, #0x10
	movs r1, #0x1f
	ands r0, r1
	subs r0, #0x10
	lsls r0, r0, #8
	movs r1, #0xd0
	lsls r1, r1, #8
	adds r0, r0, r1
	add r1, sp, #0x14
	str r0, [r1, #4]
	movs r5, #0
	ldr r4, [sp, #0x2c]
_080FACCC:
	ldr r0, [r4]
	cmp r0, #0
	bne _080FAD14
	adds r0, r7, #0
	movs r2, #0
	movs r3, #0
	bl CreateHarpuiaMinigameMellnet
	adds r1, r0, #0
	cmp r1, #0
	beq _080FAD1C
	adds r2, r1, #0
	adds r2, #0x25
	movs r0, #0x17
	strb r0, [r2]
	str r1, [r4]
	lsls r1, r5, #1
	adds r0, r7, #0
	adds r0, #0x28
	adds r0, r0, r1
	movs r1, #0x96
	lsls r1, r1, #1
	strh r1, [r0]
	b _080FAD1C
	.align 2, 0
_080FACFC: .4byte 0x000365FF
_080FAD00: .4byte gGameState
_080FAD04: .4byte 0x0000626C
_080FAD08: .4byte 0x41C64E6D
_080FAD0C: .4byte 0x00003039
_080FAD10: .4byte pZero2
_080FAD14:
	adds r4, #4
	adds r5, #1
	cmp r5, #1
	ble _080FACCC
_080FAD1C:
	ldr r6, [sp, #0x2c]
	movs r5, #0
	adds r3, r6, #0
	adds r4, r7, #0
	adds r4, #0x28
	ldr r2, _080FAD3C @ =gEnemyFnTable
	mov r8, r2
_080FAD2A:
	ldr r0, [r3]
	cmp r0, #0
	beq _080FAD84
	ldrb r0, [r0, #0xc]
	cmp r0, #1
	bls _080FAD40
	str r5, [r3]
	strh r5, [r4]
	b _080FAD84
	.align 2, 0
_080FAD3C: .4byte gEnemyFnTable
_080FAD40:
	ldrh r0, [r4]
	cmp r0, #0
	beq _080FAD50
	subs r0, #1
	strh r0, [r4]
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080FAD84
_080FAD50:
	ldr r2, [r3]
	ldrb r1, [r2, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r2, #0xa]
	adds r0, r2, #0
	adds r0, #0x8c
	str r5, [r0]
	adds r0, #4
	str r5, [r0]
	adds r0, #4
	strb r5, [r0]
	ldrb r1, [r2, #0xa]
	movs r0, #0xfb
	ands r0, r1
	strb r0, [r2, #0xa]
	ldrb r1, [r2, #9]
	lsls r1, r1, #2
	add r1, r8
	movs r0, #3
	str r0, [r2, #0xc]
	ldr r0, [r1]
	ldr r0, [r0, #0xc]
	str r0, [r2, #0x14]
_080FAD84:
	adds r3, #4
	adds r4, #2
	adds r0, r6, #4
	cmp r3, r0
	ble _080FAD2A
	ldr r0, [r7, #0x14]
	ldrb r0, [r0, #0xc]
	cmp r0, #1
	bhi _080FAE18
	movs r3, #0
	ldrsh r0, [r7, r3]
	movs r1, #0xdc
	bl __modsi3
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080FADC4
	ldr r0, _080FAEA0 @ =pZero2
	ldr r0, [r0]
	ldr r0, [r0, #0x54]
	movs r1, #0x8c
	lsls r1, r1, #9
	adds r0, r0, r1
	str r0, [sp, #0x1c]
	movs r0, #0xf0
	lsls r0, r0, #8
	add r1, sp, #0x1c
	str r0, [r1, #4]
	adds r0, r7, #0
	movs r2, #0
	bl CreateMinigameSpikedPillar
_080FADC4:
	ldr r0, [r7, #0x14]
	ldrb r0, [r0, #0xc]
	cmp r0, #1
	bhi _080FAE18
	movs r2, #0
	ldrsh r0, [r7, r2]
	movs r1, #0xa0
	bl __modsi3
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080FAE18
	ldr r0, _080FAEA0 @ =pZero2
	ldr r0, [r0]
	ldr r0, [r0, #0x54]
	movs r3, #0x8c
	lsls r3, r3, #9
	adds r0, r0, r3
	str r0, [sp, #0x24]
	ldr r1, _080FAEA4 @ =gGameState
	ldr r0, _080FAEA8 @ =0x0000626C
	adds r1, r1, r0
	ldr r2, [r1]
	ldr r0, _080FAEAC @ =0x41C64E6D
	muls r0, r2, r0
	ldr r2, _080FAEB0 @ =0x00003039
	adds r0, r0, r2
	str r0, [r1]
	lsrs r0, r0, #0x10
	movs r1, #0x1f
	ands r0, r1
	subs r0, #0x10
	lsls r0, r0, #8
	movs r3, #0xd0
	lsls r3, r3, #8
	adds r0, r0, r3
	add r1, sp, #0x24
	str r0, [r1, #4]
	adds r0, r7, #0
	movs r2, #0
	bl CreateMinigameECrystal
_080FAE18:
	ldr r1, _080FAEB4 @ =sHarpuiaMinigameScoreLabel
	mov r0, sp
	movs r2, #6
	bl memcpy
	mov r0, sp
	movs r1, #1
	movs r2, #0
	bl TextPrinter_PrintJIS
	ldrh r0, [r7, #0xe]
	lsls r1, r0, #1
	adds r1, r1, r0
	ldrh r2, [r7, #0x38]
	lsls r0, r2, #2
	adds r0, r0, r2
	adds r4, r1, r0
	adds r0, r4, #0
	movs r1, #0xa
	movs r2, #0
	bl TextPrinter_PrintMinigameScore
	ldr r0, [r7, #0x3c]
	cmp r4, r0
	bls _080FAE5E
	str r4, [r7, #0x3c]
	ldrh r0, [r7, #0x3a]
	cmp r0, #0
	bne _080FAE5E
	movs r0, #1
	strh r0, [r7, #0x3a]
	movs r0, #0x9c
	lsls r0, r0, #1
	bl PlaySound
_080FAE5E:
	ldr r1, _080FAEB8 @ =sHarpuiaMinigameHiScoreLabel
	mov r0, sl
	movs r2, #9
	bl memcpy
	mov r0, sl
	movs r1, #0xf
	movs r2, #0
	bl TextPrinter_PrintJIS
	ldr r4, [r7, #0x3c]
	adds r0, r4, #0
	movs r1, #0x1b
	movs r2, #0
	bl TextPrinter_PrintMinigameScore
	ldrb r1, [r7, #0xc]
	cmp r1, #0
	bne _080FAE8C
	ldrh r0, [r7, #4]
	adds r0, #1
	strh r0, [r7, #4]
	strh r1, [r7, #6]
_080FAE8C:
	movs r0, #1
	add sp, #0x30
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r1}
	bx r1
	.align 2, 0
_080FAEA0: .4byte pZero2
_080FAEA4: .4byte gGameState
_080FAEA8: .4byte 0x0000626C
_080FAEAC: .4byte 0x41C64E6D
_080FAEB0: .4byte 0x00003039
_080FAEB4: .4byte sHarpuiaMinigameScoreLabel
_080FAEB8: .4byte sHarpuiaMinigameHiScoreLabel
