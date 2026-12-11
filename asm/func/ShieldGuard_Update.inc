	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0xc
	adds r5, r0, #0
	adds r4, r5, #0
	adds r4, #0xb4
	ldr r0, [r4]
	str r0, [sp]
	ldrb r0, [r0, #0xc]
	cmp r0, #1
	bls _08039108
	ldr r1, _08039104 @ =gWeaponFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r5, #0x14]
	b _080392F2
	.align 2, 0
_08039104: .4byte gWeaponFnTable
_08039108:
	ldrb r0, [r4, #0xe]
	cmp r0, #0x63
	bhi _08039112
	adds r0, #1
	strb r0, [r4, #0xe]
_08039112:
	ldr r1, [sp]
	movs r2, #0x9b
	lsls r2, r2, #1
	adds r0, r1, r2
	ldrb r1, [r0]
	movs r0, #8
	ands r0, r1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov sb, r0
	cmp r0, #0
	bne _0803913A
	ldr r3, [sp]
	movs r1, #0x97
	lsls r1, r1, #1
	adds r0, r3, r1
	ldrb r1, [r0]
	str r0, [sp, #4]
	cmp r1, #0xff
	bne _08039178
_0803913A:
	ldrb r1, [r5, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r2, #0
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r5, #0xa]
	adds r0, r5, #0
	adds r0, #0x8c
	str r2, [r0]
	adds r0, #4
	str r2, [r0]
	adds r0, #4
	strb r2, [r0]
	ldrb r1, [r5, #0xa]
	movs r0, #0xfb
	ands r0, r1
	strb r0, [r5, #0xa]
	ldr r1, _08039174 @ =gWeaponFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #3
	str r1, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #0xc]
	str r0, [r5, #0x14]
	b _080392F2
	.align 2, 0
_08039174: .4byte gWeaponFnTable
_08039178:
	ldr r0, [sp]
	movs r1, #0x2f
	bl Zero_IsElfUsed
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov r8, r0
	cmp r0, #0
	beq _08039228
	ldrb r0, [r4, #0xe]
	cmp r0, #3
	bhi _080391F4
	ldrb r0, [r4, #0xc]
	cmp r0, #0
	bne _080391B0
	adds r0, r5, #0
	adds r0, #0x74
	ldr r3, [sp, #4]
	ldrb r2, [r3]
	lsls r1, r2, #1
	adds r1, r1, r2
	lsls r1, r1, #3
	ldr r2, _080391F0 @ =sShieldGuardHitboxDefs+120
	adds r1, r1, r2
	bl Hitbox_SetDefs
	movs r0, #1
	strb r0, [r4, #0xc]
_080391B0:
	ldrb r0, [r4, #0xd]
	adds r6, r4, #0
	adds r7, r5, #0
	adds r7, #0x70
	adds r1, r5, #0
	adds r1, #0x4c
	str r1, [sp, #8]
	movs r2, #0x4a
	adds r2, r2, r5
	mov sl, r2
	cmp r0, #0
	beq _0803925A
	movs r4, #0
	cmp sb, r0
	bhs _080391E6
_080391CE:
	movs r0, #3
	adds r1, r5, #0
	adds r1, #0x64
	movs r2, #0
	bl CreatePickupItem
	adds r0, r4, #1
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	ldrb r3, [r6, #0xd]
	cmp r4, r3
	blo _080391CE
_080391E6:
	movs r0, #0x1c
	bl PlaySound
	b _0803925A
	.align 2, 0
_080391F0: .4byte sShieldGuardHitboxDefs+120
_080391F4:
	adds r0, r5, #0
	adds r0, #0x74
	ldr r1, [sp, #4]
	ldrb r2, [r1]
	lsls r1, r2, #1
	adds r1, r1, r2
	lsls r1, r1, #3
	ldr r2, _08039224 @ =sShieldGuardHitboxDefs
	adds r1, r1, r2
	bl Hitbox_SetDefs
	mov r2, sb
	strb r2, [r4, #0xc]
	adds r6, r4, #0
	adds r7, r5, #0
	adds r7, #0x70
	adds r3, r5, #0
	adds r3, #0x4c
	str r3, [sp, #8]
	movs r0, #0x4a
	adds r0, r0, r5
	mov sl, r0
	b _0803925A
	.align 2, 0
_08039224: .4byte sShieldGuardHitboxDefs
_08039228:
	ldrb r0, [r4, #0xc]
	adds r6, r4, #0
	adds r7, r5, #0
	adds r7, #0x70
	adds r1, r5, #0
	adds r1, #0x4c
	str r1, [sp, #8]
	movs r2, #0x4a
	adds r2, r2, r5
	mov sl, r2
	cmp r0, #1
	bne _0803925A
	adds r0, r5, #0
	adds r0, #0x74
	ldr r3, [sp, #4]
	ldrb r2, [r3]
	lsls r1, r2, #1
	adds r1, r1, r2
	lsls r1, r1, #3
	ldr r2, _080392B0 @ =sShieldGuardHitboxDefs
	adds r1, r1, r2
	bl Hitbox_SetDefs
	mov r0, r8
	strb r0, [r6, #0xc]
_0803925A:
	ldrb r0, [r5, #0x1e]
	lsls r0, r0, #8
	ldrb r1, [r7]
	orrs r1, r0
	ldr r2, _080392B4 @ =gShieldGuardMotions
	ldr r3, [sp, #4]
	ldrb r0, [r3]
	lsls r0, r0, #1
	adds r0, r0, r2
	ldrh r2, [r0]
	cmp r1, r2
	beq _0803929A
	adds r0, r5, #0
	adds r1, r2, #0
	bl Entity_SetMotion
	adds r0, r5, #0
	adds r0, #0x74
	ldrb r2, [r6, #0xc]
	lsls r1, r2, #4
	subs r1, r1, r2
	lsls r1, r1, #3
	ldr r2, [sp, #4]
	ldrb r3, [r2]
	lsls r2, r3, #1
	adds r2, r2, r3
	lsls r2, r2, #3
	ldr r3, _080392B0 @ =sShieldGuardHitboxDefs
	adds r2, r2, r3
	adds r1, r1, r2
	bl Hitbox_SetDefs
_0803929A:
	ldr r3, [sp]
	ldrb r0, [r3, #0xa]
	lsrs r2, r0, #4
	movs r0, #1
	ands r2, r0
	cmp r2, #0
	beq _080392B8
	ldrb r1, [r5, #0xa]
	movs r0, #0x10
	orrs r0, r1
	b _080392BE
	.align 2, 0
_080392B0: .4byte sShieldGuardHitboxDefs
_080392B4: .4byte gShieldGuardMotions
_080392B8:
	ldrb r1, [r5, #0xa]
	movs r0, #0xef
	ands r0, r1
_080392BE:
	strb r0, [r5, #0xa]
	adds r1, r2, #0
	movs r4, #0
	ldr r0, [sp, #8]
	strb r1, [r0]
	lsls r1, r1, #4
	mov r3, sl
	ldrb r2, [r3]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
	adds r0, r5, #0
	bl Entity_UpdateMotion
	ldr r1, _08039304 @ =sShieldGuardUpdates
	ldr r2, [sp, #4]
	ldrb r0, [r2]
	lsls r0, r0, #2
	adds r0, r0, r1
	ldr r1, [r0]
	adds r0, r5, #0
	bl _call_via_r1
	strb r4, [r6, #0xd]
_080392F2:
	add sp, #0xc
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08039304: .4byte sShieldGuardUpdates
