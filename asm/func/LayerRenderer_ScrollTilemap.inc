	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x14
	mov r8, r0
	str r1, [sp]
	str r2, [sp, #4]
	mov sl, r3
	movs r0, #0
	mov sb, r0
	ldr r3, [r1]
	movs r2, #0x10
	adds r1, r3, #0
	ands r1, r2
	mov r7, r8
	ldr r4, [r7]
	adds r0, r4, #0
	ands r0, r2
	cmp r1, r0
	beq _08006BF8
	cmp r3, r4
	ble _08006BEC
	adds r0, r3, #0
	adds r0, #0xf0
	asrs r5, r0, #4
	b _08006BEE
_08006BEC:
	asrs r5, r3, #4
_08006BEE:
	ldr r1, [sp]
	ldr r0, [r1, #4]
	asrs r6, r0, #4
	adds r4, r0, #0
	b _08006C00
_08006BF8:
	movs r2, #1
	mov sb, r2
	ldr r7, [sp]
	ldr r4, [r7, #4]
_08006C00:
	adds r3, r4, #0
	movs r2, #0x10
	adds r1, r3, #0
	ands r1, r2
	mov r0, r8
	ldr r7, [r0, #4]
	adds r0, r7, #0
	ands r0, r2
	cmp r1, r0
	beq _08006C30
	cmp r3, r7
	ble _08006C22
	adds r0, r3, #0
	adds r0, #0xa0
	asrs r0, r0, #4
	str r0, [sp, #0xc]
	b _08006C26
_08006C22:
	asrs r4, r4, #4
	str r4, [sp, #0xc]
_08006C26:
	ldr r1, [sp]
	ldr r0, [r1]
	asrs r0, r0, #4
	str r0, [sp, #8]
	b _08006C38
_08006C30:
	movs r0, #2
	mov r2, sb
	orrs r2, r0
	mov sb, r2
_08006C38:
	movs r0, #1
	mov r7, sb
	ands r0, r7
	cmp r0, #0
	bne _08006CA8
	adds r2, r5, #0
	lsls r1, r2, #1
	adds r1, #4
	add r1, sl
	mov r0, sl
	ldrh r3, [r0]
	adds r0, r3, #0
	muls r0, r6, r0
	lsls r0, r0, #1
	adds r4, r1, r0
	movs r0, #0xf
	ands r0, r2
	lsls r0, r0, #2
	ldr r1, [sp, #4]
	adds r0, r1, r0
	movs r1, #0x10
	ands r2, r1
	lsls r2, r2, #7
	adds r0, r0, r2
	mov ip, r0
	movs r0, #0
	mov r2, r8
	ldr r2, [r2, #0xc]
	str r2, [sp, #0x10]
	lsls r3, r3, #1
_08006C74:
	lsls r2, r0, #0x10
	asrs r2, r2, #0x10
	adds r0, r2, r6
	movs r1, #0xf
	ands r0, r1
	lsls r0, r0, #7
	mov r7, ip
	adds r1, r7, r0
	ldrh r0, [r4]
	lsls r0, r0, #3
	ldr r7, [sp, #0x10]
	adds r0, r0, r7
	ldr r0, [r0]
	str r0, [r1]
	ldrh r0, [r4]
	lsls r0, r0, #3
	adds r0, r0, r7
	ldr r0, [r0, #4]
	str r0, [r1, #0x40]
	adds r4, r4, r3
	adds r2, #1
	lsls r2, r2, #0x10
	lsrs r0, r2, #0x10
	asrs r2, r2, #0x10
	cmp r2, #0xa
	ble _08006C74
_08006CA8:
	movs r0, #2
	mov r1, sb
	ands r1, r0
	cmp r1, #0
	bne _08006D12
	ldr r2, [sp, #8]
	lsls r1, r2, #1
	adds r1, #4
	add r1, sl
	mov r7, sl
	ldrh r0, [r7]
	ldr r2, [sp, #0xc]
	muls r0, r2, r0
	lsls r0, r0, #1
	adds r4, r1, r0
	movs r0, #0xf
	ands r0, r2
	lsls r0, r0, #7
	ldr r7, [sp, #4]
	adds r7, r7, r0
	mov ip, r7
	movs r0, #0
	mov r1, r8
	ldr r5, [r1, #0xc]
_08006CD8:
	lsls r3, r0, #0x10
	asrs r3, r3, #0x10
	ldr r7, [sp, #8]
	adds r2, r3, r7
	movs r0, #0xf
	ands r0, r2
	lsls r0, r0, #2
	add r0, ip
	movs r1, #0x10
	ands r2, r1
	lsls r2, r2, #7
	adds r1, r0, r2
	ldrh r0, [r4]
	lsls r0, r0, #3
	adds r0, r0, r5
	ldr r0, [r0]
	str r0, [r1]
	ldrh r0, [r4]
	lsls r0, r0, #3
	adds r0, r0, r5
	ldr r0, [r0, #4]
	str r0, [r1, #0x40]
	adds r4, #2
	adds r3, #1
	lsls r3, r3, #0x10
	lsrs r0, r3, #0x10
	asrs r3, r3, #0x10
	cmp r3, #0xf
	ble _08006CD8
_08006D12:
	ldr r0, [sp]
	ldr r3, [r0]
	ldr r2, _08006D40 @ =0x000001FF
	adds r0, r3, #0
	ands r0, r2
	mov r1, r8
	strh r0, [r1, #8]
	ldr r7, [sp]
	ldr r1, [r7, #4]
	adds r0, r1, #0
	ands r0, r2
	mov r2, r8
	strh r0, [r2, #0xa]
	str r3, [r2]
	str r1, [r2, #4]
	add sp, #0x14
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08006D40: .4byte 0x000001FF
