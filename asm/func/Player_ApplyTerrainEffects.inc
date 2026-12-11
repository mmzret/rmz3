	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x20
	adds r5, r0, #0
	mov r8, r1
	movs r0, #0xc7
	lsls r0, r0, #1
	adds r1, r5, r0
	movs r0, #0
	strb r0, [r1]
	ldr r2, _080286AC @ =0x0000011F
	adds r1, r5, r2
	strb r0, [r1]
	ldr r2, [r5, #0x54]
	str r2, [sp]
	ldrb r1, [r5, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _080286B0
	mov r3, r8
	movs r4, #0
	ldrsh r0, [r3, r4]
	subs r0, r2, r0
	ldrh r1, [r3, #4]
	lsls r1, r1, #0x10
	asrs r1, r1, #0x11
	adds r0, r0, r1
	adds r0, #1
	str r0, [sp, #4]
	movs r6, #0
	ldrsh r0, [r3, r6]
	subs r0, r2, r0
	b _080286CC
	.align 2, 0
_080286AC: .4byte 0x0000011F
_080286B0:
	mov r1, r8
	movs r3, #0
	ldrsh r0, [r1, r3]
	adds r0, r2, r0
	ldrh r1, [r1, #4]
	lsls r1, r1, #0x10
	asrs r1, r1, #0x11
	adds r0, r0, r1
	adds r0, #1
	str r0, [sp, #4]
	mov r4, r8
	movs r6, #0
	ldrsh r0, [r4, r6]
	adds r0, r2, r0
_080286CC:
	subs r0, r0, r1
	subs r0, #1
	str r0, [sp, #8]
	add r2, sp, #0xc
	mov r1, r8
	movs r3, #2
	ldrsh r0, [r1, r3]
	ldr r3, [r5, #0x58]
	adds r0, r3, r0
	ldrh r1, [r1, #6]
	lsls r1, r1, #0x10
	asrs r1, r1, #0x11
	adds r0, r0, r1
	str r0, [sp, #0xc]
	mov r4, r8
	movs r6, #2
	ldrsh r0, [r4, r6]
	adds r0, r3, r0
	str r0, [r2, #4]
	movs r6, #2
	ldrsh r0, [r4, r6]
	adds r0, r3, r0
	subs r0, r0, r1
	str r0, [r2, #8]
	movs r1, #0xc8
	lsls r1, r1, #1
	adds r0, r5, r1
	ldr r1, [r0]
	mov sl, r2
	adds r4, r0, #0
	cmp r1, #0
	beq _08028740
	ldr r0, [r5, #0x54]
	adds r0, r0, r1
	str r0, [r5, #0x54]
	ldr r0, [r4]
	cmp r0, #0
	ble _08028728
	ldr r0, [sp, #4]
	adds r1, r3, #0
	bl Collision_PushOutLeftTilesOnly
	adds r1, r0, #0
	cmp r1, #0
	bge _0802873C
	b _08028736
_08028728:
	ldr r0, [sp, #8]
	adds r1, r3, #0
	bl Collision_PushOutRightTilesOnly
	adds r1, r0, #0
	cmp r1, #0
	ble _0802873C
_08028736:
	ldr r0, [r5, #0x54]
	adds r0, r0, r1
	str r0, [r5, #0x54]
_0802873C:
	movs r0, #0
	str r0, [r4]
_08028740:
	adds r0, r5, #0
	adds r0, #0xb4
	ldr r1, [r0, #0x58]
	str r0, [sp, #0x18]
	cmp r1, #0
	bgt _08028770
	movs r2, #0x86
	lsls r2, r2, #2
	adds r0, r5, r2
	ldr r0, [r0]
	movs r2, #0x10
	ands r0, r2
	cmp r0, #0
	bne _08028770
	ldrb r1, [r5, #0xa]
	adds r0, r2, #0
	ands r0, r1
	cmp r0, #0
	bne _08028804
	ldr r3, _0802877C @ =0x00000147
	adds r0, r5, r3
	ldrb r0, [r0]
	cmp r0, #0
	beq _08028804
_08028770:
	movs r4, #0
	mov sb, r4
	movs r3, #0
	movs r6, #0
	b _080287BE
	.align 2, 0
_0802877C: .4byte 0x00000147
_08028780:
	ldr r0, [sp, #4]
	ldr r1, [r4]
	str r3, [sp, #0x1c]
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	lsrs r2, r0, #0x10
	movs r0, #0x10
	ands r0, r2
	ldr r3, [sp, #0x1c]
	cmp r0, #0
	beq _080287A0
	adds r0, r3, #1
	lsls r0, r0, #0x18
	lsrs r3, r0, #0x18
	b _080287B8
_080287A0:
	adds r0, r2, #0
	ands r0, r7
	cmp r0, #0
	bne _080287B4
	mov r0, sb
	adds r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov sb, r0
	b _080287B8
_080287B4:
	cmp r0, #1
	beq _080287E0
_080287B8:
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
_080287BE:
	cmp r6, #2
	bhi _080287E0
	ldr r1, [sp, #4]
	lsls r0, r6, #2
	mov r2, sl
	adds r4, r2, r0
	ldr r2, [r4]
	adds r0, r5, #0
	str r3, [sp, #0x1c]
	bl Player_GetColliderAttrAt
	movs r7, #0xf
	adds r1, r7, #0
	ands r1, r0
	ldr r3, [sp, #0x1c]
	cmp r1, #1
	bne _08028780
_080287E0:
	cmp r3, #0
	beq _08028804
	mov r4, sb
	adds r0, r3, r4
	cmp r0, #3
	bne _08028804
	adds r0, r5, #0
	adds r0, #0x94
	ldrb r0, [r0]
	cmp r0, #0
	bne _080287F8
	b _08028A8A
_080287F8:
	ldr r6, _0802883C @ =0x00000149
	adds r0, r5, r6
	ldrb r0, [r0]
	cmp r0, #0
	beq _08028804
	b _08028A8A
_08028804:
	ldr r1, [sp, #0x18]
	ldr r0, [r1, #0x58]
	cmp r0, #0
	blt _08028830
	movs r2, #0x86
	lsls r2, r2, #2
	adds r0, r5, r2
	ldr r0, [r0]
	movs r1, #0x20
	ands r0, r1
	cmp r0, #0
	bne _08028830
	ldrb r1, [r5, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080288C8
	ldr r3, _08028840 @ =0x00000147
	adds r0, r5, r3
	ldrb r0, [r0]
	cmp r0, #0
	beq _080288C8
_08028830:
	movs r4, #0
	mov sb, r4
	movs r3, #0
	movs r6, #0
	b _08028882
	.align 2, 0
_0802883C: .4byte 0x00000149
_08028840: .4byte 0x00000147
_08028844:
	ldr r0, [sp, #8]
	ldr r1, [r4]
	str r3, [sp, #0x1c]
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	lsrs r2, r0, #0x10
	movs r0, #0x10
	ands r0, r2
	ldr r3, [sp, #0x1c]
	cmp r0, #0
	beq _08028864
	adds r0, r3, #1
	lsls r0, r0, #0x18
	lsrs r3, r0, #0x18
	b _0802887C
_08028864:
	adds r0, r2, #0
	ands r0, r7
	cmp r0, #0
	bne _08028878
	mov r0, sb
	adds r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov sb, r0
	b _0802887C
_08028878:
	cmp r0, #1
	beq _080288A4
_0802887C:
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
_08028882:
	cmp r6, #2
	bhi _080288A4
	ldr r1, [sp, #8]
	lsls r0, r6, #2
	mov r2, sl
	adds r4, r2, r0
	ldr r2, [r4]
	adds r0, r5, #0
	str r3, [sp, #0x1c]
	bl Player_GetColliderAttrAt
	movs r7, #0xf
	adds r1, r7, #0
	ands r1, r0
	ldr r3, [sp, #0x1c]
	cmp r1, #1
	bne _08028844
_080288A4:
	cmp r3, #0
	beq _080288C8
	mov r4, sb
	adds r0, r3, r4
	cmp r0, #3
	bne _080288C8
	adds r0, r5, #0
	adds r0, #0x94
	ldrb r0, [r0]
	cmp r0, #0
	bne _080288BC
	b _08028A8A
_080288BC:
	ldr r6, _08028914 @ =0x00000149
	adds r0, r5, r6
	ldrb r0, [r0]
	cmp r0, #0
	beq _080288C8
	b _08028A8A
_080288C8:
	mov r1, r8
	movs r2, #2
	ldrsh r0, [r1, r2]
	ldr r1, [r5, #0x58]
	adds r0, r1, r0
	mov r3, r8
	ldrh r2, [r3, #6]
	lsls r2, r2, #0x10
	asrs r2, r2, #0x11
	adds r0, r0, r2
	adds r0, #1
	str r0, [sp, #0xc]
	movs r4, #2
	ldrsh r0, [r3, r4]
	adds r1, r1, r0
	subs r1, r1, r2
	subs r1, #1
	mov r6, sl
	str r1, [r6, #8]
	ldrb r1, [r5, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _08028918
	movs r0, #0
	ldrsh r1, [r3, r0]
	ldr r2, [r5, #0x54]
	subs r1, r2, r1
	ldrh r0, [r3, #4]
	lsls r0, r0, #0x10
	asrs r0, r0, #0x11
	adds r1, r1, r0
	str r1, [sp, #4]
	movs r4, #0
	ldrsh r1, [r3, r4]
	subs r2, r2, r1
	subs r2, r2, r0
	b _08028934
	.align 2, 0
_08028914: .4byte 0x00000149
_08028918:
	mov r6, r8
	movs r0, #0
	ldrsh r1, [r6, r0]
	ldr r2, [r5, #0x54]
	adds r1, r2, r1
	ldrh r0, [r6, #4]
	lsls r0, r0, #0x10
	asrs r0, r0, #0x11
	subs r1, r1, r0
	str r1, [sp, #4]
	movs r3, #0
	ldrsh r1, [r6, r3]
	adds r2, r2, r1
	adds r2, r2, r0
_08028934:
	str r2, [sp, #8]
	movs r4, #0
	mov sb, r4
	movs r3, #0
	movs r6, #0
_0802893E:
	lsls r0, r6, #2
	add r0, sp
	ldr r0, [r0]
	mov r2, sl
	ldr r1, [r2, #8]
	str r3, [sp, #0x1c]
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	lsrs r2, r0, #0x10
	movs r0, #0x10
	ands r0, r2
	ldr r3, [sp, #0x1c]
	cmp r0, #0
	beq _08028962
	adds r0, r3, #1
	lsls r0, r0, #0x18
	lsrs r3, r0, #0x18
_08028962:
	movs r0, #0xf
	ands r2, r0
	cmp r2, #0
	bne _08028974
	mov r0, sb
	adds r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov sb, r0
_08028974:
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #2
	bls _0802893E
	cmp r3, #0
	beq _0802899E
	mov r4, sb
	adds r0, r3, r4
	cmp r0, #3
	bne _0802899E
	adds r0, r5, #0
	adds r0, #0x94
	ldrb r0, [r0]
	cmp r0, #0
	beq _08028A8A
	ldr r6, _080289F4 @ =0x00000149
	adds r0, r5, r6
	ldrb r0, [r0]
	cmp r0, #0
	bne _08028A8A
_0802899E:
	ldr r1, _080289F8 @ =0x0000018D
	adds r0, r5, r1
	ldrb r1, [r0]
	mov r8, r0
	cmp r1, #0
	beq _080289FC
	ldr r0, [sp, #4]
	mov r6, sl
	ldr r1, [sp, #0xc]
	bl Collision_PushOutUpTilesOnly
	movs r4, #1
	rsbs r4, r4, #0
	cmp r0, r4
	beq _080289C8
	ldr r0, [sp, #8]
	ldr r1, [sp, #0xc]
	bl Collision_PushOutUpTilesOnly
	cmp r0, r4
	bne _080289FC
_080289C8:
	ldr r1, [sp, #4]
	ldr r2, [r6, #8]
	adds r2, #1
	adds r0, r5, #0
	bl Player_IsInVerticallyMovingCollider
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080289EE
	ldr r1, [sp, #8]
	mov r3, sl
	ldr r2, [r3, #8]
	adds r2, #1
	adds r0, r5, #0
	bl Player_IsInVerticallyMovingCollider
	lsls r0, r0, #0x10
	cmp r0, #0
	beq _080289FC
_080289EE:
	movs r0, #2
	b _08028BBC
	.align 2, 0
_080289F4: .4byte 0x00000149
_080289F8: .4byte 0x0000018D
_080289FC:
	movs r4, #0
	movs r3, #0
	mov sb, r3
	movs r7, #0
	movs r6, #0
_08028A06:
	lsls r0, r6, #2
	add r0, sp
	ldr r0, [r0]
	ldr r1, [sp, #0xc]
	str r3, [sp, #0x1c]
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	lsrs r2, r0, #0x10
	movs r0, #0x80
	lsls r0, r0, #3
	adds r1, r0, #0
	adds r0, r2, #0
	ands r0, r1
	ldr r3, [sp, #0x1c]
	cmp r0, #0
	beq _08028A2E
	adds r0, r4, #1
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
_08028A2E:
	movs r0, #0x10
	ands r0, r2
	cmp r0, #0
	beq _08028A3C
	adds r0, r3, #1
	lsls r0, r0, #0x18
	lsrs r3, r0, #0x18
_08028A3C:
	movs r0, #0xf
	ands r0, r2
	cmp r0, #0
	bne _08028A4E
	mov r0, sb
	adds r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov sb, r0
_08028A4E:
	movs r1, #0x80
	lsls r1, r1, #5
	adds r0, r1, #0
	ands r2, r0
	cmp r2, #0
	beq _08028A60
	adds r0, r7, #1
	lsls r0, r0, #0x18
	lsrs r7, r0, #0x18
_08028A60:
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #2
	bls _08028A06
	cmp r3, #0
	beq _08028A94
	mov r2, sb
	adds r0, r3, r2
	cmp r0, #3
	bne _08028A94
	adds r0, r5, #0
	adds r0, #0x94
	ldrb r0, [r0]
	cmp r0, #0
	beq _08028A8A
	ldr r3, _08028A90 @ =0x00000149
	adds r0, r5, r3
	ldrb r0, [r0]
	cmp r0, #0
	beq _08028A94
_08028A8A:
	movs r0, #1
	b _08028BBC
	.align 2, 0
_08028A90: .4byte 0x00000149
_08028A94:
	cmp r4, #0
	beq _08028AD6
	mov r6, sb
	adds r0, r4, r6
	cmp r0, #3
	bne _08028AD6
	ldr r0, [sp, #0x18]
	ldrb r4, [r0, #0x10]
	cmp r4, #1
	bne _08028AC6
	ldr r0, [sp]
	ldr r1, [sp, #0xc]
	subs r1, #1
	bl Collision_GetAttrAtTilesOnly
	movs r1, #0x80
	lsls r1, r1, #3
	ands r1, r0
	cmp r1, #0
	beq _08028AD6
	movs r1, #0xc7
	lsls r1, r1, #1
	adds r0, r5, r1
	strb r4, [r0]
	b _08028AD6
_08028AC6:
	ldr r0, [r5, #0x58]
	adds r0, #0x20
	str r0, [r5, #0x58]
	movs r2, #0xc7
	lsls r2, r2, #1
	adds r1, r5, r2
	movs r0, #1
	strb r0, [r1]
_08028AD6:
	ldr r3, [sp, #0x18]
	ldrb r0, [r3, #0x11]
	cmp r0, #5
	beq _08028B44
	cmp r0, #7
	beq _08028B44
	cmp r7, #0
	beq _08028AF8
	mov r4, sb
	adds r0, r7, r4
	cmp r0, #3
	bne _08028AF8
	ldr r6, _08028AF4 @ =0x0000011F
	adds r1, r5, r6
	b _08028B08
	.align 2, 0
_08028AF4: .4byte 0x0000011F
_08028AF8:
	movs r1, #0x8c
	lsls r1, r1, #2
	adds r0, r5, r1
	ldrb r0, [r0]
	cmp r0, #0
	beq _08028B0C
	ldr r2, _08028BA4 @ =0x0000011F
	adds r1, r5, r2
_08028B08:
	movs r0, #1
	strb r0, [r1]
_08028B0C:
	ldr r1, [sp, #4]
	ldr r2, [sp, #0xc]
	adds r0, r5, #0
	bl Player_GetColliderAttrAt
	movs r4, #0x80
	lsls r4, r4, #5
	adds r1, r4, #0
	ands r1, r0
	cmp r1, #0
	beq _08028B2A
	ldr r3, _08028BA4 @ =0x0000011F
	adds r1, r5, r3
	movs r0, #1
	strb r0, [r1]
_08028B2A:
	ldr r1, [sp, #8]
	ldr r2, [sp, #0xc]
	adds r0, r5, #0
	bl Player_GetColliderAttrAt
	adds r1, r4, #0
	ands r1, r0
	cmp r1, #0
	beq _08028B44
	ldr r4, _08028BA4 @ =0x0000011F
	adds r1, r5, r4
	movs r0, #1
	strb r0, [r1]
_08028B44:
	mov r6, r8
	ldrb r0, [r6]
	cmp r0, #0
	beq _08028BBA
	movs r6, #0
	ldr r7, _08028BA8 @ =0xFFFFF000
_08028B50:
	lsls r0, r6, #2
	mov r1, sp
	adds r4, r1, r0
	ldr r0, [r4]
	ldr r1, [sp, #0xc]
	bl GetTileAttr
	lsls r0, r0, #0x10
	movs r1, #0xc0
	lsls r1, r1, #0x17
	ands r1, r0
	cmp r1, #0
	beq _08028BB0
	ldr r0, [r4]
	ands r0, r7
	movs r2, #0x80
	lsls r2, r2, #4
	adds r0, r0, r2
	ldr r1, [sp, #0xc]
	ands r1, r7
	ldr r3, _08028BAC @ =0x00000FFF
	adds r1, r1, r3
	bl Collision_GetConveyorSpeedAtTilesOnly
	ldr r1, [r5, #0x54]
	adds r0, r1, r0
	str r0, [r5, #0x54]
	cmp r6, #0
	bne _08028BBA
	ldr r1, [r5, #0x58]
	bl Collision_PushOutUpTilesOnly
	cmp r0, #0
	bge _08028BBA
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	bl Collision_PushOutUpTilesOnly
	ldr r1, [r5, #0x58]
	adds r1, r1, r0
	str r1, [r5, #0x58]
	b _08028BBA
	.align 2, 0
_08028BA4: .4byte 0x0000011F
_08028BA8: .4byte 0xFFFFF000
_08028BAC: .4byte 0x00000FFF
_08028BB0:
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #2
	bls _08028B50
_08028BBA:
	movs r0, #0
_08028BBC:
	add sp, #0x20
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r1}
	bx r1
