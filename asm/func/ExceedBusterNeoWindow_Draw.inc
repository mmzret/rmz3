	push {r4, r5, r6, r7, lr}
	sub sp, #4
	ldr r5, [r0, #8]
	movs r4, #0xa0
	lsls r4, r4, #1
	adds r0, r4, #0
	bl Malloc
	adds r6, r0, #0
	cmp r6, #0
	beq _080C9BD0
	movs r0, #0
	adds r1, r6, #0
	adds r2, r4, #0
	bl FillMemory
	ldr r1, _080C9BD8 @ =gPaletteManager
	ldr r2, _080C9BDC @ =0x0000FFFF
	adds r0, r2, #0
	strh r0, [r1]
	ldr r2, [r5, #0x78]
	ldr r1, [r5, #0x7c]
	adds r3, r2, r1
	adds r0, r2, #0
	adds r0, #0x20
	subs r0, r0, r1
	cmp r3, r0
	bge _080C9BB2
	ldr r0, _080C9BE0 @ =sWindowRightOfs
	mov ip, r0
	movs r7, #0xff
	lsls r0, r3, #1
	adds r4, r0, r6
_080C9B8E:
	subs r0, r3, r2
	str r0, [sp]
	ldr r1, [r5, #0x74]
	ldr r0, [sp]
	add r0, ip
	ldrb r0, [r0]
	adds r0, r0, r1
	ands r0, r7
	strh r0, [r4]
	adds r4, #2
	adds r3, #1
	ldr r2, [r5, #0x78]
	adds r0, r2, #0
	adds r0, #0x20
	ldr r1, [r5, #0x7c]
	subs r0, r0, r1
	cmp r3, r0
	blt _080C9B8E
_080C9BB2:
	ldr r2, _080C9BE4 @ =gIntrManager
	movs r1, #0xba
	lsls r1, r1, #1
	adds r0, r2, r1
	str r6, [r0]
	movs r0, #0xbc
	lsls r0, r0, #1
	adds r1, r2, r0
	ldr r0, _080C9BE8 @ =0x04000042
	str r0, [r1]
	movs r0, #0xbe
	lsls r0, r0, #1
	adds r1, r2, r0
	ldr r0, _080C9BEC @ =0xA2600001
	str r0, [r1]
_080C9BD0:
	add sp, #4
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080C9BD8: .4byte gPaletteManager
_080C9BDC: .4byte 0x0000FFFF
_080C9BE0: .4byte sWindowRightOfs
_080C9BE4: .4byte gIntrManager
_080C9BE8: .4byte 0x04000042
_080C9BEC: .4byte 0xA2600001
