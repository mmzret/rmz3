.balign 4, 0

.global gCharaGraphics_weapon_unk_121
gCharaGraphics_weapon_unk_121:
WeaponUnk1210: @ Graphic 0
	graphic BPP4, src=WeaponUnk1210_Tiles, size=416, tile=48, rowsize=104

WeaponUnk1211: @ Graphic 1
	graphic BPP4, src=WeaponUnk1211_Tiles, size=512, tile=48, rowsize=128

WeaponUnk1212: @ Graphic 2
	graphic BPP4, src=WeaponUnk1212_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1210_Tiles: .incbin "sprites/chara/weapon/unk_121/sheet/0.4bpp"

WeaponUnk1211_Tiles: .incbin "sprites/chara/weapon/unk_121/sheet/1.4bpp"

WeaponUnk1212_Tiles: .incbin "sprites/chara/weapon/unk_121/sheet/2.4bpp"
