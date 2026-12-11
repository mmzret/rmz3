.balign 4, 0

.global gCharaGraphics_cyberspace_door
gCharaGraphics_cyberspace_door:
CyberspaceDoor0: @ Graphic 0
	graphic BPP4, src=CyberspaceDoor0_Tiles, size=960, tile=380, rowsize=240
	palette src=CyberspaceDoor0_Pal, size=32, dst=2

CyberspaceDoor1: @ Graphic 1
	graphic BPP4, src=CyberspaceDoor1_Tiles, size=960, tile=380, rowsize=240
	palette src=CyberspaceDoor1_Pal, size=32, dst=2

CyberspaceDoor2: @ Graphic 2
	graphic BPP4, src=CyberspaceDoor2_Tiles, size=960, tile=380, rowsize=240
	palette src=CyberspaceDoor2_Pal, size=32, dst=2

CyberspaceDoor0_Tiles: .incbin "sprites/chara/cyberspace_door/sheet/0.4bpp"
CyberspaceDoor0_Pal: .incbin "sprites/chara/cyberspace_door/sheet/0.gbapal"

CyberspaceDoor1_Tiles: .incbin "sprites/chara/cyberspace_door/sheet/1.4bpp"
CyberspaceDoor1_Pal: .incbin "sprites/chara/cyberspace_door/sheet/1.gbapal"

CyberspaceDoor2_Tiles: .incbin "sprites/chara/cyberspace_door/sheet/2.4bpp"
CyberspaceDoor2_Pal: .incbin "sprites/chara/cyberspace_door/sheet/2.gbapal"
