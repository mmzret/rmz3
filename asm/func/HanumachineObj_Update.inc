	push {r4, r5, lr}
	sub sp, #0x10
	adds r5, r0, #0
	adds r4, r5, #0
	adds r4, #0xc0
	ldrh r0, [r4]
	cmp r0, #0
	bne _0808685C
	ldr r0, [r5, #0x54]
	str r0, [sp]
	ldr r0, [r5, #0x58]
	ldr r1, _08086844 @ =0xFFFFF800
	adds r0, r0, r1
	str r0, [sp, #4]
	movs r0, #0x2a
	bl PlaySound
	movs r0, #1
	mov r1, sp
	bl CreateBattleVFX
	adds r0, r5, #0
	adds r0, #0xbd
	ldrb r0, [r0]
	cmp r0, #0
	beq _0808684C
	adds r0, r5, #0
	adds r0, #0x74
	ldr r1, _08086848 @ =sHanumachineObjHitboxDefs+(24*5)
	bl Hitbox_SetDefs
	b _080868B4
	.align 2, 0
_08086844: .4byte 0xFFFFF800
_08086848: .4byte sHanumachineObjHitboxDefs+(24*5)
_0808684C:
	adds r0, r5, #0
	adds r0, #0x74
	ldr r1, _08086858 @ =sHanumachineObjHitboxDefs+(24*3)
	bl Hitbox_SetDefs
	b _080868B4
	.align 2, 0
_08086858: .4byte sHanumachineObjHitboxDefs+(24*3)
_0808685C:
	ldrb r0, [r5, #0xd]
	cmp r0, #7
	beq _0808687E
	adds r2, r5, #0
	adds r2, #0x8c
	ldr r0, [r2]
	ldr r1, _08086888 @ =0x00020001
	ands r0, r1
	cmp r0, r1
	bne _08086878
	movs r1, #0
	movs r0, #7
	strb r0, [r5, #0xd]
	strb r1, [r5, #0xe]
_08086878:
	ldrb r0, [r5, #0xd]
	cmp r0, #7
	bne _0808688C
_0808687E:
	adds r0, r5, #0
	bl HanumachineObj_Mode7
	b _08086912
	.align 2, 0
_08086888: .4byte 0x00020001
_0808688C:
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #2
	ands r0, r1
	cmp r0, #0
	beq _080868D8
	ldr r0, [r5, #0x54]
	str r0, [sp, #8]
	ldr r0, [r5, #0x58]
	ldr r1, _080868D0 @ =0xFFFFF800
	adds r0, r0, r1
	add r4, sp, #8
	str r0, [r4, #4]
	movs r0, #0x2a
	bl PlaySound
	movs r0, #1
	adds r1, r4, #0
	bl CreateBattleVFX
_080868B4:
	ldr r1, _080868D4 @ =gEnemyFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #2
	str r1, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #8]
	str r0, [r5, #0x14]
	adds r0, r5, #0
	bl HanumachineObj_Die
	b _08086912
	.align 2, 0
_080868D0: .4byte 0xFFFFF800
_080868D4: .4byte gEnemyFnTable
_080868D8:
	ldr r1, _08086908 @ =sHanumachineObjUpdates
	ldrb r0, [r5, #0xd]
	lsls r0, r0, #2
	adds r0, r0, r1
	ldr r1, [r0]
	adds r0, r5, #0
	bl _call_via_r1
	ldrh r0, [r4]
	subs r1, r0, #1
	strh r1, [r4]
	lsls r0, r1, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0x3b
	bhi _08086912
	movs r0, #3
	ands r1, r0
	cmp r1, #1
	bhi _0808690C
	adds r0, r5, #0
	bl PaintEntityWhite
	b _08086912
	.align 2, 0
_08086908: .4byte sHanumachineObjUpdates
_0808690C:
	adds r0, r5, #0
	bl UpdateEntityPaletteID
_08086912:
	add sp, #0x10
	pop {r4, r5}
	pop {r0}
	bx r0
	.align 2, 0
