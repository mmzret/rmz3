.section .rodata
.balign 4, 0

.global gRuinTilesetGraphics
gRuinTilesetGraphics:

RuinTileset0: @ 0x08756C84
	graphic LZ77|BPP4, src=RuinTileset0_Tiles, size=11872, tile=0, rowsize=256
	palette src=RuinTileset0_Pal, size=160, dst=2

RuinTileset1: @ 0x08756C98
	graphic LZ77|BPP4, src=RuinTileset1_Tiles, size=10356, tile=512, rowsize=256
	palette src=RuinTileset1_Pal, size=192, dst=9

RuinTileset2: @ 0x08756CAC
	graphic LZ77|BPP4, src=RuinTileset2_Tiles, size=11388, tile=512, rowsize=256
	palette src=RuinTileset2_Pal, size=160, dst=9

RuinTileset3: @ 0x08756CC0
	graphic LZ77|BPP4, src=RuinTileset3_Tiles, size=9492, tile=0, rowsize=256
	palette src=RuinTileset3_Pal, size=96, dst=2

RuinTileset0_Tiles: .incbin "data/tilesets/ruin/ruin0.4bpp.lz"
RuinTileset0_Pal: .incbin "data/tilesets/ruin/ruin0.gbapal"

RuinTileset1_Tiles: .incbin "data/tilesets/ruin/ruin1.4bpp.lz"
RuinTileset1_Pal: .incbin "data/tilesets/ruin/ruin1.gbapal"

RuinTileset2_Tiles: .incbin "data/tilesets/ruin/ruin2.4bpp.lz"
RuinTileset2_Pal: .incbin "data/tilesets/ruin/ruin2.gbapal"

RuinTileset3_Tiles: .incbin "data/tilesets/ruin/ruin3.4bpp.lz"
RuinTileset3_Pal: .incbin "data/tilesets/ruin/ruin3.gbapal"
