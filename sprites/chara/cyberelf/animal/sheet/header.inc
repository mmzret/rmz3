.balign 4, 0

.global gCharaGraphics_cyberelf_animal
gCharaGraphics_cyberelf_animal:
CyberelfAnimal0: @ Graphic 0
	graphic BPP4, src=CyberelfAnimal0_Tiles, size=128, tile=148, rowsize=32
	palette src=CyberelfAnimal0_Pal, size=32, dst=3

CyberelfAnimal1: @ Graphic 1
	graphic BPP4, src=CyberelfAnimal1_Tiles, size=128, tile=148, rowsize=32
	palette src=CyberelfAnimal1_Pal, size=32, dst=3

CyberelfAnimal2: @ Graphic 2
	graphic BPP4, src=CyberelfAnimal2_Tiles, size=128, tile=148, rowsize=32
	palette src=CyberelfAnimal2_Pal, size=32, dst=3

CyberelfAnimal3: @ Graphic 3
	graphic BPP4, src=CyberelfAnimal3_Tiles, size=128, tile=148, rowsize=32
	palette src=CyberelfAnimal3_Pal, size=32, dst=3

CyberelfAnimal4: @ Graphic 4
	graphic BPP4, src=CyberelfAnimal4_Tiles, size=128, tile=148, rowsize=32
	palette src=CyberelfAnimal4_Pal, size=32, dst=3

CyberelfAnimal5: @ Graphic 5
	graphic BPP4, src=CyberelfAnimal5_Tiles, size=128, tile=148, rowsize=32
	palette src=CyberelfAnimal5_Pal, size=32, dst=3

CyberelfAnimal6: @ Graphic 6
	graphic BPP4, src=CyberelfAnimal6_Tiles, size=128, tile=148, rowsize=32
	palette src=CyberelfAnimal6_Pal, size=32, dst=3

CyberelfAnimal7: @ Graphic 7
	graphic BPP4, src=CyberelfAnimal7_Tiles, size=128, tile=148, rowsize=32
	palette src=CyberelfAnimal7_Pal, size=32, dst=3

CyberelfAnimal0_Tiles: .incbin "sprites/chara/cyberelf/animal/sheet/0.4bpp"
CyberelfAnimal0_Pal: .incbin "sprites/chara/cyberelf/animal/sheet/0.gbapal"

CyberelfAnimal1_Tiles: .incbin "sprites/chara/cyberelf/animal/sheet/1.4bpp"
CyberelfAnimal1_Pal: .incbin "sprites/chara/cyberelf/animal/sheet/1.gbapal"

CyberelfAnimal2_Tiles: .incbin "sprites/chara/cyberelf/animal/sheet/2.4bpp"
CyberelfAnimal2_Pal: .incbin "sprites/chara/cyberelf/animal/sheet/2.gbapal"

CyberelfAnimal3_Tiles: .incbin "sprites/chara/cyberelf/animal/sheet/3.4bpp"
CyberelfAnimal3_Pal: .incbin "sprites/chara/cyberelf/animal/sheet/3.gbapal"

CyberelfAnimal4_Tiles: .incbin "sprites/chara/cyberelf/animal/sheet/4.4bpp"
CyberelfAnimal4_Pal: .incbin "sprites/chara/cyberelf/animal/sheet/4.gbapal"

CyberelfAnimal5_Tiles: .incbin "sprites/chara/cyberelf/animal/sheet/5.4bpp"
CyberelfAnimal5_Pal: .incbin "sprites/chara/cyberelf/animal/sheet/5.gbapal"

CyberelfAnimal6_Tiles: .incbin "sprites/chara/cyberelf/animal/sheet/6.4bpp"
CyberelfAnimal6_Pal: .incbin "sprites/chara/cyberelf/animal/sheet/6.gbapal"

CyberelfAnimal7_Tiles: .incbin "sprites/chara/cyberelf/animal/sheet/7.4bpp"
CyberelfAnimal7_Pal: .incbin "sprites/chara/cyberelf/animal/sheet/7.gbapal"
