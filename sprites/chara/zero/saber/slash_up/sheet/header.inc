.balign 4, 0

.global gCharaGraphics_zero_saber_slash_up
gCharaGraphics_zero_saber_slash_up:
ZeroSaberSlashUp0: @ Graphic 0
	graphic BPP4, src=ZeroSaberSlashUp0_Tiles, size=1472, tile=0, rowsize=368

ZeroSaberSlashUp1: @ Graphic 1
	graphic BPP4, src=ZeroSaberSlashUp1_Tiles, size=1536, tile=0, rowsize=384

ZeroSaberSlashUp2: @ Graphic 2
	graphic BPP4, src=ZeroSaberSlashUp2_Tiles, size=1152, tile=0, rowsize=288

ZeroSaberSlashUp3: @ Graphic 3
	graphic BPP4, src=ZeroSaberSlashUp3_Tiles, size=800, tile=0, rowsize=200

ZeroSaberSlashUp0_Tiles: .incbin "sprites/chara/zero/saber/slash_up/sheet/0.4bpp"

ZeroSaberSlashUp1_Tiles: .incbin "sprites/chara/zero/saber/slash_up/sheet/1.4bpp"

ZeroSaberSlashUp2_Tiles: .incbin "sprites/chara/zero/saber/slash_up/sheet/2.4bpp"

ZeroSaberSlashUp3_Tiles: .incbin "sprites/chara/zero/saber/slash_up/sheet/3.4bpp"
