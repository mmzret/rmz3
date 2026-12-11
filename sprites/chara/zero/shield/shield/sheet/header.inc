.balign 4, 0

.global gCharaGraphics_zero_shield_shield
gCharaGraphics_zero_shield_shield:
ZeroShieldShield0: @ Graphic 0
	graphic BPP4, src=ZeroShieldShield0_Tiles, size=1088, tile=0, rowsize=272

ZeroShieldShield1: @ Graphic 1
	graphic BPP4, src=ZeroShieldShield1_Tiles, size=896, tile=0, rowsize=224

ZeroShieldShield2: @ Graphic 2
	graphic BPP4, src=ZeroShieldShield2_Tiles, size=1440, tile=0, rowsize=360

ZeroShieldShield0_Tiles: .incbin "sprites/chara/zero/shield/shield/sheet/0.4bpp"

ZeroShieldShield1_Tiles: .incbin "sprites/chara/zero/shield/shield/sheet/1.4bpp"

ZeroShieldShield2_Tiles: .incbin "sprites/chara/zero/shield/shield/sheet/2.4bpp"
