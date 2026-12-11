#include "palette.h"

#include "gfx.h"
#include "global.h"
#include "graphic.h"

PaletteManager gPaletteManager;

void InitPaletteManager(void) {
  DmaFill32(3, 0, &gPaletteManager, PLTT_SIZE);
  DmaCopy32(3, &gPaletteManager, PLTT, PLTT_SIZE);
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
  gPaletteManager.unk_406 = 0;
  gPaletteManager.post_process = NULL;
}

static void FadeBlack(u32* src, u32* dst, u32 lv, u32* mask);
static void FadeWhite(u32* src, u32* dst, u32* fades, u32* mask);
static void FadeColor(u32* src, u32* dst, u32* fades, u32* mask);

// 0x08003B24
void FlushPalette(void) {
  u32 mask[3];
  u32 fadeval[6];  // [R1, G1, B1, R2, G2, B2]
  PaletteManager* pman = &gPaletteManager;

  // mask for ((RGB555 << 16) | RGB555)
  mask[0] = (0x1F << 16) | 0x1F;                  // Red
  mask[1] = ((0x1F << 5) << 16) | (0x1F << 5);    // Green
  mask[2] = ((0x1F << 10) << 16) | (0x1F << 10);  // Blue

  if (pman->filter[0] == pman->filter[1]) {  // R と G のFadeレベルが同じなら、単一フェードとして扱う
    if (pman->filter[0] == 0x20) {
      DmaCopy32(3, pman->buf, PLTT, PLTT_SIZE);
    } else if (pman->filter[0] < 0x20) {
      FadeBlack((u32*)pman->buf, (u32*)PLTT, pman->filter[0], mask);
    } else {
      fadeval[0] = 0x40 - pman->filter[0];
      fadeval[1] = (pman->filter[0] - 0x21) | ((pman->filter[0] - 0x21) << 16);
      FadeWhite((u32*)pman->buf, (u32*)PLTT, fadeval, mask);
    }
  } else {
    if (pman->filter[0] < 0x21) {
      fadeval[0] = pman->filter[0];
      fadeval[3] = 0;
    } else {
      fadeval[0] = 0x40 - pman->filter[0];
      fadeval[3] = (pman->filter[0] - 0x21) | ((pman->filter[0] - 0x21) << 16);
    }

    if (pman->filter[1] < 0x21) {
      fadeval[1] = pman->filter[1];
      fadeval[4] = 0;
    } else {
      fadeval[1] = 0x40 - pman->filter[1];
      fadeval[4] = (pman->filter[1] - 0x21) | ((pman->filter[1] - 0x21) << 16);
    }

    if (pman->filter[2] < 0x21) {
      fadeval[2] = pman->filter[2];
      fadeval[5] = 0;
    } else {
      fadeval[2] = 0x40 - pman->filter[2];
      fadeval[5] = (pman->filter[2] - 0x21) | ((pman->filter[2] - 0x21) << 16);
    }
    FadeColor((u32*)gPaletteManager.buf, (u32*)PLTT, fadeval, mask);
  }

  {
    PaletteManager* pman = &gPaletteManager;
    if (pman->unk_406 != 0) {
      DmaFill16(3, 0xFFFF, PLTT + pman->unk_404, pman->unk_406);
      pman->unk_406 = 0;
    }
    if (pman->post_process != NULL) {
      pman->post_process();
    }
  }
}

/**
 * @fn void LoadPalette(Palette* p, u32 ofs)
 * @brief Palette構造体の示すパレットを gPaletteManager.buf に転送する
 * @note 0x08003C98
 */
void LoadPalette(const Palette* p, u32 ofs) {
  if (p->size != 0) {
    ofs += (p->dst << 5);
    if (p->lz77) {
      LZ77UnCompWram(SELF_REL_PTR(&p->src), (u8*)&gPaletteManager.buf + ofs);
    } else {
      DmaCopy32(3, SELF_REL_PTR(&p->src), (u8*)&gPaletteManager.buf + ofs, p->size);
    }
  }
}

/**
 * @brief パレット 512 色ぶんの R, G, B をそれぞれ lv/32 倍に暗くして dst に書き込む
 * @note 0x08003CF0
 * @note 手書きのアセンブリ, ループ末尾の subs の結果を cmp なしで bpl が使い, dst を lr に退避しているので agbcc では一致しない
 * @param src 元のパレット, 1 つの u32 に RGB555 の色が 2 つ入っている (256 要素)
 * @param dst 書き込み先のパレット, src と同じ形式
 * @param lv 明るさ (0: 真っ黒 .. 0x1F: ほぼ元の色)
 * @param mask u32 の中の 2 色ぶんの成分を取り出すマスク, [0] = R, [1] = G, [2] = B
 */
NAKED static void FadeBlack(u32* src, u32* dst, u32 lv, u32* mask) { INCFUNC("asm/func/FadeBlack.inc"); }

// 手書きのアセンブリ, ループ内で push {r0, r1, r7} し, subs の結果を cmp なしで bpl が使うので agbcc では一致しない
NAKED static void FadeWhite(u32* src, u32* dst, u32* fades, u32* mask) { INCFUNC("asm/func/FadeWhite.inc"); }

// 0x08003D84
// 手書きのアセンブリ, ループ内で push {r0, r1, r7} し, subs の結果を cmp なしで bpl が使うので agbcc では一致しない
NAKED static void FadeColor(u32* src, u32* dst, u32* fades, u32* mask) { INCFUNC("asm/func/FadeColor.inc"); }
