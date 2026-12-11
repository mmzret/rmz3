	push {r4, r5, r6, r7, lr}
	mov r7, sb
	mov r6, r8
	push {r6, r7}
	adds r7, r0, #0
	ldr r1, _080F74EC @ =0x000064AC
	adds r0, r7, r1
	ldr r0, [r0]
	mov sb, r0
	ldrb r0, [r7, #3]
	cmp r0, #2
	beq _080F75B8
	cmp r0, #2
	bgt _080F74F0
	cmp r0, #0
	beq _080F74F6
	b _080F7862
	.align 2, 0
_080F74EC: .4byte 0x000064AC
_080F74F0:
	cmp r0, #3
	beq _080F75D0
	b _080F7862
_080F74F6:
	ldr r0, _080F7514 @ =0x00000DFC
	adds r2, r7, r0
	ldrb r0, [r2, #7]
	cmp r0, #0
	bne _080F7554
	mov r6, sb
	adds r6, #0xb4
	ldrb r0, [r6]
	cmp r0, #0xff
	bne _080F751C
	ldr r0, _080F7518 @ =StringOfsTable
	movs r1, #0xc3
	lsls r1, r1, #1
	b _080F762A
	.align 2, 0
_080F7514: .4byte 0x00000DFC
_080F7518: .4byte StringOfsTable
_080F751C:
	ldr r5, _080F754C @ =StringOfsTable
	ldrb r0, [r2, #7]
	adds r0, #0xaf
	lsls r0, r0, #1
	adds r0, r0, r5
	ldrh r0, [r0]
	ldr r4, _080F7550 @ =gStringData
	adds r0, r0, r4
	movs r1, #0x11
	movs r2, #5
	bl TextPrinter_Print
	ldrb r1, [r6]
	adds r0, r7, #0
	bl ElfPage_GetDescStringID
	lsls r0, r0, #0x10
	lsrs r0, r0, #0xf
	adds r0, r0, r5
	ldrh r0, [r0]
	adds r0, r0, r4
	movs r1, #0x11
	b _080F7834
	.align 2, 0
_080F754C: .4byte StringOfsTable
_080F7550: .4byte gStringData
_080F7554:
	cmp r0, #1
	bne _080F75A8
	mov r6, sb
	adds r6, #0xb4
	ldrb r0, [r6, #1]
	cmp r0, #0xff
	bne _080F7570
	ldr r0, _080F756C @ =StringOfsTable
	movs r2, #0xc4
	lsls r2, r2, #1
	adds r0, r0, r2
	b _080F762C
	.align 2, 0
_080F756C: .4byte StringOfsTable
_080F7570:
	ldr r5, _080F75A0 @ =StringOfsTable
	ldrb r0, [r2, #7]
	adds r0, #0xaf
	lsls r0, r0, #1
	adds r0, r0, r5
	ldrh r0, [r0]
	ldr r4, _080F75A4 @ =gStringData
	adds r0, r0, r4
	movs r1, #0x11
	movs r2, #5
	bl TextPrinter_Print
	ldrb r1, [r6, #1]
	adds r0, r7, #0
	bl ElfPage_GetDescStringID
	lsls r0, r0, #0x10
	lsrs r0, r0, #0xf
	adds r0, r0, r5
	ldrh r0, [r0]
	adds r0, r0, r4
	movs r1, #0x11
	b _080F7834
	.align 2, 0
_080F75A0: .4byte StringOfsTable
_080F75A4: .4byte gStringData
_080F75A8:
	ldr r1, _080F75B4 @ =StringOfsTable
	ldrb r0, [r2, #7]
	adds r0, #0xaf
	lsls r0, r0, #1
	b _080F762A
	.align 2, 0
_080F75B4: .4byte StringOfsTable
_080F75B8:
	ldr r1, _080F75C8 @ =StringOfsTable
	ldr r2, _080F75CC @ =0x00000DFC
	adds r0, r7, r2
	ldrb r0, [r0, #8]
	adds r0, #0xb5
	lsls r0, r0, #1
	b _080F762A
	.align 2, 0
_080F75C8: .4byte StringOfsTable
_080F75CC: .4byte 0x00000DFC
_080F75D0:
	ldr r0, _080F75E0 @ =0x00000DFC
	adds r2, r7, r0
	ldrb r0, [r2]
	cmp r0, #0xff
	bne _080F75EC
	ldr r0, _080F75E4 @ =StringOfsTable
	ldr r1, _080F75E8 @ =0x00000252
	b _080F762A
	.align 2, 0
_080F75E0: .4byte 0x00000DFC
_080F75E4: .4byte StringOfsTable
_080F75E8: .4byte 0x00000252
_080F75EC:
	ldrb r0, [r2, #9]
	adds r0, r2, r0
	ldrb r6, [r0]
	ldrb r0, [r2, #7]
	cmp r0, #4
	bls _080F75FA
	b _080F7862
_080F75FA:
	lsls r0, r0, #2
	ldr r1, _080F7604 @ =_080F7608
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080F7604: .4byte _080F7608
_080F7608: @ jump table
	.4byte _080F761C @ case 0
	.4byte _080F761C @ case 1
	.4byte _080F761C @ case 2
	.4byte _080F7644 @ case 3
	.4byte _080F7844 @ case 4
_080F761C:
	adds r0, r7, #0
	adds r1, r6, #0
	bl ElfPage_GetDescStringID
	ldr r1, _080F763C @ =StringOfsTable
	lsls r0, r0, #0x10
	lsrs r0, r0, #0xf
_080F762A:
	adds r0, r0, r1
_080F762C:
	ldrh r0, [r0]
	ldr r1, _080F7640 @ =gStringData
	adds r0, r0, r1
	movs r1, #0x11
	movs r2, #5
	bl TextPrinter_Print
	b _080F7862
	.align 2, 0
_080F763C: .4byte StringOfsTable
_080F7640: .4byte gStringData
_080F7644:
	ldr r2, _080F765C @ =0x00000E17
	adds r0, r7, r2
	ldrb r0, [r0]
	subs r0, #1
	cmp r0, #4
	bls _080F7652
	b _080F7862
_080F7652:
	lsls r0, r0, #2
	ldr r1, _080F7660 @ =_080F7664
	adds r0, r0, r1
	ldr r0, [r0]
	mov pc, r0
	.align 2, 0
_080F765C: .4byte 0x00000E17
_080F7660: .4byte _080F7664
_080F7664: @ jump table
	.4byte _080F7678 @ case 0
	.4byte _080F7738 @ case 1
	.4byte _080F7862 @ case 2
	.4byte _080F7678 @ case 3
	.4byte _080F7678 @ case 4
_080F7678:
	ldr r1, _080F76A8 @ =gElfBreedInfo
	lsls r0, r6, #2
	adds r4, r0, r1
	ldrb r1, [r4]
	lsls r1, r1, #0x1d
	ldr r0, _080F76AC @ =gElfFlags
	ldr r0, [r0]
	adds r0, r0, r6
	ldr r0, [r0]
	lsls r2, r0, #0x1b
	lsrs r1, r1, #0x1d
	lsrs r0, r2, #0x1e
	cmp r1, r0
	beq _080F76B4
	ldr r3, _080F76B0 @ =gElfEcCosts
	adds r1, r0, #0
	adds r1, #1
	ldrb r2, [r4, #3]
	lsls r0, r2, #1
	adds r0, r0, r2
	adds r0, r0, r1
	lsls r0, r0, #1
	adds r0, r0, r3
	b _080F76C0
	.align 2, 0
_080F76A8: .4byte gElfBreedInfo
_080F76AC: .4byte gElfFlags
_080F76B0: .4byte gElfEcCosts
_080F76B4:
	ldr r2, _080F772C @ =gElfEcCosts
	ldrb r1, [r4, #3]
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r0, r0, #1
	adds r0, r0, r2
_080F76C0:
	ldrh r0, [r0]
	mov r8, r0
	ldr r5, _080F7730 @ =StringOfsTable
	movs r1, #0xbb
	lsls r1, r1, #1
	adds r0, r5, r1
	ldrh r0, [r0]
	ldr r4, _080F7734 @ =gStringData
	adds r0, r0, r4
	movs r1, #0x11
	movs r2, #5
	bl TextPrinter_Print
	mov r0, r8
	movs r1, #0x14
	movs r2, #7
	bl Menu_PrintNumber
	ldrh r0, [r5, #0xc]
	adds r0, r0, r4
	movs r1, #0x15
	movs r2, #7
	bl TextPrinter_Print
	mov r0, sb
	adds r0, #0xb4
	ldrh r0, [r0, #6]
	movs r1, #0x1a
	movs r2, #7
	bl Menu_PrintNumber
	movs r2, #0xc2
	lsls r2, r2, #1
	adds r0, r5, r2
	ldrh r0, [r0]
	adds r0, r0, r4
	movs r1, #0x1b
	movs r2, #7
	bl TextPrinter_Print
	adds r0, r7, #0
	adds r1, r6, #0
	bl ElfPage_GetDescStringID
	lsls r0, r0, #0x10
	lsrs r0, r0, #0xf
	adds r0, r0, r5
	ldrh r0, [r0]
	adds r0, r0, r4
	movs r1, #0x11
	movs r2, #9
	bl TextPrinter_Print
	b _080F7862
	.align 2, 0
_080F772C: .4byte gElfEcCosts
_080F7730: .4byte StringOfsTable
_080F7734: .4byte gStringData
_080F7738:
	ldr r1, _080F7774 @ =gElfBreedInfo
	lsls r0, r6, #2
	adds r4, r0, r1
	ldrb r3, [r4]
	lsls r1, r3, #0x1d
	ldr r0, _080F7778 @ =gElfFlags
	ldr r0, [r0]
	adds r5, r0, r6
	ldr r0, [r5]
	lsls r2, r0, #0x1b
	lsrs r1, r1, #0x1d
	lsrs r0, r2, #0x1e
	cmp r1, r0
	beq _080F7784
	ldr r3, _080F777C @ =gElfEcCosts
	adds r1, r0, #0
	adds r1, #1
	ldrb r2, [r4, #3]
	lsls r0, r2, #1
	adds r0, r0, r2
	adds r0, r0, r1
	lsls r0, r0, #1
	adds r0, r0, r3
	ldrh r0, [r0]
	mov r8, r0
	ldr r0, _080F7780 @ =StringOfsTable
	movs r1, #0xbc
	lsls r1, r1, #1
	b _080F77BE
	.align 2, 0
_080F7774: .4byte gElfBreedInfo
_080F7778: .4byte gElfFlags
_080F777C: .4byte gElfEcCosts
_080F7780: .4byte StringOfsTable
_080F7784:
	ldr r2, _080F77B0 @ =gElfEcCosts
	ldrb r1, [r4, #3]
	lsls r0, r1, #1
	adds r0, r0, r1
	lsls r0, r0, #1
	adds r0, r0, r2
	ldrh r0, [r0]
	mov r8, r0
	lsls r0, r3, #0x1a
	lsrs r0, r0, #0x1d
	cmp r0, #1
	bne _080F77D8
	ldrb r1, [r5]
	movs r0, #4
	ands r0, r1
	cmp r0, #0
	beq _080F77B8
	ldr r0, _080F77B4 @ =StringOfsTable
	movs r2, #0xbe
	lsls r2, r2, #1
	adds r0, r0, r2
	b _080F77C0
	.align 2, 0
_080F77B0: .4byte gElfEcCosts
_080F77B4: .4byte StringOfsTable
_080F77B8:
	ldr r0, _080F77D0 @ =StringOfsTable
	movs r1, #0xbd
	lsls r1, r1, #1
_080F77BE:
	adds r0, r0, r1
_080F77C0:
	ldrh r0, [r0]
	ldr r1, _080F77D4 @ =gStringData
	adds r0, r0, r1
	movs r1, #0x11
	movs r2, #9
	bl TextPrinter_Print
	b _080F77EE
	.align 2, 0
_080F77D0: .4byte StringOfsTable
_080F77D4: .4byte gStringData
_080F77D8:
	ldr r0, _080F783C @ =StringOfsTable
	movs r2, #0xbf
	lsls r2, r2, #1
	adds r0, r0, r2
	ldrh r0, [r0]
	ldr r1, _080F7840 @ =gStringData
	adds r0, r0, r1
	movs r1, #0x11
	movs r2, #9
	bl TextPrinter_Print
_080F77EE:
	ldr r5, _080F783C @ =StringOfsTable
	movs r1, #0xbb
	lsls r1, r1, #1
	adds r0, r5, r1
	ldrh r0, [r0]
	ldr r4, _080F7840 @ =gStringData
	adds r0, r0, r4
	movs r1, #0x11
	movs r2, #5
	bl TextPrinter_Print
	mov r0, r8
	movs r1, #0x14
	movs r2, #7
	bl Menu_PrintNumber
	ldrh r0, [r5, #0xc]
	adds r0, r0, r4
	movs r1, #0x15
	movs r2, #7
	bl TextPrinter_Print
	mov r0, sb
	adds r0, #0xb4
	ldrh r0, [r0, #6]
	movs r1, #0x1a
	movs r2, #7
	bl Menu_PrintNumber
	movs r2, #0xc2
	lsls r2, r2, #1
	adds r0, r5, r2
	ldrh r0, [r0]
	adds r0, r0, r4
	movs r1, #0x1b
_080F7834:
	movs r2, #7
	bl TextPrinter_Print
	b _080F7862
	.align 2, 0
_080F783C: .4byte StringOfsTable
_080F7840: .4byte gStringData
_080F7844:
	adds r0, r7, #0
	adds r1, r6, #0
	bl ElfPage_GetDescStringID
	ldr r1, _080F7870 @ =StringOfsTable
	lsls r0, r0, #0x10
	lsrs r0, r0, #0xf
	adds r0, r0, r1
	ldrh r0, [r0]
	ldr r1, _080F7874 @ =gStringData
	adds r0, r0, r1
	movs r1, #0x11
	movs r2, #5
	bl TextPrinter_Print
_080F7862:
	pop {r3, r4}
	mov r8, r3
	mov sb, r4
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_080F7870: .4byte StringOfsTable
_080F7874: .4byte gStringData
