	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x10
	adds r6, r0, #0
	ldr r0, [r6, #0x28]
	str r0, [sp, #0xc]
	ldr r1, _080E8550 @ =gWidgetFnTable
	ldrb r0, [r6, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #1
	str r1, [r6, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #4]
	str r0, [r6, #0x14]
	ldrb r0, [r6, #0x10]
	cmp r0, #0xa6
	bne _080E8512
	ldr r0, _080E8554 @ =gSystemSaveData
	ldrb r1, [r0, #0xc]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	beq _080E8512
	adds r1, r6, #0
	adds r1, #0x78
	movs r0, #0xbd
	lsls r0, r0, #8
	strh r0, [r1]
	ldr r0, [r6, #0x58]
	movs r1, #0xc0
	lsls r1, r1, #3
	adds r0, r0, r1
	str r0, [r6, #0x58]
_080E8512:
	ldrb r0, [r6, #0x10]
	adds r7, r6, #0
	adds r7, #0x78
	movs r2, #0x7d
	adds r2, r2, r6
	mov sl, r2
	cmp r0, #0xa7
	bne _080E8538
	ldr r0, _080E8554 @ =gSystemSaveData
	ldrb r1, [r0, #9]
	movs r2, #2
	adds r0, r2, #0
	ands r0, r1
	cmp r0, #0
	beq _080E8538
	ldr r0, _080E8558 @ =0x0000BB03
	strh r0, [r7]
	mov r3, sl
	strb r2, [r3]
_080E8538:
	ldrh r1, [r7]
	ldr r0, _080E855C @ =0x0000B00A
	cmp r1, r0
	bne _080E856C
	ldr r0, _080E8554 @ =gSystemSaveData
	adds r0, #0x4b
	ldrb r0, [r0]
	cmp r0, #1
	bne _080E8564
	ldr r0, _080E8560 @ =0x0000B10A
	b _080E856A
	.align 2, 0
_080E8550: .4byte gWidgetFnTable
_080E8554: .4byte gSystemSaveData
_080E8558: .4byte 0x0000BB03
_080E855C: .4byte 0x0000B00A
_080E8560: .4byte 0x0000B10A
_080E8564:
	cmp r0, #2
	bne _080E856C
	ldr r0, _080E8584 @ =0x0000B20A
_080E856A:
	strh r0, [r7]
_080E856C:
	ldrh r1, [r7]
	ldr r0, _080E8588 @ =0x0000AA04
	cmp r1, r0
	bne _080E859C
	ldr r0, _080E858C @ =gSystemSaveData
	adds r0, #0x4a
	ldrb r0, [r0]
	cmp r0, #1
	bne _080E8594
	ldr r0, _080E8590 @ =0x0000AB04
	b _080E859A
	.align 2, 0
_080E8584: .4byte 0x0000B20A
_080E8588: .4byte 0x0000AA04
_080E858C: .4byte gSystemSaveData
_080E8590: .4byte 0x0000AB04
_080E8594:
	cmp r0, #2
	bne _080E859C
	ldr r0, _080E863C @ =0x0000AC04
_080E859A:
	strh r0, [r7]
_080E859C:
	ldrb r0, [r6, #0x10]
	subs r0, #0x14
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0x49
	bhi _080E865C
	ldr r0, _080E8640 @ =gCharaTilenums
	movs r2, #0x8f
	lsls r2, r2, #1
	adds r0, r0, r2
	ldrh r0, [r0]
	adds r1, r6, #0
	adds r1, #0x7a
	strh r0, [r1]
	ldr r0, _080E8644 @ =gCharaPalIDs
	adds r0, r0, r2
	ldrh r0, [r0]
	adds r1, #4
	strb r0, [r1]
	ldr r0, _080E8648 @ =gObjectTilenums
	adds r0, r0, r2
	movs r1, #0xa0
	lsls r1, r1, #2
	strh r1, [r0]
	ldr r0, _080E864C @ =gObjectPalIDs
	adds r0, r0, r2
	movs r4, #6
	strh r4, [r0]
	ldrh r2, [r7]
	lsrs r2, r2, #8
	subs r2, #0x8f
	strh r2, [r7]
	ldr r3, _080E8650 @ =gElfFlags
	ldrb r0, [r6, #0x10]
	ldr r3, [r3]
	adds r0, r0, r3
	subs r0, #0x14
	ldr r0, [r0]
	lsls r0, r0, #0x1b
	lsrs r0, r0, #0x1e
	subs r2, r2, r0
	strh r2, [r7]
	ldrh r2, [r7]
	lsls r0, r2, #2
	adds r0, r0, r2
	lsls r0, r0, #2
	ldr r2, _080E8654 @ =gElfMugshotGraphics
	adds r0, r0, r2
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r3, #0x80
	lsls r3, r3, #9
	adds r1, r1, r3
	bl RequestGraphicTransfer
	ldrh r1, [r7]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #2
	ldr r1, _080E8658 @ =gElfMugshotGraphics+12
	adds r0, r0, r1
	ldrb r1, [r0, #7]
	subs r4, r4, r1
	lsls r4, r4, #5
	movs r2, #0x80
	lsls r2, r2, #2
	adds r4, r4, r2
	adds r1, r4, #0
	bl LoadPalette
	movs r0, #0x8f
	lsls r0, r0, #8
	strh r0, [r7]
	movs r3, #0x7f
	adds r3, r3, r6
	mov sb, r3
	b _080E8794
	.align 2, 0
_080E863C: .4byte 0x0000AC04
_080E8640: .4byte gCharaTilenums
_080E8644: .4byte gCharaPalIDs
_080E8648: .4byte gObjectTilenums
_080E864C: .4byte gObjectPalIDs
_080E8650: .4byte gElfFlags
_080E8654: .4byte gElfMugshotGraphics
_080E8658: .4byte gElfMugshotGraphics+12
_080E865C:
	ldrb r0, [r6, #0x11]
	cmp r0, #0
	beq _080E86A8
	ldr r2, _080E86A0 @ =gCharaTilenums
	ldrh r0, [r7]
	lsrs r0, r0, #8
	lsls r0, r0, #1
	adds r0, r0, r2
	ldrh r0, [r0]
	adds r1, r6, #0
	adds r1, #0x7a
	strh r0, [r1]
	ldr r3, _080E86A4 @ =gCharaPalIDs
	ldrh r0, [r7]
	lsrs r0, r0, #8
	lsls r0, r0, #1
	adds r0, r0, r3
	ldrh r0, [r0]
	adds r1, #4
	strb r0, [r1]
	ldrh r0, [r7]
	lsrs r0, r0, #8
	lsls r0, r0, #1
	adds r2, r0, r2
	movs r1, #0xa0
	lsls r1, r1, #2
	strh r1, [r2]
	adds r0, r0, r3
	movs r1, #6
	strh r1, [r0]
	movs r0, #0x7f
	adds r0, r0, r6
	mov sb, r0
	b _080E8794
	.align 2, 0
_080E86A0: .4byte gCharaTilenums
_080E86A4: .4byte gCharaPalIDs
_080E86A8:
	ldr r3, _080E8730 @ =gObjectTilenums
	ldrh r0, [r7]
	lsrs r0, r0, #8
	lsls r0, r0, #1
	adds r0, r0, r3
	ldrh r0, [r0]
	adds r1, r6, #0
	adds r1, #0x7a
	strh r0, [r1]
	ldr r1, _080E8734 @ =gObjectPalIDs
	mov r8, r1
	ldrh r0, [r7]
	lsrs r0, r0, #8
	lsls r0, r0, #1
	add r0, r8
	ldrh r0, [r0]
	adds r1, r6, #0
	adds r1, #0x7e
	strb r0, [r1]
	adds r1, #1
	ldrb r0, [r1]
	mov sb, r1
	cmp r0, #0
	beq _080E8740
	ldrh r0, [r7]
	lsrs r0, r0, #8
	lsls r0, r0, #1
	adds r2, r0, r3
	movs r1, #0xc0
	lsls r1, r1, #2
	strh r1, [r2]
	add r0, r8
	movs r1, #7
	strh r1, [r0]
	ldrh r4, [r7]
	lsrs r4, r4, #8
	lsls r5, r4, #2
	adds r5, r5, r4
	lsls r5, r5, #2
	ldr r2, _080E8738 @ =gObjectGraphics
	adds r0, r5, r2
	lsls r4, r4, #1
	adds r1, r4, r3
	ldrh r1, [r1]
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r3, #0x80
	lsls r3, r3, #9
	adds r1, r1, r3
	bl LoadGraphic
	ldr r0, _080E873C @ =gObjectGraphics+12
	adds r5, r5, r0
	add r4, r8
	ldrh r1, [r4]
	ldrb r0, [r5, #7]
	subs r1, r1, r0
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #2
	adds r1, r1, r2
	adds r0, r5, #0
	bl LoadPalette
	b _080E8794
	.align 2, 0
_080E8730: .4byte gObjectTilenums
_080E8734: .4byte gObjectPalIDs
_080E8738: .4byte gObjectGraphics
_080E873C: .4byte gObjectGraphics+12
_080E8740:
	ldrh r0, [r7]
	lsrs r0, r0, #8
	lsls r0, r0, #1
	adds r2, r0, r3
	movs r1, #0xa0
	lsls r1, r1, #2
	strh r1, [r2]
	add r0, r8
	movs r1, #6
	strh r1, [r0]
	ldrh r4, [r7]
	lsrs r4, r4, #8
	lsls r5, r4, #2
	adds r5, r5, r4
	lsls r5, r5, #2
	ldr r1, _080E87B0 @ =gObjectGraphics
	adds r0, r5, r1
	lsls r4, r4, #1
	adds r1, r4, r3
	ldrh r1, [r1]
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #9
	adds r1, r1, r2
	bl LoadGraphic
	ldr r3, _080E87B4 @ =gObjectGraphics+12
	adds r5, r5, r3
	add r4, r8
	ldrh r1, [r4]
	ldrb r0, [r5, #7]
	subs r1, r1, r0
	lsls r1, r1, #5
	movs r0, #0x80
	lsls r0, r0, #2
	adds r1, r1, r0
	adds r0, r5, #0
	bl LoadPalette
_080E8794:
	ldrb r0, [r6, #0x10]
	cmp r0, #0x13
	bhi _080E87C8
	adds r0, r6, #0
	bl Entity_InitAffineSprite
	ldrb r0, [r6, #0x10]
	cmp r0, #5
	bhi _080E87B8
	adds r0, r6, #0
	adds r0, #0x50
	movs r1, #0xf0
	lsls r1, r1, #1
	b _080E87C0
	.align 2, 0
_080E87B0: .4byte gObjectGraphics
_080E87B4: .4byte gObjectGraphics+12
_080E87B8:
	adds r0, r6, #0
	adds r0, #0x50
	movs r1, #0xf4
	lsls r1, r1, #1
_080E87C0:
	strh r1, [r0]
	adds r0, #2
	strh r1, [r0]
	b _080E87CE
_080E87C8:
	adds r0, r6, #0
	bl Entity_InitSprite
_080E87CE:
	ldrb r0, [r6, #0x11]
	cmp r0, #0
	beq _080E87DA
	adds r0, r6, #0
	bl Entity_InitCharaSprite
_080E87DA:
	ldrh r1, [r7]
	adds r0, r6, #0
	bl Entity_SetMotion
	ldrb r1, [r6, #0xa]
	movs r0, #2
	movs r4, #0
	orrs r0, r1
	movs r1, #1
	orrs r0, r1
	strb r0, [r6, #0xa]
	mov r2, sl
	ldrb r1, [r2]
	adds r1, #6
	lsls r1, r1, #0x18
	lsrs r1, r1, #0x18
	adds r0, r6, #0
	bl _ForceEntityPalette
	adds r0, r6, #0
	adds r0, #0x4c
	strb r4, [r0]
	adds r2, r6, #0
	adds r2, #0x4a
	ldrb r1, [r2]
	movs r0, #0x11
	rsbs r0, r0, #0
	ands r0, r1
	strb r0, [r2]
	ldrb r1, [r6, #0xa]
	movs r0, #0xef
	ands r0, r1
	strb r0, [r6, #0xa]
	adds r0, r6, #0
	adds r0, #0x4d
	strb r4, [r0]
	ldrb r1, [r2]
	movs r0, #0x21
	rsbs r0, r0, #0
	ands r0, r1
	strb r0, [r2]
	ldrb r1, [r6, #0xa]
	movs r0, #0xdf
	ands r0, r1
	strb r0, [r6, #0xa]
	adds r0, r6, #0
	adds r0, #0x7c
	strb r4, [r0]
	adds r0, #4
	strb r4, [r0]
	mov r3, sb
	ldrb r2, [r3]
	adds r4, r0, #0
	cmp r2, #0
	bne _080E8864
	ldrb r0, [r6, #0x10]
	cmp r0, #0x77
	bne _080E8864
	adds r1, r0, #0
	ldr r3, _080E88A8 @ =0x00006401
	ldr r0, [r6, #0x54]
	str r0, [sp]
	ldr r0, [r6, #0x58]
	str r0, [sp, #4]
	str r2, [sp, #8]
	ldr r0, [sp, #0xc]
	movs r2, #0
	bl CreateDiskContentSub
_080E8864:
	ldrb r0, [r6, #0x10]
	cmp r0, #0x74
	bne _080E886E
	movs r0, #0x14
	strb r0, [r4]
_080E886E:
	ldrb r0, [r6, #0x10]
	cmp r0, #0x73
	bne _080E8878
	movs r0, #0xf
	strb r0, [r4]
_080E8878:
	ldrb r0, [r4]
	cmp r0, #0
	beq _080E8892
	mov r2, sl
	ldrb r1, [r2]
	adds r1, #6
	lsls r1, r1, #5
	movs r3, #0x80
	lsls r3, r3, #2
	adds r2, r3, #0
	orrs r1, r2
	bl StartPaletteAnimation
_080E8892:
	adds r0, r6, #0
	bl DiskContent_Update
	add sp, #0x10
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080E88A8: .4byte 0x00006401
