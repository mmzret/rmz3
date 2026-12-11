	push {r4, r5, r6, lr}
	adds r6, r0, #0
	ldrb r0, [r6, #0xe]
	cmp r0, #0x15
	bls _080B07D4
	b _080B0BA4
_080B07D4:
	lsls r0, r0, #2
	ldr r1, _080B07E0 @ =_080B07E4
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080B07E0: .4byte _080B07E4
_080B07E4: @ jump table
	.4byte _080B083C @ case 0
	.4byte _080B089C @ case 1
	.4byte _080B09B0 @ case 2
	.4byte _080B09E4 @ case 3
	.4byte _080B0B92 @ case 4
	.4byte _080B0BA4 @ case 5
	.4byte _080B0BA4 @ case 6
	.4byte _080B0BA4 @ case 7
	.4byte _080B0BA4 @ case 8
	.4byte _080B0BA4 @ case 9
	.4byte _080B0AB8 @ case 10
	.4byte _080B0AC8 @ case 11
	.4byte _080B0BA4 @ case 12
	.4byte _080B0BA4 @ case 13
	.4byte _080B0BA4 @ case 14
	.4byte _080B0BA4 @ case 15
	.4byte _080B0BA4 @ case 16
	.4byte _080B0BA4 @ case 17
	.4byte _080B0BA4 @ case 18
	.4byte _080B0BA4 @ case 19
	.4byte _080B0B34 @ case 20
	.4byte _080B0B5E @ case 21
_080B083C:
	adds r0, r6, #0
	bl Entity_InitSprite
	adds r0, r6, #0
	bl Entity_InitCharaSprite
	ldrb r1, [r6, #0xa]
	movs r0, #2
	movs r5, #0
	orrs r0, r1
	movs r1, #1
	orrs r0, r1
	movs r1, #4
	orrs r0, r1
	strb r0, [r6, #0xa]
	adds r4, r6, #0
	adds r4, #0x74
	ldr r1, _080B08B8 @ =sOmegaZXProjHitboxDefs+(24*22)
	adds r2, r6, #0
	adds r2, #0x54
	adds r0, r4, #0
	movs r3, #2
	bl Hitbox_InitBody
	str r6, [r4, #0x2c]
	str r5, [r4, #0x24]
	adds r1, r6, #0
	adds r1, #0x25
	movs r0, #7
	strb r0, [r1]
	movs r1, #0xba
	lsls r1, r1, #8
	adds r0, r6, #0
	bl Entity_SetMotion
	ldr r0, _080B08BC @ =0x00000133
	bl PlaySound
	str r5, [r6, #0x64]
	ldr r0, _080B08C0 @ =0xFFFFFD00
	str r0, [r6, #0x5c]
	movs r0, #0xff
	strb r0, [r6, #0x12]
	strb r5, [r6, #0x13]
	strb r5, [r6, #0x11]
	ldrb r0, [r6, #0xe]
	adds r0, #1
	strb r0, [r6, #0xe]
_080B089C:
	movs r4, #0
	adds r0, r6, #0
	bl Entity_UpdateMotion
	adds r0, r6, #0
	adds r0, #0x8c
	ldr r0, [r0]
	movs r5, #1
	ands r0, r5
	cmp r0, #0
	beq _080B08C4
	movs r0, #0xa
	strb r0, [r6, #0xe]
	b _080B0BA4
	.align 2, 0
_080B08B8: .4byte sOmegaZXProjHitboxDefs+(24*22)
_080B08BC: .4byte 0x00000133
_080B08C0: .4byte 0xFFFFFD00
_080B08C4:
	ldr r2, _080B08DC @ =pZero2
	ldr r3, [r2]
	ldrb r1, [r3, #0xa]
	adds r0, r5, #0
	ands r0, r1
	cmp r0, #0
	bne _080B08E0
	strb r4, [r6, #0xf]
	ldrb r0, [r6, #0xe]
	adds r0, #1
	strb r0, [r6, #0xe]
	b _080B099C
	.align 2, 0
_080B08DC: .4byte pZero2
_080B08E0:
	ldr r0, [r6, #0x54]
	ldr r1, [r3, #0x54]
	subs r3, r0, r1
	adds r4, r0, #0
	cmp r3, #0
	ble _080B08F6
	movs r0, #0x80
	lsls r0, r0, #5
	cmp r3, r0
	bgt _080B0900
	b _080B0952
_080B08F6:
	subs r1, r1, r4
	movs r0, #0x80
	lsls r0, r0, #5
	cmp r1, r0
	ble _080B0952
_080B0900:
	ldrb r0, [r6, #0x13]
	cmp r0, #0
	bne _080B0952
	ldr r0, [r2]
	ldr r0, [r0, #0x54]
	cmp r4, r0
	ble _080B0940
	ldr r1, _080B0938 @ =0xFFFFFD00
	adds r0, r4, r1
	str r0, [r6, #0x54]
	ldr r2, _080B093C @ =0xFFFFF500
	adds r0, r4, r2
	ldr r1, [r6, #0x58]
	bl Collision_PushOutRight
	adds r2, r0, #0
	cmp r2, #0
	beq _080B0948
	ldr r0, [r6, #0x54]
	adds r0, r0, r2
	str r0, [r6, #0x54]
	ldrb r0, [r6, #0xe]
	adds r0, #1
	strb r0, [r6, #0xe]
	movs r0, #1
	strb r0, [r6, #0xf]
	b _080B0948
	.align 2, 0
_080B0938: .4byte 0xFFFFFD00
_080B093C: .4byte 0xFFFFF500
_080B0940:
	movs r1, #0xc0
	lsls r1, r1, #2
	adds r0, r4, r1
	str r0, [r6, #0x54]
_080B0948:
	movs r4, #0xc0
	lsls r4, r4, #2
	movs r0, #0
	str r0, [r6, #0x68]
	b _080B099A
_080B0952:
	movs r0, #1
	strb r0, [r6, #0x13]
	ldr r1, [r6, #0x58]
	movs r2, #0x80
	lsls r2, r2, #2
	adds r0, r1, r2
	str r0, [r6, #0x58]
	movs r0, #0xa0
	lsls r0, r0, #4
	adds r1, r1, r0
	adds r0, r4, #0
	bl Collision_PushOutUp
	adds r2, r0, #0
	cmp r2, #0
	beq _080B0984
	ldr r0, [r6, #0x58]
	adds r0, r0, r2
	str r0, [r6, #0x58]
	movs r0, #0
	strb r0, [r6, #0xf]
	ldrb r0, [r6, #0xe]
	adds r0, #1
	strb r0, [r6, #0xe]
	b _080B0996
_080B0984:
	ldr r0, [r6, #0x68]
	movs r1, #0x80
	lsls r1, r1, #2
	adds r0, r0, r1
	str r0, [r6, #0x68]
	ldr r1, _080B09A8 @ =0x00002FFF
	cmp r0, r1
	ble _080B0996
	strb r2, [r6, #0x13]
_080B0996:
	movs r4, #0x80
	lsls r4, r4, #2
_080B099A:
	str r4, [r6, #0x5c]
_080B099C:
	ldr r0, [r6, #0x64]
	ldr r1, [r6, #0x5c]
	adds r0, r0, r1
	str r0, [r6, #0x64]
	ldr r1, _080B09AC @ =0x00000EFF
	b _080B0B10
	.align 2, 0
_080B09A8: .4byte 0x00002FFF
_080B09AC: .4byte 0x00000EFF
_080B09B0:
	ldr r0, _080B09CC @ =pZero2
	ldr r2, [r0]
	ldrb r1, [r2, #0xa]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	beq _080B09DA
	ldr r1, [r6, #0x54]
	ldr r0, [r2, #0x54]
	cmp r1, r0
	ble _080B09D4
	ldr r0, _080B09D0 @ =0xFFFFFD00
	b _080B09D8
	.align 2, 0
_080B09CC: .4byte pZero2
_080B09D0: .4byte 0xFFFFFD00
_080B09D4:
	movs r0, #0xc0
	lsls r0, r0, #2
_080B09D8:
	str r0, [r6, #0x5c]
_080B09DA:
	movs r0, #0x3c
	strb r0, [r6, #0x12]
	ldrb r0, [r6, #0xe]
	adds r0, #1
	strb r0, [r6, #0xe]
_080B09E4:
	movs r5, #0
	adds r0, r6, #0
	bl Entity_UpdateMotion
	ldr r0, _080B0A08 @ =pZero2
	ldr r0, [r0]
	ldrb r1, [r0, #0xa]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	bne _080B0A0C
	ldr r0, [r6, #0x54]
	ldr r1, [r6, #0x5c]
	adds r0, r0, r1
	str r0, [r6, #0x54]
_080B0A02:
	movs r5, #0xc0
	lsls r5, r5, #2
	b _080B0A74
	.align 2, 0
_080B0A08: .4byte pZero2
_080B0A0C:
	ldr r1, [r6, #0x5c]
	cmp r1, #0
	bge _080B0A34
	ldr r0, [r6, #0x54]
	adds r0, r0, r1
	str r0, [r6, #0x54]
	ldr r2, _080B0A30 @ =0xFFFFF800
	adds r0, r0, r2
	ldr r1, [r6, #0x58]
	bl Collision_PushOutRight
	adds r1, r0, #0
	cmp r1, #0
	beq _080B0A02
	ldr r0, [r6, #0x54]
	adds r0, r0, r1
	str r0, [r6, #0x54]
	b _080B0A68
	.align 2, 0
_080B0A30: .4byte 0xFFFFF800
_080B0A34:
	ldrb r0, [r6, #0xf]
	cmp r0, #0
	bne _080B0A64
	ldr r0, [r6, #0x54]
	adds r0, r0, r1
	str r0, [r6, #0x54]
	ldr r1, _080B0A60 @ =0xFFFFF800
	adds r0, r0, r1
	ldr r1, [r6, #0x58]
	bl Collision_FindFloorY
	adds r1, r0, #0
	ldr r0, [r6, #0x58]
	movs r2, #0x80
	lsls r2, r2, #4
	adds r0, r0, r2
	cmp r1, r0
	beq _080B0A02
	ldrb r0, [r6, #0xf]
	adds r0, #1
	strb r0, [r6, #0xf]
	b _080B0A02
	.align 2, 0
_080B0A60: .4byte 0xFFFFF800
_080B0A64:
	cmp r0, #1
	bne _080B0A74
_080B0A68:
	ldr r0, [r6, #0x58]
	movs r1, #0x80
	lsls r1, r1, #2
	adds r0, r0, r1
	str r0, [r6, #0x58]
	adds r5, r1, #0
_080B0A74:
	ldr r0, _080B0AB0 @ =gStageRun+232
	adds r4, r6, #0
	adds r4, #0x54
	adds r1, r4, #0
	bl Camera_GetDistance
	cmp r0, #0
	beq _080B0A9A
	ldrb r0, [r6, #0x12]
	cmp r0, #0
	beq _080B0A94
	subs r0, #1
	strb r0, [r6, #0x12]
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _080B0A9A
_080B0A94:
	ldrb r0, [r6, #0xe]
	adds r0, #1
	strb r0, [r6, #0xe]
_080B0A9A:
	ldr r0, [r6, #0x64]
	adds r0, r0, r5
	str r0, [r6, #0x64]
	ldr r1, _080B0AB4 @ =0x00000EFF
	cmp r0, r1
	bgt _080B0AA8
	b _080B0BA4
_080B0AA8:
	ldrb r2, [r6, #0x11]
	adds r0, r6, #0
	adds r1, r4, #0
	b _080B0B1C
	.align 2, 0
_080B0AB0: .4byte gStageRun+232
_080B0AB4: .4byte 0x00000EFF
_080B0AB8:
	ldr r0, [r6, #0x58]
	movs r1, #0x80
	lsls r1, r1, #5
	adds r0, r0, r1
	str r0, [r6, #0x68]
	ldrb r0, [r6, #0xe]
	adds r0, #1
	strb r0, [r6, #0xe]
_080B0AC8:
	ldr r2, [r6, #0x58]
	ldr r0, _080B0B2C @ =0xFFFFFC00
	adds r1, r2, r0
	ldr r3, [r6, #0x68]
	subs r1, r3, r1
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r0, r0, #3
	asrs r0, r0, #8
	adds r2, r2, r0
	str r2, [r6, #0x58]
	cmp r2, r3
	ble _080B0AE6
	movs r0, #1
	strb r0, [r6, #0xe]
_080B0AE6:
	ldr r0, [r6, #0x54]
	ldr r1, [r6, #0x58]
	movs r2, #0x80
	lsls r2, r2, #4
	adds r1, r1, r2
	bl Collision_PushOutUp
	adds r1, r0, #0
	cmp r1, #0
	beq _080B0B04
	ldr r0, [r6, #0x58]
	adds r0, r0, r1
	str r0, [r6, #0x58]
	movs r0, #2
	strb r0, [r6, #0xe]
_080B0B04:
	ldr r0, [r6, #0x64]
	movs r1, #0xc0
	lsls r1, r1, #2
	adds r0, r0, r1
	str r0, [r6, #0x64]
	ldr r1, _080B0B30 @ =0x00000FFF
_080B0B10:
	cmp r0, r1
	ble _080B0BA4
	adds r1, r6, #0
	adds r1, #0x54
	ldrb r2, [r6, #0x11]
	adds r0, r6, #0
_080B0B1C:
	bl CreateOmegaZXSpark
	movs r0, #0
	str r0, [r6, #0x64]
	ldrb r0, [r6, #0x11]
	adds r0, #1
	strb r0, [r6, #0x11]
	b _080B0BA4
	.align 2, 0
_080B0B2C: .4byte 0xFFFFFC00
_080B0B30: .4byte 0x00000FFF
_080B0B34:
	adds r0, r6, #0
	adds r0, #0x8c
	movs r1, #0
	str r1, [r0]
	adds r0, #4
	str r1, [r0]
	adds r0, #4
	strb r1, [r0]
	ldrb r1, [r6, #0xa]
	movs r0, #0xfb
	ands r0, r1
	strb r0, [r6, #0xa]
	movs r0, #0x1e
	strb r0, [r6, #0x12]
	ldr r1, _080B0B70 @ =0x0000BA01
	adds r0, r6, #0
	bl Entity_SetMotion
	ldrb r0, [r6, #0xe]
	adds r0, #1
	strb r0, [r6, #0xe]
_080B0B5E:
	ldrb r1, [r6, #0x12]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	beq _080B0B74
	ldrb r1, [r6, #0xa]
	movs r0, #1
	orrs r0, r1
	b _080B0B7A
	.align 2, 0
_080B0B70: .4byte 0x0000BA01
_080B0B74:
	ldrb r1, [r6, #0xa]
	movs r0, #0xfe
	ands r0, r1
_080B0B7A:
	strb r0, [r6, #0xa]
	adds r0, r6, #0
	bl Entity_UpdateMotion
	ldrb r0, [r6, #0x12]
	cmp r0, #0
	beq _080B0B92
	subs r0, #1
	strb r0, [r6, #0x12]
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _080B0BA4
_080B0B92:
	ldr r1, _080B0BAC @ =gProjectileFnTable
	ldrb r0, [r6, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r6, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r6, #0x14]
_080B0BA4:
	pop {r4, r5, r6}
	pop {r0}
	bx r0
	.align 2, 0
_080B0BAC: .4byte gProjectileFnTable
