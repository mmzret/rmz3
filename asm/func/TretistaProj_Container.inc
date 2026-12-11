	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x30
	adds r4, r0, #0
	ldr r5, [r4, #0x28]
	ldrb r0, [r5, #0xc]
	cmp r0, #1
	bls _080A44E2
	adds r1, r4, #0
	adds r1, #0x54
	movs r0, #1
	bl CreateBattleVFX
	b _080A4CB8
_080A44E2:
	ldrb r0, [r5, #0xd]
	cmp r0, #0xa
	bne _080A44EC
	movs r0, #8
	strb r0, [r4, #0xe]
_080A44EC:
	ldrb r0, [r4, #0xe]
	cmp r0, #8
	bls _080A44F4
	b _080A4CCA
_080A44F4:
	lsls r0, r0, #2
	ldr r1, _080A4500 @ =_080A4504
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080A4500: .4byte _080A4504
_080A4504: @ jump table
	.4byte _080A4528 @ case 0
	.4byte _080A4588 @ case 1
	.4byte _080A45DC @ case 2
	.4byte _080A461E @ case 3
	.4byte _080A4674 @ case 4
	.4byte _080A4700 @ case 5
	.4byte _080A4B0C @ case 6
	.4byte _080A4B32 @ case 7
	.4byte _080A4B38 @ case 8
_080A4528:
	adds r1, r4, #0
	adds r1, #0x25
	movs r0, #0x19
	strb r0, [r1]
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	str r0, [r4, #0x54]
	str r1, [r4, #0x58]
	ldr r0, [r4, #0x58]
	movs r1, #0x80
	lsls r1, r1, #7
	adds r0, r0, r1
	str r0, [r4, #0x58]
	movs r1, #0xad
	lsls r1, r1, #8
	adds r0, r4, #0
	bl Entity_SetMotion
	ldrb r0, [r5, #0xa]
	lsrs r2, r0, #4
	movs r0, #1
	ands r2, r0
	cmp r2, #0
	beq _080A4560
	ldrb r0, [r4, #0xa]
	movs r1, #0x10
	orrs r0, r1
	b _080A4566
_080A4560:
	ldrb r1, [r4, #0xa]
	movs r0, #0xef
	ands r0, r1
_080A4566:
	strb r0, [r4, #0xa]
	adds r1, r2, #0
	adds r0, r4, #0
	adds r0, #0x4c
	strb r1, [r0]
	adds r3, r4, #0
	adds r3, #0x4a
	lsls r1, r1, #4
	ldrb r2, [r3]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_080A4588:
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	str r0, [r4, #0x54]
	str r1, [r4, #0x58]
	ldrb r1, [r4, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080A45A8
	ldr r0, [r4, #0x54]
	ldr r2, _080A45A4 @ =0xFFFFD600
	adds r0, r0, r2
	b _080A45B0
	.align 2, 0
_080A45A4: .4byte 0xFFFFD600
_080A45A8:
	ldr r0, [r4, #0x54]
	movs r1, #0xa8
	lsls r1, r1, #6
	adds r0, r0, r1
_080A45B0:
	str r0, [r4, #0x54]
	ldr r0, [r4, #0x58]
	ldr r2, _080A45D8 @ =0xFFFF9C00
	adds r0, r0, r2
	str r0, [r4, #0x58]
	adds r0, r4, #0
	bl Entity_UpdateMotion
	adds r2, r4, #0
	adds r2, #0xc0
	ldr r1, [r2]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	bne _080A45D0
	b _080A4CCA
_080A45D0:
	movs r0, #2
	rsbs r0, r0, #0
	b _080A4B26
	.align 2, 0
_080A45D8: .4byte 0xFFFF9C00
_080A45DC:
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	str r0, [r4, #0x54]
	str r1, [r4, #0x58]
	ldrb r1, [r4, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080A45FC
	ldr r0, [r4, #0x54]
	ldr r1, _080A45F8 @ =0xFFFFD600
	adds r0, r0, r1
	b _080A4604
	.align 2, 0
_080A45F8: .4byte 0xFFFFD600
_080A45FC:
	ldr r0, [r4, #0x54]
	movs r2, #0xa8
	lsls r2, r2, #6
	adds r0, r0, r2
_080A4604:
	str r0, [r4, #0x54]
	ldr r0, [r4, #0x58]
	ldr r1, _080A4638 @ =0xFFFF9C00
	adds r0, r0, r1
	str r0, [r4, #0x58]
	movs r1, #0xad
	lsls r1, r1, #8
	adds r0, r4, #0
	bl Entity_SetMotion
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_080A461E:
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	str r0, [r4, #0x54]
	str r1, [r4, #0x58]
	ldrb r1, [r4, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080A4640
	ldr r0, [r4, #0x54]
	ldr r2, _080A463C @ =0xFFFFD600
	adds r0, r0, r2
	b _080A4648
	.align 2, 0
_080A4638: .4byte 0xFFFF9C00
_080A463C: .4byte 0xFFFFD600
_080A4640:
	ldr r0, [r4, #0x54]
	movs r1, #0xa8
	lsls r1, r1, #6
	adds r0, r0, r1
_080A4648:
	str r0, [r4, #0x54]
	ldr r0, [r4, #0x58]
	ldr r2, _080A4670 @ =0xFFFF9C00
	adds r0, r0, r2
	str r0, [r4, #0x58]
	adds r0, r4, #0
	bl Entity_UpdateMotion
	adds r2, r4, #0
	adds r2, #0xc0
	ldr r1, [r2]
	movs r0, #8
	ands r0, r1
	cmp r0, #0
	bne _080A4668
	b _080A4CCA
_080A4668:
	movs r0, #9
	rsbs r0, r0, #0
	b _080A4B26
	.align 2, 0
_080A4670: .4byte 0xFFFF9C00
_080A4674:
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	str r0, [r4, #0x54]
	str r1, [r4, #0x58]
	movs r1, #0xad
	lsls r1, r1, #8
	adds r0, r4, #0
	bl Entity_SetMotion
	ldr r0, [r5, #0x58]
	ldr r1, _080A46A4 @ =0xFFFFC000
	adds r0, r0, r1
	str r0, [r4, #0x58]
	ldrb r1, [r4, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080A46B0
	ldr r0, [r4, #0x54]
	ldr r2, _080A46A8 @ =0xFFFF6800
	adds r1, r0, r2
	ldr r2, _080A46AC @ =0xFFFFE000
	b _080A46BC
	.align 2, 0
_080A46A4: .4byte 0xFFFFC000
_080A46A8: .4byte 0xFFFF6800
_080A46AC: .4byte 0xFFFFE000
_080A46B0:
	ldr r0, [r4, #0x54]
	movs r2, #0x98
	lsls r2, r2, #8
	adds r1, r0, r2
	movs r2, #0x80
	lsls r2, r2, #6
_080A46BC:
	adds r0, r0, r2
	str r0, [r4, #0x54]
	movs r0, #0x2c
	strb r0, [r4, #0x12]
	ldr r0, [r4, #0x54]
	subs r0, r1, r0
	movs r1, #0x2c
	bl __divsi3
	str r0, [r4, #0x5c]
	movs r0, #0xf2
	lsls r0, r0, #8
	ldr r1, [r5, #0x58]
	ldr r2, [r4, #0x58]
	subs r1, r1, r2
	subs r0, r0, r1
	movs r1, #0x2c
	bl __divsi3
	rsbs r0, r0, #0
	str r0, [r4, #0x60]
	movs r0, #0x2b
	strb r0, [r4, #0x12]
	adds r2, r4, #0
	adds r2, #0x54
	adds r0, r4, #0
	adds r1, r2, #0
	movs r3, #0
	bl CreateSolid13
	str r0, [r4, #0x2c]
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_080A4700:
	ldr r0, [r4, #0x60]
	adds r0, #0x40
	str r0, [r4, #0x60]
	movs r1, #0xe0
	lsls r1, r1, #3
	cmp r0, r1
	ble _080A4710
	str r1, [r4, #0x60]
_080A4710:
	ldr r0, [r4, #0x54]
	ldr r1, [r4, #0x5c]
	adds r0, r0, r1
	str r0, [r4, #0x54]
	ldr r0, [r4, #0x58]
	ldr r1, [r4, #0x60]
	adds r0, r0, r1
	str r0, [r4, #0x58]
	adds r0, r4, #0
	bl Entity_UpdateMotion
	ldr r0, [r4, #0x54]
	ldr r1, [r4, #0x58]
	bl Collision_PushOutUpTilesOnly
	adds r1, r0, #0
	cmp r1, #0
	bne _080A4736
	b _080A491C
_080A4736:
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r4, #0x58]
	ldr r0, [r4, #0x2c]
	ldrb r0, [r0, #0xc]
	cmp r0, #1
	bhi _080A4746
	b _080A48E8
_080A4746:
	movs r0, #0
	str r0, [r4, #0x2c]
	ldr r0, _080A48BC @ =0x00000113
	bl PlaySound
	adds r0, r4, #0
	adds r0, #0x8c
	str r0, [sp, #0x24]
	adds r1, r4, #0
	adds r1, #0x90
	str r1, [sp, #0x28]
	adds r2, r4, #0
	adds r2, #0x94
	str r2, [sp, #0x2c]
	mov r7, sp
	ldr r5, _080A48C0 @ =sTretistaContainerDebrisOffsets
	ldr r6, _080A48C4 @ =gRng
	ldr r0, _080A48C8 @ =0x000343FD
	mov sl, r0
	ldr r1, _080A48CC @ =0x00269EC3
	mov sb, r1
	movs r2, #3
	mov r8, r2
	movs r0, #1
	str r0, [sp, #0x18]
_080A4778:
	ldr r0, [r4, #0x54]
	ldr r1, [r5]
	adds r0, r0, r1
	str r0, [sp]
	ldr r1, [r5]
	ldr r2, _080A48D0 @ =0xFFFFE200
	adds r1, r1, r2
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r7, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r0, #1
	ands r1, r0
	ldr r0, [r6]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r6]
	lsrs r3, r3, #0x11
	mov r2, r8
	ands r3, r2
	mov r0, sp
	ldr r2, _080A48D4 @ =0x0000AD01
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r5, #8]
	adds r0, r0, r1
	str r0, [sp]
	ldr r1, [r5, #8]
	ldr r0, _080A48D0 @ =0xFFFFE200
	adds r1, r1, r0
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r7, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r2, #1
	ands r1, r2
	ldr r0, [r6]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r6]
	lsrs r3, r3, #0x11
	mov r0, r8
	ands r3, r0
	mov r0, sp
	ldr r2, _080A48D8 @ =0x0000AD02
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r5, #0x10]
	adds r0, r0, r1
	str r0, [sp]
	ldr r1, [r5, #0x10]
	ldr r2, _080A48D0 @ =0xFFFFE200
	adds r1, r1, r2
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r7, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r0, #1
	ands r1, r0
	ldr r0, [r6]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r6]
	lsrs r3, r3, #0x11
	mov r2, r8
	ands r3, r2
	mov r0, sp
	ldr r2, _080A48DC @ =0x0000AD03
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r5, #0x18]
	adds r0, r0, r1
	str r0, [sp]
	ldr r1, [r5, #0x18]
	ldr r0, _080A48D0 @ =0xFFFFE200
	adds r1, r1, r0
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r7, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r2, #1
	ands r1, r2
	ldr r0, [r6]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r6]
	lsrs r3, r3, #0x11
	mov r0, r8
	ands r3, r0
	mov r0, sp
	ldr r2, _080A48E0 @ =0x0000AD04
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r5, #0x20]
	adds r0, r0, r1
	str r0, [sp]
	ldr r1, [r5, #0x20]
	ldr r2, _080A48D0 @ =0xFFFFE200
	adds r1, r1, r2
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r7, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r0, #1
	ands r1, r0
	ldr r0, [r6]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r6]
	lsrs r3, r3, #0x11
	mov r2, r8
	ands r3, r2
	mov r0, sp
	ldr r2, _080A48E4 @ =0x0000AD05
	bl CreateTretistaContainerDebris
	adds r5, #0x28
	ldr r0, [sp, #0x18]
	subs r0, #1
	str r0, [sp, #0x18]
	cmp r0, #0
	blt _080A489E
	b _080A4778
_080A489E:
	movs r1, #0
	ldrb r2, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r2
	strb r0, [r4, #0xa]
	ldr r2, [sp, #0x24]
	str r1, [r2]
	ldr r0, [sp, #0x28]
	str r1, [r0]
	ldr r2, [sp, #0x2c]
	strb r1, [r2]
	ldrb r1, [r4, #0xa]
	movs r0, #0xfb
	b _080A4CB4
	.align 2, 0
_080A48BC: .4byte 0x00000113
_080A48C0: .4byte sTretistaContainerDebrisOffsets
_080A48C4: .4byte gRng
_080A48C8: .4byte 0x000343FD
_080A48CC: .4byte 0x00269EC3
_080A48D0: .4byte 0xFFFFE200
_080A48D4: .4byte 0x0000AD01
_080A48D8: .4byte 0x0000AD02
_080A48DC: .4byte 0x0000AD03
_080A48E0: .4byte 0x0000AD04
_080A48E4: .4byte 0x0000AD05
_080A48E8:
	adds r0, r4, #0
	adds r0, #0x8c
	movs r1, #0
	str r1, [r0]
	adds r0, #4
	str r1, [r0]
	adds r0, #4
	strb r1, [r0]
	ldrb r3, [r4, #0xa]
	movs r2, #0xfb
	adds r0, r2, #0
	ands r0, r3
	strb r0, [r4, #0xa]
	ldr r3, [r4, #0x2c]
	adds r0, r3, #0
	adds r0, #0x8c
	str r1, [r0]
	adds r0, #4
	str r1, [r0]
	adds r0, #4
	strb r1, [r0]
	ldrb r0, [r3, #0xa]
	ands r2, r0
	strb r2, [r3, #0xa]
	str r1, [r4, #0x2c]
	b _080A4B2A
_080A491C:
	ldr r0, [r4, #0x5c]
	cmp r0, #0
	bge _080A493C
	ldr r0, [r4, #0x54]
	ldr r1, _080A4934 @ =0xFFFFE000
	adds r0, r0, r1
	ldr r1, [r4, #0x58]
	ldr r2, _080A4938 @ =0xFFFFF800
	adds r1, r1, r2
	bl Collision_PushOutRightTilesOnly
	b _080A494E
	.align 2, 0
_080A4934: .4byte 0xFFFFE000
_080A4938: .4byte 0xFFFFF800
_080A493C:
	ldr r0, [r4, #0x54]
	movs r1, #0x80
	lsls r1, r1, #6
	adds r0, r0, r1
	ldr r1, [r4, #0x58]
	ldr r2, _080A4ADC @ =0xFFFFF800
	adds r1, r1, r2
	bl Collision_PushOutLeftTilesOnly
_080A494E:
	adds r1, r0, #0
	cmp r1, #0
	beq _080A495E
	ldr r0, [r4, #0x54]
	adds r0, r0, r1
	str r0, [r4, #0x54]
	movs r0, #0
	str r0, [r4, #0x5c]
_080A495E:
	ldr r0, [r4, #0x2c]
	ldrb r0, [r0, #0xc]
	cmp r0, #1
	bhi _080A4968
	b _080A4CCA
_080A4968:
	movs r0, #0
	str r0, [r4, #0x2c]
	ldr r0, _080A4AE0 @ =0x00000113
	bl PlaySound
	adds r0, r4, #0
	adds r0, #0x8c
	str r0, [sp, #0x24]
	adds r1, r4, #0
	adds r1, #0x90
	str r1, [sp, #0x28]
	adds r2, r4, #0
	adds r2, #0x94
	str r2, [sp, #0x2c]
	add r5, sp, #8
	ldr r6, _080A4AE4 @ =sTretistaContainerDebrisOffsets
	ldr r7, _080A4AE8 @ =gRng
	ldr r0, _080A4AEC @ =0x000343FD
	mov sl, r0
	ldr r1, _080A4AF0 @ =0x00269EC3
	mov sb, r1
	movs r2, #3
	mov r8, r2
	movs r0, #1
	str r0, [sp, #0x1c]
_080A499A:
	ldr r0, [r4, #0x54]
	ldr r1, [r6]
	adds r0, r0, r1
	str r0, [sp, #8]
	ldr r1, [r6]
	ldr r2, _080A4AF4 @ =0xFFFFE200
	adds r1, r1, r2
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r5, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r0, #1
	ands r1, r0
	ldr r0, [r7]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r7]
	lsrs r3, r3, #0x11
	mov r2, r8
	ands r3, r2
	adds r0, r5, #0
	ldr r2, _080A4AF8 @ =0x0000AD01
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r6, #8]
	adds r0, r0, r1
	str r0, [sp, #8]
	ldr r1, [r6, #8]
	ldr r0, _080A4AF4 @ =0xFFFFE200
	adds r1, r1, r0
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r5, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r2, #1
	ands r1, r2
	ldr r0, [r7]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r7]
	lsrs r3, r3, #0x11
	mov r0, r8
	ands r3, r0
	adds r0, r5, #0
	ldr r2, _080A4AFC @ =0x0000AD02
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r6, #0x10]
	adds r0, r0, r1
	str r0, [sp, #8]
	ldr r1, [r6, #0x10]
	ldr r2, _080A4AF4 @ =0xFFFFE200
	adds r1, r1, r2
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r5, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r0, #1
	ands r1, r0
	ldr r0, [r7]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r7]
	lsrs r3, r3, #0x11
	mov r2, r8
	ands r3, r2
	adds r0, r5, #0
	ldr r2, _080A4B00 @ =0x0000AD03
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r6, #0x18]
	adds r0, r0, r1
	str r0, [sp, #8]
	ldr r1, [r6, #0x18]
	ldr r0, _080A4AF4 @ =0xFFFFE200
	adds r1, r1, r0
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r5, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r2, #1
	ands r1, r2
	ldr r0, [r7]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r7]
	lsrs r3, r3, #0x11
	mov r0, r8
	ands r3, r0
	adds r0, r5, #0
	ldr r2, _080A4B04 @ =0x0000AD04
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r6, #0x20]
	adds r0, r0, r1
	str r0, [sp, #8]
	ldr r1, [r6, #0x20]
	ldr r2, _080A4AF4 @ =0xFFFFE200
	adds r1, r1, r2
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r5, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r0, #1
	ands r1, r0
	ldr r0, [r7]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r7]
	lsrs r3, r3, #0x11
	mov r2, r8
	ands r3, r2
	adds r0, r5, #0
	ldr r2, _080A4B08 @ =0x0000AD05
	bl CreateTretistaContainerDebris
	adds r6, #0x28
	ldr r0, [sp, #0x1c]
	subs r0, #1
	str r0, [sp, #0x1c]
	cmp r0, #0
	blt _080A4AC0
	b _080A499A
_080A4AC0:
	movs r1, #0
	ldrb r2, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r2
	strb r0, [r4, #0xa]
	ldr r2, [sp, #0x24]
	str r1, [r2]
	ldr r0, [sp, #0x28]
	str r1, [r0]
	ldr r2, [sp, #0x2c]
	strb r1, [r2]
	ldrb r1, [r4, #0xa]
	movs r0, #0xfb
	b _080A4CB4
	.align 2, 0
_080A4ADC: .4byte 0xFFFFF800
_080A4AE0: .4byte 0x00000113
_080A4AE4: .4byte sTretistaContainerDebrisOffsets
_080A4AE8: .4byte gRng
_080A4AEC: .4byte 0x000343FD
_080A4AF0: .4byte 0x00269EC3
_080A4AF4: .4byte 0xFFFFE200
_080A4AF8: .4byte 0x0000AD01
_080A4AFC: .4byte 0x0000AD02
_080A4B00: .4byte 0x0000AD03
_080A4B04: .4byte 0x0000AD04
_080A4B08: .4byte 0x0000AD05
_080A4B0C:
	adds r0, r4, #0
	bl Entity_UpdateMotion
	adds r2, r4, #0
	adds r2, #0xc0
	ldr r1, [r2]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080A4B22
	b _080A4CCA
_080A4B22:
	movs r0, #0x11
	rsbs r0, r0, #0
_080A4B26:
	ands r1, r0
	str r1, [r2]
_080A4B2A:
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
	b _080A4CCA
_080A4B32:
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_080A4B38:
	ldr r0, _080A4CDC @ =0x00000113
	bl PlaySound
	ldr r0, [r4, #0x2c]
	cmp r0, #0
	beq _080A4B74
	adds r0, r4, #0
	adds r0, #0x8c
	movs r2, #0
	str r2, [r0]
	adds r0, #4
	str r2, [r0]
	adds r0, #4
	strb r2, [r0]
	ldrb r3, [r4, #0xa]
	movs r1, #0xfb
	adds r0, r1, #0
	ands r0, r3
	strb r0, [r4, #0xa]
	ldr r3, [r4, #0x2c]
	adds r0, r3, #0
	adds r0, #0x8c
	str r2, [r0]
	adds r0, #4
	str r2, [r0]
	adds r0, #4
	strb r2, [r0]
	ldrb r0, [r3, #0xa]
	ands r1, r0
	strb r1, [r3, #0xa]
_080A4B74:
	add r5, sp, #0x10
	ldr r6, _080A4CE0 @ =sTretistaContainerDebrisOffsets
	ldr r7, _080A4CE4 @ =gRng
	ldr r0, _080A4CE8 @ =0x000343FD
	mov sl, r0
	ldr r1, _080A4CEC @ =0x00269EC3
	mov sb, r1
	movs r2, #3
	mov r8, r2
	movs r0, #1
	str r0, [sp, #0x20]
_080A4B8A:
	ldr r0, [r4, #0x54]
	ldr r1, [r6]
	adds r0, r0, r1
	str r0, [sp, #0x10]
	ldr r1, [r6]
	ldr r2, _080A4CF0 @ =0xFFFFE200
	adds r1, r1, r2
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r5, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r0, #1
	ands r1, r0
	ldr r0, [r7]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r7]
	lsrs r3, r3, #0x11
	mov r2, r8
	ands r3, r2
	adds r0, r5, #0
	ldr r2, _080A4CF4 @ =0x0000AD01
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r6, #8]
	adds r0, r0, r1
	str r0, [sp, #0x10]
	ldr r1, [r6, #8]
	ldr r0, _080A4CF0 @ =0xFFFFE200
	adds r1, r1, r0
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r5, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r2, #1
	ands r1, r2
	ldr r0, [r7]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r7]
	lsrs r3, r3, #0x11
	mov r0, r8
	ands r3, r0
	adds r0, r5, #0
	ldr r2, _080A4CF8 @ =0x0000AD02
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r6, #0x10]
	adds r0, r0, r1
	str r0, [sp, #0x10]
	ldr r1, [r6, #0x10]
	ldr r2, _080A4CF0 @ =0xFFFFE200
	adds r1, r1, r2
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r5, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r0, #1
	ands r1, r0
	ldr r0, [r7]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r7]
	lsrs r3, r3, #0x11
	mov r2, r8
	ands r3, r2
	adds r0, r5, #0
	ldr r2, _080A4CFC @ =0x0000AD03
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r6, #0x18]
	adds r0, r0, r1
	str r0, [sp, #0x10]
	ldr r1, [r6, #0x18]
	ldr r0, _080A4CF0 @ =0xFFFFE200
	adds r1, r1, r0
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r5, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r2, #1
	ands r1, r2
	ldr r0, [r7]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r7]
	lsrs r3, r3, #0x11
	mov r0, r8
	ands r3, r0
	adds r0, r5, #0
	ldr r2, _080A4D00 @ =0x0000AD04
	bl CreateTretistaContainerDebris
	ldr r0, [r4, #0x54]
	ldr r1, [r6, #0x20]
	adds r0, r0, r1
	str r0, [sp, #0x10]
	ldr r1, [r6, #0x20]
	ldr r2, _080A4CF0 @ =0xFFFFE200
	adds r1, r1, r2
	ldr r0, [r4, #0x58]
	adds r0, r0, r1
	str r0, [r5, #4]
	ldrb r1, [r4, #0xa]
	lsrs r1, r1, #4
	movs r0, #1
	ands r1, r0
	ldr r0, [r7]
	mov r3, sl
	muls r3, r0, r3
	add r3, sb
	lsls r3, r3, #1
	lsrs r0, r3, #1
	str r0, [r7]
	lsrs r3, r3, #0x11
	mov r2, r8
	ands r3, r2
	adds r0, r5, #0
	ldr r2, _080A4D04 @ =0x0000AD05
	bl CreateTretistaContainerDebris
	adds r6, #0x28
	ldr r0, [sp, #0x20]
	subs r0, #1
	str r0, [sp, #0x20]
	cmp r0, #0
	blt _080A4CB0
	b _080A4B8A
_080A4CB0:
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
_080A4CB4:
	ands r0, r1
	strb r0, [r4, #0xa]
_080A4CB8:
	ldr r1, _080A4D08 @ =gProjectileFnTable
	ldrb r0, [r4, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r4, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r4, #0x14]
_080A4CCA:
	add sp, #0x30
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080A4CDC: .4byte 0x00000113
_080A4CE0: .4byte sTretistaContainerDebrisOffsets
_080A4CE4: .4byte gRng
_080A4CE8: .4byte 0x000343FD
_080A4CEC: .4byte 0x00269EC3
_080A4CF0: .4byte 0xFFFFE200
_080A4CF4: .4byte 0x0000AD01
_080A4CF8: .4byte 0x0000AD02
_080A4CFC: .4byte 0x0000AD03
_080A4D00: .4byte 0x0000AD04
_080A4D04: .4byte 0x0000AD05
_080A4D08: .4byte gProjectileFnTable
