.section .rodata
.balign 4, 0

.global gPlantTilesetGraphics
gPlantTilesetGraphics:

PlantTileset0: @ 0x08791468
	graphic BPP4, src=PlantTileset0_Tiles, size=16384, tile=0, rowsize=256
	palette src=PlantTileset0_Pal, size=224, dst=2

PlantTileset1: @ 0x0879147C
	graphic BPP4, src=PlantTileset1_Tiles, size=13440, tile=512, rowsize=256
	palette src=PlantTileset1_Pal, size=224, dst=9

PlantTileset2: @ 0x08791490
	graphic BPP4, src=PlantTileset2_Tiles, size=13888, tile=0, rowsize=256
	palette src=PlantTileset2_Pal, size=192, dst=2

PlantTileset3: @ 0x087914A4
	graphic BPP4, src=PlantTileset3_Tiles, size=10944, tile=512, rowsize=256
	palette src=PlantTileset3_Pal, size=128, dst=9

PlantTileset4: @ 0x087914B8
	graphic BPP4, src=PlantTileset4_Tiles, size=16384, tile=512, rowsize=256
	palette src=PlantTileset4_Pal, size=224, dst=9

PlantTileset0_Tiles: .incbin "data/tilesets/plant/plant0.4bpp"
PlantTileset0_Pal: .incbin "data/tilesets/plant/plant0.gbapal"

PlantTileset1_Tiles: .incbin "data/tilesets/plant/plant1.4bpp"
PlantTileset1_Pal: .incbin "data/tilesets/plant/plant1.gbapal"

PlantTileset2_Tiles: .incbin "data/tilesets/plant/plant2.4bpp"
PlantTileset2_Pal: .incbin "data/tilesets/plant/plant2.gbapal"

PlantTileset3_Tiles: .incbin "data/tilesets/plant/plant3.4bpp"
PlantTileset3_Pal: .incbin "data/tilesets/plant/plant3.gbapal"

PlantTileset4_Tiles: .incbin "data/tilesets/plant/plant4.4bpp"
PlantTileset4_Pal: .incbin "data/tilesets/plant/plant4.gbapal"
