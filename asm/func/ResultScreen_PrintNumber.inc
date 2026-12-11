	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x10
	mov sb, r0
	lsls r1, r1, #0x18
	lsrs r1, r1, #0x18
	str r1, [sp]
	lsls r2, r2, #0x18
	lsrs r2, r2, #0x18
	str r2, [sp, #4]
	mov r6, sb
	cmp r6, #0
	bge _08024A96
	rsbs r6, r6, #0
_08024A96:
	movs r1, #1
	movs r4, #0xa
	cmp r6, #0xa
	blo _08024AAE
_08024A9E:
	adds r0, r1, #1
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	lsls r0, r4, #2
	adds r0, r0, r4
	lsls r4, r0, #1
	cmp r6, r4
	bhs _08024A9E
_08024AAE:
	mov r0, sb
	cmp r0, #0
	bge _08024ABC
	adds r0, r1, #1
	lsls r0, r0, #0x10
	lsrs r4, r0, #0x10
	b _08024ABE
_08024ABC:
	adds r4, r1, #0
_08024ABE:
	lsls r5, r4, #1
	adds r0, r5, #0
	bl Malloc
	mov r8, r0
	cmp r0, #0
	beq _08024B38
	mov sl, r5
	mov r1, sb
	lsrs r7, r1, #0x1f
	ldr r2, [sp]
	subs r2, r2, r4
	str r2, [sp, #0xc]
	ldr r0, [sp, #4]
	lsls r0, r0, #5
	str r0, [sp, #8]
	cmp r4, r7
	bls _08024B0A
	mov r0, sl
	subs r0, #2
	mov r1, r8
	adds r5, r0, r1
_08024AEA:
	adds r0, r6, #0
	movs r1, #0xa
	bl __umodsi3
	ldr r2, _08024B48 @ =0x00005167
	adds r0, r0, r2
	strh r0, [r5]
	subs r5, #2
	subs r4, #1
	adds r0, r6, #0
	movs r1, #0xa
	bl __udivsi3
	adds r6, r0, #0
	cmp r4, r7
	bhi _08024AEA
_08024B0A:
	mov r0, sb
	cmp r0, #0
	bge _08024B18
	ldr r1, _08024B4C @ =0x00005174
	adds r0, r1, #0
	mov r2, r8
	strh r0, [r2]
_08024B18:
	ldr r1, _08024B50 @ =gVideoRegBuffer+6
	ldrh r0, [r1]
	movs r1, #0xf8
	lsls r1, r1, #5
	ands r1, r0
	lsls r1, r1, #3
	ldr r0, [sp, #8]
	adds r0, #1
	ldr r2, [sp, #0xc]
	adds r0, r2, r0
	lsls r0, r0, #1
	adds r1, r1, r0
	mov r0, r8
	mov r2, sl
	bl RequestBgMapTransfer
_08024B38:
	add sp, #0x10
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08024B48: .4byte 0x00005167
_08024B4C: .4byte 0x00005174
_08024B50: .4byte gVideoRegBuffer+6
