	push {r4, r5, r6, r7, lr}
	sub sp, #8
	adds r5, r0, #0
	adds r1, r5, #0
	adds r1, #0x54
	adds r2, r5, #0
	adds r2, #0x5c
	bl WeilLabo_SetOmegaZX
	ldr r0, _08060C04 @ =gWorld
	ldr r1, _08060C08 @ =0x0002D025
	adds r0, r0, r1
	movs r4, #0
	strb r4, [r0]
	ldrb r1, [r5, #0xa]
	movs r0, #0xfe
	ands r0, r1
	strb r0, [r5, #0xa]
	ldr r1, _08060C0C @ =sOmegaZXHitboxDefs
	adds r0, r5, #0
	movs r2, #0x60
	bl ResetBossBody
	ldr r1, _08060C10 @ =OmegaZX_OnHit
	adds r0, r5, #0
	adds r0, #0x74
	str r1, [r0, #0x24]
	adds r0, #0x40
	strb r4, [r0]
	adds r1, r5, #0
	adds r1, #0xb5
	movs r0, #0xff
	strb r0, [r1]
	adds r1, #1
	strb r0, [r1]
	adds r3, r5, #0
	adds r3, #0xbc
	str r4, [r3]
	adds r0, r5, #0
	adds r0, #0xb7
	strb r4, [r0]
	adds r0, #9
	movs r1, #0
	mov ip, r1
	strh r4, [r0]
	adds r0, #2
	strh r4, [r0]
	ldr r0, [r5, #0x58]
	ldr r1, _08060C14 @ =0xFFFFB000
	adds r7, r0, r1
	ldr r0, _08060C18 @ =gStageRun+232
	ldr r0, [r0, #0x3c]
	ldr r1, _08060C1C @ =0x00003FFF
	adds r7, r0, r1
	ldr r1, _08060C20 @ =0xFFFFD800
	adds r0, r7, r1
	str r0, [r5, #0x58]
	adds r2, r5, #0
	adds r2, #0xb8
	str r0, [r2]
	ldr r0, [r5, #0x58]
	movs r1, #0xb4
	lsls r1, r1, #8
	adds r0, r0, r1
	str r0, [r5, #0x58]
	ldr r0, [r5, #0x54]
	ldr r1, [r5, #0x58]
	str r0, [r5, #0x5c]
	str r1, [r5, #0x60]
	ldr r0, [r2]
	str r0, [r5, #0x68]
	ldr r0, [r5, #0x54]
	str r0, [r5, #0x64]
	str r4, [r5, #0x2c]
	str r4, [r3]
	adds r0, r5, #0
	adds r0, #0xc4
	str r4, [r0]
	adds r0, #8
	str r4, [r0]
	ldrb r0, [r5, #0x10]
	cmp r0, #0
	bne _08060C28
	ldr r1, _08060C24 @ =gBossFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #1
	str r1, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #4]
	str r0, [r5, #0x14]
	mov r0, ip
	strb r0, [r5, #0xd]
	strb r0, [r5, #0xe]
	strb r0, [r5, #0xf]
	b _08060C44
	.align 2, 0
_08060C04: .4byte gWorld
_08060C08: .4byte 0x0002D025
_08060C0C: .4byte sOmegaZXHitboxDefs
_08060C10: .4byte OmegaZX_OnHit
_08060C14: .4byte 0xFFFFB000
_08060C18: .4byte gStageRun+232
_08060C1C: .4byte 0x00003FFF
_08060C20: .4byte 0xFFFFD800
_08060C24: .4byte gBossFnTable
_08060C28:
	ldr r1, _08060CA0 @ =gBossFnTable
	ldrb r0, [r5, #9]
	lsls r0, r0, #2
	adds r0, r0, r1
	movs r1, #1
	str r1, [r5, #0xc]
	ldr r0, [r0]
	ldr r0, [r0, #4]
	str r0, [r5, #0x14]
	movs r0, #3
	strb r0, [r5, #0xd]
	mov r1, ip
	strb r1, [r5, #0xe]
	strb r1, [r5, #0xf]
_08060C44:
	mov r0, sp
	movs r1, #0
	adds r2, r5, #0
	bl CreateOmegaZX_X
	mov r0, sp
	movs r1, #1
	adds r2, r5, #0
	bl CreateOmegaZX_X
	mov r0, sp
	movs r1, #2
	adds r2, r5, #0
	bl CreateOmegaZX_X
	adds r1, r5, #0
	adds r1, #0xcc
	str r0, [r1]
	movs r4, #0xb0
	lsls r4, r4, #2
	movs r0, #0xa7
	adds r1, r4, #0
	bl StartPaletteAnimation
	movs r1, #0xb8
	lsls r1, r1, #2
	movs r0, #0xa8
	bl StartPaletteAnimation
	movs r1, #0xc0
	lsls r1, r1, #2
	movs r0, #0xa9
	bl StartPaletteAnimation
	movs r0, #0xaa
	adds r1, r4, #0
	bl StartPaletteAnimation
	adds r0, r5, #0
	bl OmegaZX_Update
	add sp, #8
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_08060CA0: .4byte gBossFnTable
