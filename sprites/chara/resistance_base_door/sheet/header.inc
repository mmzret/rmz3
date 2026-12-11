.balign 4, 0

.global gCharaGraphics_resistance_base_door
gCharaGraphics_resistance_base_door:
ResistanceBaseDoor0: @ Graphic 0
	graphic BPP4, src=ResistanceBaseDoor0_Tiles, size=1024, tile=380, rowsize=256
	palette src=ResistanceBaseDoor0_Pal, size=32, dst=2

ResistanceBaseDoor0_Tiles: .incbin "sprites/chara/resistance_base_door/sheet/0.4bpp"
ResistanceBaseDoor0_Pal: .incbin "sprites/chara/resistance_base_door/sheet/0.gbapal"
