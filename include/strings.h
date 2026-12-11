#ifndef __INCLUDE_STRINGS_H__
#define __INCLUDE_STRINGS_H__

#include "gba/gba.h"
#include "types.h"

extern const char gStringData[];
extern const u16 StringOfsTable[1096];

typedef u16 StringID;  // StringOfsTable のidx

// StringID, ラベルは src/data/strings/strings.s のもの
// 並びの前にある使われない ID は, 並びの先頭の文字列を指している

// sCursor
#define STR_CURSOR 0         // "▷"
#define STR_NO_DATA 1        // "データがありません"
#define STR_QUIT 2           // "やめる"
#define STR_HARD_MARK 3      // 赤い "H", ハードモードの印
#define STR_ULTIMATE_MARK 4  // 赤い "U", アルティメットモードの印
#define STR_X 5              // "X"
#define STR_SLASH 6          // "/"
#define STR_COLON 7          // ":"
#define STR_MINUTE_MARK 8    // "'", プレイ時間の分と秒の区切り
#define STR_SECOND_MARK 9    // "\""

// sRecap
#define STR_RECAP 10             // 前作までのあらすじ
#define STR_TWO_MONTHS_LATER 11  // "あれから2ヶ月後"

#define STR_NUMBER(n) (30 + (n))              // sNumber, "0".."9"
#define STR_RANK(rank) (40 + (rank))          // sRanks, "レベルF".."レベルS"
#define STR_STAGE_NAME(n) (47 + (n))          // sStageNames, 15 個
#define STR_MISSION_DESC(n) (63 + (n))        // Text_MissionDesc_NN, ミッションのエリア, ボス, 目的, 12 個
#define STR_MISSION_ALREADY_DONE 75           // "このミッションは、すでにしゅうりょうしています"
#define STR_CYBERELF_NAME(elf) (100 + (elf))  // sCyberElfNames

// sCyberElfMenu
#define STR_ELF_MENU_ROW(mode) (175 + (mode))  // エルフのトップメニューの行 (ElfMenuState.mode) ごとの見出しか説明, 下の 175..179
#define STR_ELF_NONE 174                       // "なし"
#define STR_SATELITE1_EQUIPPED 175             // "サテライト1そうびちゅう"
#define STR_SATELITE2_EQUIPPED 176             // "サテライト2そうびちゅう"
#define STR_FUSION_ELF_NOTE 177                // "フュージョン系エルフは 1回 使用すると 死んでしまいます"
#define STR_ELF_GROW_MENU_DESC 178             // "サイバーエルフを そだてたり 改造したりします"
#define STR_ELF_LIST_MENU_DESC 179             // "げんざい もっている サイバーエルフの リストが見られます"

// sCyberElfMenu2
#define STR_ELF_TOP_GUIDE 180                // "上下でえらんで Aボタンをおしてください"
#define STR_ELF_TAB_DESC(tab) (181 + (tab))  // ナース, アニマル, ハッカーのタブの説明
#define STR_ELF_TAB_GUIDE 184                // "左右でタグをえらんでください"
#define STR_ELF_SATELITE_GUIDE 185           // "✚ボタンでえらんで Aボタンをおしてください", サテライト1, 2 の一覧
#define STR_ELF_LIST_GUIDE 186               // 185 と同じ文字列, エルフの一覧
#define STR_EC_NEEDED_OWNED 187              // "ひつよう/もっているEC"

#define STR_ELF_UPGRADE_KIND(n) (188 + (n))  // Text_CyberElfGrowUp0N, "1だんかい", "サテライトタイプに", "フュージョンタイプに", "ヴァージョンアップ"
#define STR_ELF_UPGRADE_GUIDE 192            // str_0837342f, "✚ボタンでえらんで Aボタンをおしてください", 193 も同じ文字列
#define STR_EC 194                           // sEC, "EC"
#define STR_NO_SATELITE_ELF(n) (195 + (n))   // sNoSatelite, "げんざいサテライト1に エルフはそうびされて いません", n = 1 はサテライト2

// s_0837349a
#define STR_NOT_ENOUGH_ECRYSTAL 197      // "Eクリスタルがたりません"
#define STR_CANNOT_UPGRADE_EQUIPPED 198  // "そうびちゅうは 改造できません"
#define STR_ELF_BECAME_SUBTANK 199       // "エルフがサブタンクにかわった！"

#define STR_CYBERELF_DESC(elf) (200 + (elf))             // Text_NurseV1_NN, Text_AnimalV1_NN, Text_HackerV1_NN
#define STR_NURSE_ELF_UPGRADED_DESC(elf) (267 + (elf))   // Text_NurseV2_NN, 改造したナースエルフの説明, elf は 7..26
#define STR_ANIMAL_ELF_UPGRADED_DESC(elf) (258 + (elf))  // Text_AnimalV2_NN, 改造したアニマルエルフの説明, elf は 36..37
#define STR_NOTHING 297                                  // sNothing, "なし"
#define STR_EQUIP_DESC(n) (300 + (n))                    // s_08374142, メイン武器, サブ武器, サブタンク, ヘッド, ボディ, フットチップの欄の説明

// sEscape
#define STR_ESCAPE_DESC 306         // "ボスをたおしたエリアなら、いつでもだっしゅつできる"
#define STR_ESCAPE_CONFIRM 307      // "A:エスケープ B:キャンセル"
#define STR_ESCAPE_NOT_ALLOWED 308  // "今はエスケープできません"

#define STR_WEAPON_NAME(w) (309 + (w))     // sWeaponNames, WeaponIDu8 の順
#define STR_SUBTANK_ENERGY 313             // sSubtankRemaining, "エネルギーざんりょう:"
#define STR_HEAD_CHIP_DESC(n) (314 + (n))  // sChipEffects, ヘッドチップの効果, 0 はノーマル
#define STR_BODY_CHIP_DESC(n) (318 + (n))  // ボディチップの効果, 0 はノーマル
#define STR_FOOT_CHIP_DESC(n) (324 + (n))  // フットチップの効果, 0 はノーマル
#define STR_ELF_VOICE(n) (360 + (n))       // Eクリスタルをあげたときのエルフのセリフ, 14 個
#define STR_ELF_MISSION_COMPLETE 374       // "シメイを終えました"

// sSave
#define STR_SAVE_CONFIRM 395       // "データをセーブしますか？ はい いいえ"
#define STR_SAVE_SELECT_SLOT 396   // "どこにデータをセーブしますか？"
#define STR_SAVED 397              // "データをセーブしました"
#define STR_OVERWRITE_CONFIRM 398  // "このデータに上がきしていいですか？ はい いいえ"
#define STR_OVERWRITTEN 399        // "データを上がきセーブしました"

// sUnused_083744ce
#define STR_NEW_RESISTANCE_BASE 410  // "「NEWレジスタンスベース」"
#define STR_MAINTENANCE_ROOM 411     // "「メンテナンス・ルーム」"

#define STR_EXSKILL_NAME(n) (450 + (n))  // sExSkillNames, EXSKILL_ID_XXX の順
#define STR_EXSKILL_NAME_UNKNOWN 462     // Text_ExskillDesc_00, "おぼえていない"
#define STR_EXSKILL_DESC(n) (463 + (n))  // Text_ExskillDesc_NN
#define STR_EXSKILL_DESC_UNKNOWN 475     // Text_ExskillDesc_13, "おぼえていない"

// sDiskAnalysisGuide
#define STR_DISK_ANALYSIS_GUIDE 476  // "✚ボタンでえらんで Aボタンでカイセキできます"
#define STR_DISK_ANALYSIS_EXIT 477   // "Bボタンでしゅうりょうします"
#define STR_DISK_NO_LABEL 478        // "NO."
#define STR_DISK_NOT_ANALYZED 479    // "このディスクは カイセキされていません"

// シークレットディスクを解析したときの右側の説明
#define STR_DISK_CHIP_FILE_DESC(id) (700 + (id))   // id 0..19 (チップとファイル A..N) のディスクの説明
#define STR_DISK_ELF_FOUND 720                     // "中にサイバーエルフ", 次の行にエルフの名前
#define STR_DISK_ELF_FOUND_SUFFIX 721              // "が", エルフの名前のすぐ後ろ
#define STR_DISK_ELF_FOUND_END 722                 // "入っていた"
#define STR_DISK_CRYSTAL_FOUND 723                 // "中にEクリスタル", 次の行に量
#define STR_DISK_CRYSTAL_FOUND_SUFFIX 724          // "ECが", 量のすぐ後ろ
#define STR_DISK_CRYSTAL_FOUND_END 725             // "入っていた"
#define STR_DISK_DATA_DESC(id) (726 + (id) - 110)  // id 110..179 (ボスや人物のデータ) のディスクの説明

// sTitleMenu, sGameOver, sMiniGameNames は項目ごとに 2 つずつで, 偶数が選択中, 奇数が非選択の表示
#define STR_TITLE_MENU(n) (510 + (n))     // "はじめから", "つづきから", "ミニゲーム"
#define STR_LINK_WAITING 516              // sConnections_0, "つうしん まちうけちゅう"
#define STR_LINK_CANCEL_GUIDE 517         // sConnections_1, "Bボタンでキャンセル"
#define STR_LINK_PARTNER_SELECTING 518    // sConnections_2, "エグゼ4が チップをせんたくちゅうです"
#define STR_LINK_ERROR 519                // sConnections_3, "つうしんエラーが はっせいしました"
#define STR_GAMEOVER_MENU(n) (520 + (n))  // "コンティニュー", "セーブした場所からやりなおす", "ゲームをやめる"
#define STR_MINIGAME_NAME(n) (526 + (n))  // ゼロ, シエル, コピーエックス, ハルピュイア, ファーブニル, レヴィアタン, ファントム

#define STR_DISK_NO(n) (800 + (n))          // sDiskNumbers, "000".."180"
#define STR_SUNKEN_LIB_FILE(n) (990 + (n))  // sSubmergedLibFileNames, "バイルのデータ" など 4 個
#define STR_MINIGAME_RULE_TITLE 1088        // sMinigameRules, "ルール"
#define STR_MINIGAME_DESC(n) (1089 + (n))   // Text_MinigameDesc_XXX, STR_MINIGAME_NAME と同じ順

#define STRING(string_id) (&gStringData[StringOfsTable[(string_id)]])
#define gStrNumber(num) STRING(STR_NUMBER(num))

#endif  // __INCLUDE_STRINGS_H__
