	push {r4, r5, r6, r7, lr}
	adds r4, r0, #0
	ldr r5, [r4, #0x28]
	ldrb r0, [r5, #0xc]
	cmp r0, #1
	bls _080B4E90
	ldrb r1, [r4, #0x12]
	cmp r1, #0xf
	bls _080B4E90
	movs r0, #0xf
	ands r0, r1
	strb r0, [r4, #0x12]
_080B4E90:
	ldrb r0, [r4, #0x12]
	subs r2, r0, #1
	strb r2, [r4, #0x12]
	ldr r0, _080B4ED4 @ =gElFxManager
	ldr r0, [r0]
	ldr r1, _080B4ED8 @ =0x00FF00FF
	ands r0, r1
	cmp r0, #2
	bne _080B4EE6
	adds r0, r4, #0
	adds r0, #0x78
	ldrb r0, [r0]
	lsls r1, r0, #0x18
	lsls r0, r2, #0x18
	lsrs r3, r0, #0x18
	lsrs r0, r1, #0x19
	cmp r3, r0
	bhi _080B4ECA
	lsrs r0, r1, #0x1a
	cmp r3, r0
	bls _080B4EC2
	movs r0, #1
	ands r0, r2
	cmp r0, #0
	beq _080B4ECA
_080B4EC2:
	movs r0, #3
	ands r2, r0
	cmp r2, #0
	bne _080B4EDC
_080B4ECA:
	ldrb r1, [r4, #0xa]
	movs r0, #1
	orrs r0, r1
	strb r0, [r4, #0xa]
	b _080B4F08
	.align 2, 0
_080B4ED4: .4byte gElFxManager
_080B4ED8: .4byte 0x00FF00FF
_080B4EDC:
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
	strb r0, [r4, #0xa]
	b _080B4F08
_080B4EE6:
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r4, #0xa]
	ldr r1, _080B4F04 @ =gVFXFnTable
	ldrb r0, [r4, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #3
	str r1, [r4, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #0xc]
	b _080B4FF4
	.align 2, 0
_080B4F04: .4byte gVFXFnTable
_080B4F08:
	ldrb r3, [r5, #0xa]
	movs r0, #0x40
	ands r0, r3
	mov ip, r3
	cmp r0, #0
	beq _080B4F94
	adds r0, r5, #0
	adds r0, #0x24
	ldrb r1, [r0]
	ldr r2, _080B4F4C @ =gSineTable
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
	beq _080B4F50
	ldr r0, [r4, #0x74]
	rsbs r3, r0, #0
	b _080B4F52
	.align 2, 0
_080B4F4C: .4byte gSineTable
_080B4F50:
	ldr r3, [r4, #0x74]
_080B4F52:
	movs r0, #0x30
	mov r1, ip
	ands r0, r1
	lsrs r0, r0, #4
	movs r1, #2
	ands r0, r1
	cmp r0, #0
	beq _080B4F68
	ldr r0, [r4, #0x78]
	rsbs r2, r0, #0
	b _080B4F6A
_080B4F68:
	ldr r2, [r4, #0x78]
_080B4F6A:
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
	b _080B4FD2
_080B4F94:
	movs r0, #0x30
	ands r0, r3
	lsrs r0, r0, #4
	movs r1, #1
	ands r0, r1
	cmp r0, #0
	beq _080B4FAA
	ldr r0, [r5, #0x54]
	ldr r1, [r4, #0x74]
	subs r0, r0, r1
	b _080B4FB0
_080B4FAA:
	ldr r0, [r5, #0x54]
	ldr r1, [r4, #0x74]
	adds r0, r0, r1
_080B4FB0:
	str r0, [r4, #0x54]
	ldrb r0, [r5, #0xa]
	movs r1, #0x30
	ands r1, r0
	lsrs r1, r1, #4
	movs r0, #2
	ands r1, r0
	cmp r1, #0
	beq _080B4FCA
	ldr r0, [r5, #0x58]
	ldr r1, [r4, #0x78]
	subs r0, r0, r1
	b _080B4FD0
_080B4FCA:
	ldr r0, [r5, #0x58]
	ldr r1, [r4, #0x78]
	adds r0, r0, r1
_080B4FD0:
	str r0, [r4, #0x58]
_080B4FD2:
	adds r0, r4, #0
	bl Entity_UpdateMotion
	ldrb r0, [r4, #0x12]
	cmp r0, #0
	beq _080B4FE4
	ldrb r0, [r5, #0xc]
	cmp r0, #2
	bls _080B4FF6
_080B4FE4:
	ldr r1, _080B4FFC @ =gVFXFnTable
	ldrb r0, [r4, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r4, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
_080B4FF4:
	str r0, [r4, #0x14]
_080B4FF6:
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080B4FFC: .4byte gVFXFnTable
