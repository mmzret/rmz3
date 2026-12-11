.balign 4, 0

.global gCharaGraphics_hellbat_bat
gCharaGraphics_hellbat_bat:
HellbatBat0: @ Graphic 0
	graphic BPP4, src=HellbatBat0_Tiles, size=2144, tile=896, rowsize=536
	palette src=HellbatBat0_Pal, size=32, dst=6

HellbatBat0_Tiles: .incbin "sprites/chara/hellbat/bat/sheet/0.4bpp"
HellbatBat0_Pal: .incbin "sprites/chara/hellbat/bat/sheet/0.gbapal"
