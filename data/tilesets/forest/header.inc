.section .rodata
.balign 4, 0

.global gForestTilesetGraphics
gForestTilesetGraphics:

ForestTileset0: @ 0x08775454
	graphic LZ77|BPP4, src=ForestTileset0_Tiles, size=10524, tile=0, rowsize=256
	palette src=ForestTileset0_Pal, size=224, dst=2

ForestTileset1: @ 0x08775468
	graphic LZ77|BPP4, src=ForestTileset1_Tiles, size=12880, tile=512, rowsize=256
	palette src=ForestTileset1_Pal, size=192, dst=9

ForestTileset2: @ 0x0877547C
	graphic LZ77|BPP4, src=ForestTileset2_Tiles, size=6672, tile=0, rowsize=256
	palette src=ForestTileset2_Pal, size=224, dst=2

ForestTileset3: @ 0x08775490
	graphic LZ77|BPP4, src=ForestTileset3_Tiles, size=7516, tile=512, rowsize=256
	palette src=ForestTileset3_Pal, size=224, dst=9

ForestTileset0_Tiles: .incbin "data/tilesets/forest/forest0.4bpp.lz"
ForestTileset0_Pal: .incbin "data/tilesets/forest/forest0.gbapal"

ForestTileset1_Tiles: .incbin "data/tilesets/forest/forest1.4bpp.lz"
ForestTileset1_Pal: .incbin "data/tilesets/forest/forest1.gbapal"

ForestTileset2_Tiles: .incbin "data/tilesets/forest/forest2.4bpp.lz"
ForestTileset2_Pal: .incbin "data/tilesets/forest/forest2.gbapal"

ForestTileset3_Tiles: .incbin "data/tilesets/forest/forest3.4bpp.lz"
ForestTileset3_Pal: .incbin "data/tilesets/forest/forest3.gbapal"
