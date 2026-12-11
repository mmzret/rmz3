  .include "asm/macros.inc"

.section .rodata
.balign 4, 0

@ Cyber Elf Mugshot
.global gElfMugshotGraphics
gElfMugshotGraphics:
MartinaA: @ Gfx0
	graphic BPP4, src=MartinaA_Tiles, size=512, tile=863, rowsize=32
	palette src=MartinaA_Pal, size=64, dst=11

MartinaB: @ Gfx1
	graphic BPP4, src=MartinaB_Tiles, size=512, tile=863, rowsize=32
	palette src=MartinaB_Pal, size=64, dst=11

MartinaC: @ Gfx2
	graphic BPP4, src=MartinaC_Tiles, size=512, tile=863, rowsize=32
	palette src=MartinaC_Pal, size=64, dst=11

NurseRedA: @ Gfx3
	graphic BPP4, src=NurseRedA_Tiles, size=512, tile=863, rowsize=32
	palette src=NurseRedA_Pal, size=64, dst=11

NurseRedB: @ Gfx4
	graphic LZ77|BPP4, src=NurseRedB_Tiles, size=496, tile=863, rowsize=32
	palette src=NurseRedB_Pal, size=64, dst=11

NurseBlueA: @ Gfx5
	graphic LZ77|BPP4, src=NurseBlueA_Tiles, size=496, tile=863, rowsize=32
	palette src=NurseBlueA_Pal, size=64, dst=11

NurseBlueB: @ Gfx6
	graphic BPP4, src=NurseBlueB_Tiles, size=512, tile=863, rowsize=32
	palette src=NurseBlueB_Pal, size=64, dst=11

NurseBlueC: @ Gfx7
	graphic LZ77|BPP4, src=NurseBlueC_Tiles, size=496, tile=863, rowsize=32
	palette src=NurseBlueC_Pal, size=64, dst=11

NurseBlueB_2: @ Gfx8
	graphic BPP4, src=NurseBlueB_2_Tiles, size=512, tile=863, rowsize=32
	palette src=NurseBlueB_2_Pal, size=64, dst=11

Dummy9: @ Gfx9 (中身のないダミー, Gfx10 のタイルを指している)
	graphic src=NurseGreen_Tiles, size=0, tile=863, rowsize=0
	palette src=NurseGreen_Tiles, size=0, dst=11

NurseGreen: @ Gfx10
	graphic BPP4, src=NurseGreen_Tiles, size=512, tile=863, rowsize=32
	palette src=NurseGreen_Pal, size=64, dst=11

Dummy11: @ Gfx11 (中身のないダミー, Gfx12 のタイルを指している)
	graphic src=Cloppe_Tiles, size=0, tile=863, rowsize=0
	palette src=Cloppe_Tiles, size=0, dst=11

Cloppe: @ Gfx12
	graphic BPP4, src=Cloppe_Tiles, size=512, tile=863, rowsize=32
	palette src=Cloppe_Pal, size=64, dst=11

SlimeA: @ Gfx13
	graphic BPP4, src=SlimeA_Tiles, size=512, tile=863, rowsize=32
	palette src=SlimeA_Pal, size=64, dst=11

SlimeB: @ Gfx14
	graphic LZ77|BPP4, src=SlimeB_Tiles, size=508, tile=863, rowsize=32
	palette src=SlimeB_Pal, size=64, dst=11

SlimeC: @ Gfx15
	graphic BPP4, src=SlimeC_Tiles, size=512, tile=863, rowsize=32
	palette src=SlimeC_Pal, size=64, dst=11

CheetahA: @ Gfx16
	graphic BPP4, src=CheetahA_Tiles, size=512, tile=863, rowsize=32
	palette src=CheetahA_Pal, size=64, dst=11

CheetahB: @ Gfx17
	graphic BPP4, src=CheetahB_Tiles, size=512, tile=863, rowsize=32
	palette src=CheetahB_Pal, size=64, dst=11

MayaA: @ Gfx18
	graphic BPP4, src=MayaA_Tiles, size=512, tile=863, rowsize=32
	palette src=MayaA_Pal, size=64, dst=11

MayaB: @ Gfx19
	graphic LZ77|BPP4, src=MayaB_Tiles, size=452, tile=863, rowsize=32
	palette src=MayaB_Pal, size=64, dst=11

KwappaA: @ Gfx20
	graphic LZ77|BPP4, src=KwappaA_Tiles, size=488, tile=863, rowsize=32
	palette src=KwappaA_Pal, size=64, dst=11

KwappaB: @ Gfx21
	graphic LZ77|BPP4, src=KwappaB_Tiles, size=452, tile=863, rowsize=32
	palette src=KwappaB_Pal, size=64, dst=11

GambulA: @ Gfx22
	graphic BPP4, src=GambulA_Tiles, size=512, tile=863, rowsize=32
	palette src=GambulA_Pal, size=64, dst=11

GambulB: @ Gfx23
	graphic LZ77|BPP4, src=GambulB_Tiles, size=396, tile=863, rowsize=32
	palette src=GambulB_Pal, size=64, dst=11

Bird: @ Gfx24
	graphic LZ77|BPP4, src=Bird_Tiles, size=464, tile=863, rowsize=32
	palette src=Bird_Pal, size=64, dst=11

SeaOtter: @ Gfx25
	graphic LZ77|BPP4, src=SeaOtter_Tiles, size=476, tile=863, rowsize=32
	palette src=SeaOtter_Pal, size=64, dst=11

Bee: @ Gfx26
	graphic LZ77|BPP4, src=Bee_Tiles, size=500, tile=863, rowsize=32
	palette src=Bee_Pal, size=64, dst=11

Archix: @ Gfx27
	graphic LZ77|BPP4, src=Archix_Tiles, size=464, tile=863, rowsize=32
	palette src=Archix_Pal, size=64, dst=11

ByseA: @ Gfx28
	graphic BPP4, src=ByseA_Tiles, size=512, tile=863, rowsize=32
	palette src=ByseA_Pal, size=64, dst=11

ByseB: @ Gfx29
	graphic BPP4, src=ByseB_Tiles, size=512, tile=863, rowsize=32
	palette src=ByseB_Pal, size=64, dst=11

ByseC: @ Gfx30
	graphic BPP4, src=ByseC_Tiles, size=512, tile=863, rowsize=32
	palette src=ByseC_Pal, size=64, dst=11

Dylphina: @ Gfx31
	graphic BPP4, src=Dylphina_Tiles, size=512, tile=863, rowsize=32
	palette src=Dylphina_Pal, size=64, dst=11

NinjaA: @ Gfx32
	graphic LZ77|BPP4, src=NinjaA_Tiles, size=504, tile=863, rowsize=32
	palette src=NinjaA_Pal, size=64, dst=11

NinjaB: @ Gfx33
	graphic LZ77|BPP4, src=NinjaB_Tiles, size=448, tile=863, rowsize=32
	palette src=NinjaB_Pal, size=64, dst=11

Miko: @ Gfx34
	graphic BPP4, src=Miko_Tiles, size=512, tile=863, rowsize=32
	palette src=Miko_Pal, size=64, dst=11

Clokkle: @ Gfx35
	graphic BPP4, src=Clokkle_Tiles, size=512, tile=863, rowsize=32
	palette src=Clokkle_Pal, size=64, dst=11

Metall: @ Gfx36
	graphic LZ77|BPP4, src=Metall_Tiles, size=484, tile=863, rowsize=32
	palette src=Metall_Pal, size=64, dst=11

ArmorA: @ Gfx37
	graphic BPP4, src=ArmorA_Tiles, size=512, tile=863, rowsize=32
	palette src=ArmorA_Pal, size=64, dst=11

ArmorB: @ Gfx38
	graphic BPP4, src=ArmorB_Tiles, size=512, tile=863, rowsize=32
	palette src=ArmorB_Pal, size=64, dst=11

Stopx: @ Gfx39
	graphic BPP4, src=Stopx_Tiles, size=512, tile=863, rowsize=32
	palette src=Stopx_Pal, size=64, dst=11

GiantA: @ Gfx40
	graphic BPP4, src=GiantA_Tiles, size=512, tile=863, rowsize=32
	palette src=GiantA_Pal, size=64, dst=11

GiantB: @ Gfx41
	graphic BPP4, src=GiantB_Tiles, size=512, tile=863, rowsize=32
	palette src=GiantB_Pal, size=64, dst=11

Whistle: @ Gfx42
	graphic LZ77|BPP4, src=Whistle_Tiles, size=460, tile=863, rowsize=32
	palette src=Whistle_Pal, size=64, dst=11

@ Cyberelf Category Icons
.global gCyberElfCategoryIcons
gCyberElfCategoryIcons:
TypeNurse: @ Gfx43
	graphic LZ77|BPP4, src=TypeNurse_Tiles, size=412, tile=863, rowsize=32
	palette src=TypeNurse_Pal, size=32, dst=11

TypeAnimal: @ Gfx44
	graphic LZ77|BPP4, src=TypeAnimal_Tiles, size=368, tile=863, rowsize=32
	palette src=TypeAnimal_Pal, size=32, dst=11

TypeHacker: @ Gfx45
	graphic LZ77|BPP4, src=TypeHacker_Tiles, size=236, tile=863, rowsize=32
	palette src=TypeHacker_Pal, size=32, dst=11

MottdottA: @ Gfx46
	graphic LZ77|BPP4, src=MottdottA_Tiles, size=492, tile=863, rowsize=32
	palette src=MottdottA_Pal, size=64, dst=11

MottdottB: @ Gfx47
	graphic LZ77|BPP4, src=MottdottB_Tiles, size=496, tile=863, rowsize=32
	palette src=MottdottB_Pal, size=64, dst=11

MartinaA_Tiles: .incbin "graphics/cyberelf/martina_a.4bpp"
MartinaA_Pal: .incbin "graphics/cyberelf/martina_a.gbapal"

MartinaB_Tiles: .incbin "graphics/cyberelf/martina_b.4bpp"
MartinaB_Pal: .incbin "graphics/cyberelf/martina_b.gbapal"

MartinaC_Tiles: .incbin "graphics/cyberelf/martina_c.4bpp"
MartinaC_Pal: .incbin "graphics/cyberelf/martina_c.gbapal"

NurseRedA_Tiles: .incbin "graphics/cyberelf/nurse_red_a.4bpp"
NurseRedA_Pal: .incbin "graphics/cyberelf/nurse_red_a.gbapal"

NurseRedB_Tiles: .incbin "graphics/cyberelf/nurse_red_b.4bpp.lz"
NurseRedB_Pal: .incbin "graphics/cyberelf/nurse_red_b.gbapal"

NurseBlueA_Tiles: .incbin "graphics/cyberelf/nurse_blue_a.4bpp.lz"
NurseBlueA_Pal: .incbin "graphics/cyberelf/nurse_blue_a.gbapal"

NurseBlueB_Tiles: .incbin "graphics/cyberelf/nurse_blue_b.4bpp"
NurseBlueB_Pal: .incbin "graphics/cyberelf/nurse_blue_b.gbapal"

NurseBlueC_Tiles: .incbin "graphics/cyberelf/nurse_blue_c.4bpp.lz"
NurseBlueC_Pal: .incbin "graphics/cyberelf/nurse_blue_c.gbapal"

NurseBlueB_2_Tiles: .incbin "graphics/cyberelf/nurse_blue_b.4bpp"
NurseBlueB_2_Pal: .incbin "graphics/cyberelf/nurse_blue_b.gbapal"

NurseGreen_Tiles: .incbin "graphics/cyberelf/nurse_green.4bpp"
NurseGreen_Pal: .incbin "graphics/cyberelf/nurse_green.gbapal"

Cloppe_Tiles: .incbin "graphics/cyberelf/cloppe.4bpp"
Cloppe_Pal: .incbin "graphics/cyberelf/cloppe.gbapal"

SlimeA_Tiles: .incbin "graphics/cyberelf/slime_a.4bpp"
SlimeA_Pal: .incbin "graphics/cyberelf/slime_a.gbapal"

SlimeB_Tiles: .incbin "graphics/cyberelf/slime_b.4bpp.lz"
SlimeB_Pal: .incbin "graphics/cyberelf/slime_b.gbapal"

SlimeC_Tiles: .incbin "graphics/cyberelf/slime_c.4bpp"
SlimeC_Pal: .incbin "graphics/cyberelf/slime_c.gbapal"

CheetahA_Tiles: .incbin "graphics/cyberelf/cheetah_a.4bpp"
CheetahA_Pal: .incbin "graphics/cyberelf/cheetah_a.gbapal"

CheetahB_Tiles: .incbin "graphics/cyberelf/cheetah_b.4bpp"
CheetahB_Pal: .incbin "graphics/cyberelf/cheetah_b.gbapal"

MayaA_Tiles: .incbin "graphics/cyberelf/maya_a.4bpp"
MayaA_Pal: .incbin "graphics/cyberelf/maya_a.gbapal"

MayaB_Tiles: .incbin "graphics/cyberelf/maya_b.4bpp.lz"
MayaB_Pal: .incbin "graphics/cyberelf/maya_b.gbapal"

KwappaA_Tiles: .incbin "graphics/cyberelf/kwappa_a.4bpp.lz"
KwappaA_Pal: .incbin "graphics/cyberelf/kwappa_a.gbapal"

KwappaB_Tiles: .incbin "graphics/cyberelf/kwappa_b.4bpp.lz"
KwappaB_Pal: .incbin "graphics/cyberelf/kwappa_b.gbapal"

GambulA_Tiles: .incbin "graphics/cyberelf/gambul_a.4bpp"
GambulA_Pal: .incbin "graphics/cyberelf/gambul_a.gbapal"

GambulB_Tiles: .incbin "graphics/cyberelf/gambul_b.4bpp.lz"
GambulB_Pal: .incbin "graphics/cyberelf/gambul_b.gbapal"

Bird_Tiles: .incbin "graphics/cyberelf/bird.4bpp.lz"
Bird_Pal: .incbin "graphics/cyberelf/bird.gbapal"

SeaOtter_Tiles: .incbin "graphics/cyberelf/sea_otter.4bpp.lz"
SeaOtter_Pal: .incbin "graphics/cyberelf/sea_otter.gbapal"

Bee_Tiles: .incbin "graphics/cyberelf/bee.4bpp.lz"
Bee_Pal: .incbin "graphics/cyberelf/bee.gbapal"

Archix_Tiles: .incbin "graphics/cyberelf/archix.4bpp.lz"
Archix_Pal: .incbin "graphics/cyberelf/archix.gbapal"

ByseA_Tiles: .incbin "graphics/cyberelf/byse_a.4bpp"
ByseA_Pal: .incbin "graphics/cyberelf/byse_a.gbapal"

ByseB_Tiles: .incbin "graphics/cyberelf/byse_b.4bpp"
ByseB_Pal: .incbin "graphics/cyberelf/byse_b.gbapal"

ByseC_Tiles: .incbin "graphics/cyberelf/byse_c.4bpp"
ByseC_Pal: .incbin "graphics/cyberelf/byse_c.gbapal"

Dylphina_Tiles: .incbin "graphics/cyberelf/dylphina.4bpp"
Dylphina_Pal: .incbin "graphics/cyberelf/dylphina.gbapal"

NinjaA_Tiles: .incbin "graphics/cyberelf/ninja_a.4bpp.lz"
NinjaA_Pal: .incbin "graphics/cyberelf/ninja_a.gbapal"

NinjaB_Tiles: .incbin "graphics/cyberelf/ninja_b.4bpp.lz"
NinjaB_Pal: .incbin "graphics/cyberelf/ninja_b.gbapal"

Miko_Tiles: .incbin "graphics/cyberelf/miko.4bpp"
Miko_Pal: .incbin "graphics/cyberelf/miko.gbapal"

Clokkle_Tiles: .incbin "graphics/cyberelf/clokkle.4bpp"
Clokkle_Pal: .incbin "graphics/cyberelf/clokkle.gbapal"

Metall_Tiles: .incbin "graphics/cyberelf/metall.4bpp.lz"
Metall_Pal: .incbin "graphics/cyberelf/metall.gbapal"

ArmorA_Tiles: .incbin "graphics/cyberelf/armor_a.4bpp"
ArmorA_Pal: .incbin "graphics/cyberelf/armor_a.gbapal"

ArmorB_Tiles: .incbin "graphics/cyberelf/armor_b.4bpp"
ArmorB_Pal: .incbin "graphics/cyberelf/armor_b.gbapal"

Stopx_Tiles: .incbin "graphics/cyberelf/stopx.4bpp"
Stopx_Pal: .incbin "graphics/cyberelf/stopx.gbapal"

GiantA_Tiles: .incbin "graphics/cyberelf/giant_a.4bpp"
GiantA_Pal: .incbin "graphics/cyberelf/giant_a.gbapal"

GiantB_Tiles: .incbin "graphics/cyberelf/giant_b.4bpp"
GiantB_Pal: .incbin "graphics/cyberelf/giant_b.gbapal"

Whistle_Tiles: .incbin "graphics/cyberelf/whistle.4bpp.lz"
Whistle_Pal: .incbin "graphics/cyberelf/whistle.gbapal"

TypeNurse_Tiles: .incbin "graphics/cyberelf/type_nurse.4bpp.lz"
TypeNurse_Pal: .incbin "graphics/cyberelf/type_nurse.gbapal"

TypeAnimal_Tiles: .incbin "graphics/cyberelf/type_animal.4bpp.lz"
TypeAnimal_Pal: .incbin "graphics/cyberelf/type_animal.gbapal"

TypeHacker_Tiles: .incbin "graphics/cyberelf/type_hacker.4bpp.lz"
TypeHacker_Pal: .incbin "graphics/cyberelf/type_hacker.gbapal"

MottdottA_Tiles: .incbin "graphics/cyberelf/mottdott_a.4bpp.lz"
MottdottA_Pal: .incbin "graphics/cyberelf/mottdott_a.gbapal"

MottdottB_Tiles: .incbin "graphics/cyberelf/mottdott_b.4bpp.lz"
MottdottB_Pal: .incbin "graphics/cyberelf/mottdott_b.gbapal"
