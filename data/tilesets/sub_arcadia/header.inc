.section .rodata
.balign 4, 0

.global gSubArcadiaTilesetGraphics
gSubArcadiaTilesetGraphics:

SubArcadiaTileset0: @ 0x087AF1E4
	graphic LZ77|BPP4, src=SubArcadiaTileset0_Tiles, size=8756, tile=0, rowsize=256
	palette src=SubArcadiaTileset0_Pal, size=224, dst=2

SubArcadiaTileset1: @ 0x087AF1F8
	graphic LZ77|BPP4, src=SubArcadiaTileset1_Tiles, size=8636, tile=512, rowsize=256
	palette src=SubArcadiaTileset1_Pal, size=160, dst=9

SubArcadiaTileset2: @ 0x087AF20C
	graphic LZ77|BPP4, src=SubArcadiaTileset2_Tiles, size=5840, tile=0, rowsize=256
	palette src=SubArcadiaTileset2_Pal, size=128, dst=2

SubArcadiaTileset3: @ 0x087AF220
	graphic LZ77|BPP4, src=SubArcadiaTileset3_Tiles, size=10056, tile=512, rowsize=256
	palette src=SubArcadiaTileset3_Pal, size=224, dst=9

SubArcadiaTileset0_Tiles: .incbin "data/tilesets/sub_arcadia/sub_arcadia0.4bpp.lz"
SubArcadiaTileset0_Pal: .incbin "data/tilesets/sub_arcadia/sub_arcadia0.gbapal"

SubArcadiaTileset1_Tiles: .incbin "data/tilesets/sub_arcadia/sub_arcadia1.4bpp.lz"
SubArcadiaTileset1_Pal: .incbin "data/tilesets/sub_arcadia/sub_arcadia1.gbapal"

SubArcadiaTileset2_Tiles: .incbin "data/tilesets/sub_arcadia/sub_arcadia2.4bpp.lz"
SubArcadiaTileset2_Pal: .incbin "data/tilesets/sub_arcadia/sub_arcadia2.gbapal"

SubArcadiaTileset3_Tiles: .incbin "data/tilesets/sub_arcadia/sub_arcadia3.4bpp.lz"
SubArcadiaTileset3_Pal: .incbin "data/tilesets/sub_arcadia/sub_arcadia3.gbapal"
