.balign 4, 0

.global gCharaGraphics_boss_explosion
gCharaGraphics_boss_explosion:
BossExplosion0: @ Graphic 0
	graphic BPP4, src=BossExplosion0_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion0_Pal, size=32, dst=2

BossExplosion1: @ Graphic 1
	graphic BPP4, src=BossExplosion1_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion1_Pal, size=32, dst=2

BossExplosion2: @ Graphic 2
	graphic BPP4, src=BossExplosion2_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion2_Pal, size=32, dst=2

BossExplosion3: @ Graphic 3
	graphic BPP4, src=BossExplosion3_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion3_Pal, size=32, dst=2

BossExplosion4: @ Graphic 4
	graphic BPP4, src=BossExplosion4_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion4_Pal, size=32, dst=2

BossExplosion5: @ Graphic 5
	graphic BPP4, src=BossExplosion5_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion5_Pal, size=32, dst=2

BossExplosion6: @ Graphic 6
	graphic BPP4, src=BossExplosion6_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion6_Pal, size=32, dst=2

BossExplosion7: @ Graphic 7
	graphic BPP4, src=BossExplosion7_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion7_Pal, size=32, dst=2

BossExplosion8: @ Graphic 8
	graphic BPP4, src=BossExplosion8_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion8_Pal, size=32, dst=2

BossExplosion9: @ Graphic 9
	graphic BPP4, src=BossExplosion9_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion9_Pal, size=32, dst=2

BossExplosion10: @ Graphic 10
	graphic BPP4, src=BossExplosion10_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion10_Pal, size=32, dst=2

BossExplosion11: @ Graphic 11
	graphic BPP4, src=BossExplosion11_Tiles, size=2048, tile=378, rowsize=512
	palette src=BossExplosion11_Pal, size=32, dst=2

BossExplosion0_Tiles: .incbin "sprites/chara/boss_explosion/sheet/0.4bpp"
BossExplosion0_Pal: .incbin "sprites/chara/boss_explosion/sheet/0.gbapal"

BossExplosion1_Tiles: .incbin "sprites/chara/boss_explosion/sheet/1.4bpp"
BossExplosion1_Pal: .incbin "sprites/chara/boss_explosion/sheet/1.gbapal"

BossExplosion2_Tiles: .incbin "sprites/chara/boss_explosion/sheet/2.4bpp"
BossExplosion2_Pal: .incbin "sprites/chara/boss_explosion/sheet/2.gbapal"

BossExplosion3_Tiles: .incbin "sprites/chara/boss_explosion/sheet/3.4bpp"
BossExplosion3_Pal: .incbin "sprites/chara/boss_explosion/sheet/3.gbapal"

BossExplosion4_Tiles: .incbin "sprites/chara/boss_explosion/sheet/4.4bpp"
BossExplosion4_Pal: .incbin "sprites/chara/boss_explosion/sheet/4.gbapal"

BossExplosion5_Tiles: .incbin "sprites/chara/boss_explosion/sheet/5.4bpp"
BossExplosion5_Pal: .incbin "sprites/chara/boss_explosion/sheet/5.gbapal"

BossExplosion6_Tiles: .incbin "sprites/chara/boss_explosion/sheet/6.4bpp"
BossExplosion6_Pal: .incbin "sprites/chara/boss_explosion/sheet/6.gbapal"

BossExplosion7_Tiles: .incbin "sprites/chara/boss_explosion/sheet/7.4bpp"
BossExplosion7_Pal: .incbin "sprites/chara/boss_explosion/sheet/7.gbapal"

BossExplosion8_Tiles: .incbin "sprites/chara/boss_explosion/sheet/8.4bpp"
BossExplosion8_Pal: .incbin "sprites/chara/boss_explosion/sheet/8.gbapal"

BossExplosion9_Tiles: .incbin "sprites/chara/boss_explosion/sheet/9.4bpp"
BossExplosion9_Pal: .incbin "sprites/chara/boss_explosion/sheet/9.gbapal"

BossExplosion10_Tiles: .incbin "sprites/chara/boss_explosion/sheet/10.4bpp"
BossExplosion10_Pal: .incbin "sprites/chara/boss_explosion/sheet/10.gbapal"

BossExplosion11_Tiles: .incbin "sprites/chara/boss_explosion/sheet/11.4bpp"
BossExplosion11_Pal: .incbin "sprites/chara/boss_explosion/sheet/11.gbapal"
