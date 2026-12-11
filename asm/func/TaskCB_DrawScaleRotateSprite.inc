	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x1c
	str r1, [sp]
	adds r7, r0, #0
	ldrb r1, [r7, #0x1a]
	lsls r1, r1, #2
	ldr r2, [r7, #8]
	adds r1, r2, r1
	ldrh r0, [r1]
	adds r2, r2, r0
	str r2, [sp, #4]
	ldr r2, _08004CB4 @ =gOamManager
	movs r3, #0x80
	lsls r3, r3, #3
	adds r0, r2, r3
	ldr r4, [r0]
	str r4, [sp, #8]
	subs r0, r0, r4
	lsrs r0, r0, #3
	ldrb r1, [r1, #2]
	cmp r0, r1
	bhs _08004B22
	b _08004CA2
_08004B22:
	str r1, [sp, #0xc]
	cmp r1, #0
	bne _08004B2A
	b _08004C96
_08004B2A:
	ldr r0, [r7, #0xc]
	str r0, [sp, #0x18]
_08004B2E:
	ldrb r1, [r7, #0x18]
	ldrb r0, [r7, #0x19]
	eors r1, r0
	lsls r2, r1, #8
	subs r2, r2, r1
	ldrb r0, [r7, #0x1b]
	eors r2, r0
	adds r2, r2, r1
	lsls r2, r2, #0x18
	lsrs r2, r2, #0x18
	ldr r1, [sp, #4]
	ldr r0, [r1]
	lsls r1, r0, #0x10
	lsrs r1, r1, #0x1e
	lsls r1, r1, #2
	lsls r0, r0, #0x12
	lsrs r0, r0, #0x1e
	orrs r1, r0
	ldr r3, [sp, #4]
	movs r0, #2
	ldrsb r0, [r3, r0]
	lsls r0, r0, #8
	str r0, [sp, #0x10]
	lsls r1, r1, #1
	ldr r4, _08004CB8 @ =sSpriteHalfWidths
	adds r0, r1, r4
	movs r3, #0
	ldrsh r0, [r0, r3]
	ldr r4, [sp, #0x10]
	adds r4, r4, r0
	mov sb, r4
	ldr r0, [sp, #4]
	movs r3, #3
	ldrsb r3, [r0, r3]
	lsls r3, r3, #8
	ldr r4, _08004CBC @ =sSpriteHalfHeights
	adds r1, r1, r4
	movs r4, #0
	ldrsh r0, [r1, r4]
	adds r0, r0, r3
	mov ip, r0
	ldrb r6, [r7, #0x18]
	lsls r5, r6, #0x1f
	asrs r5, r5, #0x1f
	mov r0, sb
	eors r5, r0
	adds r5, r5, r6
	lsls r0, r2, #1
	ldr r1, _08004CC0 @ =gSineTable
	adds r0, r0, r1
	movs r1, #0
	ldrsh r4, [r0, r1]
	str r4, [sp, #0x14]
	muls r5, r4, r5
	ldrh r4, [r7, #0x1c]
	mov sl, r4
	mov r0, sl
	muls r0, r5, r0
	adds r5, r0, #0
	asrs r5, r5, #8
	ldrb r1, [r7, #0x19]
	lsls r4, r1, #0x1f
	asrs r4, r4, #0x1f
	mov r0, ip
	eors r4, r0
	adds r4, r4, r1
	adds r2, #0x40
	lsls r2, r2, #0x18
	lsrs r2, r2, #0x17
	ldr r0, _08004CC0 @ =gSineTable
	adds r2, r2, r0
	movs r0, #0
	ldrsh r2, [r2, r0]
	muls r4, r2, r4
	ldrh r0, [r7, #0x1e]
	mov r8, r0
	mov r0, r8
	muls r0, r4, r0
	adds r4, r0, #0
	asrs r4, r4, #8
	adds r5, r5, r4
	asrs r5, r5, #8
	mov r4, ip
	subs r3, r3, r4
	adds r5, r5, r3
	ldr r3, [sp, #0x18]
	ldr r0, [r3, #4]
	adds r5, r5, r0
	ldr r4, [sp]
	ldr r0, [r4, #0xc]
	subs r5, r5, r0
	asrs r5, r5, #8
	adds r0, r5, #0
	adds r0, #0x40
	cmp r0, #0xdf
	bhi _08004C80
	lsls r3, r6, #0x1f
	asrs r3, r3, #0x1f
	mov r0, sb
	eors r3, r0
	adds r3, r3, r6
	muls r3, r2, r3
	mov r2, sl
	muls r2, r3, r2
	adds r3, r2, #0
	asrs r3, r3, #8
	lsls r4, r1, #0x1f
	asrs r4, r4, #0x1f
	mov r0, ip
	eors r4, r0
	adds r4, r4, r1
	ldr r1, [sp, #0x14]
	rsbs r0, r1, #0
	muls r4, r0, r4
	mov r2, r8
	muls r2, r4, r2
	adds r4, r2, #0
	asrs r4, r4, #8
	adds r3, r3, r4
	asrs r3, r3, #8
	ldr r4, [sp, #0x10]
	mov r1, sb
	subs r0, r4, r1
	adds r3, r3, r0
	ldr r2, [sp, #0x18]
	ldr r0, [r2]
	adds r3, r3, r0
	ldr r4, [sp]
	ldr r0, [r4, #8]
	subs r3, r3, r0
	asrs r3, r3, #8
	adds r1, r3, #0
	adds r1, #0x80
	ldr r0, _08004CC4 @ =0x0000016F
	cmp r1, r0
	bhi _08004C80
	ldr r2, [r7, #0x10]
	ldr r0, [sp, #4]
	ldrh r1, [r0]
	movs r0, #0xf0
	lsls r0, r0, #6
	ands r0, r1
	lsls r4, r0, #0x12
	movs r0, #0xc0
	lsls r0, r0, #8
	ands r0, r1
	orrs r4, r0
	movs r0, #0xff
	ands r5, r0
	orrs r4, r5
	ldr r0, _08004CC8 @ =0x000001FF
	ands r3, r0
	lsls r0, r3, #0x10
	orrs r4, r0
	orrs r2, r4
	ldr r1, [sp, #8]
	str r2, [r1]
	ldrh r1, [r7, #0x14]
	ldr r2, [sp, #8]
	strh r1, [r2, #4]
	ldr r3, [sp, #4]
	ldrh r2, [r3]
	ldr r0, _08004CCC @ =0x000003FF
	ands r0, r2
	adds r1, r1, r0
	ldr r4, [sp, #8]
	strh r1, [r4, #4]
	adds r4, #8
	str r4, [sp, #8]
_08004C80:
	ldr r0, [sp, #4]
	adds r0, #4
	str r0, [sp, #4]
	ldr r0, [sp, #0xc]
	subs r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	str r0, [sp, #0xc]
	cmp r0, #0
	beq _08004C96
	b _08004B2E
_08004C96:
	ldr r1, _08004CB4 @ =gOamManager
	movs r2, #0x80
	lsls r2, r2, #3
	adds r0, r1, r2
	ldr r3, [sp, #8]
	str r3, [r0]
_08004CA2:
	add sp, #0x1c
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08004CB4: .4byte gOamManager
_08004CB8: .4byte sSpriteHalfWidths
_08004CBC: .4byte sSpriteHalfHeights
_08004CC0: .4byte gSineTable
_08004CC4: .4byte 0x0000016F
_08004CC8: .4byte 0x000001FF
_08004CCC: .4byte 0x000003FF
