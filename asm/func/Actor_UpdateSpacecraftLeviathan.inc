	push {r4, r5, r6, lr}
	adds r6, r0, #0
	ldrb r0, [r6, #0xd]
	cmp r0, #7
	bls _080D2204
	b _080D23A6
_080D2204:
	lsls r0, r0, #2
	ldr r1, _080D2210 @ =_080D2214
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080D2210: .4byte _080D2214
_080D2214: @ jump table
	.4byte _080D2234 @ case 0
	.4byte _080D22B4 @ case 1
	.4byte _080D22F8 @ case 2
	.4byte _080D2318 @ case 3
	.4byte _080D232E @ case 4
	.4byte _080D2380 @ case 5
	.4byte _080D2390 @ case 6
	.4byte _080D23A6 @ case 7
_080D2234:
	ldr r2, _080D22DC @ =gCharaTilenums
	movs r0, #0xbd
	lsls r0, r0, #1
	adds r2, r2, r0
	ldr r1, _080D22E0 @ =gCharaPalIDs
	adds r1, r1, r0
	movs r3, #8
	movs r0, #0xf3
	lsls r0, r0, #2
	strh r0, [r2]
	strh r3, [r1]
	ldr r1, _080D22E4 @ =0x0000BD10
	adds r0, r6, #0
	bl Entity_SetMotion
	movs r2, #1
	ldrb r1, [r6, #0xa]
	movs r0, #0x10
	orrs r0, r1
	strb r0, [r6, #0xa]
	adds r0, r6, #0
	adds r0, #0x4c
	movs r5, #0
	strb r2, [r0]
	adds r3, r6, #0
	adds r3, #0x4a
	movs r2, #0x10
	ldrb r1, [r3]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r1
	orrs r0, r2
	strb r0, [r3]
	ldrb r1, [r6, #0xa]
	movs r0, #4
	orrs r0, r1
	strb r0, [r6, #0xa]
	adds r4, r6, #0
	adds r4, #0x74
	ldr r1, _080D22E8 @ =sHitboxDefs_08370B58+(24*1)
	adds r2, r6, #0
	adds r2, #0x54
	adds r0, r4, #0
	movs r3, #9
	bl Hitbox_InitBody
	str r6, [r4, #0x2c]
	str r5, [r4, #0x24]
	ldr r0, [r6, #0x54]
	ldr r1, [r6, #0x58]
	bl Collision_FindLeftWallX
	movs r1, #0x80
	lsls r1, r1, #4
	adds r0, r0, r1
	str r0, [r6, #0x64]
	ldr r0, _080D22EC @ =gStageRun+232
	ldr r0, [r0, #0x38]
	ldr r2, _080D22F0 @ =0x000087FF
	adds r0, r0, r2
	str r0, [r6, #0x54]
	ldrb r0, [r6, #0xd]
	adds r0, #1
	strb r0, [r6, #0xd]
_080D22B4:
	adds r0, r6, #0
	bl Entity_UpdateMotion
	ldr r0, [r6, #0x54]
	ldr r1, _080D22F4 @ =0xFFFFF800
	adds r0, r0, r1
	str r0, [r6, #0x54]
	ldr r1, [r6, #0x64]
	cmp r0, r1
	bge _080D23A6
	movs r0, #0x56
	bl PlaySound
	ldr r0, [r6, #0x64]
	str r0, [r6, #0x54]
	adds r1, r6, #0
	adds r1, #0x94
	movs r0, #0x5a
	strb r0, [r1]
	b _080D23A0
	.align 2, 0
_080D22DC: .4byte gCharaTilenums
_080D22E0: .4byte gCharaPalIDs
_080D22E4: .4byte 0x0000BD10
_080D22E8: .4byte sHitboxDefs_08370B58+(24*1)
_080D22EC: .4byte gStageRun+232
_080D22F0: .4byte 0x000087FF
_080D22F4: .4byte 0xFFFFF800
_080D22F8:
	adds r0, r6, #0
	bl Entity_UpdateMotion
	ldr r0, [r6, #0x18]
	ldrb r1, [r0, #9]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	beq _080D23A6
	ldr r1, _080D2314 @ =0x0000BD12
	adds r0, r6, #0
	bl Entity_SetMotion
	b _080D23A0
	.align 2, 0
_080D2314: .4byte 0x0000BD12
_080D2318:
	adds r0, r6, #0
	bl Entity_UpdateMotion
	adds r0, r6, #0
	adds r0, #0x73
	ldrb r0, [r0]
	cmp r0, #3
	bne _080D23A6
	movs r0, #0
	str r0, [r6, #0x60]
	b _080D23A0
_080D232E:
	adds r0, r6, #0
	bl Entity_UpdateMotion
	ldr r1, [r6, #0x60]
	ldr r0, _080D2374 @ =0x000006FF
	cmp r1, r0
	bgt _080D2342
	adds r0, r1, #0
	adds r0, #0x2a
	str r0, [r6, #0x60]
_080D2342:
	ldr r1, [r6, #0x58]
	ldr r0, [r6, #0x60]
	adds r1, r1, r0
	str r1, [r6, #0x58]
	ldr r0, [r6, #0x54]
	movs r2, #0xc0
	lsls r2, r2, #3
	adds r1, r1, r2
	bl Collision_PushOutUpTilesOnly
	cmp r0, #0
	beq _080D23A6
	ldr r0, [r6, #0x54]
	ldr r1, [r6, #0x58]
	bl Collision_FindFloorY
	ldr r1, _080D2378 @ =0xFFFFFA00
	adds r0, r0, r1
	str r0, [r6, #0x58]
	ldr r1, _080D237C @ =0x0000BD1B
	adds r0, r6, #0
	bl Entity_SetMotion
	b _080D23A0
	.align 2, 0
_080D2374: .4byte 0x000006FF
_080D2378: .4byte 0xFFFFFA00
_080D237C: .4byte 0x0000BD1B
_080D2380:
	adds r0, r6, #0
	bl Entity_UpdateMotion
	ldr r0, [r6, #0x18]
	ldrb r1, [r0, #9]
	movs r0, #2
	ands r0, r1
	b _080D239C
_080D2390:
	ldr r1, _080D23AC @ =0x0000BD1B
	adds r0, r6, #0
	movs r2, #1
	bl Actor_TeleportOut
	lsls r0, r0, #0x10
_080D239C:
	cmp r0, #0
	beq _080D23A6
_080D23A0:
	ldrb r0, [r6, #0xd]
	adds r0, #1
	strb r0, [r6, #0xd]
_080D23A6:
	pop {r4, r5, r6}
	pop {r0}
	bx r0
	.align 2, 0
_080D23AC: .4byte 0x0000BD1B
