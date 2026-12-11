.balign 4, 0

.global gCharaGraphics_zero_saber_gale
gCharaGraphics_zero_saber_gale:
ZeroSaberGale0: @ Graphic 0
	graphic BPP4, src=ZeroSaberGale0_Tiles, size=1248, tile=0, rowsize=312

ZeroSaberGale1: @ Graphic 1
	graphic BPP4, src=ZeroSaberGale1_Tiles, size=896, tile=0, rowsize=224

ZeroSaberGale2: @ Graphic 2
	graphic BPP4, src=ZeroSaberGale2_Tiles, size=544, tile=0, rowsize=136

ZeroSaberGale0_Tiles: .incbin "sprites/chara/zero/saber/gale/sheet/0.4bpp"

ZeroSaberGale1_Tiles: .incbin "sprites/chara/zero/saber/gale/sheet/1.4bpp"

ZeroSaberGale2_Tiles: .incbin "sprites/chara/zero/saber/gale/sheet/2.4bpp"
