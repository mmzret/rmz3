	push {r4, r5, r6, r7, lr}
	mov r7, r8
	push {r7}
	adds r4, r0, #0
	ldr r5, [r4, #0x28]
	ldrb r0, [r5, #0xc]
	cmp r0, #4
	bne _080817F4
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r2, #0
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r4, #0xa]
	adds r0, r4, #0
	adds r0, #0x8c
	str r2, [r0]
	adds r0, #4
	str r2, [r0]
	adds r0, #4
	strb r2, [r0]
	ldrb r1, [r4, #0xa]
	movs r0, #0xfb
	ands r0, r1
	strb r0, [r4, #0xa]
	ldr r1, _080817F0 @ =gEnemyFnTable
	ldrb r0, [r4, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #3
	str r1, [r4, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #0xc]
	str r0, [r4, #0x14]
	b _080818A0
	.align 2, 0
_080817F0: .4byte gEnemyFnTable
_080817F4:
	ldrb r0, [r4, #0xe]
	cmp r0, #0
	beq _08081800
	cmp r0, #1
	beq _08081818
	b _080818A0
_08081800:
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
	strb r0, [r4, #0xa]
	adds r0, r4, #0
	adds r0, #0x74
	ldr r1, _080818AC @ =sPantheonAquaModObjHitboxDefs+24
	bl Hitbox_SetDefs
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_08081818:
	ldr r0, _080818B0 @ =pZero2
	ldr r1, [r0]
	ldr r0, [r1, #0x54]
	ldr r6, [r5, #0x54]
	subs r3, r0, r6
	ldr r0, [r5, #0x58]
	movs r2, #0xc0
	lsls r2, r2, #5
	adds r0, r0, r2
	ldr r1, [r1, #0x58]
	subs r1, r1, r0
	mov ip, r1
	adds r0, r5, #0
	adds r0, #0xb4
	ldrb r1, [r0]
	adds r0, #1
	ldrb r0, [r0]
	adds r1, r1, r0
	lsrs r1, r1, #1
	ldr r2, _080818B4 @ =gSineTable
	adds r0, r1, #0
	adds r0, #0x40
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r2
	mov r8, r0
	movs r7, #0
	ldrsh r0, [r0, r7]
	mov r8, r0
	lsls r1, r1, #1
	adds r1, r1, r2
	movs r0, #0
	ldrsh r2, [r1, r0]
	mov r0, r8
	muls r0, r3, r0
	cmp r0, #0
	bge _08081864
	adds r0, #0xff
_08081864:
	asrs r3, r0, #8
	mov r0, ip
	muls r0, r2, r0
	cmp r0, #0
	bge _08081870
	adds r0, #0xff
_08081870:
	asrs r0, r0, #8
	adds r3, r3, r0
	cmp r3, #0
	bge _0808187A
	movs r3, #0
_0808187A:
	str r6, [r4, #0x54]
	mov r0, r8
	muls r0, r3, r0
	cmp r0, #0
	bge _08081886
	adds r0, #0xff
_08081886:
	asrs r0, r0, #8
	adds r0, r6, r0
	str r0, [r4, #0x54]
	ldr r1, [r5, #0x58]
	str r1, [r4, #0x58]
	adds r0, r2, #0
	muls r0, r3, r0
	cmp r0, #0
	bge _0808189A
	adds r0, #0xff
_0808189A:
	asrs r0, r0, #8
	adds r0, r1, r0
	str r0, [r4, #0x58]
_080818A0:
	pop {r3}
	mov r8, r3
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080818AC: .4byte sPantheonAquaModObjHitboxDefs+24
_080818B0: .4byte pZero2
_080818B4: .4byte gSineTable
