.balign 4, 0

.global gCharaGraphics_zero_shield_throw
gCharaGraphics_zero_shield_throw:
ZeroShieldThrow0: @ Graphic 0
	graphic BPP4, src=ZeroShieldThrow0_Tiles, size=800, tile=0, rowsize=200

ZeroShieldThrow1: @ Graphic 1
	graphic BPP4, src=ZeroShieldThrow1_Tiles, size=704, tile=0, rowsize=176

ZeroShieldThrow2: @ Graphic 2
	graphic BPP4, src=ZeroShieldThrow2_Tiles, size=704, tile=0, rowsize=176

ZeroShieldThrow3: @ Graphic 3
	graphic BPP4, src=ZeroShieldThrow3_Tiles, size=1024, tile=0, rowsize=256

ZeroShieldThrow4: @ Graphic 4
	graphic BPP4, src=ZeroShieldThrow4_Tiles, size=640, tile=0, rowsize=160

ZeroShieldThrow5: @ Graphic 5
	graphic BPP4, src=ZeroShieldThrow5_Tiles, size=640, tile=0, rowsize=160

ZeroShieldThrow6: @ Graphic 6
	graphic BPP4, src=ZeroShieldThrow6_Tiles, size=736, tile=0, rowsize=184

ZeroShieldThrow7: @ Graphic 7
	graphic BPP4, src=ZeroShieldThrow7_Tiles, size=672, tile=0, rowsize=168

ZeroShieldThrow8: @ Graphic 8
	graphic BPP4, src=ZeroShieldThrow8_Tiles, size=1056, tile=0, rowsize=264

ZeroShieldThrow0_Tiles: .incbin "sprites/chara/zero/shield/throw/sheet/0.4bpp"

ZeroShieldThrow1_Tiles: .incbin "sprites/chara/zero/shield/throw/sheet/1.4bpp"

ZeroShieldThrow2_Tiles: .incbin "sprites/chara/zero/shield/throw/sheet/2.4bpp"

ZeroShieldThrow3_Tiles: .incbin "sprites/chara/zero/shield/throw/sheet/3.4bpp"

ZeroShieldThrow4_Tiles: .incbin "sprites/chara/zero/shield/throw/sheet/4.4bpp"

ZeroShieldThrow5_Tiles: .incbin "sprites/chara/zero/shield/throw/sheet/5.4bpp"

ZeroShieldThrow6_Tiles: .incbin "sprites/chara/zero/shield/throw/sheet/6.4bpp"

ZeroShieldThrow7_Tiles: .incbin "sprites/chara/zero/shield/throw/sheet/7.4bpp"

ZeroShieldThrow8_Tiles: .incbin "sprites/chara/zero/shield/throw/sheet/8.4bpp"
