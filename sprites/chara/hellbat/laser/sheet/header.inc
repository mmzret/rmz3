.balign 4, 0

.global gCharaGraphics_hellbat_laser
gCharaGraphics_hellbat_laser:
HellbatLaser0: @ Graphic 0
	graphic BPP4, src=HellbatLaser0_Tiles, size=2688, tile=768, rowsize=672
	palette src=HellbatLaser0_Pal, size=32, dst=5

HellbatLaser1: @ Graphic 1
	graphic BPP4, src=HellbatLaser1_Tiles, size=2688, tile=768, rowsize=672
	palette src=HellbatLaser1_Pal, size=32, dst=5

HellbatLaser0_Tiles: .incbin "sprites/chara/hellbat/laser/sheet/0.4bpp"
HellbatLaser0_Pal: .incbin "sprites/chara/hellbat/laser/sheet/0.gbapal"

HellbatLaser1_Tiles: .incbin "sprites/chara/hellbat/laser/sheet/1.4bpp"
HellbatLaser1_Pal: .incbin "sprites/chara/hellbat/laser/sheet/1.gbapal"
