.section .rodata
.balign 4, 0

.global gAntarcticTilesetGraphics
gAntarcticTilesetGraphics:

AntarcticTileset0: @ 0x0877EADC
	graphic LZ77|BPP4, src=AntarcticTileset0_Tiles, size=5736, tile=0, rowsize=256
	palette src=AntarcticTileset0_Pal, size=224, dst=2

AntarcticTileset1: @ 0x0877EAF0
	graphic LZ77|BPP4, src=AntarcticTileset1_Tiles, size=11696, tile=512, rowsize=256
	palette src=AntarcticTileset1_Pal, size=224, dst=9

AntarcticTileset2: @ 0x0877EB04
	graphic LZ77|BPP4, src=AntarcticTileset2_Tiles, size=9444, tile=512, rowsize=256
	palette src=AntarcticTileset2_Pal, size=224, dst=9

AntarcticTileset3: @ 0x0877EB18
	graphic LZ77|BPP4, src=AntarcticTileset3_Tiles, size=6868, tile=512, rowsize=256
	palette src=AntarcticTileset3_Pal, size=224, dst=9

AntarcticTileset4: @ 0x0877EB2C
	graphic LZ77|BPP4, src=AntarcticTileset4_Tiles, size=8792, tile=0, rowsize=256
	palette src=AntarcticTileset4_Pal, size=192, dst=2

AntarcticTileset0_Tiles: .incbin "data/tilesets/antarctic/antarctic0.4bpp.lz"
AntarcticTileset0_Pal: .incbin "data/tilesets/antarctic/antarctic0.gbapal"

AntarcticTileset1_Tiles: .incbin "data/tilesets/antarctic/antarctic1.4bpp.lz"
AntarcticTileset1_Pal: .incbin "data/tilesets/antarctic/antarctic1.gbapal"

AntarcticTileset2_Tiles: .incbin "data/tilesets/antarctic/antarctic2.4bpp.lz"
AntarcticTileset2_Pal: .incbin "data/tilesets/antarctic/antarctic2.gbapal"

AntarcticTileset3_Tiles: .incbin "data/tilesets/antarctic/antarctic3.4bpp.lz"
AntarcticTileset3_Pal: .incbin "data/tilesets/antarctic/antarctic3.gbapal"

AntarcticTileset4_Tiles: .incbin "data/tilesets/antarctic/antarctic4.4bpp.lz"
AntarcticTileset4_Pal: .incbin "data/tilesets/antarctic/antarctic4.gbapal"
