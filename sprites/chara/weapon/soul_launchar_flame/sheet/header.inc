.balign 4, 0

.global gCharaGraphics_weapon_soul_launchar_flame
gCharaGraphics_weapon_soul_launchar_flame:
WeaponSoulLauncharFlame0: @ Graphic 0
	graphic BPP4, src=WeaponSoulLauncharFlame0_Tiles, size=640, tile=68, rowsize=160

WeaponSoulLauncharFlame1: @ Graphic 1
	graphic BPP4, src=WeaponSoulLauncharFlame1_Tiles, size=192, tile=68, rowsize=48

WeaponSoulLauncharFlame0_Tiles: .incbin "sprites/chara/weapon/soul_launchar_flame/sheet/0.4bpp"

WeaponSoulLauncharFlame1_Tiles: .incbin "sprites/chara/weapon/soul_launchar_flame/sheet/1.4bpp"
