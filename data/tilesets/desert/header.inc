.section .rodata
.balign 4, 0

.global gDesertTilesetGraphics
gDesertTilesetGraphics:

DesertTileset0: @ 0x0876D6F8
	graphic LZ77|BPP4, src=DesertTileset0_Tiles, size=9524, tile=0, rowsize=256
	palette src=DesertTileset0_Pal, size=224, dst=2

DesertTileset1: @ 0x0876D70C
	graphic BPP4, src=DesertTileset1_Tiles, size=15616, tile=512, rowsize=256
	palette src=DesertTileset1_Pal, size=224, dst=9

DesertTileset2: @ 0x0876D720
	graphic BPP4, src=DesertTileset2_Tiles, size=3648, tile=512, rowsize=256
	palette src=DesertTileset2_Pal, size=32, dst=9

DesertTileset3: @ 0x0876D734
	graphic LZ77|BPP4, src=DesertTileset3_Tiles, size=2712, tile=512, rowsize=256
	palette src=DesertTileset3_Pal, size=32, dst=9

DesertTileset0_Tiles: .incbin "data/tilesets/desert/desert0.4bpp.lz"
DesertTileset0_Pal: .incbin "data/tilesets/desert/desert0.gbapal"

DesertTileset1_Tiles: .incbin "data/tilesets/desert/desert1.4bpp"
DesertTileset1_Pal: .incbin "data/tilesets/desert/desert1.gbapal"

DesertTileset2_Tiles: .incbin "data/tilesets/desert/desert2.4bpp"
DesertTileset2_Pal: .incbin "data/tilesets/desert/desert2.gbapal"

DesertTileset3_Tiles: .incbin "data/tilesets/desert/desert3.4bpp.lz"
DesertTileset3_Pal: .incbin "data/tilesets/desert/desert3.gbapal"
