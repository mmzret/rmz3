	push {r4, r5, r6, r7, lr}
	sub sp, #8
	adds r7, r0, #0
	ldrb r0, [r7, #0xe]
	cmp r0, #9
	bhi _080B0388
	ldr r0, [r7, #0x28]
	ldrb r0, [r0, #0xc]
	cmp r0, #1
	bls _080B0388
	movs r0, #0xa
	strb r0, [r7, #0xe]
_080B0388:
	ldrb r0, [r7, #0xe]
	cmp r0, #0x10
	bls _080B0390
	b _080B07BA
_080B0390:
	lsls r0, r0, #2
	ldr r1, _080B039C @ =_080B03A0
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080B039C: .4byte _080B03A0
_080B03A0: @ jump table
	.4byte _080B03E4 @ case 0
	.4byte _080B0460 @ case 1
	.4byte _080B055C @ case 2
	.4byte _080B05E4 @ case 3
	.4byte _080B06A4 @ case 4
	.4byte _080B07BA @ case 5
	.4byte _080B07BA @ case 6
	.4byte _080B07BA @ case 7
	.4byte _080B07BA @ case 8
	.4byte _080B07BA @ case 9
	.4byte _080B06FC @ case 10
	.4byte _080B0706 @ case 11
	.4byte _080B07BA @ case 12
	.4byte _080B07BA @ case 13
	.4byte _080B07BA @ case 14
	.4byte _080B0754 @ case 15
	.4byte _080B0776 @ case 16
_080B03E4:
	adds r0, r7, #0
	bl Entity_InitSprite
	adds r0, r7, #0
	bl Entity_InitCharaSprite
	ldrb r1, [r7, #0xa]
	movs r0, #2
	movs r6, #0
	orrs r0, r1
	movs r1, #1
	orrs r0, r1
	movs r1, #4
	orrs r0, r1
	strb r0, [r7, #0xa]
	adds r4, r7, #0
	adds r4, #0x74
	ldr r1, _080B04C4 @ =sOmegaZXProjHitboxDefs+(24*18)
	adds r5, r7, #0
	adds r5, #0x54
	adds r0, r4, #0
	adds r2, r5, #0
	movs r3, #2
	bl Hitbox_InitBody
	str r7, [r4, #0x2c]
	str r6, [r4, #0x24]
	adds r1, r7, #0
	adds r1, #0x25
	movs r0, #0x11
	strb r0, [r1]
	ldr r1, _080B04C8 @ =0x0000B901
	adds r0, r7, #0
	bl Entity_SetMotion
	adds r0, r7, #0
	adds r1, r5, #0
	movs r2, #2
	bl CreateOmegaZXProj
	movs r0, #0x99
	lsls r0, r0, #1
	bl PlaySound
	ldr r2, [r7, #0x28]
	ldr r0, [r2, #0x54]
	ldr r1, [r7, #0x54]
	adds r0, r0, r1
	str r0, [r7, #0x64]
	str r0, [r7, #0x54]
	ldr r0, [r2, #0x58]
	ldr r1, [r7, #0x58]
	adds r0, r0, r1
	str r0, [r7, #0x68]
	str r0, [r7, #0x58]
	movs r0, #0xff
	strb r0, [r7, #0x12]
	movs r0, #1
	strb r0, [r7, #0x13]
	ldrb r0, [r7, #0xe]
	adds r0, #1
	strb r0, [r7, #0xe]
_080B0460:
	ldrb r0, [r7, #0x13]
	cmp r0, #0
	beq _080B0500
	subs r0, #1
	strb r0, [r7, #0x13]
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _080B0500
	ldr r0, _080B04CC @ =pZero2
	ldr r1, [r0]
	ldr r2, [r1, #0x54]
	ldr r0, [r7, #0x54]
	subs r2, r2, r0
	str r2, [sp]
	ldr r0, [r7, #0x58]
	movs r3, #0xa0
	lsls r3, r3, #3
	adds r0, r0, r3
	ldr r1, [r1, #0x58]
	subs r1, r1, r0
	str r1, [sp, #4]
	cmp r2, #0
	bne _080B0492
	cmp r1, #0
	beq _080B04D0
_080B0492:
	ldr r1, [sp]
	adds r0, r1, #0
	muls r0, r1, r0
	ldr r2, [sp, #4]
	adds r1, r2, #0
	muls r1, r2, r1
	adds r0, r0, r1
	bl Sqrt
	adds r4, r0, #0
	lsls r4, r4, #0x10
	lsrs r4, r4, #0x10
	ldr r3, [sp]
	lsls r0, r3, #8
	adds r1, r4, #0
	bl __divsi3
	str r0, [sp]
	ldr r1, [sp, #4]
	lsls r0, r1, #8
	adds r1, r4, #0
	bl __divsi3
	b _080B04D6
	.align 2, 0
_080B04C4: .4byte sOmegaZXProjHitboxDefs+(24*18)
_080B04C8: .4byte 0x0000B901
_080B04CC: .4byte pZero2
_080B04D0:
	movs r0, #0x80
	lsls r0, r0, #1
	str r0, [sp]
_080B04D6:
	str r0, [sp, #4]
	ldr r2, [sp]
	lsls r0, r2, #2
	adds r0, r0, r2
	lsls r0, r0, #6
	asrs r0, r0, #8
	str r0, [r7, #0x5c]
	ldr r3, [sp, #4]
	cmp r3, #0
	bge _080B04F0
	lsls r0, r3, #1
	adds r0, r0, r3
	b _080B04F6
_080B04F0:
	ldr r1, [sp, #4]
	lsls r0, r1, #2
	adds r0, r0, r1
_080B04F6:
	lsls r0, r0, #6
	asrs r0, r0, #8
	str r0, [r7, #0x60]
	movs r0, #0x18
	strb r0, [r7, #0x13]
_080B0500:
	ldr r0, _080B0540 @ =pZero2
	ldr r0, [r0]
	ldrb r1, [r0, #0xa]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	bne _080B0512
	movs r0, #0x18
	strb r0, [r7, #0x13]
_080B0512:
	ldr r0, [r7, #0x54]
	ldr r1, [r7, #0x5c]
	adds r0, r0, r1
	str r0, [r7, #0x54]
	ldr r0, [r7, #0x58]
	ldr r1, [r7, #0x60]
	adds r0, r0, r1
	str r0, [r7, #0x58]
	adds r0, r7, #0
	bl Entity_UpdateMotion
	adds r0, r7, #0
	adds r0, #0x8c
	ldr r0, [r0]
	movs r1, #0x80
	lsls r1, r1, #4
	ands r0, r1
	cmp r0, #0
	beq _080B0544
	ldrb r0, [r7, #0xe]
	adds r0, #1
	strb r0, [r7, #0xe]
	b _080B07BA
	.align 2, 0
_080B0540: .4byte pZero2
_080B0544:
	ldrb r0, [r7, #0x12]
	cmp r0, #0
	beq _080B0556
	subs r0, #1
	strb r0, [r7, #0x12]
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _080B0556
	b _080B07BA
_080B0556:
	movs r0, #0xa
	strb r0, [r7, #0xe]
	b _080B07BA
_080B055C:
	movs r6, #0
	ldr r1, [r7, #0x64]
	ldr r0, [r7, #0x54]
	subs r1, r1, r0
	adds r4, r1, #0
	ldr r2, [r7, #0x68]
	ldr r0, [r7, #0x58]
	subs r2, r2, r0
	adds r5, r2, #0
	cmp r1, #0
	bne _080B0576
	cmp r2, #0
	beq _080B059E
_080B0576:
	adds r0, r4, #0
	muls r0, r4, r0
	adds r1, r5, #0
	muls r1, r5, r1
	adds r0, r0, r1
	bl Sqrt
	lsls r0, r0, #0x10
	lsrs r6, r0, #0x10
	lsls r0, r4, #8
	adds r1, r6, #0
	bl __divsi3
	adds r4, r0, #0
	lsls r0, r5, #8
	adds r1, r6, #0
	bl __divsi3
	adds r5, r0, #0
	b _080B05A2
_080B059E:
	movs r4, #0x80
	lsls r4, r4, #1
_080B05A2:
	lsls r0, r4, #8
	asrs r0, r0, #8
	str r0, [r7, #0x5c]
	lsls r0, r5, #8
	asrs r0, r0, #8
	str r0, [r7, #0x60]
	str r6, [r7, #0x64]
	movs r0, #0x80
	lsls r0, r0, #1
	str r0, [r7, #0x68]
	adds r3, r7, #0
	adds r3, #0xb4
	ldr r0, _080B063C @ =pZero2
	ldr r2, [r0]
	ldr r0, [r2, #0x54]
	ldr r1, [r7, #0x54]
	subs r0, r0, r1
	str r0, [r3]
	adds r3, #4
	ldr r0, [r2, #0x58]
	ldr r1, [r7, #0x58]
	subs r0, r0, r1
	str r0, [r3]
	adds r0, r7, #0
	adds r0, #0x74
	ldr r1, _080B0640 @ =sOmegaZXProjHitboxDefs+(24*19)
	bl Hitbox_SetDefs
	movs r0, #0x3c
	strb r0, [r7, #0x12]
	ldrb r0, [r7, #0xe]
	adds r0, #1
	strb r0, [r7, #0xe]
_080B05E4:
	ldr r1, [r7, #0x54]
	ldr r0, [r7, #0x5c]
	adds r3, r1, r0
	str r3, [r7, #0x54]
	ldr r1, [r7, #0x58]
	ldr r0, [r7, #0x60]
	adds r1, r1, r0
	str r1, [r7, #0x58]
	ldr r0, _080B0644 @ =gStageRun+232
	ldr r0, [r0, #0x3c]
	ldr r2, _080B0648 @ =0x000027FF
	adds r0, r0, r2
	cmp r1, r0
	bge _080B064C
	adds r3, r7, #0
	adds r3, #0xb4
	ldr r1, [r3]
	rsbs r0, r1, #0
	lsls r0, r0, #4
	asrs r0, r0, #8
	adds r1, r1, r0
	str r1, [r3]
	adds r2, r7, #0
	adds r2, #0xb8
	ldr r1, [r2]
	movs r0, #0x80
	lsls r0, r0, #5
	subs r0, r0, r1
	lsls r0, r0, #4
	asrs r0, r0, #8
	adds r1, r1, r0
	str r1, [r2]
	ldr r0, _080B063C @ =pZero2
	ldr r4, [r0]
	ldr r0, [r7, #0x54]
	ldr r1, [r3]
	adds r0, r0, r1
	str r0, [r4, #0x54]
	ldr r0, [r7, #0x58]
	ldr r1, [r2]
	adds r0, r0, r1
	str r0, [r4, #0x58]
	b _080B0666
	.align 2, 0
_080B063C: .4byte pZero2
_080B0640: .4byte sOmegaZXProjHitboxDefs+(24*19)
_080B0644: .4byte gStageRun+232
_080B0648: .4byte 0x000027FF
_080B064C:
	ldr r0, _080B069C @ =pZero2
	ldr r2, [r0]
	adds r0, r7, #0
	adds r0, #0xb4
	ldr r0, [r0]
	adds r0, r3, r0
	str r0, [r2, #0x54]
	adds r1, r7, #0
	adds r1, #0xb8
	ldr r0, [r7, #0x58]
	ldr r1, [r1]
	adds r0, r0, r1
	str r0, [r2, #0x58]
_080B0666:
	adds r0, r7, #0
	bl Entity_UpdateMotion
	ldr r0, [r7, #0x64]
	ldr r1, [r7, #0x68]
	subs r0, r0, r1
	str r0, [r7, #0x64]
	cmp r0, #0
	bgt _080B0688
	adds r0, r7, #0
	adds r0, #0x74
	ldr r1, _080B06A0 @ =sOmegaZXProjHitboxDefs+(24*20)
	bl Hitbox_SetDefs
	ldrb r0, [r7, #0xe]
	adds r0, #1
	strb r0, [r7, #0xe]
_080B0688:
	ldrb r0, [r7, #0x12]
	cmp r0, #0
	beq _080B06E2
	subs r0, #1
	strb r0, [r7, #0x12]
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _080B069A
	b _080B07BA
_080B069A:
	b _080B06E2
	.align 2, 0
_080B069C: .4byte pZero2
_080B06A0: .4byte sOmegaZXProjHitboxDefs+(24*20)
_080B06A4:
	adds r3, r7, #0
	adds r3, #0xb4
	ldr r1, [r3]
	rsbs r0, r1, #0
	lsls r0, r0, #4
	asrs r0, r0, #8
	adds r1, r1, r0
	str r1, [r3]
	adds r2, r7, #0
	adds r2, #0xb8
	ldr r1, [r2]
	movs r0, #0x80
	lsls r0, r0, #5
	subs r0, r0, r1
	lsls r0, r0, #4
	asrs r0, r0, #8
	adds r1, r1, r0
	str r1, [r2]
	ldr r0, _080B06F8 @ =pZero2
	ldr r4, [r0]
	ldr r0, [r7, #0x54]
	ldr r1, [r3]
	adds r0, r0, r1
	str r0, [r4, #0x54]
	ldr r0, [r7, #0x58]
	ldr r1, [r2]
	adds r0, r0, r1
	str r0, [r4, #0x58]
	adds r0, r7, #0
	bl Entity_UpdateMotion
_080B06E2:
	adds r0, r7, #0
	adds r0, #0x8c
	ldr r0, [r0]
	movs r1, #0x80
	lsls r1, r1, #4
	ands r0, r1
	cmp r0, #0
	bne _080B07BA
	movs r0, #0xf
	strb r0, [r7, #0xe]
	b _080B07BA
	.align 2, 0
_080B06F8: .4byte pZero2
_080B06FC:
	movs r0, #0x1a
	strb r0, [r7, #0x12]
	ldrb r0, [r7, #0xe]
	adds r0, #1
	strb r0, [r7, #0xe]
_080B0706:
	ldr r0, [r7, #0x54]
	ldr r1, [r7, #0x5c]
	adds r0, r0, r1
	str r0, [r7, #0x54]
	ldr r0, [r7, #0x58]
	ldr r1, [r7, #0x60]
	adds r0, r0, r1
	str r0, [r7, #0x58]
	adds r0, r7, #0
	bl Entity_UpdateMotion
	adds r0, r7, #0
	adds r0, #0x8c
	ldr r0, [r0]
	movs r1, #0x80
	lsls r1, r1, #4
	ands r0, r1
	cmp r0, #0
	beq _080B0732
	movs r0, #2
	strb r0, [r7, #0xe]
	b _080B07BA
_080B0732:
	ldr r0, _080B0750 @ =gStageRun+232
	adds r1, r7, #0
	adds r1, #0x54
	bl Camera_GetDistance
	cmp r0, #0
	beq _080B07BA
	ldrb r0, [r7, #0x12]
	cmp r0, #0
	beq _080B07A8
	subs r0, #1
	strb r0, [r7, #0x12]
	lsls r0, r0, #0x18
	b _080B07A4
	.align 2, 0
_080B0750: .4byte gStageRun+232
_080B0754:
	adds r0, r7, #0
	adds r0, #0x8c
	movs r1, #0
	str r1, [r0]
	adds r0, #4
	str r1, [r0]
	adds r0, #4
	strb r1, [r0]
	ldrb r1, [r7, #0xa]
	movs r0, #0xfb
	ands r0, r1
	strb r0, [r7, #0xa]
	movs r0, #0x1e
	strb r0, [r7, #0x12]
	ldrb r0, [r7, #0xe]
	adds r0, #1
	strb r0, [r7, #0xe]
_080B0776:
	adds r0, r7, #0
	bl Entity_UpdateMotion
	ldrb r0, [r7, #0x12]
	cmp r0, #0
	beq _080B0786
	subs r0, #1
	strb r0, [r7, #0x12]
_080B0786:
	ldrb r1, [r7, #0x12]
	movs r0, #1
	ands r0, r1
	adds r2, r1, #0
	cmp r0, #0
	beq _080B079A
	ldrb r1, [r7, #0xa]
	movs r0, #1
	orrs r0, r1
	b _080B07A0
_080B079A:
	ldrb r1, [r7, #0xa]
	movs r0, #0xfe
	ands r0, r1
_080B07A0:
	strb r0, [r7, #0xa]
	lsls r0, r2, #0x18
_080B07A4:
	cmp r0, #0
	bne _080B07BA
_080B07A8:
	ldr r1, _080B07C4 @ =gProjectileFnTable
	ldrb r0, [r7, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r7, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r7, #0x14]
_080B07BA:
	add sp, #8
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080B07C4: .4byte gProjectileFnTable
