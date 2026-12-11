#ifndef __INCLUDE_MESSAGES_H__
#define __INCLUDE_MESSAGES_H__

// MsgID (src/data/messages のメッセージの番号) を組み立てる定数とマクロ
// MsgID は (バンク << 8) | バンクの中の番号, バンクは src/data/messages/XXxx.s のファイル 1 つ

enum MsgBank {
  MB_SYSTEM = 0,
  MB_ITEM_GET = 1,  // 何かを手に入れたときの知らせ (出すときに効果音が鳴る)
  MB_NPC = 2,       // ベースで話しかけたときの会話 (シエル, セルヴォ, 住人, コンピュータ)
  MB_SPACECRAFT = 3,
  MB_VOLCANO = 4,
  MB_OCEAN = 5,
  MB_REPAIR_FACTORY = 6,
  MB_OLD_RESIDENTIAL = 7,
  MB_MISSILE = 8,
  MB_TWILIGHT_DESERT = 9,
  MB_ANATRE_FOREST = 10,
  MB_ICE_BASE = 11,
  MB_AREA_X2 = 12,
  MB_EFACILITY = 13,
  MB_SNOWY_PLAINS = 14,
  MB_SUNKEN_LIB = 15,
  MB_GIANT_ELEVATOR = 16,
  MB_SUB_ARCADIA = 17,
  MB_WEIL_LABO = 18,
  MB_RBASE = 19,  // レジスタンスベースの演出の台詞
  MB_COUNT,
};

#define MSG_ID(bank, n) (((bank) << 8) | (n))

// バンクごとに番号から MsgID を作る
#define MSG_SYSTEM(n) MSG_ID(MB_SYSTEM, n)
#define MSG_ITEM_GET(n) MSG_ID(MB_ITEM_GET, n)
#define MSG_NPC(n) MSG_ID(MB_NPC, n)
#define MSG_SPACECRAFT(n) MSG_ID(MB_SPACECRAFT, n)
#define MSG_VOLCANO(n) MSG_ID(MB_VOLCANO, n)
#define MSG_OCEAN(n) MSG_ID(MB_OCEAN, n)
#define MSG_REPAIR_FACTORY(n) MSG_ID(MB_REPAIR_FACTORY, n)
#define MSG_OLD_RESIDENTIAL(n) MSG_ID(MB_OLD_RESIDENTIAL, n)
#define MSG_MISSILE(n) MSG_ID(MB_MISSILE, n)
#define MSG_TWILIGHT_DESERT(n) MSG_ID(MB_TWILIGHT_DESERT, n)
#define MSG_ANATRE_FOREST(n) MSG_ID(MB_ANATRE_FOREST, n)
#define MSG_ICE_BASE(n) MSG_ID(MB_ICE_BASE, n)
#define MSG_AREA_X2(n) MSG_ID(MB_AREA_X2, n)
#define MSG_EFACILITY(n) MSG_ID(MB_EFACILITY, n)
#define MSG_SNOWY_PLAINS(n) MSG_ID(MB_SNOWY_PLAINS, n)
#define MSG_SUNKEN_LIB(n) MSG_ID(MB_SUNKEN_LIB, n)
#define MSG_GIANT_ELEVATOR(n) MSG_ID(MB_GIANT_ELEVATOR, n)
#define MSG_SUB_ARCADIA(n) MSG_ID(MB_SUB_ARCADIA, n)
#define MSG_WEIL_LABO(n) MSG_ID(MB_WEIL_LABO, n)
#define MSG_RBASE(n) MSG_ID(MB_RBASE, n)

// C のコードから直接出す MsgID (スクリプトの会話文は MSG_バンク(n) と行末のコメントで書く)

// MB_SYSTEM
#define MSG_CMD_PROMPT MSG_SYSTEM(0)                      // "だれに、話しかけますか？", "オペレーター, シエル"
#define MSG_CMD_CIEL_PROMPT MSG_SYSTEM(1)                 // "なにかしら？ なんでも言ってね", "データのかんり, 話をする"
#define MSG_DATA_SAVED MSG_SYSTEM(9)                      // "データをキロクしました"
#define MSG_DATA_LOADED MSG_SYSTEM(10)                    // "データを呼び出しました"
#define MSG_DATA_DELETED MSG_SYSTEM(11)                   // "データを消しました"
#define MSG_CMD_STAGERUN MSG_SYSTEM(15)                   // "しじを おねがいします", "ミッションへ行く, いちど行ったエリアへ転送"
#define MSG_SHOW_SELECTABLE_MISSIONS MSG_SYSTEM(16)       // "センタクできるミッションを ひょうじ します"
#define MSG_LOOK_AT_OTHER_MISSIONS MSG_SYSTEM(17)         // "では、他を見てみましょう"
#define MSG_ONLY_THIS_MISSION MSG_SYSTEM(18)              // "このミッションしかセンタクできません ..."
#define MSG_TRANSFER_TO_X_COORDS MSG_SYSTEM(44)           // "オリジナルエックスより 入手した ざひょうに転送します ..."
#define MSG_CIEL_GOODLUCK(n) MSG_SYSTEM(74 + (n))         // 出撃後のシエルの独り言, 進み具合で 6 通り ("ゼロ…気をつけて……" から "ゼローーーーーー！")
#define MSG_LINK_STARTED MSG_SYSTEM(103)                  // "キドウシマシタ"
#define MSG_CHIP_TRADE_HELP MSG_SYSTEM(105)               // ロックマンエグゼ4 とのバトルチップのトレードの説明
#define MSG_LINK_ERROR MSG_SYSTEM(109)                    // "通信エラー デス 通信ヲ シュウリョウ シマス"
#define MSG_LINK_DONE_CYBERSPACE_CHANGED MSG_SYSTEM(110)  // "通信カンリョウ サイバークウカン ガ ヘンカ シマシタ！"
#define MSG_LINK_DONE MSG_SYSTEM(111)                     // "通信カンリョウ"
#define MSG_CARD_LINK_ERROR MSG_SYSTEM(116)               // "通信エラーです"
#define MSG_CARD_MOD_RESET MSG_SYSTEM(117)                // "カードの改造を もとにもどしました"
#define MSG_MINIGAME_UNLOCKED(n) MSG_SYSTEM(210 + (n))    // "ゼロのミニゲームが ツイカされました" など, n は MINIGAME_ZERO..MINIGAME_PHANTOM
#define MSG_HARD_MODE_UNLOCKED MSG_SYSTEM(217)            // "ハードモードが ツイカされました ..."
#define MSG_ULTIMATE_MODE_UNLOCKED MSG_SYSTEM(218)        // "アルティメットモードが ツイカされました ..."

// MB_ITEM_GET
#define MSG_GOT_DISK MSG_ITEM_GET(0)                  // "シークレットディスクをゲットした！"
#define MSG_GOT_SUBTANK MSG_ITEM_GET(2)               // "サブタンクをゲットした！"
#define MSG_ELF_TO_SUBTANK MSG_ITEM_GET(3)            // "サイバーエルフがサブタンクにかわった！"
#define MSG_DISK_ITEM(id) (MSG_ITEM_GET(13) + (id))   // シークレットディスクの中身, "サイバーエルフマルティナが入っていた！" など, id は 0 オリジンのディスク番号 (20..109)
#define MSG_DISK_CHIP(id) (MSG_ITEM_GET(123) + (id))  // シークレットディスクのチップ, "ヘッドチップオートチャージをゲットした！" など, id は 0..5

#endif  // __INCLUDE_MESSAGES_H__
