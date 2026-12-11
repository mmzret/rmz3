.balign 4, 0

.global gCharaGraphics_cyberelf_hacker
gCharaGraphics_cyberelf_hacker:
CyberelfHacker0: @ Graphic 0
	graphic BPP4, src=CyberelfHacker0_Tiles, size=128, tile=152, rowsize=32
	palette src=CyberelfHacker0_Pal, size=32, dst=3

CyberelfHacker1: @ Graphic 1
	graphic BPP4, src=CyberelfHacker1_Tiles, size=128, tile=152, rowsize=32
	palette src=CyberelfHacker1_Pal, size=32, dst=3

CyberelfHacker2: @ Graphic 2
	graphic BPP4, src=CyberelfHacker2_Tiles, size=128, tile=152, rowsize=32
	palette src=CyberelfHacker2_Pal, size=32, dst=3

CyberelfHacker3: @ Graphic 3
	graphic BPP4, src=CyberelfHacker3_Tiles, size=128, tile=152, rowsize=32
	palette src=CyberelfHacker3_Pal, size=32, dst=3

CyberelfHacker4: @ Graphic 4
	graphic BPP4, src=CyberelfHacker4_Tiles, size=128, tile=152, rowsize=32
	palette src=CyberelfHacker4_Pal, size=32, dst=3

CyberelfHacker5: @ Graphic 5
	graphic BPP4, src=CyberelfHacker5_Tiles, size=128, tile=152, rowsize=32
	palette src=CyberelfHacker5_Pal, size=32, dst=3

CyberelfHacker6: @ Graphic 6
	graphic BPP4, src=CyberelfHacker6_Tiles, size=128, tile=152, rowsize=32
	palette src=CyberelfHacker6_Pal, size=32, dst=3

CyberelfHacker7: @ Graphic 7
	graphic BPP4, src=CyberelfHacker7_Tiles, size=128, tile=152, rowsize=32
	palette src=CyberelfHacker7_Pal, size=32, dst=3

CyberelfHacker0_Tiles: .incbin "sprites/chara/cyberelf/hacker/sheet/0.4bpp"
CyberelfHacker0_Pal: .incbin "sprites/chara/cyberelf/hacker/sheet/0.gbapal"

CyberelfHacker1_Tiles: .incbin "sprites/chara/cyberelf/hacker/sheet/1.4bpp"
CyberelfHacker1_Pal: .incbin "sprites/chara/cyberelf/hacker/sheet/1.gbapal"

CyberelfHacker2_Tiles: .incbin "sprites/chara/cyberelf/hacker/sheet/2.4bpp"
CyberelfHacker2_Pal: .incbin "sprites/chara/cyberelf/hacker/sheet/2.gbapal"

CyberelfHacker3_Tiles: .incbin "sprites/chara/cyberelf/hacker/sheet/3.4bpp"
CyberelfHacker3_Pal: .incbin "sprites/chara/cyberelf/hacker/sheet/3.gbapal"

CyberelfHacker4_Tiles: .incbin "sprites/chara/cyberelf/hacker/sheet/4.4bpp"
CyberelfHacker4_Pal: .incbin "sprites/chara/cyberelf/hacker/sheet/4.gbapal"

CyberelfHacker5_Tiles: .incbin "sprites/chara/cyberelf/hacker/sheet/5.4bpp"
CyberelfHacker5_Pal: .incbin "sprites/chara/cyberelf/hacker/sheet/5.gbapal"

CyberelfHacker6_Tiles: .incbin "sprites/chara/cyberelf/hacker/sheet/6.4bpp"
CyberelfHacker6_Pal: .incbin "sprites/chara/cyberelf/hacker/sheet/6.gbapal"

CyberelfHacker7_Tiles: .incbin "sprites/chara/cyberelf/hacker/sheet/7.4bpp"
CyberelfHacker7_Pal: .incbin "sprites/chara/cyberelf/hacker/sheet/7.gbapal"
