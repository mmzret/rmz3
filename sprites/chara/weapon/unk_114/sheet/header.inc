.balign 4, 0

.global gCharaGraphics_weapon_unk_114
gCharaGraphics_weapon_unk_114:
WeaponUnk1140: @ Graphic 0
	graphic BPP4, src=WeaponUnk1140_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1141: @ Graphic 1
	graphic BPP4, src=WeaponUnk1141_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1142: @ Graphic 2
	graphic BPP4, src=WeaponUnk1142_Tiles, size=288, tile=48, rowsize=72

WeaponUnk1143: @ Graphic 3
	graphic BPP4, src=WeaponUnk1143_Tiles, size=768, tile=48, rowsize=192

WeaponUnk1144: @ Graphic 4
	graphic BPP4, src=WeaponUnk1144_Tiles, size=928, tile=48, rowsize=232

WeaponUnk1140_Tiles: .incbin "sprites/chara/weapon/unk_114/sheet/0.4bpp"

WeaponUnk1141_Tiles: .incbin "sprites/chara/weapon/unk_114/sheet/1.4bpp"

WeaponUnk1142_Tiles: .incbin "sprites/chara/weapon/unk_114/sheet/2.4bpp"

WeaponUnk1143_Tiles: .incbin "sprites/chara/weapon/unk_114/sheet/3.4bpp"

WeaponUnk1144_Tiles: .incbin "sprites/chara/weapon/unk_114/sheet/4.4bpp"
