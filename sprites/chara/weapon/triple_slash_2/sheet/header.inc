.balign 4, 0

.global gCharaGraphics_weapon_triple_slash_2
gCharaGraphics_weapon_triple_slash_2:
WeaponTripleSlash20: @ Graphic 0
	graphic BPP4, src=WeaponTripleSlash20_Tiles, size=1184, tile=48, rowsize=296

WeaponTripleSlash21: @ Graphic 1
	graphic BPP4, src=WeaponTripleSlash21_Tiles, size=1184, tile=48, rowsize=296

WeaponTripleSlash22: @ Graphic 2
	graphic BPP4, src=WeaponTripleSlash22_Tiles, size=1088, tile=48, rowsize=272

WeaponTripleSlash20_Tiles: .incbin "sprites/chara/weapon/triple_slash_2/sheet/0.4bpp"

WeaponTripleSlash21_Tiles: .incbin "sprites/chara/weapon/triple_slash_2/sheet/1.4bpp"

WeaponTripleSlash22_Tiles: .incbin "sprites/chara/weapon/triple_slash_2/sheet/2.4bpp"
