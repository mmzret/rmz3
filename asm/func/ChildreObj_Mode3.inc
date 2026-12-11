	push {r4, r5, lr}
	sub sp, #0x18
	adds r5, r0, #0
	ldrb r0, [r5, #0xe]
	cmp r0, #1
	beq _08073B9A
	cmp r0, #1
	bgt _08073B40
	cmp r0, #0
	beq _08073B4C
	ldr r3, [r5, #0x54]
	b _08073CC6
_08073B40:
	cmp r0, #2
	beq _08073BF0
	cmp r0, #3
	beq _08073C00
	ldr r3, [r5, #0x54]
	b _08073CC6
_08073B4C:
	strb r0, [r5, #0x13]
	adds r4, r5, #0
	adds r4, #0xb4
	ldr r0, [r5, #0x54]
	movs r1, #0xf0
	lsls r1, r1, #8
	bl __divsi3
	lsls r1, r0, #4
	subs r1, r1, r0
	lsls r1, r1, #0xc
	movs r0, #0xf0
	lsls r0, r0, #7
	adds r1, r1, r0
	str r1, [r4]
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	bl Collision_FindFloorY
	adds r1, r5, #0
	adds r1, #0xb8
	str r0, [r1]
	ldr r1, _08073BDC @ =0x00002406
	adds r0, r5, #0
	bl Entity_SetMotion
	adds r0, r5, #0
	bl Entity_UpdateMotion
	ldrb r0, [r5, #0x12]
	lsls r0, r0, #9
	ldr r1, _08073BE0 @ =0xFFFFFF00
	adds r0, r0, r1
	str r0, [r5, #0x5c]
	ldr r0, _08073BE4 @ =0xFFFFFC00
	str r0, [r5, #0x60]
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
_08073B9A:
	ldr r1, [r5, #0x54]
	str r1, [r5, #0x64]
	ldr r0, [r5, #0x58]
	str r0, [r5, #0x68]
	ldr r0, [r5, #0x5c]
	adds r1, r1, r0
	str r1, [r5, #0x54]
	ldr r0, [r5, #0x60]
	adds r0, #0x40
	str r0, [r5, #0x60]
	movs r1, #0xe0
	lsls r1, r1, #3
	cmp r0, r1
	ble _08073BB8
	str r1, [r5, #0x60]
_08073BB8:
	ldr r0, [r5, #0x58]
	ldr r1, [r5, #0x60]
	adds r2, r0, r1
	str r2, [r5, #0x58]
	ldr r3, [r5, #0x54]
	cmp r1, #0
	bgt _08073BC8
	b _08073CC6
_08073BC8:
	ldr r0, _08073BE8 @ =gWorld
	ldr r1, _08073BEC @ =0x0002C00C
	adds r0, r0, r1
	ldr r0, [r0]
	cmp r2, r0
	ble _08073CC6
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
	b _08073CC6
	.align 2, 0
_08073BDC: .4byte 0x00002406
_08073BE0: .4byte 0xFFFFFF00
_08073BE4: .4byte 0xFFFFFC00
_08073BE8: .4byte gWorld
_08073BEC: .4byte 0x0002C00C
_08073BF0:
	ldrb r0, [r5, #0x12]
	lsls r0, r0, #0xa
	ldr r2, _08073D68 @ =0xFFFFFE00
	adds r0, r0, r2
	str r0, [r5, #0x5c]
	ldrb r0, [r5, #0xe]
	adds r0, #1
	strb r0, [r5, #0xe]
_08073C00:
	ldr r3, [r5, #0x54]
	str r3, [r5, #0x64]
	ldr r1, [r5, #0x58]
	str r1, [r5, #0x68]
	ldr r0, _08073D6C @ =pZero2
	ldr r2, [r0]
	ldr r0, [r2, #0x54]
	subs r3, r0, r3
	movs r0, #0xc0
	lsls r0, r0, #5
	adds r1, r1, r0
	ldr r0, [r2, #0x58]
	subs r4, r0, r1
	asrs r0, r3, #8
	adds r1, r0, #0
	muls r1, r0, r1
	adds r0, r1, #0
	asrs r1, r4, #8
	adds r2, r1, #0
	muls r2, r1, r2
	adds r1, r2, #0
	adds r0, r0, r1
	bl Sqrt
	lsls r0, r0, #0x10
	lsrs r2, r0, #8
	lsls r0, r4, #8
	adds r1, r2, #0
	bl __divsi3
	adds r4, r0, #0
	lsls r4, r4, #1
	ldr r1, [r5, #0x60]
	subs r0, r4, r1
	cmp r0, #0
	bge _08073C4A
	adds r0, #7
_08073C4A:
	asrs r2, r0, #3
	adds r2, r1, r2
	str r2, [r5, #0x60]
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x5c]
	adds r0, r0, r1
	str r0, [r5, #0x54]
	lsls r0, r2, #3
	subs r0, r0, r2
	lsls r0, r0, #6
	cmp r0, #0
	bge _08073C64
	adds r0, #0xff
_08073C64:
	asrs r0, r0, #8
	ldr r1, [r5, #0x58]
	adds r1, r1, r0
	str r1, [r5, #0x58]
	ldr r0, _08073D70 @ =gWorld
	ldr r2, _08073D74 @ =0x0002C00C
	adds r0, r0, r2
	ldr r0, [r0]
	cmp r1, r0
	bge _08073C7A
	str r0, [r5, #0x58]
_08073C7A:
	adds r0, r5, #0
	adds r0, #0xb8
	ldr r1, [r5, #0x58]
	ldr r0, [r0]
	cmp r1, r0
	ble _08073C88
	str r0, [r5, #0x58]
_08073C88:
	adds r0, r5, #0
	adds r0, #0xb4
	ldr r0, [r0]
	ldr r1, [r5, #0x54]
	subs r2, r0, r1
	movs r0, #0xd0
	lsls r0, r0, #7
	adds r2, r2, r0
	movs r0, #0xd0
	lsls r0, r0, #8
	adds r3, r1, #0
	cmp r2, r0
	bhi _08073CB0
	adds r0, r5, #0
	adds r0, #0x8c
	ldr r0, [r0]
	movs r1, #4
	ands r0, r1
	cmp r0, #0
	beq _08073CC6
_08073CB0:
	ldr r1, _08073D78 @ =gEnemyFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r5, #0x14]
	ldrb r0, [r5, #0x10]
	strb r0, [r5, #0xd]
_08073CC6:
	ldr r0, [r5, #0x64]
	subs r3, r3, r0
	ldr r2, [r5, #0x58]
	ldr r1, [r5, #0x68]
	lsls r0, r3, #0x10
	asrs r0, r0, #0x10
	subs r1, r1, r2
	lsls r1, r1, #0x10
	asrs r1, r1, #0x10
	bl ArcTan2
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x18
	adds r0, #0x10
	lsls r0, r0, #0x18
	ldr r1, _08073D7C @ =sChildreObjMotions
	lsrs r0, r0, #0x1d
	lsls r4, r0, #1
	adds r1, r4, r1
	ldrh r1, [r1]
	adds r0, r5, #0
	adds r0, #0x71
	movs r2, #0
	ldrsb r2, [r0, r2]
	lsls r2, r2, #0x10
	lsrs r2, r2, #0x10
	adds r0, #1
	movs r3, #0
	ldrsb r3, [r0, r3]
	lsls r3, r3, #0x10
	lsrs r3, r3, #0x10
	adds r0, r5, #0
	bl Entity_GotoMotion
	adds r0, r5, #0
	bl Entity_UpdateMotion
	ldrb r0, [r5, #0x13]
	adds r0, #1
	strb r0, [r5, #0x13]
	ldrb r0, [r5, #0x13]
	movs r1, #6
	bl __umodsi3
	lsls r0, r0, #0x18
	lsrs r3, r0, #0x18
	cmp r3, #0
	bne _08073D5E
	ldr r2, _08073D80 @ =s8_ARRAY_ARRAY_08366e08
	adds r0, r4, r2
	movs r1, #0
	ldrsb r1, [r0, r1]
	lsls r1, r1, #8
	ldr r0, [r5, #0x54]
	adds r0, r0, r1
	str r0, [sp, #8]
	adds r2, #1
	adds r2, r4, r2
	movs r1, #0
	ldrsb r1, [r2, r1]
	lsls r1, r1, #8
	ldr r0, [r5, #0x58]
	adds r0, r0, r1
	str r0, [sp, #0xc]
	str r3, [sp, #0x10]
	add r2, sp, #0x10
	str r3, [r2, #4]
	ldr r0, _08073D84 @ =s32_08366e18
	str r0, [sp]
	movs r0, #0xf
	str r0, [sp, #4]
	adds r0, r5, #0
	add r1, sp, #8
	movs r3, #0
	bl FUN_080b834c
_08073D5E:
	add sp, #0x18
	pop {r4, r5}
	pop {r0}
	bx r0
	.align 2, 0
_08073D68: .4byte 0xFFFFFE00
_08073D6C: .4byte pZero2
_08073D70: .4byte gWorld
_08073D74: .4byte 0x0002C00C
_08073D78: .4byte gEnemyFnTable
_08073D7C: .4byte sChildreObjMotions
_08073D80: .4byte s8_ARRAY_ARRAY_08366e08
_08073D84: .4byte s32_08366e18
