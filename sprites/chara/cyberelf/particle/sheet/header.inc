.balign 4, 0

.global gCharaGraphics_cyberelf_particle
gCharaGraphics_cyberelf_particle:
CyberelfParticle0: @ Graphic 0
	graphic BPP4, src=CyberelfParticle0_Tiles, size=128, tile=156, rowsize=32
	palette src=CyberelfParticle0_Pal, size=32, dst=3

CyberelfParticle1: @ Graphic 1
	graphic BPP4, src=CyberelfParticle1_Tiles, size=128, tile=156, rowsize=32
	palette src=CyberelfParticle1_Pal, size=32, dst=3

CyberelfParticle2: @ Graphic 2
	graphic BPP4, src=CyberelfParticle2_Tiles, size=128, tile=156, rowsize=32
	palette src=CyberelfParticle2_Pal, size=32, dst=3

CyberelfParticle3: @ Graphic 3
	graphic BPP4, src=CyberelfParticle3_Tiles, size=128, tile=156, rowsize=32
	palette src=CyberelfParticle3_Pal, size=32, dst=3

CyberelfParticle0_Tiles: .incbin "sprites/chara/cyberelf/particle/sheet/0.4bpp"
CyberelfParticle0_Pal: .incbin "sprites/chara/cyberelf/particle/sheet/0.gbapal"

CyberelfParticle1_Tiles: .incbin "sprites/chara/cyberelf/particle/sheet/1.4bpp"
CyberelfParticle1_Pal: .incbin "sprites/chara/cyberelf/particle/sheet/1.gbapal"

CyberelfParticle2_Tiles: .incbin "sprites/chara/cyberelf/particle/sheet/2.4bpp"
CyberelfParticle2_Pal: .incbin "sprites/chara/cyberelf/particle/sheet/2.gbapal"

CyberelfParticle3_Tiles: .incbin "sprites/chara/cyberelf/particle/sheet/3.4bpp"
CyberelfParticle3_Pal: .incbin "sprites/chara/cyberelf/particle/sheet/3.gbapal"
