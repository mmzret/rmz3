.balign 4, 0

.global gCharaGraphics_megamilpa
gCharaGraphics_megamilpa:
Megamilpa0: @ Graphic 0
	graphic BPP4, src=Megamilpa0_Tiles, size=6688, tile=512, rowsize=1672
	palette src=Megamilpa0_Pal, size=32, dst=4

Megamilpa0_Tiles: .incbin "sprites/chara/megamilpa/sheet/0.4bpp"
Megamilpa0_Pal: .incbin "sprites/chara/megamilpa/sheet/0.gbapal"
