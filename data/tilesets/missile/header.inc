.section .rodata
.balign 4, 0

.global gMissileTilesetGraphics
gMissileTilesetGraphics:

MissileTileset0: @ 0x08761798
	graphic LZ77|BPP4, src=MissileTileset0_Tiles, size=7284, tile=0, rowsize=256
	palette src=MissileTileset0_Pal, size=192, dst=2

MissileTileset1: @ 0x087617AC
	graphic LZ77|BPP4, src=MissileTileset1_Tiles, size=7404, tile=512, rowsize=256
	palette src=MissileTileset1_Pal, size=192, dst=9

MissileTileset2: @ 0x087617C0
	graphic LZ77|BPP4, src=MissileTileset2_Tiles, size=5784, tile=0, rowsize=256
	palette src=MissileTileset2_Pal, size=64, dst=2

MissileTileset3: @ 0x087617D4
	graphic LZ77|BPP4, src=MissileTileset3_Tiles, size=5680, tile=0, rowsize=256
	palette src=MissileTileset3_Pal, size=224, dst=2

MissileTileset4: @ 0x087617E8
	graphic LZ77|BPP4, src=MissileTileset4_Tiles, size=5636, tile=512, rowsize=256
	palette src=MissileTileset4_Pal, size=224, dst=9

MissileTileset5: @ 0x087617FC
	graphic LZ77|BPP4, src=MissileTileset5_Tiles, size=11028, tile=0, rowsize=256
	palette src=MissileTileset5_Pal, size=192, dst=2

MissileTileset6: @ 0x08761810
	graphic LZ77|BPP4, src=MissileTileset6_Tiles, size=4724, tile=512, rowsize=256
	palette src=MissileTileset6_Pal, size=224, dst=9

MissileTileset0_Tiles: .incbin "data/tilesets/missile/missile0.4bpp.lz"
MissileTileset0_Pal: .incbin "data/tilesets/missile/missile0.gbapal"

MissileTileset1_Tiles: .incbin "data/tilesets/missile/missile1.4bpp.lz"
MissileTileset1_Pal: .incbin "data/tilesets/missile/missile1.gbapal"

MissileTileset2_Tiles: .incbin "data/tilesets/missile/missile2.4bpp.lz"
MissileTileset2_Pal: .incbin "data/tilesets/missile/missile2.gbapal"

MissileTileset3_Tiles: .incbin "data/tilesets/missile/missile3.4bpp.lz"
MissileTileset3_Pal: .incbin "data/tilesets/missile/missile3.gbapal"

MissileTileset4_Tiles: .incbin "data/tilesets/missile/missile4.4bpp.lz"
MissileTileset4_Pal: .incbin "data/tilesets/missile/missile4.gbapal"

MissileTileset5_Tiles: .incbin "data/tilesets/missile/missile5.4bpp.lz"
MissileTileset5_Pal: .incbin "data/tilesets/missile/missile5.gbapal"

MissileTileset6_Tiles: .incbin "data/tilesets/missile/missile6.4bpp.lz"
MissileTileset6_Pal: .incbin "data/tilesets/missile/missile6.gbapal"
