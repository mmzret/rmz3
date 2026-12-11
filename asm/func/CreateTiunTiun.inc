	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	mov r8, r0
	mov sl, r1
	lsls r2, r2, #0x18
	lsrs r6, r2, #0x18
	movs r5, #0
	mov sb, r5
_080B358E:
	ldr r0, _080B35C8 @ =gVFXHeaderPtr
	ldr r0, [r0]
	bl AllocEntityLast
	adds r3, r0, #0
	cmp r3, #0
	beq _080B362E
	adds r0, #0x25
	movs r2, #1
	strb r2, [r0]
	ldr r1, _080B35CC @ =gVFXFnTable
	movs r0, #4
	strb r0, [r3, #9]
	ldr r0, [r1, #0x10]
	ldr r0, [r0]
	str r0, [r3, #0x14]
	mov r0, sb
	strh r0, [r3, #0x20]
	adds r0, r3, #0
	adds r0, #0x22
	mov r1, sb
	strb r1, [r0]
	strb r1, [r3, #0x10]
	cmp r5, #0
	bne _080B35D0
	adds r0, r6, #0
	ands r0, r2
	b _080B35D2
	.align 2, 0
_080B35C8: .4byte gVFXHeaderPtr
_080B35CC: .4byte gVFXFnTable
_080B35D0:
	movs r0, #0
_080B35D2:
	adds r1, r0, #0
	strb r1, [r3, #0x11]
	cmp r1, #0
	beq _080B35E2
	mov r2, r8
	str r2, [r3, #0x74]
	mov r7, sl
	str r7, [r3, #0x78]
_080B35E2:
	movs r0, #1
	adds r1, r6, #0
	eors r1, r0
	ldr r4, _080B3644 @ =gSineTable
	lsls r0, r5, #0x1d
	movs r2, #0x80
	lsls r2, r2, #0x17
	adds r0, r0, r2
	lsrs r0, r0, #0x17
	adds r0, r0, r4
	movs r7, #0
	ldrsh r2, [r0, r7]
	lsls r1, r1, #6
	movs r0, #0x80
	lsls r0, r0, #2
	subs r1, r0, r1
	adds r0, r2, #0
	muls r0, r1, r0
	cmp r0, #0
	bge _080B360C
	adds r0, #0xff
_080B360C:
	asrs r0, r0, #8
	str r0, [r3, #0x5c]
	lsls r0, r5, #0x1d
	lsrs r0, r0, #0x17
	adds r0, r0, r4
	movs r2, #0
	ldrsh r0, [r0, r2]
	muls r0, r1, r0
	cmp r0, #0
	bge _080B3622
	adds r0, #0xff
_080B3622:
	asrs r0, r0, #8
	str r0, [r3, #0x60]
	mov r7, r8
	str r7, [r3, #0x54]
	mov r0, sl
	str r0, [r3, #0x58]
_080B362E:
	adds r5, #1
	cmp r5, #7
	ble _080B358E
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080B3644: .4byte gSineTable
