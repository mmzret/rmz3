	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0x10
	adds r6, r0, #0
	ldr r0, _08032FE8 @ =0x00000216
	adds r0, r6, r0
	str r0, [sp, #8]
	ldrh r1, [r0]
	mov sb, r1
	adds r4, r6, #0
	adds r4, #0xdc
	ldrb r2, [r4]
	str r2, [sp]
	adds r7, r6, #0
	adds r7, #0xdd
	ldrb r3, [r7]
	str r3, [sp, #4]
	mov r8, sb
	adds r0, r6, #0
	bl Zero_UpdateKeyInput
	ldrb r0, [r4]
	ldr r4, _08032FEC @ =0x00000131
	adds r2, r6, r4
	movs r1, #0
	strb r0, [r2]
	ldrb r0, [r7]
	movs r3, #0x99
	lsls r3, r3, #1
	adds r2, r6, r3
	strb r0, [r2]
	movs r0, #0x86
	lsls r0, r0, #2
	adds r4, r6, r0
	ldr r2, [r4]
	mov ip, r2
	str r1, [r4]
	ldr r3, [sp, #8]
	ldrh r2, [r3]
	movs r0, #0xf0
	adds r1, r0, #0
	ands r1, r2
	str r1, [r4]
	movs r2, #0x85
	lsls r2, r2, #2
	adds r5, r6, r2
	ldrh r2, [r5]
	ands r0, r2
	lsls r2, r0, #4
	orrs r2, r1
	str r2, [r4]
	movs r3, #0x87
	lsls r3, r3, #2
	adds r7, r6, r3
	ldr r0, [sp, #8]
	ldrh r1, [r0]
	ldrh r0, [r7]
	ands r0, r1
	cmp r0, #0
	beq _08032EFC
	movs r3, #2
	orrs r3, r2
	str r3, [r4]
	ldrh r1, [r5]
	ldrh r0, [r7]
	ands r0, r1
	cmp r0, #0
	beq _08032EFC
	movs r0, #1
	orrs r3, r0
	str r3, [r4]
_08032EFC:
	ldr r1, _08032FE8 @ =0x00000216
	adds r2, r6, r1
	ldr r3, _08032FF0 @ =0x0000021E
	adds r4, r6, r3
	ldrh r1, [r2]
	ldrh r0, [r4]
	ands r0, r1
	str r2, [sp, #0xc]
	cmp r0, #0
	beq _08032F34
	movs r0, #0x86
	lsls r0, r0, #2
	adds r3, r6, r0
	ldr r2, [r3]
	movs r0, #8
	orrs r2, r0
	str r2, [r3]
	movs r1, #0x85
	lsls r1, r1, #2
	adds r0, r6, r1
	ldrh r1, [r0]
	ldrh r0, [r4]
	ands r0, r1
	cmp r0, #0
	beq _08032F34
	movs r0, #4
	orrs r2, r0
	str r2, [r3]
_08032F34:
	ldr r2, [sp, #0xc]
	ldrh r4, [r2]
	movs r5, #0x80
	lsls r5, r5, #8
	adds r0, r5, #0
	ands r0, r4
	movs r3, #0xb4
	adds r3, r3, r6
	mov sl, r3
	cmp r0, #0
	bne _08032F4C
	b _08033092
_08032F4C:
	movs r2, #0x80
	lsls r2, r2, #5
	adds r0, r2, #0
	ands r0, r4
	cmp r0, #0
	beq _08032F66
	movs r4, #0x86
	lsls r4, r4, #2
	adds r1, r6, r4
	ldr r0, [r1]
	orrs r0, r5
	orrs r0, r2
	str r0, [r1]
_08032F66:
	ldr r0, [sp, #0xc]
	ldrh r1, [r0]
	movs r0, #0x80
	lsls r0, r0, #7
	ands r0, r1
	cmp r0, #0
	beq _08032F90
	movs r1, #0x86
	lsls r1, r1, #2
	adds r2, r6, r1
	ldr r0, [r2]
	movs r1, #0xc
	orrs r0, r1
	str r0, [r2]
	ldr r2, _08032FF4 @ =0x0000022F
	adds r1, r6, r2
	ldrb r0, [r1]
	cmp r0, #0
	bne _08032F90
	movs r0, #0x1c
	strb r0, [r1]
_08032F90:
	ldr r3, [sp, #0xc]
	ldrh r1, [r3]
	movs r3, #0x80
	lsls r3, r3, #6
	adds r0, r3, #0
	ands r0, r1
	cmp r0, #0
	beq _08032FAE
	movs r4, #0x86
	lsls r4, r4, #2
	adds r0, r6, r4
	ldr r1, [r0]
	movs r2, #3
	orrs r1, r2
	str r1, [r0]
_08032FAE:
	adds r0, r6, #0
	adds r0, #0xd9
	ldrb r0, [r0]
	cmp r0, #1
	bne _08033028
	movs r0, #0x92
	lsls r0, r0, #1
	adds r2, r6, r0
	ldrb r1, [r2]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _08032FF8
	mov r0, ip
	ands r0, r3
	cmp r0, #0
	beq _08033000
	movs r4, #0x86
	lsls r4, r4, #2
	adds r1, r6, r4
	ldr r0, [r1]
	orrs r0, r3
	str r0, [r1]
	adds r1, r6, #0
	adds r1, #0xdc
	ldrb r0, [r1]
	adds r0, #1
	b _08032FFE
	.align 2, 0
_08032FE8: .4byte 0x00000216
_08032FEC: .4byte 0x00000131
_08032FF0: .4byte 0x0000021E
_08032FF4: .4byte 0x0000022F
_08032FF8:
	adds r1, r6, #0
	adds r1, #0xdc
	movs r0, #0
_08032FFE:
	strb r0, [r1]
_08033000:
	ldrb r1, [r2]
	movs r0, #0x20
	ands r0, r1
	cmp r0, #0
	beq _0803300C
	b _08033508
_0803300C:
	movs r2, #0x80
	lsls r2, r2, #8
	mov r0, ip
	ands r0, r2
	cmp r0, #0
	bne _0803301A
	b _080335CA
_0803301A:
	movs r1, #0x86
	lsls r1, r1, #2
	adds r0, r6, r1
	ldr r1, [r0]
	orrs r1, r2
	str r1, [r0]
	b _080334FC
_08033028:
	movs r4, #0x92
	lsls r4, r4, #1
	adds r2, r6, r4
	ldrb r1, [r2]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _0803305E
	mov r0, ip
	ands r0, r3
	cmp r0, #0
	beq _0803305E
	movs r0, #0x86
	lsls r0, r0, #2
	adds r1, r6, r0
	ldr r0, [r1]
	orrs r0, r3
	str r0, [r1]
	adds r1, r6, #0
	adds r1, #0xdd
	ldrb r0, [r1]
	adds r0, #1
	strb r0, [r1]
	subs r1, #1
	ldrb r0, [r1]
	adds r0, #1
	strb r0, [r1]
_0803305E:
	ldrb r1, [r2]
	movs r0, #0x20
	ands r0, r1
	cmp r0, #0
	beq _0803306A
	b _080335CA
_0803306A:
	movs r2, #0x80
	lsls r2, r2, #8
	mov r1, ip
	ands r1, r2
	cmp r1, #0
	bne _08033078
	b _080335CA
_08033078:
	movs r3, #0x86
	lsls r3, r3, #2
	adds r1, r6, r3
	ldr r0, [r1]
	orrs r0, r2
	str r0, [r1]
	adds r1, r6, #0
	adds r1, #0xdd
	ldrb r0, [r1]
	adds r0, #1
	strb r0, [r1]
	subs r1, #1
	b _08033500
_08033092:
	mov r0, sb
	ands r0, r5
	lsls r0, r0, #0x10
	lsrs r7, r0, #0x10
	cmp r7, #0
	beq _0803310C
	movs r1, #0x92
	lsls r1, r1, #1
	adds r2, r6, r1
	ldrb r1, [r2]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080330D8
	movs r3, #0x80
	lsls r3, r3, #6
	mov r0, ip
	ands r0, r3
	cmp r0, #0
	beq _080330D8
	movs r4, #0x86
	lsls r4, r4, #2
	adds r1, r6, r4
	ldr r0, [r1]
	orrs r0, r3
	str r0, [r1]
	adds r1, r6, #0
	adds r1, #0xdd
	ldrb r0, [r1]
	adds r0, #1
	strb r0, [r1]
	subs r1, #1
	ldrb r0, [r1]
	adds r0, #1
	strb r0, [r1]
_080330D8:
	ldrb r1, [r2]
	movs r0, #0x20
	ands r0, r1
	cmp r0, #0
	beq _080330E4
	b _080335CA
_080330E4:
	movs r2, #0x80
	lsls r2, r2, #8
	mov r0, ip
	ands r0, r2
	cmp r0, #0
	bne _080330F2
	b _080335CA
_080330F2:
	movs r3, #0x86
	lsls r3, r3, #2
	adds r1, r6, r3
	ldr r0, [r1]
	orrs r0, r2
	str r0, [r1]
	adds r1, r6, #0
	adds r1, #0xdd
	ldrb r0, [r1]
	adds r0, #1
	strb r0, [r1]
	subs r1, #1
	b _08033500
_0803310C:
	adds r0, r6, #0
	adds r0, #0xd9
	ldrb r0, [r0]
	cmp r0, #0
	beq _08033118
	b _0803329C
_08033118:
	movs r1, #0x85
	lsls r1, r1, #2
	adds r0, r6, r1
	movs r2, #0x88
	lsls r2, r2, #2
	adds r3, r6, r2
	ldrh r1, [r0]
	ldrh r2, [r3]
	adds r0, r2, #0
	ands r0, r1
	cmp r0, #0
	beq _0803317A
	ldr r3, _08033154 @ =0x00000222
	adds r0, r6, r3
	ldrh r0, [r0]
	ands r0, r4
	cmp r0, #0
	beq _08033158
	movs r4, #0x86
	lsls r4, r4, #2
	adds r0, r6, r4
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #7
	orrs r1, r2
	str r1, [r0]
	adds r0, r6, #0
	adds r0, #0xdd
	b _0803316C
	.align 2, 0
_08033154: .4byte 0x00000222
_08033158:
	movs r0, #0x86
	lsls r0, r0, #2
	adds r2, r6, r0
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #5
	orrs r0, r1
	str r0, [r2]
	adds r0, r6, #0
	adds r0, #0xdc
_0803316C:
	strb r7, [r0]
	mov r1, sl
	ldrb r0, [r1, #0xf]
_08033172:
	cmp r0, #2
	bne _08033178
	b _080335CA
_08033178:
	b _080335BE
_0803317A:
	ands r2, r4
	cmp r2, #0
	beq _080331E0
	ldr r2, _0803319C @ =0x00000222
	adds r0, r6, r2
	ldrh r0, [r0]
	ands r0, r4
	cmp r0, #0
	beq _080331A0
	movs r3, #0x86
	lsls r3, r3, #2
	adds r1, r6, r3
	ldr r0, [r1]
	orrs r0, r5
	str r0, [r1]
	b _080331B0
	.align 2, 0
_0803319C: .4byte 0x00000222
_080331A0:
	movs r4, #0x86
	lsls r4, r4, #2
	adds r0, r6, r4
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #6
	orrs r1, r2
	str r1, [r0]
_080331B0:
	movs r0, #0x92
	lsls r0, r0, #1
	adds r2, r6, r0
	ldrb r1, [r2]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080331CA
	adds r1, r6, #0
	adds r1, #0xdc
	ldrb r0, [r1]
	adds r0, #1
	b _080331D0
_080331CA:
	adds r1, r6, #0
	adds r1, #0xdc
	movs r0, #0
_080331D0:
	strb r0, [r1]
	ldrb r1, [r2]
	movs r0, #0x20
	ands r0, r1
	cmp r0, #0
	bne _080331DE
	b _080334FC
_080331DE:
	b _08033508
_080331E0:
	mov r1, sl
	ldrb r0, [r1, #0xf]
	cmp r0, #2
	bne _08033254
	ldrh r0, [r3]
	mov r2, r8
	ands r2, r0
	cmp r2, #0
	bne _080331F4
	b _080335CA
_080331F4:
	ldr r3, _08033228 @ =0x00000222
	adds r0, r6, r3
	ldrh r0, [r0]
	ands r0, r4
	cmp r0, #0
	beq _0803322C
	adds r0, r6, #0
	movs r1, #1
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _08033210
	b _080335CA
_08033210:
	movs r4, #0x86
	lsls r4, r4, #2
	adds r0, r6, r4
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #7
	orrs r1, r2
	str r1, [r0]
	adds r0, r6, #0
	adds r0, #0xdd
	strb r7, [r0]
	b _080335CA
	.align 2, 0
_08033228: .4byte 0x00000222
_0803322C:
	adds r0, r6, #0
	movs r1, #0
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _0803323C
	b _080335CA
_0803323C:
	movs r0, #0x86
	lsls r0, r0, #2
	adds r2, r6, r0
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #5
	orrs r0, r1
	str r0, [r2]
	adds r0, r6, #0
	adds r0, #0xdc
	strb r7, [r0]
	b _080335CA
_08033254:
	ldr r1, _08033280 @ =0x00000222
	adds r0, r6, r1
	ldrh r0, [r0]
	ands r0, r4
	cmp r0, #0
	beq _08033284
	adds r0, r6, #0
	movs r1, #1
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _08033270
	b _080335BE
_08033270:
	movs r2, #0x86
	lsls r2, r2, #2
	adds r0, r6, r2
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #7
	b _080335BA
	.align 2, 0
_08033280: .4byte 0x00000222
_08033284:
	adds r0, r6, #0
	movs r1, #0
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _08033294
	b _080335BE
_08033294:
	movs r3, #0x86
	lsls r3, r3, #2
	adds r0, r6, r3
	b _080335B4
_0803329C:
	cmp r0, #1
	beq _080332A2
	b _08033414
_080332A2:
	movs r0, #0x85
	lsls r0, r0, #2
	adds r1, r6, r0
	movs r2, #0x88
	lsls r2, r2, #2
	adds r5, r6, r2
	ldrh r0, [r1]
	ldrh r2, [r5]
	adds r3, r2, #0
	ands r3, r0
	mov sb, r1
	cmp r3, #0
	beq _080332D4
	movs r3, #0x86
	lsls r3, r3, #2
	adds r2, r6, r3
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #5
	orrs r0, r1
	str r0, [r2]
	adds r0, r6, #0
	adds r0, #0xdc
	strb r7, [r0]
	b _08033364
_080332D4:
	ands r4, r2
	cmp r4, #0
	beq _0803330E
	movs r4, #0x86
	lsls r4, r4, #2
	adds r2, r6, r4
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #6
	orrs r0, r1
	str r0, [r2]
	movs r1, #0x92
	lsls r1, r1, #1
	adds r0, r6, r1
	ldrb r1, [r0]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _08033306
	adds r1, r6, #0
	adds r1, #0xdc
	ldrb r0, [r1]
	adds r0, #1
	strb r0, [r1]
	b _08033364
_08033306:
	adds r0, r6, #0
	adds r0, #0xdc
	strb r3, [r0]
	b _08033364
_0803330E:
	mov r2, sl
	ldrb r0, [r2, #0xf]
	cmp r0, #2
	bne _08033340
	ldrh r0, [r5]
	mov r3, r8
	ands r0, r3
	cmp r0, #0
	beq _08033364
	adds r0, r6, #0
	movs r1, #0
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _08033364
	movs r0, #0x86
	lsls r0, r0, #2
	adds r2, r6, r0
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #5
	orrs r0, r1
	str r0, [r2]
	b _0803335E
_08033340:
	adds r0, r6, #0
	movs r1, #0
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _0803335E
	movs r1, #0x86
	lsls r1, r1, #2
	adds r0, r6, r1
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #5
	orrs r1, r2
	str r1, [r0]
_0803335E:
	adds r0, r6, #0
	adds r0, #0xdc
	strb r4, [r0]
_08033364:
	ldr r3, _08033388 @ =0x00000222
	adds r2, r6, r3
	mov r4, sb
	ldrh r0, [r4]
	ldrh r1, [r2]
	adds r3, r1, #0
	ands r3, r0
	cmp r3, #0
	beq _0803338C
	movs r0, #0x86
	lsls r0, r0, #2
	adds r2, r6, r0
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #7
	orrs r0, r1
	str r0, [r2]
	b _08033508
	.align 2, 0
_08033388: .4byte 0x00000222
_0803338C:
	ldr r4, [sp, #0xc]
	ldrh r0, [r4]
	adds r4, r0, #0
	ands r4, r1
	cmp r4, #0
	beq _080333C2
	movs r0, #0x86
	lsls r0, r0, #2
	adds r2, r6, r0
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #8
	orrs r0, r1
	str r0, [r2]
	movs r1, #0x92
	lsls r1, r1, #1
	adds r0, r6, r1
	ldrb r1, [r0]
	movs r0, #0x20
	ands r0, r1
	cmp r0, #0
	bne _080333BA
	b _080334FC
_080333BA:
	adds r0, r6, #0
	adds r0, #0xdd
	strb r3, [r0]
	b _080335CA
_080333C2:
	mov r3, sl
	ldrb r0, [r3, #0xf]
	cmp r0, #2
	bne _080333EE
	ldrh r0, [r2]
	mov r1, r8
	ands r1, r0
	cmp r1, #0
	bne _080333D6
	b _080335CA
_080333D6:
	adds r0, r6, #0
	movs r1, #1
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	bne _080333E6
	b _080335CA
_080333E6:
	movs r2, #0x86
	lsls r2, r2, #2
	adds r0, r6, r2
	b _08033402
_080333EE:
	adds r0, r6, #0
	movs r1, #1
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _0803340C
	movs r3, #0x86
	lsls r3, r3, #2
	adds r0, r6, r3
_08033402:
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #7
	orrs r1, r2
	str r1, [r0]
_0803340C:
	adds r0, r6, #0
	adds r0, #0xdd
	strb r4, [r0]
	b _080335CA
_08033414:
	ldrb r0, [r6, #0xd]
	movs r4, #0x85
	lsls r4, r4, #2
	adds r4, r4, r6
	mov sb, r4
	cmp r0, #8
	bhi _08033442
	ldr r1, _0803347C @ =0x00000222
	adds r0, r6, r1
	ldrh r1, [r4]
	ldrh r0, [r0]
	ands r0, r1
	cmp r0, #0
	beq _08033442
	movs r0, #5
	bl PlaySound
	adds r2, r6, #0
	adds r2, #0xda
	ldrb r0, [r2]
	movs r1, #1
	eors r0, r1
	strb r0, [r2]
_08033442:
	movs r2, #0x88
	lsls r2, r2, #2
	adds r3, r6, r2
	mov r4, sb
	ldrh r1, [r4]
	ldrh r2, [r3]
	adds r0, r2, #0
	ands r0, r1
	cmp r0, #0
	beq _0803349C
	adds r0, r6, #0
	adds r0, #0xda
	ldrb r3, [r0]
	cmp r3, #0
	beq _08033480
	movs r0, #0x86
	lsls r0, r0, #2
	adds r2, r6, r0
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #7
	orrs r0, r1
	str r0, [r2]
	adds r1, r6, #0
	adds r1, #0xdd
	movs r0, #0
	strb r0, [r1]
	b _08033496
	.align 2, 0
_0803347C: .4byte 0x00000222
_08033480:
	movs r1, #0x86
	lsls r1, r1, #2
	adds r2, r6, r1
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #5
	orrs r0, r1
	str r0, [r2]
	adds r0, r6, #0
	adds r0, #0xdc
	strb r3, [r0]
_08033496:
	mov r2, sl
	ldrb r0, [r2, #0xf]
	b _08033172
_0803349C:
	ldr r4, [sp, #0xc]
	ldrh r0, [r4]
	adds r5, r0, #0
	ands r5, r2
	cmp r5, #0
	beq _08033512
	adds r0, r6, #0
	adds r0, #0xda
	ldrb r0, [r0]
	cmp r0, #0
	beq _080334C0
	movs r1, #0x86
	lsls r1, r1, #2
	adds r0, r6, r1
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #8
	b _080334CC
_080334C0:
	movs r2, #0x86
	lsls r2, r2, #2
	adds r0, r6, r2
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #6
_080334CC:
	orrs r1, r2
	str r1, [r0]
	movs r3, #0x92
	lsls r3, r3, #1
	adds r2, r6, r3
	ldrb r1, [r2]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _080334EA
	adds r1, r6, #0
	adds r1, #0xdc
	ldrb r0, [r1]
	adds r0, #1
	b _080334F0
_080334EA:
	adds r1, r6, #0
	adds r1, #0xdc
	movs r0, #0
_080334F0:
	strb r0, [r1]
	ldrb r1, [r2]
	movs r0, #0x20
	ands r0, r1
	cmp r0, #0
	bne _08033508
_080334FC:
	adds r1, r6, #0
	adds r1, #0xdd
_08033500:
	ldrb r0, [r1]
	adds r0, #1
	strb r0, [r1]
	b _080335CA
_08033508:
	adds r1, r6, #0
	adds r1, #0xdd
	movs r0, #0
	strb r0, [r1]
	b _080335CA
_08033512:
	mov r4, sl
	ldrb r0, [r4, #0xf]
	cmp r0, #2
	bne _0803357A
	ldrh r0, [r3]
	mov r1, r8
	ands r1, r0
	cmp r1, #0
	beq _080335CA
	adds r0, r6, #0
	adds r0, #0xda
	ldrb r4, [r0]
	cmp r4, #0
	beq _08033554
	adds r0, r6, #0
	movs r1, #1
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _080335CA
	movs r2, #0x86
	lsls r2, r2, #2
	adds r0, r6, r2
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #7
	orrs r1, r2
	str r1, [r0]
	adds r0, r6, #0
	adds r0, #0xdd
	strb r5, [r0]
	b _080335CA
_08033554:
	adds r0, r6, #0
	movs r1, #0
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _080335CA
	movs r3, #0x86
	lsls r3, r3, #2
	adds r2, r6, r3
	ldr r0, [r2]
	movs r1, #0x80
	lsls r1, r1, #5
	orrs r0, r1
	str r0, [r2]
	adds r0, r6, #0
	adds r0, #0xdc
	strb r4, [r0]
	b _080335CA
_0803357A:
	adds r0, r6, #0
	adds r0, #0xda
	ldrb r0, [r0]
	cmp r0, #0
	beq _080335A0
	adds r0, r6, #0
	movs r1, #1
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _080335BE
	movs r4, #0x86
	lsls r4, r4, #2
	adds r0, r6, r4
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #7
	b _080335BA
_080335A0:
	adds r0, r6, #0
	movs r1, #0
	bl Zero_GetWeaponCharge
	lsls r0, r0, #0x18
	cmp r0, #0
	beq _080335BE
	movs r1, #0x86
	lsls r1, r1, #2
	adds r0, r6, r1
_080335B4:
	ldr r1, [r0]
	movs r2, #0x80
	lsls r2, r2, #5
_080335BA:
	orrs r1, r2
	str r1, [r0]
_080335BE:
	adds r0, r6, #0
	adds r0, #0xdc
	movs r1, #0
	strb r1, [r0]
	adds r0, #1
	strb r1, [r0]
_080335CA:
	adds r0, r6, #0
	bl Zero_TryCommandDash
	mov r2, sl
	ldrb r0, [r2, #0x1a]
	cmp r0, #2
	bne _080335F0
	adds r0, r6, #0
	bl Zero_UpdateCommandDownForward
	adds r0, r6, #0
	bl Zero_UpdateCommandDownForward2
	adds r0, r6, #0
	bl Zero_UpdateCommandForwardUp
	adds r0, r6, #0
	bl Zero_UpdateCommandForwardDown
_080335F0:
	ldr r3, [sp, #0xc]
	ldrh r1, [r3]
	movs r0, #0x80
	lsls r0, r0, #8
	ands r0, r1
	cmp r0, #0
	bne _08033646
	mov r4, sl
	ldrb r0, [r4, #0xf]
	cmp r0, #2
	bne _08033646
	adds r3, r6, #0
	adds r3, #0xdc
	ldrb r2, [r3]
	ldr r0, [sp]
	cmp r0, r2
	bne _08033626
	movs r1, #0x92
	lsls r1, r1, #1
	adds r0, r6, r1
	ldrb r1, [r0]
	movs r0, #0x10
	ands r0, r1
	cmp r0, #0
	bne _08033626
	adds r0, r2, #1
	strb r0, [r3]
_08033626:
	adds r3, r6, #0
	adds r3, #0xdd
	ldrb r2, [r3]
	ldr r4, [sp, #4]
	cmp r4, r2
	bne _08033646
	movs r1, #0x92
	lsls r1, r1, #1
	adds r0, r6, r1
	ldrb r1, [r0]
	movs r0, #0x20
	ands r0, r1
	cmp r0, #0
	bne _08033646
	adds r0, r2, #1
	strb r0, [r3]
_08033646:
	ldrb r0, [r6, #0xd]
	cmp r0, #9
	bne _0803365A
	adds r0, r6, #0
	adds r0, #0xdc
	movs r1, #0
	strb r1, [r0]
	adds r0, #1
	strb r1, [r0]
	b _080336E4
_0803365A:
	mov r2, sl
	ldrb r0, [r2, #0x1a]
	cmp r0, #1
	bne _080336C8
	ldrb r0, [r2, #0xc]
	cmp r0, #1
	beq _08033692
	cmp r0, #1
	bgt _08033672
	cmp r0, #0
	beq _08033684
	b _0803369A
_08033672:
	cmp r0, #3
	bgt _0803369A
	adds r1, r6, #0
	adds r1, #0xdc
	ldrb r0, [r1]
	cmp r0, #0xc8
	bls _0803369A
	movs r0, #0xc8
	b _08033698
_08033684:
	adds r1, r6, #0
	adds r1, #0xdc
	ldrb r0, [r1]
	cmp r0, #0x28
	bls _0803369A
	movs r0, #0x28
	b _08033698
_08033692:
	adds r1, r6, #0
	adds r1, #0xdc
	movs r0, #0
_08033698:
	strb r0, [r1]
_0803369A:
	mov r3, sl
	ldrb r0, [r3, #0xd]
	cmp r0, #1
	beq _080336C0
	cmp r0, #1
	bgt _080336AC
	cmp r0, #0
	beq _080336B2
	b _080336E4
_080336AC:
	cmp r0, #3
	bgt _080336E4
	b _080336D6
_080336B2:
	adds r1, r6, #0
	adds r1, #0xdd
	ldrb r0, [r1]
	cmp r0, #0x28
	bls _080336E4
	movs r0, #0x28
	b _080336E2
_080336C0:
	adds r1, r6, #0
	adds r1, #0xdd
	movs r0, #0
	b _080336E2
_080336C8:
	adds r1, r6, #0
	adds r1, #0xdc
	ldrb r0, [r1]
	cmp r0, #0xc8
	bls _080336D6
	movs r0, #0xc8
	strb r0, [r1]
_080336D6:
	adds r1, r6, #0
	adds r1, #0xdd
	ldrb r0, [r1]
	cmp r0, #0xc8
	bls _080336E4
	movs r0, #0xc8
_080336E2:
	strb r0, [r1]
_080336E4:
	mov r4, sl
	ldrb r0, [r4, #0xc]
	ldrb r1, [r4, #0xd]
	cmp r0, r1
	bne _080336F6
	adds r1, r6, #0
	adds r1, #0xdd
	movs r0, #0
	strb r0, [r1]
_080336F6:
	add sp, #0x10
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
