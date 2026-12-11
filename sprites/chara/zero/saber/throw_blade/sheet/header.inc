.balign 4, 0

.global gCharaGraphics_zero_saber_throw_blade
gCharaGraphics_zero_saber_throw_blade:
ZeroSaberThrowBlade0: @ Graphic 0
	graphic BPP4, src=ZeroSaberThrowBlade0_Tiles, size=1344, tile=0, rowsize=336

ZeroSaberThrowBlade1: @ Graphic 1
	graphic BPP4, src=ZeroSaberThrowBlade1_Tiles, size=1440, tile=0, rowsize=360

ZeroSaberThrowBlade2: @ Graphic 2
	graphic BPP4, src=ZeroSaberThrowBlade2_Tiles, size=960, tile=0, rowsize=240

ZeroSaberThrowBlade3: @ Graphic 3
	graphic BPP4, src=ZeroSaberThrowBlade3_Tiles, size=608, tile=0, rowsize=152

ZeroSaberThrowBlade0_Tiles: .incbin "sprites/chara/zero/saber/throw_blade/sheet/0.4bpp"

ZeroSaberThrowBlade1_Tiles: .incbin "sprites/chara/zero/saber/throw_blade/sheet/1.4bpp"

ZeroSaberThrowBlade2_Tiles: .incbin "sprites/chara/zero/saber/throw_blade/sheet/2.4bpp"

ZeroSaberThrowBlade3_Tiles: .incbin "sprites/chara/zero/saber/throw_blade/sheet/3.4bpp"
