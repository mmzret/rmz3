.balign 4, 0

.global gCharaGraphics_aztec_falcon
gCharaGraphics_aztec_falcon:
AztecFalcon0: @ Graphic 0
	graphic BPP4, src=AztecFalcon0_Tiles, size=2848, tile=512, rowsize=712
	palette src=AztecFalcon0_Pal, size=32, dst=6

AztecFalcon0_Tiles: .incbin "sprites/chara/aztec_falcon/sheet/0.4bpp"
AztecFalcon0_Pal: .incbin "sprites/chara/aztec_falcon/sheet/0.gbapal"
