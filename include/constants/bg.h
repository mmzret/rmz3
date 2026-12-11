#ifndef __INCLUDE_CONSTANTS_BG_H__
#define __INCLUDE_CONSTANTS_BG_H__

// src/data/bg のグラフィックデータ (gBgGraphics) とタイルマップ (gBgMapOffsets) のインデックス
// 同じインデックスでも、グラフィックとタイルマップで全く別の用途で使っているものがある
// タイルマップだけのものは、どのグラフィックのタイルで描くかをコメントに書く

#define BG_CAPCOM 0
#define BG_INTI 1
#define BG_TITLE_SCREEN 2  // タイトル画面のロゴと著作権表示 (8bpp)
#define BG_TITLE_ZERO 3
#define BG_TITLE_CIEL 4
#define BG_TITLE_PRESS_START 5  // タイルマップのみ, 「スタートボタンをおしてください」, BG_TITLE_ZERO のタイル
#define BG_MINIGAME_SELECT 6    // タイルマップのみ, ミニゲームの選択画面, BG_MISC_MENU のタイル
#define BG_MENU_FRAME 7         // タイルマップのみ, メニューの枠 (未使用), BG_MISC_MENU のタイル
#define BG_TITLE_SCREEN_LOGO 8  // タイルマップのみ, タイトル画面のロゴだけ, BG_TITLE_SCREEN のタイル
#define BG_HP_GAUGE 10
#define BG_MISSION_START 11
#define BG_MISSION_FAILED 12
#define BG_STAGE_CLEAR 15
#define BG_GAMEOVER 16
#define BG_UNK_17 17
#define BG_LOGO_DEMO 18
#define BG_UNK_19 19
#define BG_MAIN_MENU 20
#define BG_EXSKILL_MENU 21
#define BG_MISC_MENU 22
#define BG_ELF_MENU 23
#define BG_ZERO_3D_0 24
#define BG_ZERO_3D_1 25
#define BG_ZERO_3D_2 26
#define BG_ZERO_3D_3 27
#define BG_ZERO_3D_4 28
#define BG_ZERO_3D_5 29
#define BG_ZERO_3D_6 30
#define BG_ZERO_3D_7 31
#define BG_ZERO_3D_8 32
#define BG_ZERO_3D_MODEL 24           // タイルマップ, ゼロの3Dモデルを表示する窓
#define BG_ZERO_3D_MODEL_MIRRORED 25  // タイルマップ, BG_ZERO_3D_MODEL のモデル部分を左右反転したもの
#define BG_ELF_CATEGORY 33            // 33: nurse, 34: animal, 35: hacker
#define BG_DISK_BLUE 36               // ディスク解析画面のディスクを青くする (gSystemSaveData.disk == 1), BG_MISC_MENU に重ねるタイル
#define BG_DISK_RED 37                // ディスク解析画面のディスクを赤くする (gSystemSaveData.disk == 2)
#define BG_UNK_38 38
#define BG_ELF_CATEGORY_NONE 39

#define BG_ELF_TAB 40              // グラフィック, 40: nurse, 41: animal, 42: hacker
#define BG_SPACECRAFT_OUTSIDE 40   // タイルマップ, 壊れた宇宙船の外の景色
#define BG_SPACECRAFT_SNOWFALL 41  // タイルマップ, 壊れた宇宙船の雪
#define BG_SPACECRAFT_OMEGA 42     // タイルマップ, 壊れた宇宙船のオメガ

#define BG_CODENAME 43  // グラフィック

// ここから BG_ANATRE_FOREST_108 までは、ステージのタイルセットで描くタイルマップ
#define BG_OCEAN_43 43
#define BG_OCEAN_44 44
#define BG_OCEAN_45 45
#define BG_OCEAN_46 46
#define BG_VOLCANO_47 47
#define BG_VOLCANO_48 48
#define BG_VOLCANO_49 49
#define BG_VOLCANO_50 50
#define BG_VOLCANO_51 51
#define BG_VOLCANO_52 52
#define BG_VOLCANO_53 53
#define BG_VOLCANO_54 54
#define BG_OLD_RESIDENTIAL_55 55
#define BG_OCEAN_56 56
#define BG_OCEAN_57 57
#define BG_RESISTANCE_BASE_58 58
#define BG_RESISTANCE_BASE_59 59
#define BG_RESISTANCE_BASE_60 60
#define BG_TWILIGHT_DESERT_61 61
#define BG_TWILIGHT_DESERT_62 62
#define BG_ICE_BASE_63 63
#define BG_ICE_BASE_64 64
#define BG_ICE_BASE_65 65
#define BG_AREA_X2_66 66
#define BG_SUNKEN_LIBRARY_67 67
#define BG_SUNKEN_LIBRARY_68 68
#define BG_SUNKEN_LIBRARY_69 69
#define BG_SUNKEN_LIBRARY_70 70
#define BG_SUNKEN_LIBRARY_71 71
#define BG_WEIL_LABO_72 72
#define BG_WEIL_LABO_73 73
#define BG_WEIL_LABO_74 74
#define BG_WEIL_LABO_75 75
#define BG_WEIL_LABO_76 76
#define BG_SNOWY_PLAINS_77 77
#define BG_SNOWY_PLAINS_78 78
#define BG_ENERGY_FACILITY_79 79
#define BG_ENERGY_FACILITY_80 80
#define BG_MISSILE_FACTORY_81 81
#define BG_MISSILE_FACTORY_82 82
#define BG_MISSILE_FACTORY_83 83
#define BG_MISSILE_FACTORY_84 84
#define BG_MISSILE_FACTORY_85 85
#define BG_MISSILE_FACTORY_86 86
#define BG_MISSILE_FACTORY_87 87
#define BG_MISSILE_FACTORY_88 88
#define BG_MISSILE_FACTORY_89 89
#define BG_GIANT_ELEVATOR_90 90
#define BG_GIANT_ELEVATOR_91 91
#define BG_GIANT_ELEVATOR_92 92
#define BG_GIANT_ELEVATOR_93 93
#define BG_GIANT_ELEVATOR_94 94
#define BG_GIANT_ELEVATOR_95 95
#define BG_GIANT_ELEVATOR_96 96
#define BG_GIANT_ELEVATOR_97 97
#define BG_GIANT_ELEVATOR_98 98
#define BG_ANATRE_FOREST_106 106
#define BG_ANATRE_FOREST_107 107
#define BG_ANATRE_FOREST_108 108

#define BG_RESULT 100             // タイルマップのみ, リザルト画面, BG_MISC_MENU のタイル
#define BG_SECRET_DISK 101        // タイルマップのみ, シークレットディスク画面, BG_MISC_MENU のタイル
#define BG_GAMEOVER_PATTERN 102   // ゲームオーバー画面の Z 模様の背景
#define BG_GAMEOVER_KATAKANA 103  // タイルマップのみ, ゲームオーバー画面のカタカナでかかれたゲームオーバー, BG_GAMEOVER_PATTERN のタイル

// カットシーンで表示する1枚絵
#define BG_CS_RECAP 112
#define BG_CS_OMEGA_SHIP 113
#define BG_CS_DARK_ELF 114
#define BG_CS_OMEGA_CALL 115
#define BG_CS_OMEGA_WHITE 116
#define BG_CS_WEIL_APPEAR 117
#define BG_CS_HARPUIA_WEIL 118
#define BG_CS_COPYX_BROADCAST 119
#define BG_CS_WEIL_SPEECH 120
#define BG_CS_BRAIN_CONTROL 121
#define BG_CS_ELF_WARS 122
#define BG_CS_WEIL_MONITOR 123
#define BG_CS_FLASHBACK 124
#define BG_CS_OMEGA_ZERO 125
#define BG_CS_OMEGA_ARMOR_BREAK 126
#define BG_CS_ENDING 127

#define BG_MINIGAME_CIEL 128
#define BG_MINIGAME_CIEL_BG 129  // タイルマップのみ, シエルのミニゲームの背景, BG_MINIGAME_CIEL のタイル
#define BG_OP_ANIM0 129          // グラフィック (中身なし)
#define BG_OP_ANIM1 130
#define BG_OP_ANIM2 131
#define BG_OP_ANIM3 132  // タイルマップのみ, BG_OP_ANIM1 と BG_OP_ANIM2 のタイル
#define BG_OP_ANIM4 133  // タイルマップのみ, BG_OP_ANIM1 と BG_OP_ANIM2 のタイル

#endif  // __INCLUDE_CONSTANTS_BG_H__
