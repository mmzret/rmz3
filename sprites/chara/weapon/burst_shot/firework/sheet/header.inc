.balign 4, 0

.global gCharaGraphics_weapon_burst_shot_firework
gCharaGraphics_weapon_burst_shot_firework:
WeaponBurstShotFirework0: @ Graphic 0
	graphic BPP4, src=WeaponBurstShotFirework0_Tiles, size=448, tile=79, rowsize=112

WeaponBurstShotFirework0_Tiles: .incbin "sprites/chara/weapon/burst_shot/firework/sheet/0.4bpp"
