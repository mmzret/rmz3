  .include "asm/macros.inc"

.section .rodata
.balign 4, 0

.global gBgMapOffsets
gBgMapOffsets: @ 0x085222A0
  .4byte Tilemap_Capcom-. @ 0
  .4byte Tilemap_Inti-. @ 1
  .4byte Tilemap_2-. @ 2
  .4byte Tilemap_TitleZero-., Tilemap_TitleCiel-. @ 3, 4
  .4byte Tilemap_5-. @ 5
  .4byte Tilemap_6-. @ 6
  .4byte Tilemap_7-. @ 7
  .4byte Tilemap_8-. @ 8
  .4byte dummy-., dummy-., dummy-., dummy-., dummy-., dummy-., dummy-., dummy-., dummy-. @ 9..17
  .4byte Tilemap_LogoDemo-. @ 18
  .4byte dummy-. @ 19
  .4byte Tilemap_20-. @ 20
  .4byte Tilemap_21-. @ 21
  .4byte Tilemap_22-. @ 22
  .4byte Tilemap_23-. @ 23
  .4byte Tilemap_Zero3DModelA-., Tilemap_Zero3DModelB-., dummy-., dummy-., dummy-., dummy-., dummy-., dummy-., dummy-. @ 24, 25, 26..32
  .4byte dummy-., dummy-., dummy-. @ 33..35
  .4byte dummy-., dummy-., dummy-., dummy-. @ 36..39
  .4byte Tilemap_40-., Tilemap_41-., Tilemap_42-. @ 40..42: 壊れた宇宙船
  .4byte Tilemap_43-., Tilemap_44-., Tilemap_45-., Tilemap_46-. @ 43..46: 海上のハイウェイ跡地
  .4byte Tilemap_47-., Tilemap_48-., Tilemap_49-., Tilemap_50-., Tilemap_51-., Tilemap_52-., Tilemap_53-., Tilemap_54-. @ 47..54: アグニス火山
  .4byte Tilemap_55-. @ 55: 旧居住区
  .4byte Tilemap_56-., Tilemap_57-. @ 56, 57: 海上のハイウェイ跡地
  .4byte Tilemap_58-., Tilemap_59-., Tilemap_60-. @ 58..60: レジスタンスベース
  .4byte Tilemap_61-., Tilemap_62-. @ 61, 62: 夕闇の砂漠
  .4byte Tilemap_63-., Tilemap_64-., Tilemap_65-. @ 63..65: 氷の前線基地
  .4byte Tilemap_66-. @ 66: エリア X-2
  .4byte Tilemap_67-., Tilemap_68-., Tilemap_69-., Tilemap_70-., Tilemap_71-. @ 67..71: 水没した図書館
  .4byte Tilemap_72-., Tilemap_73-., Tilemap_74-., Tilemap_75-., Tilemap_76-. @ 72..76: バイル研究所
  .4byte Tilemap_77-., Tilemap_78-. @ 77, 78: 雪原
  .4byte Tilemap_79-., Tilemap_80-. @ 79, 80: エネルギー施設
  .4byte Tilemap_81-., Tilemap_82-., Tilemap_83-., Tilemap_84-., Tilemap_85-., Tilemap_86-., Tilemap_87-., Tilemap_88-., Tilemap_89-. @ 81..89: ミサイル工場
  .4byte Tilemap_90-., Tilemap_91-., Tilemap_92-., Tilemap_93-., Tilemap_94-., Tilemap_95-., Tilemap_96-., Tilemap_97-., Tilemap_98-. @ 90..98: 巨大エレベーター
  .4byte dummy-. @ 99
  .4byte Tilemap_100-., Tilemap_101-. @ 100: リザルト画面, 101: シークレットディスク画面
  .4byte Tilemap_102-., Tilemap_103-. @ 102, 103: ゲームオーバー画面
  .4byte dummy-., dummy-. @ 104, 105
  .4byte Tilemap_106-., Tilemap_107-., Tilemap_108-. @ 106..108: アナトレーの森
  .4byte dummy-., dummy-., dummy-. @ 109..111
  .4byte Tilemap_112-., Tilemap_113-., Tilemap_114-., Tilemap_115-., Tilemap_116-., Tilemap_117-., Tilemap_118-., Tilemap_119-., Tilemap_120-., Tilemap_121-., Tilemap_122-., Tilemap_123-., Tilemap_124-., Tilemap_125-., Tilemap_126-., Tilemap_127-. @ 112..127: カットシーン
  .4byte Tilemap_128-., Tilemap_129-. @ 128, 129: シエルのミニゲーム
  .4byte Tilemap_130-., Tilemap_131-., Tilemap_132-., Tilemap_133-. @ 130..133: オープニングアニメ

.global gTilemapData
gTilemapData:

dummy: @ タイルマップデータが存在しないグラフィックデータ(HPゲージなどの小道具) はここを指す

Tilemap_Capcom:
  .4byte 0x10001 @ 不明 (全てのタイルマップがこの値), .2byte 0x1, 0x1 で、何かの倍率とか？
  .2byte 32, 20  @ w8, h8
  .incbin "graphics/bg/capcom.bin"

Tilemap_Inti:
  .4byte 0x10001
  .2byte 32, 20  @ w8, h8
  .incbin "graphics/bg/inti.bin"

Tilemap_2:
	.4byte 0x10001
  .2byte 30, 20  @ w8, h8
  .incbin "graphics/bg/8bpp/title_screen.bin"

Tilemap_TitleZero:
	.4byte 0x10001
  .2byte 30, 20  @ w8, h8
  .incbin "graphics/bg/title_zero.bin"

Tilemap_TitleCiel:
	.4byte 0x10001
  .2byte 20, 20  @ w8, h8
  .incbin "graphics/bg/title_ciel.bin"

Tilemap_5:
	.4byte 0x10001
  .2byte 30, 2  @ w8, h8
  .incbin "graphics/bg/title_press_start.bin"

Tilemap_6:
	.4byte 0x10001
  .2byte 30, 20  @ w8, h8
.incbin "graphics/bg/minigame_select.bin"

Tilemap_7:
	.4byte 0x10001
  .2byte 30, 20  @ w8, h8
.incbin "graphics/bg/menu_frame.bin"

Tilemap_8:
	.4byte 0x10001
	.2byte	23, 5 @ w8, h8
  .incbin "graphics/bg/8bpp/title_screen_logo.bin"

Tilemap_LogoDemo:
	.4byte 0x10001
	.2byte	11, 4 @ w8, h8
  .incbin "graphics/bg/title_logo.bin"

Tilemap_20:
	.4byte 0x10001
  .2byte	32, 20 @ w8, h8
.incbin "graphics/bg/menu_main.bin"

Tilemap_21:
	.4byte 0x10001
  .2byte	32, 20 @ w8, h8
  .incbin "graphics/bg/menu_exskill.bin"

Tilemap_22:
	.4byte 0x10001
  .2byte	32, 20 @ w8, h8
  .incbin "graphics/bg/menu_others.bin"

Tilemap_23:
	.4byte 0x10001
  .2byte	32, 20 @ w8, h8
  .incbin "graphics/bg/menu_elf.bin"

Tilemap_Zero3DModelA:
	.4byte 0x10001
	.2byte	6, 8 @ w8, h8
  .incbin "graphics/bg/zero_3d/model.bin"

Tilemap_Zero3DModelB:
	.4byte 0x10001
	.2byte	6, 8 @ w8, h8
  .incbin "graphics/bg/zero_3d/model_mirrored.bin"

Tilemap_40:
	.4byte 0x10001
	.2byte	32, 32 @ w8, h8
  .incbin "data/stage/spacecraft/bgmaps/040.bin"

Tilemap_41:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
  .incbin "data/stage/spacecraft/bgmaps/041.bin"

Tilemap_42:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
  .incbin "data/stage/spacecraft/bgmaps/042.bin"

Tilemap_43:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/ocean/bgmaps/043.bin"

Tilemap_44:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/ocean/bgmaps/044.bin"

Tilemap_45:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/ocean/bgmaps/045.bin"

Tilemap_46:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/ocean/bgmaps/046.bin"

Tilemap_47:
	.4byte 0x10001
	.2byte	16, 16 @ w8, h8
  .incbin "data/stage/volcano/bgmaps/047.bin"

Tilemap_48:
	.4byte 0x10001
	.2byte	16, 16 @ w8, h8
.incbin "data/stage/volcano/bgmaps/048.bin"

Tilemap_49:
	.4byte 0x10001
	.2byte	16, 16 @ w8, h8
.incbin "data/stage/volcano/bgmaps/049.bin"

Tilemap_50:
	.4byte 0x10001
	.2byte	16, 16 @ w8, h8
.incbin "data/stage/volcano/bgmaps/050.bin"

Tilemap_51:
	.4byte 0x10001
	.2byte	16, 16 @ w8, h8
  .incbin "data/stage/volcano/bgmaps/051.bin"

Tilemap_52:
	.4byte 0x10001
	.2byte	16, 16 @ w8, h8
  .incbin "data/stage/volcano/bgmaps/052.bin"

Tilemap_53:
	.4byte 0x10001
	.2byte	16, 16 @ w8, h8
  .incbin "data/stage/volcano/bgmaps/053.bin"

Tilemap_54:
	.4byte 0x10001
	.2byte	16, 16 @ w8, h8
.incbin "data/stage/volcano/bgmaps/054.bin"

Tilemap_55:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/old_residential/bgmaps/055.bin"

Tilemap_56:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/ocean/bgmaps/056.bin"

Tilemap_57:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/ocean/bgmaps/057.bin"

Tilemap_58:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/resistance_base/bgmaps/058.bin"

Tilemap_59:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/resistance_base/bgmaps/059.bin"

Tilemap_60:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/resistance_base/bgmaps/060.bin"

Tilemap_61:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/twilight_desert/bgmaps/061.bin"

Tilemap_62:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/twilight_desert/bgmaps/062.bin"

Tilemap_63:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/ice_base/bgmaps/063.bin"

Tilemap_64:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/ice_base/bgmaps/064.bin"

Tilemap_65:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/ice_base/bgmaps/065.bin"

Tilemap_66:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/area_x2/bgmaps/066.bin"

Tilemap_67:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/sunken_library/bgmaps/067.bin"

Tilemap_68:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/sunken_library/bgmaps/068.bin"

Tilemap_69:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/sunken_library/bgmaps/069.bin"

Tilemap_70:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/sunken_library/bgmaps/070.bin"

Tilemap_71:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/sunken_library/bgmaps/071.bin"

Tilemap_72:
	.4byte 0x10001
	.2byte	32, 19
  .incbin "data/stage/weil_labo/bgmaps/072.bin"

Tilemap_73:
	.4byte 0x10001
	.2byte	32, 19
  .incbin "data/stage/weil_labo/bgmaps/073.bin"

Tilemap_74:
	.4byte 0x10001
	.2byte	20, 26
  .incbin "data/stage/weil_labo/bgmaps/074.bin"

Tilemap_75:
	.4byte 0x10001
	.2byte	30, 24
  .incbin "data/stage/weil_labo/bgmaps/075.bin"

Tilemap_76:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/weil_labo/bgmaps/076.bin"

Tilemap_77:
	.4byte 0x10001
	.2byte	32, 18
  .incbin "data/stage/snowy_plains/bgmaps/077.bin"

Tilemap_78:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/snowy_plains/bgmaps/078.bin"

Tilemap_79:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/energy_facility/bgmaps/079.bin"

Tilemap_80:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/energy_facility/bgmaps/080.bin"

Tilemap_81:
	.4byte 0x10001
	.2byte	32, 24
  .incbin "data/stage/missile_factory/bgmaps/081.bin"

Tilemap_82:
	.4byte 0x10001
	.2byte	32, 24
  .incbin "data/stage/missile_factory/bgmaps/082.bin"

Tilemap_83:
	.4byte 0x10001
  .2byte	32, 20
.incbin "data/stage/missile_factory/bgmaps/083.bin"

Tilemap_84:
	.4byte 0x10001
  .2byte	32, 20
.incbin "data/stage/missile_factory/bgmaps/084.bin"

Tilemap_85:
	.4byte 0x10001
  .2byte	32, 20
.incbin "data/stage/missile_factory/bgmaps/085.bin"

Tilemap_86:
	.4byte 0x10001
  .2byte	32, 20
.incbin "data/stage/missile_factory/bgmaps/086.bin"

Tilemap_87:
	.4byte 0x10001
  .2byte	32, 20
.incbin "data/stage/missile_factory/bgmaps/087.bin"

Tilemap_88:
	.4byte 0x10001
  .2byte	32, 20
.incbin "data/stage/missile_factory/bgmaps/088.bin"

Tilemap_89:
	.4byte 0x10001
	.2byte	13, 19
.incbin "data/stage/missile_factory/bgmaps/089.bin"

Tilemap_90:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/giant_elevator/bgmaps/090.bin"

Tilemap_91:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/giant_elevator/bgmaps/091.bin"

Tilemap_92:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/giant_elevator/bgmaps/092.bin"

Tilemap_93:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/giant_elevator/bgmaps/093.bin"

Tilemap_94:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/giant_elevator/bgmaps/094.bin"

Tilemap_95:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/giant_elevator/bgmaps/095.bin"

Tilemap_96:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/giant_elevator/bgmaps/096.bin"

Tilemap_97:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/giant_elevator/bgmaps/097.bin"

Tilemap_98:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "data/stage/giant_elevator/bgmaps/098.bin"

Tilemap_100:
	.4byte 0x10001
  .2byte 30, 20  @ w8, h8
.incbin "graphics/bg/result.bin"

Tilemap_101:
	.4byte 0x10001
  .2byte	32, 20
.incbin "graphics/bg/secret_disk.bin"

Tilemap_102:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "graphics/bg/game_over_screen.bin"

Tilemap_103:
	.4byte 0x10001
  .2byte	32, 20
.incbin "graphics/bg/game_over_text.bin"

Tilemap_106:
	.4byte 0x10001
	.2byte	12, 14
.incbin "data/stage/anatre_forest/bgmaps/106.bin"

Tilemap_107:
	.4byte 0x10001
	.2byte	12, 16
.incbin "data/stage/anatre_forest/bgmaps/107.bin"

Tilemap_108:
	.4byte 0x10001
	.2byte	12, 12
.incbin "data/stage/anatre_forest/bgmaps/108.bin"

Tilemap_112:
	.4byte 0x10001
  .2byte	32, 20
.incbin "graphics/bg/cutscene_recap.bin"

Tilemap_113:
	.4byte 0x10001
	.2byte	32, 30
.incbin "graphics/bg/8bpp/cutscene_omegaship.bin"

Tilemap_114:
	.4byte 0x10001
  .2byte	32, 20
.incbin "graphics/bg/cutscene_darkelf.bin"

Tilemap_115:
	.4byte 0x10001
  .2byte	32, 20
.incbin "graphics/bg/8bpp/cutscene_comeon_zero.bin"

Tilemap_116:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "graphics/bg/8bpp/cutscene_omega_white.bin"

Tilemap_117:
	.4byte 0x10001
  .2byte	32, 20
.incbin "graphics/bg/8bpp/cutscene_weil_appear.bin"

Tilemap_118:
	.4byte 0x10001
  .2byte	32, 20
.incbin "graphics/bg/8bpp/cutscene_harpuia_weil.bin"

Tilemap_119:
	.4byte 0x10001
  .2byte	32, 20
.incbin "graphics/bg/8bpp/cutscene_copyx_broadcast.bin"

Tilemap_120:
	.4byte 0x10001
  .2byte	32, 20
.incbin "graphics/bg/8bpp/cutscene_weil_speech.bin"

Tilemap_121:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "graphics/bg/8bpp/cutscene_brain_control.bin"

Tilemap_122:
	.4byte 0x10001
  .2byte	32, 20
.incbin "graphics/bg/8bpp/cutscene_elf_wars.bin"

Tilemap_123:
	.4byte 0x10001
	.2byte	32, 20 @ w8, h8
.incbin "graphics/bg/8bpp/cutscene_weil_monitor.bin"

Tilemap_124:
	.4byte 0x10001
	.2byte	32, 20 @ w8, h8
.incbin "graphics/bg/cutscene_flashback.bin"

Tilemap_125:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
  .incbin "graphics/bg/8bpp/cutscene_omega_zero.bin"

Tilemap_126:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "graphics/bg/cutscene_omega_armor_break.bin"

Tilemap_127:
	.4byte 0x10001
	.2byte	32, 20
.incbin "graphics/bg/8bpp/cutscene_ending.bin"

Tilemap_128:
	.4byte 0x10001
  .2byte 30, 20  @ w8, h8
.incbin "graphics/bg/minigame_ciel.bin"

Tilemap_129:
	.4byte 0x10001
  .2byte	32, 32 @ w8, h8
.incbin "graphics/bg/minigame_ciel_bg.bin"

Tilemap_130:
	.4byte 0x10001
  .2byte 30, 20  @ w8, h8
.incbin "graphics/bg/opening_anim1.bin"

Tilemap_131:
	.4byte 0x10001
  .2byte 30, 20  @ w8, h8
  .incbin "graphics/bg/opening_anim2.bin"

Tilemap_132:
	.4byte 0x10001
  .2byte 30, 20  @ w8, h8
  .incbin "graphics/bg/opening_anim3.bin"

Tilemap_133:
	.4byte 0x10001
  .2byte 30, 20  @ w8, h8
  .incbin "graphics/bg/opening_anim4.bin"
