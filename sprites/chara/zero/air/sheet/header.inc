.balign 4, 0

.global gCharaGraphics_zero_air
gCharaGraphics_zero_air:
ZeroAir0: @ Graphic 0
	graphic BPP4, src=ZeroAir0_Tiles, size=704, tile=0, rowsize=176

ZeroAir1: @ Graphic 1
	graphic BPP4, src=ZeroAir1_Tiles, size=768, tile=0, rowsize=192

ZeroAir2: @ Graphic 2
	graphic BPP4, src=ZeroAir2_Tiles, size=1216, tile=0, rowsize=304

ZeroAir3: @ Graphic 3
	graphic BPP4, src=ZeroAir3_Tiles, size=1408, tile=0, rowsize=352

ZeroAir4: @ Graphic 4
	graphic BPP4, src=ZeroAir4_Tiles, size=1216, tile=0, rowsize=304

ZeroAir5: @ Graphic 5
	graphic BPP4, src=ZeroAir5_Tiles, size=768, tile=0, rowsize=192

ZeroAir6: @ Graphic 6
	graphic BPP4, src=ZeroAir6_Tiles, size=736, tile=0, rowsize=184

ZeroAir7: @ Graphic 7
	graphic BPP4, src=ZeroAir7_Tiles, size=704, tile=0, rowsize=176

ZeroAir8: @ Graphic 8
	graphic BPP4, src=ZeroAir8_Tiles, size=800, tile=0, rowsize=200

ZeroAir9: @ Graphic 9
	graphic BPP4, src=ZeroAir9_Tiles, size=1152, tile=0, rowsize=288

ZeroAir0_Tiles: .incbin "sprites/chara/zero/air/sheet/0.4bpp"

ZeroAir1_Tiles: .incbin "sprites/chara/zero/air/sheet/1.4bpp"

ZeroAir2_Tiles: .incbin "sprites/chara/zero/air/sheet/2.4bpp"

ZeroAir3_Tiles: .incbin "sprites/chara/zero/air/sheet/3.4bpp"

ZeroAir4_Tiles: .incbin "sprites/chara/zero/air/sheet/4.4bpp"

ZeroAir5_Tiles: .incbin "sprites/chara/zero/air/sheet/5.4bpp"

ZeroAir6_Tiles: .incbin "sprites/chara/zero/air/sheet/6.4bpp"

ZeroAir7_Tiles: .incbin "sprites/chara/zero/air/sheet/7.4bpp"

ZeroAir8_Tiles: .incbin "sprites/chara/zero/air/sheet/8.4bpp"

ZeroAir9_Tiles: .incbin "sprites/chara/zero/air/sheet/9.4bpp"
