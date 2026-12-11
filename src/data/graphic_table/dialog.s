  .include "asm/macros.inc"

.section .rodata
.balign 4, 0

@ preproc を使う
gDialogGraphics:: @ 0x085a7ec4

gGraphic_MsgBox0:: @ Gfx0 in 0x085a7ec4
	graphic LZ77|BPP4, src=MsgBox0_Tiles, size=156, tile=0, rowsize=256
gPalette_MsgBox0::
	palette src=MsgBox0_Pal, size=32, dst=0

Dummy1: @ Graphic 1
	graphic LZ77, src=MugshotZero_Tiles, size=0, tile=0, rowsize=0
	palette src=MugshotZero_Tiles, size=0, dst=0

MugshotZero: @ Graphic 2
	graphic LZ77|BPP4, src=MugshotZero_Tiles, size=868, tile=0, rowsize=48
	palette src=MugshotZero_Pal, size=32, dst=0

MugshotBlazin: @ Graphic 3
	graphic LZ77|BPP4, src=MugshotBlazin_Tiles, size=868, tile=0, rowsize=48
	palette src=MugshotBlazin_Pal, size=32, dst=0

MugshotChildre: @ Graphic 4
	graphic LZ77|BPP4, src=MugshotChildre_Tiles, size=904, tile=0, rowsize=48
	palette src=MugshotChildre_Pal, size=32, dst=0

MugshotHellbat: @ Graphic 5
	graphic LZ77|BPP4, src=MugshotHellbat_Tiles, size=936, tile=0, rowsize=48
	palette src=MugshotHellbat_Pal, size=32, dst=0

MugshotDeathtanz: @ Graphic 6
	graphic LZ77|BPP4, src=MugshotDeathtanz_Tiles, size=760, tile=0, rowsize=48
	palette src=MugshotDeathtanz_Pal, size=32, dst=0

MugshotCubit: @ Graphic 7
	graphic LZ77|BPP4, src=MugshotCubit_Tiles, size=988, tile=0, rowsize=48
	palette src=MugshotCubit_Pal, size=32, dst=0

MugshotGlacierle: @ Graphic 8
	graphic LZ77|BPP4, src=MugshotGlacierle_Tiles, size=756, tile=0, rowsize=48
	palette src=MugshotGlacierle_Pal, size=32, dst=0

MugshotVolteel: @ Graphic 9
	graphic LZ77|BPP4, src=MugshotVolteel_Tiles, size=808, tile=0, rowsize=48
	palette src=MugshotVolteel_Pal, size=32, dst=0

MugshotTretista: @ Graphic 10
	graphic LZ77|BPP4, src=MugshotTretista_Tiles, size=876, tile=0, rowsize=48
	palette src=MugshotTretista_Pal, size=32, dst=0

MugshotBlazinHuman: @ Graphic 11
	graphic LZ77|BPP4, src=MugshotBlazinHuman_Tiles, size=1096, tile=0, rowsize=48
	palette src=MugshotBlazinHuman_Pal, size=32, dst=0

MugshotChildreHuman: @ Graphic 12
	graphic LZ77|BPP4, src=MugshotChildreHuman_Tiles, size=960, tile=0, rowsize=48
	palette src=MugshotChildreHuman_Pal, size=32, dst=0

MugshotHellbatHuman: @ Graphic 13
	graphic LZ77|BPP4, src=MugshotHellbatHuman_Tiles, size=872, tile=0, rowsize=48
	palette src=MugshotHellbatHuman_Pal, size=32, dst=0

MugshotDeathtanzHuman: @ Graphic 14
	graphic LZ77|BPP4, src=MugshotDeathtanzHuman_Tiles, size=940, tile=0, rowsize=48
	palette src=MugshotDeathtanzHuman_Pal, size=32, dst=0

MugshotCubitHuman: @ Graphic 15
	graphic LZ77|BPP4, src=MugshotCubitHuman_Tiles, size=1120, tile=0, rowsize=48
	palette src=MugshotCubitHuman_Pal, size=32, dst=0

MugshotGlacierleHuman: @ Graphic 16
	graphic LZ77|BPP4, src=MugshotGlacierleHuman_Tiles, size=1020, tile=0, rowsize=48
	palette src=MugshotGlacierleHuman_Pal, size=32, dst=0

MugshotVolteelHuman: @ Graphic 17
	graphic LZ77|BPP4, src=MugshotVolteelHuman_Tiles, size=1144, tile=0, rowsize=48
	palette src=MugshotVolteelHuman_Pal, size=32, dst=0

MugshotTretistaHuman: @ Graphic 18
	graphic LZ77|BPP4, src=MugshotTretistaHuman_Tiles, size=896, tile=0, rowsize=48
	palette src=MugshotTretistaHuman_Pal, size=32, dst=0

MugshotAnubis: @ Graphic 19
	graphic LZ77|BPP4, src=MugshotAnubis_Tiles, size=896, tile=0, rowsize=48
	palette src=MugshotAnubis_Pal, size=32, dst=0

MugshotHanumachine: @ Graphic 20
	graphic LZ77|BPP4, src=MugshotHanumachine_Tiles, size=956, tile=0, rowsize=48
	palette src=MugshotHanumachine_Pal, size=32, dst=0

MugshotBlizzack: @ Graphic 21
	graphic LZ77|BPP4, src=MugshotBlizzack_Tiles, size=960, tile=0, rowsize=48
	palette src=MugshotBlizzack_Pal, size=32, dst=0

MugshotHarpuia: @ Graphic 22
	graphic LZ77|BPP4, src=MugshotHarpuia_Tiles, size=940, tile=0, rowsize=48
	palette src=MugshotHarpuia_Pal, size=32, dst=0

MugshotLeviathan: @ Graphic 23
	graphic LZ77|BPP4, src=MugshotLeviathan_Tiles, size=952, tile=0, rowsize=48
	palette src=MugshotLeviathan_Pal, size=32, dst=0

MugshotFefnir: @ Graphic 24
	graphic LZ77|BPP4, src=MugshotFefnir_Tiles, size=1040, tile=0, rowsize=48
	palette src=MugshotFefnir_Pal, size=32, dst=0

MugshotPhantom: @ Graphic 25
	graphic LZ77|BPP4, src=MugshotPhantom_Tiles, size=968, tile=0, rowsize=48
	palette src=MugshotPhantom_Pal, size=32, dst=0

MugshotX: @ Graphic 26
	graphic LZ77|BPP4, src=MugshotX_Tiles, size=748, tile=0, rowsize=48
	palette src=MugshotX_Pal, size=32, dst=0

MugshotCopyX: @ Graphic 27
	graphic LZ77|BPP4, src=MugshotCopyX_Tiles, size=900, tile=0, rowsize=48
	palette src=MugshotCopyX_Pal, size=32, dst=0

MugshotMotherElf: @ Graphic 28
	graphic LZ77|BPP4, src=MugshotMotherElf_Tiles, size=1136, tile=0, rowsize=48
	palette src=MugshotMotherElf_Pal, size=32, dst=0

MugshotWeil: @ Graphic 29
	graphic LZ77|BPP4, src=MugshotWeil_Tiles, size=1164, tile=0, rowsize=48
	palette src=MugshotWeil_Pal, size=32, dst=0

MugshotOmegaWhite: @ Graphic 30
	graphic LZ77|BPP4, src=MugshotOmegaWhite_Tiles, size=1008, tile=0, rowsize=48
	palette src=MugshotOmegaWhite_Pal, size=32, dst=0

MugshotOmegaGold: @ Graphic 31
	graphic LZ77|BPP4, src=MugshotOmegaGold_Tiles, size=912, tile=0, rowsize=48
	palette src=MugshotOmegaGold_Pal, size=32, dst=0

MugshotCiel: @ Graphic 32
	graphic LZ77|BPP4, src=MugshotCiel_Tiles, size=936, tile=0, rowsize=48
	palette src=MugshotCiel_Pal, size=32, dst=0

MugshotCerveau: @ Graphic 33
	graphic LZ77|BPP4, src=MugshotCerveau_Tiles, size=936, tile=0, rowsize=48
	palette src=MugshotCerveau_Pal, size=32, dst=0

MugshotAlouette: @ Graphic 34
	graphic LZ77|BPP4, src=MugshotAlouette_Tiles, size=836, tile=0, rowsize=48
	palette src=MugshotAlouette_Pal, size=32, dst=0

MugshotAndrew: @ Graphic 35
	graphic LZ77|BPP4, src=MugshotAndrew_Tiles, size=1056, tile=0, rowsize=48
	palette src=MugshotAndrew_Pal, size=32, dst=0

MugshotHibou: @ Graphic 36
	graphic LZ77|BPP4, src=MugshotHibou_Tiles, size=944, tile=0, rowsize=48
	palette src=MugshotHibou_Pal, size=32, dst=0

MugshotRocinolle: @ Graphic 37
	graphic LZ77|BPP4, src=MugshotRocinolle_Tiles, size=876, tile=0, rowsize=48
	palette src=MugshotRocinolle_Pal, size=32, dst=0

MugshotPerroquiet: @ Graphic 38
	graphic LZ77|BPP4, src=MugshotPerroquiet_Tiles, size=912, tile=0, rowsize=48
	palette src=MugshotPerroquiet_Pal, size=32, dst=0

MugshotMenart: @ Graphic 39
	graphic LZ77|BPP4, src=MugshotMenart_Tiles, size=772, tile=0, rowsize=48
	palette src=MugshotMenart_Pal, size=32, dst=0

MugshotDoigt: @ Graphic 40
	graphic LZ77|BPP4, src=MugshotDoigt_Tiles, size=1024, tile=0, rowsize=48
	palette src=MugshotDoigt_Pal, size=32, dst=0

MugshotWeilMonitor: @ Graphic 41
	graphic LZ77|BPP4, src=MugshotWeilMonitor_Tiles, size=1112, tile=0, rowsize=48
	palette src=MugshotWeilMonitor_Pal, size=32, dst=0

MugshotAutruche: @ Graphic 42
	graphic LZ77|BPP4, src=MugshotAutruche_Tiles, size=900, tile=0, rowsize=48
	palette src=MugshotAutruche_Pal, size=32, dst=0

MugshotPic: @ Graphic 43
	graphic LZ77|BPP4, src=MugshotPic_Tiles, size=796, tile=0, rowsize=48
	palette src=MugshotPic_Pal, size=32, dst=0

MugshotHirondelle: @ Graphic 44
	graphic LZ77|BPP4, src=MugshotHirondelle_Tiles, size=772, tile=0, rowsize=48
	palette src=MugshotHirondelle_Pal, size=32, dst=0

MugshotFaucon: @ Graphic 45
	graphic LZ77|BPP4, src=MugshotFaucon_Tiles, size=856, tile=0, rowsize=48
	palette src=MugshotFaucon_Pal, size=32, dst=0

MugshotKiss: @ Graphic 46
	graphic LZ77|BPP4, src=MugshotKiss_Tiles, size=848, tile=0, rowsize=48
	palette src=MugshotKiss_Pal, size=32, dst=0

MugshotBrain: @ Graphic 47
	graphic LZ77|BPP4, src=MugshotBrain_Tiles, size=884, tile=0, rowsize=48
	palette src=MugshotBrain_Pal, size=32, dst=0

MugshotJoan: @ Graphic 48
	graphic LZ77|BPP4, src=MugshotJoan_Tiles, size=952, tile=0, rowsize=48
	palette src=MugshotJoan_Pal, size=32, dst=0

MugshotRouge: @ Graphic 49
	graphic LZ77|BPP4, src=MugshotRouge_Tiles, size=800, tile=0, rowsize=48
	palette src=MugshotRouge_Pal, size=32, dst=0

MugshotSoundOnly: @ Graphic 50
	graphic LZ77|BPP4, src=MugshotSoundOnly_Tiles, size=564, tile=0, rowsize=48
	palette src=MugshotSoundOnly_Pal, size=32, dst=0

MugshotCrea: @ Graphic 51
	graphic LZ77|BPP4, src=MugshotCrea_Tiles, size=1112, tile=0, rowsize=48
	palette src=MugshotCrea_Pal, size=32, dst=0

MugshotPrea: @ Graphic 52
	graphic LZ77|BPP4, src=MugshotPrea_Tiles, size=1136, tile=0, rowsize=48
	palette src=MugshotPrea_Pal, size=32, dst=0

MugshotSoundOnly2: @ Graphic 53
	graphic LZ77|BPP4, src=MugshotSoundOnly2_Tiles, size=648, tile=0, rowsize=48
	palette src=MugshotSoundOnly2_Pal, size=32, dst=0

MugshotColbor: @ Graphic 54
	graphic LZ77|BPP4, src=MugshotColbor_Tiles, size=820, tile=0, rowsize=48
	palette src=MugshotColbor_Pal, size=32, dst=0

MugshotCopyXArmor: @ Graphic 55
	graphic LZ77|BPP4, src=MugshotCopyXArmor_Tiles, size=860, tile=0, rowsize=48
	palette src=MugshotCopyXArmor_Pal, size=32, dst=0

MugshotCielBlur: @ Graphic 56
	graphic LZ77|BPP4, src=MugshotCielBlur_Tiles, size=920, tile=0, rowsize=48
	palette src=MugshotCielBlur_Pal, size=32, dst=0

gGraphics_MsgBox:: @ Gfx57
	graphic LZ77|BPP4, src=MsgBox_Tiles, size=868, tile=0, rowsize=48
gPalettes_MsgBox::
	palette src=MsgBox_Pal, size=32, dst=0

MsgBox1: @ Graphic 58
	graphic LZ77|BPP4, src=MsgBox1_Tiles, size=148, tile=0, rowsize=256
	palette src=MsgBox1_Pal, size=32, dst=0

MsgBox2: @ Graphic 59
	graphic LZ77|BPP4, src=MsgBox2_Tiles, size=204, tile=0, rowsize=256
	palette src=MsgBox2_Pal, size=32, dst=0

MsgBox3: @ Graphic 60
	graphic LZ77|BPP4, src=MsgBox3_Tiles, size=216, tile=0, rowsize=256
	palette src=MsgBox3_Pal, size=32, dst=0

MsgBox4: @ Graphic 61
	graphic LZ77|BPP4, src=MsgBox4_Tiles, size=228, tile=0, rowsize=256
	palette src=MsgBox4_Pal, size=32, dst=0

MsgBox5: @ Graphic 62
	graphic LZ77|BPP4, src=MsgBox5_Tiles, size=244, tile=0, rowsize=256
	palette src=MsgBox5_Pal, size=32, dst=0

MsgBox6: @ Graphic 63
	graphic LZ77|BPP4, src=MsgBox6_Tiles, size=268, tile=0, rowsize=256
	palette src=MsgBox6_Pal, size=32, dst=0

MsgBox7: @ Graphic 64
	graphic LZ77|BPP4, src=MsgBox7_Tiles, size=228, tile=0, rowsize=256
	palette src=MsgBox7_Pal, size=32, dst=0

MsgBox8: @ Graphic 65
	graphic LZ77|BPP4, src=MsgBox8_Tiles, size=220, tile=0, rowsize=256
	palette src=MsgBox8_Pal, size=32, dst=0

MsgBox0_Tiles: .incbin "graphics/dialog/msgbox/0.4bpp.lz"
MsgBox0_Pal: .incbin "graphics/dialog/msgbox/0.gbapal"

MugshotZero_Tiles: .incbin "graphics/dialog/mugshot/zero.4bpp.lz"
MugshotZero_Pal: .incbin "graphics/dialog/mugshot/zero.gbapal"

MugshotBlazin_Tiles: .incbin "graphics/dialog/mugshot/blazin.4bpp.lz"
MugshotBlazin_Pal: .incbin "graphics/dialog/mugshot/blazin.gbapal"

MugshotChildre_Tiles: .incbin "graphics/dialog/mugshot/childre.4bpp.lz"
MugshotChildre_Pal: .incbin "graphics/dialog/mugshot/childre.gbapal"

MugshotHellbat_Tiles: .incbin "graphics/dialog/mugshot/hellbat.4bpp.lz"
MugshotHellbat_Pal: .incbin "graphics/dialog/mugshot/hellbat.gbapal"

MugshotDeathtanz_Tiles: .incbin "graphics/dialog/mugshot/deathtanz.4bpp.lz"
MugshotDeathtanz_Pal: .incbin "graphics/dialog/mugshot/deathtanz.gbapal"

MugshotCubit_Tiles: .incbin "graphics/dialog/mugshot/cubit.4bpp.lz"
MugshotCubit_Pal: .incbin "graphics/dialog/mugshot/cubit.gbapal"

MugshotGlacierle_Tiles: .incbin "graphics/dialog/mugshot/glacierle.4bpp.lz"
MugshotGlacierle_Pal: .incbin "graphics/dialog/mugshot/glacierle.gbapal"

MugshotVolteel_Tiles: .incbin "graphics/dialog/mugshot/volteel.4bpp.lz"
MugshotVolteel_Pal: .incbin "graphics/dialog/mugshot/volteel.gbapal"

MugshotTretista_Tiles: .incbin "graphics/dialog/mugshot/tretista.4bpp.lz"
MugshotTretista_Pal: .incbin "graphics/dialog/mugshot/tretista.gbapal"

MugshotBlazinHuman_Tiles: .incbin "graphics/dialog/mugshot/blazin_human.4bpp.lz"
MugshotBlazinHuman_Pal: .incbin "graphics/dialog/mugshot/blazin_human.gbapal"

MugshotChildreHuman_Tiles: .incbin "graphics/dialog/mugshot/childre_human.4bpp.lz"
MugshotChildreHuman_Pal: .incbin "graphics/dialog/mugshot/childre_human.gbapal"

MugshotHellbatHuman_Tiles: .incbin "graphics/dialog/mugshot/hellbat_human.4bpp.lz"
MugshotHellbatHuman_Pal: .incbin "graphics/dialog/mugshot/hellbat_human.gbapal"

MugshotDeathtanzHuman_Tiles: .incbin "graphics/dialog/mugshot/deathtanz_human.4bpp.lz"
MugshotDeathtanzHuman_Pal: .incbin "graphics/dialog/mugshot/deathtanz_human.gbapal"

MugshotCubitHuman_Tiles: .incbin "graphics/dialog/mugshot/cubit_human.4bpp.lz"
MugshotCubitHuman_Pal: .incbin "graphics/dialog/mugshot/cubit_human.gbapal"

MugshotGlacierleHuman_Tiles: .incbin "graphics/dialog/mugshot/glacierle_human.4bpp.lz"
MugshotGlacierleHuman_Pal: .incbin "graphics/dialog/mugshot/glacierle_human.gbapal"

MugshotVolteelHuman_Tiles: .incbin "graphics/dialog/mugshot/volteel_human.4bpp.lz"
MugshotVolteelHuman_Pal: .incbin "graphics/dialog/mugshot/volteel_human.gbapal"

MugshotTretistaHuman_Tiles: .incbin "graphics/dialog/mugshot/tretista_human.4bpp.lz"
MugshotTretistaHuman_Pal: .incbin "graphics/dialog/mugshot/tretista_human.gbapal"

MugshotAnubis_Tiles: .incbin "graphics/dialog/mugshot/anubis.4bpp.lz"
MugshotAnubis_Pal: .incbin "graphics/dialog/mugshot/anubis.gbapal"

MugshotHanumachine_Tiles: .incbin "graphics/dialog/mugshot/hanumachine.4bpp.lz"
MugshotHanumachine_Pal: .incbin "graphics/dialog/mugshot/hanumachine.gbapal"

MugshotBlizzack_Tiles: .incbin "graphics/dialog/mugshot/blizzack.4bpp.lz"
MugshotBlizzack_Pal: .incbin "graphics/dialog/mugshot/blizzack.gbapal"

MugshotHarpuia_Tiles: .incbin "graphics/dialog/mugshot/harpuia.4bpp.lz"
MugshotHarpuia_Pal: .incbin "graphics/dialog/mugshot/harpuia.gbapal"

MugshotLeviathan_Tiles: .incbin "graphics/dialog/mugshot/leviathan.4bpp.lz"
MugshotLeviathan_Pal: .incbin "graphics/dialog/mugshot/leviathan.gbapal"

MugshotFefnir_Tiles: .incbin "graphics/dialog/mugshot/fefnir.4bpp.lz"
MugshotFefnir_Pal: .incbin "graphics/dialog/mugshot/fefnir.gbapal"

MugshotPhantom_Tiles: .incbin "graphics/dialog/mugshot/phantom.4bpp.lz"
MugshotPhantom_Pal: .incbin "graphics/dialog/mugshot/phantom.gbapal"

MugshotX_Tiles: .incbin "graphics/dialog/mugshot/x.4bpp.lz"
MugshotX_Pal: .incbin "graphics/dialog/mugshot/x.gbapal"

MugshotCopyX_Tiles: .incbin "graphics/dialog/mugshot/copy_x.4bpp.lz"
MugshotCopyX_Pal: .incbin "graphics/dialog/mugshot/copy_x.gbapal"

MugshotMotherElf_Tiles: .incbin "graphics/dialog/mugshot/mother_elf.4bpp.lz"
MugshotMotherElf_Pal: .incbin "graphics/dialog/mugshot/mother_elf.gbapal"

MugshotWeil_Tiles: .incbin "graphics/dialog/mugshot/weil.4bpp.lz"
MugshotWeil_Pal: .incbin "graphics/dialog/mugshot/weil.gbapal"

MugshotOmegaWhite_Tiles: .incbin "graphics/dialog/mugshot/omega_white.4bpp.lz"
MugshotOmegaWhite_Pal: .incbin "graphics/dialog/mugshot/omega_white.gbapal"

MugshotOmegaGold_Tiles: .incbin "graphics/dialog/mugshot/omega_gold.4bpp.lz"
MugshotOmegaGold_Pal: .incbin "graphics/dialog/mugshot/omega_gold.gbapal"

MugshotCiel_Tiles: .incbin "graphics/dialog/mugshot/ciel.4bpp.lz"
MugshotCiel_Pal: .incbin "graphics/dialog/mugshot/ciel.gbapal"

MugshotCerveau_Tiles: .incbin "graphics/dialog/mugshot/cerveau.4bpp.lz"
MugshotCerveau_Pal: .incbin "graphics/dialog/mugshot/cerveau.gbapal"

MugshotAlouette_Tiles: .incbin "graphics/dialog/mugshot/alouette.4bpp.lz"
MugshotAlouette_Pal: .incbin "graphics/dialog/mugshot/alouette.gbapal"

MugshotAndrew_Tiles: .incbin "graphics/dialog/mugshot/andrew.4bpp.lz"
MugshotAndrew_Pal: .incbin "graphics/dialog/mugshot/andrew.gbapal"

MugshotHibou_Tiles: .incbin "graphics/dialog/mugshot/hibou.4bpp.lz"
MugshotHibou_Pal: .incbin "graphics/dialog/mugshot/hibou.gbapal"

MugshotRocinolle_Tiles: .incbin "graphics/dialog/mugshot/rocinolle.4bpp.lz"
MugshotRocinolle_Pal: .incbin "graphics/dialog/mugshot/rocinolle.gbapal"

MugshotPerroquiet_Tiles: .incbin "graphics/dialog/mugshot/perroquiet.4bpp.lz"
MugshotPerroquiet_Pal: .incbin "graphics/dialog/mugshot/perroquiet.gbapal"

MugshotMenart_Tiles: .incbin "graphics/dialog/mugshot/menart.4bpp.lz"
MugshotMenart_Pal: .incbin "graphics/dialog/mugshot/menart.gbapal"

MugshotDoigt_Tiles: .incbin "graphics/dialog/mugshot/doigt.4bpp.lz"
MugshotDoigt_Pal: .incbin "graphics/dialog/mugshot/doigt.gbapal"

MugshotWeilMonitor_Tiles: .incbin "graphics/dialog/mugshot/weil_monitor.4bpp.lz"
MugshotWeilMonitor_Pal: .incbin "graphics/dialog/mugshot/weil_monitor.gbapal"

MugshotAutruche_Tiles: .incbin "graphics/dialog/mugshot/autruche.4bpp.lz"
MugshotAutruche_Pal: .incbin "graphics/dialog/mugshot/autruche.gbapal"

MugshotPic_Tiles: .incbin "graphics/dialog/mugshot/pic.4bpp.lz"
MugshotPic_Pal: .incbin "graphics/dialog/mugshot/pic.gbapal"

MugshotHirondelle_Tiles: .incbin "graphics/dialog/mugshot/hirondelle.4bpp.lz"
MugshotHirondelle_Pal: .incbin "graphics/dialog/mugshot/hirondelle.gbapal"

MugshotFaucon_Tiles: .incbin "graphics/dialog/mugshot/faucon.4bpp.lz"
MugshotFaucon_Pal: .incbin "graphics/dialog/mugshot/faucon.gbapal"

MugshotKiss_Tiles: .incbin "graphics/dialog/mugshot/kiss.4bpp.lz"
MugshotKiss_Pal: .incbin "graphics/dialog/mugshot/kiss.gbapal"

MugshotBrain_Tiles: .incbin "graphics/dialog/mugshot/brain.4bpp.lz"
MugshotBrain_Pal: .incbin "graphics/dialog/mugshot/brain.gbapal"

MugshotJoan_Tiles: .incbin "graphics/dialog/mugshot/joan.4bpp.lz"
MugshotJoan_Pal: .incbin "graphics/dialog/mugshot/joan.gbapal"

MugshotRouge_Tiles: .incbin "graphics/dialog/mugshot/rouge.4bpp.lz"
MugshotRouge_Pal: .incbin "graphics/dialog/mugshot/rouge.gbapal"

MugshotSoundOnly_Tiles: .incbin "graphics/dialog/mugshot/sound_only.4bpp.lz"
MugshotSoundOnly_Pal: .incbin "graphics/dialog/mugshot/sound_only.gbapal"

MugshotCrea_Tiles: .incbin "graphics/dialog/mugshot/crea.4bpp.lz"
MugshotCrea_Pal: .incbin "graphics/dialog/mugshot/crea.gbapal"

MugshotPrea_Tiles: .incbin "graphics/dialog/mugshot/prea.4bpp.lz"
MugshotPrea_Pal: .incbin "graphics/dialog/mugshot/prea.gbapal"

MugshotSoundOnly2_Tiles: .incbin "graphics/dialog/mugshot/sound_only2.4bpp.lz"
MugshotSoundOnly2_Pal: .incbin "graphics/dialog/mugshot/sound_only2.gbapal"

MugshotColbor_Tiles: .incbin "graphics/dialog/mugshot/colbor.4bpp.lz"
MugshotColbor_Pal: .incbin "graphics/dialog/mugshot/colbor.gbapal"

MugshotCopyXArmor_Tiles: .incbin "graphics/dialog/mugshot/copy_x_armor.4bpp.lz"
MugshotCopyXArmor_Pal: .incbin "graphics/dialog/mugshot/copy_x_armor.gbapal"

MugshotCielBlur_Tiles: .incbin "graphics/dialog/mugshot/ciel_blur.4bpp.lz"
MugshotCielBlur_Pal: .incbin "graphics/dialog/mugshot/ciel_blur.gbapal"

MsgBox_Tiles: .incbin "graphics/dialog/mugshot/omega_zero.4bpp.lz"
MsgBox_Pal: .incbin "graphics/dialog/mugshot/omega_zero.gbapal"

MsgBox1_Tiles: .incbin "graphics/dialog/msgbox/1.4bpp.lz"
MsgBox1_Pal: .incbin "graphics/dialog/msgbox/1.gbapal"

MsgBox2_Tiles: .incbin "graphics/dialog/msgbox/2.4bpp.lz"
MsgBox2_Pal: .incbin "graphics/dialog/msgbox/2.gbapal"

MsgBox3_Tiles: .incbin "graphics/dialog/msgbox/3.4bpp.lz"
MsgBox3_Pal: .incbin "graphics/dialog/msgbox/3.gbapal"

MsgBox4_Tiles: .incbin "graphics/dialog/msgbox/4.4bpp.lz"
MsgBox4_Pal: .incbin "graphics/dialog/msgbox/4.gbapal"

MsgBox5_Tiles: .incbin "graphics/dialog/msgbox/5.4bpp.lz"
MsgBox5_Pal: .incbin "graphics/dialog/msgbox/5.gbapal"

MsgBox6_Tiles: .incbin "graphics/dialog/msgbox/6.4bpp.lz"
MsgBox6_Pal: .incbin "graphics/dialog/msgbox/6.gbapal"

MsgBox7_Tiles: .incbin "graphics/dialog/msgbox/7.4bpp.lz"
MsgBox7_Pal: .incbin "graphics/dialog/msgbox/7.gbapal"

MsgBox8_Tiles: .incbin "graphics/dialog/msgbox/8.4bpp.lz"
MsgBox8_Pal: .incbin "graphics/dialog/msgbox/8.gbapal"
