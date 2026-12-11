	push {r4, r5, r6, r7, lr}
	adds r5, r0, #0
	ldrb r0, [r5, #0xd]
	cmp r0, #5
	bls _080C6064
	b _080C63BC
_080C6064:
	lsls r0, r0, #2
	ldr r1, _080C6070 @ =_080C6074
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080C6070: .4byte _080C6074
_080C6074: @ jump table
	.4byte _080C608C @ case 0
	.4byte _080C614E @ case 1
	.4byte _080C62C0 @ case 2
	.4byte _080C6304 @ case 3
	.4byte _080C6328 @ case 4
	.4byte _080C635E @ case 5
_080C608C:
	ldrb r1, [r5, #0xa]
	movs r0, #1
	orrs r0, r1
	movs r1, #2
	orrs r0, r1
	strb r0, [r5, #0xa]
	adds r0, r5, #0
	bl Entity_InitAffineSprite2
	adds r3, r5, #0
	adds r3, #0x45
	ldrb r1, [r3]
	movs r2, #0xd
	rsbs r2, r2, #0
	adds r0, r2, #0
	ands r0, r1
	movs r1, #4
	orrs r0, r1
	strb r0, [r3]
	adds r1, r5, #0
	adds r1, #0x49
	ldrb r0, [r1]
	ands r2, r0
	strb r2, [r1]
	adds r0, r5, #0
	adds r0, #0x25
	movs r1, #1
	strb r1, [r0]
	ldr r0, _080C60E4 @ =gScore
	ldr r2, [r0]
	ldr r0, _080C60E8 @ =sMissionStageIDs
	ldrb r3, [r5, #0x11]
	adds r0, r3, r0
	ldrb r0, [r0]
	lsls r1, r0
	ldr r0, [r2, #0x14]
	ands r0, r1
	cmp r0, #0
	beq _080C60EC
	movs r1, #0xcf
	lsls r1, r1, #8
	str r1, [r5, #0x5c]
	b _080C6118
	.align 2, 0
_080C60E4: .4byte gScore
_080C60E8: .4byte sMissionStageIDs
_080C60EC:
	adds r0, r3, #0
	cmp r0, #3
	bhi _080C6100
	adds r0, r5, #0
	adds r0, #0x22
	strb r3, [r0]
	ldrb r1, [r5, #0x11]
	movs r0, #0xcd
	lsls r0, r0, #8
	b _080C6110
_080C6100:
	cmp r0, #7
	bhi _080C6124
	subs r0, r3, #4
	adds r1, r5, #0
	adds r1, #0x22
	strb r0, [r1]
	ldrb r1, [r5, #0x11]
	ldr r0, _080C6120 @ =0x0000CDFC
_080C6110:
	adds r1, r1, r0
	str r1, [r5, #0x5c]
	lsls r1, r1, #0x10
	lsrs r1, r1, #0x10
_080C6118:
	adds r0, r5, #0
	bl Entity_SetMotion
	b _080C6140
	.align 2, 0
_080C6120: .4byte 0x0000CDFC
_080C6124:
	adds r0, r3, #0
	subs r0, #8
	adds r1, r5, #0
	adds r1, #0x22
	strb r0, [r1]
	ldrb r1, [r5, #0x11]
	ldr r0, _080C6184 @ =0x0000CFF8
	adds r1, r1, r0
	str r1, [r5, #0x5c]
	lsls r1, r1, #0x10
	lsrs r1, r1, #0x10
	adds r0, r5, #0
	bl Entity_SetMotion
_080C6140:
	movs r1, #0
	movs r0, #0x1f
	strb r0, [r5, #0x12]
	strb r1, [r5, #0x13]
	ldrb r0, [r5, #0xd]
	adds r0, #1
	strb r0, [r5, #0xd]
_080C614E:
	adds r0, r5, #0
	bl Entity_UpdateMotion
	ldrb r0, [r5, #0x11]
	cmp r0, #3
	bhi _080C6194
	ldr r2, _080C6188 @ =sMissionLocation
	adds r3, r0, #0
	lsls r0, r3, #3
	adds r0, r0, r2
	ldrb r1, [r5, #0x12]
	ldr r0, [r0]
	muls r0, r1, r0
	ldr r6, _080C618C @ =gStageRun+232
	adds r7, r2, #0
	adds r4, r1, #0
	cmp r0, #0
	bge _080C6174
	adds r0, #0x1f
_080C6174:
	asrs r0, r0, #5
	ldr r1, _080C6190 @ =0xFFFF8800
	adds r0, r0, r1
	ldr r1, [r6, #0x38]
	adds r2, r1, r0
	lsls r0, r3, #4
	subs r0, r0, r3
	b _080C6248
	.align 2, 0
_080C6184: .4byte 0x0000CFF8
_080C6188: .4byte sMissionLocation
_080C618C: .4byte gStageRun+232
_080C6190: .4byte 0xFFFF8800
_080C6194:
	cmp r0, #6
	bhi _080C61D8
	ldr r2, _080C61CC @ =sMissionLocation
	ldrb r3, [r5, #0x11]
	lsls r0, r3, #3
	adds r0, r0, r2
	ldrb r1, [r5, #0x12]
	ldr r0, [r0]
	muls r0, r1, r0
	ldr r6, _080C61D0 @ =gStageRun+232
	adds r7, r2, #0
	adds r4, r1, #0
	cmp r0, #0
	bge _080C61B2
	adds r0, #0x1f
_080C61B2:
	asrs r0, r0, #5
	ldr r1, _080C61D4 @ =0xFFFF8800
	adds r0, r0, r1
	ldr r1, [r6, #0x38]
	adds r2, r1, r0
	subs r1, r3, #4
	lsls r0, r1, #4
	subs r0, r0, r1
	lsls r0, r0, #0xa
	movs r1, #0xf0
	lsls r1, r1, #6
	b _080C624E
	.align 2, 0
_080C61CC: .4byte sMissionLocation
_080C61D0: .4byte gStageRun+232
_080C61D4: .4byte 0xFFFF8800
_080C61D8:
	cmp r0, #7
	bne _080C621C
	ldr r2, _080C6210 @ =sMissionLocation
	ldrb r0, [r5, #0x11]
	lsls r0, r0, #3
	adds r0, r0, r2
	ldrb r1, [r5, #0x12]
	ldr r0, [r0]
	muls r0, r1, r0
	ldr r6, _080C6214 @ =gStageRun+232
	adds r7, r2, #0
	adds r4, r1, #0
	cmp r0, #0
	bge _080C61F6
	adds r0, #0x1f
_080C61F6:
	asrs r0, r0, #5
	ldr r1, _080C6218 @ =0xFFFF8800
	adds r0, r0, r1
	ldr r2, [r6, #0x38]
	adds r2, r2, r0
	movs r1, #0x20
	subs r1, r1, r4
	lsls r0, r1, #4
	subs r0, r0, r1
	lsls r0, r0, #6
	adds r2, r2, r0
	str r2, [r5, #0x54]
	b _080C6262
	.align 2, 0
_080C6210: .4byte sMissionLocation
_080C6214: .4byte gStageRun+232
_080C6218: .4byte 0xFFFF8800
_080C621C:
	ldr r2, _080C62B0 @ =sMissionLocation
	ldrb r3, [r5, #0x11]
	lsls r0, r3, #3
	adds r0, r0, r2
	ldrb r1, [r5, #0x12]
	ldr r0, [r0]
	muls r0, r1, r0
	ldr r6, _080C62B4 @ =gStageRun+232
	adds r7, r2, #0
	adds r4, r1, #0
	cmp r0, #0
	bge _080C6236
	adds r0, #0x1f
_080C6236:
	asrs r0, r0, #5
	ldr r1, _080C62B8 @ =0xFFFF8800
	adds r0, r0, r1
	ldr r1, [r6, #0x38]
	adds r2, r1, r0
	adds r1, r3, #0
	subs r1, #8
	lsls r0, r1, #4
	subs r0, r0, r1
_080C6248:
	lsls r0, r0, #0xa
	movs r1, #0xf0
	lsls r1, r1, #5
_080C624E:
	adds r0, r0, r1
	movs r1, #0x20
	subs r1, r1, r4
	muls r0, r1, r0
	cmp r0, #0
	bge _080C625C
	adds r0, #0x1f
_080C625C:
	asrs r0, r0, #5
	adds r0, r2, r0
	str r0, [r5, #0x54]
_080C6262:
	ldrb r0, [r5, #0x11]
	lsls r0, r0, #3
	adds r1, r7, #4
	adds r0, r0, r1
	ldr r0, [r0]
	muls r0, r4, r0
	cmp r0, #0
	bge _080C6274
	adds r0, #0x1f
_080C6274:
	asrs r0, r0, #5
	ldr r1, _080C62BC @ =0xFFFFB000
	adds r0, r0, r1
	ldr r2, [r6, #0x3c]
	adds r2, r2, r0
	movs r1, #0x20
	subs r1, r1, r4
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #6
	adds r2, r2, r0
	str r2, [r5, #0x58]
	movs r2, #0x20
	subs r0, r2, r4
	lsls r0, r0, #3
	adds r1, r5, #0
	adds r1, #0x50
	strh r0, [r1]
	ldrb r0, [r5, #0x12]
	subs r2, r2, r0
	lsls r2, r2, #3
	adds r0, r5, #0
	adds r0, #0x52
	strh r2, [r0]
	ldrb r0, [r5, #0x12]
	cmp r0, #0
	beq _080C6316
	subs r0, #1
	strb r0, [r5, #0x12]
	b _080C63BC
	.align 2, 0
_080C62B0: .4byte sMissionLocation
_080C62B4: .4byte gStageRun+232
_080C62B8: .4byte 0xFFFF8800
_080C62BC: .4byte 0xFFFFB000
_080C62C0:
	adds r0, r5, #0
	bl Entity_InitSprite
	adds r2, r5, #0
	adds r2, #0x49
	ldrb r1, [r2]
	movs r0, #0xd
	rsbs r0, r0, #0
	ands r0, r1
	strb r0, [r2]
	ldr r1, [r5, #0x5c]
	lsls r1, r1, #0x10
	lsrs r1, r1, #0x10
	adds r0, r5, #0
	bl Entity_SetMotion
	ldr r0, _080C6320 @ =gScore
	ldr r2, [r0]
	ldr r1, _080C6324 @ =sMissionStageIDs
	ldrb r0, [r5, #0x11]
	adds r0, r0, r1
	movs r1, #1
	ldrb r0, [r0]
	lsls r1, r0
	ldr r0, [r2, #0x14]
	ands r0, r1
	cmp r0, #0
	beq _080C62FE
	adds r0, r5, #0
	adds r0, #0x64
	str r0, [r5, #0x40]
_080C62FE:
	ldrb r0, [r5, #0xd]
	adds r0, #1
	strb r0, [r5, #0xd]
_080C6304:
	adds r0, r5, #0
	bl Entity_UpdateMotion
	ldr r0, [r5, #0x28]
	ldrb r0, [r0, #0xc]
	cmp r0, #1
	bls _080C63BC
	movs r0, #0
	strb r0, [r5, #0x12]
_080C6316:
	ldrb r0, [r5, #0xd]
	adds r0, #1
	strb r0, [r5, #0xd]
	b _080C63BC
	.align 2, 0
_080C6320: .4byte gScore
_080C6324: .4byte sMissionStageIDs
_080C6328:
	adds r0, r5, #0
	bl Entity_InitAffineSprite2
	adds r3, r5, #0
	adds r3, #0x45
	ldrb r1, [r3]
	movs r2, #0xd
	rsbs r2, r2, #0
	adds r0, r2, #0
	ands r0, r1
	movs r1, #4
	orrs r0, r1
	strb r0, [r3]
	adds r1, r5, #0
	adds r1, #0x49
	ldrb r0, [r1]
	ands r2, r0
	strb r2, [r1]
	ldr r1, [r5, #0x5c]
	lsls r1, r1, #0x10
	lsrs r1, r1, #0x10
	adds r0, r5, #0
	bl Entity_SetMotion
	ldrb r0, [r5, #0xd]
	adds r0, #1
	strb r0, [r5, #0xd]
_080C635E:
	adds r0, r5, #0
	bl Entity_UpdateMotion
	ldrb r0, [r5, #0x12]
	adds r0, #1
	strb r0, [r5, #0x12]
	ldr r3, _080C63F0 @ =gSineTable
	lsls r0, r0, #0x1a
	lsrs r0, r0, #0x17
	adds r0, r0, r3
	ldrh r0, [r0]
	movs r1, #0x80
	lsls r1, r1, #1
	adds r2, r1, #0
	subs r0, r2, r0
	adds r1, r5, #0
	adds r1, #0x52
	strh r0, [r1]
	ldrb r0, [r5, #0x12]
	cmp r0, #8
	bls _080C6398
	subs r0, #8
	lsls r0, r0, #0x1b
	lsrs r0, r0, #0x17
	adds r0, r0, r3
	ldrh r0, [r0]
	subs r0, r2, r0
	subs r1, #2
	strh r0, [r1]
_080C6398:
	ldrb r0, [r5, #0x12]
	cmp r0, #0x10
	bne _080C63BC
	ldrb r1, [r5, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r5, #0xa]
	ldr r1, _080C63F4 @ =gVFXFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #3
	str r1, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #0xc]
	str r0, [r5, #0x14]
_080C63BC:
	ldr r0, _080C63F8 @ =gScore
	ldr r2, [r0]
	ldr r1, _080C63FC @ =sMissionStageIDs
	ldrb r0, [r5, #0x11]
	adds r0, r0, r1
	movs r1, #1
	ldrb r0, [r0]
	lsls r1, r0
	ldr r0, [r2, #0x14]
	ands r0, r1
	cmp r0, #0
	beq _080C6474
	ldrb r0, [r5, #0x13]
	adds r0, #1
	strb r0, [r5, #0x13]
	lsls r0, r0, #0x18
	lsrs r2, r0, #0x1a
	movs r0, #1
	ands r2, r0
	cmp r2, #0
	beq _080C6400
	ldrb r0, [r5, #0xa]
	movs r1, #0x10
	orrs r0, r1
	b _080C6406
	.align 2, 0
_080C63F0: .4byte gSineTable
_080C63F4: .4byte gVFXFnTable
_080C63F8: .4byte gScore
_080C63FC: .4byte sMissionStageIDs
_080C6400:
	ldrb r1, [r5, #0xa]
	movs r0, #0xef
	ands r0, r1
_080C6406:
	strb r0, [r5, #0xa]
	movs r4, #1
	adds r1, r2, #0
	adds r0, r5, #0
	adds r0, #0x4c
	strb r1, [r0]
	adds r3, r5, #0
	adds r3, #0x4a
	lsls r1, r1, #4
	ldrb r2, [r3]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r3]
	ldrb r0, [r5, #0x13]
	lsrs r2, r0, #3
	ands r2, r4
	adds r4, r3, #0
	cmp r2, #0
	beq _080C6438
	ldrb r0, [r5, #0xa]
	movs r1, #0x20
	orrs r0, r1
	b _080C643E
_080C6438:
	ldrb r1, [r5, #0xa]
	movs r0, #0xdf
	ands r0, r1
_080C643E:
	strb r0, [r5, #0xa]
	movs r3, #1
	adds r1, r2, #0
	adds r2, r5, #0
	adds r2, #0x4d
	strb r1, [r2]
	lsls r1, r1, #5
	ldrb r2, [r4]
	movs r0, #0x21
	rsbs r0, r0, #0
	ands r0, r2
	orrs r0, r1
	strb r0, [r4]
	ldrb r2, [r5, #0x13]
	lsls r2, r2, #0x18
	lsrs r1, r2, #0x1a
	ands r1, r3
	lsls r1, r1, #8
	ldr r0, [r5, #0x54]
	subs r0, r0, r1
	str r0, [r5, #0x64]
	lsrs r2, r2, #0x1b
	ands r2, r3
	lsls r2, r2, #8
	ldr r0, [r5, #0x58]
	subs r0, r0, r2
	str r0, [r5, #0x68]
_080C6474:
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
