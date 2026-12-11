	push {r4, r5, r6, r7, lr}
	movs r1, #0xa2
	lsls r1, r1, #1
	adds r0, r0, r1
	ldr r2, [r0]
	movs r0, #8
	ands r0, r2
	cmp r0, #0
	bne _08022054
	b _08022170
_08022054:
	movs r0, #1
	ands r0, r2
	cmp r0, #0
	beq _0802207C
	ldr r1, _08022078 @ =gSineTable
	lsrs r0, r2, #0x10
	adds r0, #0x40
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r1
	movs r2, #0
	ldrsh r1, [r0, r2]
	movs r0, #0x80
	lsls r0, r0, #1
	subs r0, r0, r1
	asrs r4, r0, #2
	b _0802208E
	.align 2, 0
_08022078: .4byte gSineTable
_0802207C:
	ldr r0, _080220B0 @ =gSineTable
	lsrs r1, r2, #0x10
	adds r1, #0x40
	lsls r1, r1, #0x18
	lsrs r1, r1, #0x17
	adds r1, r1, r0
	ldrh r0, [r1]
	lsls r0, r0, #0x10
	asrs r4, r0, #0x12
_0802208E:
	ldr r3, _080220B4 @ =gWindowRegBuffer
	ldrh r1, [r3]
	movs r2, #0x80
	lsls r2, r2, #6
	adds r0, r2, #0
	movs r2, #0
	orrs r0, r1
	strh r0, [r3]
	strb r2, [r3, #0xc]
	movs r0, #0xa0
	strh r0, [r3, #8]
	cmp r4, #0
	bne _080220B8
	movs r0, #0xf0
	strh r0, [r3, #4]
	b _08022170
	.align 2, 0
_080220B0: .4byte gSineTable
_080220B4: .4byte gWindowRegBuffer
_080220B8:
	movs r0, #0xa0
	lsls r0, r0, #1
	bl Malloc
	adds r5, r0, #0
	cmp r5, #0
	beq _08022170
	ldr r2, _080220FC @ =gIntrManager
	movs r1, #0xda
	lsls r1, r1, #1
	adds r0, r2, r1
	str r5, [r0]
	movs r0, #0xdc
	lsls r0, r0, #1
	adds r1, r2, r0
	ldr r0, _08022100 @ =0x04000040
	str r0, [r1]
	movs r0, #0xde
	lsls r0, r0, #1
	adds r1, r2, r0
	ldr r0, _08022104 @ =0xA2600001
	str r0, [r1]
	movs r3, #0
	adds r6, r4, #0
	adds r6, #0x32
	movs r0, #0x50
	subs r0, r0, r4
	adds r2, r5, #0
	lsls r1, r0, #1
	adds r1, r1, r0
_080220F4:
	cmp r3, r6
	bge _08022108
	movs r0, #0
	b _08022122
	.align 2, 0
_080220FC: .4byte gIntrManager
_08022100: .4byte 0x04000040
_08022104: .4byte 0xA2600001
_08022108:
	adds r0, r4, #0
	adds r0, #0x6e
	cmp r3, r0
	bge _08022120
	asrs r0, r1, #1
	adds r0, #0x78
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0xf0
	bls _08022122
	movs r0, #0
	b _08022122
_08022120:
	movs r0, #0xf0
_08022122:
	strh r0, [r2]
	adds r2, #2
	subs r1, #3
	adds r3, #1
	cmp r3, #0x9f
	ble _080220F4
	movs r3, #0
	movs r0, #0x32
	subs r7, r0, r4
	movs r0, #0x6e
	subs r6, r0, r4
	adds r2, r5, #0
_0802213A:
	cmp r3, r7
	bge _08022142
	movs r0, #0xf0
	b _08022166
_08022142:
	cmp r3, r6
	bge _08022168
	adds r1, r4, #0
	adds r1, #0x50
	subs r1, r1, r3
	lsls r0, r1, #1
	adds r0, r0, r1
	asrs r0, r0, #1
	adds r0, #0x78
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	cmp r0, #0xf0
	bls _0802215E
	movs r0, #0xf0
_0802215E:
	lsls r0, r0, #0x10
	asrs r0, r0, #8
	ldrh r1, [r2]
	orrs r0, r1
_08022166:
	strh r0, [r2]
_08022168:
	adds r2, #2
	adds r3, #1
	cmp r3, #0x9f
	ble _0802213A
_08022170:
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
