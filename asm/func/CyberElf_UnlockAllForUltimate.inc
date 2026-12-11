	push {r4, r5, r6, r7, lr}
	mov r7, sb
	mov r6, r8
	push {r6, r7}
	sub sp, #8
	adds r4, r0, #0
	ldr r6, _080E1C9C @ =gElfFlags
	str r4, [r6]
	movs r5, #0
	str r5, [sp]
	ldr r2, _080E1CA0 @ =0x01000010
	mov r0, sp
	adds r1, r4, #0
	bl CpuFastSet
	str r5, [sp, #4]
	add r0, sp, #4
	adds r4, #0x40
	ldr r2, _080E1CA4 @ =0x05000003
	adds r1, r4, #0
	bl CpuSet
	movs r4, #0
	movs r5, #3
	movs r0, #0x19
	rsbs r0, r0, #0
	mov r8, r0
	mov sb, r0
_080E1BF8:
	ldr r2, [r6]
	adds r2, r2, r4
	ldrb r0, [r2]
	movs r1, #1
	orrs r0, r1
	strb r0, [r2]
	adds r0, r4, #0
	bl CyberElf_IsPermanent
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _080E1C84
	ldr r2, [r6]
	adds r2, r2, r4
	ldrb r0, [r2]
	movs r1, #2
	orrs r0, r1
	strb r0, [r2]
	ldr r1, _080E1CA8 @ =gElfBreedInfo
	lsls r0, r4, #2
	adds r3, r0, r1
	ldrb r0, [r3]
	lsls r0, r0, #0x1d
	lsrs r0, r0, #0x1d
	cmp r0, #1
	bne _080E1C46
	ldr r0, [r6]
	adds r0, r0, r4
	ldr r1, [r0]
	lsls r1, r1, #0x1b
	lsrs r1, r1, #0x1e
	adds r1, #1
	ands r1, r5
	lsls r1, r1, #3
	ldrb r2, [r0]
	mov r7, r8
	ands r2, r7
	orrs r2, r1
	strb r2, [r0]
_080E1C46:
	ldrb r0, [r3]
	lsls r0, r0, #0x1d
	lsrs r0, r0, #0x1d
	cmp r0, #2
	bne _080E1C84
	ldr r3, [r6]
	adds r3, r3, r4
	ldr r1, [r3]
	lsls r1, r1, #0x1b
	lsrs r1, r1, #0x1e
	adds r1, #1
	ands r1, r5
	lsls r1, r1, #3
	ldrb r2, [r3]
	mov r0, sb
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
	ldr r3, [r6]
	adds r3, r3, r4
	ldr r1, [r3]
	lsls r1, r1, #0x1b
	lsrs r1, r1, #0x1e
	adds r1, #1
	ands r1, r5
	lsls r1, r1, #3
	ldrb r2, [r3]
	mov r0, sb
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
_080E1C84:
	adds r0, r4, #1
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	cmp r4, #0x49
	bls _080E1BF8
	add sp, #8
	pop {r3, r4}
	mov r8, r3
	mov sb, r4
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080E1C9C: .4byte gElfFlags
_080E1CA0: .4byte 0x01000010
_080E1CA4: .4byte 0x05000003
_080E1CA8: .4byte gElfBreedInfo
