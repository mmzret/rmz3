.balign 4, 0

.global gCharaGraphics_weapon_unk_120
gCharaGraphics_weapon_unk_120:
WeaponUnk1200: @ Graphic 0
	graphic BPP4, src=WeaponUnk1200_Tiles, size=512, tile=48, rowsize=128

WeaponUnk1201: @ Graphic 1
	graphic BPP4, src=WeaponUnk1201_Tiles, size=320, tile=48, rowsize=80

WeaponUnk1200_Tiles: .incbin "sprites/chara/weapon/unk_120/sheet/0.4bpp"

WeaponUnk1201_Tiles: .incbin "sprites/chara/weapon/unk_120/sheet/1.4bpp"
