#include "phantom_icon.h"

#include "entity.h"
#include "gfx.h"
#include "global.h"
#include "oam.h"
#include "renderer.h"

// ファントムのミニゲームで、残機を表す顔アイコンのスプライト
// 他のミニゲームのアイコンは、vfx/minigame.c で実装されており、なぜファントムのアイコンだけ実装が別かは今の所は不明

static void RenderTask_PhantomIcon(PhantomIconSprite*, Viewport*);

/**
 * @brief Create phantom face icon for Minigame HP
 * @param s ChipIcon sprite
 * @param coord 表示する座標 (PhantomMinigameState.iconCoords のどれか)
 * @param shape 0x0000001
 * @param tilenum Tile Number for Chip icon
 * @note Called on Phantom minigame only in Zero3
 */
void CreatePhantomIcon(PhantomIconSprite* s, Coords32* coord, u8 shape, u16 tilenum) {
  SetTaskCallback(&s->node, RenderTask_PhantomIcon);
  (s->oam).bpp = 0;
  (s->oam).paletteNum = 0;
  (s->oam).pad[0] = 0, (s->oam).pad[1] = 0;
  (s->oam).mosaic = 1;
  (s->oam).priority = 2;
  (s->oam).objMode = 0;
  s->coord = coord;
  (s->oam).shape = (shape >> 2);
  (s->oam).size = shape & 3;
  (s->oam).tileNum = tilenum;
  (s->oam).affineMode = 0;
  (s->oam).matrixNum = 0;
  (s->oam).x = 0, (s->oam).y = 0;
}

// Only used in Phantom minigame
// 0x08004D80
// 残機の顔アイコンを 1 つ, 画面に入っているときだけ OAM に書く
// 命令の並びは一致, 残差はレジスタだけ (原典は vp を r3, 座標を r2, y を r6 に置く, こちらは vp が r6)
// 試済: y / x を s16 (範囲判定が 16 ビットに畳まれる) と (s16) で受けた s32, 座標を局所変数, 宣言の位置と順, buf の終わりを局所変数に置く (基準が gOamManager+1024 になり悪化), 未: Tier C の残り
NON_MATCH static void RenderTask_PhantomIcon(PhantomIconSprite* s, Viewport* vp) {
#ifdef NONMATCHING_C
  if (gOamManager.next < &gOamManager.buf[ARRAY_COUNT(gOamManager.buf)]) {
    s32 y = (s16)((s->coord->y - (vp->topLeft).y) >> 8);
    if ((y >= -64) && (y < DISPLAY_HEIGHT)) {
      s32 x = (s16)((s->coord->x - (vp->topLeft).x) >> 8);
      if ((x >= -128) && (x < DISPLAY_WIDTH)) {
        u32* oam = (u32*)gOamManager.next;
        oam[0] = *(u32*)&s->oam;
        oam[0] |= (y & 0xFF) | ((s->oam).shape << 14) | ((x & 0x1FF) << 16) | ((s->oam).pad[0] << 28) | ((s->oam).pad[1] << 29) | ((s->oam).size << 30);
        ((u16*)oam)[2] = *(u16*)((u8*)&s->oam + 4);
        ((u16*)oam)[2] |= (s->oam).tileNum;
        gOamManager.next = &gOamManager.next[1];
      }
    }
  }
#else
  INCFUNC("asm/func/RenderTask_PhantomIcon.inc");
#endif
}
