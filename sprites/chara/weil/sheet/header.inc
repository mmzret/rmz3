.balign 4, 0

.global gCharaGraphics_weil
gCharaGraphics_weil:
Weil0: @ Graphic 0
	graphic BPP4, src=Weil0_Tiles, size=1984, tile=512, rowsize=496
	palette src=Weil0_Pal, size=32, dst=4

Weil1: @ Graphic 1
	graphic BPP4, src=Weil1_Tiles, size=1728, tile=512, rowsize=432
	palette src=Weil1_Pal, size=32, dst=4

Weil2: @ Graphic 2
	graphic BPP4, src=Weil2_Tiles, size=1600, tile=512, rowsize=400
	palette src=Weil2_Pal, size=32, dst=4

Weil3: @ Graphic 3
	graphic BPP4, src=Weil3_Tiles, size=1792, tile=512, rowsize=448
	palette src=Weil3_Pal, size=32, dst=4

Weil0_Tiles: .incbin "sprites/chara/weil/sheet/0.4bpp"
Weil0_Pal: .incbin "sprites/chara/weil/sheet/0.gbapal"

Weil1_Tiles: .incbin "sprites/chara/weil/sheet/1.4bpp"
Weil1_Pal: .incbin "sprites/chara/weil/sheet/1.gbapal"

Weil2_Tiles: .incbin "sprites/chara/weil/sheet/2.4bpp"
Weil2_Pal: .incbin "sprites/chara/weil/sheet/2.gbapal"

Weil3_Tiles: .incbin "sprites/chara/weil/sheet/3.4bpp"
Weil3_Pal: .incbin "sprites/chara/weil/sheet/3.gbapal"
