.balign 4, 0

.global gCharaGraphics_weapon_unk_124
gCharaGraphics_weapon_unk_124:
WeaponUnk1240: @ Graphic 0
	graphic BPP4, src=WeaponUnk1240_Tiles, size=512, tile=48, rowsize=128

WeaponUnk1241: @ Graphic 1
	graphic BPP4, src=WeaponUnk1241_Tiles, size=192, tile=48, rowsize=48

WeaponUnk1240_Tiles: .incbin "sprites/chara/weapon/unk_124/sheet/0.4bpp"

WeaponUnk1241_Tiles: .incbin "sprites/chara/weapon/unk_124/sheet/1.4bpp"
