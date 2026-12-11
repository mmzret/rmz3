.section .rodata
.balign 4, 0

.global gWeilLaboTilesetGraphics
gWeilLaboTilesetGraphics:

WeilLaboTileset0: @ 0x087B771C
	graphic LZ77|BPP4, src=WeilLaboTileset0_Tiles, size=8484, tile=0, rowsize=256
	palette src=WeilLaboTileset0_Pal, size=224, dst=2

WeilLaboTileset1: @ 0x087B7730
	graphic LZ77|BPP4, src=WeilLaboTileset1_Tiles, size=11160, tile=512, rowsize=256
	palette src=WeilLaboTileset1_Pal, size=192, dst=9

WeilLaboTileset2: @ 0x087B7744
	graphic LZ77|BPP4, src=WeilLaboTileset2_Tiles, size=3900, tile=0, rowsize=256
	palette src=WeilLaboTileset2_Pal, size=160, dst=2

WeilLaboTileset3: @ 0x087B7758
	graphic LZ77|BPP4, src=WeilLaboTileset3_Tiles, size=10268, tile=512, rowsize=256
	palette src=WeilLaboTileset3_Pal, size=224, dst=9

WeilLaboTileset4: @ 0x087B776C
	graphic LZ77|BPP4, src=WeilLaboTileset4_Tiles, size=7652, tile=0, rowsize=256
	palette src=WeilLaboTileset4_Pal, size=96, dst=2

WeilLaboTileset5: @ 0x087B7780
	graphic LZ77|BPP4, src=WeilLaboTileset5_Tiles, size=7368, tile=512, rowsize=256
	palette src=WeilLaboTileset5_Pal, size=192, dst=9

WeilLaboTileset6: @ 0x087B7794
	graphic LZ77|BPP4, src=WeilLaboTileset6_Tiles, size=13224, tile=0, rowsize=256
	palette src=WeilLaboTileset6_Pal, size=224, dst=2

WeilLaboTileset0_Tiles: .incbin "data/tilesets/weil_labo/weil_labo0.4bpp.lz"
WeilLaboTileset0_Pal: .incbin "data/tilesets/weil_labo/weil_labo0.gbapal"

WeilLaboTileset1_Tiles: .incbin "data/tilesets/weil_labo/weil_labo1.4bpp.lz"
WeilLaboTileset1_Pal: .incbin "data/tilesets/weil_labo/weil_labo1.gbapal"

WeilLaboTileset2_Tiles: .incbin "data/tilesets/weil_labo/weil_labo2.4bpp.lz"
WeilLaboTileset2_Pal: .incbin "data/tilesets/weil_labo/weil_labo2.gbapal"

WeilLaboTileset3_Tiles: .incbin "data/tilesets/weil_labo/weil_labo3.4bpp.lz"
WeilLaboTileset3_Pal: .incbin "data/tilesets/weil_labo/weil_labo3.gbapal"

WeilLaboTileset4_Tiles: .incbin "data/tilesets/weil_labo/weil_labo4.4bpp.lz"
WeilLaboTileset4_Pal: .incbin "data/tilesets/weil_labo/weil_labo4.gbapal"

WeilLaboTileset5_Tiles: .incbin "data/tilesets/weil_labo/weil_labo5.4bpp.lz"
WeilLaboTileset5_Pal: .incbin "data/tilesets/weil_labo/weil_labo5.gbapal"

WeilLaboTileset6_Tiles: .incbin "data/tilesets/weil_labo/weil_labo6.4bpp.lz"
WeilLaboTileset6_Pal: .incbin "data/tilesets/weil_labo/weil_labo6.gbapal"
