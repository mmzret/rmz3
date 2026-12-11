	push {r4, r5, r6, r7, lr}
	adds r4, r0, #0
	ldr r5, [r4, #0x28]
	ldrb r0, [r5, #0xc]
	cmp r0, #1
	bls _080B51A8
	ldrb r1, [r4, #0x12]
	cmp r1, #0xf
	bls _080B51A8
	movs r0, #0xf
	ands r0, r1
	strb r0, [r4, #0x12]
_080B51A8:
	ldrb r0, [r4, #0x12]
	subs r1, r0, #1
	strb r1, [r4, #0x12]
	adds r0, r4, #0
	adds r0, #0x78
	ldrb r0, [r0]
	lsls r2, r0, #0x18
	lsls r0, r1, #0x18
	lsrs r3, r0, #0x18
	lsrs r0, r2, #0x19
	cmp r3, r0
	bhi _080B51D6
	lsrs r0, r2, #0x1a
	cmp r3, r0
	bls _080B51CE
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	beq _080B51D6
_080B51CE:
	movs r0, #3
	ands r1, r0
	cmp r1, #0
	bne _080B51DE
_080B51D6:
	ldrb r1, [r4, #0xa]
	movs r0, #1
	orrs r0, r1
	b _080B51E4
_080B51DE:
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
_080B51E4:
	strb r0, [r4, #0xa]
	ldrb r3, [r5, #0xa]
	movs r0, #0x40
	ands r0, r3
	mov ip, r3
	cmp r0, #0
	beq _080B5274
	adds r0, r5, #0
	adds r0, #0x24
	ldrb r1, [r0]
	ldr r2, _080B522C @ =gSineTable
	movs r0, #0xff
	subs r0, r0, r1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r2
	movs r6, #0
	ldrsh r7, [r0, r6]
	movs r0, #0x3f
	subs r0, r0, r1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r2
	movs r1, #0
	ldrsh r6, [r0, r1]
	movs r0, #0x30
	ands r0, r3
	lsrs r0, r0, #4
	movs r1, #1
	ands r0, r1
	cmp r0, #0
	beq _080B5230
	ldr r0, [r4, #0x74]
	rsbs r3, r0, #0
	b _080B5232
	.align 2, 0
_080B522C: .4byte gSineTable
_080B5230:
	ldr r3, [r4, #0x74]
_080B5232:
	movs r0, #0x30
	mov r1, ip
	ands r0, r1
	lsrs r0, r0, #4
	movs r1, #2
	ands r0, r1
	cmp r0, #0
	beq _080B5248
	ldr r0, [r4, #0x78]
	rsbs r2, r0, #0
	b _080B524A
_080B5248:
	ldr r2, [r4, #0x78]
_080B524A:
	adds r0, r6, #0
	muls r0, r3, r0
	asrs r0, r0, #8
	ldr r1, [r5, #0x54]
	adds r1, r1, r0
	adds r0, r7, #0
	muls r0, r2, r0
	asrs r0, r0, #8
	adds r1, r1, r0
	str r1, [r4, #0x54]
	adds r0, r7, #0
	muls r0, r3, r0
	asrs r0, r0, #8
	ldr r1, [r5, #0x58]
	subs r1, r1, r0
	adds r0, r6, #0
	muls r0, r2, r0
	asrs r0, r0, #8
	adds r1, r1, r0
	str r1, [r4, #0x58]
	b _080B52B2
_080B5274:
	movs r0, #0x30
	ands r0, r3
	lsrs r0, r0, #4
	movs r1, #1
	ands r0, r1
	cmp r0, #0
	beq _080B528A
	ldr r0, [r5, #0x54]
	ldr r1, [r4, #0x74]
	subs r0, r0, r1
	b _080B5290
_080B528A:
	ldr r0, [r5, #0x54]
	ldr r1, [r4, #0x74]
	adds r0, r0, r1
_080B5290:
	str r0, [r4, #0x54]
	ldrb r0, [r5, #0xa]
	movs r1, #0x30
	ands r1, r0
	lsrs r1, r1, #4
	movs r0, #2
	ands r1, r0
	cmp r1, #0
	beq _080B52AA
	ldr r0, [r5, #0x58]
	ldr r1, [r4, #0x78]
	subs r0, r0, r1
	b _080B52B0
_080B52AA:
	ldr r0, [r5, #0x58]
	ldr r1, [r4, #0x78]
	adds r0, r0, r1
_080B52B0:
	str r0, [r4, #0x58]
_080B52B2:
	adds r0, r4, #0
	bl Entity_UpdateMotion
	ldrb r0, [r4, #0x12]
	cmp r0, #0
	beq _080B52C4
	ldrb r0, [r5, #0xc]
	cmp r0, #2
	bls _080B52D6
_080B52C4:
	ldr r1, _080B52DC @ =gVFXFnTable
	ldrb r0, [r4, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r4, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r4, #0x14]
_080B52D6:
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080B52DC: .4byte gVFXFnTable
