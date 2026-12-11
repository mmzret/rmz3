.balign 4, 0

.global gCharaGraphics_weapon_burst_shot_bullet
gCharaGraphics_weapon_burst_shot_bullet:
WeaponBurstShotBullet0: @ Graphic 0
	graphic BPP4, src=WeaponBurstShotBullet0_Tiles, size=416, tile=65, rowsize=104

WeaponBurstShotBullet1: @ Graphic 1
	graphic BPP4, src=WeaponBurstShotBullet1_Tiles, size=384, tile=65, rowsize=96

WeaponBurstShotBullet0_Tiles: .incbin "sprites/chara/weapon/burst_shot/bullet/sheet/0.4bpp"

WeaponBurstShotBullet1_Tiles: .incbin "sprites/chara/weapon/burst_shot/bullet/sheet/1.4bpp"
