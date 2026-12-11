	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x20
	str r1, [sp]
	mov ip, r0
	ldrb r1, [r0, #0x1a]
	lsls r1, r1, #2
	ldr r2, [r0, #8]
	adds r1, r2, r1
	ldrh r0, [r1]
	adds r2, r2, r0
	str r2, [sp, #4]
	ldr r2, _08004AD0 @ =gOamManager
	movs r3, #0x80
	lsls r3, r3, #3
	adds r0, r2, r3
	ldr r4, [r0]
	str r4, [sp, #8]
	subs r0, r0, r4
	lsrs r0, r0, #3
	ldrb r1, [r1, #2]
	cmp r0, r1
	bhs _0800492E
	b _08004ABE
_0800492E:
	str r1, [sp, #0xc]
	cmp r1, #0
	bne _08004936
	b _08004AB2
_08004936:
	mov r0, ip
	ldr r0, [r0, #0xc]
	str r0, [sp, #0x1c]
_0800493C:
	mov r2, ip
	ldrb r1, [r2, #0x18]
	ldrb r0, [r2, #0x19]
	eors r1, r0
	lsls r2, r1, #8
	subs r2, r2, r1
	mov r3, ip
	ldrb r0, [r3, #0x1b]
	eors r2, r0
	adds r2, r2, r1
	lsls r2, r2, #0x18
	lsrs r2, r2, #0x18
	ldr r4, [sp, #4]
	ldr r0, [r4]
	lsls r1, r0, #0x10
	lsrs r1, r1, #0x1e
	lsls r1, r1, #2
	lsls r0, r0, #0x12
	lsrs r0, r0, #0x1e
	orrs r1, r0
	movs r0, #2
	ldrsb r0, [r4, r0]
	lsls r0, r0, #8
	str r0, [sp, #0x10]
	lsls r1, r1, #1
	ldr r3, _08004AD4 @ =sSpriteHalfWidths
	adds r0, r1, r3
	movs r4, #0
	ldrsh r0, [r0, r4]
	ldr r3, [sp, #0x10]
	adds r3, r3, r0
	mov sl, r3
	ldr r4, [sp, #4]
	movs r3, #3
	ldrsb r3, [r4, r3]
	lsls r3, r3, #8
	ldr r0, _08004AD8 @ =sSpriteHalfHeights
	adds r1, r1, r0
	movs r4, #0
	ldrsh r0, [r1, r4]
	adds r0, r0, r3
	mov r8, r0
	mov r0, ip
	ldrb r7, [r0, #0x18]
	lsls r5, r7, #0x1f
	asrs r5, r5, #0x1f
	mov r1, sl
	eors r5, r1
	adds r5, r5, r7
	lsls r0, r2, #1
	ldr r4, _08004ADC @ =gSineTable
	adds r0, r0, r4
	movs r4, #0
	ldrsh r1, [r0, r4]
	str r1, [sp, #0x14]
	muls r5, r1, r5
	mov r0, ip
	ldrh r0, [r0, #0x1c]
	str r0, [sp, #0x18]
	muls r5, r0, r5
	asrs r5, r5, #8
	mov r1, ip
	ldrb r6, [r1, #0x19]
	lsls r4, r6, #0x1f
	asrs r4, r4, #0x1f
	mov r0, r8
	eors r4, r0
	adds r4, r4, r6
	adds r2, #0x40
	lsls r2, r2, #0x18
	lsrs r2, r2, #0x17
	ldr r1, _08004ADC @ =gSineTable
	adds r2, r2, r1
	movs r0, #0
	ldrsh r2, [r2, r0]
	muls r4, r2, r4
	mov r1, ip
	ldrh r1, [r1, #0x1e]
	mov sb, r1
	mov r0, sb
	muls r0, r4, r0
	adds r4, r0, #0
	asrs r4, r4, #8
	adds r5, r5, r4
	asrs r5, r5, #8
	mov r1, r8
	subs r3, r3, r1
	lsls r3, r3, #1
	adds r5, r5, r3
	asrs r5, r5, #8
	ldr r3, [sp, #0x1c]
	ldr r0, [r3, #4]
	ldr r4, [sp]
	ldr r1, [r4, #0xc]
	subs r0, r0, r1
	asrs r0, r0, #8
	adds r5, r5, r0
	adds r0, r5, #0
	adds r0, #0x40
	cmp r0, #0xdf
	bhi _08004A9C
	lsls r3, r7, #0x1f
	asrs r3, r3, #0x1f
	mov r0, sl
	eors r3, r0
	adds r3, r3, r7
	muls r3, r2, r3
	ldr r1, [sp, #0x18]
	muls r3, r1, r3
	asrs r3, r3, #8
	lsls r4, r6, #0x1f
	asrs r4, r4, #0x1f
	mov r2, r8
	eors r4, r2
	adds r4, r4, r6
	ldr r1, [sp, #0x14]
	rsbs r0, r1, #0
	muls r4, r0, r4
	mov r2, sb
	muls r2, r4, r2
	adds r4, r2, #0
	asrs r4, r4, #8
	adds r3, r3, r4
	asrs r3, r3, #8
	ldr r4, [sp, #0x10]
	mov r1, sl
	subs r0, r4, r1
	lsls r0, r0, #1
	adds r3, r3, r0
	asrs r3, r3, #8
	ldr r2, [sp, #0x1c]
	ldr r0, [r2]
	ldr r4, [sp]
	ldr r1, [r4, #8]
	subs r0, r0, r1
	asrs r0, r0, #8
	adds r3, r3, r0
	adds r1, r3, #0
	adds r1, #0x80
	ldr r0, _08004AE0 @ =0x0000016F
	cmp r1, r0
	bhi _08004A9C
	mov r0, ip
	ldr r2, [r0, #0x10]
	ldr r4, [sp, #4]
	ldrh r1, [r4]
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
	ldr r0, _08004AE4 @ =0x000001FF
	ands r3, r0
	lsls r0, r3, #0x10
	orrs r4, r0
	orrs r2, r4
	ldr r0, [sp, #8]
	str r2, [r0]
	mov r2, ip
	ldrh r1, [r2, #0x14]
	strh r1, [r0, #4]
	ldr r3, [sp, #4]
	ldrh r2, [r3]
	ldr r0, _08004AE8 @ =0x000003FF
	ands r0, r2
	adds r1, r1, r0
	ldr r4, [sp, #8]
	strh r1, [r4, #4]
	adds r4, #8
	str r4, [sp, #8]
_08004A9C:
	ldr r0, [sp, #4]
	adds r0, #4
	str r0, [sp, #4]
	ldr r0, [sp, #0xc]
	subs r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	str r0, [sp, #0xc]
	cmp r0, #0
	beq _08004AB2
	b _0800493C
_08004AB2:
	ldr r1, _08004AD0 @ =gOamManager
	movs r2, #0x80
	lsls r2, r2, #3
	adds r0, r1, r2
	ldr r3, [sp, #8]
	str r3, [r0]
_08004ABE:
	add sp, #0x20
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08004AD0: .4byte gOamManager
_08004AD4: .4byte sSpriteHalfWidths
_08004AD8: .4byte sSpriteHalfHeights
_08004ADC: .4byte gSineTable
_08004AE0: .4byte 0x0000016F
_08004AE4: .4byte 0x000001FF
_08004AE8: .4byte 0x000003FF
