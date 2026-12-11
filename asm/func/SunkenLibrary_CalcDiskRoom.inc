	push {r4, r5, r6, r7, lr}
	ldr r0, _0801F82C @ =gStageRun+404
	movs r3, #0x17
	adds r0, #0x17
_0801F7B4:
	strb r3, [r0]
	subs r0, #1
	subs r3, #1
	cmp r3, #0
	bge _0801F7B4
	ldr r5, _0801F830 @ =0x0202FFF0
	adds r4, r5, #4
	movs r3, #0x1f
	ldr r7, _0801F834 @ =0x000343FD
	ldr r6, _0801F838 @ =0x00269EC3
_0801F7C8:
	ldr r0, [r5]
	muls r0, r7, r0
	adds r0, r0, r6
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r5]
	lsrs r0, r0, #0x11
	movs r1, #7
	ands r0, r1
	adds r0, r0, r4
	ldrb r2, [r0]
	ldrb r1, [r4]
	strb r1, [r0]
	strb r2, [r4]
	subs r3, #1
	cmp r3, #0
	bge _0801F7C8
	ldr r6, _0801F83C @ =gStageRun
	movs r0, #0xc8
	lsls r0, r0, #1
	adds r5, r6, r0
	movs r1, #0xce
	lsls r1, r1, #1
	adds r4, r6, r1
	movs r3, #0x1f
	ldr r7, _0801F834 @ =0x000343FD
_0801F7FC:
	ldr r0, [r5]
	muls r0, r7, r0
	ldr r1, _0801F838 @ =0x00269EC3
	adds r0, r0, r1
	lsls r0, r0, #1
	lsrs r1, r0, #1
	str r1, [r5]
	lsrs r0, r0, #0x11
	movs r1, #0xf
	ands r0, r1
	adds r0, r6, r0
	movs r1, #0xce
	lsls r1, r1, #1
	adds r0, r0, r1
	ldrb r2, [r0]
	ldrb r1, [r4]
	strb r1, [r0]
	strb r2, [r4]
	subs r3, #1
	cmp r3, #0
	bge _0801F7FC
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_0801F82C: .4byte gStageRun+404
_0801F830: .4byte gStageRun+400
_0801F834: .4byte 0x000343FD
_0801F838: .4byte 0x00269EC3
_0801F83C: .4byte gStageRun
