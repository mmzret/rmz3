.balign 4, 0

.global gCharaGraphics_zero_saber_air_rolling
gCharaGraphics_zero_saber_air_rolling:
ZeroSaberAirRolling0: @ Graphic 0
	graphic BPP4, src=ZeroSaberAirRolling0_Tiles, size=1120, tile=0, rowsize=280

ZeroSaberAirRolling1: @ Graphic 1
	graphic BPP4, src=ZeroSaberAirRolling1_Tiles, size=1184, tile=0, rowsize=296

ZeroSaberAirRolling2: @ Graphic 2
	graphic BPP4, src=ZeroSaberAirRolling2_Tiles, size=1216, tile=0, rowsize=304

ZeroSaberAirRolling3: @ Graphic 3
	graphic BPP4, src=ZeroSaberAirRolling3_Tiles, size=1152, tile=0, rowsize=288

ZeroSaberAirRolling4: @ Graphic 4
	graphic BPP4, src=ZeroSaberAirRolling4_Tiles, size=1216, tile=0, rowsize=304

ZeroSaberAirRolling5: @ Graphic 5
	graphic BPP4, src=ZeroSaberAirRolling5_Tiles, size=1184, tile=0, rowsize=296

ZeroSaberAirRolling0_Tiles: .incbin "sprites/chara/zero/saber/air_rolling/sheet/0.4bpp"

ZeroSaberAirRolling1_Tiles: .incbin "sprites/chara/zero/saber/air_rolling/sheet/1.4bpp"

ZeroSaberAirRolling2_Tiles: .incbin "sprites/chara/zero/saber/air_rolling/sheet/2.4bpp"

ZeroSaberAirRolling3_Tiles: .incbin "sprites/chara/zero/saber/air_rolling/sheet/3.4bpp"

ZeroSaberAirRolling4_Tiles: .incbin "sprites/chara/zero/saber/air_rolling/sheet/4.4bpp"

ZeroSaberAirRolling5_Tiles: .incbin "sprites/chara/zero/saber/air_rolling/sheet/5.4bpp"
