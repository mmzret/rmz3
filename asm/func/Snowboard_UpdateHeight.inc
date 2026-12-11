	push {r4, r5, r6, r7, lr}
	mov r7, r8
	push {r7}
	adds r5, r0, #0
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF4AE
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	movs r2, #0x80
	lsls r2, r2, #4
	adds r1, r1, r2
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF4AE
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	movs r2, #0x80
	lsls r2, r2, #5
	adds r1, r1, r2
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF4AE
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	movs r2, #0xc0
	lsls r2, r2, #5
	adds r1, r1, r2
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF4AE
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	movs r2, #0x80
	lsls r2, r2, #6
	adds r1, r1, r2
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF4AE
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	movs r2, #0xa0
	lsls r2, r2, #6
	adds r1, r1, r2
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF4AE
	ldr r1, [r5, #0x58]
	movs r0, #0xc8
	lsls r0, r0, #6
	adds r1, r1, r0
	adds r6, r0, #0
	b _080CF4BC
_080CF4AE:
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	bl Collision_FindFloorY
	adds r1, r0, #0
	ldr r0, [r5, #0x58]
	subs r6, r1, r0
_080CF4BC:
	ldr r0, _080CF4F4 @ =0x00001FFF
	cmp r6, r0
	bgt _080CF4FC
	movs r0, #0
	str r0, [r5, #0x60]
	movs r0, #0x80
	lsls r0, r0, #6
	subs r0, r0, r6
	cmp r0, #0
	bge _080CF4D2
	adds r0, #0xf
_080CF4D2:
	asrs r1, r0, #4
	ldr r0, _080CF4F8 @ =0xFFFFF800
	cmp r1, r0
	blt _080CF4DE
	movs r0, #0x80
	lsls r0, r0, #4
_080CF4DE:
	movs r0, #0x80
	lsls r0, r0, #6
	subs r0, r0, r6
	cmp r0, #0
	bge _080CF4EA
	adds r0, #0xf
_080CF4EA:
	asrs r1, r0, #4
	ldr r0, [r5, #0x58]
	subs r0, r0, r1
	b _080CF52A
	.align 2, 0
_080CF4F4: .4byte 0x00001FFF
_080CF4F8: .4byte 0xFFFFF800
_080CF4FC:
	ldr r0, _080CF50C @ =0x000027FF
	cmp r6, r0
	bgt _080CF514
	movs r0, #0
	str r0, [r5, #0x60]
	ldr r2, _080CF510 @ =0xFFFFE000
	adds r0, r1, r2
	b _080CF52A
	.align 2, 0
_080CF50C: .4byte 0x000027FF
_080CF510: .4byte 0xFFFFE000
_080CF514:
	ldr r0, [r5, #0x60]
	adds r0, #0x15
	str r0, [r5, #0x60]
	movs r1, #0xe0
	lsls r1, r1, #3
	cmp r0, r1
	ble _080CF524
	str r1, [r5, #0x60]
_080CF524:
	ldr r0, [r5, #0x58]
	ldr r1, [r5, #0x60]
	adds r0, r0, r1
_080CF52A:
	str r0, [r5, #0x58]
	movs r0, #0
	mov r8, r0
	ldr r1, [r5, #0x54]
	ldr r7, _080CF58C @ =0xFFFFE200
	adds r2, r1, r7
	ldr r0, [r5, #0x5c]
	cmp r0, #0
	ble _080CF542
	movs r0, #0xf0
	lsls r0, r0, #5
	adds r2, r1, r0
_080CF542:
	adds r4, r5, #0
	adds r4, #0xb8
	ldr r1, [r4]
	adds r0, r2, #0
	bl Collision_PushOutUp
	adds r6, r0, #0
	ldr r1, [r5, #0x54]
	adds r2, r1, r7
	ldr r0, [r5, #0x5c]
	cmp r0, #0
	ble _080CF560
	movs r0, #0xf0
	lsls r0, r0, #5
	adds r2, r1, r0
_080CF560:
	ldr r1, [r4]
	adds r0, r2, #0
	bl GetTileAttr
	movs r1, #0x80
	lsls r1, r1, #8
	ands r1, r0
	cmp r1, #0
	beq _080CF576
	movs r2, #1
	mov r8, r2
_080CF576:
	cmp r6, #0
	beq _080CF59E
	cmp r6, #0
	bge _080CF594
	ldr r0, _080CF590 @ =0xFFFFF600
	cmp r6, r0
	ble _080CF594
	ldr r0, [r4]
	adds r0, r0, r6
	b _080CF628
	.align 2, 0
_080CF58C: .4byte 0xFFFFE200
_080CF590: .4byte 0xFFFFF600
_080CF594:
	mov r0, r8
	cmp r0, #0
	bne _080CF62A
	movs r0, #1
	b _080CF62C
_080CF59E:
	ldr r0, [r5, #0x54]
	ldr r1, [r4]
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF614
	ldr r0, [r5, #0x54]
	ldr r1, [r4]
	movs r2, #0x80
	lsls r2, r2, #4
	adds r1, r1, r2
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF614
	ldr r0, [r5, #0x54]
	ldr r1, [r4]
	movs r2, #0x80
	lsls r2, r2, #5
	adds r1, r1, r2
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF614
	ldr r0, [r5, #0x54]
	ldr r1, [r4]
	movs r2, #0xc0
	lsls r2, r2, #5
	adds r1, r1, r2
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF614
	ldr r0, [r5, #0x54]
	ldr r1, [r4]
	movs r2, #0x80
	lsls r2, r2, #6
	adds r1, r1, r2
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF614
	ldr r0, [r5, #0x54]
	ldr r1, [r4]
	movs r2, #0xa0
	lsls r2, r2, #6
	adds r1, r1, r2
	bl Collision_GetAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080CF614
	ldr r0, [r5, #0x58]
	b _080CF628
_080CF614:
	ldr r0, [r5, #0x54]
	ldr r1, [r4]
	bl Collision_FindFloorY
	adds r1, r0, #0
	ldr r0, [r5, #0x58]
	cmp r1, r0
	bge _080CF628
	str r1, [r4]
	b _080CF62A
_080CF628:
	str r0, [r4]
_080CF62A:
	movs r0, #0
_080CF62C:
	pop {r3}
	mov r8, r3
	pop {r4, r5, r6, r7}
	pop {r1}
	bx r1
