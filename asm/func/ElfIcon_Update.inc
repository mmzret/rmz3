	push {r4, r5, r6, r7, lr}
	mov r7, r8
	push {r7}
	adds r4, r0, #0
	ldr r7, [r4, #0x28]
	ldr r1, _080E7F6C @ =0x000064AC
	adds r0, r7, r1
	ldr r0, [r0]
	mov r8, r0
	ldr r2, _080E7F70 @ =0x00000DFC
	adds r5, r7, r2
	ldrb r0, [r5, #0xf]
	movs r6, #0xfc
	ands r6, r0
	cmp r6, #0
	beq _080E7F78
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
	movs r1, #0xfd
	ands r0, r1
	strb r0, [r4, #0xa]
	ldr r1, _080E7F74 @ =gWidgetFnTable
	ldrb r0, [r4, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #3
	str r1, [r4, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #0xc]
	str r0, [r4, #0x14]
	b _080E81E0
	.align 2, 0
_080E7F6C: .4byte 0x000064AC
_080E7F70: .4byte 0x00000DFC
_080E7F74: .4byte gWidgetFnTable
_080E7F78:
	adds r0, r4, #0
	movs r1, #0xb
	bl _ForceEntityPalette
	ldrb r0, [r4, #0xd]
	cmp r0, #1
	bne _080E7F88
	b _080E8118
_080E7F88:
	cmp r0, #1
	bgt _080E7F92
	cmp r0, #0
	beq _080E7FA0
	b _080E81E0
_080E7F92:
	cmp r0, #2
	bne _080E7F98
	b _080E81A4
_080E7F98:
	cmp r0, #3
	bne _080E7F9E
	b _080E81C2
_080E7F9E:
	b _080E81E0
_080E7FA0:
	ldrb r1, [r4, #0xa]
	movs r0, #0xfe
	ands r0, r1
	strb r0, [r4, #0xa]
	ldrb r0, [r7, #3]
	cmp r0, #0
	bne _080E8050
	ldrb r0, [r5, #7]
	cmp r0, #0
	bne _080E7FBE
	mov r2, r8
	adds r2, #0xb4
	ldrb r0, [r2]
	cmp r0, #0xff
	bne _080E7FD6
_080E7FBE:
	ldr r0, _080E8038 @ =0x00000DFC
	adds r5, r7, r0
	ldrb r0, [r5, #7]
	cmp r0, #1
	beq _080E7FCA
	b _080E81E0
_080E7FCA:
	mov r2, r8
	adds r2, #0xb4
	ldrb r0, [r2, #1]
	cmp r0, #0xff
	bne _080E7FD6
	b _080E81E0
_080E7FD6:
	adds r3, r0, #0
	ldr r2, _080E803C @ =sElfMugshotIDs
	adds r2, r3, r2
	ldr r0, _080E8040 @ =gElfFlags
	ldr r0, [r0]
	adds r0, r0, r3
	ldr r1, [r0]
	lsls r1, r1, #0x1b
	lsrs r1, r1, #0x1e
	ldrb r0, [r2]
	subs r0, r0, r1
	strb r0, [r4, #0x10]
	ldrb r1, [r4, #0x10]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #2
	ldr r1, _080E8044 @ =gElfMugshotGraphics
	adds r0, r0, r1
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	ldr r1, _080E8048 @ =0x0000035F
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #9
	adds r1, r1, r2
	bl RequestGraphicTransfer
	ldrb r1, [r4, #0x10]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #2
	ldr r1, _080E804C @ =gElfMugshotGraphics+12
	adds r0, r0, r1
	ldrb r2, [r0, #7]
	movs r1, #0xb
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #2
	adds r1, r1, r2
	bl LoadPalette
	ldrb r0, [r5, #7]
	strb r0, [r4, #0x10]
	movs r0, #3
	strb r0, [r4, #0xd]
	b _080E81E0
	.align 2, 0
_080E8038: .4byte 0x00000DFC
_080E803C: .4byte sElfMugshotIDs
_080E8040: .4byte gElfFlags
_080E8044: .4byte gElfMugshotGraphics
_080E8048: .4byte 0x0000035F
_080E804C: .4byte gElfMugshotGraphics+12
_080E8050:
	cmp r0, #2
	bne _080E80AC
	ldrb r0, [r5, #8]
	strb r0, [r4, #0x10]
	ldrb r1, [r5, #8]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #2
	ldr r1, _080E80A0 @ =gCyberElfCategoryIcons
	adds r0, r0, r1
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	ldr r1, _080E80A4 @ =0x0000035F
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #9
	adds r1, r1, r2
	bl RequestGraphicTransfer
	ldrb r1, [r5, #8]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #2
	ldr r1, _080E80A8 @ =gCyberElfCategoryIcons+12
	adds r0, r0, r1
	ldrb r2, [r0, #7]
	movs r1, #0xb
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #2
	adds r1, r1, r2
	bl LoadPalette
	ldrb r0, [r4, #0xd]
	adds r0, #2
	strb r0, [r4, #0xd]
	b _080E81E0
	.align 2, 0
_080E80A0: .4byte gCyberElfCategoryIcons
_080E80A4: .4byte 0x0000035F
_080E80A8: .4byte gCyberElfCategoryIcons+12
_080E80AC:
	cmp r0, #3
	beq _080E80B2
	b _080E81E0
_080E80B2:
	ldrb r0, [r5, #9]
	adds r0, r5, r0
	ldrb r3, [r0]
	ldr r2, _080E8178 @ =sElfMugshotIDs
	adds r2, r3, r2
	ldr r0, _080E817C @ =gElfFlags
	ldr r0, [r0]
	adds r0, r0, r3
	ldr r1, [r0]
	lsls r1, r1, #0x1b
	lsrs r1, r1, #0x1e
	ldrb r0, [r2]
	subs r0, r0, r1
	strb r0, [r4, #0x10]
	cmp r3, #0xff
	bne _080E80D4
	b _080E81E0
_080E80D4:
	ldrb r1, [r4, #0x10]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #2
	ldr r1, _080E8180 @ =gElfMugshotGraphics
	adds r0, r0, r1
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	ldr r1, _080E8184 @ =0x0000035F
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #9
	adds r1, r1, r2
	bl RequestGraphicTransfer
	ldrb r1, [r4, #0x10]
	lsls r0, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #2
	ldr r1, _080E8188 @ =gElfMugshotGraphics+12
	adds r0, r0, r1
	ldrb r2, [r0, #7]
	movs r1, #0xb
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #2
	adds r1, r1, r2
	bl LoadPalette
	ldrb r0, [r4, #0xd]
	adds r0, #1
	strb r0, [r4, #0xd]
_080E8118:
	ldrb r0, [r4, #0xa]
	movs r1, #1
	orrs r1, r0
	strb r1, [r4, #0xa]
	adds r0, r4, #0
	bl Entity_UpdateMotion
	ldrb r0, [r7, #3]
	cmp r0, #3
	bne _080E819E
	ldr r1, _080E818C @ =0x00000DFC
	adds r0, r7, r1
	ldrb r1, [r0, #9]
	adds r0, r0, r1
	ldrb r3, [r0]
	ldr r0, _080E8178 @ =sElfMugshotIDs
	adds r0, r3, r0
	ldrb r1, [r0]
	ldr r0, _080E817C @ =gElfFlags
	ldr r2, [r0]
	adds r2, r2, r3
	ldr r0, [r2]
	lsls r0, r0, #0x1b
	lsrs r0, r0, #0x1e
	subs r1, r1, r0
	lsls r1, r1, #0x10
	lsrs r5, r1, #0x10
	ldrb r1, [r2]
	movs r0, #2
	ands r0, r1
	cmp r0, #0
	beq _080E8198
	mov r0, r8
	adds r0, #0xb4
	ldrb r0, [r0, #0x1a]
	cmp r0, #2
	bne _080E8190
	adds r0, r3, #0
	bl CyberElf_IsPermanent
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _080E8198
	adds r0, r4, #0
	movs r1, #0xc
	bl _ForceEntityPalette
	b _080E8198
	.align 2, 0
_080E8178: .4byte sElfMugshotIDs
_080E817C: .4byte gElfFlags
_080E8180: .4byte gElfMugshotGraphics
_080E8184: .4byte 0x0000035F
_080E8188: .4byte gElfMugshotGraphics+12
_080E818C: .4byte 0x00000DFC
_080E8190:
	adds r0, r4, #0
	movs r1, #0xc
	bl _ForceEntityPalette
_080E8198:
	ldrb r0, [r4, #0x10]
	cmp r0, r5
	beq _080E81E0
_080E819E:
	movs r0, #0
	strb r0, [r4, #0xd]
	b _080E81E0
_080E81A4:
	ldrb r0, [r4, #0xa]
	movs r1, #1
	orrs r1, r0
	strb r1, [r4, #0xa]
	adds r0, r4, #0
	bl Entity_UpdateMotion
	ldrb r0, [r7, #3]
	cmp r0, #2
	bne _080E81DE
	ldrb r0, [r4, #0x10]
	ldrb r5, [r5, #8]
	cmp r0, r5
	beq _080E81E0
	b _080E81DE
_080E81C2:
	ldrb r0, [r4, #0xa]
	movs r1, #1
	orrs r1, r0
	strb r1, [r4, #0xa]
	adds r0, r4, #0
	bl Entity_UpdateMotion
	ldrb r0, [r4, #0x10]
	ldrb r5, [r5, #7]
	cmp r0, r5
	bne _080E81DE
	ldrb r0, [r7, #3]
	cmp r0, #0
	beq _080E81E0
_080E81DE:
	strb r6, [r4, #0xd]
_080E81E0:
	pop {r3}
	mov r8, r3
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
