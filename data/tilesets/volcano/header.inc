.section .rodata
.balign 4, 0

.global gVolcanoTilesetGraphics
gVolcanoTilesetGraphics:

VolcanoTileset0: @ 0x08721768
	graphic BPP4, src=VolcanoTileset0_Tiles, size=16384, tile=0, rowsize=256
	palette src=VolcanoTileset0_Pal, size=192, dst=2

VolcanoTileset1: @ 0x0872177C
	graphic BPP4, src=VolcanoTileset1_Tiles, size=15360, tile=512, rowsize=256
	palette src=VolcanoTileset1_Pal, size=192, dst=9

VolcanoTileset2: @ 0x08721790
	graphic BPP4, src=VolcanoTileset2_Tiles, size=14784, tile=512, rowsize=256
	palette src=VolcanoTileset2_Pal, size=192, dst=9

VolcanoTileset3: @ 0x087217A4
	graphic BPP4, src=VolcanoTileset3_Tiles, size=16256, tile=0, rowsize=256
	palette src=VolcanoTileset3_Pal, size=224, dst=2

VolcanoTileset4: @ 0x087217B8
	graphic LZ77|BPP4, src=VolcanoTileset4_Tiles, size=7980, tile=512, rowsize=256
	palette src=VolcanoTileset4_Pal, size=192, dst=9

VolcanoTileset5: @ 0x087217CC
	graphic LZ77|BPP4, src=VolcanoTileset5_Tiles, size=7892, tile=0, rowsize=256
	palette src=VolcanoTileset5_Pal, size=192, dst=2

VolcanoTileset6: @ 0x087217E0
	graphic LZ77|BPP4, src=VolcanoTileset6_Tiles, size=5380, tile=0, rowsize=256
	palette src=VolcanoTileset6_Pal, size=96, dst=2

VolcanoTileset0_Tiles: .incbin "data/tilesets/volcano/volcano0.4bpp"
VolcanoTileset0_Pal: .incbin "data/tilesets/volcano/volcano0.gbapal"

VolcanoTileset1_Tiles: .incbin "data/tilesets/volcano/volcano1.4bpp"
VolcanoTileset1_Pal: .incbin "data/tilesets/volcano/volcano1.gbapal"

VolcanoTileset2_Tiles: .incbin "data/tilesets/volcano/volcano2.4bpp"
VolcanoTileset2_Pal: .incbin "data/tilesets/volcano/volcano2.gbapal"

VolcanoTileset3_Tiles: .incbin "data/tilesets/volcano/volcano3.4bpp"
VolcanoTileset3_Pal: .incbin "data/tilesets/volcano/volcano3.gbapal"

VolcanoTileset4_Tiles: .incbin "data/tilesets/volcano/volcano4.4bpp.lz"
VolcanoTileset4_Pal: .incbin "data/tilesets/volcano/volcano4.gbapal"

VolcanoTileset5_Tiles: .incbin "data/tilesets/volcano/volcano5.4bpp.lz"
VolcanoTileset5_Pal: .incbin "data/tilesets/volcano/volcano5.gbapal"

VolcanoTileset6_Tiles: .incbin "data/tilesets/volcano/volcano6.4bpp.lz"
VolcanoTileset6_Pal: .incbin "data/tilesets/volcano/volcano6.gbapal"
