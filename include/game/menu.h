#ifndef __INCLUDE_GAME_MENU_H__
#define __INCLUDE_GAME_MENU_H__

#include "gba/gba.h"
#include "types.h"

struct GameState;
typedef void (*MenuLoopFunc)(struct GameState*);

#define MENU (&(g->scene).menu)
#define ELF_MENU (&((g->scene).menu).elf)
#define EXSKILL_MENU (&((g->scene).menu).exskill)
#define KEYCONFIG_MENU (&((g->scene).menu).kc)

// メニュー画面の段階 (GameState.mode[1])
enum MenuMode {
  MENU_INIT,      // UI と最初のページを並べる
  MENU_FADE_IN,   // 画面を明るくしていく
  MENU_UPDATE,    // ページを操作する, START か B で MENU_FADE_OUT へ
  MENU_FADE_OUT,  // 画面を暗くしていく
  MENU_EXIT,      // 変更をプレイ中の状態に反映してプレイに戻る
};

// メニューのページ (MenuState.page, sMenuPages の添字), L, R でこの順に巡る
enum MenuPage {
  MENU_STATUS_PAGE,
  MENU_EXSKILL_PAGE,
  MENU_KEYCONFIG_PAGE,
  MENU_ELF_PAGE,
};

// メニューの各ページの処理の段階 (GameState.mode[2]), どのページも Init, Update, Slide, Exit の 4 段の表を引く
enum MenuPageMode {
  MENU_PAGE_INIT,    // ページを並べる, メニューを開いたときと L, R で切り替える先のページで呼ぶ
  MENU_PAGE_UPDATE,  // 操作を受け付ける
  MENU_PAGE_SLIDE,   // L, R で切り替えたあと, BG を横に送ってページを入れ替える
  MENU_PAGE_EXIT,    // ページを片付ける, 送り終えたときとメニューを閉じるとき
};

// ステータスページの項目 (MenuState.statusPageItem), 選んで A を押すと GameState.mode[3] がこれ + 1 になる
enum StatPageItem {
  STAT_PAGE_MAIN_WEAPON,  // メイン
  STAT_PAGE_SUB_WEAPON,   // サブ
  STAT_PAGE_SUBTANK,      // サブタンク
  STAT_PAGE_HEAD,         // ヘッド
  STAT_PAGE_BODY,         // ボディ
  STAT_PAGE_FOOT,         // フット
  STAT_PAGE_ESCAPE,       // エスケープ
};

// エルフのページのトップメニューの行 (ElfMenuState.mode)
enum ElfMenuRow {
  ELF_MENU_SATELITE1,  // サテライト1
  ELF_MENU_SATELITE2,  // サテライト2
  ELF_MENU_FUSION,     // フュージョン
  ELF_MENU_ECRYSTAL,   // Eクリスタル
  ELF_MENU_LIST,       // リスト
};

struct SquareCursorWidget;
struct ArmorIcons;
typedef struct ExSkillMenuState {
  struct SquareCursorWidget* cursor;  // 0x00, カーソル
  u8 selected;                        // 0x04
  bool8 inactive;                     // 0x05, EX スキルのページを出ると TRUE, 立つと EX スキルの Widget が消える
  u16 _;                              // 0x06
} ExSkillMenuState;

typedef struct KeyConfigMenuState {
  u8 y;           // 0x00, キーコンフィグでカーソルが何行目か
  u8 plttAnimID;  // 0x01
  u16 _;          // 0x02
} KeyConfigMenuState;

typedef struct ElfMenuState {
  CyberElfID displayed[6];  // 0x00, 現在表示中のエルフのID
  u8 y;                     // 0x06, サテライト1などのエルフのリストで上から何行目のエルフを選択しているか(リストの一番上からのオフセット)
  u8 mode;                  // 0x07, トップメニューで選んでいる行, enum ElfMenuRow
  u8 tab;                   // 0x08, サテライト1なら0がナース系, 1がアニマル系, 2がハッカー系
  u8 cursor;                // 0x09, サテライト1などのエルフのリストでページの上から何行目のエルフを選択しているか(ページ=6行分)
  u8 unk_a;                 // 0x0A
  u8 blendAlpha;            // 0x0B, 半透明の度合い, bldalpha の EVA に入れ, EVB は 16 からこれを引いた値
  u8 plttAnimID;            // 0x0C
  u8 windowTop;             // 0x0D, タブを選ぶ間に WIN0 の上端を 16 から 144 まで下げていく演出のカウンタ, 16 ピクセル単位に丸めて使う
  u8 confirmChoice;         // 0x0E, 確認ダイアログの選択, 左右キーで 0 と 1 を切り替え, 0 のまま A を押すと実行する
  struct PACKED {
    u8 moreAbove : 1;  // 一覧の上にまだエルフがあり, 上向きの矢印を出す
    u8 moreBelow : 1;  // 一覧の下にまだエルフがあり, 下向きの矢印を出す
    u8 closing : 6;    // エルフのページを出るときに 1 にし, 0 以外ならカーソルを消す
  } flags;             // 0x0F
} ElfMenuState;

// メニュー画面の状態, GameState.scene を ResultState などと共有する
typedef struct MenuState {
  u8 statusPageItem;                  // 0x00, ステータスページでカーソルのある項目, enum StatPageItem
  u8 listCursor;                      // 0x01, 開いた項目のリスト (武器, サブタンク, チップ) で選んでいる位置
  u8 modelAngle;                      // 0x02, 真ん中のゼロの模型の向き, >> 3 で 16 段階の絵を選ぶ, 128 で 0 に戻る
  u8 highlightPlttAnimID;             // 0x03, 模型のヘッド, ボディ, フットのうち選んでいる部分を光らせるパレットアニメ (0: ヘッド, 1: ボディ, 2: フット), 0xFF なら無し
  bool8 exiting;                      // 0x04, ステータスページを出るところ, 立つとステータスページの Widget が消える
  bool8 selectDone;                   // 0x05, 装備を選ぶリストで A か B を押して選び終えた, 立つとリストの項目が畳まれる
  u8 chipList[8];                     // 0x06, ヘッド, ボディ, フットのチップを選ぶリストに並べるチップの番号 (手に入れたものだけを順に詰める)
  u8 subtankCount;                    // 0x0E, ステータスページに並べたサブタンクの数
  u8 shownItems;                      // 0x0F, ステータスページに出している項目, (1 << enum StatPageItem) の組み合わせ
  u8 modelBodyColor;                  // 0x10, 真ん中のゼロの模型の色, 装備中のボディチップ (アルティメットは 7, プロトは 6)
  u8 modelPlttAnimID;                 // 0x11, 模型の色を変えるパレットアニメ, 0 なら無し
  u16 unk_12;                         // 0x12
  Widget* mainWeaponIcon;             // 0x14, メインの武器のアイコン
  Widget* subWeaponIcon;              // 0x18, サブの武器のアイコン
  struct SquareCursorWidget* cursor;  // 0x1C, 装備を選ぶリストのカーソル
  struct ArmorIcons* armorSlot;       // 0x20, チップを選ぶリストを開いているヘッド, ボディ, フットの欄の Widget (ArmorIcons)
  ExSkillMenuState exskill;           // 0x24
  KeyConfigMenuState kc;              // 0x2C
  ElfMenuState elf;                   // 0x30
  u8 unk_40[6];                       // 0x40
  WeaponIDu8 openWeapons[2];          // 0x46, メニューを開いた時点のメイン武器とサブ武器, 閉じるときに今の装備と比べて外した武器を Player.unequippedWeapons に立てる
  CyberElfID satelites[2];            // 0x48
  u8 openElement;                     // 0x4A, メニューを開いた時点の属性
  u8 step;                            // 0x4B, ページの中で開いている項目の処理の段階
  u8 page;                            // 0x4C, 今のページ, enum MenuPage
  u8 nextPage;                        // 0x4D, L, R で切り替える先のページ, 切り替え後に page に写す
  u8 timer;                           // 0x4E, 開いた項目の処理で待つフレーム数
  u8 subtankSlot;                     // 0x4F, サブタンクのリストで選んでいる段に並んでいるサブタンクの番号 (PlayerStatus.subtankHP の添字)
  CyberElfID usingElf;                // 0x50, メニューで使うと決めたエルフの ID, 開いたときは 0xFF
  bool8 closeBlocked;                 // 0x51, 毎フレーム 0 に戻し, 0 のままなら START でメニューを閉じる, 装備欄を開く途中などのページが 1 にして閉じさせない
  u8 attackMode;                      // 0x52
  u8 unk_53[173];                     // 0x53
} MenuState;
static_assert(sizeof(MenuState) == 256);

bool8 Menu_TrySlidePage(struct GameState* g);
void Scene_Menu(struct GameState* g);

struct BgMapHeader;
void Menu_CopyBgMap(BgMapEntry* dst, struct BgMapHeader* src, u8 x, u8 y);
void Menu_PrintNumber(u16 n, u8 x, u8 y);

u8 StatusPage_GetHeadChip(struct GameState* g, u8 index);
u8 StatusPage_GetBodyChip(struct GameState* g, u8 index);
u8 StatusPage_GetFootChip(struct GameState* g, u8 index);

#endif  // __INCLUDE_GAME_MENU_H__
