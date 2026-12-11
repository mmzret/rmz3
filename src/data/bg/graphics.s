  .include "asm/macros.inc"

.section .rodata
.balign 4, 0

@ preproc を使う
gBgGraphics::

gGraphic_Capcom:: @ Gfx0
	graphic LZ77|BPP4, src=Capcom_Tiles, size=2400, tile=0, rowsize=256
gPalette_Capcom::
	palette src=Capcom_Pal, size=32, dst=2

gGraphic_Inti:: @ Gfx1
	graphic LZ77|BPP4, src=Inti_Tiles, size=1260, tile=0, rowsize=256
gPalette_Inti::
	palette src=Inti_Pal, size=32, dst=2

gGraphic_TitleScreen:: @ Gfx2
	graphic LZ77|BPP8, src=TitleScreen_Tiles, size=9456, tile=256, rowsize=256
gPalette_TitleScreen::
	palette src=TitleScreen_Pal, size=256, dst=6

gGraphic_TitleZero:: @ Gfx3
	graphic LZ77|BPP4, src=TitleZero_Tiles, size=11468, tile=0, rowsize=256
gPalette_TitleZero::
	palette src=TitleZero_Pal, size=64, dst=14

gGraphic_TitleCiel:: @ Gfx4
	graphic LZ77|BPP4, src=TitleCiel_Tiles, size=8260, tile=0, rowsize=256
gPalette_TitleCiel::
	palette src=TitleCiel_Pal, size=64, dst=14

Dummy5: @ Gfx5
	graphic src=HUD_Tiles, size=0, tile=0, rowsize=0
	palette src=HUD_Tiles, size=0, dst=14

Dummy6: @ Gfx6
	graphic src=HUD_Tiles, size=0, tile=0, rowsize=0
	palette src=HUD_Tiles, size=0, dst=2

Dummy7: @ Gfx7
	graphic src=HUD_Tiles, size=0, tile=0, rowsize=0
	palette src=HUD_Tiles, size=0, dst=2

Dummy8: @ Gfx8
	graphic LZ77, src=HUD_Tiles, size=0, tile=256, rowsize=0
	palette src=HUD_Tiles, size=0, dst=6

Dummy9: @ Gfx9
	graphic src=HUD_Tiles, size=0, tile=0, rowsize=0
	palette src=HUD_Tiles, size=0, dst=0

gGraphic_HUD:: @ Gfx10
	graphic BPP4, src=HUD_Tiles, size=6080, tile=512, rowsize=256
gPalette_HUD::
	palette src=HUD_Pal, size=32, dst=1

gGraphic_MissionStart:: @ Gfx11
	graphic BPP4, src=MissionStart_Tiles, size=1856, tile=512, rowsize=256
gPalette_MissionStart::
	palette src=MissionStart_Pal, size=32, dst=1

gGraphic_MissionFailed:: @ Gfx12
	graphic LZ77|BPP4, src=MissionFailed_Tiles, size=804, tile=512, rowsize=256
gPalette_MissionFailed::
	palette src=MissionFailed_Pal, size=32, dst=1

Unk13: @ Gfx13
	graphic BPP4, src=Unk13_Tiles, size=2368, tile=512, rowsize=256
	palette src=Unk13_Pal, size=32, dst=1

Unk14: @ Gfx14
	graphic BPP4, src=Unk14_Tiles, size=832, tile=512, rowsize=256
	palette src=Unk14_Pal, size=32, dst=1

StageClear: @ Gfx15
	graphic LZ77|BPP4, src=StageClear_Tiles, size=1408, tile=512, rowsize=256
	palette src=StageClear_Pal, size=32, dst=1

GameOver: @ Gfx16
	graphic LZ77|BPP4, src=GameOver_Tiles, size=1564, tile=512, rowsize=256
	palette src=GameOver_Pal, size=32, dst=1

gGraphic_Unk17:: @ Gfx17
	graphic BPP4, src=Unk17_Tiles, size=1344, tile=896, rowsize=168
gPalette_Unk17::
	palette src=Unk17_Pal, size=32, dst=1

gGraphic_LogoDemo:: @ Gfx18
	graphic BPP4, src=LogoDemo_Tiles, size=1152, tile=512, rowsize=256
gPalette_LogoDemo::
	palette src=LogoDemo_Pal, size=32, dst=1

Dummy19: @ Gfx19
	graphic src=MainMenu_Tiles, size=0, tile=0, rowsize=0
	palette src=MainMenu_Tiles, size=0, dst=0

MainMenu: @ Gfx20
	graphic LZ77|BPP4, src=MainMenu_Tiles, size=7072, tile=0, rowsize=256
	palette src=MainMenu_Pal, size=224, dst=2

gGraphic_ExSkillMenu:: @ Gfx21
	graphic LZ77|BPP4, src=ExSkillMenu_Tiles, size=2616, tile=512, rowsize=256
gPalette_ExSkillMenu::
	palette src=ExSkillMenu_Pal, size=96, dst=9

gGraphic_MiscMenu:: @ Gfx22
	graphic LZ77|BPP4, src=MiscMenu_Tiles, size=6740, tile=0, rowsize=256
gPalette_MiscMenu::
	palette src=MiscMenu_Pal, size=224, dst=2

gGraphic_ElfMenu:: @ Gfx23
	graphic LZ77|BPP4, src=ElfMenu_Tiles, size=3140, tile=512, rowsize=256
gPalette_ElfMenu::
	palette src=ElfMenu_Pal, size=160, dst=9

gGraphic_Zero3D:: @ Gfx24
	graphic LZ77|BPP4, src=Zero3D0_Tiles, size=720, tile=384, rowsize=256
	palette src=Zero3D0_Pal, size=32, dst=7

Zero3D1: @ Gfx25
	graphic LZ77|BPP4, src=Zero3D1_Tiles, size=688, tile=384, rowsize=256
	palette src=Zero3D1_Pal, size=32, dst=7

Zero3D2: @ Gfx26
	graphic LZ77|BPP4, src=Zero3D2_Tiles, size=660, tile=384, rowsize=256
	palette src=Zero3D2_Pal, size=32, dst=7

Zero3D3: @ Gfx27
	graphic LZ77|BPP4, src=Zero3D3_Tiles, size=588, tile=384, rowsize=256
	palette src=Zero3D3_Pal, size=32, dst=7

Zero3D4: @ Gfx28
	graphic LZ77|BPP4, src=Zero3D4_Tiles, size=536, tile=384, rowsize=256
	palette src=Zero3D4_Pal, size=32, dst=7

Zero3D5: @ Gfx29
	graphic LZ77|BPP4, src=Zero3D5_Tiles, size=592, tile=384, rowsize=256
	palette src=Zero3D5_Pal, size=32, dst=7

Zero3D6: @ Gfx30
	graphic LZ77|BPP4, src=Zero3D6_Tiles, size=608, tile=384, rowsize=256
	palette src=Zero3D6_Pal, size=32, dst=7

Zero3D7: @ Gfx31
	graphic LZ77|BPP4, src=Zero3D7_Tiles, size=624, tile=384, rowsize=256
	palette src=Zero3D7_Pal, size=32, dst=7

Zero3D8: @ Gfx32
	graphic LZ77|BPP4, src=Zero3D8_Tiles, size=636, tile=384, rowsize=256
	palette src=Zero3D8_Pal, size=32, dst=7

gGraphics_ElfCat:: @ Gfx33
	graphic MAP2D|BPP4, src=ElfCatNurse_Tiles, size=576, tile=576, rowsize=288
gPalettes_ElfCat::
	palette src=ElfCatNurse_Pal, size=32, dst=13

ElfCatAnimal: @ Gfx34
	graphic MAP2D|BPP4, src=ElfCatAnimal_Tiles, size=576, tile=576, rowsize=288
	palette src=ElfCatAnimal_Pal, size=32, dst=13

ElfCatHacker: @ Gfx35
	graphic MAP2D|BPP4, src=ElfCatHacker_Tiles, size=576, tile=576, rowsize=288
	palette src=ElfCatHacker_Pal, size=32, dst=13

SecretDickBlue: @ Gfx36
	graphic MAP2D|BPP4, src=SecretDickBlue_Tiles, size=256, tile=235, rowsize=128
	palette src=SecretDickBlue_Pal, size=32, dst=8

SecretDickRed: @ Gfx37
	graphic MAP2D|BPP4, src=SecretDickRed_Tiles, size=256, tile=235, rowsize=128
	palette src=SecretDickRed_Pal, size=32, dst=8

Dummy38: @ Gfx38
	graphic src=ElfCatNone_Tiles, size=0, tile=0, rowsize=0
	palette src=ElfCatNone_Tiles, size=0, dst=0

gGraphic_Unk39:: @ Gfx39
	graphic MAP2D|BPP4, src=ElfCatNone_Tiles, size=576, tile=576, rowsize=288
gPalette_Unk39::
	palette src=ElfCatNone_Pal, size=32, dst=13

gGraphics_CyberElfTab:: @ Gfx40
	graphic MAP2D|BPP4, src=ElfTabNurse_Tiles, size=512, tile=672, rowsize=256
gPalettes_CyberElfTab::
	palette src=ElfTabNurse_Pal, size=32, dst=11

ElfTabAnimal: @ Gfx41
	graphic MAP2D|BPP4, src=ElfTabAnimal_Tiles, size=512, tile=672, rowsize=256
	palette src=ElfTabAnimal_Pal, size=32, dst=11

ElfTabHacker: @ Gfx42
	graphic MAP2D|BPP4, src=ElfTabHacker_Tiles, size=512, tile=672, rowsize=256
	palette src=ElfTabHacker_Pal, size=32, dst=11

gGraphic_CodeName:: @ Gfx43
	graphic LZ77|BPP4, src=CodeName_Tiles, size=2540, tile=768, rowsize=256
gPalette_CodeName::
	palette src=CodeName_Pal, size=32, dst=15

@ Gfx44..101 はタイルマップだけで使う番号 (ステージのタイルセットで描く背景など) なので, グラフィックは中身がない
Dummy44: @ Gfx44
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy45: @ Gfx45
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy46: @ Gfx46
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy47: @ Gfx47
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy48: @ Gfx48
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy49: @ Gfx49
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy50: @ Gfx50
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy51: @ Gfx51
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy52: @ Gfx52
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy53: @ Gfx53
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy54: @ Gfx54
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy55: @ Gfx55
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy56: @ Gfx56
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy57: @ Gfx57
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy58: @ Gfx58
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy59: @ Gfx59
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy60: @ Gfx60
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy61: @ Gfx61
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy62: @ Gfx62
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy63: @ Gfx63
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy64: @ Gfx64
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy65: @ Gfx65
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy66: @ Gfx66
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy67: @ Gfx67
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy68: @ Gfx68
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy69: @ Gfx69
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy70: @ Gfx70
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy71: @ Gfx71
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy72: @ Gfx72
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy73: @ Gfx73
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy74: @ Gfx74
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy75: @ Gfx75
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy76: @ Gfx76
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy77: @ Gfx77
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy78: @ Gfx78
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy79: @ Gfx79
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy80: @ Gfx80
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy81: @ Gfx81
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy82: @ Gfx82
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy83: @ Gfx83
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy84: @ Gfx84
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy85: @ Gfx85
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy86: @ Gfx86
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy87: @ Gfx87
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy88: @ Gfx88
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy89: @ Gfx89
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy90: @ Gfx90
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy91: @ Gfx91
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy92: @ Gfx92
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy93: @ Gfx93
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy94: @ Gfx94
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy95: @ Gfx95
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy96: @ Gfx96
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy97: @ Gfx97
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy98: @ Gfx98
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy99: @ Gfx99
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy100: @ Gfx100
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

Dummy101: @ Gfx101
	graphic src=GameOverString_Tiles, size=0, tile=0, rowsize=0
	palette src=GameOverString_Tiles, size=0, dst=0

gGraphic_GameOverString:: @ Gfx102
	graphic LZ77|BPP4, src=GameOverString_Tiles, size=1404, tile=0, rowsize=256
gPalette_GameOverString::
	palette src=GameOverString_Pal, size=64, dst=9

Dummy103: @ Gfx103
	graphic src=Recap_Tiles, size=0, tile=0, rowsize=0
	palette src=Recap_Tiles, size=0, dst=9

Dummy104: @ Gfx104
	graphic src=Recap_Tiles, size=0, tile=0, rowsize=0
	palette src=Recap_Tiles, size=0, dst=0

Dummy105: @ Gfx105
	graphic src=Recap_Tiles, size=0, tile=0, rowsize=0
	palette src=Recap_Tiles, size=0, dst=0

Dummy106: @ Gfx106
	graphic src=Recap_Tiles, size=0, tile=0, rowsize=0
	palette src=Recap_Tiles, size=0, dst=0

Dummy107: @ Gfx107
	graphic src=Recap_Tiles, size=0, tile=0, rowsize=0
	palette src=Recap_Tiles, size=0, dst=0

Dummy108: @ Gfx108
	graphic src=Recap_Tiles, size=0, tile=0, rowsize=0
	palette src=Recap_Tiles, size=0, dst=0

Dummy109: @ Gfx109
	graphic src=Recap_Tiles, size=0, tile=0, rowsize=0
	palette src=Recap_Tiles, size=0, dst=0

Dummy110: @ Gfx110
	graphic src=Recap_Tiles, size=0, tile=0, rowsize=0
	palette src=Recap_Tiles, size=0, dst=0

Dummy111: @ Gfx111
	graphic src=Recap_Tiles, size=0, tile=0, rowsize=0
	palette src=Recap_Tiles, size=0, dst=0

Recap: @ Gfx112
	graphic LZ77|BPP4, src=Recap_Tiles, size=16216, tile=0, rowsize=256
	palette src=Recap_Pal, size=32, dst=2

gGraphic_CsOmegaShip:: @ Gfx113
	graphic LZ77|BPP8, src=CsOmegaShip_Tiles, size=24700, tile=0, rowsize=256
gPalette_CsOmegaShip::
	palette src=CsOmegaShip_Pal, size=224, dst=2

CsDarkElf: @ Gfx114
	graphic LZ77|BPP4, src=CsDarkElf_Tiles, size=7596, tile=0, rowsize=256
	palette src=CsDarkElf_Pal, size=32, dst=2

CsOmegaCall: @ Gfx115
	graphic LZ77|BPP8, src=CsOmegaCall_Tiles, size=18844, tile=0, rowsize=256
	palette src=CsOmegaCall_Pal, size=224, dst=2

CsOmegaWhite: @ Gfx116
	graphic LZ77|BPP8, src=CsOmegaWhite_Tiles, size=27280, tile=0, rowsize=256
	palette src=CsOmegaWhite_Pal, size=224, dst=2

CsWeilAppear: @ Gfx117
	graphic LZ77|BPP8, src=CsWeilAppear_Tiles, size=16324, tile=0, rowsize=256
	palette src=CsWeilAppear_Pal, size=224, dst=2

CsHarpuiaWeil: @ Gfx118
	graphic LZ77|BPP8, src=CsHarpuiaWeil_Tiles, size=16140, tile=0, rowsize=256
	palette src=CsHarpuiaWeil_Pal, size=224, dst=2

CsCopyXBroadcast: @ Gfx119
	graphic LZ77|BPP8, src=CsCopyXBroadcast_Tiles, size=17416, tile=0, rowsize=256
	palette src=CsCopyXBroadcast_Pal, size=224, dst=2

CsWeilSpeech: @ Gfx120
	graphic LZ77|BPP8, src=CsWeilSpeech_Tiles, size=10884, tile=0, rowsize=256
	palette src=CsWeilSpeech_Pal, size=224, dst=2

CsBrainControl: @ Gfx121
	graphic LZ77|BPP8, src=CsBrainControl_Tiles, size=31544, tile=0, rowsize=256
	palette src=CsBrainControl_Pal, size=224, dst=2

CsElfWars: @ Gfx122
	graphic LZ77|BPP8, src=CsElfWars_Tiles, size=18080, tile=0, rowsize=256
	palette src=CsElfWars_Pal, size=224, dst=2

CsWeilMonitor: @ Gfx123
	graphic LZ77|BPP8, src=CsWeilMonitor_Tiles, size=22744, tile=0, rowsize=256
	palette src=CsWeilMonitor_Pal, size=224, dst=2

CsFlashback: @ Gfx124
	graphic LZ77|BPP4, src=CsFlashback_Tiles, size=9276, tile=0, rowsize=256
	palette src=CsFlashback_Pal, size=32, dst=2

CsOmegaZero: @ Gfx125
	graphic LZ77|BPP8, src=CsOmegaZero_Tiles, size=15380, tile=0, rowsize=256
	palette src=CsOmegaZero_Pal, size=224, dst=2

CsOmegaArmorBreak: @ Gfx126
	graphic LZ77|BPP4, src=CsOmegaArmorBreak_Tiles, size=9664, tile=64, rowsize=256
	palette src=CsOmegaArmorBreak_Pal, size=32, dst=10

CsEnding: @ Gfx127
	graphic LZ77|BPP8, src=CsEnding_Tiles, size=15720, tile=0, rowsize=256
	palette src=CsEnding_Pal, size=224, dst=2

gGraphic_MinigameCiel:: @ Gfx128
	graphic LZ77|BPP4, src=MinigameCiel_Tiles, size=2500, tile=0, rowsize=256
gPalette_MinigameCiel::
	palette src=MinigameCiel_Pal, size=96, dst=2

gGraphic_OpeningAnim0:: @ Gfx129
	graphic LZ77, src=OpeningAnim1_Tiles, size=0, tile=0, rowsize=0
	palette src=OpeningAnim1_Tiles, size=0, dst=2

gGraphic_OpeningAnim1:: @ Gfx130
	graphic LZ77|BPP4, src=OpeningAnim1_Tiles, size=12252, tile=0, rowsize=256
gPalette_OpeningAnim1::
	palette src=OpeningAnim1_Pal, size=32, dst=2

gGraphic_OpeningAnim2:: @ Gfx131
	graphic LZ77|NO_PAL|BPP4, src=OpeningAnim2_Tiles, size=12184, tile=512, rowsize=256
gPalette_OpeningAnim2::
	palette src=GraphicDataEnd, size=0, dst=9

Dummy132: @ Gfx132
	graphic LZ77, src=GraphicDataEnd, size=0, tile=0, rowsize=0
	palette src=GraphicDataEnd, size=0, dst=2

Dummy133: @ Gfx133
	graphic LZ77, src=GraphicDataEnd, size=0, tile=0, rowsize=0
	palette src=GraphicDataEnd, size=0, dst=2

gGraphicData::
Capcom_Tiles: .incbin "graphics/bg/capcom.4bpp.lz"
Capcom_Pal: .incbin "graphics/bg/capcom.gbapal"

Inti_Tiles: .incbin "graphics/bg/inti.4bpp.lz"
Inti_Pal: .incbin "graphics/bg/inti.gbapal"

TitleScreen_Tiles: .incbin "graphics/bg/8bpp/title_screen.8bpp.lz"
TitleScreen_Pal: .incbin "graphics/bg/8bpp/title_screen.gbapal"

TitleZero_Tiles: .incbin "graphics/bg/title_zero.4bpp.lz"
TitleZero_Pal: .incbin "graphics/bg/title_zero.gbapal"

TitleCiel_Tiles: .incbin "graphics/bg/title_ciel.4bpp.lz"
TitleCiel_Pal: .incbin "graphics/bg/title_ciel.gbapal"

HUD_Tiles: .incbin "graphics/bg/hp_gauge.4bpp"
HUD_Pal: .incbin "graphics/bg/hp_gauge.gbapal"

MissionStart_Tiles: .incbin "graphics/bg/mission_start.4bpp"
MissionStart_Pal: .incbin "graphics/bg/mission_start.gbapal"

MissionFailed_Tiles: .incbin "graphics/bg/mission_failed.4bpp.lz"
MissionFailed_Pal: .incbin "graphics/bg/mission_failed.gbapal"

Unk13_Tiles: .incbin "graphics/bg/gfx_08547384.4bpp"
Unk13_Pal: .incbin "graphics/bg/gfx_08547384.gbapal"

Unk14_Tiles: .incbin "graphics/bg/gfx_08547398.4bpp"
Unk14_Pal: .incbin "graphics/bg/gfx_08547398.gbapal"

StageClear_Tiles: .incbin "graphics/bg/stage_clear.4bpp.lz"
StageClear_Pal: .incbin "graphics/bg/stage_clear.gbapal"

GameOver_Tiles: .incbin "graphics/bg/game_over.4bpp.lz"
GameOver_Pal: .incbin "graphics/bg/game_over.gbapal"

Unk17_Tiles: .incbin "graphics/bg/gfx_085473d4.4bpp"
Unk17_Pal: .incbin "graphics/bg/gfx_085473d4.gbapal"

LogoDemo_Tiles: .incbin "graphics/bg/title_logo.4bpp"
LogoDemo_Pal: .incbin "graphics/bg/title_logo.gbapal"

MainMenu_Tiles: .incbin "graphics/bg/menu_main.4bpp.lz"
MainMenu_Pal: .incbin "graphics/bg/menu_main.gbapal"

ExSkillMenu_Tiles: .incbin "graphics/bg/menu_exskill.4bpp.lz"
ExSkillMenu_Pal: .incbin "graphics/bg/menu_exskill.gbapal"

MiscMenu_Tiles: .incbin "graphics/bg/menu_others.4bpp.lz"
MiscMenu_Pal: .incbin "graphics/bg/menu_others.gbapal"

ElfMenu_Tiles: .incbin "graphics/bg/menu_elf.4bpp.lz"
ElfMenu_Pal: .incbin "graphics/bg/menu_elf.gbapal"

Zero3D0_Tiles: .incbin "graphics/bg/zero_3d/0.4bpp.lz"
Zero3D0_Pal: .incbin "graphics/bg/zero_3d/0.gbapal"

Zero3D1_Tiles: .incbin "graphics/bg/zero_3d/1.4bpp.lz"
Zero3D1_Pal: .incbin "graphics/bg/zero_3d/1.gbapal"

Zero3D2_Tiles: .incbin "graphics/bg/zero_3d/2.4bpp.lz"
Zero3D2_Pal: .incbin "graphics/bg/zero_3d/2.gbapal"

Zero3D3_Tiles: .incbin "graphics/bg/zero_3d/3.4bpp.lz"
Zero3D3_Pal: .incbin "graphics/bg/zero_3d/3.gbapal"

Zero3D4_Tiles: .incbin "graphics/bg/zero_3d/4.4bpp.lz"
Zero3D4_Pal: .incbin "graphics/bg/zero_3d/4.gbapal"

Zero3D5_Tiles: .incbin "graphics/bg/zero_3d/5.4bpp.lz"
Zero3D5_Pal: .incbin "graphics/bg/zero_3d/5.gbapal"

Zero3D6_Tiles: .incbin "graphics/bg/zero_3d/6.4bpp.lz"
Zero3D6_Pal: .incbin "graphics/bg/zero_3d/6.gbapal"

Zero3D7_Tiles: .incbin "graphics/bg/zero_3d/7.4bpp.lz"
Zero3D7_Pal: .incbin "graphics/bg/zero_3d/7.gbapal"

Zero3D8_Tiles: .incbin "graphics/bg/zero_3d/8.4bpp.lz"
Zero3D8_Pal: .incbin "graphics/bg/zero_3d/8.gbapal"

ElfCatNurse_Tiles: .incbin "graphics/bg/str_nurse_elf.4bpp"
ElfCatNurse_Pal: .incbin "graphics/bg/str_nurse_elf.gbapal"

ElfCatAnimal_Tiles: .incbin "graphics/bg/str_animal_elf.4bpp"
ElfCatAnimal_Pal: .incbin "graphics/bg/str_animal_elf.gbapal"

ElfCatHacker_Tiles: .incbin "graphics/bg/str_hacker_elf.4bpp"
ElfCatHacker_Pal: .incbin "graphics/bg/str_hacker_elf.gbapal"

SecretDickBlue_Tiles: .incbin "graphics/bg/secret_dick_blue.4bpp"
SecretDickBlue_Pal: .incbin "graphics/bg/secret_dick_blue.gbapal"

SecretDickRed_Tiles: .incbin "graphics/bg/secret_dick_red.4bpp"
SecretDickRed_Pal: .incbin "graphics/bg/secret_dick_red.gbapal"

ElfCatNone_Tiles: .incbin "graphics/bg/str_none_elf.4bpp"
ElfCatNone_Pal: .incbin "graphics/bg/str_none_elf.gbapal"

ElfTabNurse_Tiles: .incbin "graphics/bg/elftab/nurse.4bpp"
ElfTabNurse_Pal: .incbin "graphics/bg/elftab/nurse.gbapal"

ElfTabAnimal_Tiles: .incbin "graphics/bg/elftab/animal.4bpp"
ElfTabAnimal_Pal: .incbin "graphics/bg/elftab/animal.gbapal"

ElfTabHacker_Tiles: .incbin "graphics/bg/elftab/hacker.4bpp"
ElfTabHacker_Pal: .incbin "graphics/bg/elftab/hacker.gbapal"

CodeName_Tiles: .incbin "graphics/bg/codename.4bpp.lz"
CodeName_Pal: .incbin "graphics/bg/codename.gbapal"

GameOverString_Tiles: .incbin "graphics/bg/game_over_screen.4bpp.lz"
GameOverString_Pal: .incbin "graphics/bg/game_over_screen.gbapal"

Recap_Tiles: .incbin "graphics/bg/cutscene_recap.4bpp.lz"
Recap_Pal: .incbin "graphics/bg/cutscene_recap.gbapal"

CsOmegaShip_Tiles: .incbin "graphics/bg/8bpp/cutscene_omegaship.8bpp.lz"
CsOmegaShip_Pal: .incbin "graphics/bg/8bpp/cutscene_omegaship.gbapal"

CsDarkElf_Tiles: .incbin "graphics/bg/cutscene_darkelf.4bpp.lz"
CsDarkElf_Pal: .incbin "graphics/bg/cutscene_darkelf.gbapal"

CsOmegaCall_Tiles: .incbin "graphics/bg/8bpp/cutscene_comeon_zero.8bpp.lz"
CsOmegaCall_Pal: .incbin "graphics/bg/8bpp/cutscene_comeon_zero.gbapal"

CsOmegaWhite_Tiles: .incbin "graphics/bg/8bpp/cutscene_omega_white.8bpp.lz"
CsOmegaWhite_Pal: .incbin "graphics/bg/8bpp/cutscene_omega_white.gbapal"

CsWeilAppear_Tiles: .incbin "graphics/bg/8bpp/cutscene_weil_appear.8bpp.lz"
CsWeilAppear_Pal: .incbin "graphics/bg/8bpp/cutscene_weil_appear.gbapal"

CsHarpuiaWeil_Tiles: .incbin "graphics/bg/8bpp/cutscene_harpuia_weil.8bpp.lz"
CsHarpuiaWeil_Pal: .incbin "graphics/bg/8bpp/cutscene_harpuia_weil.gbapal"

CsCopyXBroadcast_Tiles: .incbin "graphics/bg/8bpp/cutscene_copyx_broadcast.8bpp.lz"
CsCopyXBroadcast_Pal: .incbin "graphics/bg/8bpp/cutscene_copyx_broadcast.gbapal"

CsWeilSpeech_Tiles: .incbin "graphics/bg/8bpp/cutscene_weil_speech.8bpp.lz"
CsWeilSpeech_Pal: .incbin "graphics/bg/8bpp/cutscene_weil_speech.gbapal"

CsBrainControl_Tiles: .incbin "graphics/bg/8bpp/cutscene_brain_control.8bpp.lz"
CsBrainControl_Pal: .incbin "graphics/bg/8bpp/cutscene_brain_control.gbapal"

CsElfWars_Tiles: .incbin "graphics/bg/8bpp/cutscene_elf_wars.8bpp.lz"
CsElfWars_Pal: .incbin "graphics/bg/8bpp/cutscene_elf_wars.gbapal"

CsWeilMonitor_Tiles: .incbin "graphics/bg/8bpp/cutscene_weil_monitor.8bpp.lz"
CsWeilMonitor_Pal: .incbin "graphics/bg/8bpp/cutscene_weil_monitor.gbapal"

CsFlashback_Tiles: .incbin "graphics/bg/cutscene_flashback.4bpp.lz"
CsFlashback_Pal: .incbin "graphics/bg/cutscene_flashback.gbapal"

CsOmegaZero_Tiles: .incbin "graphics/bg/8bpp/cutscene_omega_zero.8bpp.lz"
CsOmegaZero_Pal: .incbin "graphics/bg/8bpp/cutscene_omega_zero.gbapal"

CsOmegaArmorBreak_Tiles: .incbin "graphics/bg/cutscene_omega_armor_break.4bpp.lz"
CsOmegaArmorBreak_Pal: .incbin "graphics/bg/cutscene_omega_armor_break.gbapal"

CsEnding_Tiles: .incbin "graphics/bg/8bpp/cutscene_ending.8bpp.lz"
CsEnding_Pal: .incbin "graphics/bg/8bpp/cutscene_ending.gbapal"

MinigameCiel_Tiles: .incbin "graphics/bg/minigame_ciel.4bpp.lz"
MinigameCiel_Pal: .incbin "graphics/bg/minigame_ciel.gbapal"

OpeningAnim1_Tiles: .incbin "graphics/bg/opening_anim1.4bpp.lz"
OpeningAnim1_Pal: .incbin "graphics/bg/opening_anim1.gbapal"

OpeningAnim2_Tiles: .incbin "graphics/bg/opening_anim2.4bpp.lz"

GraphicDataEnd:
