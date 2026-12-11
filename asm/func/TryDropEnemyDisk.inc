	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #4
	adds r5, r0, #0
	mov sl, r1
	ldr r0, _08025064 @ =gStageRun
	ldrh r0, [r0]
	str r0, [sp]
	ldr r0, _08025068 @ =sStageEnemyDiskDrops
	ldr r1, [sp]
	adds r0, r1, r0
	ldrb r4, [r0]
	ldr r2, _0802506C @ =gRunProgress
	ldrb r1, [r2, #4]
	movs r0, #0x10
	ands r0, r1
	mov sb, r2
	cmp r0, #0
	beq _08024F6A
	b _080250A6
_08024F6A:
	ldr r3, _08025070 @ =sEnemyDiskDrops
	lsls r2, r4, #4
	adds r0, r2, r3
	movs r7, #0
	ldrsh r0, [r0, r7]
	mov r8, r3
	ldr r1, [sp]
	cmp r1, r0
	beq _08024F7E
	b _080250A6
_08024F7E:
	mov ip, r3
	adds r0, r2, #0
	adds r0, #0xe
	adds r6, r0, r3
_08024F86:
	ldr r0, _08025074 @ =gWorld
	movs r7, #0xe8
	lsls r7, r7, #1
	adds r0, r0, r7
	ldrh r0, [r0]
	movs r1, #0x7f
	ands r1, r0
	mov r0, ip
	adds r0, #2
	adds r0, r2, r0
	movs r7, #0
	ldrsh r0, [r0, r7]
	cmp r1, r0
	bne _08025090
	ldrb r0, [r5, #9]
	adds r1, r3, #0
	adds r1, #8
	adds r1, r2, r1
	movs r3, #0
	ldrsh r1, [r1, r3]
	cmp r0, r1
	bne _08025090
	mov r0, ip
	adds r0, #6
	adds r0, r2, r0
	movs r1, #8
	ldrsb r1, [r5, r1]
	movs r7, #0
	ldrsh r0, [r0, r7]
	cmp r1, r0
	bne _08025090
	mov r0, ip
	adds r0, #0xa
	adds r3, r2, r0
	movs r0, #0
	ldrsh r1, [r3, r0]
	movs r0, #1
	rsbs r0, r0, #0
	cmp r1, r0
	beq _08024FE0
	ldrb r1, [r5, #0x10]
	movs r7, #0
	ldrsh r0, [r3, r7]
	cmp r1, r0
	bne _08025090
_08024FE0:
	mov r0, ip
	adds r0, #4
	adds r5, r2, r0
	movs r1, #0
	ldrsh r0, [r5, r1]
	mov r7, sb
	adds r7, #0xc
	adds r1, r0, r7
	ldrb r0, [r1]
	cmp r0, #0xfe
	bhi _08024FFA
	adds r0, #1
	strb r0, [r1]
_08024FFA:
	movs r3, #0
	ldrsh r0, [r5, r3]
	adds r0, r0, r7
	ldrb r1, [r0]
	mov r0, ip
	adds r0, #0xc
	adds r0, r2, r0
	movs r2, #0
	ldrsh r0, [r0, r2]
	cmp r1, r0
	bne _080250A6
	ldr r0, _08025078 @ =gStageDiskManager
	ldr r1, [r0]
	movs r3, #0
	ldrsh r2, [r6, r3]
	subs r2, #1
	asrs r0, r2, #2
	adds r1, r1, r0
	ldrb r0, [r1]
	movs r4, #0xf
	ands r4, r0
	movs r0, #3
	ands r2, r0
	asrs r4, r2
	movs r0, #1
	ands r4, r0
	cmp r4, #0
	bne _080250A6
	ldr r0, _0802507C @ =gPickupHeaderPtr
	ldr r0, [r0]
	ldrb r2, [r6]
	movs r1, #1
	movs r3, #0
	bl countSpecificEntities2
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _08025086
	ldrb r0, [r6]
	mov r1, sl
	movs r2, #0
	bl CreateMapDisk
	cmp r0, #0
	bne _08025080
	movs r0, #0
	ldrsh r1, [r5, r0]
	adds r1, r1, r7
	ldrb r0, [r1]
	subs r0, #1
	strb r0, [r1]
	b _080250A6
	.align 2, 0
_08025064: .4byte gStageRun
_08025068: .4byte sStageEnemyDiskDrops
_0802506C: .4byte gRunProgress
_08025070: .4byte sEnemyDiskDrops
_08025074: .4byte gWorld
_08025078: .4byte gStageDiskManager
_0802507C: .4byte gPickupHeaderPtr
_08025080:
	movs r1, #0
	ldrsh r0, [r5, r1]
	b _0802508A
_08025086:
	movs r2, #0
	ldrsh r0, [r5, r2]
_0802508A:
	adds r0, r0, r7
	strb r4, [r0]
	b _080250A6
_08025090:
	adds r6, #0x10
	adds r4, #1
	mov r3, r8
	lsls r2, r4, #4
	adds r0, r2, r3
	movs r7, #0
	ldrsh r0, [r0, r7]
	ldr r1, [sp]
	cmp r1, r0
	bne _080250A6
	b _08024F86
_080250A6:
	add sp, #4
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
