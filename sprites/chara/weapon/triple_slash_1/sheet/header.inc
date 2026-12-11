.balign 4, 0

.global gCharaGraphics_weapon_triple_slash_1
gCharaGraphics_weapon_triple_slash_1:
WeaponTripleSlash10: @ Graphic 0
	graphic BPP4, src=WeaponTripleSlash10_Tiles, size=864, tile=48, rowsize=216

WeaponTripleSlash11: @ Graphic 1
	graphic BPP4, src=WeaponTripleSlash11_Tiles, size=864, tile=48, rowsize=216

WeaponTripleSlash12: @ Graphic 2
	graphic BPP4, src=WeaponTripleSlash12_Tiles, size=384, tile=48, rowsize=96

WeaponTripleSlash13: @ Graphic 3
	graphic BPP4, src=WeaponTripleSlash13_Tiles, size=128, tile=48, rowsize=32

WeaponTripleSlash14: @ Graphic 4
	graphic BPP4, src=WeaponTripleSlash14_Tiles, size=256, tile=48, rowsize=64

WeaponTripleSlash10_Tiles: .incbin "sprites/chara/weapon/triple_slash_1/sheet/0.4bpp"

WeaponTripleSlash11_Tiles: .incbin "sprites/chara/weapon/triple_slash_1/sheet/1.4bpp"

WeaponTripleSlash12_Tiles: .incbin "sprites/chara/weapon/triple_slash_1/sheet/2.4bpp"

WeaponTripleSlash13_Tiles: .incbin "sprites/chara/weapon/triple_slash_1/sheet/3.4bpp"

WeaponTripleSlash14_Tiles: .incbin "sprites/chara/weapon/triple_slash_1/sheet/4.4bpp"
