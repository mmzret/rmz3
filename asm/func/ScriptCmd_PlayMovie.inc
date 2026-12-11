	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #4
	adds r7, r0, #0
	ldr r0, [r7, #0xc]
	ldrb r0, [r0, #1]
	cmp r0, #8
	bls _080238BC
	b _08023EE6
_080238BC:
	lsls r0, r0, #2
	ldr r1, _080238C8 @ =_080238CC
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080238C8: .4byte _080238CC
_080238CC: @ jump table
	.4byte _080238F0 @ case 0
	.4byte _08023A2C @ case 1
	.4byte _08023D9E @ case 2
	.4byte _08023B88 @ case 3
	.4byte _08023C34 @ case 4
	.4byte _08023D84 @ case 5
	.4byte _08023DC8 @ case 6
	.4byte _08023E30 @ case 7
	.4byte _08023ED0 @ case 8
_080238F0:
	ldr r1, _080239FC @ =gVideoRegBuffer+6
	ldr r2, _08023A00 @ =0x00000287
	adds r0, r2, #0
	strh r0, [r1]
	subs r1, #6
	ldrh r2, [r1]
	ldr r0, _08023A04 @ =0x0000F0FF
	ands r0, r2
	movs r3, #0x90
	lsls r3, r3, #5
	adds r2, r3, #0
	orrs r0, r2
	strh r0, [r1]
	movs r0, #0
	strh r0, [r1, #0x10]
	movs r0, #0x50
	strh r0, [r1, #0x12]
	ldr r0, _08023A08 @ =gGraphics_08547b54
	movs r1, #0x80
	lsls r1, r1, #7
	bl LoadGraphic
	ldr r0, _08023A0C @ =gGraphic_Capcom+2272
	movs r1, #0
	bl LoadPalette
	ldr r1, _08023A10 @ =gBgMapOffsets
	movs r2, #0
	str r2, [sp]
	movs r0, #0x12
	movs r2, #0x71
	movs r3, #0
	bl Bg_LoadMap
	ldr r5, _08023A14 @ =0x00000A3C
	ldr r3, _08023A18 @ =gObjectGraphics
	mov r8, r3
	adds r0, r5, r3
	ldr r1, _08023A1C @ =gObjectTilenums
	mov sb, r1
	movs r4, #0x83
	lsls r4, r4, #1
	adds r1, r1, r4
	ldrh r1, [r1]
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #9
	adds r1, r1, r2
	bl LoadGraphic
	ldr r3, _08023A20 @ =gObjectGraphics+12
	adds r5, r5, r3
	ldr r6, _08023A24 @ =gObjectPalIDs
	adds r4, r6, r4
	ldrh r1, [r4]
	ldrb r0, [r5, #7]
	subs r1, r1, r0
	lsls r1, r1, #5
	movs r0, #0x80
	lsls r0, r0, #2
	mov sl, r0
	add r1, sl
	adds r0, r5, #0
	bl LoadPalette
	movs r5, #0xa5
	lsls r5, r5, #4
	mov r1, r8
	adds r0, r5, r1
	movs r4, #0x84
	lsls r4, r4, #1
	mov r2, sb
	adds r1, r2, r4
	ldrh r1, [r1]
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r3, #0x80
	lsls r3, r3, #9
	adds r1, r1, r3
	bl LoadGraphic
	ldr r0, _08023A20 @ =gObjectGraphics+12
	adds r5, r5, r0
	adds r4, r6, r4
	ldrh r1, [r4]
	ldrb r0, [r5, #7]
	subs r1, r1, r0
	lsls r1, r1, #5
	add r1, sl
	adds r0, r5, #0
	bl LoadPalette
	ldr r4, _08023A28 @ =0x00000A64
	add r8, r4
	movs r5, #0x85
	lsls r5, r5, #1
	add sb, r5
	mov r2, sb
	ldrh r1, [r2]
	mov r3, r8
	ldrh r0, [r3, #6]
	lsrs r0, r0, #6
	subs r1, r1, r0
	lsls r1, r1, #5
	movs r0, #0x80
	lsls r0, r0, #9
	adds r1, r1, r0
	mov r0, r8
	bl LoadGraphic
	ldr r1, _08023A20 @ =gObjectGraphics+12
	adds r4, r4, r1
	adds r6, r6, r5
	ldrh r1, [r6]
	ldrb r0, [r4, #7]
	subs r1, r1, r0
	lsls r1, r1, #5
	add r1, sl
	adds r0, r4, #0
	bl LoadPalette
	bl PauseAllPaletteAnimations
	adds r0, r7, #0
	adds r0, #0xd0
	movs r2, #0
	str r2, [r0]
	b _08023EE6
	.align 2, 0
_080239FC: .4byte gVideoRegBuffer+6
_08023A00: .4byte 0x00000287
_08023A04: .4byte 0x0000F0FF
_08023A08: .4byte gGraphic_Capcom+2260
_08023A0C: .4byte gGraphic_Capcom+2272
_08023A10: .4byte gBgMapOffsets
_08023A14: .4byte 0x00000A3C
_08023A18: .4byte gObjectGraphics
_08023A1C: .4byte gObjectTilenums
_08023A20: .4byte gObjectGraphics+12
_08023A24: .4byte gObjectPalIDs
_08023A28: .4byte 0x00000A64
_08023A2C:
	adds r1, r7, #0
	adds r1, #0xd0
	ldr r2, [r1]
	adds r0, r2, #0
	subs r0, #0x3c
	lsls r6, r0, #4
	mov r8, r1
	cmp r6, #0
	bge _08023A40
	movs r6, #0
_08023A40:
	cmp r2, #0xdc
	ble _08023A6A
	ldr r5, _08023A80 @ =gVideoRegBuffer+18
	ldr r4, _08023A84 @ =gSineTable
	adds r0, r2, #0
	subs r0, #0xdc
	lsls r0, r0, #7
	movs r1, #0x78
	bl __divsi3
	adds r0, #0x40
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r4
	movs r3, #0
	ldrsh r1, [r0, r3]
	lsls r0, r1, #2
	adds r0, r0, r1
	asrs r0, r0, #5
	adds r0, #0x28
	strh r0, [r5]
_08023A6A:
	mov r0, r8
	ldr r3, [r0]
	cmp r3, #0x3c
	ble _08023AB0
	cmp r3, #0x63
	bgt _08023A88
	movs r2, #0xd0
	lsls r2, r2, #8
	adds r1, r6, r2
	b _08023A9C
	.align 2, 0
_08023A80: .4byte gVideoRegBuffer+18
_08023A84: .4byte gSineTable
_08023A88:
	cmp r3, #0x9f
	bgt _08023AC6
	adds r1, r3, #0
	subs r1, #0x64
	lsls r0, r1, #3
	muls r1, r0, r1
	movs r2, #0xd0
	lsls r2, r2, #8
	adds r0, r6, r2
	adds r1, r1, r0
_08023A9C:
	movs r0, #0xe0
	lsls r0, r0, #7
	adds r2, r6, r0
	adds r3, #0xc4
	lsls r3, r3, #0x10
	lsrs r3, r3, #0x10
	movs r0, #0x85
	bl Movie_DrawObjectSprite
	b _08023AC6
_08023AB0:
	movs r2, #0xd0
	lsls r2, r2, #8
	adds r1, r6, r2
	movs r3, #0xe0
	lsls r3, r3, #7
	adds r2, r6, r3
	movs r3, #0x80
	lsls r3, r3, #1
	movs r0, #0x85
	bl Movie_DrawObjectSprite
_08023AC6:
	mov r0, r8
	ldr r3, [r0]
	cmp r3, #0xa0
	ble _08023B08
	cmp r3, #0xc7
	bgt _08023ADA
	movs r1, #0x80
	lsls r1, r1, #7
	subs r1, r1, r6
	b _08023AF0
_08023ADA:
	ldr r0, _08023B04 @ =0x00000117
	cmp r3, r0
	bgt _08023B1E
	adds r0, r3, #0
	subs r0, #0xc8
	lsls r1, r0, #3
	muls r0, r1, r0
	movs r1, #0x80
	lsls r1, r1, #7
	subs r1, r1, r6
	subs r1, r1, r0
_08023AF0:
	movs r0, #0xe0
	lsls r0, r0, #7
	adds r2, r6, r0
	adds r3, #0x60
	lsls r3, r3, #0x10
	lsrs r3, r3, #0x10
	movs r0, #0x83
	bl Movie_DrawObjectSprite
	b _08023B1E
	.align 2, 0
_08023B04: .4byte 0x00000117
_08023B08:
	movs r1, #0x80
	lsls r1, r1, #7
	subs r1, r1, r6
	movs r3, #0xe0
	lsls r3, r3, #7
	adds r2, r6, r3
	movs r3, #0x80
	lsls r3, r3, #1
	movs r0, #0x83
	bl Movie_DrawObjectSprite
_08023B1E:
	mov r0, r8
	ldr r3, [r0]
	cmp r3, #0xb4
	ble _08023B60
	cmp r3, #0xdb
	bgt _08023B32
	movs r2, #0xb0
	lsls r2, r2, #8
	adds r1, r6, r2
	b _08023B48
_08023B32:
	ldr r0, _08023B5C @ =0x00000117
	cmp r3, r0
	bgt _08023B76
	adds r1, r3, #0
	subs r1, #0xdc
	lsls r0, r1, #3
	muls r1, r0, r1
	movs r2, #0xb0
	lsls r2, r2, #8
	adds r0, r6, r2
	adds r1, r1, r0
_08023B48:
	movs r0, #0xc0
	lsls r0, r0, #7
	adds r2, r6, r0
	adds r3, #0x4c
	lsls r3, r3, #0x10
	lsrs r3, r3, #0x10
	movs r0, #0x84
	bl Movie_DrawObjectSprite
	b _08023B76
	.align 2, 0
_08023B5C: .4byte 0x00000117
_08023B60:
	movs r2, #0xb0
	lsls r2, r2, #8
	adds r1, r6, r2
	movs r3, #0xc0
	lsls r3, r3, #7
	adds r2, r6, r3
	movs r3, #0x80
	lsls r3, r3, #1
	movs r0, #0x84
	bl Movie_DrawObjectSprite
_08023B76:
	mov r0, r8
	ldr r1, [r0]
	ldr r0, _08023B84 @ =0x00000153
	cmp r1, r0
	bgt _08023B82
	b _08023E8E
_08023B82:
	b _08023EC2
	.align 2, 0
_08023B84: .4byte 0x00000153
_08023B88:
	bl TextPrinter_ResetGlyphs
	ldr r4, _08023C0C @ =gVideoRegBuffer
	ldrh r1, [r4]
	ldr r0, _08023C10 @ =0x0000F0FF
	ands r0, r1
	movs r2, #0xd8
	lsls r2, r2, #6
	adds r1, r2, #0
	movs r5, #0
	orrs r0, r1
	strh r0, [r4]
	ldr r3, _08023C14 @ =0x00001E02
	adds r0, r3, #0
	strh r0, [r4, #8]
	strh r5, [r4, #0x14]
	strh r5, [r4, #0x16]
	ldr r0, _08023C18 @ =gGraphic_Capcom+2520
	movs r1, #0
	bl LoadGraphic
	ldr r0, _08023C1C @ =gGraphic_Capcom+2532
	movs r1, #0
	bl LoadPalette
	ldr r6, _08023C20 @ =gBgMapOffsets
	str r5, [sp]
	movs r0, #0x24
	adds r1, r6, #0
	movs r2, #0x7e
	movs r3, #0
	bl Bg_LoadMap
	ldr r1, _08023C24 @ =0x00001D87
	adds r0, r1, #0
	strh r0, [r4, #6]
	strh r5, [r4, #0x10]
	movs r0, #0x60
	strh r0, [r4, #0x12]
	ldr r0, _08023C28 @ =gGraphic_Capcom+2500
	movs r1, #0x80
	lsls r1, r1, #7
	bl LoadGraphic
	ldr r0, _08023C2C @ =gGraphic_Capcom+2512
	movs r1, #0
	bl LoadPalette
	str r5, [sp]
	movs r0, #0x12
	adds r1, r6, #0
	movs r2, #0x7d
	movs r3, #0
	bl Bg_LoadMap
	bl PauseAllPaletteAnimations
	ldr r0, _08023C30 @ =0x00000111
	movs r1, #0
	bl StartPaletteAnimation
	adds r0, r7, #0
	adds r0, #0xd0
	str r5, [r0]
	b _08023EE6
	.align 2, 0
_08023C0C: .4byte gVideoRegBuffer
_08023C10: .4byte 0x0000F0FF
_08023C14: .4byte 0x00001E02
_08023C18: .4byte gGraphic_Capcom+2520
_08023C1C: .4byte gGraphic_Capcom+2532
_08023C20: .4byte gBgMapOffsets
_08023C24: .4byte 0x00001D87
_08023C28: .4byte gGraphic_Capcom+2500
_08023C2C: .4byte gGraphic_Capcom+2512
_08023C30: .4byte 0x00000111
_08023C34:
	ldr r0, _08023C80 @ =0x00000111
	bl StepPaletteAnimation
	adds r0, r7, #0
	adds r0, #0xd0
	ldr r3, [r0]
	adds r1, r3, #0
	subs r1, #0x40
	mov r8, r0
	cmp r1, #0x80
	bhi _08023C62
	ldr r2, _08023C84 @ =gVideoRegBuffer+18
	ldr r1, _08023C88 @ =gSineTable
	lsls r0, r3, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r1
	movs r3, #0
	ldrsh r1, [r0, r3]
	lsls r0, r1, #1
	adds r0, r0, r1
	asrs r0, r0, #4
	adds r0, #0x30
	strh r0, [r2]
_08023C62:
	mov r0, r8
	ldr r3, [r0]
	cmp r3, #0x3f
	bgt _08023C90
	ldr r2, _08023C8C @ =gVideoRegBuffer+22
	ldr r1, _08023C88 @ =gSineTable
	lsls r0, r3, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r1
	movs r3, #0
	ldrsh r1, [r0, r3]
	lsls r0, r1, #2
	adds r0, r0, r1
	asrs r0, r0, #4
	b _08023CCE
	.align 2, 0
_08023C80: .4byte 0x00000111
_08023C84: .4byte gVideoRegBuffer+18
_08023C88: .4byte gSineTable
_08023C8C: .4byte gVideoRegBuffer+22
_08023C90:
	adds r0, r3, #0
	subs r0, #0x40
	cmp r0, #0x80
	bhi _08023CB8
	ldr r2, _08023CB0 @ =gVideoRegBuffer+22
	ldr r1, _08023CB4 @ =gSineTable
	lsls r0, r3, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r1
	movs r3, #0
	ldrsh r1, [r0, r3]
	lsls r0, r1, #3
	adds r0, r0, r1
	asrs r0, r0, #6
	adds r0, #0x2c
	b _08023CCE
	.align 2, 0
_08023CB0: .4byte gVideoRegBuffer+22
_08023CB4: .4byte gSineTable
_08023CB8:
	ldr r2, _08023D38 @ =gVideoRegBuffer+22
	ldr r1, _08023D3C @ =gSineTable
	adds r0, r3, #0
	adds r0, #0x40
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r1
	movs r1, #0
	ldrsh r0, [r0, r1]
	asrs r0, r0, #6
	adds r0, #8
_08023CCE:
	strh r0, [r2]
	mov r4, r8
	ldr r1, [r4]
	movs r0, #0x80
	lsls r0, r0, #1
	cmp r1, r0
	bne _08023CFA
	ldr r0, _08023D40 @ =0x00001222
	bl MsgWin_ShowMessage
	ldr r1, _08023D44 @ =gVideoRegBuffer+6
	ldr r2, _08023D48 @ =0x00001887
	adds r0, r2, #0
	strh r0, [r1]
	ldr r1, _08023D4C @ =gBgMapOffsets
	movs r0, #0
	str r0, [sp]
	movs r0, #0x12
	movs r2, #0x7d
	movs r3, #0
	bl Bg_LoadMap
_08023CFA:
	ldr r2, [r4]
	ldr r3, _08023D50 @ =0xFFFFFEFF
	adds r1, r2, r3
	ldr r0, _08023D54 @ =0x000002E6
	cmp r1, r0
	bhi _08023D60
	subs r0, #0x26
	cmp r2, r0
	bne _08023D12
	movs r0, #0xe0
	lsls r0, r0, #1
	str r0, [r4]
_08023D12:
	ldr r0, _08023D58 @ =gMsgWin+8
	ldrh r0, [r0, #2]
	cmp r0, #0
	beq _08023D1C
	b _08023E8E
_08023D1C:
	ldr r0, _08023D5C @ =gStageRun
	movs r1, #0xaa
	lsls r1, r1, #1
	adds r0, r0, r1
	movs r1, #6
	str r1, [r0]
	mov r2, r8
	ldr r0, [r2]
	movs r3, #0xc0
	lsls r3, r3, #2
	adds r0, r0, r3
	str r0, [r2]
	b _08023E8E
	.align 2, 0
_08023D38: .4byte gVideoRegBuffer+22
_08023D3C: .4byte gSineTable
_08023D40: .4byte 0x00001222
_08023D44: .4byte gVideoRegBuffer+6
_08023D48: .4byte 0x00001887
_08023D4C: .4byte gBgMapOffsets
_08023D50: .4byte 0xFFFFFEFF
_08023D54: .4byte 0x000002E6
_08023D58: .4byte gMsgWin+8
_08023D5C: .4byte gStageRun
_08023D60:
	ldr r0, _08023D7C @ =0x000003E7
	cmp r2, r0
	bgt _08023D68
	b _08023E8E
_08023D68:
	ldr r0, _08023D80 @ =gStageRun
	movs r1, #0xaa
	lsls r1, r1, #1
	adds r0, r0, r1
	ldr r0, [r0]
	cmp r0, #0
	bne _08023D78
	b _08023EE6
_08023D78:
	b _08023E8E
	.align 2, 0
_08023D7C: .4byte 0x000003E7
_08023D80: .4byte gStageRun
_08023D84:
	ldr r0, _08023DB8 @ =gStageRun
	movs r2, #0xaa
	lsls r2, r2, #1
	adds r0, r0, r2
	ldr r0, [r0]
	cmp r0, #0
	beq _08023D94
	b _08023E8E
_08023D94:
	ldr r0, _08023DBC @ =0x00000111
	bl RemovePaletteAnimation
	bl TextPrinter_LoadAsciiFont
_08023D9E:
	ldr r2, _08023DC0 @ =gVideoRegBuffer
	ldrh r1, [r2]
	ldr r0, _08023DC4 @ =0x0000EDFF
	ands r0, r1
	movs r3, #0x80
	lsls r3, r3, #1
	adds r1, r3, #0
	orrs r0, r1
	strh r0, [r2]
	bl ResumeAllPaletteAnimations
	b _08023EE6
	.align 2, 0
_08023DB8: .4byte gStageRun
_08023DBC: .4byte 0x00000111
_08023DC0: .4byte gVideoRegBuffer
_08023DC4: .4byte 0x0000EDFF
_08023DC8:
	bl DisableBG0
	ldr r1, _08023E18 @ =gVideoRegBuffer+6
	ldr r2, _08023E1C @ =0x00001F83
	adds r0, r2, #0
	strh r0, [r1]
	subs r1, #6
	ldrh r2, [r1]
	ldr r0, _08023E20 @ =0x0000F0FF
	ands r0, r2
	movs r3, #0x90
	lsls r3, r3, #5
	adds r2, r3, #0
	movs r4, #0
	orrs r0, r2
	strh r0, [r1]
	strh r4, [r1, #0x10]
	movs r0, #0x60
	strh r0, [r1, #0x12]
	ldr r0, _08023E24 @ =gGraphic_Capcom+2420
	movs r1, #0
	bl LoadGraphic
	ldr r0, _08023E28 @ =gGraphic_Capcom+2432
	movs r1, #0
	bl LoadPalette
	ldr r1, _08023E2C @ =gBgMapOffsets
	str r4, [sp]
	movs r0, #0x12
	movs r2, #0x79
	movs r3, #0
	bl Bg_LoadMap
	bl PauseAllPaletteAnimations
	adds r0, r7, #0
	adds r0, #0xd0
	str r4, [r0]
	b _08023EE6
	.align 2, 0
_08023E18: .4byte gVideoRegBuffer+6
_08023E1C: .4byte 0x00001F83
_08023E20: .4byte 0x0000F0FF
_08023E24: .4byte gGraphic_Capcom+2420
_08023E28: .4byte gGraphic_Capcom+2432
_08023E2C: .4byte gBgMapOffsets
_08023E30:
	adds r4, r7, #0
	adds r4, #0xd0
	ldr r3, [r4]
	adds r0, r3, #0
	subs r0, #0x40
	cmp r0, #0x80
	bhi _08023E5A
	ldr r2, _08023E98 @ =gVideoRegBuffer+18
	ldr r1, _08023E9C @ =gSineTable
	lsls r0, r3, #0x18
	lsrs r0, r0, #0x17
	adds r0, r0, r1
	movs r3, #0
	ldrsh r1, [r0, r3]
	movs r0, #0x80
	lsls r0, r0, #1
	adds r1, r1, r0
	lsls r0, r1, #1
	adds r0, r0, r1
	asrs r0, r0, #4
	strh r0, [r2]
_08023E5A:
	ldr r0, [r4]
	cmp r0, #0xc0
	bne _08023E88
	ldr r2, _08023E98 @ =gVideoRegBuffer+18
	movs r0, #0
	strh r0, [r2]
	subs r2, #0xc
	ldrh r1, [r2]
	ldr r0, _08023EA0 @ =0x0000E0FF
	ands r0, r1
	movs r3, #0x80
	lsls r3, r3, #2
	adds r1, r3, #0
	orrs r0, r1
	strh r0, [r2]
	ldr r1, _08023EA4 @ =gBgMapOffsets
	movs r0, #0
	str r0, [sp]
	movs r0, #0x12
	movs r2, #0x79
	movs r3, #0
	bl Bg_LoadMap
_08023E88:
	ldr r0, [r4]
	cmp r0, #0xc0
	bgt _08023EA8
_08023E8E:
	ldr r0, [r7, #0xc]
	subs r0, #8
	str r0, [r7, #0xc]
	movs r0, #1
	b _08023EE8
	.align 2, 0
_08023E98: .4byte gVideoRegBuffer+18
_08023E9C: .4byte gSineTable
_08023EA0: .4byte 0x0000E0FF
_08023EA4: .4byte gBgMapOffsets
_08023EA8:
	ldr r0, _08023EC8 @ =gGameState+16
	ldr r1, _08023ECC @ =gVideoRegBuffer+4
	ldrh r2, [r1]
	movs r1, #0xf8
	lsls r1, r1, #5
	ands r1, r2
	lsls r1, r1, #3
	movs r2, #0xb0
	lsls r2, r2, #3
	movs r3, #0xf0
	lsls r3, r3, #2
	bl EnableBG0
_08023EC2:
	bl TextPrinter_LoadAsciiFont
	b _08023EE6
	.align 2, 0
_08023EC8: .4byte gGameState+16
_08023ECC: .4byte gVideoRegBuffer+4
_08023ED0:
	ldr r2, _08023EF8 @ =gVideoRegBuffer
	ldrh r1, [r2]
	ldr r0, _08023EFC @ =0x0000EDFF
	ands r0, r1
	movs r3, #0x80
	lsls r3, r3, #1
	adds r1, r3, #0
	orrs r0, r1
	strh r0, [r2]
	bl ResumeAllPaletteAnimations
_08023EE6:
	movs r0, #0
_08023EE8:
	add sp, #4
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r1}
	bx r1
	.align 2, 0
_08023EF8: .4byte gVideoRegBuffer
_08023EFC: .4byte 0x0000EDFF
