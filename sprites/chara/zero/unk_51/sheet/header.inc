.balign 4, 0

.global gCharaGraphics_zero_unk_51
gCharaGraphics_zero_unk_51:
ZeroUnk510: @ Graphic 0
	graphic BPP4, src=ZeroUnk510_Tiles, size=1248, tile=0, rowsize=312

ZeroUnk511: @ Graphic 1
	graphic BPP4, src=ZeroUnk511_Tiles, size=1120, tile=0, rowsize=280

ZeroUnk512: @ Graphic 2
	graphic BPP4, src=ZeroUnk512_Tiles, size=1440, tile=0, rowsize=360

ZeroUnk510_Tiles: .incbin "sprites/chara/zero/unk_51/sheet/0.4bpp"

ZeroUnk511_Tiles: .incbin "sprites/chara/zero/unk_51/sheet/1.4bpp"

ZeroUnk512_Tiles: .incbin "sprites/chara/zero/unk_51/sheet/2.4bpp"
