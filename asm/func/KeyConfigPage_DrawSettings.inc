	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x14
	str r0, [sp]
	adds r5, r1, #0
	ldr r1, _080F63C4 @ =0x000064AC
	adds r0, r0, r1
	ldr r6, [r0]
	movs r4, #0
	ldr r2, _080F63C8 @ =gKeyConfigRowPals
	mov sl, r2
	ldr r0, _080F63CC @ =0x00000FFF
	mov sb, r0
	ldr r1, _080F63D0 @ =gKeyConfigOptionPals
	mov r8, r1
	movs r2, #0xd8
	adds r2, r2, r6
	mov ip, r2
	mov r7, ip
_080F6178:
	lsls r3, r4, #1
	adds r3, r3, r5
	adds r3, #0xcc
	ldrh r0, [r3]
	mov r2, sb
	ands r2, r0
	ldrb r1, [r7]
	lsls r0, r1, #1
	adds r0, r0, r1
	add r0, r8
	ldrb r0, [r0]
	lsls r0, r0, #0xc
	orrs r2, r0
	strh r2, [r3]
	adds r0, r4, #1
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	cmp r4, #4
	bls _080F6178
	movs r4, #0
	movs r0, #0xd9
	adds r0, r0, r6
	mov sb, r0
	movs r1, #0x88
	lsls r1, r1, #2
	adds r1, r6, r1
	str r1, [sp, #0xc]
	movs r2, #0x87
	lsls r2, r2, #2
	adds r2, r6, r2
	str r2, [sp, #4]
	ldr r0, _080F63D4 @ =0x0000021E
	adds r0, r6, r0
	str r0, [sp, #8]
	ldr r1, _080F63D8 @ =0x00000222
	adds r1, r6, r1
	str r1, [sp, #0x10]
	ldr r2, _080F63CC @ =0x00000FFF
	mov r8, r2
	ldr r7, _080F63DC @ =gKeyConfigOptionPals+1
	mov r6, ip
_080F61CA:
	lsls r3, r4, #1
	adds r3, r3, r5
	adds r3, #0xda
	ldrh r0, [r3]
	mov r2, r8
	ands r2, r0
	ldrb r1, [r6]
	lsls r0, r1, #1
	adds r0, r0, r1
	adds r0, r0, r7
	ldrb r0, [r0]
	lsls r0, r0, #0xc
	orrs r2, r0
	strh r2, [r3]
	adds r0, r4, #1
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	cmp r4, #4
	bls _080F61CA
	movs r4, #0
	ldr r0, _080F63CC @ =0x00000FFF
	mov r8, r0
	ldr r7, _080F63E0 @ =gKeyConfigOptionPals+2
	mov r6, ip
_080F61FA:
	lsls r3, r4, #1
	adds r3, r3, r5
	adds r3, #0xe8
	ldrh r0, [r3]
	mov r2, r8
	ands r2, r0
	ldrb r1, [r6]
	lsls r0, r1, #1
	adds r0, r0, r1
	adds r0, r0, r7
	ldrb r0, [r0]
	lsls r0, r0, #0xc
	orrs r2, r0
	strh r2, [r3]
	adds r0, r4, #1
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	cmp r4, #3
	bls _080F61FA
	movs r4, #0
	ldr r1, _080F63E4 @ =0x0000030A
	mov r8, r1
	ldr r2, _080F63CC @ =0x00000FFF
	mov ip, r2
	ldr r7, _080F63D0 @ =gKeyConfigOptionPals
	mov r6, sb
_080F622E:
	lsls r3, r4, #1
	adds r3, r3, r5
	add r3, r8
	ldrh r0, [r3]
	mov r2, ip
	ands r2, r0
	ldrb r1, [r6]
	lsls r0, r1, #1
	adds r0, r0, r1
	adds r0, r0, r7
	ldrb r0, [r0]
	lsls r0, r0, #0xc
	orrs r2, r0
	strh r2, [r3]
	adds r0, r4, #1
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	cmp r4, #4
	bls _080F622E
	movs r4, #0
	movs r0, #0xc6
	lsls r0, r0, #2
	mov r8, r0
	ldr r1, _080F63CC @ =0x00000FFF
	mov ip, r1
	ldr r7, _080F63DC @ =gKeyConfigOptionPals+1
	mov r6, sb
_080F6264:
	lsls r3, r4, #1
	adds r3, r3, r5
	add r3, r8
	ldrh r0, [r3]
	mov r2, ip
	ands r2, r0
	ldrb r1, [r6]
	lsls r0, r1, #1
	adds r0, r0, r1
	adds r0, r0, r7
	ldrb r0, [r0]
	lsls r0, r0, #0xc
	orrs r2, r0
	strh r2, [r3]
	adds r0, r4, #1
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	cmp r4, #4
	bls _080F6264
	movs r4, #0
	ldr r2, _080F63E8 @ =0x00000326
	mov r8, r2
	ldr r0, _080F63CC @ =0x00000FFF
	mov ip, r0
	ldr r7, _080F63E0 @ =gKeyConfigOptionPals+2
	mov r6, sb
_080F6298:
	lsls r3, r4, #1
	adds r3, r3, r5
	add r3, r8
	ldrh r0, [r3]
	mov r2, ip
	ands r2, r0
	ldrb r1, [r6]
	lsls r0, r1, #1
	adds r0, r0, r1
	adds r0, r0, r7
	ldrb r0, [r0]
	lsls r0, r0, #0xc
	orrs r2, r0
	strh r2, [r3]
	adds r0, r4, #1
	lsls r0, r0, #0x18
	lsrs r4, r0, #0x18
	cmp r4, #4
	bls _080F6298
	ldr r7, [sp, #0xc]
	ldrh r1, [r7]
	ldr r2, [sp]
	ldr r0, _080F63EC @ =0x00000DF8
	adds r4, r2, r0
	ldrb r0, [r4]
	lsls r0, r0, #2
	add r0, sl
	ldrb r3, [r0]
	adds r0, r5, #0
	movs r2, #0xb3
	bl KeyConfigPage_PutButtonIcon
	ldr r2, [sp, #4]
	ldrh r1, [r2]
	ldrb r0, [r4]
	lsls r0, r0, #2
	mov r2, sl
	adds r2, #1
	adds r0, r0, r2
	ldrb r3, [r0]
	adds r0, r5, #0
	movs r2, #0xd3
	bl KeyConfigPage_PutButtonIcon
	ldr r0, [sp, #8]
	ldrh r1, [r0]
	ldrb r0, [r4]
	lsls r0, r0, #2
	mov r2, sl
	adds r2, #2
	adds r0, r0, r2
	ldrb r3, [r0]
	adds r0, r5, #0
	movs r2, #0xf3
	bl KeyConfigPage_PutButtonIcon
	ldr r6, [sp, #0x10]
	ldrh r1, [r6]
	ldr r2, _080F63F0 @ =0x00000113
	ldrb r0, [r4]
	lsls r0, r0, #2
	mov r3, sl
	adds r3, #3
	adds r0, r0, r3
	ldrb r3, [r0]
	adds r0, r5, #0
	bl KeyConfigPage_PutButtonIcon
	mov r1, sb
	ldrb r0, [r1]
	cmp r0, #0
	bne _080F6414
	ldrh r1, [r7]
	movs r2, #0xe4
	lsls r2, r2, #1
	adds r0, r5, #0
	movs r3, #5
	bl KeyConfigPage_PutButtonIcon
	ldrh r1, [r6]
	movs r2, #0xf3
	lsls r2, r2, #1
	adds r0, r5, #0
	movs r3, #5
	bl KeyConfigPage_PutButtonIcon
	ldr r2, _080F63F4 @ =0x000003CE
	adds r1, r5, r2
	ldr r2, _080F63F8 @ =0x000050B9
	adds r0, r2, #0
	strh r0, [r1]
	ldrh r1, [r7]
	movs r2, #0xf4
	lsls r2, r2, #1
	adds r0, r5, #0
	movs r3, #5
	bl KeyConfigPage_PutButtonIcon
	ldr r0, _080F63FC @ =0x000003DE
	adds r1, r5, r0
	ldr r2, _080F6400 @ =0x000050C8
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xf8
	lsls r0, r0, #2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	ldr r0, _080F6404 @ =0x000003E2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xf9
	lsls r0, r0, #2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	ldr r0, _080F6408 @ =0x000003E6
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xfa
	lsls r0, r0, #2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	ldr r0, _080F640C @ =0x000003EA
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	movs r1, #0xfb
	lsls r1, r1, #2
	adds r0, r5, r1
	subs r2, #0x2e
	adds r1, r2, #0
	strh r1, [r0]
	ldr r2, _080F6410 @ =0x000003EE
	adds r0, r5, r2
	strh r1, [r0]
	adds r2, #2
	adds r0, r5, r2
	strh r1, [r0]
	b _080F6564
	.align 2, 0
_080F63C4: .4byte 0x000064AC
_080F63C8: .4byte gKeyConfigRowPals
_080F63CC: .4byte 0x00000FFF
_080F63D0: .4byte gKeyConfigOptionPals
_080F63D4: .4byte 0x0000021E
_080F63D8: .4byte 0x00000222
_080F63DC: .4byte gKeyConfigOptionPals+1
_080F63E0: .4byte gKeyConfigOptionPals+2
_080F63E4: .4byte 0x0000030A
_080F63E8: .4byte 0x00000326
_080F63EC: .4byte 0x00000DF8
_080F63F0: .4byte 0x00000113
_080F63F4: .4byte 0x000003CE
_080F63F8: .4byte 0x000050B9
_080F63FC: .4byte 0x000003DE
_080F6400: .4byte 0x000050C8
_080F6404: .4byte 0x000003E2
_080F6408: .4byte 0x000003E6
_080F640C: .4byte 0x000003EA
_080F6410: .4byte 0x000003EE
_080F6414:
	cmp r0, #1
	bne _080F64C4
	ldrh r1, [r7]
	movs r2, #0xe4
	lsls r2, r2, #1
	adds r0, r5, #0
	movs r3, #5
	bl KeyConfigPage_PutButtonIcon
	movs r1, #0xf3
	lsls r1, r1, #2
	adds r0, r5, r1
	ldr r2, _080F64A8 @ =0x000050A0
	adds r4, r2, #0
	strh r4, [r0]
	adds r1, #2
	adds r0, r5, r1
	strh r4, [r0]
	ldrh r1, [r6]
	movs r2, #0xf4
	lsls r2, r2, #1
	adds r0, r5, #0
	movs r3, #5
	bl KeyConfigPage_PutButtonIcon
	ldr r2, _080F64AC @ =0x000003DE
	adds r1, r5, r2
	ldr r2, _080F64B0 @ =0x000050C8
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xf8
	lsls r0, r0, #2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	ldr r0, _080F64B4 @ =0x000003E2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xf9
	lsls r0, r0, #2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	ldr r0, _080F64B8 @ =0x000003E6
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xfa
	lsls r0, r0, #2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	ldr r0, _080F64BC @ =0x000003EA
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	movs r1, #0xfb
	lsls r1, r1, #2
	adds r0, r5, r1
	strh r4, [r0]
	ldr r2, _080F64C0 @ =0x000003EE
	adds r0, r5, r2
	strh r4, [r0]
	adds r1, #4
	adds r0, r5, r1
	strh r4, [r0]
	b _080F6564
	.align 2, 0
_080F64A8: .4byte 0x000050A0
_080F64AC: .4byte 0x000003DE
_080F64B0: .4byte 0x000050C8
_080F64B4: .4byte 0x000003E2
_080F64B8: .4byte 0x000003E6
_080F64BC: .4byte 0x000003EA
_080F64C0: .4byte 0x000003EE
_080F64C4:
	ldr r2, [sp, #0xc]
	ldrh r1, [r2]
	movs r2, #0xe4
	lsls r2, r2, #1
	adds r0, r5, #0
	movs r3, #5
	bl KeyConfigPage_PutButtonIcon
	movs r1, #0xf3
	lsls r1, r1, #2
	adds r0, r5, r1
	ldr r2, _080F6574 @ =0x000050A0
	adds r1, r2, #0
	strh r1, [r0]
	ldr r2, _080F6578 @ =0x000003CE
	adds r0, r5, r2
	strh r1, [r0]
	ldr r0, [sp, #0x10]
	ldrh r1, [r0]
	movs r2, #0xf4
	lsls r2, r2, #1
	adds r0, r5, #0
	movs r3, #5
	bl KeyConfigPage_PutButtonIcon
	ldr r2, _080F657C @ =0x000003DE
	adds r1, r5, r2
	ldr r2, _080F6580 @ =0x000050C0
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xf8
	lsls r0, r0, #2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	ldr r0, _080F6584 @ =0x000003E2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xf9
	lsls r0, r0, #2
	adds r1, r5, r0
	subs r2, #8
	adds r0, r2, #0
	strh r0, [r1]
	ldr r0, _080F6588 @ =0x000003E6
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xfa
	lsls r0, r0, #2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	ldr r0, _080F658C @ =0x000003EA
	adds r1, r5, r0
	subs r2, #7
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xfb
	lsls r0, r0, #2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	ldr r0, _080F6590 @ =0x000003EE
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
	movs r0, #0xfc
	lsls r0, r0, #2
	adds r1, r5, r0
	adds r2, #1
	adds r0, r2, #0
	strh r0, [r1]
_080F6564:
	add sp, #0x14
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080F6574: .4byte 0x000050A0
_080F6578: .4byte 0x000003CE
_080F657C: .4byte 0x000003DE
_080F6580: .4byte 0x000050C0
_080F6584: .4byte 0x000003E2
_080F6588: .4byte 0x000003E6
_080F658C: .4byte 0x000003EA
_080F6590: .4byte 0x000003EE
