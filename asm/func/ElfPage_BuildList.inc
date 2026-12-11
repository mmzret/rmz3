	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0xc
	mov sl, r0
	ldr r2, _080F7140 @ =0x00000DFC
	add r2, sl
	ldrb r1, [r2, #0xf]
	movs r0, #2
	rsbs r0, r0, #0
	ands r0, r1
	movs r1, #3
	rsbs r1, r1, #0
	ands r0, r1
	strb r0, [r2, #0xf]
	movs r6, #0
	ldr r4, _080F7144 @ =gElfTabFirstIDs
	movs r3, #0xff
_080F7100:
	adds r0, r2, r6
	ldrb r1, [r0]
	orrs r1, r3
	strb r1, [r0]
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #5
	bls _080F7100
	ldr r2, _080F7140 @ =0x00000DFC
	add r2, sl
	ldrb r0, [r2, #6]
	ldrb r1, [r2, #9]
	subs r0, r0, r1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov r8, r0
	ldrb r0, [r2, #8]
	adds r0, r0, r4
	ldrb r0, [r0]
	mov sb, r0
	movs r0, #0
	mov ip, r0
	ldrb r0, [r2, #7]
	cmp r0, #4
	bls _080F7136
	b _080F7402
_080F7136:
	lsls r0, r0, #2
	ldr r1, _080F7148 @ =_080F714C
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080F7140: .4byte 0x00000DFC
_080F7144: .4byte gElfTabFirstIDs
_080F7148: .4byte _080F714C
_080F714C: @ jump table
	.4byte _080F7160 @ case 0
	.4byte _080F7160 @ case 1
	.4byte _080F7214 @ case 2
	.4byte _080F72D0 @ case 3
	.4byte _080F738C @ case 4
_080F7160:
	movs r6, #0
	ldr r1, _080F71D8 @ =gElfTabCounts
	ldr r2, _080F71DC @ =0x00000DFC
	add r2, sl
	ldrb r0, [r2, #8]
	adds r0, r0, r1
	ldrb r0, [r0]
	cmp r6, r0
	blo _080F7174
	b _080F7402
_080F7174:
	ldr r0, _080F71E0 @ =gElfFlags
	ldr r0, [r0]
	str r0, [sp]
	adds r3, r2, #0
_080F717C:
	mov r1, sb
	adds r4, r6, r1
	ldr r2, [sp]
	adds r5, r2, r4
	ldrb r2, [r5]
	movs r0, #1
	ands r0, r2
	cmp r0, #0
	beq _080F71FA
	movs r7, #2
	movs r0, #2
	ands r0, r2
	cmp r0, #0
	bne _080F71FA
	ldr r0, _080F71E4 @ =gElfBreedInfo
	lsls r1, r4, #2
	adds r1, r1, r0
	ldrb r1, [r1]
	lsls r0, r1, #0x19
	cmp r0, #0
	blt _080F71B6
	lsls r0, r1, #0x1a
	lsrs r0, r0, #0x1d
	cmp r0, #1
	bne _080F71FA
	movs r0, #4
	ands r0, r2
	cmp r0, #0
	beq _080F71FA
_080F71B6:
	lsls r1, r1, #0x1d
	lsrs r1, r1, #0x1d
	ldr r0, [r5]
	lsls r0, r0, #0x1b
	lsrs r0, r0, #0x1e
	cmp r1, r0
	bne _080F71FA
	cmp r8, ip
	bhi _080F71E8
	mov r1, ip
	mov r2, r8
	subs r0, r1, r2
	cmp r0, #5
	bgt _080F729C
	adds r0, r3, r0
	strb r4, [r0]
	b _080F71F0
	.align 2, 0
_080F71D8: .4byte gElfTabCounts
_080F71DC: .4byte 0x00000DFC
_080F71E0: .4byte gElfFlags
_080F71E4: .4byte gElfBreedInfo
_080F71E8:
	ldrb r0, [r3, #0xf]
	movs r7, #1
	orrs r0, r7
	strb r0, [r3, #0xf]
_080F71F0:
	mov r0, ip
	adds r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov ip, r0
_080F71FA:
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldrb r0, [r3, #8]
	ldr r1, _080F7210 @ =gElfTabCounts
	adds r0, r0, r1
	ldrb r0, [r0]
	cmp r6, r0
	blo _080F717C
	b _080F7402
	.align 2, 0
_080F7210: .4byte gElfTabCounts
_080F7214:
	movs r6, #0
	ldr r1, _080F728C @ =gElfTabCounts
	ldr r2, _080F7290 @ =0x00000DFC
	add r2, sl
	ldrb r0, [r2, #8]
	adds r0, r0, r1
	ldrb r0, [r0]
	cmp r6, r0
	blo _080F7228
	b _080F7402
_080F7228:
	ldr r0, _080F7294 @ =gElfFlags
	ldr r0, [r0]
	str r0, [sp, #4]
	adds r3, r2, #0
_080F7230:
	mov r2, sb
	adds r4, r6, r2
	ldr r7, [sp, #4]
	adds r5, r7, r4
	ldrb r2, [r5]
	movs r0, #1
	ands r0, r2
	cmp r0, #0
	beq _080F72B6
	movs r7, #2
	movs r0, #2
	ands r0, r2
	cmp r0, #0
	bne _080F72B6
	ldr r0, _080F7298 @ =gElfBreedInfo
	lsls r1, r4, #2
	adds r1, r1, r0
	ldrb r1, [r1]
	lsls r0, r1, #0x19
	cmp r0, #0
	blt _080F72B6
	lsls r0, r1, #0x1a
	lsrs r0, r0, #0x1d
	cmp r0, #1
	bne _080F726A
	movs r0, #4
	ands r0, r2
	cmp r0, #0
	bne _080F72B6
_080F726A:
	lsls r1, r1, #0x1d
	lsrs r1, r1, #0x1d
	ldr r0, [r5]
	lsls r0, r0, #0x1b
	lsrs r0, r0, #0x1e
	cmp r1, r0
	bne _080F72B6
	cmp r8, ip
	bhi _080F72A4
	mov r1, ip
	mov r2, r8
	subs r0, r1, r2
	cmp r0, #5
	bgt _080F729C
	adds r0, r3, r0
	strb r4, [r0]
	b _080F72AC
	.align 2, 0
_080F728C: .4byte gElfTabCounts
_080F7290: .4byte 0x00000DFC
_080F7294: .4byte gElfFlags
_080F7298: .4byte gElfBreedInfo
_080F729C:
	ldrb r0, [r3, #0xf]
	orrs r0, r7
	strb r0, [r3, #0xf]
	b _080F7402
_080F72A4:
	ldrb r0, [r3, #0xf]
	movs r7, #1
	orrs r0, r7
	strb r0, [r3, #0xf]
_080F72AC:
	mov r0, ip
	adds r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov ip, r0
_080F72B6:
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldrb r0, [r3, #8]
	ldr r1, _080F72CC @ =gElfTabCounts
	adds r0, r0, r1
	ldrb r0, [r0]
	cmp r6, r0
	blo _080F7230
	b _080F7402
	.align 2, 0
_080F72CC: .4byte gElfTabCounts
_080F72D0:
	movs r6, #0
	ldr r1, _080F7348 @ =gElfTabCounts
	ldr r2, _080F734C @ =0x00000DFC
	add r2, sl
	ldrb r0, [r2, #8]
	adds r0, r0, r1
	ldrb r0, [r0]
	cmp r6, r0
	blo _080F72E4
	b _080F7402
_080F72E4:
	ldr r0, _080F7350 @ =gElfFlags
	ldr r0, [r0]
	str r0, [sp, #8]
	adds r5, r2, #0
_080F72EC:
	mov r2, sb
	adds r1, r6, r2
	ldr r7, [sp, #8]
	adds r3, r7, r1
	ldrb r4, [r3]
	movs r0, #1
	ands r0, r4
	adds r7, r1, #0
	cmp r0, #0
	beq _080F7374
	movs r0, #2
	ands r0, r4
	cmp r0, #0
	bne _080F7374
	ldr r1, _080F7354 @ =gElfBreedInfo
	lsls r0, r7, #2
	adds r0, r0, r1
	ldrb r2, [r0]
	lsls r1, r2, #0x1d
	ldr r0, [r3]
	lsls r0, r0, #0x1b
	lsrs r1, r1, #0x1d
	lsrs r0, r0, #0x1e
	cmp r1, r0
	bne _080F7332
	lsls r1, r2, #0x1a
	lsrs r0, r1, #0x1d
	cmp r0, #1
	beq _080F7332
	cmp r0, #2
	bne _080F7374
	movs r0, #4
	ands r0, r4
	cmp r0, #0
	bne _080F7374
_080F7332:
	cmp r8, ip
	bhi _080F7362
	mov r1, ip
	mov r2, r8
	subs r0, r1, r2
	cmp r0, #5
	bgt _080F7358
	adds r0, r5, r0
	strb r7, [r0]
	b _080F736A
	.align 2, 0
_080F7348: .4byte gElfTabCounts
_080F734C: .4byte 0x00000DFC
_080F7350: .4byte gElfFlags
_080F7354: .4byte gElfBreedInfo
_080F7358:
	ldrb r1, [r5, #0xf]
	movs r0, #2
	orrs r0, r1
	strb r0, [r5, #0xf]
	b _080F7402
_080F7362:
	ldrb r1, [r5, #0xf]
	movs r0, #1
	orrs r0, r1
	strb r0, [r5, #0xf]
_080F736A:
	mov r0, ip
	adds r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov ip, r0
_080F7374:
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldrb r0, [r5, #8]
	ldr r7, _080F7388 @ =gElfTabCounts
	adds r0, r0, r7
	ldrb r0, [r0]
	cmp r6, r0
	blo _080F72EC
	b _080F7402
	.align 2, 0
_080F7388: .4byte gElfTabCounts
_080F738C:
	movs r6, #0
	ldr r1, _080F73C8 @ =gElfTabCounts
	ldr r2, _080F73CC @ =0x00000DFC
	add r2, sl
	ldrb r0, [r2, #8]
	adds r0, r0, r1
	ldrb r0, [r0]
	cmp r6, r0
	bhs _080F7402
	ldr r0, _080F73D0 @ =gElfFlags
	ldr r5, [r0]
	adds r4, r2, #0
_080F73A4:
	mov r0, sb
	adds r3, r6, r0
	adds r0, r5, r3
	ldrb r1, [r0]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	beq _080F73F0
	cmp r8, ip
	bhi _080F73DE
	mov r1, ip
	mov r7, r8
	subs r0, r1, r7
	cmp r0, #5
	bgt _080F73D4
	adds r0, r2, r0
	strb r3, [r0]
	b _080F73E6
	.align 2, 0
_080F73C8: .4byte gElfTabCounts
_080F73CC: .4byte 0x00000DFC
_080F73D0: .4byte gElfFlags
_080F73D4:
	ldrb r0, [r2, #0xf]
	movs r1, #2
	orrs r0, r1
	strb r0, [r2, #0xf]
	b _080F7402
_080F73DE:
	ldrb r0, [r2, #0xf]
	movs r1, #1
	orrs r0, r1
	strb r0, [r2, #0xf]
_080F73E6:
	mov r0, ip
	adds r0, #1
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	mov ip, r0
_080F73F0:
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldrb r0, [r4, #8]
	ldr r7, _080F7454 @ =gElfTabCounts
	adds r0, r0, r7
	ldrb r0, [r0]
	cmp r6, r0
	blo _080F73A4
_080F7402:
	mov r1, ip
	mov r2, r8
	subs r0, r1, r2
	cmp r0, #5
	bgt _080F7426
	ldr r2, _080F7458 @ =0x00000DFC
	add r2, sl
	ldrb r1, [r2, #0xf]
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	beq _080F7426
	ldrb r0, [r2, #6]
	subs r0, #1
	strb r0, [r2, #6]
	mov r0, sl
	bl ElfPage_BuildList
_080F7426:
	ldr r2, _080F7458 @ =0x00000DFC
	add r2, sl
	ldrb r1, [r2, #9]
	adds r0, r2, r1
	ldrb r0, [r0]
	cmp r0, #0xff
	bne _080F7444
	cmp r1, #0
	beq _080F7444
	ldrb r0, [r2, #6]
	subs r0, #1
	strb r0, [r2, #6]
	ldrb r0, [r2, #9]
	subs r0, #1
	strb r0, [r2, #9]
_080F7444:
	add sp, #0xc
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080F7454: .4byte gElfTabCounts
_080F7458: .4byte 0x00000DFC
