	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #8
	adds r6, r0, #0
	adds r5, r6, #0
	adds r5, #0xb4
	ldr r0, [r5]
	mov sb, r0
	ldrb r7, [r6, #0xe]
	cmp r7, #0
	beq _0803A126
	b _0803A234
_0803A126:
	ldrb r1, [r6, #0xa]
	movs r0, #4
	movs r2, #0
	mov sl, r2
	orrs r0, r1
	strb r0, [r6, #0xa]
	adds r4, r6, #0
	adds r4, #0x74
	ldr r0, _0803A198 @ =sShieldFlyRollHitboxDefs
	mov r8, r0
	adds r2, r6, #0
	adds r2, #0x54
	adds r0, r4, #0
	mov r1, r8
	movs r3, #1
	bl Hitbox_InitBody
	str r6, [r4, #0x2c]
	str r7, [r4, #0x24]
	mov r0, sb
	bl Zero_CalcShieldBonus
	adds r2, r0, #0
	adds r2, #0xc
	lsls r2, r2, #0x18
	lsrs r2, r2, #0x18
	ldr r1, _0803A19C @ =sShieldFlyElements
	ldrb r0, [r5, #0xd]
	adds r0, r0, r1
	ldrb r3, [r0]
	movs r0, #1
	rsbs r0, r0, #0
	str r0, [sp]
	str r0, [sp, #4]
	adds r0, r4, #0
	mov r1, r8
	bl Hitbox_InitWeaponBody
	ldr r0, _0803A1A0 @ =ShieldFly_OnHit
	str r0, [r4, #0x24]
	movs r1, #0x8e
	lsls r1, r1, #8
	adds r0, r6, #0
	bl Entity_SetMotion
	ldrb r0, [r6, #0x10]
	cmp r0, #2
	bne _0803A1C2
	ldrb r2, [r6, #0xa]
	lsrs r0, r2, #4
	movs r1, #1
	bics r1, r0
	cmp r1, #0
	beq _0803A1A4
	movs r0, #0x10
	orrs r0, r2
	b _0803A1A8
	.align 2, 0
_0803A198: .4byte sShieldFlyRollHitboxDefs
_0803A19C: .4byte sShieldFlyElements
_0803A1A0: .4byte ShieldFly_OnHit
_0803A1A4:
	movs r0, #0xef
	ands r0, r2
_0803A1A8:
	strb r0, [r6, #0xa]
	adds r0, r6, #0
	adds r0, #0x4c
	strb r1, [r0]
	adds r3, r6, #0
	adds r3, #0x4a
	lsls r1, r1, #4
	ldrb r2, [r3]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
_0803A1C2:
	ldrb r1, [r6, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _0803A1E8
	ldr r1, _0803A1E4 @ =sShieldFlyRollOffsets
	ldrb r0, [r6, #0x10]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r2, #0
	ldrsh r1, [r0, r2]
	ldr r0, [r6, #0x54]
	adds r0, r0, r1
	str r0, [r6, #0x54]
	movs r0, #0xc0
	lsls r0, r0, #2
	b _0803A1FC
	.align 2, 0
_0803A1E4: .4byte sShieldFlyRollOffsets
_0803A1E8:
	ldr r1, _0803A270 @ =sShieldFlyRollOffsets
	ldrb r0, [r6, #0x10]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r2, #0
	ldrsh r1, [r0, r2]
	ldr r0, [r6, #0x54]
	subs r0, r0, r1
	str r0, [r6, #0x54]
	ldr r0, _0803A274 @ =0xFFFFFD00
_0803A1FC:
	str r0, [r6, #0x5c]
	ldrb r1, [r6, #0x10]
	movs r0, #0x40
	str r0, [r6, #0x64]
	ldr r0, _0803A278 @ =sShieldFlyThrowOffsets
	lsls r1, r1, #2
	adds r0, #2
	adds r1, r1, r0
	movs r0, #0
	ldrsh r1, [r1, r0]
	ldr r0, [r6, #0x58]
	adds r0, r0, r1
	str r0, [r6, #0x58]
	movs r1, #0
	str r1, [r6, #0x60]
	movs r0, #0x20
	strb r0, [r6, #0x12]
	strb r1, [r6, #0x13]
	adds r0, r6, #0
	adds r0, #0xb4
	ldr r0, [r0]
	adds r1, r6, #0
	movs r2, #0
	bl CreateShieldSweep
	ldrb r0, [r6, #0xe]
	adds r0, #1
	strb r0, [r6, #0xe]
_0803A234:
	ldr r0, [r6, #0x54]
	ldr r2, [r6, #0x5c]
	adds r0, r0, r2
	str r0, [r6, #0x54]
	ldr r0, [r6, #0x58]
	ldr r1, [r6, #0x60]
	adds r0, r0, r1
	str r0, [r6, #0x58]
	adds r1, #0x40
	str r1, [r6, #0x60]
	movs r0, #0xe0
	lsls r0, r0, #3
	adds r3, r2, #0
	cmp r1, r0
	ble _0803A254
	str r0, [r6, #0x60]
_0803A254:
	ldrb r1, [r6, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _0803A27C
	ldr r0, [r6, #0x64]
	adds r0, r3, r0
	str r0, [r6, #0x5c]
	movs r1, #0xa0
	lsls r1, r1, #3
	cmp r0, r1
	ble _0803A28A
	b _0803A288
	.align 2, 0
_0803A270: .4byte sShieldFlyRollOffsets
_0803A274: .4byte 0xFFFFFD00
_0803A278: .4byte sShieldFlyThrowOffsets
_0803A27C:
	ldr r0, [r6, #0x64]
	subs r0, r2, r0
	str r0, [r6, #0x5c]
	ldr r1, _0803A2B8 @ =0xFFFFFB00
	cmp r0, r1
	bge _0803A28A
_0803A288:
	str r1, [r6, #0x5c]
_0803A28A:
	ldr r0, [r6, #0x54]
	ldr r1, [r6, #0x58]
	movs r2, #0xd0
	lsls r2, r2, #4
	adds r1, r1, r2
	bl Collision_FindFloorY
	adds r3, r0, #0
	ldr r0, _0803A2BC @ =0xFFFFF300
	adds r2, r3, r0
	ldr r1, [r6, #0x58]
	cmp r2, r1
	bge _0803A308
	movs r0, #0
	str r0, [r6, #0x60]
	subs r1, r1, r2
	movs r0, #0xf0
	lsls r0, r0, #4
	cmp r1, r0
	ble _0803A2C0
	movs r0, #1
	strb r0, [r6, #0x13]
	b _0803A2C2
	.align 2, 0
_0803A2B8: .4byte 0xFFFFFB00
_0803A2BC: .4byte 0xFFFFF300
_0803A2C0:
	str r2, [r6, #0x58]
_0803A2C2:
	mov r0, sb
	adds r0, #0xb4
	ldrb r0, [r0, #0xe]
	cmp r0, #1
	bne _0803A334
	ldrb r1, [r6, #0x12]
	movs r0, #3
	ands r0, r1
	cmp r0, #0
	bne _0803A334
	ldr r0, [r6, #0x58]
	subs r1, r0, r2
	cmp r1, #0
	blt _0803A2EC
	ldr r0, _0803A2E8 @ =0x00000FFF
	cmp r1, r0
	ble _0803A2F4
	b _0803A334
	.align 2, 0
_0803A2E8: .4byte 0x00000FFF
_0803A2EC:
	subs r1, r2, r0
	ldr r0, _0803A304 @ =0x00000FFF
	cmp r1, r0
	bgt _0803A334
_0803A2F4:
	ldr r1, [r6, #0x54]
	movs r0, #0xd0
	lsls r0, r0, #4
	adds r2, r2, r0
	mov r0, sb
	bl CreateShieldSweepElec
	b _0803A334
	.align 2, 0
_0803A304: .4byte 0x00000FFF
_0803A308:
	subs r1, r2, r1
	ldr r0, _0803A350 @ =0x000007FF
	cmp r1, r0
	bgt _0803A334
	movs r0, #0
	str r0, [r6, #0x60]
	str r2, [r6, #0x58]
	mov r0, sb
	adds r0, #0xb4
	ldrb r0, [r0, #0xe]
	cmp r0, #1
	bne _0803A334
	ldrb r1, [r6, #0x12]
	movs r0, #3
	ands r0, r1
	cmp r0, #0
	bne _0803A334
	ldr r1, [r6, #0x54]
	mov r0, sb
	adds r2, r3, #0
	bl CreateShieldSweepElec
_0803A334:
	ldrb r1, [r6, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _0803A354
	ldr r0, [r6, #0x54]
	movs r1, #0xd0
	lsls r1, r1, #4
	adds r0, r0, r1
	ldr r1, [r6, #0x58]
	bl Collision_PushOutLeft
	b _0803A360
	.align 2, 0
_0803A350: .4byte 0x000007FF
_0803A354:
	ldr r0, [r6, #0x54]
	ldr r2, _0803A3B0 @ =0xFFFFF300
	adds r0, r0, r2
	ldr r1, [r6, #0x58]
	bl Collision_PushOutRight
_0803A360:
	cmp r0, #0
	beq _0803A368
	movs r0, #1
	strb r0, [r6, #0x13]
_0803A368:
	adds r0, r6, #0
	adds r0, #0x8c
	ldr r0, [r0]
	movs r1, #0x80
	lsls r1, r1, #1
	ands r0, r1
	cmp r0, #0
	beq _0803A37C
	movs r0, #1
	strb r0, [r6, #0x13]
_0803A37C:
	ldrb r0, [r6, #0x12]
	subs r0, #1
	strb r0, [r6, #0x12]
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0xff
	beq _0803A390
	ldrb r0, [r6, #0x13]
	cmp r0, #0
	beq _0803A3A0
_0803A390:
	adds r1, r6, #0
	adds r1, #0xb4
	movs r0, #0xc0
	strb r0, [r1, #0xc]
	movs r0, #2
	strb r0, [r6, #0xd]
	movs r0, #0
	strb r0, [r6, #0xe]
_0803A3A0:
	add sp, #8
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_0803A3B0: .4byte 0xFFFFF300
