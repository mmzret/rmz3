	push {r4, r5, r6, r7, lr}
	mov r7, sb
	mov r6, r8
	push {r6, r7}
	sub sp, #4
	mov r8, r0
	lsls r1, r1, #0x18
	lsrs r1, r1, #0x18
	mov sb, r1
	ldr r4, [r0, #0x2c]
	cmp r1, #0
	beq _080825F2
	cmp r4, #0
	beq _0808261E
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	beq _0808261E
_080825BA:
	ldr r2, [r4, #0x60]
	adds r2, #0x40
	str r2, [r4, #0x60]
	ldr r1, [r4, #0x54]
	ldr r0, [r4, #0x5c]
	adds r3, r1, r0
	str r3, [r4, #0x54]
	ldr r0, [r4, #0x58]
	adds r1, r0, r2
	str r1, [r4, #0x58]
	cmp r2, #0
	ble _080825E4
	adds r0, r3, #0
	bl Collision_PushOutUp
	adds r6, r0, #0
	cmp r6, #0
	bge _080825E4
	ldr r0, [r4, #0x58]
	adds r0, r0, r6
	str r0, [r4, #0x58]
_080825E4:
	ldr r4, [r4, #0x2c]
	cmp r4, #0
	beq _0808261E
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	bne _080825BA
	b _0808261E
_080825F2:
	cmp r4, #0
	beq _0808261E
	ldr r3, [r4, #0x2c]
	cmp r3, #0
	beq _0808261E
_080825FC:
	ldr r2, [r4, #0x60]
	adds r2, #0x20
	str r2, [r4, #0x60]
	ldr r0, [r4, #0x54]
	ldr r1, [r4, #0x5c]
	adds r0, r0, r1
	str r0, [r4, #0x54]
	ldr r0, [r4, #0x58]
	adds r0, r0, r2
	str r0, [r4, #0x58]
	adds r4, r3, #0
	cmp r4, #0
	beq _0808261E
	ldr r0, [r4, #0x2c]
	adds r3, r0, #0
	cmp r3, #0
	bne _080825FC
_0808261E:
	mov r0, r8
	ldr r4, [r0, #0x2c]
	movs r3, #0
	cmp r4, #0
	beq _080826A8
	ldr r3, [r4, #0x2c]
	b _080826A8
_0808262C:
	ldr r1, [r3, #0x54]
	ldr r0, [r4, #0x54]
	subs r7, r1, r0
	ldr r1, [r3, #0x58]
	ldr r0, [r4, #0x58]
	subs r6, r1, r0
	adds r0, r7, #0
	muls r0, r7, r0
	adds r1, r6, #0
	muls r1, r6, r1
	adds r0, r0, r1
	str r3, [sp]
	bl Sqrt
	lsls r0, r0, #0x10
	lsrs r5, r0, #0x10
	ldr r3, [sp]
	cmp r5, #0
	beq _080826A4
	lsls r0, r7, #8
	adds r1, r5, #0
	bl __divsi3
	adds r7, r0, #0
	lsls r0, r6, #8
	adds r1, r5, #0
	bl __divsi3
	adds r6, r0, #0
	mov r1, r8
	ldr r0, [r1, #0x64]
	subs r5, r5, r0
	lsrs r0, r5, #0x1f
	adds r0, r5, r0
	asrs r5, r0, #1
	adds r0, r7, #0
	muls r0, r5, r0
	ldr r3, [sp]
	cmp r0, #0
	bge _0808267E
	adds r0, #0xff
_0808267E:
	asrs r7, r0, #8
	adds r0, r6, #0
	muls r0, r5, r0
	cmp r0, #0
	bge _0808268A
	adds r0, #0xff
_0808268A:
	asrs r6, r0, #8
	ldr r0, [r4, #0x54]
	adds r0, r0, r7
	str r0, [r4, #0x54]
	ldr r0, [r4, #0x58]
	adds r0, r0, r6
	str r0, [r4, #0x58]
	ldr r0, [r3, #0x54]
	subs r0, r0, r7
	str r0, [r3, #0x54]
	ldr r0, [r3, #0x58]
	subs r0, r0, r6
	str r0, [r3, #0x58]
_080826A4:
	adds r4, r3, #0
	ldr r3, [r3, #0x2c]
_080826A8:
	cmp r3, #0
	bne _0808262C
	mov r2, r8
	ldr r4, [r2, #0x2c]
	adds r1, r4, #0
	cmp r4, #0
	beq _080826F2
_080826B6:
	ldr r3, [r4, #0x54]
	ldr r0, [r4, #0x64]
	subs r7, r3, r0
	ldr r2, [r4, #0x58]
	ldr r0, [r4, #0x68]
	subs r6, r2, r0
	movs r5, #0xfa
	mov r0, sb
	cmp r0, #0
	beq _080826CC
	movs r5, #0xe1
_080826CC:
	adds r0, r7, #0
	muls r0, r5, r0
	cmp r0, #0
	bge _080826D6
	adds r0, #0xff
_080826D6:
	asrs r0, r0, #8
	str r0, [r4, #0x5c]
	adds r0, r6, #0
	muls r0, r5, r0
	cmp r0, #0
	bge _080826E4
	adds r0, #0xff
_080826E4:
	asrs r0, r0, #8
	str r0, [r4, #0x60]
	str r3, [r4, #0x64]
	str r2, [r4, #0x68]
	ldr r4, [r4, #0x2c]
	cmp r4, #0
	bne _080826B6
_080826F2:
	mov r2, sb
	cmp r2, #0
	bne _080826FA
	b _08082816
_080826FA:
	adds r3, r1, #0
	cmp r3, #0
	bne _08082702
	b _08082878
_08082702:
	ldr r5, [r3, #0x54]
	mov r6, r8
	str r5, [r6, #0x54]
	ldr r3, [r3, #0x58]
	str r3, [r6, #0x58]
	mov r7, r8
	adds r7, #0x24
	ldrb r4, [r7]
	adds r0, r4, #0
	adds r0, #0x40
	lsls r1, r0, #0x18
	cmp r1, #0
	blt _08082792
	ldr r6, _0808277C @ =gSineTable
	lsls r0, r4, #1
	adds r0, r0, r6
	movs r2, #0
	ldrsh r0, [r0, r2]
	lsls r0, r0, #0xc
	rsbs r0, r0, #0
	cmp r0, #0
	bge _08082730
	adds r0, #0xff
_08082730:
	asrs r2, r0, #8
	lsrs r0, r1, #0x17
	adds r0, r0, r6
	movs r6, #0
	ldrsh r1, [r0, r6]
	lsls r0, r1, #3
	subs r0, r0, r1
	lsls r0, r0, #1
	adds r6, r2, r0
	adds r1, r3, r6
	adds r0, r5, #0
	bl Collision_PushOutUp
	adds r5, r0, #0
	cmp r5, #0
	bge _0808278C
	ldr r2, _08082780 @ =gRng
	ldr r1, [r2]
	ldr r0, _08082784 @ =0x000343FD
	muls r0, r1, r0
	ldr r1, _08082788 @ =0x00269EC3
	adds r0, r0, r1
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r2]
	lsrs r0, r0, #0x11
	movs r1, #6
	bl __umodsi3
	adds r0, r4, r0
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	adds r0, r5, #0
	adds r0, #0xff
	asrs r0, r0, #8
	subs r0, r4, r0
	b _080827F8
	.align 2, 0
_0808277C: .4byte gSineTable
_08082780: .4byte gRng
_08082784: .4byte 0x000343FD
_08082788: .4byte 0x00269EC3
_0808278C:
	subs r0, r4, #2
	strb r0, [r7]
	b _08082878
_08082792:
	ldr r6, _08082800 @ =gSineTable
	lsls r0, r4, #1
	adds r0, r0, r6
	movs r2, #0
	ldrsh r0, [r0, r2]
	lsls r0, r0, #0xc
	rsbs r0, r0, #0
	cmp r0, #0
	bge _080827A6
	adds r0, #0xff
_080827A6:
	asrs r2, r0, #8
	lsrs r0, r1, #0x17
	adds r0, r0, r6
	movs r6, #0
	ldrsh r1, [r0, r6]
	lsls r0, r1, #3
	subs r0, r0, r1
	lsls r0, r0, #9
	rsbs r0, r0, #0
	cmp r0, #0
	bge _080827BE
	adds r0, #0xff
_080827BE:
	asrs r0, r0, #8
	adds r6, r2, r0
	adds r1, r3, r6
	adds r0, r5, #0
	bl Collision_PushOutUp
	adds r5, r0, #0
	cmp r5, #0
	bge _08082810
	ldr r2, _08082804 @ =gRng
	ldr r1, [r2]
	ldr r0, _08082808 @ =0x000343FD
	muls r0, r1, r0
	ldr r1, _0808280C @ =0x00269EC3
	adds r0, r0, r1
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r2]
	lsrs r0, r0, #0x11
	movs r1, #6
	bl __umodsi3
	subs r0, r4, r0
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	adds r0, r5, #0
	adds r0, #0xff
	asrs r0, r0, #8
	adds r0, r4, r0
_080827F8:
	strb r0, [r7]
	movs r0, #1
	b _0808287A
	.align 2, 0
_08082800: .4byte gSineTable
_08082804: .4byte gRng
_08082808: .4byte 0x000343FD
_0808280C: .4byte 0x00269EC3
_08082810:
	adds r0, r4, #2
	strb r0, [r7]
	b _08082878
_08082816:
	adds r3, r1, #0
	cmp r3, #0
	beq _08082878
	ldr r4, [r3, #0x2c]
	cmp r4, #0
	beq _08082878
	ldr r1, [r4, #0x54]
	ldr r0, [r3, #0x54]
	subs r7, r1, r0
	ldr r1, [r4, #0x58]
	ldr r0, [r3, #0x58]
	subs r6, r1, r0
	lsls r0, r7, #8
	asrs r0, r0, #0x10
	lsls r1, r6, #8
	asrs r1, r1, #0x10
	str r3, [sp]
	bl ArcTan2
	lsls r0, r0, #0x10
	lsrs r4, r0, #0x18
	mov r0, r8
	adds r0, #0x24
	strb r4, [r0]
	ldr r3, [sp]
	ldr r1, [r3, #0x54]
	mov r2, r8
	str r1, [r2, #0x54]
	ldr r2, _08082888 @ =gSineTable
	adds r0, r4, #0
	adds r0, #0x40
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r2
	movs r5, #0
	ldrsh r0, [r0, r5]
	lsls r0, r0, #2
	subs r1, r1, r0
	mov r6, r8
	str r1, [r6, #0x54]
	ldr r1, [r3, #0x58]
	str r1, [r6, #0x58]
	lsls r0, r4, #1
	adds r0, r0, r2
	movs r2, #0
	ldrsh r0, [r0, r2]
	lsls r0, r0, #2
	subs r1, r1, r0
	str r1, [r6, #0x58]
_08082878:
	movs r0, #0
_0808287A:
	add sp, #4
	pop {r3, r4}
	mov r8, r3
	mov sb, r4
	pop {r4, r5, r6, r7}
	pop {r1}
	bx r1
	.align 2, 0
_08082888: .4byte gSineTable
