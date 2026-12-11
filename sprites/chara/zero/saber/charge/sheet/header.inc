.balign 4, 0

.global gCharaGraphics_zero_saber_charge
gCharaGraphics_zero_saber_charge:
ZeroSaberCharge0: @ Graphic 0
	graphic BPP4, src=ZeroSaberCharge0_Tiles, size=928, tile=0, rowsize=232

ZeroSaberCharge1: @ Graphic 1
	graphic BPP4, src=ZeroSaberCharge1_Tiles, size=928, tile=0, rowsize=232

ZeroSaberCharge2: @ Graphic 2
	graphic BPP4, src=ZeroSaberCharge2_Tiles, size=832, tile=0, rowsize=208

ZeroSaberCharge3: @ Graphic 3
	graphic BPP4, src=ZeroSaberCharge3_Tiles, size=928, tile=0, rowsize=232

ZeroSaberCharge4: @ Graphic 4
	graphic BPP4, src=ZeroSaberCharge4_Tiles, size=1344, tile=0, rowsize=336

ZeroSaberCharge5: @ Graphic 5
	graphic BPP4, src=ZeroSaberCharge5_Tiles, size=768, tile=0, rowsize=192

ZeroSaberCharge0_Tiles: .incbin "sprites/chara/zero/saber/charge/sheet/0.4bpp"

ZeroSaberCharge1_Tiles: .incbin "sprites/chara/zero/saber/charge/sheet/1.4bpp"

ZeroSaberCharge2_Tiles: .incbin "sprites/chara/zero/saber/charge/sheet/2.4bpp"

ZeroSaberCharge3_Tiles: .incbin "sprites/chara/zero/saber/charge/sheet/3.4bpp"

ZeroSaberCharge4_Tiles: .incbin "sprites/chara/zero/saber/charge/sheet/4.4bpp"

ZeroSaberCharge5_Tiles: .incbin "sprites/chara/zero/saber/charge/sheet/5.4bpp"
