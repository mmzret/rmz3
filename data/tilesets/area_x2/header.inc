.section .rodata
.balign 4, 0

.global gAreaX2TilesetGraphics
gAreaX2TilesetGraphics:

AreaX2Tileset0: @ 0x087895A8
	graphic LZ77|BPP4, src=AreaX2Tileset0_Tiles, size=8916, tile=0, rowsize=256
	palette src=AreaX2Tileset0_Pal, size=192, dst=2

AreaX2Tileset1: @ 0x087895BC
	graphic LZ77|BPP4, src=AreaX2Tileset1_Tiles, size=7392, tile=512, rowsize=256
	palette src=AreaX2Tileset1_Pal, size=224, dst=9

AreaX2Tileset2: @ 0x087895D0
	graphic LZ77|BPP4, src=AreaX2Tileset2_Tiles, size=8456, tile=512, rowsize=256
	palette src=AreaX2Tileset2_Pal, size=160, dst=9

AreaX2Tileset3: @ 0x087895E4
	graphic LZ77|BPP4, src=AreaX2Tileset3_Tiles, size=6932, tile=512, rowsize=256
	palette src=AreaX2Tileset3_Pal, size=96, dst=9

AreaX2Tileset0_Tiles: .incbin "data/tilesets/area_x2/area_x2_0.4bpp.lz"
AreaX2Tileset0_Pal: .incbin "data/tilesets/area_x2/area_x2_0.gbapal"

AreaX2Tileset1_Tiles: .incbin "data/tilesets/area_x2/area_x2_1.4bpp.lz"
AreaX2Tileset1_Pal: .incbin "data/tilesets/area_x2/area_x2_1.gbapal"

AreaX2Tileset2_Tiles: .incbin "data/tilesets/area_x2/area_x2_2.4bpp.lz"
AreaX2Tileset2_Pal: .incbin "data/tilesets/area_x2/area_x2_2.gbapal"

AreaX2Tileset3_Tiles: .incbin "data/tilesets/area_x2/area_x2_3.4bpp.lz"
AreaX2Tileset3_Pal: .incbin "data/tilesets/area_x2/area_x2_3.gbapal"
