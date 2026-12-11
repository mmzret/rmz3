	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x28
	adds r6, r0, #0
	mov sl, r1
	lsls r2, r2, #0x18
	lsrs r2, r2, #0x18
	str r2, [sp, #0x14]
	movs r0, #0
	str r0, [sp, #0x1c]
	ldr r2, [r6, #0x54]
	str r2, [sp]
	ldrb r1, [r6, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _08025D82
	mov r1, sl
	movs r3, #0
	ldrsh r0, [r1, r3]
	subs r0, r2, r0
	ldrh r1, [r1, #4]
	lsls r1, r1, #0x10
	asrs r1, r1, #0x11
	adds r0, r0, r1
	str r0, [sp, #4]
	mov r4, sl
	movs r3, #0
	ldrsh r0, [r4, r3]
	subs r0, r2, r0
	subs r0, r0, r1
	b _08025D9C
_08025D82:
	mov r4, sl
	movs r1, #0
	ldrsh r0, [r4, r1]
	adds r0, r2, r0
	ldrh r1, [r4, #4]
	lsls r1, r1, #0x10
	asrs r1, r1, #0x11
	subs r0, r0, r1
	str r0, [sp, #4]
	movs r3, #0
	ldrsh r0, [r4, r3]
	adds r0, r2, r0
	adds r0, r0, r1
_08025D9C:
	str r0, [sp, #8]
	mov r4, sl
	movs r1, #2
	ldrsh r0, [r4, r1]
	ldr r1, [r6, #0x58]
	adds r1, r1, r0
	ldrh r0, [r4, #6]
	lsls r0, r0, #0x10
	asrs r0, r0, #0x11
	adds r1, r1, r0
	mov r8, r1
	movs r2, #0xc6
	lsls r2, r2, #1
	adds r0, r6, r2
	ldrb r0, [r0]
	cmp r0, #0
	beq _08025E9E
	movs r3, #0
	str r3, [sp, #0x18]
_08025DC2:
	ldr r0, [sp, #0x18]
	lsls r4, r0, #2
	mov r1, sp
	adds r5, r1, r4
	ldr r1, [r5]
	adds r0, r6, #0
	mov r2, r8
	bl Player_TouchColliderAt
	lsls r0, r0, #0x10
	lsrs r7, r0, #0x10
	adds r0, r7, #0
	movs r2, #0x80
	lsls r2, r2, #8
	ands r0, r2
	mov sb, r4
	cmp r0, #0
	beq _08025E48
	movs r4, #0xf
	adds r0, r7, #0
	ands r0, r4
	cmp r0, #0
	beq _08025E48
	cmp r0, #0xe
	bhi _08025E48
	ldr r3, [sp, #0x14]
	cmp r3, #0
	beq _08025E90
	cmp r0, #0
	beq _08025E48
	cmp r0, #0xe
	bhi _08025E48
	ldr r1, _08025EE0 @ =0x00000113
	adds r0, r6, r1
	ldrb r0, [r0]
	cmp r0, #0
	bne _08025E90
	movs r2, #0x80
	lsls r2, r2, #1
	adds r3, r6, r2
	ldr r2, [r3]
	ldr r0, [r6, #0x54]
	subs r2, r2, r0
	ldr r1, [r5]
	adds r1, r1, r2
	ldr r2, [r3, #4]
	ldr r0, [r6, #0x58]
	subs r2, r2, r0
	add r2, r8
	adds r2, #1
	adds r0, r6, #0
	bl Player_TouchPrevColliderAt
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	adds r0, r1, #0
	movs r3, #0x80
	lsls r3, r3, #8
	ands r0, r3
	cmp r0, #0
	beq _08025E48
	adds r0, r4, #0
	ands r0, r1
	cmp r0, #0
	beq _08025E48
	cmp r0, #0xe
	bls _08025E90
_08025E48:
	cmp r7, #0
	beq _08025E90
	mov r0, sp
	add r0, sb
	ldr r1, [r0]
	adds r0, r6, #0
	mov r2, r8
	add r3, sp, #0xc
	bl Player_PushOutOfColliderY
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	str r0, [sp, #0x1c]
	add r5, sp, #0xc
	cmp r0, #0
	beq _08025E90
	ldr r0, [sp, #4]
	mov r1, r8
	bl GetTileAttr
	movs r4, #0xf
	adds r1, r4, #0
	ands r1, r0
	cmp r1, #1
	beq _08025E8C
	ldr r0, [sp, #8]
	mov r1, r8
	bl GetTileAttr
	adds r1, r4, #0
	ands r1, r0
	cmp r1, #1
	beq _08025E8C
	b _08026202
_08025E8C:
	ldr r0, [r5, #4]
	add r8, r0
_08025E90:
	ldr r0, [sp, #0x18]
	adds r0, #1
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	str r0, [sp, #0x18]
	cmp r0, #2
	bls _08025DC2
_08025E9E:
	ldr r0, [sp]
	mov r1, r8
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	lsrs r7, r0, #0x10
	movs r4, #0x80
	lsls r4, r4, #3
	adds r0, r7, #0
	ands r0, r4
	cmp r0, #0
	beq _08025EE4
	ldr r0, [sp, #0x14]
	cmp r0, #0
	beq _08025EDC
	adds r0, r6, #0
	adds r0, #0xb4
	ldrb r0, [r0, #0x10]
	cmp r0, #1
	bne _08025EDC
	movs r2, #0x80
	lsls r2, r2, #1
	adds r1, r6, r2
	ldr r0, [r1]
	ldr r1, [r1, #4]
	bl Collision_GetAttrAtTilesOnly
	adds r1, r4, #0
	ands r1, r0
	cmp r1, #0
	beq _08025EE4
_08025EDC:
	adds r0, r7, #0
	b _08026204
	.align 2, 0
_08025EE0: .4byte 0x00000113
_08025EE4:
	ldr r3, [sp, #0x14]
	cmp r3, #0
	beq _08025F96
	ldr r0, [r6, #0x54]
	mov r1, r8
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	lsrs r7, r0, #0x10
	ldr r0, [r6, #0x54]
	mov r1, r8
	bl Collision_PushOutUpTilesOnly
	adds r4, r0, #0
	movs r0, #0x80
	lsls r0, r0, #8
	mov sb, r0
	adds r0, r7, #0
	mov r1, sb
	ands r0, r1
	cmp r0, #0
	beq _08025F74
	movs r5, #0xf
	adds r0, r7, #0
	ands r0, r5
	cmp r0, #0
	beq _08025F74
	cmp r0, #0xe
	bhi _08025F74
	movs r2, #0x80
	lsls r2, r2, #1
	adds r1, r6, r2
	ldr r0, [r1]
	mov r3, sl
	movs r2, #2
	ldrsh r3, [r3, r2]
	mov ip, r3
	ldr r1, [r1, #4]
	add r1, ip
	mov r3, sl
	ldrh r2, [r3, #6]
	lsls r2, r2, #0x10
	asrs r2, r2, #0x11
	adds r1, r1, r2
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	adds r0, r1, #0
	mov r2, sb
	ands r0, r2
	cmp r0, #0
	beq _08025F5A
	adds r0, r5, #0
	ands r0, r1
	cmp r0, #0
	beq _08025F5A
	cmp r0, #0xe
	bls _08025F70
_08025F5A:
	movs r3, #0x80
	lsls r3, r3, #1
	adds r0, r6, r3
	ldr r1, [r6, #0x58]
	adds r1, r1, r4
	movs r2, #0xe0
	lsls r2, r2, #3
	adds r1, r1, r2
	ldr r0, [r0, #4]
	cmp r0, r1
	ble _08025F74
_08025F70:
	movs r0, #0
	b _08026204
_08025F74:
	ldr r0, _08025F80 @ =0x0000800E
	cmp r7, r0
	bne _08025F84
	ldr r0, [r6, #0x58]
	b _080261C0
	.align 2, 0
_08025F80: .4byte 0x0000800E
_08025F84:
	movs r0, #0xf
	ands r0, r7
	subs r0, #1
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0xc
	bhi _0802603A
	ldr r0, [r6, #0x58]
	b _080261C0
_08025F96:
	ldr r0, [r6, #0x54]
	mov r1, r8
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	lsrs r7, r0, #0x10
	movs r0, #0x80
	lsls r0, r0, #8
	ands r0, r7
	cmp r0, #0
	beq _08025FC2
	movs r0, #0xf
	ands r0, r7
	cmp r0, #0
	beq _08025FC2
	cmp r0, #0xe
	bhi _08025FC2
	ldr r3, _08026028 @ =0x0000018D
	adds r0, r6, r3
	ldrb r0, [r0]
	cmp r0, #0
	beq _0802603A
_08025FC2:
	ldr r0, [r6, #0x54]
	movs r5, #0xa0
	lsls r5, r5, #3
	mov r4, r8
	adds r1, r4, r5
	bl Collision_PushOutUpTilesOnly
	adds r4, r0, #0
	cmp r4, #0
	bge _0802603A
	ldr r1, _0802602C @ =0x0000018F
	adds r0, r6, r1
	ldrb r0, [r0]
	cmp r0, #0
	beq _08026030
	movs r0, #0x80
	lsls r0, r0, #8
	ands r0, r7
	cmp r0, #0
	beq _08025FF6
	movs r0, #0xf
	ands r0, r7
	cmp r0, #0
	beq _08025FF6
	cmp r0, #0xe
	bls _0802603A
_08025FF6:
	ldr r1, [sp, #4]
	mov r2, r8
	adds r0, r2, r4
	movs r3, #0xa0
	lsls r3, r3, #3
	mov sb, r3
	adds r5, r0, r3
	adds r0, r6, #0
	adds r2, r5, #0
	bl Player_GetColliderAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _0802603A
	ldr r1, [sp, #8]
	adds r0, r6, #0
	adds r2, r5, #0
	bl Player_GetColliderAttrAt
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _0802603A
	ldr r0, [r6, #0x58]
	add r0, sb
	b _080261C0
	.align 2, 0
_08026028: .4byte 0x0000018D
_0802602C: .4byte 0x0000018F
_08026030:
	ldr r0, [r6, #0x58]
	adds r0, r0, r5
	b _080261C0
_08026036:
	ldr r0, [r6, #0x58]
	b _080261C0
_0802603A:
	movs r4, #1
	str r4, [sp, #0x18]
	movs r0, #0xf
	mov sl, r0
	movs r1, #0x80
	lsls r1, r1, #1
	adds r1, r6, r1
	str r1, [sp, #0x20]
_0802604A:
	ldr r2, [sp, #0x18]
	lsls r4, r2, #2
	mov r3, sp
	adds r5, r3, r4
	ldr r0, [r5]
	mov r1, r8
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	lsrs r7, r0, #0x10
	adds r1, r7, #0
	mov r0, sl
	ands r1, r0
	mov sb, r4
	cmp r1, #0
	bne _0802606C
	b _080261F2
_0802606C:
	cmp r1, #0xd
	bls _08026072
	b _080261F2
_08026072:
	cmp r1, #1
	bne _080260F4
	movs r4, #0x80
	lsls r4, r4, #8
	adds r0, r7, #0
	ands r0, r4
	cmp r0, #0
	beq _080260D0
	ldr r1, [sp, #0x14]
	cmp r1, #0
	bne _0802608A
	b _080261F2
_0802608A:
	ldr r2, [sp, #0x20]
	ldr r1, [r2]
	ldr r0, [r6, #0x54]
	subs r1, r1, r0
	ldr r0, [r5]
	adds r0, r0, r1
	ldr r1, [r2, #4]
	ldr r2, [r6, #0x58]
	subs r1, r1, r2
	add r1, r8
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	adds r0, r1, #0
	ands r0, r4
	cmp r0, #0
	beq _080260BC
	mov r0, sl
	ands r0, r1
	cmp r0, #0
	beq _080260BC
	cmp r0, #0xe
	bhi _080260BC
	b _080261F2
_080260BC:
	mov r0, r8
	adds r0, #1
	ldr r1, _080260F0 @ =0xFFFFF000
	ands r0, r1
	subs r0, #1
	ldr r3, [sp, #0x20]
	ldr r1, [r3, #4]
	cmp r1, r0
	bls _080260D0
	b _080261F2
_080260D0:
	mov r0, sp
	add r0, sb
	ldr r0, [r0]
	mov r1, r8
	bl Collision_PushOutUpTilesOnly
	adds r4, r0, #0
	cmp r4, #0
	blt _080260E4
	b _080261F2
_080260E4:
	ldr r0, [r6, #0x58]
	adds r0, r0, r4
	str r0, [r6, #0x58]
	add r8, r4
	str r7, [sp, #0x1c]
	b _080261F2
	.align 2, 0
_080260F0: .4byte 0xFFFFF000
_080260F4:
	movs r2, #0x80
	lsls r2, r2, #8
	adds r0, r7, #0
	ands r0, r2
	cmp r0, #0
	beq _08026140
	cmp r1, #0
	beq _08026140
	cmp r1, #0xe
	bhi _08026140
	ldr r0, [r5]
	ldr r4, _08026178 @ =0xFFFFF000
	add r4, r8
	adds r1, r4, #0
	str r2, [sp, #0x24]
	bl GetTileAttr
	ldr r2, [sp, #0x24]
	adds r1, r2, #0
	ands r1, r0
	cmp r1, #0
	beq _08026140
	ldr r0, [r5]
	adds r1, r4, #0
	bl GetTileAttr
	mov r1, sl
	ands r1, r0
	cmp r1, #0
	beq _08026140
	ldr r0, [r5]
	adds r1, r4, #0
	bl GetTileAttr
	mov r1, sl
	ands r1, r0
	cmp r1, #0xe
	bls _080261F2
_08026140:
	mov r4, sp
	add r4, sb
	ldr r2, [r4]
	ldr r0, [r6, #0x54]
	cmp r2, r0
	ble _08026198
	adds r0, r7, #0
	mov r1, sl
	ands r0, r1
	cmp r0, #7
	bhi _0802617C
	ldr r0, _08026178 @ =0xFFFFF000
	ands r2, r0
	movs r1, #0xa0
	lsls r1, r1, #3
	add r1, r8
	adds r0, r2, #0
	bl Collision_PushOutUpTilesOnly
	adds r4, r0, #0
	cmp r4, #0
	bge _080261F2
	ldr r0, [r6, #0x58]
	movs r2, #0xa0
	lsls r2, r2, #3
	adds r0, r0, r2
	b _080261C0
	.align 2, 0
_08026178: .4byte 0xFFFFF000
_0802617C:
	ldr r5, _08026194 @ =0xFFFFF000
	adds r0, r2, r5
	mov r1, r8
	bl GetTileAttr
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080261F2
	ldr r0, [r4]
	ands r0, r5
	b _080261E4
	.align 2, 0
_08026194: .4byte 0xFFFFF000
_08026198:
	adds r0, r7, #0
	mov r3, sl
	ands r0, r3
	cmp r0, #7
	bls _080261CC
	ldr r0, _080261C8 @ =0x00000FFF
	orrs r2, r0
	movs r1, #0xa0
	lsls r1, r1, #3
	add r1, r8
	adds r0, r2, #0
	bl Collision_PushOutUpTilesOnly
	adds r4, r0, #0
	cmp r4, #0
	bge _080261F2
	ldr r0, [r6, #0x58]
	movs r1, #0xa0
	lsls r1, r1, #3
	adds r0, r0, r1
_080261C0:
	adds r0, r0, r4
	str r0, [r6, #0x58]
	b _08025EDC
	.align 2, 0
_080261C8: .4byte 0x00000FFF
_080261CC:
	movs r3, #0x80
	lsls r3, r3, #5
	adds r0, r2, r3
	mov r1, r8
	bl GetTileAttr
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _080261F2
	ldr r0, [r4]
	ldr r1, _08026214 @ =0x00000FFF
	orrs r0, r1
_080261E4:
	mov r1, r8
	bl Collision_PushOutUpTilesOnly
	adds r4, r0, #0
	cmp r4, #0
	bgt _080261F2
	b _08026036
_080261F2:
	ldr r0, [sp, #0x18]
	adds r0, #1
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	str r0, [sp, #0x18]
	cmp r0, #2
	bhi _08026202
	b _0802604A
_08026202:
	ldr r0, [sp, #0x1c]
_08026204:
	add sp, #0x28
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r1}
	bx r1
	.align 2, 0
_08026214: .4byte 0x00000FFF
