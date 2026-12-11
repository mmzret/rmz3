.section .rodata
.balign 4, 0

.global gResistanceBaseTilesetGraphics
gResistanceBaseTilesetGraphics:

ResistanceBaseTileset0: @ 0x087C6F30
	graphic LZ77|BPP4, src=ResistanceBaseTileset0_Tiles, size=6148, tile=0, rowsize=256
	palette src=ResistanceBaseTileset0_Pal, size=224, dst=2

ResistanceBaseTileset1: @ 0x087C6F44
	graphic LZ77|BPP4, src=ResistanceBaseTileset1_Tiles, size=6892, tile=0, rowsize=256
	palette src=ResistanceBaseTileset1_Pal, size=224, dst=2

ResistanceBaseTileset2: @ 0x087C6F58
	graphic BPP4, src=ResistanceBaseTileset2_Tiles, size=16384, tile=512, rowsize=256
	palette src=ResistanceBaseTileset2_Pal, size=224, dst=9

ResistanceBaseTileset3: @ 0x087C6F6C
	graphic BPP4, src=ResistanceBaseTileset3_Tiles, size=16384, tile=512, rowsize=256
	palette src=ResistanceBaseTileset3_Pal, size=224, dst=9

ResistanceBaseTileset4: @ 0x087C6F80
	graphic LZ77|BPP4, src=ResistanceBaseTileset4_Tiles, size=8160, tile=0, rowsize=256
	palette src=ResistanceBaseTileset4_Pal, size=224, dst=2

ResistanceBaseTileset5: @ 0x087C6F94
	graphic LZ77|BPP4, src=ResistanceBaseTileset5_Tiles, size=4788, tile=0, rowsize=256
	palette src=ResistanceBaseTileset5_Pal, size=160, dst=2

ResistanceBaseTileset0_Tiles: .incbin "data/tilesets/resistance_base/resistance_base0.4bpp.lz"
ResistanceBaseTileset0_Pal: .incbin "data/tilesets/resistance_base/resistance_base0.gbapal"

ResistanceBaseTileset1_Tiles: .incbin "data/tilesets/resistance_base/resistance_base1.4bpp.lz"
ResistanceBaseTileset1_Pal: .incbin "data/tilesets/resistance_base/resistance_base1.gbapal"

ResistanceBaseTileset2_Tiles: .incbin "data/tilesets/resistance_base/resistance_base2.4bpp"
ResistanceBaseTileset2_Pal: .incbin "data/tilesets/resistance_base/resistance_base2.gbapal"

ResistanceBaseTileset3_Tiles: .incbin "data/tilesets/resistance_base/resistance_base3.4bpp"
ResistanceBaseTileset3_Pal: .incbin "data/tilesets/resistance_base/resistance_base3.gbapal"

ResistanceBaseTileset4_Tiles: .incbin "data/tilesets/resistance_base/resistance_base4.4bpp.lz"
ResistanceBaseTileset4_Pal: .incbin "data/tilesets/resistance_base/resistance_base4.gbapal"

ResistanceBaseTileset5_Tiles: .incbin "data/tilesets/resistance_base/resistance_base5.4bpp.lz"
ResistanceBaseTileset5_Pal: .incbin "data/tilesets/resistance_base/resistance_base5.gbapal"
