	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x18
	adds r6, r0, #0
	mov sl, r1
	mov sb, r2
	adds r5, r3, #0
	movs r0, #0
	str r0, [r5, #4]
	str r0, [r5]
	str r0, [sp]
	movs r1, #0
	str r1, [sp, #4]
	movs r2, #0xc6
	lsls r2, r2, #1
	adds r0, r6, r2
	ldr r3, [sp]
	ldrb r0, [r0]
	cmp r3, r0
	blo _080279B4
	b _08027DE0
_080279B4:
	movs r4, #0xae
	lsls r4, r4, #1
	adds r0, r6, r4
	ldr r7, [sp, #4]
	adds r0, r0, r7
	ldrb r0, [r0]
	str r0, [sp, #8]
	lsls r0, r0, #1
	ldr r1, [sp, #8]
	adds r0, r0, r1
	lsls r4, r0, #3
	ldr r2, _08027A58 @ =gWorld
	movs r3, #0xee
	lsls r3, r3, #1
	adds r0, r2, r3
	adds r0, r0, r4
	mov r8, r0
	ldr r1, [r0]
	mov r7, sl
	subs r1, r7, r1
	adds r2, r4, r2
	movs r0, #0xec
	lsls r0, r0, #1
	adds r0, r2, r0
	str r0, [sp, #0x14]
	ldrh r0, [r0]
	adds r1, r1, r0
	lsls r0, r0, #1
	cmp r1, r0
	blo _080279F2
	b _08027DC6
_080279F2:
	ldr r1, _08027A58 @ =gWorld
	adds r3, #4
	adds r0, r1, r3
	adds r3, r4, r0
	ldr r1, [r3]
	mov r7, sb
	subs r1, r7, r1
	movs r7, #0xed
	lsls r7, r7, #1
	adds r0, r2, r7
	ldrh r0, [r0]
	adds r1, r1, r0
	lsls r0, r0, #1
	cmp r1, r0
	blo _08027A12
	b _08027DC6
_08027A12:
	movs r1, #0xea
	lsls r1, r1, #1
	adds r0, r2, r1
	ldrh r1, [r0]
	adds r0, r6, #0
	str r3, [sp, #0x10]
	bl Player_RecordTouchedCollider
	ldr r2, _08027A58 @ =gWorld
	adds r7, #0xa
	adds r0, r2, r7
	adds r0, r4, r0
	mov r1, r8
	ldr r2, [r1]
	ldr r0, [r0]
	ldr r3, [sp, #0x10]
	cmp r2, r0
	beq _08027A38
	b _08027B50
_08027A38:
	ldr r7, _08027A5C @ =gWorld+488
	adds r0, r4, r7
	ldr r1, [r3]
	ldr r0, [r0]
	cmp r1, r0
	beq _08027A46
	b _08027B50
_08027A46:
	ldr r3, [r6, #0x54]
	cmp r2, r3
	bge _08027A60
	ldr r1, [sp, #0x14]
	ldrh r0, [r1]
	adds r0, r2, r0
	mov r2, sl
	subs r0, r0, r2
	b _08027A6C
	.align 2, 0
_08027A58: .4byte gWorld
_08027A5C: .4byte gWorld+488
_08027A60:
	ldr r4, [sp, #0x14]
	ldrh r0, [r4]
	subs r0, r2, r0
	mov r7, sl
	subs r0, r0, r7
	subs r0, #1
_08027A6C:
	str r0, [r5]
	ldr r1, [r5]
	cmp r1, #0
	beq _08027AB0
	adds r2, r1, #0
	cmp r1, #0
	bge _08027A7C
	rsbs r2, r1, #0
_08027A7C:
	ldr r0, _08027AA4 @ =0x00000FFF
	cmp r2, r0
	bgt _08027AB0
	ldr r2, [sp, #8]
	lsls r0, r2, #1
	adds r0, r0, r2
	lsls r0, r0, #3
	ldr r4, _08027AA8 @ =gWorld
	adds r0, r0, r4
	movs r7, #0xeb
	lsls r7, r7, #1
	adds r0, r0, r7
	ldrh r0, [r0]
	str r0, [sp]
	adds r0, r3, r1
	str r0, [r6, #0x54]
	add sl, r1
	ldr r0, _08027AAC @ =0x0000018F
	adds r1, r6, r0
	b _08027DC2
	.align 2, 0
_08027AA4: .4byte 0x00000FFF
_08027AA8: .4byte gWorld
_08027AAC: .4byte 0x0000018F
_08027AB0:
	movs r1, #0
	str r1, [r5]
	ldr r0, [r6, #0x58]
	ldr r2, _08027AF0 @ =0xFFFFF000
	adds r1, r0, r2
	adds r7, r0, #0
	cmp sb, r1
	ble _08027AFC
	ldr r3, [sp, #8]
	lsls r4, r3, #1
	adds r0, r4, r3
	lsls r0, r0, #3
	ldr r1, _08027AF4 @ =gWorld
	movs r2, #0xf0
	lsls r2, r2, #1
	adds r3, r1, r2
	adds r2, r0, r3
	adds r0, r0, r1
	movs r1, #0xed
	lsls r1, r1, #1
	adds r0, r0, r1
	ldrh r1, [r0]
	ldr r0, [r2]
	subs r0, r0, r1
	mov r2, sb
	subs r0, r0, r2
	subs r0, #1
	str r0, [r5, #4]
	ldr r0, _08027AF8 @ =0xFFFFFE20
	adds r1, r3, r0
	str r4, [sp, #0xc]
	b _08027B26
	.align 2, 0
_08027AF0: .4byte 0xFFFFF000
_08027AF4: .4byte gWorld
_08027AF8: .4byte 0xFFFFFE20
_08027AFC:
	ldr r1, [sp, #8]
	lsls r3, r1, #1
	adds r0, r3, r1
	lsls r0, r0, #3
	ldr r2, _08027B4C @ =gWorld
	movs r4, #0xf0
	lsls r4, r4, #1
	adds r1, r2, r4
	adds r1, r0, r1
	adds r0, r0, r2
	movs r2, #0xed
	lsls r2, r2, #1
	adds r0, r0, r2
	ldrh r2, [r0]
	ldr r0, [r1]
	adds r0, r0, r2
	mov r4, sb
	subs r0, r0, r4
	str r0, [r5, #4]
	ldr r1, _08027B4C @ =gWorld
	str r3, [sp, #0xc]
_08027B26:
	ldr r2, [r5, #4]
	cmp r2, #0
	bne _08027B2E
	b _08027DC6
_08027B2E:
	ldr r3, [sp, #0xc]
	ldr r4, [sp, #8]
	adds r0, r3, r4
	lsls r0, r0, #3
	adds r0, r0, r1
	movs r1, #0xeb
	lsls r1, r1, #1
	adds r0, r0, r1
	ldrh r0, [r0]
	str r0, [sp]
	adds r0, r7, r2
	str r0, [r6, #0x58]
	add sb, r2
	b _08027DBE
	.align 2, 0
_08027B4C: .4byte gWorld
_08027B50:
	ldr r7, _08027BA4 @ =gWorld
	ldr r3, [sp, #8]
	lsls r1, r3, #1
	adds r0, r1, r3
	lsls r3, r0, #3
	movs r4, #0xee
	lsls r4, r4, #1
	adds r0, r7, r4
	adds r0, r3, r0
	ldr r2, [r0]
	ldr r0, [r6, #0x54]
	mov r8, r0
	str r1, [sp, #0xc]
	cmp r2, r8
	blt _08027B70
	b _08027C80
_08027B70:
	adds r1, r3, r7
	mov ip, r1
	movs r0, #0xec
	lsls r0, r0, #1
	add r0, ip
	ldrh r0, [r0]
	adds r0, r2, r0
	mov r4, sl
	subs r2, r0, r4
	str r2, [r5]
	movs r1, #0xf0
	lsls r1, r1, #1
	adds r0, r7, r1
	adds r0, r3, r0
	ldr r1, [r0]
	cmp r1, sb
	bge _08027BF4
	ldr r3, _08027BA8 @ =0x0000018D
	adds r0, r6, r3
	ldrb r7, [r0]
	cmp r7, #0
	beq _08027BAC
	movs r4, #0
	str r4, [r5, #4]
	b _08027D8A
	.align 2, 0
_08027BA4: .4byte gWorld
_08027BA8: .4byte 0x0000018D
_08027BAC:
	movs r0, #0xed
	lsls r0, r0, #1
	add r0, ip
	ldrh r0, [r0]
	adds r0, r1, r0
	mov r1, sb
	subs r0, r0, r1
	str r0, [r5, #4]
	cmp r2, r0
	bge _08027BC2
	b _08027CF8
_08027BC2:
	ldr r1, [r6, #0x58]
	cmp r1, sb
	bne _08027BCA
	b _08027CF8
_08027BCA:
	adds r1, r1, r0
	mov r0, sl
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	cmp r0, #0
	beq _08027BDA
	b _08027CF8
_08027BDA:
	ldr r2, [r6, #0x58]
	ldr r0, [r5, #4]
	adds r2, r2, r0
	adds r0, r6, #0
	mov r1, sl
	bl Player_GetColliderAttrAt
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0
	beq _08027BF2
	b _08027CF8
_08027BF2:
	b _08027D88
_08027BF4:
	movs r0, #0xed
	lsls r0, r0, #1
	add r0, ip
	ldrh r0, [r0]
	subs r0, r1, r0
	mov r3, sb
	subs r1, r0, r3
	subs r0, r1, #1
	str r0, [r5, #4]
	cmn r2, r0
	bge _08027C36
	mov r4, r8
	adds r0, r4, r2
	ldr r1, [r6, #0x58]
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _08027C30
	ldr r1, [r6, #0x54]
	ldr r0, [r5]
	adds r1, r1, r0
	ldr r2, [r6, #0x58]
	adds r0, r6, #0
	bl Player_GetColliderAttrAt
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0
	beq _08027C70
_08027C30:
	movs r7, #0
	str r7, [r5]
	b _08027D8A
_08027C36:
	ldr r2, [r6, #0x58]
	ldr r3, _08027C74 @ =0xFFFFF600
	adds r0, r2, r3
	cmp r0, sb
	bgt _08027C6E
	ldr r4, _08027C78 @ =0xFFFFE1FF
	adds r1, r1, r4
	adds r1, r2, r1
	mov r0, sl
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _08027C6E
	ldr r0, [r5, #4]
	ldr r7, _08027C7C @ =0xFFFFE200
	adds r0, r0, r7
	ldr r2, [r6, #0x58]
	adds r2, r2, r0
	adds r0, r6, #0
	mov r1, sl
	bl Player_GetColliderAttrAt
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0
	bne _08027C6E
	b _08027D88
_08027C6E:
	movs r0, #0
_08027C70:
	str r0, [r5, #4]
	b _08027D8A
	.align 2, 0
_08027C74: .4byte 0xFFFFF600
_08027C78: .4byte 0xFFFFE1FF
_08027C7C: .4byte 0xFFFFE200
_08027C80:
	adds r1, r3, r7
	mov ip, r1
	movs r0, #0xec
	lsls r0, r0, #1
	add r0, ip
	ldrh r0, [r0]
	subs r0, r2, r0
	mov r2, sl
	subs r0, r0, r2
	subs r4, r0, #1
	str r4, [r5]
	movs r1, #0xf0
	lsls r1, r1, #1
	adds r0, r7, r1
	adds r0, r3, r0
	ldr r1, [r0]
	cmp r1, sb
	bge _08027CFC
	ldr r2, _08027CB4 @ =0x0000018D
	adds r0, r6, r2
	ldrb r7, [r0]
	cmp r7, #0
	beq _08027CB8
	movs r3, #0
	str r3, [r5, #4]
	b _08027D8A
	.align 2, 0
_08027CB4: .4byte 0x0000018D
_08027CB8:
	movs r0, #0xed
	lsls r0, r0, #1
	add r0, ip
	ldrh r0, [r0]
	adds r0, r1, r0
	mov r1, sb
	subs r2, r0, r1
	str r2, [r5, #4]
	rsbs r0, r4, #0
	cmp r0, r2
	blt _08027CF8
	ldr r1, [r6, #0x58]
	cmp r1, sb
	beq _08027CF8
	adds r1, r1, r2
	mov r0, sl
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _08027CF8
	ldr r2, [r6, #0x58]
	ldr r0, [r5, #4]
	adds r2, r2, r0
	adds r0, r6, #0
	mov r1, sl
	bl Player_GetColliderAttrAt
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0
	beq _08027D88
_08027CF8:
	str r7, [r5, #4]
	b _08027D8A
_08027CFC:
	movs r0, #0xed
	lsls r0, r0, #1
	add r0, ip
	ldrh r0, [r0]
	subs r0, r1, r0
	mov r2, sb
	subs r3, r0, r2
	subs r1, r3, #1
	str r1, [r5, #4]
	rsbs r0, r4, #0
	cmn r0, r1
	bge _08027D40
	mov r3, r8
	adds r0, r3, r4
	ldr r1, [r6, #0x58]
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _08027D3A
	ldr r1, [r6, #0x54]
	ldr r0, [r5]
	adds r1, r1, r0
	ldr r2, [r6, #0x58]
	adds r0, r6, #0
	bl Player_GetColliderAttrAt
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0
	beq _08027C70
_08027D3A:
	movs r4, #0
	str r4, [r5]
	b _08027D8A
_08027D40:
	ldr r2, [r6, #0x58]
	ldr r7, _08027D7C @ =0xFFFFF600
	adds r0, r2, r7
	cmp r0, sb
	bgt _08027D76
	ldr r0, _08027D80 @ =0xFFFFE1FF
	adds r1, r3, r0
	adds r1, r2, r1
	mov r0, sl
	bl Collision_GetAttrAtTilesOnly
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _08027D76
	ldr r0, [r5, #4]
	ldr r1, _08027D84 @ =0xFFFFE200
	adds r0, r0, r1
	ldr r2, [r6, #0x58]
	adds r2, r2, r0
	adds r0, r6, #0
	mov r1, sl
	bl Player_GetColliderAttrAt
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0
	beq _08027D88
_08027D76:
	movs r2, #0
	str r2, [r5, #4]
	b _08027D8A
	.align 2, 0
_08027D7C: .4byte 0xFFFFF600
_08027D80: .4byte 0xFFFFE1FF
_08027D84: .4byte 0xFFFFE200
_08027D88:
	str r0, [r5]
_08027D8A:
	ldr r1, [r5]
	cmp r1, #0
	bne _08027DA0
	ldr r1, [r5, #4]
	cmp r1, #0
	beq _08027DC6
	ldr r0, [r6, #0x58]
	adds r0, r0, r1
	str r0, [r6, #0x58]
	add sb, r1
	b _08027DA8
_08027DA0:
	ldr r0, [r6, #0x54]
	adds r0, r0, r1
	str r0, [r6, #0x54]
	add sl, r1
_08027DA8:
	ldr r3, [sp, #0xc]
	ldr r4, [sp, #8]
	adds r0, r3, r4
	lsls r0, r0, #3
	ldr r7, _08027DF4 @ =gWorld
	adds r0, r0, r7
	movs r1, #0xeb
	lsls r1, r1, #1
	adds r0, r0, r1
	ldrh r0, [r0]
	str r0, [sp]
_08027DBE:
	ldr r2, _08027DF8 @ =0x0000018F
	adds r1, r6, r2
_08027DC2:
	movs r0, #1
	strb r0, [r1]
_08027DC6:
	ldr r0, [sp, #4]
	adds r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	str r0, [sp, #4]
	movs r3, #0xc6
	lsls r3, r3, #1
	adds r0, r6, r3
	ldr r4, [sp, #4]
	ldrb r0, [r0]
	cmp r4, r0
	bhs _08027DE0
	b _080279B4
_08027DE0:
	ldr r0, [sp]
	add sp, #0x18
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r1}
	bx r1
	.align 2, 0
_08027DF4: .4byte gWorld
_08027DF8: .4byte 0x0000018F
