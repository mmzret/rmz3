	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0xc
	adds r4, r0, #0
	lsls r1, r1, #0x18
	lsrs r2, r1, #0x18
	ldr r0, _080ED55C @ =0x00000243
	adds r3, r4, r0
	ldrb r0, [r3]
	cmp r0, r2
	beq _080ED4A6
	movs r1, #0
	strb r2, [r3]
	ldr r3, _080ED560 @ =0x00000242
	adds r0, r4, r3
	strb r1, [r0]
_080ED4A6:
	movs r0, #0
	mov sb, r0
	lsls r2, r2, #3
	mov sl, r2
	ldr r1, _080ED564 @ =gIntro
	mov r8, r1
	ldr r0, _080ED568 @ =sLogoLetterOffsets
	adds r0, #4
	add r0, sl
	str r0, [sp, #4]
	ldr r7, _080ED56C @ =sLogoLetterPositions
_080ED4BC:
	ldr r3, _080ED570 @ =0xFFFF9500
	adds r0, r3, #0
	mov r5, sb
	orrs r5, r0
	lsls r5, r5, #0x10
	lsrs r5, r5, #0x10
	ldr r0, _080ED568 @ =sLogoLetterOffsets
	add r0, sl
	ldr r2, [r7]
	ldr r0, [r0]
	adds r2, r2, r0
	mov r1, r8
	ldr r0, [r1, #0xc]
	ldr r3, _080ED574 @ =0x41C64E6D
	adds r4, r0, #0
	muls r4, r3, r4
	ldr r0, _080ED578 @ =0x00003039
	adds r4, r4, r0
	str r4, [r1, #0xc]
	lsrs r0, r4, #0x10
	movs r1, #3
	str r2, [sp, #8]
	bl __umodsi3
	subs r0, #1
	lsls r0, r0, #8
	ldr r2, [sp, #8]
	adds r2, r2, r0
	ldr r6, [r7, #4]
	ldr r1, [sp, #4]
	ldr r0, [r1]
	adds r6, r6, r0
	ldr r3, _080ED574 @ =0x41C64E6D
	muls r4, r3, r4
	ldr r0, _080ED578 @ =0x00003039
	adds r4, r4, r0
	mov r1, r8
	str r4, [r1, #0xc]
	lsrs r0, r4, #0x10
	movs r1, #3
	str r2, [sp, #8]
	bl __umodsi3
	subs r0, #1
	lsls r0, r0, #8
	adds r6, r6, r0
	ldr r0, _080ED574 @ =0x41C64E6D
	adds r3, r4, #0
	muls r3, r0, r3
	ldr r1, _080ED578 @ =0x00003039
	adds r3, r3, r1
	mov r0, r8
	str r3, [r0, #0xc]
	lsrs r3, r3, #0x10
	movs r0, #0x3f
	ands r3, r0
	adds r3, #0xd0
	movs r0, #0
	str r0, [sp]
	adds r0, r5, #0
	ldr r2, [sp, #8]
	adds r1, r2, #0
	adds r2, r6, #0
	bl Intro_DrawObjectSprite
	adds r7, #8
	movs r1, #1
	add sb, r1
	mov r3, sb
	cmp r3, #6
	ble _080ED4BC
	add sp, #0xc
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080ED55C: .4byte 0x00000243
_080ED560: .4byte 0x00000242
_080ED564: .4byte gIntro
_080ED568: .4byte sLogoLetterOffsets
_080ED56C: .4byte sLogoLetterPositions
_080ED570: .4byte 0xFFFF9500
_080ED574: .4byte 0x41C64E6D
_080ED578: .4byte 0x00003039
