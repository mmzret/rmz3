.balign 4, 0

.global gCharaGraphics_cyberelf_nurse
gCharaGraphics_cyberelf_nurse:
CyberelfNurse0: @ Graphic 0
	graphic BPP4, src=CyberelfNurse0_Tiles, size=128, tile=144, rowsize=32
	palette src=CyberelfNurse0_Pal, size=32, dst=3

CyberelfNurse1: @ Graphic 1
	graphic BPP4, src=CyberelfNurse1_Tiles, size=128, tile=144, rowsize=32
	palette src=CyberelfNurse1_Pal, size=32, dst=3

CyberelfNurse2: @ Graphic 2
	graphic BPP4, src=CyberelfNurse2_Tiles, size=128, tile=144, rowsize=32
	palette src=CyberelfNurse2_Pal, size=32, dst=3

CyberelfNurse3: @ Graphic 3
	graphic BPP4, src=CyberelfNurse3_Tiles, size=128, tile=144, rowsize=32
	palette src=CyberelfNurse3_Pal, size=32, dst=3

CyberelfNurse4: @ Graphic 4
	graphic BPP4, src=CyberelfNurse4_Tiles, size=128, tile=144, rowsize=32
	palette src=CyberelfNurse4_Pal, size=32, dst=3

CyberelfNurse5: @ Graphic 5
	graphic BPP4, src=CyberelfNurse5_Tiles, size=128, tile=144, rowsize=32
	palette src=CyberelfNurse5_Pal, size=32, dst=3

CyberelfNurse6: @ Graphic 6
	graphic BPP4, src=CyberelfNurse6_Tiles, size=128, tile=144, rowsize=32
	palette src=CyberelfNurse6_Pal, size=32, dst=3

CyberelfNurse7: @ Graphic 7
	graphic BPP4, src=CyberelfNurse7_Tiles, size=128, tile=144, rowsize=32
	palette src=CyberelfNurse7_Pal, size=32, dst=3

CyberelfNurse0_Tiles: .incbin "sprites/chara/cyberelf/nurse/sheet/0.4bpp"
CyberelfNurse0_Pal: .incbin "sprites/chara/cyberelf/nurse/sheet/0.gbapal"

CyberelfNurse1_Tiles: .incbin "sprites/chara/cyberelf/nurse/sheet/1.4bpp"
CyberelfNurse1_Pal: .incbin "sprites/chara/cyberelf/nurse/sheet/1.gbapal"

CyberelfNurse2_Tiles: .incbin "sprites/chara/cyberelf/nurse/sheet/2.4bpp"
CyberelfNurse2_Pal: .incbin "sprites/chara/cyberelf/nurse/sheet/2.gbapal"

CyberelfNurse3_Tiles: .incbin "sprites/chara/cyberelf/nurse/sheet/3.4bpp"
CyberelfNurse3_Pal: .incbin "sprites/chara/cyberelf/nurse/sheet/3.gbapal"

CyberelfNurse4_Tiles: .incbin "sprites/chara/cyberelf/nurse/sheet/4.4bpp"
CyberelfNurse4_Pal: .incbin "sprites/chara/cyberelf/nurse/sheet/4.gbapal"

CyberelfNurse5_Tiles: .incbin "sprites/chara/cyberelf/nurse/sheet/5.4bpp"
CyberelfNurse5_Pal: .incbin "sprites/chara/cyberelf/nurse/sheet/5.gbapal"

CyberelfNurse6_Tiles: .incbin "sprites/chara/cyberelf/nurse/sheet/6.4bpp"
CyberelfNurse6_Pal: .incbin "sprites/chara/cyberelf/nurse/sheet/6.gbapal"

CyberelfNurse7_Tiles: .incbin "sprites/chara/cyberelf/nurse/sheet/7.4bpp"
CyberelfNurse7_Pal: .incbin "sprites/chara/cyberelf/nurse/sheet/7.gbapal"
