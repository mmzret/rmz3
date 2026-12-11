.section .rodata
.balign 4, 0

.global gSnowTilesetGraphics
gSnowTilesetGraphics:

SnowTileset0: @ Gfx0 0x087044FC
	graphic BPP4, src=SnowTileset0_Tiles, size=15424, tile=0, rowsize=256
	palette src=SnowTileset0_Pal, size=96, dst=2

SnowTileset1: @ Gfx1 0x08704510
	graphic BPP4, src=SnowTileset1_Tiles, size=11008, tile=512, rowsize=256
	palette src=SnowTileset1_Pal, size=128, dst=9

SnowTileset2: @ Gfx2 0x08704524
	graphic BPP4, src=SnowTileset2_Tiles, size=14912, tile=512, rowsize=256
	palette src=SnowTileset2_Pal, size=192, dst=9

SnowTileset3: @ Gfx3 0x08704538
	graphic BPP4, src=SnowTileset3_Tiles, size=10944, tile=0, rowsize=256
	palette src=SnowTileset3_Pal, size=192, dst=2

SnowTileset4: @ Gfx4 0x0870454C
	graphic LZ77|BPP4, src=SnowTileset4_Tiles, size=8404, tile=512, rowsize=256
	palette src=SnowTileset4_Pal, size=128, dst=9

SnowTileset5: @ Gfx5 0x08704560
	graphic BPP4, src=SnowTileset5_Tiles, size=16320, tile=512, rowsize=256
	palette src=SnowTileset5_Pal, size=96, dst=9

SnowTileset6: @ Gfx6 0x08704574
	graphic BPP4, src=SnowTileset6_Tiles, size=14464, tile=512, rowsize=256
	palette src=SnowTileset6_Pal, size=64, dst=9

SnowTileset7: @ Gfx7 0x08704588
	graphic BPP4, src=SnowTileset7_Tiles, size=15360, tile=512, rowsize=256
	palette src=SnowTileset7_Pal, size=160, dst=9

SnowTileset8: @ Gfx8 0x0870459C
	graphic LZ77|BPP4, src=SnowTileset8_Tiles, size=11268, tile=0, rowsize=256
	palette src=SnowTileset8_Pal, size=64, dst=2

SnowTileset0_Tiles: .incbin "data/tilesets/snow/snow0.4bpp"
SnowTileset0_Pal: .incbin "data/tilesets/snow/snow0.gbapal"

SnowTileset1_Tiles: .incbin "data/tilesets/snow/snow1.4bpp"
SnowTileset1_Pal: .incbin "data/tilesets/snow/snow1.gbapal"

SnowTileset2_Tiles: .incbin "data/tilesets/snow/snow2.4bpp"
SnowTileset2_Pal: .incbin "data/tilesets/snow/snow2.gbapal"

SnowTileset3_Tiles: .incbin "data/tilesets/snow/snow3.4bpp"
SnowTileset3_Pal: .incbin "data/tilesets/snow/snow3.gbapal"

SnowTileset4_Tiles: .incbin "data/tilesets/snow/snow4.4bpp.lz"
SnowTileset4_Pal: .incbin "data/tilesets/snow/snow4.gbapal"

SnowTileset5_Tiles: .incbin "data/tilesets/snow/snow5.4bpp"
SnowTileset5_Pal: .incbin "data/tilesets/snow/snow5.gbapal"

SnowTileset6_Tiles: .incbin "data/tilesets/snow/snow6.4bpp"
SnowTileset6_Pal: .incbin "data/tilesets/snow/snow6.gbapal"

SnowTileset7_Tiles: .incbin "data/tilesets/snow/snow7.4bpp"
SnowTileset7_Pal: .incbin "data/tilesets/snow/snow7.gbapal"

SnowTileset8_Tiles: .incbin "data/tilesets/snow/snow8.4bpp.lz"
SnowTileset8_Pal: .incbin "data/tilesets/snow/snow8.gbapal"
