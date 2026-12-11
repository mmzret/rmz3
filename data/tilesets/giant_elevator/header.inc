.section .rodata
.balign 4, 0

.global gElevatorTilesetGraphics
gElevatorTilesetGraphics:

ElevatorTileset0: @ 0x087A2E2C
	graphic LZ77|BPP4, src=ElevatorTileset0_Tiles, size=9316, tile=0, rowsize=256
	palette src=ElevatorTileset0_Pal, size=160, dst=2

ElevatorTileset1: @ 0x087A2E40
	graphic LZ77|BPP4, src=ElevatorTileset1_Tiles, size=8800, tile=512, rowsize=256
	palette src=ElevatorTileset1_Pal, size=96, dst=9

ElevatorTileset2: @ 0x087A2E54
	graphic LZ77|BPP4, src=ElevatorTileset2_Tiles, size=10928, tile=512, rowsize=256
	palette src=ElevatorTileset2_Pal, size=96, dst=9

ElevatorTileset3: @ 0x087A2E68
	graphic LZ77|BPP4, src=ElevatorTileset3_Tiles, size=9036, tile=512, rowsize=256
	palette src=ElevatorTileset3_Pal, size=96, dst=9

ElevatorTileset4: @ 0x087A2E7C
	graphic LZ77|BPP4, src=ElevatorTileset4_Tiles, size=11380, tile=0, rowsize=256
	palette src=ElevatorTileset4_Pal, size=96, dst=2

ElevatorTileset0_Tiles: .incbin "data/tilesets/giant_elevator/giant_elevator0.4bpp.lz"
ElevatorTileset0_Pal: .incbin "data/tilesets/giant_elevator/giant_elevator0.gbapal"

ElevatorTileset1_Tiles: .incbin "data/tilesets/giant_elevator/giant_elevator1.4bpp.lz"
ElevatorTileset1_Pal: .incbin "data/tilesets/giant_elevator/giant_elevator1.gbapal"

ElevatorTileset2_Tiles: .incbin "data/tilesets/giant_elevator/giant_elevator2.4bpp.lz"
ElevatorTileset2_Pal: .incbin "data/tilesets/giant_elevator/giant_elevator2.gbapal"

ElevatorTileset3_Tiles: .incbin "data/tilesets/giant_elevator/giant_elevator3.4bpp.lz"
ElevatorTileset3_Pal: .incbin "data/tilesets/giant_elevator/giant_elevator3.gbapal"

ElevatorTileset4_Tiles: .incbin "data/tilesets/giant_elevator/giant_elevator4.4bpp.lz"
ElevatorTileset4_Pal: .incbin "data/tilesets/giant_elevator/giant_elevator4.gbapal"
