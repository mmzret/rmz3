	push {r4, r5, r6, r7, lr}
	mov r7, r8
	push {r7}
	sub sp, #8
	adds r6, r0, #0
	adds r0, #0xb4
	ldr r4, [r0]
	ldr r0, [r0, #4]
	mov r8, r0
	ldrb r0, [r4, #0xc]
	cmp r0, #1
	bls _0803A920
	ldrb r1, [r6, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r2, #0
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r6, #0xa]
	adds r0, r6, #0
	adds r0, #0x8c
	str r2, [r0]
	adds r0, #4
	str r2, [r0]
	adds r0, #4
	strb r2, [r0]
	ldrb r1, [r6, #0xa]
	movs r0, #0xfb
	ands r0, r1
	strb r0, [r6, #0xa]
	ldr r1, _0803A91C @ =gWeaponFnTable
	ldrb r0, [r6, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #3
	str r1, [r6, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #0xc]
	str r0, [r6, #0x14]
	b _0803AA20
	.align 2, 0
_0803A91C: .4byte gWeaponFnTable
_0803A920:
	adds r0, r6, #0
	bl Entity_UpdateMotion
	ldrb r0, [r6, #0x10]
	cmp r0, #0
	bne _0803A9E0
	adds r0, r6, #0
	adds r0, #0x8c
	ldr r0, [r0]
	movs r1, #0x80
	lsls r1, r1, #5
	ands r0, r1
	cmp r0, #0
	beq _0803A942
	movs r0, #0x2b
	bl PlaySound
_0803A942:
	ldrb r0, [r6, #0x12]
	subs r0, #1
	strb r0, [r6, #0x12]
	lsls r0, r0, #0x18
	lsrs r2, r0, #0x18
	cmp r2, #0
	beq _0803AA08
	ldr r0, [r6, #0x54]
	ldr r1, [r6, #0x5c]
	adds r0, r0, r1
	str r0, [r6, #0x54]
	cmp r2, #0xb
	bhi _0803A98C
	ldr r0, [r6, #0x64]
	adds r0, r1, r0
	str r0, [r6, #0x5c]
	ldrb r1, [r6, #0x12]
	movs r0, #0xc
	subs r0, r0, r1
	lsls r7, r0, #8
	adds r4, r7, #0
	adds r0, r4, #0
	movs r1, #0xc
	bl __divsi3
	adds r7, r0, #0
	movs r5, #0x80
	lsls r5, r5, #1
	adds r7, r7, r5
	rsbs r4, r4, #0
	adds r0, r4, #0
	movs r1, #0xc
	bl __divsi3
	adds r4, r0, #0
	adds r4, r4, r5
	b _0803A992
_0803A98C:
	movs r4, #0x80
	lsls r4, r4, #1
	adds r7, r4, #0
_0803A992:
	adds r0, r6, #0
	adds r0, #0x50
	strh r7, [r0]
	adds r0, #2
	strh r4, [r0]
	adds r4, #0x10
	adds r0, r4, #0
	cmp r4, #0
	bge _0803A9A6
	adds r0, #0x1f
_0803A9A6:
	asrs r4, r0, #5
	cmp r4, #0
	beq _0803AA20
	mov r0, r8
	bl Zero_CalcSaberBonus
	adds r0, #8
	lsls r0, r0, #0x18
	lsrs r5, r0, #0x18
	cmp r4, #7
	ble _0803A9BE
	movs r4, #7
_0803A9BE:
	adds r0, r6, #0
	adds r0, #0x74
	lsls r1, r4, #1
	adds r1, r1, r4
	lsls r1, r1, #4
	ldr r2, _0803A9DC @ =sWeapon5HitboxDefs
	adds r1, r1, r2
	movs r3, #1
	rsbs r3, r3, #0
	str r3, [sp]
	str r3, [sp, #4]
	adds r2, r5, #0
	bl Hitbox_InitWeaponBody
	b _0803AA20
	.align 2, 0
_0803A9DC: .4byte sWeapon5HitboxDefs
_0803A9E0:
	ldrb r0, [r4, #0xc]
	cmp r0, #1
	bhi _0803AA08
	ldr r0, [r4, #0x54]
	str r0, [r6, #0x54]
	ldr r0, [r4, #0x58]
	str r0, [r6, #0x58]
	adds r0, r4, #0
	adds r0, #0x50
	ldrh r1, [r0]
	adds r0, r6, #0
	adds r0, #0x50
	strh r1, [r0]
	adds r0, r4, #0
	adds r0, #0x52
	ldrh r1, [r0]
	adds r0, r6, #0
	adds r0, #0x52
	strh r1, [r0]
	b _0803AA20
_0803AA08:
	ldr r1, _0803AA2C @ =gWeaponFnTable
	ldrb r0, [r6, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r6, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r6, #0x14]
	adds r0, r6, #0
	bl SaberWave_Die
_0803AA20:
	add sp, #8
	pop {r3}
	mov r8, r3
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_0803AA2C: .4byte gWeaponFnTable
