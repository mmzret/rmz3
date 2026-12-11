	push {r4, r5, r6, r7, lr}
	adds r5, r0, #0
	ldrb r1, [r5, #3]
	cmp r1, #1
	beq _0800355C
	cmp r1, #1
	bgt _08003548
	cmp r1, #0
	beq _08003552
	b _0800368E
_08003548:
	cmp r1, #2
	beq _080035D0
	cmp r1, #3
	beq _08003602
	b _0800368E
_08003552:
	movs r0, #3
	strh r0, [r5, #4]
	strh r1, [r5, #6]
	movs r0, #1
	strb r0, [r5, #3]
_0800355C:
	ldr r0, [r5, #8]
	str r0, [r5, #0xc]
	ldr r0, [r5, #0x14]
	str r0, [r5, #0x18]
	ldrh r1, [r5, #6]
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r0, r0, #1
	ldrb r1, [r5, #1]
	adds r0, r0, r1
	ldr r1, _080035B0 @ =0x00000AAA
	muls r0, r1, r0
	movs r2, #0xe0
	lsls r2, r2, #0x14
	adds r0, r0, r2
	str r0, [r5, #0x10]
	ldr r4, _080035B4 @ =gSaveHeader
	adds r1, r4, #0
	movs r2, #0x10
	bl ReadSram
	ldr r0, _080035B8 @ =sINTI
	ldr r1, [r4]
	ldr r0, [r0]
	cmp r1, r0
	beq _080035C4
	ldrh r0, [r5, #4]
	subs r0, #1
	strh r0, [r5, #4]
	ldr r1, _080035BC @ =0x0000FFFF
	adds r2, r1, #0
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _0800368E
	ldr r0, _080035C0 @ =gSramState
	ldrh r1, [r0, #0x1e]
	orrs r1, r2
	strh r1, [r0, #0x1e]
	movs r0, #3
	strb r0, [r5, #3]
	b _0800368E
	.align 2, 0
_080035B0: .4byte 0x00000AAA
_080035B4: .4byte gSaveHeader
_080035B8: .4byte sINTI
_080035BC: .4byte 0x0000FFFF
_080035C0: .4byte gSramState
_080035C4:
	ldr r0, [r5, #0x10]
	adds r0, #0x10
	str r0, [r5, #0x10]
	movs r0, #2
	strb r0, [r5, #3]
	b _0800368E
_080035D0:
	movs r4, #0x82
	lsls r4, r4, #4
	ldr r0, [r5, #0x18]
	cmp r0, r4
	bhi _080035E0
	adds r4, r0, #0
	movs r0, #3
	strb r0, [r5, #3]
_080035E0:
	ldr r0, [r5, #0x10]
	ldr r1, [r5, #0xc]
	adds r2, r4, #0
	bl ReadSram
	ldr r0, [r5, #0xc]
	movs r1, #0x82
	lsls r1, r1, #4
	adds r0, r0, r1
	str r0, [r5, #0xc]
	ldr r0, [r5, #0x10]
	adds r0, r0, r1
	str r0, [r5, #0x10]
	ldr r0, [r5, #0x18]
	subs r0, r0, r4
	str r0, [r5, #0x18]
	b _0800368E
_08003602:
	ldr r0, _0800364C @ =gSramState
	movs r2, #0x1e
	ldrsh r1, [r0, r2]
	adds r6, r0, #0
	cmp r1, #0
	bne _08003666
	ldr r0, [r5, #8]
	str r0, [r5, #0xc]
	ldr r4, [r5, #0x14]
	ldr r7, _08003650 @ =gSaveHeader
	cmp r4, #0
	beq _08003630
	adds r3, r7, #0
_0800361C:
	ldr r0, [r5, #0xc]
	ldrb r2, [r0]
	ldr r1, [r3, #4]
	subs r1, r1, r2
	str r1, [r3, #4]
	adds r0, #1
	str r0, [r5, #0xc]
	subs r4, #1
	cmp r4, #0
	bne _0800361C
_08003630:
	ldr r0, [r7, #4]
	cmp r0, #0
	beq _0800365E
	ldrh r0, [r5, #4]
	subs r0, #1
	strh r0, [r5, #4]
	ldr r2, _08003654 @ =0x0000FFFF
	adds r1, r2, #0
	lsls r0, r0, #0x10
	cmp r0, #0
	beq _08003658
	movs r0, #1
	strb r0, [r5, #3]
	b _0800368E
	.align 2, 0
_0800364C: .4byte gSramState
_08003650: .4byte gSaveHeader
_08003654: .4byte 0x0000FFFF
_08003658:
	ldrh r0, [r6, #0x1e]
	orrs r0, r1
	strh r0, [r6, #0x1e]
_0800365E:
	movs r1, #0x1e
	ldrsh r0, [r6, r1]
	cmp r0, #0
	beq _08003684
_08003666:
	ldrh r0, [r5, #6]
	cmp r0, #0
	bne _0800367C
	strh r0, [r6, #0x1e]
	movs r0, #3
	strh r0, [r5, #4]
	movs r1, #1
	movs r0, #1
	strh r0, [r5, #6]
	strb r1, [r5, #3]
	b _0800368E
_0800367C:
	movs r2, #0x1e
	ldrsh r0, [r6, r2]
	cmp r0, #0
	bne _08003688
_08003684:
	movs r0, #1
	strh r0, [r6, #0x1e]
_08003688:
	movs r0, #0
	strb r0, [r5]
	strh r0, [r5, #2]
_0800368E:
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
