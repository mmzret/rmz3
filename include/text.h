#ifndef __INCLUDE_TEXT_H__
#define __INCLUDE_TEXT_H__

#include "gba/gba.h"
#include "strings.h"
#include "types.h"

#define CHAR_NEXT 0xFD

#define MAX_STRING_COUNT 96  // 文字数ではなく文字列の数

// GlyphNode.tileID
#define GLYPH_TILE_NOT_LOADED (1 << 15)  // GlyphNode.tileID の bit15 が1のとき、まだグリフのタイルデータがVRAMにロードされていない

/// @brief bit0..7: 文字コード (charmap.txt), bit8: ???, bit9: 赤, bit10: sFontBig, bit11: sFontBigの右半分か左半分か, bit12..15: パレットID
typedef u16 Glyph;

// Glyph allocation entry
// Glyph は sFontTall の1文字, sFontBig の1/2文字 (sFontJIS は動的割り当てしないのでここでは扱わない)
typedef struct GlyphNode {
  struct GlyphNode* next;  // 次のグリフ, 文字列の次の文字ではなく、アロケーションリストの次を指していることに注意
  Glyph c;                 // see Glyph
  u16 tileID;              // bit0..11: タイルID, bit12..14: 不使用(0), bit15: 1 ならこのNodeのグリフがまだVRAMにロードされていない
} GlyphNode;
static_assert(sizeof(GlyphNode) == 8);

// 画面に出す文字列を並べ, グリフのタイルを割り当てて BG0 に描く 0x02030310
typedef struct {
  BgMapEntry* tilemap;              // 0x000, BG0's tilemap
  s16 count;                        // 0x004, 現在の文字列の数 (max: MAX_STRING_COUNT)
  s16 fontBigPalID;                 // 0x006, sFontBigPalが配置されるパレットID (2 or 10)
  char* strings[MAX_STRING_COUNT];  // 0x008, 現在表示する文字列の配列, 多分グリフの割り当てに利用
  u8 x8[MAX_STRING_COUNT];          // 0x188, 1文字目のX (8px単位)
  u8 y8[MAX_STRING_COUNT];          // 0x1E8, 1文字目のY (8px単位)
  u16 progress[MAX_STRING_COUNT];   // 0x248, 描画をどれくらい終えたか(文字数単位)
  GlyphNode glyphBuffer[80];        // 0x308, ここから GlyphNode を割り当てる, 80個のグリフを割り当てられる
  GlyphNode* active;                // 0x588, 現在のフレームで使用が確定しているグリフのリスト
  GlyphNode* cache;                 // 0x58C, 前のフレームで使用していたが、現在のフレームではまだ使用が確定していないグリフ, 確定したら cur に移動する, 所謂LRUキャッシュ, 文字列という性質上、前のフレームで使用していたグリフは次のフレームでも使われる可能性が高い
  GlyphNode* freelist;              // 0x590, 未割り当てのグリフのリスト
  char* insertedText;               // 0x594, 文字コードF9で挿入されるテキスト
  struct {
    u8 x, y;    // 左上 (8 ピクセル単位)
    u8 w, h;    // 幅と高さ (8 ピクセル単位)
  } area;       // 0x598, 文字を書いてよい範囲, はみ出す文字は書かない
  u32 unk_59c;  // 0x59C
} TextPrinter;
static_assert(sizeof(TextPrinter) == 1440);

extern TextPrinter gTextPrinter;
extern char gTerminateCharCode;
extern char gAsciiCaret[];
extern char Unicode_CursorUp[];
extern char Unicode_CursorDown[];

void TextPrinter_LoadAsciiFont(void);
void TextPrinter_ResetGlyphs(void);
void TextPrinter_LoadKanaFont(void);
void TextPrinter_LoadBigFontPalette(void);
void TextPrinter_LoadBigFontPaletteForMinigame(void);
void TextPrinter_Draw(void);
void TextPrinter_LoadGlyphTiles(void);
void TextPrinter_Print(const char* s, u32 x, u32 y);
s16 String_GetLength(char* s);
void TextPrinter_PrintPartial(const char* s, u32 x, u32 y, u16 count);
void TextPrinter_PrintRows(const char* s, u32 x8, u32 y8, u16 rowStart, u16 rowEnd);
void TextPrinter_PrintJIS(const char* s, u32 x8, u32 y8);
void TextPrinter_PrintMinigameScore(s32 score, u16 x8, u16 y8);
char* String_Skip(char* s, s32 skipBytesize);

#endif  // __INCLUDE_TEXT_H__
