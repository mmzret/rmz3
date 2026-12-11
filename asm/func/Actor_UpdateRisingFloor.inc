	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #8
	adds r7, r0, #0
	ldrb r0, [r7, #0xd]
	cmp r0, #1
	beq _080D3C16
	cmp r0, #1
	bgt _080D3B56
	cmp r0, #0
	beq _080D3B64
	b _080D3D10
_080D3B56:
	cmp r0, #2
	bne _080D3B5C
	b _080D3C8C
_080D3B5C:
	cmp r0, #3
	bne _080D3B62
	b _080D3D08
_080D3B62:
	b _080D3D10
_080D3B64:
	ldr r0, [r7, #0x54]
	ldr r1, _080D3CD4 @ =0xFFFF6000
	adds r0, r0, r1
	ldr r1, [r7, #0x58]
	bl Collision_FindFloorY
	ldr r2, _080D3CD8 @ =0x00000101
	adds r0, r0, r2
	str r0, [r7, #0x58]
	ldr r1, _080D3CDC @ =gObjectTilenums
	ldr r0, _080D3CE0 @ =0x000003CE
	strh r0, [r1, #2]
	ldr r6, _080D3CE4 @ =gObjectPalIDs
	movs r0, #9
	strh r0, [r6, #2]
	movs r4, #0xb9
	lsls r0, r4, #1
	mov r8, r0
	adds r2, r1, #0
	add r2, r8
	mov sl, r2
	ldr r0, _080D3CE8 @ =0x000003AF
	strh r0, [r2]
	add r8, r6
	movs r0, #0xa
	mov r2, r8
	strh r0, [r2]
	ldr r5, _080D3CEC @ =gObjectGraphics
	adds r0, r5, #0
	adds r0, #0x14
	ldrh r1, [r1, #2]
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #9
	adds r1, r1, r2
	bl LoadGraphic
	ldr r0, _080D3CF0 @ =gObjectGraphics+12
	mov sb, r0
	adds r0, #0x14
	ldrh r1, [r6, #2]
	ldrb r2, [r0, #7]
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r6, #0x80
	lsls r6, r6, #2
	adds r1, r1, r6
	bl LoadPalette
	lsls r4, r4, #4
	movs r1, #0xb9
	lsls r1, r1, #2
	adds r4, r4, r1
	adds r5, r4, r5
	mov r2, sl
	ldrh r1, [r2]
	ldrh r0, [r5, #6]
	lsrs r0, r0, #6
	subs r1, r1, r0
	lsls r1, r1, #5
	movs r0, #0x80
	lsls r0, r0, #9
	adds r1, r1, r0
	adds r0, r5, #0
	bl LoadGraphic
	add r4, sb
	mov r2, r8
	ldrh r1, [r2]
	ldrb r0, [r4, #7]
	subs r1, r1, r0
	lsls r1, r1, #5
	adds r1, r1, r6
	adds r0, r4, #0
	bl LoadPalette
	movs r1, #0x80
	lsls r1, r1, #1
	adds r0, r7, #0
	bl Entity_SetMotion
	movs r0, #0
	strb r0, [r7, #0x12]
	ldrb r0, [r7, #0xd]
	adds r0, #1
	strb r0, [r7, #0xd]
_080D3C16:
	adds r0, r7, #0
	bl Entity_UpdateMotion
	ldr r0, [r7, #0x18]
	ldrb r1, [r0, #9]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	beq _080D3D10
	adds r1, r7, #0
	adds r1, #0x54
	movs r0, #0x10
	bl AppendQuake
	ldr r5, _080D3CF4 @ =gRng
	mov r6, sp
	movs r4, #3
_080D3C38:
	ldr r0, [r7, #0x54]
	ldr r1, _080D3CF8 @ =0xFFFFC000
	adds r0, r0, r1
	str r0, [sp]
	ldr r1, [r5]
	ldr r0, _080D3CFC @ =0x000343FD
	muls r1, r0, r1
	ldr r2, _080D3D00 @ =0x00269EC3
	adds r1, r1, r2
	lsls r1, r1, #1
	lsrs r0, r1, #1
	str r0, [r5]
	lsls r1, r1, #3
	lsrs r1, r1, #0x14
	ldr r0, [r7, #0x58]
	adds r0, r0, r1
	str r0, [r6, #4]
	movs r0, #3
	mov r1, sp
	bl CreateBattleVFX
	subs r4, #1
	cmp r4, #0
	bge _080D3C38
	ldr r0, _080D3D04 @ =pZero2
	ldr r0, [r0]
	ldr r0, [r0, #0x58]
	str r0, [r7, #0x64]
	adds r0, r7, #0
	bl Entity_InitRotatableSprite
	movs r1, #0x80
	lsls r1, r1, #1
	adds r0, r7, #0
	bl Entity_SetMotion
	movs r0, #0
	str r0, [r7, #0x60]
	str r0, [r7, #0x68]
	ldrb r0, [r7, #0xd]
	adds r0, #1
	strb r0, [r7, #0xd]
_080D3C8C:
	adds r0, r7, #0
	bl Entity_UpdateMotion
	ldr r1, [r7, #0x60]
	adds r1, #1
	str r1, [r7, #0x60]
	ldr r0, [r7, #0x68]
	adds r0, r0, r1
	str r0, [r7, #0x68]
	asrs r0, r0, #0xb
	adds r1, r7, #0
	adds r1, #0x24
	strb r0, [r1]
	ldr r1, [r7, #0x60]
	asrs r2, r1, #2
	ldr r0, [r7, #0x58]
	subs r0, r0, r2
	str r0, [r7, #0x58]
	asrs r1, r1, #1
	ldr r0, [r7, #0x64]
	subs r0, r0, r1
	str r0, [r7, #0x64]
	ldr r1, _080D3D04 @ =pZero2
	ldr r1, [r1]
	str r0, [r1, #0x58]
	ldr r0, [r7, #0x18]
	ldrb r1, [r0, #9]
	movs r0, #2
	ands r0, r1
	cmp r0, #0
	beq _080D3D10
	ldrb r0, [r7, #0xd]
	adds r0, #1
	strb r0, [r7, #0xd]
	b _080D3D10
	.align 2, 0
_080D3CD4: .4byte 0xFFFF6000
_080D3CD8: .4byte 0x00000101
_080D3CDC: .4byte gObjectTilenums
_080D3CE0: .4byte 0x000003CE
_080D3CE4: .4byte gObjectPalIDs
_080D3CE8: .4byte 0x000003AF
_080D3CEC: .4byte gObjectGraphics
_080D3CF0: .4byte gObjectGraphics+12
_080D3CF4: .4byte gRng
_080D3CF8: .4byte 0xFFFFC000
_080D3CFC: .4byte 0x000343FD
_080D3D00: .4byte 0x00269EC3
_080D3D04: .4byte pZero2
_080D3D08:
	ldr r0, _080D3D4C @ =pZero2
	ldr r1, [r0]
	ldr r0, [r7, #0x64]
	str r0, [r1, #0x58]
_080D3D10:
	ldrb r0, [r7, #0xd]
	cmp r0, #2
	bhi _080D3D3A
	ldrb r0, [r7, #0x12]
	adds r0, #1
	strb r0, [r7, #0x12]
	movs r1, #1
	ands r0, r1
	cmp r0, #0
	bne _080D3D30
	movs r0, #4
	movs r1, #0
	movs r2, #0
	movs r3, #0
	bl CreateActorVFX
_080D3D30:
	adds r1, r7, #0
	adds r1, #0x54
	movs r0, #2
	bl AppendQuake
_080D3D3A:
	add sp, #8
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080D3D4C: .4byte pZero2
