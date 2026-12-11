	push {r4, r5, r6, r7, lr}
	adds r5, r0, #0
	ldr r0, [r5, #0x28]
	ldrb r0, [r0, #0xc]
	cmp r0, #1
	bls _080A6EEA
	ldrb r0, [r5, #0xe]
	cmp r0, #0x13
	bhi _080A6EEA
	movs r0, #0x14
	strb r0, [r5, #0xe]
_080A6EEA:
	ldrb r0, [r5, #0x12]
	subs r0, #1
	strb r0, [r5, #0x12]
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _080A6EF8
	b _080A723A
_080A6EF8:
	ldrb r0, [r5, #0xe]
	cmp r0, #0x15
	bls _080A6F00
	b _080A724C
_080A6F00:
	lsls r0, r0, #2
	ldr r1, _080A6F0C @ =_080A6F10
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080A6F0C: .4byte _080A6F10
_080A6F10: @ jump table
	.4byte _080A6F68 @ case 0
	.4byte _080A7204 @ case 1
	.4byte _080A6FB8 @ case 2
	.4byte _080A6FC6 @ case 3
	.4byte _080A6FE8 @ case 4
	.4byte _080A7204 @ case 5
	.4byte _080A6FFC @ case 6
	.4byte _080A71F4 @ case 7
	.4byte _080A711A @ case 8
	.4byte _080A7128 @ case 9
	.4byte _080A7158 @ case 10
	.4byte _080A71F4 @ case 11
	.4byte _080A724C @ case 12
	.4byte _080A724C @ case 13
	.4byte _080A724C @ case 14
	.4byte _080A724C @ case 15
	.4byte _080A724C @ case 16
	.4byte _080A724C @ case 17
	.4byte _080A724C @ case 18
	.4byte _080A724C @ case 19
	.4byte _080A721C @ case 20
	.4byte _080A722A @ case 21
_080A6F68:
	adds r1, r5, #0
	adds r1, #0x25
	movs r0, #0x19
	strb r0, [r1]
	movs r1, #0xb1
	lsls r1, r1, #8
	adds r0, r5, #0
	bl Entity_SetMotion
	adds r0, r5, #0
	adds r0, #0xb6
	ldrb r2, [r0]
	cmp r2, #0
	beq _080A6F8C
	ldrb r0, [r5, #0xa]
	movs r1, #0x10
	orrs r0, r1
	b _080A6F92
_080A6F8C:
	ldrb r1, [r5, #0xa]
	movs r0, #0xef
	ands r0, r1
_080A6F92:
	strb r0, [r5, #0xa]
	movs r1, #1
	ands r1, r2
	adds r0, r5, #0
	adds r0, #0x4c
	strb r1, [r0]
	adds r3, r5, #0
	adds r3, #0x4a
	lsls r1, r1, #4
	ldrb r2, [r3]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
	b _080A7204
_080A6FB8:
	ldr r1, _080A6FE4 @ =0x0000B101
	adds r0, r5, #0
	bl Entity_SetMotion
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
_080A6FC6:
	movs r0, #0xff
	strb r0, [r5, #0x12]
	adds r0, r5, #0
	bl Entity_UpdateMotion
	adds r1, r5, #0
	adds r1, #0xb5
	ldr r0, [r5, #0x28]
	adds r0, #0xb5
	ldrb r1, [r1]
	ldrb r0, [r0]
	cmp r1, r0
	beq _080A6FE2
	b _080A724C
_080A6FE2:
	b _080A7214
	.align 2, 0
_080A6FE4: .4byte 0x0000B101
_080A6FE8:
	ldr r1, _080A6FF8 @ =0x0000B102
	adds r0, r5, #0
	bl Entity_SetMotion
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
	b _080A7204
	.align 2, 0
_080A6FF8: .4byte 0x0000B102
_080A6FFC:
	ldr r1, _080A70B0 @ =0x0000B10C
	adds r0, r5, #0
	bl Entity_SetMotion
	adds r0, r5, #0
	adds r0, #0x25
	movs r4, #8
	strb r4, [r0]
	adds r0, #0x4f
	ldr r1, _080A70B4 @ =sCubitProjHitboxDefs+(1*24)
	bl Hitbox_SetDefs
	ldr r0, [r5, #0x28]
	ldr r0, [r0, #0x28]
	ldr r6, [r0, #0x54]
	ldr r7, [r0, #0x58]
	ldr r2, _080A70B8 @ =Coords32_ARRAY_0836bdbc
	ldrb r1, [r5, #0xa]
	movs r0, #0x10
	ands r0, r1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	rsbs r0, r0, #0
	asrs r0, r0, #0x1f
	ands r0, r4
	adds r1, r0, r2
	ldr r1, [r1]
	adds r1, r1, r6
	str r1, [r5, #0x54]
	adds r2, #4
	adds r0, r0, r2
	ldr r0, [r0]
	adds r0, r0, r7
	str r0, [r5, #0x58]
	adds r4, r5, #0
	adds r4, #0xb8
	movs r0, #0xc0
	lsls r0, r0, #2
	str r0, [r4]
	ldr r0, _080A70BC @ =pZero2
	ldr r1, [r0]
	ldr r2, [r1, #0x54]
	ldr r0, [r5, #0x54]
	subs r2, r2, r0
	str r2, [r5, #0x5c]
	ldr r0, [r5, #0x58]
	movs r3, #0x80
	lsls r3, r3, #5
	adds r0, r0, r3
	ldr r1, [r1, #0x58]
	subs r1, r1, r0
	str r1, [r5, #0x60]
	asrs r2, r2, #2
	adds r0, r2, #0
	muls r0, r2, r0
	asrs r1, r1, #2
	adds r2, r1, #0
	muls r2, r1, r2
	adds r1, r2, #0
	adds r0, r0, r1
	bl Sqrt
	lsls r0, r0, #0x10
	lsrs r6, r0, #0xe
	cmp r6, #0
	beq _080A7098
	ldr r0, [r5, #0x5c]
	lsls r0, r0, #8
	adds r1, r6, #0
	bl __divsi3
	str r0, [r5, #0x5c]
	ldr r0, [r5, #0x60]
	lsls r0, r0, #8
	adds r1, r6, #0
	bl __divsi3
	str r0, [r5, #0x60]
_080A7098:
	ldr r2, [r5, #0x60]
	adds r0, r2, #0
	cmp r2, #0
	bge _080A70A2
	rsbs r0, r2, #0
_080A70A2:
	cmp r0, #0x80
	ble _080A70DC
	cmp r2, #0
	ble _080A70C0
	movs r0, #0x80
	b _080A70C4
	.align 2, 0
_080A70B0: .4byte 0x0000B10C
_080A70B4: .4byte sCubitProjHitboxDefs+(1*24)
_080A70B8: .4byte Coords32_ARRAY_0836bdbc
_080A70BC: .4byte pZero2
_080A70C0:
	movs r0, #0x80
	rsbs r0, r0, #0
_080A70C4:
	str r0, [r5, #0x60]
	ldrb r1, [r5, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080A70D6
	movs r0, #0xdd
	rsbs r0, r0, #0
	b _080A70D8
_080A70D6:
	movs r0, #0xdd
_080A70D8:
	str r0, [r5, #0x5c]
	ldr r2, [r5, #0x60]
_080A70DC:
	ldr r0, [r5, #0x28]
	ldr r0, [r0, #0x28]
	ldrb r1, [r0, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080A70F2
	ldr r0, [r5, #0x5c]
	cmp r0, #0
	ble _080A70FC
	b _080A70F8
_080A70F2:
	ldr r0, [r5, #0x5c]
	cmp r0, #0
	bge _080A70FC
_080A70F8:
	rsbs r0, r0, #0
	str r0, [r5, #0x5c]
_080A70FC:
	ldr r1, [r5, #0x5c]
	ldr r0, [r4]
	muls r0, r1, r0
	asrs r0, r0, #8
	str r0, [r5, #0x64]
	ldr r0, [r4]
	muls r0, r2, r0
	asrs r0, r0, #8
	str r0, [r5, #0x68]
	movs r0, #0xce
	bl PlaySound
	movs r0, #0x78
	strb r0, [r5, #0x12]
	b _080A71EE
_080A711A:
	ldr r1, _080A7154 @ =0x0000B10D
	adds r0, r5, #0
	bl Entity_SetMotion
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
_080A7128:
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x64]
	adds r0, r0, r1
	str r0, [r5, #0x54]
	ldr r0, [r5, #0x58]
	ldr r1, [r5, #0x68]
	adds r0, r0, r1
	str r0, [r5, #0x58]
	adds r0, r5, #0
	bl Entity_UpdateMotion
	adds r0, r5, #0
	adds r0, #0x8c
	ldr r0, [r0]
	movs r1, #0x80
	lsls r1, r1, #2
	ands r0, r1
	cmp r0, #0
	bne _080A7150
	b _080A724C
_080A7150:
	b _080A7214
	.align 2, 0
_080A7154: .4byte 0x0000B10D
_080A7158:
	ldr r1, _080A7174 @ =0x0000B10F
	adds r0, r5, #0
	bl Entity_SetMotion
	adds r0, r5, #0
	adds r0, #0x74
	ldr r1, _080A7178 @ =sCubitProjHitboxDefs+(3*24)
	bl Hitbox_SetDefs
	ldr r0, [r5, #0x5c]
	cmp r0, #0
	ble _080A717C
	movs r0, #0xb5
	b _080A7180
	.align 2, 0
_080A7174: .4byte 0x0000B10F
_080A7178: .4byte sCubitProjHitboxDefs+(3*24)
_080A717C:
	movs r0, #0xb5
	rsbs r0, r0, #0
_080A7180:
	str r0, [r5, #0x5c]
	ldr r2, _080A71C4 @ =gRng
	ldr r1, [r2]
	ldr r0, _080A71C8 @ =0x000343FD
	muls r0, r1, r0
	ldr r3, _080A71CC @ =0x00269EC3
	adds r0, r0, r3
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r2]
	lsrs r0, r0, #0x11
	movs r2, #1
	ands r0, r2
	cmp r0, #0
	beq _080A71D0
	movs r0, #0xb5
	str r0, [r5, #0x60]
	ldrb r1, [r5, #0xa]
	movs r0, #0x20
	orrs r0, r1
	strb r0, [r5, #0xa]
	adds r0, r5, #0
	adds r0, #0x4d
	strb r2, [r0]
	adds r3, r5, #0
	adds r3, #0x4a
	movs r2, #0x20
	ldrb r1, [r3]
	movs r0, #0x21
	rsbs r0, r0, #0
	ands r0, r1
	orrs r0, r2
	strb r0, [r3]
	b _080A71D6
	.align 2, 0
_080A71C4: .4byte gRng
_080A71C8: .4byte 0x000343FD
_080A71CC: .4byte 0x00269EC3
_080A71D0:
	movs r0, #0xb5
	rsbs r0, r0, #0
	str r0, [r5, #0x60]
_080A71D6:
	adds r2, r5, #0
	adds r2, #0xb8
	ldr r1, [r5, #0x5c]
	ldr r0, [r2]
	muls r0, r1, r0
	asrs r0, r0, #8
	str r0, [r5, #0x64]
	ldr r1, [r5, #0x60]
	ldr r0, [r2]
	muls r0, r1, r0
	asrs r0, r0, #8
	str r0, [r5, #0x68]
_080A71EE:
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
_080A71F4:
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x64]
	adds r0, r0, r1
	str r0, [r5, #0x54]
	ldr r0, [r5, #0x58]
	ldr r1, [r5, #0x68]
	adds r0, r0, r1
	str r0, [r5, #0x58]
_080A7204:
	adds r0, r5, #0
	bl Entity_UpdateMotion
	adds r0, r5, #0
	adds r0, #0x73
	ldrb r0, [r0]
	cmp r0, #3
	bne _080A724C
_080A7214:
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
	b _080A724C
_080A721C:
	ldr r1, _080A7254 @ =0x0000B102
	adds r0, r5, #0
	bl Entity_SetMotion
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
_080A722A:
	adds r0, r5, #0
	bl Entity_UpdateMotion
	adds r0, r5, #0
	adds r0, #0x73
	ldrb r0, [r0]
	cmp r0, #3
	bne _080A724C
_080A723A:
	ldr r1, _080A7258 @ =gProjectileFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r5, #0x14]
_080A724C:
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080A7254: .4byte 0x0000B102
_080A7258: .4byte gProjectileFnTable
