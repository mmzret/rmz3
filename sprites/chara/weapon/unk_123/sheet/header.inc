.balign 4, 0

.global gCharaGraphics_weapon_unk_123
gCharaGraphics_weapon_unk_123:
WeaponUnk1230: @ Graphic 0
	graphic BPP4, src=WeaponUnk1230_Tiles, size=576, tile=48, rowsize=144

WeaponUnk1231: @ Graphic 1
	graphic BPP4, src=WeaponUnk1231_Tiles, size=224, tile=48, rowsize=56

WeaponUnk1230_Tiles: .incbin "sprites/chara/weapon/unk_123/sheet/0.4bpp"

WeaponUnk1231_Tiles: .incbin "sprites/chara/weapon/unk_123/sheet/1.4bpp"
