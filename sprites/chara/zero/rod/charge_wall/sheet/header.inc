.balign 4, 0

.global gCharaGraphics_zero_rod_charge_wall
gCharaGraphics_zero_rod_charge_wall:
ZeroRodChargeWall0: @ Graphic 0
	graphic BPP4, src=ZeroRodChargeWall0_Tiles, size=640, tile=0, rowsize=160

ZeroRodChargeWall1: @ Graphic 1
	graphic BPP4, src=ZeroRodChargeWall1_Tiles, size=1184, tile=0, rowsize=296

ZeroRodChargeWall2: @ Graphic 2
	graphic BPP4, src=ZeroRodChargeWall2_Tiles, size=960, tile=0, rowsize=240

ZeroRodChargeWall3: @ Graphic 3
	graphic BPP4, src=ZeroRodChargeWall3_Tiles, size=800, tile=0, rowsize=200

ZeroRodChargeWall0_Tiles: .incbin "sprites/chara/zero/rod/charge_wall/sheet/0.4bpp"

ZeroRodChargeWall1_Tiles: .incbin "sprites/chara/zero/rod/charge_wall/sheet/1.4bpp"

ZeroRodChargeWall2_Tiles: .incbin "sprites/chara/zero/rod/charge_wall/sheet/2.4bpp"

ZeroRodChargeWall3_Tiles: .incbin "sprites/chara/zero/rod/charge_wall/sheet/3.4bpp"
