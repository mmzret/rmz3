	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x10
	mov sl, r0
	lsls r1, r1, #0x10
	lsrs r2, r1, #0x10
	ldrb r0, [r0, #5]
	str r0, [sp, #8]
	ldr r0, _080EAAC8 @ =gMsgWin
	ldr r7, [r0, #4]
	mov r1, sl
	ldrb r0, [r1, #4]
	cmp r0, #1
	beq _080EAAA0
	b _080EABF0
_080EAAA0:
	ldr r1, _080EAACC @ =gSineTable
	lsls r0, r2, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r1
	movs r2, #0
	ldrsh r1, [r0, r2]
	lsls r0, r1, #3
	subs r0, r0, r1
	lsls r0, r0, #0xa
	lsrs r0, r0, #0x10
	str r0, [sp]
	mov r3, sl
	ldrb r0, [r3, #6]
	cmp r0, #0
	bne _080EAAD0
	movs r6, #1
	str r6, [sp, #4]
	ldr r1, [sp]
	lsls r0, r1, #0x10
	b _080EAAE2
	.align 2, 0
_080EAAC8: .4byte gMsgWin
_080EAACC: .4byte gSineTable
_080EAAD0:
	movs r0, #0x1d
	ldr r3, [sp]
	lsls r2, r3, #0x10
	asrs r1, r2, #0x10
	subs r0, r0, r1
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	str r0, [sp, #4]
	adds r0, r2, #0
_080EAAE2:
	ldr r2, _080EABC8 @ =gWindowRegBuffer
	ldr r6, [sp, #4]
	lsls r5, r6, #0x10
	asrs r5, r5, #0x10
	asrs r0, r0, #0x10
	mov r8, r0
	adds r1, r5, r0
	lsls r1, r1, #3
	adds r1, #3
	movs r0, #0xff
	ands r1, r0
	lsls r0, r5, #0xb
	ldr r3, _080EABCC @ =0xFFFFFD00
	adds r0, r0, r3
	orrs r1, r0
	strh r1, [r2, #4]
	ldr r0, _080EABD0 @ =0x000002C5
	ldr r6, [sp, #8]
	subs r4, r6, #1
	lsls r4, r4, #5
	adds r4, r5, r4
	lsls r4, r4, #1
	subs r4, #2
	adds r4, r7, r4
	mov r3, r8
	adds r3, #2
	lsls r3, r3, #1
	adds r1, r4, #0
	adds r2, r3, #0
	str r3, [sp, #0xc]
	bl FillMemory
	ldr r0, _080EABD4 @ =0x000002C6
	adds r6, #6
	lsls r6, r6, #5
	adds r5, r5, r6
	lsls r5, r5, #1
	subs r5, #2
	adds r5, r7, r5
	adds r1, r5, #0
	ldr r3, [sp, #0xc]
	adds r2, r3, #0
	bl FillMemory
	adds r7, r4, #0
	ldr r6, _080EABD8 @ =0x000002C1
	adds r0, r6, #0
	strh r0, [r7]
	adds r1, r7, #0
	adds r1, #0x40
	ldr r2, _080EABDC @ =0x000002C2
	adds r0, r2, #0
	strh r0, [r1]
	adds r0, r7, #0
	adds r0, #0x80
	ldr r3, _080EABE0 @ =0x000002C7
	adds r1, r3, #0
	strh r1, [r0]
	adds r0, #0x40
	strh r1, [r0]
	movs r5, #0x80
	lsls r5, r5, #1
	adds r0, r7, r5
	strh r1, [r0]
	movs r3, #0xa0
	lsls r3, r3, #1
	adds r0, r7, r3
	strh r1, [r0]
	movs r4, #0xc0
	lsls r4, r4, #1
	adds r1, r7, r4
	adds r6, #2
	adds r0, r6, #0
	strh r0, [r1]
	movs r2, #0xe0
	lsls r2, r2, #1
	adds r1, r7, r2
	adds r6, #1
	adds r0, r6, #0
	strh r0, [r1]
	mov r0, r8
	lsls r0, r0, #1
	mov r8, r0
	movs r1, #2
	add r8, r1
	add r7, r8
	ldr r6, _080EABE4 @ =0x000006C1
	adds r0, r6, #0
	strh r0, [r7]
	adds r1, r7, #0
	adds r1, #0x40
	adds r6, #1
	adds r0, r6, #0
	strh r0, [r1]
	adds r0, r7, #0
	adds r0, #0x80
	adds r6, #5
	adds r1, r6, #0
	strh r1, [r0]
	adds r0, #0x40
	strh r1, [r0]
	adds r5, r7, r5
	strh r1, [r5]
	adds r3, r7, r3
	strh r1, [r3]
	adds r4, r7, r4
	ldr r1, _080EABE8 @ =0x000006C3
	adds r0, r1, #0
	strh r0, [r4]
	adds r2, r7, r2
	ldr r3, _080EABEC @ =0x000006C4
	adds r0, r3, #0
	strh r0, [r2]
	b _080EAE8E
	.align 2, 0
_080EABC8: .4byte gWindowRegBuffer
_080EABCC: .4byte 0xFFFFFD00
_080EABD0: .4byte 0x000002C5
_080EABD4: .4byte 0x000002C6
_080EABD8: .4byte 0x000002C1
_080EABDC: .4byte 0x000002C2
_080EABE0: .4byte 0x000002C7
_080EABE4: .4byte 0x000006C1
_080EABE8: .4byte 0x000006C3
_080EABEC: .4byte 0x000006C4
_080EABF0:
	ldr r1, _080EAC1C @ =gSineTable
	lsls r0, r2, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r1
	movs r6, #0
	ldrsh r1, [r0, r6]
	movs r0, #0xb0
	muls r0, r1, r0
	asrs r0, r0, #8
	adds r0, #0x37
	lsls r0, r0, #0xd
	lsrs r0, r0, #0x10
	str r0, [sp]
	mov r1, sl
	ldrb r0, [r1, #6]
	cmp r0, #0
	bne _080EAC20
	movs r2, #1
	str r2, [sp, #4]
	ldr r3, [sp]
	lsls r0, r3, #0x10
	b _080EAC32
	.align 2, 0
_080EAC1C: .4byte gSineTable
_080EAC20:
	movs r0, #0x1d
	ldr r6, [sp]
	lsls r2, r6, #0x10
	asrs r1, r2, #0x10
	subs r0, r0, r1
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	str r0, [sp, #4]
	adds r0, r2, #0
_080EAC32:
	ldr r2, _080EAD70 @ =gWindowRegBuffer
	ldr r1, [sp, #4]
	lsls r5, r1, #0x10
	asrs r5, r5, #0x10
	asrs r0, r0, #0x10
	mov sb, r0
	adds r1, r5, r0
	lsls r1, r1, #3
	adds r1, #3
	movs r0, #0xff
	ands r1, r0
	lsls r0, r5, #0xb
	ldr r3, _080EAD74 @ =0xFFFFFD00
	adds r0, r0, r3
	orrs r1, r0
	strh r1, [r2, #4]
	ldr r0, _080EAD78 @ =0x000002C5
	ldr r6, [sp, #8]
	subs r4, r6, #1
	lsls r4, r4, #5
	adds r4, r5, r4
	lsls r4, r4, #1
	subs r4, #2
	adds r4, r7, r4
	mov r3, sb
	adds r3, #2
	lsls r3, r3, #1
	adds r1, r4, #0
	adds r2, r3, #0
	str r3, [sp, #0xc]
	bl FillMemory
	ldr r0, _080EAD7C @ =0x000002C6
	adds r6, #6
	lsls r6, r6, #5
	adds r5, r5, r6
	lsls r5, r5, #1
	subs r5, #2
	adds r5, r7, r5
	adds r1, r5, #0
	ldr r3, [sp, #0xc]
	adds r2, r3, #0
	bl FillMemory
	adds r7, r4, #0
	mov r6, sl
	ldrb r0, [r6, #6]
	cmp r0, #0
	beq _080EAC96
	b _080EADA8
_080EAC96:
	movs r1, #0xb2
	lsls r1, r1, #2
	adds r0, r1, #0
	strh r0, [r7]
	adds r1, r7, #0
	adds r1, #0x40
	ldr r2, _080EAD80 @ =0x000002C9
	adds r0, r2, #0
	strh r0, [r1]
	adds r0, r7, #0
	adds r0, #0x80
	movs r3, #0xb3
	lsls r3, r3, #2
	adds r1, r3, #0
	strh r1, [r0]
	adds r0, #0x40
	strh r1, [r0]
	movs r6, #0x80
	lsls r6, r6, #1
	mov r8, r6
	adds r0, r7, r6
	strh r1, [r0]
	movs r5, #0xa0
	lsls r5, r5, #1
	adds r0, r7, r5
	strh r1, [r0]
	adds r6, #0x80
	adds r1, r7, r6
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	movs r4, #0xe0
	lsls r4, r4, #1
	adds r1, r7, r4
	subs r3, #1
	adds r0, r3, #0
	strh r0, [r1]
	ldr r0, _080EAD84 @ =0x000002D2
	adds r1, r7, #2
	movs r2, #0xc
	bl FillMemory
	ldr r0, _080EAD88 @ =0x000002D3
	movs r2, #0xe1
	lsls r2, r2, #1
	adds r1, r7, r2
	movs r2, #0xc
	bl FillMemory
	ldr r3, _080EAD8C @ =0x000002CD
	adds r0, r3, #0
	strh r0, [r7, #0xe]
	adds r1, r7, #0
	adds r1, #0x4e
	ldr r2, _080EAD90 @ =0x000002CE
	adds r0, r2, #0
	strh r0, [r1]
	adds r1, #0x40
	adds r3, #4
	adds r0, r3, #0
	strh r0, [r1]
	adds r1, #0x40
	strh r0, [r1]
	movs r2, #0x87
	lsls r2, r2, #1
	adds r1, r7, r2
	strh r0, [r1]
	movs r3, #0xa7
	lsls r3, r3, #1
	adds r1, r7, r3
	strh r0, [r1]
	movs r0, #0xc7
	lsls r0, r0, #1
	adds r1, r7, r0
	ldr r2, _080EAD94 @ =0x000002CF
	adds r0, r2, #0
	strh r0, [r1]
	adds r3, #0x80
	adds r1, r7, r3
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	mov r3, sb
	lsls r0, r3, #1
	adds r0, #2
	adds r7, r7, r0
	ldr r1, _080EAD98 @ =0x000006C1
	adds r0, r1, #0
	strh r0, [r7]
	adds r1, r7, #0
	adds r1, #0x40
	ldr r2, _080EAD9C @ =0x000006C2
	adds r0, r2, #0
	strh r0, [r1]
	adds r0, r7, #0
	adds r0, #0x80
	ldr r3, _080EADA0 @ =0x000006C7
	adds r1, r3, #0
	strh r1, [r0]
	adds r0, #0x40
	strh r1, [r0]
	add r8, r7
	mov r0, r8
	strh r1, [r0]
	adds r5, r7, r5
	strh r1, [r5]
	adds r6, r7, r6
	ldr r1, _080EADA4 @ =0x000006C3
	b _080EAE7C
	.align 2, 0
_080EAD70: .4byte gWindowRegBuffer
_080EAD74: .4byte 0xFFFFFD00
_080EAD78: .4byte 0x000002C5
_080EAD7C: .4byte 0x000002C6
_080EAD80: .4byte 0x000002C9
_080EAD84: .4byte 0x000002D2
_080EAD88: .4byte 0x000002D3
_080EAD8C: .4byte 0x000002CD
_080EAD90: .4byte 0x000002CE
_080EAD94: .4byte 0x000002CF
_080EAD98: .4byte 0x000006C1
_080EAD9C: .4byte 0x000006C2
_080EADA0: .4byte 0x000006C7
_080EADA4: .4byte 0x000006C3
_080EADA8:
	mov r3, sb
	lsls r2, r3, #1
	subs r2, #0xc
	adds r7, r7, r2
	ldr r6, _080EAEC8 @ =0x000006CD
	adds r0, r6, #0
	strh r0, [r7]
	adds r1, r7, #0
	adds r1, #0x40
	ldr r3, _080EAECC @ =0x000006CE
	adds r0, r3, #0
	strh r0, [r1]
	adds r0, r7, #0
	adds r0, #0x80
	adds r6, #4
	adds r1, r6, #0
	strh r1, [r0]
	adds r0, #0x40
	strh r1, [r0]
	movs r0, #0x80
	lsls r0, r0, #1
	mov r8, r0
	adds r0, r7, r0
	strh r1, [r0]
	movs r5, #0xa0
	lsls r5, r5, #1
	adds r0, r7, r5
	strh r1, [r0]
	movs r6, #0xc0
	lsls r6, r6, #1
	adds r1, r7, r6
	adds r3, #1
	adds r0, r3, #0
	strh r0, [r1]
	movs r4, #0xe0
	lsls r4, r4, #1
	adds r1, r7, r4
	adds r3, #1
	adds r0, r3, #0
	strh r0, [r1]
	subs r7, r7, r2
	ldr r1, _080EAED0 @ =0x000002C1
	adds r0, r1, #0
	strh r0, [r7]
	adds r1, r7, #0
	adds r1, #0x40
	ldr r3, _080EAED4 @ =0x000002C2
	adds r0, r3, #0
	strh r0, [r1]
	adds r0, r7, #0
	adds r0, #0x80
	adds r3, #5
	adds r1, r3, #0
	strh r1, [r0]
	adds r0, #0x40
	strh r1, [r0]
	mov r3, r8
	adds r0, r7, r3
	strh r1, [r0]
	adds r0, r7, r5
	strh r1, [r0]
	adds r1, r7, r6
	ldr r3, _080EAED8 @ =0x000002C3
	adds r0, r3, #0
	strh r0, [r1]
	adds r1, r7, r4
	adds r3, #1
	adds r0, r3, #0
	strh r0, [r1]
	adds r7, r7, r2
	ldr r0, _080EAEDC @ =0x000006D2
	adds r1, r7, #2
	movs r2, #0xc
	bl FillMemory
	ldr r0, _080EAEE0 @ =0x000006D3
	movs r2, #0xe1
	lsls r2, r2, #1
	adds r1, r7, r2
	movs r2, #0xc
	bl FillMemory
	adds r7, #0xe
	movs r3, #0xd9
	lsls r3, r3, #3
	adds r0, r3, #0
	strh r0, [r7]
	adds r1, r7, #0
	adds r1, #0x40
	ldr r2, _080EAEE4 @ =0x000006C9
	adds r0, r2, #0
	strh r0, [r1]
	adds r0, r7, #0
	adds r0, #0x80
	adds r3, #4
	adds r1, r3, #0
	strh r1, [r0]
	adds r0, #0x40
	strh r1, [r0]
	add r8, r7
	mov r0, r8
	strh r1, [r0]
	adds r5, r7, r5
	strh r1, [r5]
	adds r6, r7, r6
	ldr r1, _080EAEE8 @ =0x000006CA
_080EAE7C:
	adds r0, r1, #0
	strh r0, [r6]
	adds r4, r7, r4
	adds r2, #2
	adds r0, r2, #0
	strh r0, [r4]
	mov r0, sl
	bl MsgWin_DrawMugshot
_080EAE8E:
	ldr r1, _080EAEEC @ =gTextPrinter
	movs r3, #0xb3
	lsls r3, r3, #3
	adds r0, r1, r3
	mov r6, sp
	ldrb r6, [r6, #4]
	strb r6, [r0]
	ldr r2, _080EAEF0 @ =0x0000059A
	adds r0, r1, r2
	mov r3, sp
	ldrb r3, [r3]
	strb r3, [r0]
	ldr r6, _080EAEF4 @ =0x00000599
	adds r0, r1, r6
	mov r2, sp
	ldrb r2, [r2, #8]
	strb r2, [r0]
	ldr r3, _080EAEF8 @ =0x0000059B
	adds r1, r1, r3
	movs r0, #6
	strb r0, [r1]
	add sp, #0x10
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080EAEC8: .4byte 0x000006CD
_080EAECC: .4byte 0x000006CE
_080EAED0: .4byte 0x000002C1
_080EAED4: .4byte 0x000002C2
_080EAED8: .4byte 0x000002C3
_080EAEDC: .4byte 0x000006D2
_080EAEE0: .4byte 0x000006D3
_080EAEE4: .4byte 0x000006C9
_080EAEE8: .4byte 0x000006CA
_080EAEEC: .4byte gTextPrinter
_080EAEF0: .4byte 0x0000059A
_080EAEF4: .4byte 0x00000599
_080EAEF8: .4byte 0x0000059B
