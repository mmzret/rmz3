	push {r4, r5, r6, r7, lr}
	adds r4, r0, #0
	ldr r6, [r4, #0x28]
	ldrb r0, [r6, #0xc]
	cmp r0, #1
	bls _080B4BA8
	ldrb r1, [r4, #0x12]
	cmp r1, #0xf
	bls _080B4BA8
	movs r0, #0xf
	ands r0, r1
	strb r0, [r4, #0x12]
_080B4BA8:
	ldrb r0, [r4, #0x12]
	subs r2, r0, #1
	strb r2, [r4, #0x12]
	ldr r0, _080B4BEC @ =gElFxManager
	ldr r1, [r0]
	ldr r0, _080B4BF0 @ =0x00FF00FF
	ands r1, r0
	cmp r1, #1
	bne _080B4BFE
	adds r0, r4, #0
	adds r0, #0x78
	ldrb r0, [r0]
	lsls r3, r0, #0x18
	lsls r0, r2, #0x18
	lsrs r5, r0, #0x18
	lsrs r0, r3, #0x19
	cmp r5, r0
	bhi _080B4BE2
	lsrs r0, r3, #0x1a
	cmp r5, r0
	bls _080B4BDA
	ands r1, r2
	lsls r0, r1, #0x18
	cmp r0, #0
	beq _080B4BE2
_080B4BDA:
	movs r0, #3
	ands r2, r0
	cmp r2, #0
	bne _080B4BF4
_080B4BE2:
	ldrb r1, [r4, #0xa]
	movs r0, #1
	orrs r0, r1
	strb r0, [r4, #0xa]
	b _080B4C20
	.align 2, 0
_080B4BEC: .4byte gElFxManager
_080B4BF0: .4byte 0x00FF00FF
_080B4BF4:
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
	strb r0, [r4, #0xa]
	b _080B4C20
_080B4BFE:
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r4, #0xa]
	ldr r1, _080B4C1C @ =gVFXFnTable
	ldrb r0, [r4, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #3
	str r1, [r4, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #0xc]
	b _080B4D24
	.align 2, 0
_080B4C1C: .4byte gVFXFnTable
_080B4C20:
	movs r0, #8
	ldrsb r0, [r6, r0]
	cmp r0, #2
	beq _080B4C2E
	ldrb r0, [r6, #9]
	cmp r0, #0xd
	bne _080B4C38
_080B4C2E:
	ldr r0, [r6, #0x54]
	ldr r1, [r4, #0x74]
	adds r0, r0, r1
	str r0, [r4, #0x54]
	b _080B4CFA
_080B4C38:
	ldrb r3, [r6, #0xa]
	movs r0, #0x40
	ands r0, r3
	mov ip, r3
	cmp r0, #0
	beq _080B4CC4
	adds r0, r6, #0
	adds r0, #0x24
	ldrb r1, [r0]
	ldr r2, _080B4C7C @ =gSineTable
	movs r0, #0xff
	subs r0, r0, r1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r2
	movs r5, #0
	ldrsh r7, [r0, r5]
	movs r0, #0x3f
	subs r0, r0, r1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r2
	movs r1, #0
	ldrsh r5, [r0, r1]
	movs r0, #0x30
	ands r0, r3
	lsrs r0, r0, #4
	movs r1, #1
	ands r0, r1
	cmp r0, #0
	beq _080B4C80
	ldr r0, [r4, #0x74]
	rsbs r3, r0, #0
	b _080B4C82
	.align 2, 0
_080B4C7C: .4byte gSineTable
_080B4C80:
	ldr r3, [r4, #0x74]
_080B4C82:
	movs r0, #0x30
	mov r1, ip
	ands r0, r1
	lsrs r0, r0, #4
	movs r1, #2
	ands r0, r1
	cmp r0, #0
	beq _080B4C98
	ldr r0, [r4, #0x78]
	rsbs r2, r0, #0
	b _080B4C9A
_080B4C98:
	ldr r2, [r4, #0x78]
_080B4C9A:
	adds r0, r5, #0
	muls r0, r3, r0
	asrs r0, r0, #8
	ldr r1, [r6, #0x54]
	adds r1, r1, r0
	adds r0, r7, #0
	muls r0, r2, r0
	asrs r0, r0, #8
	adds r1, r1, r0
	str r1, [r4, #0x54]
	adds r0, r7, #0
	muls r0, r3, r0
	asrs r0, r0, #8
	ldr r1, [r6, #0x58]
	subs r1, r1, r0
	adds r0, r5, #0
	muls r0, r2, r0
	asrs r0, r0, #8
	adds r1, r1, r0
	str r1, [r4, #0x58]
	b _080B4D02
_080B4CC4:
	movs r0, #0x30
	ands r0, r3
	lsrs r0, r0, #4
	movs r1, #1
	ands r0, r1
	cmp r0, #0
	beq _080B4CDA
	ldr r0, [r6, #0x54]
	ldr r1, [r4, #0x74]
	subs r0, r0, r1
	b _080B4CE0
_080B4CDA:
	ldr r0, [r6, #0x54]
	ldr r1, [r4, #0x74]
	adds r0, r0, r1
_080B4CE0:
	str r0, [r4, #0x54]
	ldrb r0, [r6, #0xa]
	movs r1, #0x30
	ands r1, r0
	lsrs r1, r1, #4
	movs r0, #2
	ands r1, r0
	cmp r1, #0
	beq _080B4CFA
	ldr r0, [r6, #0x58]
	ldr r1, [r4, #0x78]
	subs r0, r0, r1
	b _080B4D00
_080B4CFA:
	ldr r0, [r6, #0x58]
	ldr r1, [r4, #0x78]
	adds r0, r0, r1
_080B4D00:
	str r0, [r4, #0x58]
_080B4D02:
	adds r0, r4, #0
	bl Entity_UpdateMotion
	ldrb r0, [r4, #0x12]
	cmp r0, #0
	beq _080B4D14
	ldrb r0, [r6, #0xc]
	cmp r0, #2
	bls _080B4D26
_080B4D14:
	ldr r1, _080B4D2C @ =gVFXFnTable
	ldrb r0, [r4, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r4, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
_080B4D24:
	str r0, [r4, #0x14]
_080B4D26:
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080B4D2C: .4byte gVFXFnTable
