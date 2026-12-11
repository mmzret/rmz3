.balign 4, 0

.global gCharaGraphics_unk_195
gCharaGraphics_unk_195:
Unk1950: @ Graphic 0
	graphic BPP4, src=Unk1950_Tiles, size=960, tile=380, rowsize=240
	palette src=Unk1950_Pal, size=32, dst=2

Unk1950_Tiles: .incbin "sprites/chara/unk_195/sheet/0.4bpp"
Unk1950_Pal: .incbin "sprites/chara/unk_195/sheet/0.gbapal"
