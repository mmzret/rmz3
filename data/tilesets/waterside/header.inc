.section .rodata
.balign 4, 0

.global gWatersideTilesetGraphics
gWatersideTilesetGraphics:

WatersideTileset0: @ 0x08736538
	graphic LZ77|BPP4, src=WatersideTileset0_Tiles, size=11952, tile=0, rowsize=256
	palette src=WatersideTileset0_Pal, size=192, dst=2

WatersideTileset1: @ 0x0873654C
	graphic LZ77|BPP4, src=WatersideTileset1_Tiles, size=8032, tile=512, rowsize=256
	palette src=WatersideTileset1_Pal, size=224, dst=9

WatersideTileset2: @ 0x08736560
	graphic LZ77|BPP4, src=WatersideTileset2_Tiles, size=10172, tile=0, rowsize=256
	palette src=WatersideTileset2_Pal, size=224, dst=2

WatersideTileset3: @ 0x08736574
	graphic LZ77|BPP4, src=WatersideTileset3_Tiles, size=6664, tile=0, rowsize=256
	palette src=WatersideTileset3_Pal, size=160, dst=2

WatersideTileset4: @ 0x08736588
	graphic LZ77|BPP4, src=WatersideTileset4_Tiles, size=6940, tile=0, rowsize=256
	palette src=WatersideTileset4_Pal, size=224, dst=2

WatersideTileset5: @ 0x0873659C
	graphic LZ77|BPP4, src=WatersideTileset5_Tiles, size=6456, tile=512, rowsize=256
	palette src=WatersideTileset5_Pal, size=224, dst=9

WatersideTileset6: @ 0x087365B0
	graphic LZ77|BPP4, src=WatersideTileset6_Tiles, size=7304, tile=0, rowsize=256
	palette src=WatersideTileset6_Pal, size=224, dst=2

WatersideTileset0_Tiles: .incbin "data/tilesets/waterside/waterside0.4bpp.lz"
WatersideTileset0_Pal: .incbin "data/tilesets/waterside/waterside0.gbapal"

WatersideTileset1_Tiles: .incbin "data/tilesets/waterside/waterside1.4bpp.lz"
WatersideTileset1_Pal: .incbin "data/tilesets/waterside/waterside1.gbapal"

WatersideTileset2_Tiles: .incbin "data/tilesets/waterside/waterside2.4bpp.lz"
WatersideTileset2_Pal: .incbin "data/tilesets/waterside/waterside2.gbapal"

WatersideTileset3_Tiles: .incbin "data/tilesets/waterside/waterside3.4bpp.lz"
WatersideTileset3_Pal: .incbin "data/tilesets/waterside/waterside3.gbapal"

WatersideTileset4_Tiles: .incbin "data/tilesets/waterside/waterside4.4bpp.lz"
WatersideTileset4_Pal: .incbin "data/tilesets/waterside/waterside4.gbapal"

WatersideTileset5_Tiles: .incbin "data/tilesets/waterside/waterside5.4bpp.lz"
WatersideTileset5_Pal: .incbin "data/tilesets/waterside/waterside5.gbapal"

WatersideTileset6_Tiles: .incbin "data/tilesets/waterside/waterside6.4bpp.lz"
WatersideTileset6_Pal: .incbin "data/tilesets/waterside/waterside6.gbapal"
