.balign 4, 0

.global gCharaGraphics_weapon_unk_89
gCharaGraphics_weapon_unk_89:
WeaponUnk890: @ Graphic 0
	graphic BPP4, src=WeaponUnk890_Tiles, size=512, tile=80, rowsize=128

WeaponUnk891: @ Graphic 1
	graphic BPP4, src=WeaponUnk891_Tiles, size=512, tile=80, rowsize=128

WeaponUnk892: @ Graphic 2
	graphic BPP4, src=WeaponUnk892_Tiles, size=512, tile=80, rowsize=128

WeaponUnk893: @ Graphic 3
	graphic BPP4, src=WeaponUnk893_Tiles, size=512, tile=80, rowsize=128

WeaponUnk890_Tiles: .incbin "sprites/chara/weapon/unk_89/sheet/0.4bpp"

WeaponUnk891_Tiles: .incbin "sprites/chara/weapon/unk_89/sheet/1.4bpp"

WeaponUnk892_Tiles: .incbin "sprites/chara/weapon/unk_89/sheet/2.4bpp"

WeaponUnk893_Tiles: .incbin "sprites/chara/weapon/unk_89/sheet/3.4bpp"
