.section .rodata
.balign 4, 0

.global gFactoryTilesetGraphics
gFactoryTilesetGraphics:

FactoryTileset0: @ 0x08744C34
	graphic LZ77|BPP4, src=FactoryTileset0_Tiles, size=10124, tile=0, rowsize=256
	palette src=FactoryTileset0_Pal, size=224, dst=2

FactoryTileset1: @ 0x08744C48
	graphic BPP4, src=FactoryTileset1_Tiles, size=16128, tile=512, rowsize=256
	palette src=FactoryTileset1_Pal, size=128, dst=9

FactoryTileset2: @ 0x08744C5C
	graphic BPP4, src=FactoryTileset2_Tiles, size=13888, tile=512, rowsize=256
	palette src=FactoryTileset2_Pal, size=32, dst=9

FactoryTileset3: @ 0x08744C70
	graphic BPP4, src=FactoryTileset3_Tiles, size=16384, tile=512, rowsize=256
	palette src=FactoryTileset3_Pal, size=192, dst=9

FactoryTileset4: @ 0x08744C84
	graphic BPP4, src=FactoryTileset4_Tiles, size=16384, tile=512, rowsize=256
	palette src=FactoryTileset4_Pal, size=224, dst=9

FactoryTileset0_Tiles: .incbin "data/tilesets/factory/factory0.4bpp.lz"
FactoryTileset0_Pal: .incbin "data/tilesets/factory/factory0.gbapal"

FactoryTileset1_Tiles: .incbin "data/tilesets/factory/factory1.4bpp"
FactoryTileset1_Pal: .incbin "data/tilesets/factory/factory1.gbapal"

FactoryTileset2_Tiles: .incbin "data/tilesets/factory/factory2.4bpp"
FactoryTileset2_Pal: .incbin "data/tilesets/factory/factory2.gbapal"

FactoryTileset3_Tiles: .incbin "data/tilesets/factory/factory3.4bpp"
FactoryTileset3_Pal: .incbin "data/tilesets/factory/factory3.gbapal"

FactoryTileset4_Tiles: .incbin "data/tilesets/factory/factory4.4bpp"
FactoryTileset4_Pal: .incbin "data/tilesets/factory/factory4.gbapal"
