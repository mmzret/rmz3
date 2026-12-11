.balign 4, 0

.global gCharaGraphics_weapon_unk_128
gCharaGraphics_weapon_unk_128:
WeaponUnk1280: @ Graphic 0
	graphic BPP4, src=WeaponUnk1280_Tiles, size=640, tile=48, rowsize=160

WeaponUnk1281: @ Graphic 1
	graphic BPP4, src=WeaponUnk1281_Tiles, size=512, tile=48, rowsize=128

WeaponUnk1282: @ Graphic 2
	graphic BPP4, src=WeaponUnk1282_Tiles, size=320, tile=48, rowsize=80

WeaponUnk1283: @ Graphic 3
	graphic BPP4, src=WeaponUnk1283_Tiles, size=512, tile=48, rowsize=128

WeaponUnk1284: @ Graphic 4
	graphic BPP4, src=WeaponUnk1284_Tiles, size=512, tile=48, rowsize=128

WeaponUnk1280_Tiles: .incbin "sprites/chara/weapon/unk_128/sheet/0.4bpp"

WeaponUnk1281_Tiles: .incbin "sprites/chara/weapon/unk_128/sheet/1.4bpp"

WeaponUnk1282_Tiles: .incbin "sprites/chara/weapon/unk_128/sheet/2.4bpp"

WeaponUnk1283_Tiles: .incbin "sprites/chara/weapon/unk_128/sheet/3.4bpp"

WeaponUnk1284_Tiles: .incbin "sprites/chara/weapon/unk_128/sheet/4.4bpp"
