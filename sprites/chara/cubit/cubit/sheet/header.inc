.balign 4, 0

.global gCharaGraphics_cubit_cubit
gCharaGraphics_cubit_cubit:
CubitCubit0: @ Graphic 0
	graphic BPP4, src=CubitCubit0_Tiles, size=3040, tile=512, rowsize=760
	palette src=CubitCubit0_Pal, size=32, dst=4

CubitCubit1: @ Graphic 1
	graphic BPP4, src=CubitCubit1_Tiles, size=3136, tile=512, rowsize=784
	palette src=CubitCubit1_Pal, size=32, dst=4

CubitCubit2: @ Graphic 2
	graphic BPP4, src=CubitCubit2_Tiles, size=2848, tile=512, rowsize=712
	palette src=CubitCubit2_Pal, size=32, dst=4

CubitCubit3: @ Graphic 3
	graphic BPP4, src=CubitCubit3_Tiles, size=2912, tile=512, rowsize=728
	palette src=CubitCubit3_Pal, size=32, dst=4

CubitCubit4: @ Graphic 4
	graphic BPP4, src=CubitCubit4_Tiles, size=2368, tile=512, rowsize=592
	palette src=CubitCubit4_Pal, size=32, dst=4

CubitCubit5: @ Graphic 5
	graphic BPP4, src=CubitCubit5_Tiles, size=3264, tile=512, rowsize=816
	palette src=CubitCubit5_Pal, size=32, dst=4

CubitCubit6: @ Graphic 6
	graphic BPP4, src=CubitCubit6_Tiles, size=2592, tile=512, rowsize=648
	palette src=CubitCubit6_Pal, size=32, dst=4

CubitCubit7: @ Graphic 7
	graphic BPP4, src=CubitCubit7_Tiles, size=1792, tile=512, rowsize=448
	palette src=CubitCubit7_Pal, size=32, dst=4

CubitCubit8: @ Graphic 8
	graphic BPP4, src=CubitCubit8_Tiles, size=2592, tile=512, rowsize=648
	palette src=CubitCubit8_Pal, size=32, dst=4

CubitCubit0_Tiles: .incbin "sprites/chara/cubit/cubit/sheet/0.4bpp"
CubitCubit0_Pal: .incbin "sprites/chara/cubit/cubit/sheet/0.gbapal"

CubitCubit1_Tiles: .incbin "sprites/chara/cubit/cubit/sheet/1.4bpp"
CubitCubit1_Pal: .incbin "sprites/chara/cubit/cubit/sheet/1.gbapal"

CubitCubit2_Tiles: .incbin "sprites/chara/cubit/cubit/sheet/2.4bpp"
CubitCubit2_Pal: .incbin "sprites/chara/cubit/cubit/sheet/2.gbapal"

CubitCubit3_Tiles: .incbin "sprites/chara/cubit/cubit/sheet/3.4bpp"
CubitCubit3_Pal: .incbin "sprites/chara/cubit/cubit/sheet/3.gbapal"

CubitCubit4_Tiles: .incbin "sprites/chara/cubit/cubit/sheet/4.4bpp"
CubitCubit4_Pal: .incbin "sprites/chara/cubit/cubit/sheet/4.gbapal"

CubitCubit5_Tiles: .incbin "sprites/chara/cubit/cubit/sheet/5.4bpp"
CubitCubit5_Pal: .incbin "sprites/chara/cubit/cubit/sheet/5.gbapal"

CubitCubit6_Tiles: .incbin "sprites/chara/cubit/cubit/sheet/6.4bpp"
CubitCubit6_Pal: .incbin "sprites/chara/cubit/cubit/sheet/6.gbapal"

CubitCubit7_Tiles: .incbin "sprites/chara/cubit/cubit/sheet/7.4bpp"
CubitCubit7_Pal: .incbin "sprites/chara/cubit/cubit/sheet/7.gbapal"

CubitCubit8_Tiles: .incbin "sprites/chara/cubit/cubit/sheet/8.4bpp"
CubitCubit8_Pal: .incbin "sprites/chara/cubit/cubit/sheet/8.gbapal"
