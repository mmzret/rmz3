.balign 4, 0

.global gCharaGraphics_zero_teleport_start
gCharaGraphics_zero_teleport_start:
ZeroTeleportStart0: @ Graphic 0
	graphic BPP4, src=ZeroTeleportStart0_Tiles, size=928, tile=0, rowsize=232

ZeroTeleportStart1: @ Graphic 1
	graphic BPP4, src=ZeroTeleportStart1_Tiles, size=832, tile=0, rowsize=208

ZeroTeleportStart2: @ Graphic 2
	graphic BPP4, src=ZeroTeleportStart2_Tiles, size=1536, tile=0, rowsize=384

ZeroTeleportStart3: @ Graphic 3
	graphic BPP4, src=ZeroTeleportStart3_Tiles, size=1408, tile=0, rowsize=352

ZeroTeleportStart4: @ Graphic 4
	graphic BPP4, src=ZeroTeleportStart4_Tiles, size=640, tile=0, rowsize=160

ZeroTeleportStart5: @ Graphic 5
	graphic BPP4, src=ZeroTeleportStart5_Tiles, size=1536, tile=0, rowsize=384

ZeroTeleportStart0_Tiles: .incbin "sprites/chara/zero/teleport/start/sheet/0.4bpp"

ZeroTeleportStart1_Tiles: .incbin "sprites/chara/zero/teleport/start/sheet/1.4bpp"

ZeroTeleportStart2_Tiles: .incbin "sprites/chara/zero/teleport/start/sheet/2.4bpp"

ZeroTeleportStart3_Tiles: .incbin "sprites/chara/zero/teleport/start/sheet/3.4bpp"

ZeroTeleportStart4_Tiles: .incbin "sprites/chara/zero/teleport/start/sheet/4.4bpp"

ZeroTeleportStart5_Tiles: .incbin "sprites/chara/zero/teleport/start/sheet/5.4bpp"
