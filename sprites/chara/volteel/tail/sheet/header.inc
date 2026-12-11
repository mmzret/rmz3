.balign 4, 0

.global gCharaGraphics_volteel_tail
gCharaGraphics_volteel_tail:
VolteelTail0: @ Graphic 0
	graphic BPP4, src=VolteelTail0_Tiles, size=4576, tile=768, rowsize=1144
	palette src=VolteelTail0_Pal, size=32, dst=5

VolteelTail0_Tiles: .incbin "sprites/chara/volteel/tail/sheet/0.4bpp"
VolteelTail0_Pal: .incbin "sprites/chara/volteel/tail/sheet/0.gbapal"
