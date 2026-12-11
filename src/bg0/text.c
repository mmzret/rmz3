#include "text.h"

#include "bg.h"
#include "gfx.h"
#include "global.h"
#include "palette.h"

TextPrinter gTextPrinter;

#define CHAR_KANJI 0xF0
#define CHAR_RED_END 0xF1
#define CHAR_RED 0xF2
#define CHAR_BIG 0xF7

#define CHAR_VARIABLE 0xF9
#define CHAR_LF 0xFC

#define ASCII_a 97  // "a"
#define JIS_KANA 160

// タイルID
//  736.. sFontTall と sFontBig のための領域 (使う文字だけ重複なしで動的にロード)
//  896.. sFontJIS の カタカナ
//  960.. sFontJIS の ASCII(正確にはASCII文字の0x20..5F)
#define GLYPH_TILEID 736
#define JIS_KANA_TILEID 896  // 0x7000 / TILE_SIZE_4BPP, ◻︎。「」、・ヲァィゥェォ ...
#define ASCII_TILEID 960     // 0x7800 / TILE_SIZE_4BPP printable ASCII (32..96)

static s32 TextPrinter_DrawString(u8 start_x8, u8 start_y8, char* s, u16 len);
static GlyphNode* TextPrinter_AllocGlyph(Glyph glyph);

/**
 * @brief sFontTall と sFontJIS のパレット (赤文字含む)
 * @note ゲーム中、 BGP0 はこのパレット固定と思われる
 */
static rgb555 sBGP0[16] = {
    RGB_BLACK,
    RGBg_WHITE,
    RGBg(14, 14, 14),
    RGBg(1, 1, 1),
    RGBg(31, 16, 16),
    RGBg(31, 31, 10),
    RGBg(12, 31, 16),
    RGBg(0, 20, 7),
    RGBg(16, 8, 8),
    RGBg(19, 31, 28),
    RGBg(10, 20, 29),
    RGBg(10, 10, 20),
    RGBg(28, 7, 10),
    RGBg(23, 9, 1),
    RGBg(13, 4, 4),
    RGBg(21, 21, 19),
};  // 0x080FF15C

static u8 sFontTall[] = INCBIN_U8("graphics/font/tall.4bpp");                // 0x080FF17C, 8x16px, 会話で使うメインのフォント, charmap.txt の文字コードで描画される
static u8 sFontJIS[][TILE_SIZE_4BPP] = INCBIN_U8("graphics/font/jis.4bpp");  // 0x0810597C, 8x8px, JIS文字列用のフォント (ミニゲームのスコア表示で使っているが、本来はデバッグフォントかも?)
static rgb555 sFontBigPal[16 * 6] = INCBIN_U16("graphics/font/big.rgb565");  // 0x0810697C, sFontBig の色データ, パレット6個分 (=96色), gbagfx は bit15 が 1 のパレットを扱えないので, バイナリのまま読み込む
static u8 sFontBig[] = INCBIN_U8("graphics/font/big.4bpp");                  // 0x08106A3C, 16x16px, タイトル画面の「つづきから」などで使うフォント, charmap.txt の BIG(文字コード 0xF7) を使うと描画される

char gAsciiCaret[] = "^";         // ▼, 0x0810E23C
char Unicode_CursorUp[] = "\\";   // ▲, 0x0810E240
char Unicode_CursorDown[] = "^";  // ▼, 0x0810E244

/**
 * @brief 文字列の描画先を BG0 のマップにして, 英数字のフォントを読み込む
 * @param tilemap 描画先の BG0 のマップ
 */
void TextPrinter_Init(void* tilemap) {
  gTextPrinter.tilemap = tilemap;
  gTextPrinter.insertedText = &gTerminateCharCode;
  gTextPrinter.area.x = 0;
  gTextPrinter.area.w = 30;
  gTextPrinter.area.y = 0;
  gTextPrinter.area.h = 22;
  TextPrinter_LoadAsciiFont();
}

/**
 * @brief 英数字のフォントのタイルと BG パレット 0 を読み込み, 文字を描ける範囲とグリフの割り当てを初期化する
 * @note 0x080E9730
 */
void TextPrinter_LoadAsciiFont(void) {
  MemCopy32(sFontJIS, (void*)(VRAM + CHAR_BASE(0) + (ASCII_TILEID * TILE_SIZE_4BPP)), 64 * TILE_SIZE_4BPP);
  CpuFastCopy(sBGP0, gPaletteManager.buf, 32);
  gTextPrinter.area.x = 0;
  gTextPrinter.area.w = 30;
  gTextPrinter.area.y = 0;
  gTextPrinter.area.h = 22;
  TextPrinter_ResetGlyphs();
}

/**
 * @brief グリフの割り当てを全部空きに戻し, 登録した文字列も消す
 * @note 0x080E97A4
 */
void TextPrinter_ResetGlyphs(void) {
  s32 i;
  gTextPrinter.freelist = NULL;
  for (i = 79; i >= 0; i--) {
    gTextPrinter.glyphBuffer[i].tileID = GLYPH_TILEID + i * 2;
    gTextPrinter.glyphBuffer[i].next = gTextPrinter.freelist;
    gTextPrinter.freelist = &gTextPrinter.glyphBuffer[i];
  }
  gTextPrinter.active = NULL;
  gTextPrinter.cache = NULL;
  gTextPrinter.count = 0;
}

/**
 * @brief JIS のカナのフォントのタイルを読み込む
 */
void TextPrinter_LoadKanaFont(void) {
  const void* src = &sFontJIS[64];
  void* dst = (void*)(VRAM + CHAR_BASE(0) + (JIS_KANA_TILEID * TILE_SIZE_4BPP));
  CpuFastCopy(src, dst, 64 * TILE_SIZE_4BPP);
}

/**
 * @brief sFontBigPal を BGP2 にロードする, タイトル画面、ゲームオーバー、ゲームクリア時に使用
 * @note 0x080E981C
 */
void TextPrinter_LoadBigFontPalette(void) {
  gTextPrinter.fontBigPalID = 2;
  CpuFastCopy(sFontBigPal, &gPaletteManager.buf[16 * 2], sizeof(sFontBigPal));
}

/**
 * @brief sFontBigPal を BGP10 にロードする, ミニゲームのときのみ使用
 * @note 0x080E9840
 */
void TextPrinter_LoadBigFontPaletteForMinigame(void) {
  gTextPrinter.fontBigPalID = 10;
  CpuFastCopy(sFontBigPal, &gPaletteManager.buf[16 * 10], sizeof(sFontBigPal));
}

/**
 * @brief 毎フレーム、gTextPrinter の文字列を全て描画する
 * @note 0x080E9864
 */
void TextPrinter_Draw(void) {
  s32 i;
  // 前回の TextPrinter_Draw で使ったグリフ (active) を全て cache に移す
  GlyphNode* node = gTextPrinter.active;
  GlyphNode** cache = &gTextPrinter.cache;
  if (node != NULL) {
    GlyphNode* head = *cache;
    do {
      GlyphNode* next = node->next;
      node->next = head;
      head = node;
      node = next;
    } while (node != NULL);
    *cache = head;
  }
  gTextPrinter.active = NULL;

  for (i = 0; i < gTextPrinter.count; i++) {
    TextPrinter_DrawString(gTextPrinter.x8[i], gTextPrinter.y8[i], gTextPrinter.strings[i], gTextPrinter.progress[i]);
  }
  gTextPrinter.count = 0;
}

/**
 * @brief まだVRAMにロードされていないグリフ(= GlyphNode.tileID の bit15 が1)をVRAMにロードする
 * @note 0x080E98EC
 */
void TextPrinter_LoadGlyphTiles(void) {
  GlyphNode* node = gTextPrinter.active;
  while (node != NULL) {
    if (node->tileID & GLYPH_TILE_NOT_LOADED) {
      node->tileID &= ~GLYPH_TILE_NOT_LOADED;
      {
        const Glyph glyph = node->c;
        void* vram = (void*)(VRAM + CHAR_BASE(0));
        if (glyph < 0x200) {  // sFontTall (normal, BGP0)
          u32 offset = ((glyph & 0xFFF0) * (TILE_SIZE_4BPP * 2)) + ((glyph & 0xF) * TILE_SIZE_4BPP);
          MemCopy32(&sFontTall[offset], vram + (node->tileID * TILE_SIZE_4BPP), TILE_SIZE_4BPP);
          MemCopy32(&sFontTall[offset + (16 * TILE_SIZE_4BPP)], vram + (node->tileID * TILE_SIZE_4BPP + TILE_SIZE_4BPP), TILE_SIZE_4BPP);
        } else if (glyph < 0x400) {  // sFontTall+Red (BGP0, パレットを変えずに4bppの色番号を変えることで赤くしている)
          u16 i;
          const u8* src = &sFontTall[((glyph & 0x1F0) * (TILE_SIZE_4BPP * 2)) + ((glyph & 0xF) * TILE_SIZE_4BPP)];
          u32* dst = vram + (node->tileID * TILE_SIZE_4BPP);
          for (i = 0; i < 8; i++) {
            *dst++ = (*((u32*)src)) << 2;
            src += 4;
          }
          src += 15 * TILE_SIZE_4BPP;
          for (i = 0; i < 8; i++) {
            *dst++ = (*((u32*)src)) << 2;
            src += 4;
          }
        } else {                           // sFontBig
          if ((glyph & (1 << 11)) == 0) {  // 左半分
            u32 offset = ((glyph & 0x1F0) * (TILE_SIZE_4BPP * 4)) + ((glyph & 0xF) * (TILE_SIZE_4BPP * 2));
            MemCopy32(&sFontBig[offset], vram + (node->tileID * TILE_SIZE_4BPP), TILE_SIZE_4BPP);
            MemCopy32(&sFontBig[offset + (32 * TILE_SIZE_4BPP)], vram + (node->tileID * TILE_SIZE_4BPP + TILE_SIZE_4BPP), TILE_SIZE_4BPP);
          } else {  // 右半分
            u32 offset = ((glyph & 0x1F0) * (TILE_SIZE_4BPP * 4)) + ((glyph & 0xF) * (TILE_SIZE_4BPP * 2));
            MemCopy32(&sFontBig[offset + TILE_SIZE_4BPP], vram + (node->tileID * TILE_SIZE_4BPP), TILE_SIZE_4BPP);
            MemCopy32(&sFontBig[offset + (32 * TILE_SIZE_4BPP) + TILE_SIZE_4BPP], vram + (node->tileID * TILE_SIZE_4BPP + TILE_SIZE_4BPP), TILE_SIZE_4BPP);
          }
        }
      }
    }
    node = node->next;
  }
}

/**
 * @brief 文字列の文字数を数える (バイト数ではない), F9 で差し込む文字列の分も含める
 * @param s 数える文字列
 * @return 文字数
 */
s16 String_GetLength(char* s) {
  s16 len = 0;
  for (; *s < CHAR_NEXT; s++) {
    if (*s == CHAR_VARIABLE) len += String_GetLength(gTextPrinter.insertedText);
    if (*s < CHAR_KANJI) len++;  // バイト数ではなく文字数を数える
  }
  return len;
}

// 文字列の行数を数える (未使用)
static s16 String_GetLineCount(char* s) {
  s16 line = 1;
  for (; *s < CHAR_NEXT; s++) {
    if (*s == CHAR_LF) line++;
  }
  return line;
}

/**
 * @brief このフレームに描く文字列を登録する
 * @param s 描く文字列
 * @param x8 書き始めの X (8 ピクセル単位)
 * @param y8 書き始めの Y (8 ピクセル単位)
 */
void TextPrinter_Print(const char* s, u32 x8, u32 y8) {
  if (gTextPrinter.count < MAX_STRING_COUNT) {
    gTextPrinter.strings[gTextPrinter.count] = (char*)s;
    gTextPrinter.x8[gTextPrinter.count] = x8;
    gTextPrinter.y8[gTextPrinter.count] = y8;
    gTextPrinter.progress[gTextPrinter.count] = -1;
    gTextPrinter.count++;
  }
}

/**
 * @brief 文字列の先頭から count 文字だけを描くように登録する, 1 文字ずつ出す演出に使う
 * @param s 描く文字列
 * @param x8 書き始めの X (8 ピクセル単位)
 * @param y8 書き始めの Y (8 ピクセル単位)
 * @param count 描く文字数
 */
void TextPrinter_PrintPartial(const char* s, u32 x8, u32 y8, u16 count) {
  if (gTextPrinter.count < MAX_STRING_COUNT) {
    gTextPrinter.strings[gTextPrinter.count] = (char*)s;
    gTextPrinter.x8[gTextPrinter.count] = x8;
    gTextPrinter.y8[gTextPrinter.count] = y8;
    gTextPrinter.progress[gTextPrinter.count] = count;
    gTextPrinter.count++;
  }
}

/**
 * @brief 文字列のうち rowStart 行目から rowEnd 行目の手前までを描くように登録する
 * @param s 描く文字列
 * @param x8 書き始めの X (8 ピクセル単位)
 * @param y8 書き始めの Y (8 ピクセル単位)
 * @param rowStart 描き始める行
 * @param rowEnd 描き終える行 (この行は含まない)
 */
void TextPrinter_PrintRows(const char* s, u32 x8, u32 y8, u16 rowStart, u16 rowEnd) {
  if (gTextPrinter.count < MAX_STRING_COUNT) {
    u16 line = 0;
    for (; (line < rowStart) && (*s < CHAR_NEXT); s++) {
      if (*s == CHAR_LF) line++;
    }

    if (*s < CHAR_NEXT) {
      u16 len;
      gTextPrinter.strings[gTextPrinter.count] = (char*)s;
      gTextPrinter.x8[gTextPrinter.count] = x8;
      gTextPrinter.y8[gTextPrinter.count] = y8;

      len = 0;
      for (; (line < rowEnd) && (*s < CHAR_NEXT); s++) {
        if (*s == CHAR_VARIABLE) len += String_GetLength(gTextPrinter.insertedText);
        if (*s < CHAR_KANJI) len++;
        if (*s == CHAR_LF) line++;
      }
      gTextPrinter.progress[gTextPrinter.count] = len;
      gTextPrinter.count++;
    }
  }
}

/**
 * @brief 文字列の先頭から skipBytesize 文字を読み飛ばす (漢字は 2 バイトで 1 文字と数える)
 * @param s 読み飛ばす文字列
 * @param skipBytesize 読み飛ばす文字数
 * @return 読み飛ばした先
 */
char* String_Skip(char* s, s32 skipBytesize) {
  for (; (*s < CHAR_NEXT) && (skipBytesize != 0); s++) {
    if (*s < CHAR_KANJI) {
      skipBytesize--;

    } else if (*s == CHAR_KANJI) {
      s++;
      skipBytesize--;

    } else if (*s < CHAR_VARIABLE) {
      s++;
    }
  }
  return s;
}

/**
 * @brief JIS のフォントで文字列を BG0 のマップに直接書く, グリフの割り当てを使わず, 英小文字は大文字で出す
 * @param s 描く文字列
 * @param x8 書き始めの X (8 ピクセル単位)
 * @param y8 書き始めの Y (8 ピクセル単位)
 * @note 0x080E9CB4
 */
void TextPrinter_PrintJIS(const char* s, u32 x8, u32 y8) {
  u16* dst = gTextPrinter.tilemap;
  if (y8 < 32) {
    dst = &dst[x8 + (y8 * 32)];
    while (*s != 0) {
      if (x8 > 31) return;

      if (*s < ASCII_a) {
        *dst++ = (ASCII_TILEID - 32) + *s++;  // 0..96: ASCII -> そのまま表示する (0..32 は来ないことを前提とする)
      } else if (*s < JIS_KANA) {
        *dst++ = ((ASCII_TILEID - 32) - 32) + *s++;  // 97..159: ASCII小文字 -> 大文字として表示する
      } else {
        *dst++ = (JIS_KANA_TILEID - 160) + *s++;  // 160..255: JISカナ -> そのまま表示する
      }
    }
  }
}

/**
 * @brief ミニゲームのスコアを符号付きの 10 進数で, 最後の桁を x8 に揃えて描く
 * @param score 描くスコア
 * @param x8 最後の桁の X (8 ピクセル単位)
 * @param y8 Y (8 ピクセル単位)
 * @note 0x080E9D04
 */
void TextPrinter_PrintMinigameScore(s32 score, u16 x8, u16 y8) {
  s16 i;
  char s[17];  // 符号 + 15桁 + 終端
  s32 val = score;
  if (score < 0) val = -score;
  s[16] = '\0';

  for (i = 15; i > 0; i--) {
    s[i] = '0' + (val % 10);
    if (val < 10) break;
    val /= 10;
  }
  if (score < 0) s[--i] = '-';  // sign
  TextPrinter_PrintJIS(&s[i], x8 - 15 + i, y8);
};

/**
 * @brief 値を digits 桁の 16 進数の文字列にして TextPrinter_PrintJIS で描く
 * @param value 描く値
 * @param x8 書き始めの X (8 ピクセル単位)
 * @param y8 Y (8 ピクセル単位)
 * @param digits 桁数 (上位の桁は 0 で埋める)
 * @note 0x080E9D94
 */
// 残差は 7 命令, 原典は桁の文字を '9' と比べる前に & 0xFF し, x8 を ip に置くなどレジスタを多く使う, digits を u16 にしてから s16 にする 2 段の変換が残る
// 試済: 添字を s16 の変数にする, (s16) キャスト, 桁の値を u8/s32/u32 の変数にする, % 16, while (--i >= 0), 未: 桁の変換を inline に分ける
NON_MATCH void UNUSED TextPrinter_PrintHex(u32 value, u16 x8, u16 y8, u16 digits) {
#ifdef NONMATCHING_C
  s16 i;
  char s[16];
  s[(s16)digits] = '\0';
  for (i = digits - 1; i >= 0; i--) {
    s[i] = '0' + (value & 0xF);
    if (s[i] > '9') s[i] = 'A' - 10 + (value & 0xF);
    value >>= 4;
  }
  TextPrinter_PrintJIS(s, x8, y8);
#else
  INCFUNC("asm/func/TextPrinter_PrintHex.inc");
#endif
}

// 0x080E9E00
// 文字列の先頭から len 文字ぶんを BG0 に描き, 描き残した文字数を返す
static s32 TextPrinter_DrawString(u8 x8, u8 y8, char* s, u16 len) {
  u8 startX8 = x8;
  u16* dst = (u16*)gTextPrinter.tilemap + (y8 * 32 + x8);
  u16* lineHead = dst;
  u16 style = 0;

  for (; (*s < CHAR_NEXT) && (len != 0); s++) {
    Glyph c;
    if (*s < CHAR_KANJI) {
      c = *s | style;
    } else if (*s == CHAR_KANJI) {
      s++;
      c = (*s + CHAR_KANJI) | style;
    } else {
      if (*s == CHAR_RED_END) {
        style = 0;
      } else if (*s == CHAR_RED) {
        style = 0x200;
      } else if (*s == CHAR_BIG) {
        s++;
        style = ((*s + gTextPrinter.fontBigPalID) << 12) | 0x400;
      } else if (*s == CHAR_LF) {
        lineHead += 64;
        dst = lineHead;
        y8 += 2;
        x8 = startX8;
      } else if (*s == CHAR_VARIABLE) {
        u16 rest = TextPrinter_DrawString(x8, y8, gTextPrinter.insertedText, len);
        if (rest == 0) break;
        dst += len - rest;
        x8 += len - rest;
        len = rest;
      } else if (*s < CHAR_VARIABLE) {
        s++;
      }
      continue;
    }

    if ((u8)(x8 - gTextPrinter.area.x) >= gTextPrinter.area.w || (u8)(y8 - gTextPrinter.area.y) >= gTextPrinter.area.h) {
      dst++;
      x8++;
      if (c > 0x3FF) {
        dst++;
        x8++;
      }
    } else {
      GlyphNode* node = TextPrinter_AllocGlyph(c);
      if (node == NULL) break;
      node->c = c;
      dst[32] = (dst[0] = (c & 0xF000) | (node->tileID & 0xFFF)) + 1;
      dst++;
      x8++;
      if (c > 0x3FF) {
        c |= 0x800;
        node = TextPrinter_AllocGlyph(c);
        if (node == NULL) break;
        node->c = c;
        dst[32] = (dst[0] = (c & 0xF000) | (node->tileID & 0xFFF)) + 1;
        dst++;
        x8++;
      }
    }
    len--;
  }
  return len;
}

// 文字のグリフを割り当てる, 使用中かキャッシュに同じ文字があればそれを使い回す
// 0x080E9FE0
static GlyphNode* TextPrinter_AllocGlyph(Glyph glyph) {
  GlyphNode* node;

  {
    // このフレームで使用が確定している文字の中に、同じ文字があればそれを返す
    node = gTextPrinter.active;
    while (node != NULL) {
      if ((glyph & 0xFFF) == (node->c & 0xFFF)) return node;
      node = node->next;
    }
  }
  {
    // キャッシュ(前フレームで使用した文字)の中に、同じ文字があればそれを active に移動して返す
    void* tail = &gTextPrinter.cache;
    node = gTextPrinter.cache;
    while (node != NULL) {
      if ((glyph & 0xFFF) == (node->c & 0xFFF)) {
        *((GlyphNode**)tail) = node->next;
        node->next = gTextPrinter.active;
        gTextPrinter.active = node;
        return node;
      }
      tail = node;
      node = node->next;
    }
  }

  // バッファに空きがないなら、キャッシュを解放して空きを作る
  if (gTextPrinter.freelist == NULL) {
    gTextPrinter.freelist = gTextPrinter.cache;
    if (gTextPrinter.cache == NULL) return NULL;  // キャッシュを解放しても空きがない場合は失敗
    gTextPrinter.cache = NULL;                    // キャッシュを解放
  }

  node = gTextPrinter.freelist;
  gTextPrinter.freelist = node->next;
  node->next = gTextPrinter.active;
  gTextPrinter.active = node;
  node->tileID |= GLYPH_TILE_NOT_LOADED;
  return node;
}
