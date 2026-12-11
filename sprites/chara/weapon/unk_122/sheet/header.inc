.balign 4, 0

.global gCharaGraphics_weapon_unk_122
gCharaGraphics_weapon_unk_122:
WeaponUnk1220: @ Graphic 0
	graphic BPP4, src=WeaponUnk1220_Tiles, size=416, tile=48, rowsize=104

WeaponUnk1221: @ Graphic 1
	graphic BPP4, src=WeaponUnk1221_Tiles, size=512, tile=48, rowsize=128

WeaponUnk1222: @ Graphic 2
	graphic BPP4, src=WeaponUnk1222_Tiles, size=256, tile=48, rowsize=64

WeaponUnk1220_Tiles: .incbin "sprites/chara/weapon/unk_122/sheet/0.4bpp"

WeaponUnk1221_Tiles: .incbin "sprites/chara/weapon/unk_122/sheet/1.4bpp"

WeaponUnk1222_Tiles: .incbin "sprites/chara/weapon/unk_122/sheet/2.4bpp"
