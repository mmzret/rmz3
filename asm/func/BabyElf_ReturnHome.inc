	push {r4, r5, r6, r7, lr}
	mov r7, r8
	push {r7}
	sub sp, #4
	mov r8, r0
	ldrb r0, [r0, #0xe]
	cmp r0, #1
	beq _08047A90
	cmp r0, #1
	bgt _080479EE
	cmp r0, #0
	beq _080479FC
	b _08047BF6
_080479EE:
	cmp r0, #2
	bne _080479F4
	b _08047B08
_080479F4:
	cmp r0, #3
	bne _080479FA
	b _08047B6C
_080479FA:
	b _08047BF6
_080479FC:
	ldr r0, _08047A48 @ =0x00000117
	bl PlaySound
	mov r0, r8
	adds r0, #0x74
	ldr r1, _08047A4C @ =sBabyElfHitboxDefs+(1*24)
	bl Hitbox_SetDefs
	mov r1, r8
	ldrb r0, [r1, #0x10]
	adds r1, #0x22
	strb r0, [r1]
	movs r1, #0xc4
	lsls r1, r1, #6
	mov r0, r8
	bl Entity_SetMotion
	mov r2, r8
	ldrb r0, [r2, #0x10]
	cmp r0, #0
	bne _08047A50
	mov r0, r8
	bl _GetEntityPaletteID
	adds r1, r0, #0
	lsls r1, r1, #0x18
	lsrs r1, r1, #0x13
	movs r3, #0x80
	lsls r3, r3, #2
	adds r0, r3, #0
	orrs r1, r0
	movs r0, #0x16
	bl StartPaletteAnimation
	mov r1, r8
	adds r1, #0xc6
	movs r0, #0x16
	b _08047A70
	.align 2, 0
_08047A48: .4byte 0x00000117
_08047A4C: .4byte sBabyElfHitboxDefs+(1*24)
_08047A50:
	mov r0, r8
	bl _GetEntityPaletteID
	adds r1, r0, #0
	lsls r1, r1, #0x18
	lsrs r1, r1, #0x13
	movs r6, #0x80
	lsls r6, r6, #2
	adds r0, r6, #0
	orrs r1, r0
	movs r0, #0x11
	bl StartPaletteAnimation
	mov r1, r8
	adds r1, #0xc6
	movs r0, #0x11
_08047A70:
	strb r0, [r1]
	mov r0, r8
	ldrb r1, [r0, #0xa]
	movs r0, #1
	movs r2, #0
	orrs r0, r1
	mov r1, r8
	strb r0, [r1, #0xa]
	ldrb r0, [r1, #0x10]
	adds r1, #0xc7
	strb r0, [r1]
	mov r3, r8
	strb r2, [r3, #0x12]
	ldrb r0, [r3, #0xe]
	adds r0, #1
	strb r0, [r3, #0xe]
_08047A90:
	mov r0, r8
	adds r0, #0xb4
	ldr r0, [r0]
	mov r6, r8
	ldr r5, [r6, #0x54]
	subs r6, r0, r5
	ldr r0, _08047B04 @ =0xFFFFA800
	adds r6, r6, r0
	mov r0, r8
	adds r0, #0xc7
	ldrb r1, [r0]
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r0, r0, #2
	subs r0, r0, r1
	lsls r0, r0, #0xc
	adds r6, r6, r0
	mov r0, r8
	adds r0, #0xb8
	mov r1, r8
	ldr r4, [r1, #0x58]
	movs r2, #0xa0
	lsls r2, r2, #7
	adds r1, r4, r2
	ldr r0, [r0]
	subs r7, r0, r1
	adds r0, r6, #0
	movs r1, #0xc
	bl __divsi3
	adds r6, r0, #0
	adds r0, r7, #0
	movs r1, #0xc
	bl __divsi3
	adds r7, r0, #0
	adds r5, r5, r6
	mov r3, r8
	str r5, [r3, #0x54]
	adds r4, r4, r7
	str r4, [r3, #0x58]
	mov r0, r8
	bl Entity_UpdateMotion
	mov r0, r8
	adds r0, #0xc6
	ldrb r0, [r0]
	bl StepPaletteAnimation
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #3
	bne _08047BF6
	mov r6, r8
	ldrb r0, [r6, #0xe]
	adds r0, #1
	b _08047BF4
	.align 2, 0
_08047B04: .4byte 0xFFFFA800
_08047B08:
	movs r0, #0x28
	mov r1, r8
	strb r0, [r1, #0x13]
	mov r4, r8
	adds r4, #0xc6
	ldrb r0, [r4]
	cmp r0, #0
	beq _08047B20
	bl RemovePaletteAnimation
	movs r0, #0
	strb r0, [r4]
_08047B20:
	mov r2, r8
	ldrb r0, [r2, #0x10]
	cmp r0, #0
	bne _08047B46
	mov r0, r8
	bl _GetEntityPaletteID
	adds r1, r0, #0
	lsls r1, r1, #0x18
	lsrs r1, r1, #0x13
	movs r3, #0x80
	lsls r3, r3, #2
	adds r0, r3, #0
	orrs r1, r0
	movs r0, #0x14
	bl StartPaletteAnimation
	movs r0, #0x14
	b _08047B62
_08047B46:
	mov r0, r8
	bl _GetEntityPaletteID
	adds r1, r0, #0
	lsls r1, r1, #0x18
	lsrs r1, r1, #0x13
	movs r6, #0x80
	lsls r6, r6, #2
	adds r0, r6, #0
	orrs r1, r0
	movs r0, #0xf
	bl StartPaletteAnimation
	movs r0, #0xf
_08047B62:
	strb r0, [r4]
	mov r1, r8
	ldrb r0, [r1, #0xe]
	adds r0, #1
	strb r0, [r1, #0xe]
_08047B6C:
	mov r0, r8
	adds r0, #0xb4
	ldr r0, [r0]
	mov r2, r8
	ldr r5, [r2, #0x54]
	subs r6, r0, r5
	ldr r3, _08047C5C @ =0xFFFFA800
	adds r6, r6, r3
	mov r0, r8
	adds r0, #0xc7
	ldrb r1, [r0]
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r0, r0, #2
	subs r0, r0, r1
	lsls r0, r0, #0xc
	adds r6, r6, r0
	mov r0, r8
	adds r0, #0xb8
	ldr r4, [r2, #0x58]
	movs r2, #0xa0
	lsls r2, r2, #7
	adds r1, r4, r2
	ldr r0, [r0]
	subs r7, r0, r1
	adds r0, r6, #0
	movs r1, #0xc
	bl __divsi3
	adds r6, r0, #0
	adds r0, r7, #0
	movs r1, #0xc
	bl __divsi3
	adds r7, r0, #0
	adds r5, r5, r6
	mov r3, r8
	str r5, [r3, #0x54]
	adds r4, r4, r7
	str r4, [r3, #0x58]
	mov r0, r8
	adds r0, #0xc6
	ldrb r0, [r0]
	bl StepPaletteAnimation
	mov r0, r8
	bl Entity_UpdateMotion
	mov r6, r8
	ldrb r0, [r6, #0x13]
	subs r0, #1
	strb r0, [r6, #0x13]
	lsls r0, r0, #0x18
	lsrs r2, r0, #0x18
	cmp r2, #0
	bne _08047BF6
	mov r1, r8
	adds r1, #0xbc
	ldr r0, [r6, #0x54]
	str r0, [r1]
	adds r1, #4
	ldr r0, [r6, #0x58]
	str r0, [r1]
	mov r0, r8
	adds r0, #0xc4
	strh r2, [r0]
	movs r0, #1
	strb r0, [r6, #0xd]
_08047BF4:
	strb r0, [r6, #0xe]
_08047BF6:
	mov r1, r8
	ldrb r0, [r1, #0x12]
	adds r0, #1
	strb r0, [r1, #0x12]
	ldrb r0, [r1, #0x12]
	movs r1, #7
	bl __umodsi3
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _08047C50
	ldr r5, _08047C60 @ =gRng
	ldr r0, [r5]
	ldr r4, _08047C64 @ =0x000343FD
	adds r1, r0, #0
	muls r1, r4, r1
	ldr r3, _08047C68 @ =0x00269EC3
	adds r1, r1, r3
	lsls r1, r1, #1
	lsrs r2, r1, #1
	lsls r1, r1, #4
	lsrs r1, r1, #0x15
	ldr r6, _08047C6C @ =0xFFFFFC00
	adds r1, r1, r6
	mov r6, r8
	ldr r0, [r6, #0x54]
	adds r0, r0, r1
	muls r2, r4, r2
	adds r2, r2, r3
	lsls r2, r2, #1
	lsrs r1, r2, #1
	str r1, [r5]
	lsls r2, r2, #5
	lsrs r2, r2, #0x16
	movs r1, #0x80
	lsls r1, r1, #4
	adds r2, r2, r1
	ldr r1, [r6, #0x58]
	adds r1, r1, r2
	ldrb r2, [r6, #0x10]
	str r2, [sp]
	movs r2, #0
	movs r3, #0
	bl CreateBabyElfShard
_08047C50:
	add sp, #4
	pop {r3}
	mov r8, r3
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08047C5C: .4byte 0xFFFFA800
_08047C60: .4byte gRng
_08047C64: .4byte 0x000343FD
_08047C68: .4byte 0x00269EC3
_08047C6C: .4byte 0xFFFFFC00
