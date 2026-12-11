	push {r4, r5, lr}
	adds r4, r0, #0
	ldr r5, [r4, #0x28]
	ldrb r0, [r4, #0xe]
	cmp r0, #0
	beq _0807651A
	cmp r0, #1
	beq _08076532
	b _0807653A
_0807651A:
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
	strb r0, [r4, #0xa]
	adds r0, r4, #0
	adds r0, #0x74
	ldr r1, _0807654C @ =sPurpleNerpleHitboxDefs+(3*24)
	bl Hitbox_SetDefs
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_08076532:
	ldr r0, [r5, #0x54]
	str r0, [r4, #0x54]
	ldr r0, [r5, #0x58]
	str r0, [r4, #0x58]
_0807653A:
	ldrb r0, [r5, #0xc]
	cmp r0, #1
	bls _08076550
	movs r5, #0
	movs r0, #5
	strb r0, [r4, #0xd]
	strb r5, [r4, #0xe]
	b _0807658A
	.align 2, 0
_0807654C: .4byte sPurpleNerpleHitboxDefs+(3*24)
_08076550:
	cmp r0, #4
	bne _0807658A
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r2, #0
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r4, #0xa]
	adds r0, r4, #0
	adds r0, #0x8c
	str r2, [r0]
	adds r0, #4
	str r2, [r0]
	adds r0, #4
	strb r2, [r0]
	ldrb r1, [r4, #0xa]
	movs r0, #0xfb
	ands r0, r1
	strb r0, [r4, #0xa]
	ldr r1, _08076590 @ =gEnemyFnTable
	ldrb r0, [r4, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #3
	str r1, [r4, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #0xc]
	str r0, [r4, #0x14]
_0807658A:
	pop {r4, r5}
	pop {r0}
	bx r0
	.align 2, 0
_08076590: .4byte gEnemyFnTable
