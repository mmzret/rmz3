.balign 4, 0

.global gCharaGraphics_weapon_unk_125
gCharaGraphics_weapon_unk_125:
WeaponUnk1250: @ Graphic 0
	graphic BPP4, src=WeaponUnk1250_Tiles, size=608, tile=48, rowsize=152

WeaponUnk1251: @ Graphic 1
	graphic BPP4, src=WeaponUnk1251_Tiles, size=576, tile=48, rowsize=144

WeaponUnk1252: @ Graphic 2
	graphic BPP4, src=WeaponUnk1252_Tiles, size=384, tile=48, rowsize=96

WeaponUnk1253: @ Graphic 3
	graphic BPP4, src=WeaponUnk1253_Tiles, size=480, tile=48, rowsize=120

WeaponUnk1254: @ Graphic 4
	graphic BPP4, src=WeaponUnk1254_Tiles, size=544, tile=48, rowsize=136

WeaponUnk1250_Tiles: .incbin "sprites/chara/weapon/unk_125/sheet/0.4bpp"

WeaponUnk1251_Tiles: .incbin "sprites/chara/weapon/unk_125/sheet/1.4bpp"

WeaponUnk1252_Tiles: .incbin "sprites/chara/weapon/unk_125/sheet/2.4bpp"

WeaponUnk1253_Tiles: .incbin "sprites/chara/weapon/unk_125/sheet/3.4bpp"

WeaponUnk1254_Tiles: .incbin "sprites/chara/weapon/unk_125/sheet/4.4bpp"
