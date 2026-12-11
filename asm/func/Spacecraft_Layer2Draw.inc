	push {r4, r5, r6, r7, lr}
	mov r7, sl
	mov r6, sb
	mov r5, r8
	push {r5, r6, r7}
	sub sp, #0xc
	adds r7, r0, #0
	movs r4, #0x9f
	movs r0, #0xa0
	lsls r0, r0, #2
	bl Malloc
	mov sl, r0
	cmp r0, #0
	bne _0800B4F0
	b _0800B8FA
_0800B4F0:
	ldr r2, _0800B828 @ =gIntrManager
	movs r1, #0xba
	lsls r1, r1, #1
	adds r0, r2, r1
	mov r3, sl
	str r3, [r0]
	movs r0, #0xbc
	lsls r0, r0, #1
	adds r1, r2, r0
	ldr r0, _0800B82C @ =0x0400001C
	str r0, [r1]
	movs r3, #0xbe
	lsls r3, r3, #1
	adds r1, r2, r3
	ldr r0, _0800B830 @ =0xA6600001
	str r0, [r1]
	ldr r0, [r7, #0x34]
	lsls r0, r0, #0xf
	lsrs r5, r0, #0x10
	ldr r0, [r7, #0x38]
	ldr r1, _0800B834 @ =0xFFFFFA60
	adds r0, r0, r1
	asrs r0, r0, #3
	adds r0, #0x13
	lsls r0, r0, #0x10
	asrs r2, r0, #0x10
	adds r0, r2, #0
	adds r0, #0x9f
	cmp r0, #0x80
	ble _0800B548
	movs r1, #0x9f
	lsls r1, r1, #2
	add r1, sl
	adds r3, r2, #0
	lsls r2, r3, #0x10
	orrs r2, r5
_0800B538:
	str r2, [r1]
	subs r1, #4
	subs r4, #1
	cmp r4, #0
	blt _0800B548
	adds r0, r3, r4
	cmp r0, #0x80
	bgt _0800B538
_0800B548:
	ldr r0, [r7, #0x34]
	lsls r0, r0, #0xe
	lsrs r5, r0, #0x10
	ldr r0, [r7, #0x38]
	ldr r2, _0800B834 @ =0xFFFFFA60
	adds r0, r0, r2
	asrs r0, r0, #4
	adds r0, #0x1c
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	cmp r4, #0
	blt _0800B5BC
	lsls r0, r1, #0x10
	asrs r2, r0, #0x10
	adds r1, r2, r4
	adds r6, r0, #0
	cmp r1, #0x80
	ble _0800B594
	adds r1, r2, #0
	lsls r0, r4, #0x10
	rsbs r0, r0, #0
	movs r2, #0x80
	lsls r2, r2, #0x10
	adds r3, r0, r2
	lsls r2, r4, #2
	add r2, sl
	movs r0, #0x80
	lsls r0, r0, #9
	mov r8, r0
_0800B582:
	str r3, [r2]
	add r3, r8
	subs r2, #4
	subs r4, #1
	cmp r4, #0
	blt _0800B5BC
	adds r0, r1, r4
	cmp r0, #0x80
	bgt _0800B582
_0800B594:
	cmp r4, #0
	blt _0800B5BC
	asrs r2, r6, #0x10
	adds r0, r2, r4
	cmp r0, #0x77
	ble _0800B5BC
	lsls r0, r4, #2
	mov r3, sl
	adds r1, r0, r3
	adds r3, r2, #0
	lsls r2, r3, #0x10
	orrs r2, r5
_0800B5AC:
	str r2, [r1]
	subs r1, #4
	subs r4, #1
	cmp r4, #0
	blt _0800B5BC
	adds r0, r3, r4
	cmp r0, #0x77
	bgt _0800B5AC
_0800B5BC:
	ldr r0, [r7, #0x34]
	lsls r0, r0, #0xd
	lsrs r5, r0, #0x10
	ldr r0, [r7, #0x38]
	ldr r1, _0800B834 @ =0xFFFFFA60
	adds r0, r0, r1
	asrs r0, r0, #5
	adds r0, #0x20
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	cmp r4, #0
	blt _0800B62E
	lsls r0, r1, #0x10
	asrs r2, r0, #0x10
	adds r1, r2, r4
	adds r6, r0, #0
	cmp r1, #0x77
	ble _0800B606
	adds r3, r2, #0
	lsls r0, r4, #0x10
	movs r1, #0xee
	lsls r1, r1, #0xf
	subs r1, r1, r0
	lsls r2, r4, #2
	add r2, sl
	movs r0, #0x80
	lsls r0, r0, #9
	mov r8, r0
_0800B5F4:
	str r1, [r2]
	add r1, r8
	subs r2, #4
	subs r4, #1
	cmp r4, #0
	blt _0800B62E
	adds r0, r3, r4
	cmp r0, #0x77
	bgt _0800B5F4
_0800B606:
	cmp r4, #0
	blt _0800B62E
	asrs r2, r6, #0x10
	adds r0, r2, r4
	cmp r0, #0x70
	ble _0800B62E
	lsls r0, r4, #2
	mov r3, sl
	adds r1, r0, r3
	adds r3, r2, #0
	lsls r2, r3, #0x10
	orrs r2, r5
_0800B61E:
	str r2, [r1]
	subs r1, #4
	subs r4, #1
	cmp r4, #0
	blt _0800B62E
	adds r0, r3, r4
	cmp r0, #0x70
	bgt _0800B61E
_0800B62E:
	lsls r2, r4, #0x10
	ldr r0, [r7, #0x68]
	lsrs r0, r0, #1
	ldr r1, [r7, #0x34]
	asrs r1, r1, #2
	adds r0, r0, r1
	lsls r0, r0, #0x10
	lsrs r5, r0, #0x10
	ldr r0, [r7, #0x38]
	ldr r1, _0800B838 @ =0xFFFFFB00
	adds r0, r0, r1
	asrs r0, r0, #4
	adds r0, #0x18
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	movs r4, #0
	lsrs r3, r2, #0x10
	mov r8, r3
	asrs r2, r2, #0x10
	cmp r4, r2
	bgt _0800B676
	lsls r0, r1, #0x10
	asrs r0, r0, #0x10
	cmp r0, #0x26
	bgt _0800B676
	mov r6, sl
	adds r3, r0, #0
	lsls r1, r3, #0x10
	orrs r1, r5
_0800B668:
	stm r6!, {r1}
	adds r4, #1
	cmp r4, r2
	bgt _0800B676
	adds r0, r3, r4
	cmp r0, #0x26
	ble _0800B668
_0800B676:
	ldr r0, [r7, #0x68]
	lsrs r0, r0, #2
	ldr r1, [r7, #0x34]
	asrs r1, r1, #3
	adds r0, r0, r1
	lsls r0, r0, #0x10
	lsrs r5, r0, #0x10
	ldr r0, [r7, #0x38]
	ldr r1, _0800B838 @ =0xFFFFFB00
	adds r0, r0, r1
	asrs r0, r0, #5
	adds r0, #0x18
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	mov r2, r8
	lsls r0, r2, #0x10
	asrs r2, r0, #0x10
	str r0, [sp]
	cmp r4, r2
	bgt _0800B70A
	lsls r0, r1, #0x10
	asrs r3, r0, #0x10
	adds r1, r3, r4
	adds r6, r0, #0
	cmp r1, #0x26
	bgt _0800B6E0
	mov r8, r5
	lsls r0, r4, #0x10
	movs r1, #0x9c
	lsls r1, r1, #0xe
	subs r1, r1, r0
	lsls r0, r4, #2
	add r0, sl
	mov ip, r0
	ldr r0, _0800B83C @ =0xFFFF0000
	mov sb, r0
	str r3, [sp, #4]
_0800B6C0:
	adds r0, r1, #0
	mov r3, r8
	orrs r0, r3
	mov r3, ip
	adds r3, #4
	mov ip, r3
	subs r3, #4
	stm r3!, {r0}
	add r1, sb
	adds r4, #1
	cmp r4, r2
	bgt _0800B70A
	ldr r3, [sp, #4]
	adds r0, r3, r4
	cmp r0, #0x26
	ble _0800B6C0
_0800B6E0:
	ldr r0, [sp]
	asrs r2, r0, #0x10
	cmp r4, r2
	bgt _0800B70A
	asrs r1, r6, #0x10
	adds r0, r1, r4
	cmp r0, #0x34
	bgt _0800B70A
	lsls r0, r4, #2
	mov r3, sl
	adds r6, r0, r3
	adds r3, r1, #0
	lsls r1, r3, #0x10
	orrs r1, r5
_0800B6FC:
	stm r6!, {r1}
	adds r4, #1
	cmp r4, r2
	bgt _0800B70A
	adds r0, r3, r4
	cmp r0, #0x34
	ble _0800B6FC
_0800B70A:
	ldr r0, [r7, #0x68]
	lsrs r0, r0, #3
	ldr r1, [r7, #0x34]
	asrs r1, r1, #4
	adds r0, r0, r1
	lsls r0, r0, #0x10
	lsrs r5, r0, #0x10
	ldr r0, [r7, #0x38]
	ldr r1, _0800B838 @ =0xFFFFFB00
	adds r0, r0, r1
	asrs r0, r0, #6
	adds r0, #0x18
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	ldr r3, [sp]
	asrs r2, r3, #0x10
	cmp r4, r2
	bgt _0800B79A
	lsls r0, r1, #0x10
	asrs r3, r0, #0x10
	adds r1, r3, r4
	adds r6, r0, #0
	cmp r1, #0x34
	bgt _0800B770
	mov r8, r5
	lsls r0, r4, #0x10
	movs r1, #0xd4
	lsls r1, r1, #0xe
	subs r1, r1, r0
	lsls r0, r4, #2
	add r0, sl
	mov ip, r0
	ldr r0, _0800B83C @ =0xFFFF0000
	mov sb, r0
	str r3, [sp, #4]
_0800B750:
	adds r0, r1, #0
	mov r3, r8
	orrs r0, r3
	mov r3, ip
	adds r3, #4
	mov ip, r3
	subs r3, #4
	stm r3!, {r0}
	add r1, sb
	adds r4, #1
	cmp r4, r2
	bgt _0800B79A
	ldr r3, [sp, #4]
	adds r0, r3, r4
	cmp r0, #0x34
	ble _0800B750
_0800B770:
	ldr r0, [sp]
	asrs r2, r0, #0x10
	cmp r4, r2
	bgt _0800B79A
	asrs r1, r6, #0x10
	adds r0, r1, r4
	cmp r0, #0x3f
	bgt _0800B79A
	lsls r0, r4, #2
	mov r3, sl
	adds r6, r0, r3
	adds r3, r1, #0
	lsls r1, r3, #0x10
	orrs r1, r5
_0800B78C:
	stm r6!, {r1}
	adds r4, #1
	cmp r4, r2
	bgt _0800B79A
	adds r0, r3, r4
	cmp r0, #0x3f
	ble _0800B78C
_0800B79A:
	ldr r0, [r7, #0x68]
	lsrs r0, r0, #4
	ldr r1, [r7, #0x34]
	asrs r1, r1, #5
	adds r0, r0, r1
	lsls r0, r0, #0x10
	lsrs r5, r0, #0x10
	ldr r0, [r7, #0x38]
	ldr r1, _0800B838 @ =0xFFFFFB00
	adds r0, r0, r1
	asrs r0, r0, #7
	adds r0, #0x18
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	ldr r3, [sp]
	asrs r2, r3, #0x10
	cmp r4, r2
	bgt _0800B84A
	lsls r0, r1, #0x10
	asrs r1, r0, #0x10
	mov r8, r1
	adds r1, r1, r4
	adds r6, r0, #0
	cmp r1, #0x3f
	bgt _0800B804
	mov sb, r5
	lsls r0, r4, #0x10
	rsbs r0, r0, #0
	movs r1, #0x80
	lsls r1, r1, #0xf
	adds r3, r0, r1
	lsls r0, r4, #2
	add r0, sl
	mov ip, r0
	str r2, [sp, #8]
	mov r1, r8
_0800B7E2:
	adds r0, r3, #0
	mov r2, sb
	orrs r0, r2
	mov r2, ip
	adds r2, #4
	mov ip, r2
	subs r2, #4
	stm r2!, {r0}
	ldr r0, _0800B83C @ =0xFFFF0000
	adds r3, r3, r0
	adds r4, #1
	ldr r2, [sp, #8]
	cmp r4, r2
	bgt _0800B84A
	adds r0, r1, r4
	cmp r0, #0x3f
	ble _0800B7E2
_0800B804:
	ldr r3, [sp]
	asrs r2, r3, #0x10
	cmp r4, r2
	bgt _0800B84A
	asrs r1, r6, #0x10
	adds r0, r1, r4
	cmp r0, #0x47
	bgt _0800B84A
	lsls r0, r4, #2
	mov r3, sl
	adds r6, r0, r3
	adds r3, r1, #0
	lsls r1, r3, #0x10
	orrs r1, r5
_0800B820:
	stm r6!, {r1}
	adds r4, #1
	b _0800B840
	.align 2, 0
_0800B828: .4byte gIntrManager
_0800B82C: .4byte 0x0400001C
_0800B830: .4byte 0xA6600001
_0800B834: .4byte 0xFFFFFA60
_0800B838: .4byte 0xFFFFFB00
_0800B83C: .4byte 0xFFFF0000
_0800B840:
	cmp r4, r2
	bgt _0800B84A
	adds r0, r3, r4
	cmp r0, #0x47
	ble _0800B820
_0800B84A:
	ldr r0, [r7, #0x68]
	lsrs r0, r0, #5
	ldr r1, [r7, #0x34]
	asrs r1, r1, #6
	adds r0, r0, r1
	lsls r0, r0, #0x10
	lsrs r5, r0, #0x10
	ldr r0, [r7, #0x38]
	ldr r7, _0800B90C @ =0xFFFFFB00
	adds r0, r0, r7
	asrs r0, r0, #8
	adds r0, #0x18
	lsls r0, r0, #0x10
	lsrs r1, r0, #0x10
	ldr r0, [sp]
	asrs r2, r0, #0x10
	cmp r4, r2
	bgt _0800B8FA
	lsls r0, r1, #0x10
	asrs r3, r0, #0x10
	adds r1, r3, r4
	adds r6, r0, #0
	cmp r1, #0x47
	bgt _0800B8AC
	mov r8, r5
	lsls r0, r4, #0x10
	movs r1, #0x90
	lsls r1, r1, #0xf
	subs r1, r1, r0
	lsls r0, r4, #2
	add r0, sl
	mov ip, r0
	ldr r7, _0800B910 @ =0xFFFF0000
	mov sb, r7
_0800B88E:
	adds r0, r1, #0
	mov r7, r8
	orrs r0, r7
	mov r7, ip
	adds r7, #4
	mov ip, r7
	subs r7, #4
	stm r7!, {r0}
	add r1, sb
	adds r4, #1
	cmp r4, r2
	bgt _0800B8FA
	adds r0, r3, r4
	cmp r0, #0x47
	ble _0800B88E
_0800B8AC:
	ldr r0, [sp]
	asrs r7, r0, #0x10
	cmp r4, r7
	bgt _0800B8FA
	asrs r1, r6, #0x10
	adds r0, r1, r4
	cmp r0, #0x53
	bgt _0800B8D8
	lsls r0, r4, #2
	mov r2, sl
	adds r6, r0, r2
	adds r3, r1, #0
	lsls r1, r3, #0x10
	orrs r1, r5
	adds r2, r7, #0
_0800B8CA:
	stm r6!, {r1}
	adds r4, #1
	cmp r4, r2
	bgt _0800B8FA
	adds r0, r3, r4
	cmp r0, #0x53
	ble _0800B8CA
_0800B8D8:
	ldr r3, [sp]
	asrs r0, r3, #0x10
	cmp r4, r0
	bgt _0800B8FA
	adds r2, r0, #0
	lsls r0, r4, #0x10
	movs r1, #0xe4
	lsls r1, r1, #0xf
	subs r1, r1, r0
	lsls r0, r4, #2
	add r0, sl
	ldr r3, _0800B910 @ =0xFFFF0000
_0800B8F0:
	stm r0!, {r1}
	adds r1, r1, r3
	adds r4, #1
	cmp r4, r2
	ble _0800B8F0
_0800B8FA:
	add sp, #0xc
	pop {r3, r4, r5}
	mov r8, r3
	mov sb, r4
	mov sl, r5
	pop {r4, r5, r6, r7}
	pop {r0}
	bx r0
	.align 2, 0
_0800B90C: .4byte 0xFFFFFB00
_0800B910: .4byte 0xFFFF0000
