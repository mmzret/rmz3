	push {r4, r5, r6, lr}
	adds r5, r0, #0
	ldr r1, _080DCE60 @ =gSolidFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r4, #1
	str r4, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #4]
	str r0, [r5, #0x14]
	adds r0, r5, #0
	bl Entity_InitSprite
	ldrb r1, [r5, #0xa]
	movs r0, #1
	orrs r0, r1
	movs r1, #2
	orrs r0, r1
	strb r0, [r5, #0xa]
	movs r1, #0xda
	lsls r1, r1, #8
	adds r0, r5, #0
	bl Entity_SetMotion
	adds r2, r5, #0
	adds r2, #0x49
	ldrb r0, [r2]
	movs r1, #0xc
	orrs r0, r1
	strb r0, [r2]
	adds r1, r5, #0
	adds r1, #0x25
	movs r0, #0x1d
	strb r0, [r1]
	adds r6, r5, #0
	adds r6, #0xb4
	ldr r0, [r5, #0x54]
	str r0, [r6]
	ldrb r1, [r5, #0xa]
	movs r0, #0x10
	orrs r0, r1
	strb r0, [r5, #0xa]
	adds r0, r5, #0
	adds r0, #0x4c
	strb r4, [r0]
	adds r3, r5, #0
	adds r3, #0x4a
	movs r1, #0x10
	ldrb r2, [r3]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
	ldrb r0, [r5, #0xa]
	ands r1, r0
	lsls r1, r1, #0x18
	lsrs r4, r1, #0x18
	cmp r4, #0
	beq _080DCE78
	ldr r0, _080DCE64 @ =gStageRun+232
	ldr r0, [r0, #0x38]
	ldr r1, _080DCE68 @ =0xFFFF7800
	adds r0, r0, r1
	str r0, [r5, #0x54]
	adds r3, #0x6e
	ldr r2, _080DCE6C @ =gRng
	ldr r1, [r2]
	ldr r0, _080DCE70 @ =0x000343FD
	muls r0, r1, r0
	ldr r1, _080DCE74 @ =0x00269EC3
	adds r0, r0, r1
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r2]
	lsrs r0, r0, #0x11
	movs r1, #0x3f
	ands r0, r1
	lsls r0, r0, #8
	movs r1, #0x80
	lsls r1, r1, #6
	adds r0, r0, r1
	ldr r1, [r6]
	adds r1, r1, r0
	str r1, [r3]
	movs r0, #0
	str r0, [r5, #0x5c]
	b _080DCEAE
	.align 2, 0
_080DCE60: .4byte gSolidFnTable
_080DCE64: .4byte gStageRun+232
_080DCE68: .4byte 0xFFFF7800
_080DCE6C: .4byte gRng
_080DCE70: .4byte 0x000343FD
_080DCE74: .4byte 0x00269EC3
_080DCE78:
	ldr r0, _080DCEC0 @ =gStageRun+232
	ldr r0, [r0, #0x38]
	ldr r1, _080DCEC4 @ =0x000087FF
	adds r0, r0, r1
	str r0, [r5, #0x54]
	adds r3, r5, #0
	adds r3, #0xb8
	ldr r2, _080DCEC8 @ =gRng
	ldr r1, [r2]
	ldr r0, _080DCECC @ =0x000343FD
	muls r0, r1, r0
	ldr r1, _080DCED0 @ =0x00269EC3
	adds r0, r0, r1
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r2]
	lsrs r0, r0, #0x11
	movs r1, #0x3f
	ands r0, r1
	lsls r0, r0, #8
	movs r1, #0x80
	lsls r1, r1, #6
	adds r0, r0, r1
	ldr r1, [r6]
	subs r1, r1, r0
	str r1, [r3]
	str r4, [r5, #0x5c]
_080DCEAE:
	movs r0, #0
	strb r0, [r5, #0x12]
	adds r0, r5, #0
	bl Seagulls_Update
	pop {r4, r5, r6}
	pop {r0}
	bx r0
	.align 2, 0
_080DCEC0: .4byte gStageRun+232
_080DCEC4: .4byte 0x000087FF
_080DCEC8: .4byte gRng
_080DCECC: .4byte 0x000343FD
_080DCED0: .4byte 0x00269EC3
