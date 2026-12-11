	push {r4, r5, r6, lr}
	sub sp, #0x1c
	adds r4, r0, #0
	ldr r0, _080F94E8 @ =0x00000DCC
	adds r5, r4, r0
	ldr r0, [r5, #0x18]
	adds r0, #1
	str r0, [r5, #0x18]
	ldr r1, [r5, #0x30]
	ldr r0, _080F94EC @ =0x0003BFFF
	cmp r1, r0
	ble _080F94F8
	ldr r1, _080F94F0 @ =0x00000DC4
	adds r2, r4, r1
	ldr r0, [r2]
	ldr r1, _080F94F4 @ =0xFFFC4000
	adds r0, r0, r1
	str r0, [r2]
	ldr r0, [r5, #0x30]
	adds r0, r0, r1
	str r0, [r5, #0x30]
	ldr r2, [r5, #0x14]
	ldr r0, [r2, #0x54]
	adds r0, r0, r1
	str r0, [r2, #0x54]
	movs r0, #1
	b _080F94FA
	.align 2, 0
_080F94E8: .4byte 0x00000DCC
_080F94EC: .4byte 0x0003BFFF
_080F94F0: .4byte 0x00000DC4
_080F94F4: .4byte 0xFFFC4000
_080F94F8:
	movs r0, #0
_080F94FA:
	strb r0, [r5, #0xd]
	ldrh r0, [r5]
	adds r0, #1
	strh r0, [r5]
	ldr r0, [r5, #0x14]
	ldrb r0, [r0, #0xc]
	cmp r0, #1
	bls _080F950C
	b _080F96D4
_080F950C:
	movs r2, #0
	ldrsh r0, [r5, r2]
	movs r3, #6
	ldrsh r1, [r4, r3]
	bl __modsi3
	cmp r0, #0
	beq _080F951E
	b _080F96D4
_080F951E:
	ldrh r6, [r5, #0xe]
	adds r0, r6, #1
	movs r1, #0xa
	bl __modsi3
	cmp r0, #0
	bne _080F95C4
	ldr r1, _080F9574 @ =gGameState
	ldr r0, _080F9578 @ =0x0000626C
	adds r1, r1, r0
	ldr r2, [r1]
	ldr r0, _080F957C @ =0x41C64E6D
	muls r0, r2, r0
	ldr r2, _080F9580 @ =0x00003039
	adds r0, r0, r2
	str r0, [r1]
	lsrs r0, r0, #0x10
	movs r1, #1
	ands r0, r1
	adds r0, #2
	strh r0, [r4, #8]
	ands r0, r1
	cmp r0, #0
	beq _080F958C
	ldr r1, _080F9584 @ =sMellnetSpawnOffsets
	movs r3, #8
	ldrsh r0, [r4, r3]
	lsls r0, r0, #3
	adds r0, r0, r1
	ldr r0, [r0]
	ldr r2, _080F9588 @ =0x002EE000
	adds r0, r0, r2
	str r0, [sp, #0x14]
	movs r3, #8
	ldrsh r0, [r4, r3]
	lsls r0, r0, #3
	adds r1, #4
	adds r0, r0, r1
	ldr r0, [r0]
	movs r1, #0xa0
	lsls r1, r1, #8
	adds r0, r0, r1
	b _080F95B0
	.align 2, 0
_080F9574: .4byte gGameState
_080F9578: .4byte 0x0000626C
_080F957C: .4byte 0x41C64E6D
_080F9580: .4byte 0x00003039
_080F9584: .4byte sMellnetSpawnOffsets
_080F9588: .4byte 0x002EE000
_080F958C:
	ldr r1, _080F95BC @ =sMellnetSpawnOffsets
	movs r2, #8
	ldrsh r0, [r4, r2]
	lsls r0, r0, #3
	adds r0, r0, r1
	ldr r0, [r0]
	ldr r3, _080F95C0 @ =0x002DF000
	adds r0, r0, r3
	str r0, [sp, #0x14]
	movs r2, #8
	ldrsh r0, [r4, r2]
	lsls r0, r0, #3
	adds r1, #4
	adds r0, r0, r1
	ldr r0, [r0]
	movs r3, #0xa0
	lsls r3, r3, #8
	adds r0, r0, r3
_080F95B0:
	add r1, sp, #0x14
	str r0, [r1, #4]
	adds r0, r5, #0
	movs r2, #0
	movs r3, #1
	b _080F9654
	.align 2, 0
_080F95BC: .4byte sMellnetSpawnOffsets
_080F95C0: .4byte 0x002DF000
_080F95C4:
	adds r0, r6, #0
	movs r1, #0xa
	bl __umodsi3
	lsls r0, r0, #0x10
	cmp r0, #0
	beq _080F95EE
	ldr r1, _080F960C @ =gGameState
	ldr r0, _080F9610 @ =0x0000626C
	adds r1, r1, r0
	ldr r2, [r1]
	ldr r0, _080F9614 @ =0x41C64E6D
	muls r0, r2, r0
	ldr r2, _080F9618 @ =0x00003039
	adds r0, r0, r2
	str r0, [r1]
	lsrs r0, r0, #0x10
	movs r1, #6
	bl __umodsi3
	strh r0, [r4, #8]
_080F95EE:
	ldrh r1, [r4, #8]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	beq _080F9624
	ldr r1, _080F961C @ =sMellnetSpawnOffsets
	movs r3, #8
	ldrsh r0, [r4, r3]
	lsls r0, r0, #3
	adds r0, r0, r1
	ldr r0, [r0]
	ldr r2, _080F9620 @ =0x002EE000
	adds r0, r0, r2
	b _080F9634
	.align 2, 0
_080F960C: .4byte gGameState
_080F9610: .4byte 0x0000626C
_080F9614: .4byte 0x41C64E6D
_080F9618: .4byte 0x00003039
_080F961C: .4byte sMellnetSpawnOffsets
_080F9620: .4byte 0x002EE000
_080F9624:
	ldr r1, _080F9678 @ =sMellnetSpawnOffsets
	movs r2, #8
	ldrsh r0, [r4, r2]
	lsls r0, r0, #3
	adds r0, r0, r1
	ldr r0, [r0]
	ldr r3, _080F967C @ =0x002DF000
	adds r0, r0, r3
_080F9634:
	str r0, [sp, #0x14]
	add r2, sp, #0x14
	movs r3, #8
	ldrsh r0, [r4, r3]
	lsls r0, r0, #3
	adds r1, #4
	adds r0, r0, r1
	ldr r0, [r0]
	movs r1, #0xa0
	lsls r1, r1, #8
	adds r0, r0, r1
	str r0, [r2, #4]
	adds r1, r2, #0
	adds r0, r5, #0
	movs r2, #0
	movs r3, #0
_080F9654:
	bl CreateZeroMinigameMellnet
	adds r2, r0, #0
	cmp r2, #0
	beq _080F96D4
	ldrh r1, [r4, #8]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	beq _080F9688
	ldr r1, _080F9680 @ =sMellnetTargetOffsets
	movs r3, #8
	ldrsh r0, [r4, r3]
	lsls r0, r0, #3
	adds r0, r0, r1
	ldr r0, [r0]
	ldr r3, _080F9684 @ =0x002EE000
	b _080F9696
	.align 2, 0
_080F9678: .4byte sMellnetSpawnOffsets
_080F967C: .4byte 0x002DF000
_080F9680: .4byte sMellnetTargetOffsets
_080F9684: .4byte 0x002EE000
_080F9688:
	ldr r1, _080F96C0 @ =sMellnetTargetOffsets
	movs r3, #8
	ldrsh r0, [r4, r3]
	lsls r0, r0, #3
	adds r0, r0, r1
	ldr r0, [r0]
	ldr r3, _080F96C4 @ =0x002DF000
_080F9696:
	adds r0, r0, r3
	str r0, [r2, #0x64]
	movs r3, #8
	ldrsh r0, [r4, r3]
	lsls r0, r0, #3
	adds r1, #4
	adds r0, r0, r1
	ldr r0, [r0]
	movs r1, #0xa0
	lsls r1, r1, #8
	adds r0, r0, r1
	str r0, [r2, #0x68]
	ldrh r0, [r5, #0xe]
	adds r0, #1
	strh r0, [r5, #0xe]
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0x13
	bhi _080F96C8
	movs r0, #0x58
	b _080F96D2
	.align 2, 0
_080F96C0: .4byte sMellnetTargetOffsets
_080F96C4: .4byte 0x002DF000
_080F96C8:
	cmp r0, #0x27
	bhi _080F96D0
	movs r0, #0x4c
	b _080F96D2
_080F96D0:
	movs r0, #0x40
_080F96D2:
	strh r0, [r4, #6]
_080F96D4:
	ldr r1, _080F9748 @ =sZeroMinigameScoreLabel
	mov r0, sp
	movs r2, #6
	bl memcpy
	mov r0, sp
	movs r1, #1
	movs r2, #0
	bl TextPrinter_PrintJIS
	ldrh r4, [r5, #0x38]
	adds r0, r4, #0
	movs r1, #0xa
	movs r2, #0
	bl TextPrinter_PrintMinigameScore
	ldr r0, [r5, #0x3c]
	cmp r4, r0
	bls _080F970E
	str r4, [r5, #0x3c]
	ldrh r0, [r5, #0x3a]
	cmp r0, #0
	bne _080F970E
	movs r0, #1
	strh r0, [r5, #0x3a]
	movs r0, #0x9c
	lsls r0, r0, #1
	bl PlaySound
_080F970E:
	add r4, sp, #8
	ldr r1, _080F974C @ =sZeroMinigameHiScoreLabel
	adds r0, r4, #0
	movs r2, #9
	bl memcpy
	adds r0, r4, #0
	movs r1, #0xf
	movs r2, #0
	bl TextPrinter_PrintJIS
	ldr r4, [r5, #0x3c]
	adds r0, r4, #0
	movs r1, #0x1b
	movs r2, #0
	bl TextPrinter_PrintMinigameScore
	ldrb r1, [r5, #0xc]
	cmp r1, #0
	bne _080F973E
	ldrh r0, [r5, #4]
	adds r0, #1
	strh r0, [r5, #4]
	strh r1, [r5, #6]
_080F973E:
	movs r0, #1
	add sp, #0x1c
	pop {r4, r5, r6}
	pop {r1}
	bx r1
	.align 2, 0
_080F9748: .4byte sZeroMinigameScoreLabel
_080F974C: .4byte sZeroMinigameHiScoreLabel
