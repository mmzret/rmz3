.balign 4, 0

.global gCharaGraphics_old_residential_door
gCharaGraphics_old_residential_door:
OldResidentialDoor0: @ Graphic 0
	graphic BPP4, src=OldResidentialDoor0_Tiles, size=768, tile=380, rowsize=192
	palette src=OldResidentialDoor0_Pal, size=32, dst=2

OldResidentialDoor0_Tiles: .incbin "sprites/chara/old_residential_door/sheet/0.4bpp"
OldResidentialDoor0_Pal: .incbin "sprites/chara/old_residential_door/sheet/0.gbapal"
