	push {r4, r5, r6, r7, lr}
	mov r7, sb
	mov r6, r8
	push {r6, r7}
	adds r7, r0, #0
	mov r8, r1
	movs r1, #0x8c
	lsls r1, r1, #2
	adds r0, r7, r1
	ldrb r0, [r0]
	cmp r0, #0
	beq _0802698A
	b _08026BA0
_0802698A:
	adds r0, r7, #0
	adds r0, #0x94
	ldrb r0, [r0]
	ldr r2, _080269C4 @ =0x0000881F
	mov sb, r2
	cmp r0, #0
	beq _0802699C
	ldr r3, _080269C8 @ =0x0000880F
	mov sb, r3
_0802699C:
	ldrb r1, [r7, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _080269D0
	mov r1, r8
	movs r2, #0
	ldrsh r0, [r1, r2]
	ldr r2, [r7, #0x54]
	subs r2, r2, r0
	ldrh r0, [r1, #4]
	lsls r0, r0, #0x10
	asrs r0, r0, #0x11
	adds r1, r2, r0
	movs r3, #0x80
	lsls r3, r3, #4
	adds r4, r1, r3
	subs r2, r2, r0
	ldr r0, _080269CC @ =0xFFFFF800
	b _080269EC
	.align 2, 0
_080269C4: .4byte 0x0000881F
_080269C8: .4byte 0x0000880F
_080269CC: .4byte 0xFFFFF800
_080269D0:
	mov r1, r8
	movs r2, #0
	ldrsh r0, [r1, r2]
	ldr r2, [r7, #0x54]
	adds r2, r2, r0
	ldrh r0, [r1, #4]
	lsls r0, r0, #0x10
	asrs r0, r0, #0x11
	subs r1, r2, r0
	ldr r3, _08026A48 @ =0xFFFFF800
	adds r4, r1, r3
	adds r2, r2, r0
	movs r0, #0x80
	lsls r0, r0, #4
_080269EC:
	adds r5, r2, r0
	mov r1, r8
	movs r2, #2
	ldrsh r0, [r1, r2]
	ldr r1, [r7, #0x58]
	adds r1, r1, r0
	mov r3, r8
	ldrh r0, [r3, #6]
	lsls r0, r0, #0x10
	asrs r0, r0, #0x11
	adds r1, r1, r0
	ldr r0, _08026A4C @ =0xFFFFFE00
	adds r6, r1, r0
	adds r0, r7, #0
	adds r1, r4, #0
	adds r2, r6, #0
	bl Player_CheckColliderWallJump
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0
	beq _08026A1A
	b _08026BA2
_08026A1A:
	adds r0, r4, #0
	adds r1, r6, #0
	bl GetTileAttr
	mov r1, sb
	ands r1, r0
	cmp r1, #1
	bne _08026A66
	ldrb r1, [r7, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _08026A54
	ldr r1, _08026A50 @ =0xFFFFF000
	adds r0, r4, r1
	adds r1, r6, #0
	bl GetTileAttr
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _08026A66
_08026A44:
	movs r0, #2
	b _08026BA2
	.align 2, 0
_08026A48: .4byte 0xFFFFF800
_08026A4C: .4byte 0xFFFFFE00
_08026A50: .4byte 0xFFFFF000
_08026A54:
	movs r2, #0x80
	lsls r2, r2, #5
	adds r0, r4, r2
	adds r1, r6, #0
	bl GetTileAttr
	lsls r0, r0, #0x10
	cmp r0, #0
	beq _08026AA6
_08026A66:
	adds r0, r7, #0
	adds r1, r5, #0
	adds r2, r6, #0
	bl Player_CheckColliderWallJump
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0
	beq _08026A7A
	b _08026BA2
_08026A7A:
	adds r0, r5, #0
	adds r1, r6, #0
	bl GetTileAttr
	mov r1, sb
	ands r1, r0
	cmp r1, #1
	bne _08026ABA
	ldrb r1, [r7, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _08026AAA
	movs r3, #0x80
	lsls r3, r3, #5
	adds r0, r5, r3
	adds r1, r6, #0
	bl GetTileAttr
	lsls r0, r0, #0x10
	cmp r0, #0
	bne _08026ABA
_08026AA6:
	movs r0, #1
	b _08026BA2
_08026AAA:
	ldr r1, _08026AF4 @ =0xFFFFF000
	adds r0, r5, r1
	adds r1, r6, #0
	bl GetTileAttr
	lsls r0, r0, #0x10
	cmp r0, #0
	beq _08026A44
_08026ABA:
	mov r2, r8
	movs r3, #2
	ldrsh r1, [r2, r3]
	ldr r0, [r7, #0x58]
	adds r6, r0, r1
	adds r0, r7, #0
	adds r1, r4, #0
	adds r2, r6, #0
	bl Player_CheckColliderWallJump
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0
	bne _08026BA2
	adds r0, r4, #0
	adds r1, r6, #0
	bl GetTileAttr
	mov r1, sb
	ands r1, r0
	cmp r1, #1
	bne _08026AF8
	ldrb r1, [r7, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _08026A44
	b _08026AA6
	.align 2, 0
_08026AF4: .4byte 0xFFFFF000
_08026AF8:
	adds r0, r7, #0
	adds r1, r5, #0
	adds r2, r6, #0
	bl Player_CheckColliderWallJump
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0
	bne _08026BA2
	adds r0, r5, #0
	adds r1, r6, #0
	bl GetTileAttr
	mov r1, sb
	ands r1, r0
	cmp r1, #1
	bne _08026B26
	ldrb r1, [r7, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _08026AA6
	b _08026A44
_08026B26:
	mov r1, r8
	movs r2, #2
	ldrsh r0, [r1, r2]
	ldr r1, [r7, #0x58]
	adds r1, r1, r0
	mov r3, r8
	ldrh r0, [r3, #6]
	lsls r0, r0, #0x10
	asrs r0, r0, #0x11
	subs r6, r1, r0
	movs r0, #0x80
	lsls r0, r0, #2
	adds r0, r0, r6
	mov r8, r0
	adds r0, r7, #0
	adds r1, r4, #0
	mov r2, r8
	bl Player_CheckColliderWallJump
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0
	bne _08026BA2
	adds r0, r4, #0
	adds r1, r6, #0
	bl GetTileAttr
	mov r1, sb
	ands r1, r0
	cmp r1, #1
	bne _08026B72
	ldrb r1, [r7, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _08026B70
	b _08026A44
_08026B70:
	b _08026AA6
_08026B72:
	adds r0, r7, #0
	adds r1, r5, #0
	mov r2, r8
	bl Player_CheckColliderWallJump
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0
	bne _08026BA2
	adds r0, r5, #0
	adds r1, r6, #0
	bl GetTileAttr
	mov r1, sb
	ands r1, r0
	cmp r1, #1
	bne _08026BA0
	ldrb r1, [r7, #0xa]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _08026AA6
	b _08026A44
_08026BA0:
	movs r0, #0
_08026BA2:
	pop {r3, r4}
	mov r8, r3
	mov sb, r4
	pop {r4, r5, r6, r7}
	pop {r1}
	bx r1
