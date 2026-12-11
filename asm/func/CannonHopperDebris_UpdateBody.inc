	push {r4, r5, lr}
	adds r5, r0, #0
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x5c]
	adds r0, r0, r1
	str r0, [r5, #0x54]
	movs r0, #0xf5
	muls r0, r1, r0
	cmp r0, #0
	bge _080C7072
	adds r0, #0xff
_080C7072:
	asrs r0, r0, #8
	str r0, [r5, #0x5c]
	ldr r0, [r5, #0x58]
	ldr r1, [r5, #0x60]
	adds r0, r0, r1
	str r0, [r5, #0x58]
	ldrb r0, [r5, #0x13]
	cmp r0, #0
	beq _080C7094
	adds r0, r1, #0
	adds r0, #0x20
	str r0, [r5, #0x60]
	movs r1, #0xe0
	lsls r1, r1, #3
	cmp r0, r1
	ble _080C7094
	str r1, [r5, #0x60]
_080C7094:
	adds r0, r5, #0
	bl Entity_UpdateMotion
	ldrb r0, [r5, #0x12]
	subs r0, #1
	strb r0, [r5, #0x12]
	ldrb r0, [r5, #0x13]
	cmp r0, #0
	beq _080C70D8
	ldr r4, [r5, #0x54]
	ldr r2, [r5, #0x58]
	ldr r0, _080C70D4 @ =0xFFFFFE00
	adds r3, r2, r0
	ldrb r1, [r5, #0xa]
	movs r0, #0x20
	ands r0, r1
	cmp r0, #0
	beq _080C70BE
	movs r0, #0x80
	lsls r0, r0, #2
	adds r3, r2, r0
_080C70BE:
	adds r0, r4, #0
	adds r1, r3, #0
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	beq _080C70EA
	movs r0, #0
	strb r0, [r5, #0x12]
	b _080C70EA
	.align 2, 0
_080C70D4: .4byte 0xFFFFFE00
_080C70D8:
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	bl Collision_FindFloorY
	adds r1, r0, #0
	ldr r0, [r5, #0x58]
	cmp r0, r1
	ble _080C70EA
	str r1, [r5, #0x58]
_080C70EA:
	ldrb r0, [r5, #0x12]
	cmp r0, #0
	bne _080C7116
	ldr r0, [r5, #0x28]
	adds r4, r5, #0
	adds r4, #0x54
	adds r1, r4, #0
	bl CreateCannonHopperDebrisParts
	movs r0, #1
	adds r1, r4, #0
	bl CreateBattleVFX
	ldr r1, _080C711C @ =gVFXFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r5, #0x14]
_080C7116:
	pop {r4, r5}
	pop {r0}
	bx r0
	.align 2, 0
_080C711C: .4byte gVFXFnTable
