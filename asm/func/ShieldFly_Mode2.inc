	push {r4, r5, r6, r7, lr}
	mov r7, r8
	push {r7}
	adds r5, r0, #0
	adds r0, #0xb4
	ldr r0, [r0]
	mov ip, r0
	ldr r6, [r5, #0x54]
	ldr r7, [r5, #0x58]
	ldrb r1, [r0, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _0803A038
	ldr r2, _0803A030 @ =gZeroTerrainBoxes
	ldr r3, _0803A034 @ =0x00000147
	add r3, ip
	ldrb r0, [r3]
	lsls r0, r0, #3
	adds r0, r0, r2
	movs r4, #0
	ldrsh r1, [r0, r4]
	mov r4, ip
	ldr r0, [r4, #0x54]
	subs r4, r0, r1
	b _0803A04E
	.align 2, 0
_0803A030: .4byte gZeroTerrainBoxes
_0803A034: .4byte 0x00000147
_0803A038:
	ldr r2, _0803A08C @ =gZeroTerrainBoxes
	ldr r3, _0803A090 @ =0x00000147
	add r3, ip
	ldrb r0, [r3]
	lsls r0, r0, #3
	adds r0, r0, r2
	movs r4, #0
	ldrsh r1, [r0, r4]
	mov r4, ip
	ldr r0, [r4, #0x54]
	adds r4, r0, r1
_0803A04E:
	ldrb r0, [r3]
	lsls r0, r0, #3
	adds r0, r0, r2
	movs r1, #2
	ldrsh r0, [r0, r1]
	mov r2, ip
	ldr r1, [r2, #0x58]
	adds r1, r1, r0
	subs r4, r4, r6
	subs r1, r1, r7
	adds r0, r4, #0
	bl ShieldFly_CalcAngle
	adds r3, r0, #0
	adds r1, r5, #0
	adds r1, #0xb4
	ldrb r4, [r1, #0xc]
	subs r2, r4, r3
	adds r2, #4
	movs r0, #0xff
	ands r2, r0
	mov r8, r1
	cmp r2, #8
	bls _0803A09C
	ldrb r0, [r5, #0xe]
	cmp r0, #0
	bne _0803A09C
	cmp r4, #0
	beq _0803A094
	adds r4, #4
	b _0803A096
	.align 2, 0
_0803A08C: .4byte gZeroTerrainBoxes
_0803A090: .4byte 0x00000147
_0803A094:
	subs r4, #4
_0803A096:
	movs r0, #0xff
	ands r4, r0
	b _0803A0A8
_0803A09C:
	adds r0, r3, #0
	adds r1, r4, #0
	movs r2, #4
	bl ShieldFly_ApproachAngle
	adds r4, r0, #0
_0803A0A8:
	mov r3, r8
	strb r4, [r3, #0xc]
	movs r0, #0x7f
	movs r1, #0xd8
	lsls r1, r1, #2
	ldr r3, _0803A104 @ =gSineTable
	ands r0, r4
	lsls r0, r0, #1
	adds r0, r0, r3
	movs r2, #0
	ldrsh r0, [r0, r2]
	muls r1, r0, r1
	asrs r1, r1, #8
	movs r0, #0xc0
	lsls r0, r0, #3
	subs r1, r0, r1
	adds r0, r4, #0
	adds r0, #0x40
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r3
	movs r2, #0
	ldrsh r0, [r0, r2]
	adds r2, r1, #0
	muls r2, r0, r2
	asrs r2, r2, #8
	str r2, [r5, #0x5c]
	lsls r0, r4, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r3
	movs r3, #0
	ldrsh r0, [r0, r3]
	muls r0, r1, r0
	asrs r0, r0, #8
	str r0, [r5, #0x60]
	adds r6, r6, r2
	adds r7, r7, r0
	str r6, [r5, #0x54]
	str r7, [r5, #0x58]
	movs r0, #1
	strb r0, [r5, #0xe]
	pop {r3}
	mov r8, r3
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_0803A104: .4byte gSineTable
