	push {r4, r5, r6, r7, lr}
	mov r7, r8
	push {r7}
	adds r4, r0, #0
	ldr r5, [r4]
	ldr r3, [r4, #8]
	cmp r3, #0
	bne _080EA1EE
	b _080EA3B2
_080EA1EE:
	ldr r2, _080EA274 @ =gVideoRegBuffer
	ldrh r1, [r2]
	movs r6, #0x80
	lsls r6, r6, #1
	adds r0, r6, #0
	orrs r0, r1
	strh r0, [r2]
	adds r0, r3, #0
	adds r0, #0xa4
	ldrh r7, [r0]
	adds r0, r3, #0
	bl Player_GetBaseMaxHP
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov ip, r0
	ldr r0, [r4, #8]
	adds r0, #0xb4
	ldrb r3, [r0, #0xc]
	ldrb r4, [r0, #0xd]
	ldrb r1, [r0, #0xe]
	movs r0, #1
	ands r0, r1
	lsls r2, r0, #0x10
	adds r2, r2, r0
	lsls r2, r2, #3
	movs r0, #2
	ands r1, r0
	lsls r1, r1, #0x10
	asrs r1, r1, #0x10
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r1, r0, #0x10
	adds r0, r0, r1
	lsls r0, r0, #4
	adds r6, r2, r0
	movs r0, #0xa0
	lsls r0, r0, #2
	adds r1, r5, r0
	ldr r0, _080EA278 @ =0x120C120B
	str r0, [r1]
	movs r2, #0xb0
	lsls r2, r2, #2
	adds r1, r5, r2
	ldr r0, _080EA27C @ =0x122C122B
	str r0, [r1]
	adds r1, r3, #0
	cmp r1, r4
	bne _080EA288
	movs r3, #0xc0
	lsls r3, r3, #2
	adds r2, r5, r3
	lsls r1, r4, #0x10
	adds r1, r1, r4
	lsls r1, r1, #1
	ldr r3, _080EA280 @ =0x120E120D
	adds r0, r6, r3
	adds r0, r1, r0
	str r0, [r2]
	movs r0, #0xd0
	lsls r0, r0, #2
	adds r2, r5, r0
	ldr r3, _080EA284 @ =0x122E122D
	adds r0, r6, r3
	adds r1, r1, r0
	str r1, [r2]
	b _080EA2CC
	.align 2, 0
_080EA274: .4byte gVideoRegBuffer
_080EA278: .4byte 0x120C120B
_080EA27C: .4byte 0x122C122B
_080EA280: .4byte 0x120E120D
_080EA284: .4byte 0x122E122D
_080EA288:
	movs r0, #0xc0
	lsls r0, r0, #2
	adds r3, r5, r0
	lsls r0, r1, #0x10
	adds r0, r0, r1
	lsls r0, r0, #1
	ldr r1, _080EA308 @ =0x120E120D
	adds r2, r6, r1
	adds r1, r0, r2
	str r1, [r3]
	movs r3, #0xd0
	lsls r3, r3, #2
	adds r3, r3, r5
	mov r8, r3
	ldr r3, _080EA30C @ =0x124E124D
	adds r1, r6, r3
	adds r0, r0, r1
	mov r1, r8
	str r0, [r1]
	movs r3, #0xe0
	lsls r3, r3, #2
	adds r1, r5, r3
	lsls r0, r4, #0x10
	adds r0, r0, r4
	lsls r0, r0, #1
	adds r2, r0, r2
	str r2, [r1]
	movs r1, #0xf0
	lsls r1, r1, #2
	adds r2, r5, r1
	ldr r3, _080EA310 @ =0x122E122D
	adds r1, r6, r3
	adds r0, r0, r1
	str r0, [r2]
_080EA2CC:
	movs r6, #0x90
	lsls r6, r6, #2
	adds r5, r5, r6
	lsls r0, r7, #0x10
	asrs r0, r0, #0x10
	mov r4, ip
	cmp r0, r4
	bgt _080EA336
	movs r2, #0
	ldr r1, _080EA314 @ =gScore
	mov r8, r1
	cmp r2, r4
	bge _080EA38C
	adds r3, r0, #0
	ldr r7, _080EA318 @ =0x12A112A0
	movs r1, #3
	ands r1, r3
	ldr r6, _080EA31C @ =0x12211220
	mov ip, r6
	lsls r0, r1, #0x10
	adds r0, r0, r1
	lsls r0, r0, #5
	subs r6, r7, r0
	adds r1, r4, #0
_080EA2FC:
	adds r0, r2, #4
	cmp r0, r3
	bgt _080EA320
	mov r2, ip
	str r2, [r5]
	b _080EA32A
	.align 2, 0
_080EA308: .4byte 0x120E120D
_080EA30C: .4byte 0x124E124D
_080EA310: .4byte 0x122E122D
_080EA314: .4byte gScore
_080EA318: .4byte 0x12A112A0
_080EA31C: .4byte 0x12211220
_080EA320:
	cmp r2, r3
	ble _080EA328
	str r7, [r5]
	b _080EA32A
_080EA328:
	str r6, [r5]
_080EA32A:
	lsls r0, r0, #0x10
	lsrs r2, r0, #0x10
	subs r5, #0x40
	cmp r2, r1
	blt _080EA2FC
	b _080EA38C
_080EA336:
	subs r0, r0, r4
	lsls r0, r0, #0x10
	lsrs r7, r0, #0x10
	movs r2, #0
	ldr r3, _080EA36C @ =gScore
	mov r8, r3
	cmp r2, r4
	bge _080EA38C
	lsls r0, r7, #0x10
	asrs r3, r0, #0x10
	ldr r7, _080EA370 @ =0x12A312A2
	movs r1, #3
	ands r1, r3
	ldr r6, _080EA374 @ =0x12231222
	mov ip, r6
	lsls r0, r1, #0x10
	adds r0, r0, r1
	lsls r0, r0, #5
	subs r6, r7, r0
	adds r1, r4, #0
_080EA35E:
	adds r0, r2, #4
	cmp r0, r3
	bgt _080EA378
	mov r2, ip
	str r2, [r5]
	b _080EA382
	.align 2, 0
_080EA36C: .4byte gScore
_080EA370: .4byte 0x12A312A2
_080EA374: .4byte 0x12231222
_080EA378:
	cmp r2, r3
	ble _080EA380
	str r7, [r5]
	b _080EA382
_080EA380:
	str r6, [r5]
_080EA382:
	lsls r0, r0, #0x10
	lsrs r2, r0, #0x10
	subs r5, #0x40
	cmp r2, r1
	blt _080EA35E
_080EA38C:
	ldr r0, _080EA3BC @ =0x12011200
	str r0, [r5]
	ldr r3, _080EA3C0 @ =0x0000122A
	adds r0, r3, #0
	strh r0, [r5, #4]
	adds r2, r5, #0
	adds r2, #0x44
	mov r6, r8
	ldr r1, [r6]
	subs r3, #0x26
	adds r0, r3, #0
	ldrb r1, [r1, #1]
	adds r0, r0, r1
	strh r0, [r2]
	adds r1, r5, #0
	adds r1, #0x84
	ldr r6, _080EA3C4 @ =0x0000124A
	adds r0, r6, #0
	strh r0, [r1]
_080EA3B2:
	pop {r3}
	mov r8, r3
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080EA3BC: .4byte 0x12011200
_080EA3C0: .4byte 0x0000122A
_080EA3C4: .4byte 0x0000124A
