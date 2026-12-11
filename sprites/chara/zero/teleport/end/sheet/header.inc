.balign 4, 0

.global gCharaGraphics_zero_teleport_end
gCharaGraphics_zero_teleport_end:
ZeroTeleportEnd0: @ Graphic 0
	graphic BPP4, src=ZeroTeleportEnd0_Tiles, size=832, tile=0, rowsize=208

ZeroTeleportEnd1: @ Graphic 1
	graphic BPP4, src=ZeroTeleportEnd1_Tiles, size=512, tile=0, rowsize=128

ZeroTeleportEnd2: @ Graphic 2
	graphic BPP4, src=ZeroTeleportEnd2_Tiles, size=768, tile=0, rowsize=192

ZeroTeleportEnd3: @ Graphic 3
	graphic BPP4, src=ZeroTeleportEnd3_Tiles, size=1344, tile=0, rowsize=336

ZeroTeleportEnd4: @ Graphic 4
	graphic BPP4, src=ZeroTeleportEnd4_Tiles, size=1536, tile=0, rowsize=384

ZeroTeleportEnd5: @ Graphic 5
	graphic BPP4, src=ZeroTeleportEnd5_Tiles, size=928, tile=0, rowsize=232

ZeroTeleportEnd6: @ Graphic 6
	graphic BPP4, src=ZeroTeleportEnd6_Tiles, size=864, tile=0, rowsize=216

ZeroTeleportEnd7: @ Graphic 7
	graphic BPP4, src=ZeroTeleportEnd7_Tiles, size=1312, tile=0, rowsize=328

ZeroTeleportEnd0_Tiles: .incbin "sprites/chara/zero/teleport/end/sheet/0.4bpp"

ZeroTeleportEnd1_Tiles: .incbin "sprites/chara/zero/teleport/end/sheet/1.4bpp"

ZeroTeleportEnd2_Tiles: .incbin "sprites/chara/zero/teleport/end/sheet/2.4bpp"

ZeroTeleportEnd3_Tiles: .incbin "sprites/chara/zero/teleport/end/sheet/3.4bpp"

ZeroTeleportEnd4_Tiles: .incbin "sprites/chara/zero/teleport/end/sheet/4.4bpp"

ZeroTeleportEnd5_Tiles: .incbin "sprites/chara/zero/teleport/end/sheet/5.4bpp"

ZeroTeleportEnd6_Tiles: .incbin "sprites/chara/zero/teleport/end/sheet/6.4bpp"

ZeroTeleportEnd7_Tiles: .incbin "sprites/chara/zero/teleport/end/sheet/7.4bpp"
