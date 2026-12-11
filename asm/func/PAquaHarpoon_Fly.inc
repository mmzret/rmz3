	push {r4, r5, lr}
	adds r4, r0, #0
	ldrb r0, [r4, #0x12]
	subs r0, #1
	strb r0, [r4, #0x12]
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _0809D174
	ldr r1, _0809D170 @ =gProjectileFnTable
	ldrb r0, [r4, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r4, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r4, #0x14]
	b _0809D222
	.align 2, 0
_0809D170: .4byte gProjectileFnTable
_0809D174:
	ldrb r0, [r4, #0xe]
	cmp r0, #0
	beq _0809D180
	cmp r0, #1
	beq _0809D1B2
	b _0809D222
_0809D180:
	ldr r1, _0809D194 @ =0x0000270B
	adds r0, r4, #0
	bl Entity_SetMotion
	ldrb r0, [r4, #0x10]
	cmp r0, #0
	bne _0809D19C
	ldr r0, _0809D198 @ =0xFFFFFDC0
	b _0809D1A0
	.align 2, 0
_0809D194: .4byte 0x0000270B
_0809D198: .4byte 0xFFFFFDC0
_0809D19C:
	movs r0, #0x90
	lsls r0, r0, #2
_0809D1A0:
	str r0, [r4, #0x5c]
	movs r1, #0
	str r1, [r4, #0x60]
	movs r0, #0x78
	strb r0, [r4, #0x12]
	strb r1, [r4, #0x13]
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_0809D1B2:
	ldr r0, [r4, #0x54]
	ldr r1, [r4, #0x5c]
	adds r0, r0, r1
	str r0, [r4, #0x54]
	ldr r1, [r4, #0x58]
	ldr r0, [r4, #0x60]
	adds r5, r1, r0
	str r5, [r4, #0x58]
	ldrb r0, [r4, #0x13]
	adds r0, #1
	strb r0, [r4, #0x13]
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	movs r1, #0x14
	bl __umodsi3
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _0809D1F0
	ldr r0, _0809D208 @ =gWorld
	ldr r1, _0809D20C @ =0x0002C00C
	adds r0, r0, r1
	ldr r1, [r0]
	ldr r2, _0809D210 @ =0xFFFFF800
	adds r0, r5, r2
	cmp r1, r0
	bge _0809D1F0
	adds r0, r4, #0
	adds r0, #0x54
	bl CreatePAquaVFXBubble5
_0809D1F0:
	ldrb r1, [r4, #0x12]
	cmp r1, #0x1d
	bhi _0809D21C
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	beq _0809D214
	ldrb r1, [r4, #0xa]
	movs r0, #1
	orrs r0, r1
	b _0809D21A
	.align 2, 0
_0809D208: .4byte gWorld
_0809D20C: .4byte 0x0002C00C
_0809D210: .4byte 0xFFFFF800
_0809D214:
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
_0809D21A:
	strb r0, [r4, #0xa]
_0809D21C:
	adds r0, r4, #0
	bl Entity_UpdateMotion
_0809D222:
	pop {r4, r5}
	pop {r0}
	bx r0
