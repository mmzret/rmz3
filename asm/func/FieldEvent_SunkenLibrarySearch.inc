	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x20
	adds r6, r0, #0
	ldrb r0, [r6, #3]
	cmp r0, #9
	bls _080F2636
	b _080F2BF8
_080F2636:
	lsls r0, r0, #2
	ldr r1, _080F2640 @ =_080F2644
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080F2640: .4byte _080F2644
_080F2644: @ jump table
	.4byte _080F266C @ case 0
	.4byte _080F26FE @ case 1
	.4byte _080F2724 @ case 2
	.4byte _080F29AC @ case 3
	.4byte _080F29E8 @ case 4
	.4byte _080F2A18 @ case 5
	.4byte _080F2A98 @ case 6
	.4byte _080F2AF0 @ case 7
	.4byte _080F2B20 @ case 8
	.4byte _080F2BD8 @ case 9
_080F266C:
	ldr r2, _080F26B4 @ =gMsgWin+8
	ldrh r0, [r2, #2]
	cmp r0, #0
	beq _080F2676
	b _080F29F0
_080F2676:
	ldr r7, _080F26B8 @ =0x0000FFFF
	movs r3, #0
	ldr r0, _080F26BC @ =SearchReactionTexts
	mov sl, r0
	ldr r0, _080F26C0 @ =gStageDiskManager
	ldr r0, [r0]
	mov r8, r0
	ldr r1, _080F26C4 @ =SunkenSecretDisks
	mov sb, r1
_080F2688:
	lsls r0, r7, #0x10
	asrs r4, r0, #0x10
	lsls r3, r3, #0x10
	asrs r0, r3, #0x10
	add r0, sb
	ldrb r2, [r0]
	lsrs r0, r2, #2
	add r0, r8
	ldrb r0, [r0]
	movs r1, #0xf
	ands r1, r0
	movs r0, #3
	ands r0, r2
	asrs r1, r0
	movs r0, #1
	ands r1, r0
	adds r5, r3, #0
	cmp r1, #0
	bne _080F26C8
	adds r0, r4, #1
	lsls r0, r0, #0x10
	b _080F26CA
	.align 2, 0
_080F26B4: .4byte gMsgWin+8
_080F26B8: .4byte 0x0000FFFF
_080F26BC: .4byte SearchReactionTexts
_080F26C0: .4byte gStageDiskManager
_080F26C4: .4byte SunkenSecretDisks
_080F26C8:
	lsls r0, r4, #0x10
_080F26CA:
	lsrs r0, r0, #0x10
	adds r7, r0, #0
	movs r2, #0x80
	lsls r2, r2, #9
	adds r0, r5, r2
	lsrs r3, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #3
	ble _080F2688
	lsls r0, r7, #0x10
	asrs r0, r0, #0xf
	add r0, sl
	ldrh r0, [r0]
	bl MsgWin_Continue
	movs r0, #0x97
	movs r1, #0
	bl StartPaletteAnimation
	movs r0, #0x98
	movs r1, #0
	bl StartPaletteAnimation
	ldrb r0, [r6, #3]
	adds r0, #1
	strb r0, [r6, #3]
_080F26FE:
	ldr r0, _080F2918 @ =gMsgWin+8
	ldrh r0, [r0, #2]
	cmp r0, #0
	beq _080F270C
	cmp r0, #4
	beq _080F270C
	b _080F2BF8
_080F270C:
	ldr r0, _080F291C @ =0x00000F07
	bl MsgWin_ShowChoice
	movs r0, #0
	strh r0, [r6, #4]
	strh r0, [r6, #6]
	strh r0, [r6, #8]
	movs r0, #0xf
	strh r0, [r6, #0xa]
	ldrb r0, [r6, #3]
	adds r0, #1
	strb r0, [r6, #3]
_080F2724:
	ldr r0, _080F2918 @ =gMsgWin+8
	ldrh r0, [r0, #2]
	cmp r0, #0
	beq _080F2732
	cmp r0, #4
	beq _080F2732
	b _080F2BF8
_080F2732:
	movs r7, #0
	movs r3, #0
	ldr r0, _080F2920 @ =gStageDiskManager
	ldr r5, [r0]
	ldr r0, _080F2924 @ =SunkenSecretDisks
	mov r8, r0
_080F273E:
	lsls r0, r3, #0x10
	asrs r4, r0, #0x10
	mov r1, r8
	adds r0, r4, r1
	ldrb r2, [r0]
	lsrs r0, r2, #2
	adds r0, r5, r0
	ldrb r0, [r0]
	movs r1, #0xf
	ands r1, r0
	movs r0, #3
	ands r0, r2
	asrs r1, r0
	movs r0, #1
	ands r1, r0
	cmp r1, #0
	bne _080F2770
	lsls r0, r7, #0x10
	asrs r0, r0, #0x10
	lsls r1, r0, #1
	add r1, sp
	strh r3, [r1]
	adds r0, #1
	lsls r0, r0, #0x10
	lsrs r7, r0, #0x10
_080F2770:
	adds r0, r4, #1
	lsls r0, r0, #0x10
	lsrs r3, r0, #0x10
	asrs r0, r0, #0x10
	cmp r0, #3
	ble _080F273E
	movs r5, #4
	ldrsh r2, [r6, r5]
	lsls r1, r7, #0x10
	asrs r0, r1, #0x10
	subs r0, #1
	adds r7, r1, #0
	cmp r2, r0
	bge _080F27A4
	ldr r0, _080F2928 @ =gInput
	ldrh r1, [r0, #6]
	movs r0, #0x80
	ands r0, r1
	cmp r0, #0
	beq _080F27A4
	movs r0, #1
	bl PlaySound
	ldrh r0, [r6, #4]
	adds r0, #1
	strh r0, [r6, #4]
_080F27A4:
	movs r1, #4
	ldrsh r0, [r6, r1]
	cmp r0, #0
	ble _080F27C4
	ldr r0, _080F2928 @ =gInput
	ldrh r1, [r0, #6]
	movs r0, #0x40
	ands r0, r1
	cmp r0, #0
	beq _080F27C4
	movs r0, #1
	bl PlaySound
	ldrh r0, [r6, #4]
	subs r0, #1
	strh r0, [r6, #4]
_080F27C4:
	ldrh r3, [r6, #4]
	movs r2, #4
	ldrsh r1, [r6, r2]
	movs r5, #6
	ldrsh r0, [r6, r5]
	adds r2, r3, #0
	cmp r1, r0
	bge _080F27D6
	strh r2, [r6, #6]
_080F27D6:
	movs r0, #4
	ldrsh r1, [r6, r0]
	movs r2, #6
	ldrsh r0, [r6, r2]
	adds r0, #1
	cmp r1, r0
	ble _080F27E8
	subs r0, r3, #1
	strh r0, [r6, #6]
_080F27E8:
	movs r3, #0
	cmp r7, #0
	ble _080F285A
	ldr r5, _080F292C @ =StringOfsTable
	mov sb, r5
	ldr r0, _080F2930 @ =sSearchItemNames
	mov r8, r0
_080F27F6:
	lsls r1, r3, #0x10
	asrs r3, r1, #0x10
	movs r2, #6
	ldrsh r0, [r6, r2]
	subs r0, r3, r0
	lsls r0, r0, #0x19
	lsrs r2, r0, #0x18
	adds r5, r1, #0
	cmp r2, #2
	bhi _080F284E
	lsls r0, r3, #1
	add r0, sp
	movs r1, #0
	ldrsh r0, [r0, r1]
	lsls r0, r0, #1
	add r0, r8
	ldrh r0, [r0]
	lsls r0, r0, #1
	add r0, sb
	ldrh r1, [r0]
	ldr r0, _080F2934 @ =gStringData
	adds r4, r1, r0
	movs r3, #0
	ldr r1, _080F2918 @ =gMsgWin+8
	ldrb r0, [r1, #6]
	cmp r0, #0
	bne _080F2832
	ldrb r0, [r1, #4]
	cmp r0, #1
	bne _080F2834
_080F2832:
	movs r3, #1
_080F2834:
	lsls r0, r3, #3
	subs r0, r0, r3
	movs r1, #0xa
	subs r1, r1, r0
	ldr r0, _080F2918 @ =gMsgWin+8
	lsls r2, r2, #0x18
	asrs r2, r2, #0x18
	adds r2, #2
	ldrb r0, [r0, #5]
	adds r2, r2, r0
	adds r0, r4, #0
	bl TextPrinter_Print
_080F284E:
	movs r2, #0x80
	lsls r2, r2, #9
	adds r0, r5, r2
	lsrs r3, r0, #0x10
	cmp r0, r7
	blt _080F27F6
_080F285A:
	ldr r0, _080F292C @ =StringOfsTable
	ldrh r1, [r0]
	ldr r0, _080F2934 @ =gStringData
	adds r3, r1, r0
	movs r2, #0
	ldr r0, _080F2918 @ =gMsgWin+8
	ldrb r1, [r0, #6]
	adds r4, r0, #0
	cmp r1, #0
	bne _080F2874
	ldrb r0, [r4, #4]
	cmp r0, #1
	bne _080F2876
_080F2874:
	movs r2, #1
_080F2876:
	lsls r0, r2, #3
	subs r0, r0, r2
	movs r1, #8
	subs r1, r1, r0
	movs r5, #4
	ldrsh r2, [r6, r5]
	movs r5, #6
	ldrsh r0, [r6, r5]
	subs r2, r2, r0
	lsls r2, r2, #1
	adds r2, #2
	ldrb r0, [r4, #5]
	adds r2, r2, r0
	adds r0, r3, #0
	bl TextPrinter_Print
	ldrh r0, [r6, #8]
	adds r0, #1
	strh r0, [r6, #8]
	movs r1, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080F2906
	movs r1, #6
	ldrsh r0, [r6, r1]
	cmp r0, #0
	beq _080F28D2
	ldr r3, _080F2938 @ =Unicode_CursorUp
	movs r1, #0
	ldrb r0, [r4, #6]
	cmp r0, #0
	bne _080F28BC
	ldrb r0, [r4, #4]
	cmp r0, #1
	bne _080F28BE
_080F28BC:
	movs r1, #1
_080F28BE:
	lsls r0, r1, #3
	subs r0, r0, r1
	movs r1, #0x1c
	subs r1, r1, r0
	ldr r0, _080F2918 @ =gMsgWin+8
	ldrb r2, [r0, #5]
	adds r2, #2
	adds r0, r3, #0
	bl TextPrinter_PrintJIS
_080F28D2:
	movs r2, #6
	ldrsh r1, [r6, r2]
	asrs r0, r7, #0x10
	subs r0, #2
	cmp r1, r0
	bge _080F2906
	ldr r3, _080F293C @ =Unicode_CursorDown
	movs r2, #0
	ldr r0, _080F2918 @ =gMsgWin+8
	ldrb r1, [r0, #6]
	adds r4, r0, #0
	cmp r1, #0
	bne _080F28F2
	ldrb r0, [r4, #4]
	cmp r0, #1
	bne _080F28F4
_080F28F2:
	movs r2, #1
_080F28F4:
	lsls r0, r2, #3
	subs r0, r0, r2
	movs r1, #0x1c
	subs r1, r1, r0
	ldrb r2, [r4, #5]
	adds r2, #5
	adds r0, r3, #0
	bl TextPrinter_PrintJIS
_080F2906:
	ldrh r1, [r6, #0xa]
	movs r5, #0xa
	ldrsh r0, [r6, r5]
	cmp r0, #0
	beq _080F2940
	subs r0, r1, #1
	strh r0, [r6, #0xa]
	b _080F2BF8
	.align 2, 0
_080F2918: .4byte gMsgWin+8
_080F291C: .4byte 0x00000F07
_080F2920: .4byte gStageDiskManager
_080F2924: .4byte SunkenSecretDisks
_080F2928: .4byte gInput
_080F292C: .4byte StringOfsTable
_080F2930: .4byte sSearchItemNames
_080F2934: .4byte gStringData
_080F2938: .4byte Unicode_CursorUp
_080F293C: .4byte Unicode_CursorDown
_080F2940:
	ldr r0, _080F2964 @ =gInput
	ldrh r1, [r0, #4]
	movs r4, #2
	adds r0, r4, #0
	ands r0, r1
	cmp r0, #0
	beq _080F296C
	movs r0, #3
	bl PlaySound
	ldr r2, _080F2968 @ =gMsgWin+8
	ldrh r1, [r2]
	movs r0, #8
	orrs r0, r1
	strh r0, [r2]
	movs r0, #3
	b _080F2BF6
	.align 2, 0
_080F2964: .4byte gInput
_080F2968: .4byte gMsgWin+8
_080F296C:
	movs r0, #1
	ands r0, r1
	cmp r0, #0
	bne _080F2976
	b _080F2BF8
_080F2976:
	movs r0, #2
	bl PlaySound
	ldr r2, _080F29A4 @ =gMsgWin+8
	ldrh r1, [r2]
	movs r0, #8
	orrs r0, r1
	movs r1, #2
	orrs r0, r1
	strh r0, [r2]
	ldr r0, _080F29A8 @ =gStageRun
	movs r1, #0xaa
	lsls r1, r1, #1
	adds r0, r0, r1
	str r4, [r0]
	movs r2, #4
	ldrsh r0, [r6, r2]
	lsls r0, r0, #1
	add r0, sp
	ldrh r0, [r0]
	strh r0, [r6, #4]
	movs r0, #5
	b _080F2BF6
	.align 2, 0
_080F29A4: .4byte gMsgWin+8
_080F29A8: .4byte gStageRun
_080F29AC:
	ldr r0, _080F29FC @ =gMsgWin+8
	ldrh r0, [r0, #2]
	cmp r0, #0
	beq _080F29BA
	cmp r0, #4
	beq _080F29BA
	b _080F2BF8
_080F29BA:
	movs r0, #0x97
	bl RemovePaletteAnimation
	movs r0, #0x98
	bl RemovePaletteAnimation
	ldr r4, _080F2A00 @ =gStageTilesetOffsets+12
	ldr r0, [r4]
	ldr r5, _080F2A04 @ =gSnowTilesetGraphics+36
	adds r0, r0, r5
	movs r1, #0x80
	lsls r1, r1, #7
	bl LoadGraphic
	ldr r0, [r4]
	ldr r1, _080F2A08 @ =gSnowTilesetGraphics+48
	adds r0, r0, r1
	movs r1, #0
	bl LoadPalette
	ldrb r0, [r6, #3]
	adds r0, #1
	strb r0, [r6, #3]
_080F29E8:
	ldr r2, _080F29FC @ =gMsgWin+8
	ldrh r0, [r2, #2]
	cmp r0, #0
	beq _080F2A0C
_080F29F0:
	ldrh r1, [r2]
	movs r0, #2
	orrs r0, r1
	strh r0, [r2]
	b _080F2BF8
	.align 2, 0
_080F29FC: .4byte gMsgWin+8
_080F2A00: .4byte gStageTilesetOffsets+12
_080F2A04: .4byte gSnowTilesetGraphics+36
_080F2A08: .4byte gSnowTilesetGraphics+48
_080F2A0C:
	movs r1, #0x80
	lsls r1, r1, #3
	adds r0, r6, #0
	bl SetGameMode
	b _080F2BF8
_080F2A18:
	ldr r5, _080F2A88 @ =gStageRun
	movs r2, #0xaa
	lsls r2, r2, #1
	adds r2, r2, r5
	mov sb, r2
	ldr r7, [r2]
	cmp r7, #0
	beq _080F2A2A
	b _080F2BF8
_080F2A2A:
	ldr r1, _080F2A8C @ =gSpawnManager
	ldr r0, _080F2A90 @ =0x0000020E
	adds r1, r1, r0
	ldrh r2, [r1]
	movs r0, #1
	orrs r0, r2
	strh r0, [r1]
	ldrb r0, [r6, #4]
	bl SunkenLibrary_GetRoomCoord
	mov r8, r0
	adds r4, r5, #0
	adds r4, #0xe8
	adds r0, r4, #0
	movs r1, #3
	bl Camera_SetMode
	movs r0, #8
	strb r0, [r4, #0x19]
	strh r7, [r4, #0x22]
	mov r1, r8
	str r1, [r4, #0x48]
	movs r2, #0x90
	lsls r2, r2, #1
	adds r1, r5, r2
	mov r2, r8
	ldr r0, [r2]
	str r0, [r1]
	ldr r0, [r2, #4]
	str r0, [r1, #4]
	movs r1, #0x9a
	lsls r1, r1, #1
	adds r0, r5, r1
	str r7, [r0]
	movs r2, #0x9e
	lsls r2, r2, #1
	adds r0, r5, r2
	str r7, [r0]
	movs r0, #1
	mov r5, sb
	str r0, [r5]
	ldr r1, _080F2A94 @ =0x00000ECC
	adds r0, r6, r1
	str r7, [r0]
	ldrb r0, [r6, #3]
	adds r0, #1
	b _080F2BF6
	.align 2, 0
_080F2A88: .4byte gStageRun
_080F2A8C: .4byte gSpawnManager
_080F2A90: .4byte 0x0000020E
_080F2A94: .4byte 0x00000ECC
_080F2A98:
	ldr r0, _080F2AE0 @ =gBlendRegBuffer
	movs r1, #0x80
	lsls r1, r1, #5
	strh r1, [r0, #2]
	ldr r2, _080F2AE4 @ =0x00000ECC
	adds r4, r6, r2
	ldr r0, [r4]
	cmp r0, #0
	bne _080F2AB8
	ldrb r0, [r6, #4]
	bl SunkenLibrary_GetRoomCoord
	movs r1, #0x18
	bl CreateScriptActor
	str r0, [r4]
_080F2AB8:
	ldr r0, _080F2AE8 @ =gStageRun
	movs r5, #0xaa
	lsls r5, r5, #1
	adds r0, r0, r5
	ldr r0, [r0]
	cmp r0, #0
	beq _080F2AC8
	b _080F2BF8
_080F2AC8:
	ldr r1, _080F2AEC @ =AfterSearchMsgIDs
	movs r2, #4
	ldrsh r0, [r6, r2]
	lsls r0, r0, #1
	adds r0, r0, r1
	ldrh r0, [r0]
	bl MsgWin_ShowMessage
	ldrb r0, [r6, #3]
	adds r0, #1
	b _080F2BF6
	.align 2, 0
_080F2AE0: .4byte gBlendRegBuffer
_080F2AE4: .4byte 0x00000ECC
_080F2AE8: .4byte gStageRun
_080F2AEC: .4byte AfterSearchMsgIDs
_080F2AF0:
	ldr r1, _080F2B14 @ =gBlendRegBuffer
	movs r0, #0x80
	lsls r0, r0, #5
	strh r0, [r1, #2]
	ldr r0, _080F2B18 @ =gMsgWin+8
	ldrh r0, [r0, #2]
	cmp r0, #0
	bne _080F2BF8
	ldr r0, _080F2B1C @ =gStageRun
	movs r5, #0xaa
	lsls r5, r5, #1
	adds r0, r0, r5
	movs r1, #2
	str r1, [r0]
	ldrb r0, [r6, #3]
	adds r0, #1
	b _080F2BF6
	.align 2, 0
_080F2B14: .4byte gBlendRegBuffer
_080F2B18: .4byte gMsgWin+8
_080F2B1C: .4byte gStageRun
_080F2B20:
	ldr r1, _080F2BC8 @ =gBlendRegBuffer
	movs r0, #0x80
	lsls r0, r0, #5
	strh r0, [r1, #2]
	ldr r7, _080F2BCC @ =gStageRun
	movs r0, #0xaa
	lsls r0, r0, #1
	adds r0, r0, r7
	mov sl, r0
	ldr r5, [r0]
	cmp r5, #0
	bne _080F2BF8
	ldr r1, [r7, #0x20]
	mov sb, r1
	movs r2, #0x54
	add r2, sb
	mov r8, r2
	ldr r1, _080F2BD0 @ =0x00000ECC
	adds r0, r6, r1
	ldr r2, [r0]
	cmp r2, #0
	beq _080F2B84
	ldrb r1, [r2, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r2, #0xa]
	adds r0, r2, #0
	adds r0, #0x8c
	str r5, [r0]
	adds r0, #4
	str r5, [r0]
	adds r1, r2, #0
	adds r1, #0x94
	movs r0, #0
	strb r0, [r1]
	ldrb r1, [r2, #0xa]
	movs r0, #0xfb
	ands r0, r1
	strb r0, [r2, #0xa]
	ldr r1, _080F2BD4 @ =gSolidFnTable
	ldrb r0, [r2, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #3
	str r1, [r2, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #0xc]
	str r0, [r2, #0x14]
_080F2B84:
	adds r4, r7, #0
	adds r4, #0xe8
	adds r0, r4, #0
	movs r1, #6
	bl Camera_SetMode
	movs r0, #8
	strb r0, [r4, #0x19]
	strh r5, [r4, #0x22]
	mov r2, r8
	str r2, [r4, #0x48]
	movs r0, #0x90
	lsls r0, r0, #1
	adds r1, r7, r0
	mov r2, sb
	ldr r0, [r2, #0x54]
	str r0, [r1]
	mov r2, r8
	ldr r0, [r2, #4]
	str r0, [r1, #4]
	movs r1, #0x9a
	lsls r1, r1, #1
	adds r0, r7, r1
	str r5, [r0]
	movs r2, #0x9e
	lsls r2, r2, #1
	adds r0, r7, r2
	str r5, [r0]
	movs r0, #1
	mov r5, sl
	str r0, [r5]
	ldrb r0, [r6, #3]
	adds r0, #1
	b _080F2BF6
	.align 2, 0
_080F2BC8: .4byte gBlendRegBuffer
_080F2BCC: .4byte gStageRun
_080F2BD0: .4byte 0x00000ECC
_080F2BD4: .4byte gSolidFnTable
_080F2BD8:
	ldr r0, _080F2C14 @ =gStageRun
	movs r1, #0xaa
	lsls r1, r1, #1
	adds r0, r0, r1
	ldr r0, [r0]
	cmp r0, #0
	bne _080F2BF8
	ldr r1, _080F2C18 @ =gSpawnManager
	ldr r2, _080F2C1C @ =0x0000020E
	adds r1, r1, r2
	ldrh r2, [r1]
	ldr r0, _080F2C20 @ =0x0000FFFE
	ands r0, r2
	strh r0, [r1]
	movs r0, #1
_080F2BF6:
	strb r0, [r6, #3]
_080F2BF8:
	movs r0, #0x97
	bl StepPaletteAnimation
	movs r0, #0x98
	bl StepPaletteAnimation
	add sp, #0x20
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080F2C14: .4byte gStageRun
_080F2C18: .4byte gSpawnManager
_080F2C1C: .4byte 0x0000020E
_080F2C20: .4byte 0x0000FFFE
