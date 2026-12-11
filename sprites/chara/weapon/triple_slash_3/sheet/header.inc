.balign 4, 0

.global gCharaGraphics_weapon_triple_slash_3
gCharaGraphics_weapon_triple_slash_3:
WeaponTripleSlash30: @ Graphic 0
	graphic BPP4, src=WeaponTripleSlash30_Tiles, size=384, tile=48, rowsize=96

WeaponTripleSlash31: @ Graphic 1
	graphic BPP4, src=WeaponTripleSlash31_Tiles, size=1472, tile=48, rowsize=368

WeaponTripleSlash32: @ Graphic 2
	graphic BPP4, src=WeaponTripleSlash32_Tiles, size=1472, tile=48, rowsize=368

WeaponTripleSlash33: @ Graphic 3
	graphic BPP4, src=WeaponTripleSlash33_Tiles, size=800, tile=48, rowsize=200

WeaponTripleSlash34: @ Graphic 4
	graphic BPP4, src=WeaponTripleSlash34_Tiles, size=480, tile=48, rowsize=120

WeaponTripleSlash30_Tiles: .incbin "sprites/chara/weapon/triple_slash_3/sheet/0.4bpp"

WeaponTripleSlash31_Tiles: .incbin "sprites/chara/weapon/triple_slash_3/sheet/1.4bpp"

WeaponTripleSlash32_Tiles: .incbin "sprites/chara/weapon/triple_slash_3/sheet/2.4bpp"

WeaponTripleSlash33_Tiles: .incbin "sprites/chara/weapon/triple_slash_3/sheet/3.4bpp"

WeaponTripleSlash34_Tiles: .incbin "sprites/chara/weapon/triple_slash_3/sheet/4.4bpp"
