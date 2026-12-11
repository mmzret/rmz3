.balign 4, 0

.global gCharaGraphics_zero_saber_dash
gCharaGraphics_zero_saber_dash:
ZeroSaberDash0: @ Graphic 0
	graphic BPP4, src=ZeroSaberDash0_Tiles, size=640, tile=0, rowsize=160

ZeroSaberDash1: @ Graphic 1
	graphic BPP4, src=ZeroSaberDash1_Tiles, size=640, tile=0, rowsize=160

ZeroSaberDash2: @ Graphic 2
	graphic BPP4, src=ZeroSaberDash2_Tiles, size=864, tile=0, rowsize=216

ZeroSaberDash3: @ Graphic 3
	graphic BPP4, src=ZeroSaberDash3_Tiles, size=672, tile=0, rowsize=168

ZeroSaberDash4: @ Graphic 4
	graphic BPP4, src=ZeroSaberDash4_Tiles, size=672, tile=0, rowsize=168

ZeroSaberDash0_Tiles: .incbin "sprites/chara/zero/saber/dash/sheet/0.4bpp"

ZeroSaberDash1_Tiles: .incbin "sprites/chara/zero/saber/dash/sheet/1.4bpp"

ZeroSaberDash2_Tiles: .incbin "sprites/chara/zero/saber/dash/sheet/2.4bpp"

ZeroSaberDash3_Tiles: .incbin "sprites/chara/zero/saber/dash/sheet/3.4bpp"

ZeroSaberDash4_Tiles: .incbin "sprites/chara/zero/saber/dash/sheet/4.4bpp"
