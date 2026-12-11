	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0xc
	adds r7, r0, #0
	ldr r1, _080F4084 @ =0x000064AC
	adds r0, r7, r1
	ldr r0, [r0]
	str r0, [sp]
	bl Player_GetMaxHP
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	ldr r4, [sp]
	adds r4, #0xa4
	movs r2, #0
	ldrsh r1, [r4, r2]
	cmp r0, r1
	bge _080F3DD2
	ldr r0, [sp]
	bl Player_GetMaxHP
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	strh r0, [r4]
_080F3DD2:
	ldr r3, _080F4088 @ =0x00000DCC
	adds r2, r7, r3
	movs r3, #0
	strb r3, [r2]
	strb r3, [r2, #2]
	movs r0, #0xff
	strb r0, [r2, #3]
	strb r3, [r2, #4]
	strb r3, [r2, #5]
	strb r3, [r2, #0xe]
	ldr r0, [sp]
	adds r0, #0xb4
	ldrb r1, [r0, #0x10]
	strb r1, [r2, #0x10]
	ldrb r1, [r0, #0x1a]
	str r0, [sp, #4]
	cmp r1, #2
	bne _080F3DFA
	movs r0, #7
	strb r0, [r2, #0x10]
_080F3DFA:
	ldr r4, [sp, #4]
	ldrb r0, [r4, #0x1a]
	cmp r0, #1
	bne _080F3E06
	movs r0, #6
	strb r0, [r2, #0x10]
_080F3E06:
	strb r3, [r2, #0x11]
	ldr r0, _080F408C @ =gGraphic_Capcom+(20*20)
	ldr r5, _080F4090 @ =gVideoRegBuffer+6
	ldrh r2, [r5]
	movs r4, #0xc
	adds r1, r4, #0
	ands r1, r2
	lsls r1, r1, #0xc
	bl LoadGraphic
	ldr r0, _080F4094 @ =gGraphic_Capcom+(20*20)+12
	movs r1, #0
	bl LoadPalette
	ldr r0, _080F4098 @ =gGraphic_CodeName
	ldrh r1, [r5]
	ands r4, r1
	lsls r4, r4, #0xc
	adds r1, r4, #0
	bl LoadGraphic
	ldr r0, _080F409C @ =gPalette_CodeName
	movs r1, #0
	bl LoadPalette
	ldr r0, _080F40A0 @ =gBgMapOffsets+(20*4)
	ldr r0, [r0]
	ldr r5, _080F40A4 @ =gBgMapOffsets+(22*4)
	adds r0, r0, r5
	ldr r1, _080F40A8 @ =0x00000ED8
	adds r4, r7, r1
	movs r2, #0xf0
	lsls r2, r2, #1
	adds r1, r4, #0
	bl CpuFastSet
	mov r8, r4
	ldr r0, _080F40AC @ =gScore
	ldr r3, [r0]
	ldrb r6, [r3]
	movs r2, #0xa4
	lsls r2, r2, #1
	adds r0, r6, r2
	movs r4, #0x80
	lsls r4, r4, #7
	adds r2, r4, #0
	orrs r0, r2
	mov r5, r8
	strh r0, [r5, #0x18]
	movs r0, #0xf3
	lsls r0, r0, #4
	adds r1, r7, r0
	movs r4, #0xb4
	lsls r4, r4, #1
	adds r0, r6, r4
	orrs r0, r2
	strh r0, [r1]
	ldrb r1, [r3, #1]
	movs r0, #6
	subs r0, r0, r1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	movs r5, #0xf7
	lsls r5, r5, #4
	adds r1, r7, r5
	subs r4, #0x28
	adds r0, r6, r4
	orrs r0, r2
	strh r0, [r1]
	adds r5, #0x40
	adds r1, r7, r5
	adds r4, #0x20
	adds r0, r6, r4
	orrs r0, r2
	strh r0, [r1]
	ldr r5, [r3, #0xc]
	ldr r1, _080F40B0 @ =0x0020F580
	adds r0, r5, #0
	bl __udivsi3
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldr r0, _080F40B4 @ =0x00000F76
	adds r1, r7, r0
	movs r2, #0xba
	lsls r2, r2, #1
	mov sl, r2
	mov r3, sl
	adds r0, r6, r3
	movs r4, #0xc0
	lsls r4, r4, #7
	mov sb, r4
	mov r2, sb
	orrs r0, r2
	strh r0, [r1]
	ldr r1, _080F40B8 @ =0x00034BC0
	adds r0, r5, #0
	bl __udivsi3
	movs r1, #0xa
	bl __umodsi3
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldr r3, _080F40BC @ =0x00000F78
	adds r1, r7, r3
	mov r4, sl
	adds r0, r6, r4
	mov r2, sb
	orrs r0, r2
	strh r0, [r1]
	movs r1, #0xe1
	lsls r1, r1, #4
	adds r0, r5, #0
	bl __udivsi3
	movs r1, #0x3c
	bl __umodsi3
	adds r4, r0, #0
	movs r1, #0xa
	bl __udivsi3
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldr r3, _080F40C0 @ =0x00000F7C
	adds r1, r7, r3
	mov r2, sl
	adds r0, r6, r2
	mov r3, sb
	orrs r0, r3
	strh r0, [r1]
	adds r0, r4, #0
	movs r1, #0xa
	bl __umodsi3
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldr r4, _080F40C4 @ =0x00000F7E
	adds r1, r7, r4
	mov r2, sl
	adds r0, r6, r2
	mov r3, sb
	orrs r0, r3
	strh r0, [r1]
	adds r0, r5, #0
	movs r1, #0x3c
	bl __udivsi3
	movs r1, #0x3c
	bl __umodsi3
	adds r4, r0, #0
	movs r1, #0xa
	bl __udivsi3
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldr r5, _080F40C8 @ =0x00000F82
	adds r1, r7, r5
	mov r2, sl
	adds r0, r6, r2
	mov r3, sb
	orrs r0, r3
	strh r0, [r1]
	adds r0, r4, #0
	movs r1, #0xa
	bl __umodsi3
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldr r4, _080F40CC @ =0x00000F84
	adds r1, r7, r4
	mov r5, sl
	adds r0, r6, r5
	mov r2, sb
	orrs r0, r2
	strh r0, [r1]
	ldr r3, [sp, #4]
	ldrh r1, [r3, #6]
	ldr r0, _080F40D0 @ =0x000003E7
	cmp r1, r0
	bls _080F3F98
	adds r0, r1, #0
	movs r1, #0xfa
	lsls r1, r1, #2
	bl __udivsi3
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	movs r1, #0xa
	bl __umodsi3
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	adds r4, #6
	adds r1, r7, r4
	adds r0, r6, r5
	mov r5, sb
	orrs r0, r5
	strh r0, [r1]
_080F3F98:
	ldr r1, [sp, #4]
	ldrh r0, [r1, #6]
	cmp r0, #0x63
	bls _080F3FC2
	movs r1, #0x64
	bl __udivsi3
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	movs r1, #0xa
	bl __umodsi3
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldr r2, _080F40D4 @ =0x00000F8C
	adds r1, r7, r2
	mov r3, sl
	adds r0, r6, r3
	mov r4, sb
	orrs r0, r4
	strh r0, [r1]
_080F3FC2:
	ldr r5, [sp, #4]
	ldrh r0, [r5, #6]
	cmp r0, #9
	bls _080F3FEC
	movs r1, #0xa
	bl __udivsi3
	lsls r0, r0, #0x10
	lsrs r0, r0, #0x10
	movs r1, #0xa
	bl __umodsi3
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldr r0, _080F40D8 @ =0x00000F8E
	adds r1, r7, r0
	mov r2, sl
	adds r0, r6, r2
	mov r3, sb
	orrs r0, r3
	strh r0, [r1]
_080F3FEC:
	ldr r4, [sp, #4]
	ldrh r0, [r4, #6]
	movs r1, #0xa
	bl __umodsi3
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	movs r5, #0xf9
	lsls r5, r5, #4
	adds r1, r7, r5
	mov r2, sl
	adds r0, r6, r2
	mov r3, sb
	orrs r0, r3
	strh r0, [r1]
	ldr r0, [sp]
	bl Player_GetBaseMaxHP
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0x14
	bne _080F40E0
	movs r6, #0
	ldr r4, [sp]
	adds r4, #0xbc
	str r4, [sp, #8]
	movs r5, #0x80
	lsls r5, r5, #6
	adds r4, r5, #0
_080F4026:
	lsls r0, r6, #6
	mov r1, r8
	adds r3, r0, r1
	movs r2, #0x89
	lsls r2, r2, #1
	adds r1, r3, r2
	lsls r2, r6, #5
	ldr r5, _080F40DC @ =0x00000109
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8a
	lsls r0, r0, #1
	adds r1, r3, r0
	adds r5, #1
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8b
	lsls r0, r0, #1
	adds r1, r3, r0
	adds r5, #1
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8c
	lsls r0, r0, #1
	adds r1, r3, r0
	subs r5, #4
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8d
	lsls r0, r0, #1
	adds r1, r3, r0
	movs r3, #0x84
	lsls r3, r3, #1
	adds r0, r2, r3
	orrs r0, r4
	strh r0, [r1]
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #1
	bls _080F4026
	b _080F4254
	.align 2, 0
_080F4084: .4byte 0x000064AC
_080F4088: .4byte 0x00000DCC
_080F408C: .4byte gGraphic_Capcom+(20*20)
_080F4090: .4byte gVideoRegBuffer+6
_080F4094: .4byte gGraphic_Capcom+(20*20)+12
_080F4098: .4byte gGraphic_CodeName
_080F409C: .4byte gPalette_CodeName
_080F40A0: .4byte gBgMapOffsets+(20*4)
_080F40A4: .4byte gBgMapOffsets+(22*4)
_080F40A8: .4byte 0x00000ED8
_080F40AC: .4byte gScore
_080F40B0: .4byte 0x0020F580
_080F40B4: .4byte 0x00000F76
_080F40B8: .4byte 0x00034BC0
_080F40BC: .4byte 0x00000F78
_080F40C0: .4byte 0x00000F7C
_080F40C4: .4byte 0x00000F7E
_080F40C8: .4byte 0x00000F82
_080F40CC: .4byte 0x00000F84
_080F40D0: .4byte 0x000003E7
_080F40D4: .4byte 0x00000F8C
_080F40D8: .4byte 0x00000F8E
_080F40DC: .4byte 0x00000109
_080F40E0:
	ldr r0, [sp]
	bl Player_GetBaseMaxHP
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0x18
	bne _080F415C
	movs r6, #0
	ldr r4, [sp]
	adds r4, #0xbc
	str r4, [sp, #8]
	movs r5, #0x80
	lsls r5, r5, #6
	adds r4, r5, #0
_080F40FC:
	lsls r0, r6, #6
	mov r1, r8
	adds r3, r0, r1
	movs r2, #0x89
	lsls r2, r2, #1
	adds r1, r3, r2
	lsls r2, r6, #5
	ldr r5, _080F4158 @ =0x00000109
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8a
	lsls r0, r0, #1
	adds r1, r3, r0
	adds r5, #3
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8b
	lsls r0, r0, #1
	adds r1, r3, r0
	adds r5, #1
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8c
	lsls r0, r0, #1
	adds r1, r3, r0
	adds r5, #1
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8d
	lsls r0, r0, #1
	adds r1, r3, r0
	movs r3, #0x84
	lsls r3, r3, #1
	adds r0, r2, r3
	orrs r0, r4
	strh r0, [r1]
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #1
	bls _080F40FC
	b _080F4254
	.align 2, 0
_080F4158: .4byte 0x00000109
_080F415C:
	ldr r0, [sp]
	bl Player_GetBaseMaxHP
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	cmp r0, #0x1c
	bne _080F41DC
	movs r6, #0
	ldr r4, [sp]
	adds r4, #0xbc
	str r4, [sp, #8]
	movs r5, #0x80
	lsls r5, r5, #6
	adds r4, r5, #0
_080F4178:
	lsls r0, r6, #6
	mov r1, r8
	adds r3, r0, r1
	movs r2, #0x89
	lsls r2, r2, #1
	adds r1, r3, r2
	lsls r2, r6, #5
	ldr r5, _080F41D4 @ =0x00000109
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8a
	lsls r0, r0, #1
	adds r1, r3, r0
	adds r5, #3
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8b
	lsls r0, r0, #1
	adds r1, r3, r0
	adds r5, #3
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8c
	lsls r0, r0, #1
	adds r1, r3, r0
	adds r5, #1
	adds r0, r2, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8d
	lsls r0, r0, #1
	adds r1, r3, r0
	ldr r3, _080F41D8 @ =0x00000111
	adds r0, r2, r3
	orrs r0, r4
	strh r0, [r1]
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #1
	bls _080F4178
	b _080F4254
	.align 2, 0
_080F41D4: .4byte 0x00000109
_080F41D8: .4byte 0x00000111
_080F41DC:
	ldr r0, [sp]
	bl Player_GetBaseMaxHP
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x18
	ldr r4, [sp]
	adds r4, #0xbc
	str r4, [sp, #8]
	cmp r0, #0x20
	bne _080F4254
	movs r6, #0
	movs r5, #0x89
	lsls r5, r5, #1
	mov sb, r5
	movs r0, #0x80
	lsls r0, r0, #6
	adds r4, r0, #0
_080F41FE:
	lsls r0, r6, #6
	mov r1, r8
	adds r2, r0, r1
	mov r3, sb
	adds r1, r2, r3
	lsls r3, r6, #5
	ldr r5, _080F429C @ =0x00000109
	adds r0, r3, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8a
	lsls r0, r0, #1
	adds r1, r2, r0
	adds r5, #3
	adds r0, r3, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8b
	lsls r0, r0, #1
	adds r1, r2, r0
	adds r5, #3
	adds r0, r3, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8c
	lsls r0, r0, #1
	adds r1, r2, r0
	mov r5, sb
	adds r0, r3, r5
	orrs r0, r4
	strh r0, [r1]
	movs r0, #0x8d
	lsls r0, r0, #1
	adds r1, r2, r0
	ldr r2, _080F42A0 @ =0x00000113
	adds r0, r3, r2
	orrs r0, r4
	strh r0, [r1]
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #1
	bls _080F41FE
_080F4254:
	ldr r3, _080F42A4 @ =0x00000ED8
	adds r3, r3, r7
	mov r8, r3
	ldr r0, _080F42A8 @ =gScore
	ldr r2, [r0]
	ldrb r1, [r2, #4]
	mov ip, r0
	cmp r1, #0
	bne _080F42B4
	movs r6, #0
	movs r4, #0x8f
	lsls r4, r4, #1
	mov sb, r4
	ldr r5, _080F42AC @ =gCodenameSuffixTiles
	movs r0, #0xc0
	lsls r0, r0, #2
	adds r4, r0, #0
	ldr r1, _080F42B0 @ =0xFFFFF000
	adds r3, r1, #0
_080F427A:
	lsls r1, r6, #1
	add r1, r8
	add r1, sb
	ldrb r0, [r2, #2]
	lsls r0, r0, #1
	adds r0, r0, r5
	ldrb r0, [r0]
	adds r0, r0, r4
	adds r0, r0, r6
	orrs r0, r3
	strh r0, [r1]
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #7
	bls _080F427A
	b _080F4378
	.align 2, 0
_080F429C: .4byte 0x00000109
_080F42A0: .4byte 0x00000113
_080F42A4: .4byte 0x00000ED8
_080F42A8: .4byte gScore
_080F42AC: .4byte gCodenameSuffixTiles
_080F42B0: .4byte 0xFFFFF000
_080F42B4:
	movs r6, #0
	ldr r3, _080F444C @ =gCodenamePrefixTiles
	mov sl, r3
	movs r4, #0x8f
	lsls r4, r4, #1
	mov sb, r4
	mov r5, sl
	movs r0, #0xc0
	lsls r0, r0, #2
	adds r4, r0, #0
	ldr r1, _080F4450 @ =0xFFFFF000
	adds r3, r1, #0
_080F42CC:
	lsls r1, r6, #1
	add r1, r8
	add r1, sb
	ldrb r0, [r2, #4]
	lsls r0, r0, #1
	adds r0, r0, r5
	ldrb r0, [r0]
	adds r0, r0, r4
	adds r0, r0, r6
	orrs r0, r3
	strh r0, [r1]
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #7
	bls _080F42CC
	mov r3, ip
	ldr r2, [r3]
	ldrb r0, [r2, #4]
	lsls r0, r0, #1
	mov r1, sl
	adds r1, #1
	adds r0, r0, r1
	ldrb r3, [r0]
	ldrb r0, [r2, #2]
	lsls r0, r0, #1
	ldr r5, _080F4454 @ =gCodenameSuffixTiles
	adds r5, #1
	adds r0, r0, r5
	ldrb r4, [r0]
	adds r1, r3, r4
	cmp r1, #9
	ble _080F431A
	subs r1, #9
	lsls r0, r3, #0x18
	asrs r0, r0, #0x18
	subs r0, r0, r1
	lsls r0, r0, #0x18
	lsrs r3, r0, #0x18
_080F431A:
	ldr r1, _080F4458 @ =0x00000DCC
	adds r0, r7, r1
	ldrb r0, [r0]
	lsls r0, r0, #1
	adds r0, r0, r5
	ldrb r0, [r0]
	cmp r0, #8
	bne _080F4330
	adds r0, r3, #1
	lsls r0, r0, #0x18
	lsrs r3, r0, #0x18
_080F4330:
	movs r6, #0
	cmp r6, r4
	bhs _080F4378
	ldr r4, _080F4454 @ =gCodenameSuffixTiles
	mov sl, r4
	adds r4, r2, #0
	mov sb, r5
	movs r5, #0xaf
	lsls r5, r5, #1
	mov ip, r5
_080F4344:
	adds r2, r3, r6
	lsls r2, r2, #1
	add r2, r8
	add r2, ip
	ldrb r0, [r4, #2]
	lsls r0, r0, #1
	add r0, sl
	ldrb r0, [r0]
	movs r5, #0xc0
	lsls r5, r5, #2
	adds r1, r5, #0
	adds r0, r0, r1
	adds r0, r0, r6
	ldr r5, _080F4450 @ =0xFFFFF000
	adds r1, r5, #0
	orrs r0, r1
	strh r0, [r2]
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	ldrb r0, [r4, #2]
	lsls r0, r0, #1
	add r0, sb
	ldrb r0, [r0]
	cmp r6, r0
	blo _080F4344
_080F4378:
	movs r0, #4
	movs r1, #0
	bl StartPaletteAnimation
	ldr r0, _080F4458 @ =0x00000DCC
	adds r4, r7, r0
	ldrb r0, [r4, #0x10]
	cmp r0, #0
	beq _080F43A2
	adds r0, #0xab
	movs r1, #0
	bl StartPaletteAnimation
	ldrb r0, [r4, #0x10]
	adds r0, #0xab
	bl StepPaletteAnimation
	ldrb r0, [r4, #0x10]
	adds r0, #0xab
	bl RemovePaletteAnimation
_080F43A2:
	movs r4, #0x8c
	lsls r4, r4, #1
	ldr r1, _080F445C @ =gObjectGraphics
	mov r8, r1
	adds r0, r4, r1
	ldr r6, _080F4460 @ =gObjectTilenums
	ldrh r1, [r6, #0x1c]
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #9
	adds r1, r1, r2
	bl LoadGraphic
	ldr r3, _080F4464 @ =gObjectGraphics+12
	adds r4, r4, r3
	ldr r5, _080F4468 @ =gObjectPalIDs
	ldrh r1, [r5, #0x1c]
	ldrb r0, [r4, #7]
	subs r1, r1, r0
	lsls r1, r1, #5
	movs r0, #0x80
	lsls r0, r0, #2
	mov sl, r0
	add r1, sl
	adds r0, r4, #0
	bl LoadPalette
	movs r4, #0x96
	lsls r4, r4, #1
	mov r1, r8
	adds r0, r4, r1
	ldrh r1, [r6, #0x1e]
	ldrh r2, [r0, #6]
	lsrs r2, r2, #6
	subs r1, r1, r2
	lsls r1, r1, #5
	movs r2, #0x80
	lsls r2, r2, #9
	adds r1, r1, r2
	bl LoadGraphic
	ldr r3, _080F4464 @ =gObjectGraphics+12
	adds r4, r4, r3
	ldrh r1, [r5, #0x1e]
	ldrb r0, [r4, #7]
	subs r1, r1, r0
	lsls r1, r1, #5
	add r1, sl
	adds r0, r4, #0
	bl LoadPalette
	ldr r4, _080F446C @ =0x00000A14
	add r8, r4
	movs r0, #0x81
	lsls r0, r0, #1
	mov sb, r0
	add r6, sb
	ldrh r1, [r6]
	mov r2, r8
	ldrh r0, [r2, #6]
	lsrs r0, r0, #6
	subs r1, r1, r0
	lsls r1, r1, #5
	movs r3, #0x80
	lsls r3, r3, #9
	adds r1, r1, r3
	mov r0, r8
	bl LoadGraphic
	ldr r0, _080F4464 @ =gObjectGraphics+12
	adds r4, r4, r0
	add r5, sb
	ldrh r1, [r5]
	ldrb r0, [r4, #7]
	subs r1, r1, r0
	lsls r1, r1, #5
	add r1, sl
	adds r0, r4, #0
	bl LoadPalette
	movs r6, #0
	b _080F4480
	.align 2, 0
_080F444C: .4byte gCodenamePrefixTiles
_080F4450: .4byte 0xFFFFF000
_080F4454: .4byte gCodenameSuffixTiles
_080F4458: .4byte 0x00000DCC
_080F445C: .4byte gObjectGraphics
_080F4460: .4byte gObjectTilenums
_080F4464: .4byte gObjectGraphics+12
_080F4468: .4byte gObjectPalIDs
_080F446C: .4byte 0x00000A14
_080F4470:
	adds r0, r7, #0
	adds r1, r6, #0
	movs r2, #0
	bl CreateMenuHPGauge
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
_080F4480:
	ldr r0, [sp]
	bl Player_GetBaseMaxHP
	lsls r0, r0, #0x18
	lsrs r0, r0, #0x1a
	cmp r6, r0
	blo _080F4470
	ldr r1, _080F4664 @ =0x00000DCC
	adds r4, r7, r1
	movs r0, #0
	strb r0, [r4, #0xf]
	adds r0, r7, #0
	movs r1, #0
	movs r2, #0
	bl CreateStatusPageLabel
	ldr r2, [sp, #4]
	ldrb r1, [r2, #0xc]
	adds r0, r7, #0
	movs r2, #0
	movs r3, #0
	bl CreateWeaponIcon
	str r0, [r4, #0x14]
	ldrb r0, [r4, #0xf]
	movs r1, #1
	orrs r0, r1
	strb r0, [r4, #0xf]
	adds r0, r7, #0
	movs r1, #1
	movs r2, #0
	bl CreateStatusPageLabel
	ldr r3, [sp, #4]
	ldrb r1, [r3, #0xd]
	adds r0, r7, #0
	movs r2, #1
	movs r3, #0
	bl CreateWeaponIcon
	str r0, [r4, #0x18]
	ldrb r1, [r4, #0xf]
	movs r0, #2
	orrs r0, r1
	strb r0, [r4, #0xf]
	movs r6, #0
	ldr r5, _080F4664 @ =0x00000DCC
	adds r4, r7, r5
_080F44E0:
	ldr r1, [sp, #8]
	adds r0, r1, r6
	ldrb r0, [r0]
	cmp r0, #0xff
	beq _080F44FA
	ldrb r2, [r4, #0xe]
	adds r0, r7, #0
	adds r1, r6, #0
	bl CreateSubtankIcon
	ldrb r0, [r4, #0xe]
	adds r0, #1
	strb r0, [r4, #0xe]
_080F44FA:
	adds r0, r6, #1
	lsls r0, r0, #0x18
	lsrs r6, r0, #0x18
	cmp r6, #3
	bls _080F44E0
	ldr r2, _080F4664 @ =0x00000DCC
	adds r4, r7, r2
	ldrb r0, [r4, #0xe]
	cmp r0, #0
	beq _080F4520
	adds r0, r7, #0
	movs r1, #2
	movs r2, #0
	bl CreateStatusPageLabel
	ldrb r1, [r4, #0xf]
	movs r0, #4
	orrs r0, r1
	strb r0, [r4, #0xf]
_080F4520:
	ldr r3, [sp, #4]
	ldrb r1, [r3, #0x17]
	movs r0, #2
	ands r0, r1
	cmp r0, #0
	bne _080F453C
	movs r0, #4
	ands r0, r1
	cmp r0, #0
	bne _080F453C
	movs r0, #8
	ands r0, r1
	cmp r0, #0
	beq _080F455C
_080F453C:
	adds r0, r7, #0
	movs r1, #3
	movs r2, #0
	bl CreateStatusPageLabel
	adds r0, r7, #0
	movs r1, #0
	movs r2, #0
	bl CreateArmorIcons
	ldr r4, _080F4664 @ =0x00000DCC
	adds r2, r7, r4
	ldrb r1, [r2, #0xf]
	movs r0, #8
	orrs r0, r1
	strb r0, [r2, #0xf]
_080F455C:
	ldr r5, [sp, #4]
	ldrb r1, [r5, #0x18]
	movs r0, #2
	ands r0, r1
	cmp r0, #0
	bne _080F4588
	movs r0, #4
	ands r0, r1
	cmp r0, #0
	bne _080F4588
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080F4588
	movs r0, #0x20
	ands r0, r1
	cmp r0, #0
	bne _080F4588
	movs r0, #8
	ands r0, r1
	cmp r0, #0
	beq _080F45A8
_080F4588:
	adds r0, r7, #0
	movs r1, #4
	movs r2, #0
	bl CreateStatusPageLabel
	adds r0, r7, #0
	movs r1, #0
	movs r2, #1
	bl CreateArmorIcons
	ldr r0, _080F4664 @ =0x00000DCC
	adds r2, r7, r0
	ldrb r1, [r2, #0xf]
	movs r0, #0x10
	orrs r0, r1
	strb r0, [r2, #0xf]
_080F45A8:
	ldr r2, [sp, #4]
	ldrb r1, [r2, #0x19]
	movs r0, #2
	ands r0, r1
	cmp r0, #0
	bne _080F45E4
	movs r0, #4
	ands r0, r1
	cmp r0, #0
	bne _080F45E4
	movs r0, #8
	ands r0, r1
	cmp r0, #0
	bne _080F45E4
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080F45E4
	movs r0, #0x20
	ands r0, r1
	cmp r0, #0
	bne _080F45E4
	movs r0, #0x40
	ands r0, r1
	cmp r0, #0
	bne _080F45E4
	movs r0, #0x80
	ands r0, r1
	cmp r0, #0
	beq _080F4604
_080F45E4:
	adds r0, r7, #0
	movs r1, #5
	movs r2, #0
	bl CreateStatusPageLabel
	adds r0, r7, #0
	movs r1, #0
	movs r2, #2
	bl CreateArmorIcons
	ldr r3, _080F4664 @ =0x00000DCC
	adds r2, r7, r3
	ldrb r1, [r2, #0xf]
	movs r0, #0x20
	orrs r0, r1
	strb r0, [r2, #0xf]
_080F4604:
	ldr r5, _080F4664 @ =0x00000DCC
	adds r4, r7, r5
	movs r0, #0
	str r0, [r4, #0x20]
	adds r0, r7, #0
	movs r1, #6
	movs r2, #0
	bl CreateStatusPageLabel
	ldrb r1, [r4, #0xf]
	movs r0, #0x40
	orrs r0, r1
	strb r0, [r4, #0xf]
	movs r1, #0x38
	ands r0, r1
	cmp r0, #0
	beq _080F4638
	ldr r1, _080F4668 @ =0x00000ED8
	adds r0, r7, r1
	ldr r2, _080F466C @ =gBgMapOffsets+(24*4)
	ldr r1, [r2]
	adds r1, r1, r2
	movs r2, #0xc
	movs r3, #7
	bl Menu_CopyBgMap
_080F4638:
	ldr r2, _080F4668 @ =0x00000ED8
	adds r0, r7, r2
	ldr r1, _080F4670 @ =gVideoRegBuffer+6
	ldrh r2, [r1]
	movs r1, #0xf8
	lsls r1, r1, #5
	ands r1, r2
	lsls r1, r1, #3
	movs r2, #0x80
	lsls r2, r2, #5
	bl RequestBgMapTransfer
	movs r0, #2
	strb r0, [r7, #2]
	add sp, #0xc
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080F4664: .4byte 0x00000DCC
_080F4668: .4byte 0x00000ED8
_080F466C: .4byte gBgMapOffsets+(24*4)
_080F4670: .4byte gVideoRegBuffer+6
