	push {r4, lr}
	adds r4, r0, #0
	ldrb r1, [r4, #0xd]
	cmp r1, #7
	beq _0806998A
	ldrb r0, [r4, #0x10]
	cmp r0, #2
	beq _0806998A
	cmp r0, #5
	beq _0806998A
	adds r0, r4, #0
	adds r0, #0xb4
	ldr r0, [r0]
	cmp r0, #0
	bne _0806998A
	ldrb r0, [r4, #0xf]
	cmp r0, #0
	beq _08069906
	cmp r0, #1
	beq _08069948
	b _0806998A
_08069906:
	adds r0, r4, #0
	bl IsFrozen
	cmp r0, #0
	beq _0806998A
	ldr r1, _08069940 @ =sShrimporinUpdates1
	ldrb r0, [r4, #0xd]
	lsls r0, r0, #2
	adds r0, r0, r1
	ldr r1, [r0]
	adds r0, r4, #0
	bl _call_via_r1
	ldr r1, _08069944 @ =sShrimporinUpdates2
	ldrb r0, [r4, #0xd]
	lsls r0, r0, #2
	adds r0, r0, r1
	ldr r1, [r0]
	adds r0, r4, #0
	bl _call_via_r1
	ldrb r0, [r4, #0xf]
	adds r0, #1
	strb r0, [r4, #0xf]
	adds r0, r4, #0
	bl Entity_UpdateMotion
_0806993C:
	movs r0, #1
	b _0806998C
	.align 2, 0
_08069940: .4byte sShrimporinUpdates1
_08069944: .4byte sShrimporinUpdates2
_08069948:
	cmp r1, #2
	bne _08069966
	ldrb r0, [r4, #0x13]
	movs r1, #3
	ands r0, r1
	cmp r0, #0
	bne _08069960
	ldr r0, [r4, #0x54]
	ldr r1, [r4, #0x58]
	ldrb r2, [r4, #0x11]
	bl CreateShrimporinBurrow
_08069960:
	ldrb r0, [r4, #0x13]
	adds r0, #1
	strb r0, [r4, #0x13]
_08069966:
	adds r0, r4, #0
	bl IsFrozen
	cmp r0, #0
	beq _08069988
	adds r0, r4, #0
	adds r0, #0x8c
	ldr r0, [r0]
	ldr r1, _08069984 @ =0x00020001
	ands r0, r1
	cmp r0, r1
	bne _0806993C
	movs r0, #0
	strb r0, [r4, #0xf]
	b _0806998C
	.align 2, 0
_08069984: .4byte 0x00020001
_08069988:
	strb r0, [r4, #0xf]
_0806998A:
	movs r0, #0
_0806998C:
	pop {r4}
	pop {r1}
	bx r1
