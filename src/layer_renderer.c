#include "layer_renderer.h"

#include "bg.h"
#include "global.h"
#include "world.h"

// タイルで構成されたステージレイヤを実際のGBAタイルとして描画するための処理
// ついでに ステージレイヤ のオフセット値を GBAの BGOFS として書き込む処理も

/**
 * @param lefttop 画面左上のワールド座標(ピクセル単位)
 * @param dst 描画先のBGマップのアドレス を渡しているけど、　LayerRenderer_ScrollChunks などの描画関数側で渡すようにしたのか、この引数は使われておらず意味ない
 */
void LayerRenderer_Reset(LayerRenderer* l, PixelCoords* lefttop, void* dst, Tile* tiledata, Chunk* chunks, const ChunkLayout* map) {
  (l->drawnTopLeft).x = lefttop->x, (l->drawnTopLeft).y = lefttop->y;
  l->tiledata = tiledata;
  l->chunks = chunks;
  l->layout = map;
  l->bgofs[0] = lefttop->x & 0x1FF, l->bgofs[1] = lefttop->y & 0x1FF;
}

/**
 * @brief スクロールで新しく見えた列と行のタイルだけを, レイヤのチャンクから BG マップに描き足し, スクロール値を更新する
 * @param l 描画内容
 * @param lefttop 画面左上のワールド座標(ピクセル単位)
 * @param dst 描画先のBGマップのVRAMアドレス, e.g. 0x6000800
 * @note MAP_LAYER_1, MAP_LAYER_2 用, スクロール量が大きいときは LayerRenderer_RedrawChunks で全体を描き直す
 * @note 0x080050B0
 */
// 命令数は一致 (607), 先頭 190 命令も一致, 残差は 2 つ目のチャンクの境目の (i - 10) + ty の計算の順と割り当て (他の NON_MATCH と同じ症状)
// 列と行の起点は PixelCoords, 0 未満の切り詰めは if (v < 0) v = 0, 番地は ((py << 2) & 0x3C0) + ((px >> 3) & 0x1E)
NON_MATCH void LayerRenderer_ScrollChunks(LayerRenderer* l, PixelCoords* lefttop, BgMapEntry* dst) {
#ifdef NONMATCHING_C
  PixelCoords col, row;
  u32 skip = 0;
  const u8* chunkId;
  TileID* src;
  s16 tx, ty, i;

  // 前回描いた位置 (l->drawnTopLeft) から x が 16 ピクセルの境目をまたいだら, 新しく見えた列を描く
  if ((lefttop->x & 0x10) != ((l->drawnTopLeft).x & 0x10)) {
    if (lefttop->x > (l->drawnTopLeft).x) {
      // 右へ進んだ, 画面の右端から 2 タイル先の列を, 1 タイル上から描く
      col.x = lefttop->x + 272;
      col.y = lefttop->y - 16;
    } else {
      // 左へ進んだ, 画面の左端から 2 タイル手前の列を, 1 タイル上から描く
      col.x = lefttop->x - 32;
      col.y = lefttop->y - 16;
    }
  } else {
    skip = 1;
  }
  // y が 16 ピクセルの境目をまたいだら, 新しく見えた行を描く
  if ((lefttop->y & 0x10) != ((l->drawnTopLeft).y & 0x10)) {
    if (lefttop->y > (l->drawnTopLeft).y) {
      row.x = lefttop->x - 32;
      // 下へ進んだ, 画面の下端から 1 タイル先の行を, 2 タイル左から描く
      row.y = lefttop->y + 176;
    } else {
      row.x = lefttop->x - 32;
      // 上へ進んだ, 画面の上端から 1 タイル手前の行を, 2 タイル左から描く
      row.y = lefttop->y - 16;
    }
  } else {
    skip |= 2;
  }
  // ステージの左端と上端より外は描かない
  if (col.x < 0) {
    col.x = 0;
  }
  if (col.y < 0) {
    col.y = 0;
  }
  if (row.x < 0) {
    row.x = 0;
  }
  if (row.y < 0) {
    row.y = 0;
  }

  // 新しく見えた列
  if (!(skip & 1)) {
    // 描き始めの位置があるチャンク (1 チャンク = 240x160 ピクセル = 15x10 タイル) と, その中のタイルの位置 (tx, ty), チャンクマップの本体は ChunkLayout の直後から
    chunkId = (const u8*)(l->layout + 1) + col.x / 240 + (col.y / 160) * l->layout->stride;
    tx = (col.x % 240) >> 4;
    ty = (col.y % 160) >> 4;
    src = &l->chunks[*chunkId][tx] + ty * 15;
    // 列は縦に 13 タイル, 縦に並んだチャンク 3 つから描く, 1 つ目は ty 行目から
    for (i = 0; i < 10 - ty; i++) {
      s16 py = col.y + i * 16;
      u32* tile = (u32*)l->tiledata[*src];
      // BG マップ (32x32 エントリの画面を横に 2 枚並べた 64x32) の, この 16x16 タイルの左上のエントリ, x が 256 ピクセル以上なら 2 枚目の画面 (2KB 先)
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((col.x >> 3) & 0x1E)] + (col.x & 0x100) * 2;
      // 16x16 タイルの上の 8x8 タイル 2 つを書き, その 1 行下 (32 エントリ先) に下の 2 つを書く
      p[0] = tile[0];
      p[16] = tile[1];
      // チャンクの中で 1 行下へ (チャンクは横 15 タイル)
      src += 15;
    }
    // 下のチャンクへ, i - (10 - ty) がそのチャンクの中での行
    chunkId += l->layout->stride;
    src = &l->chunks[*chunkId][tx];
    for (; i <= 12 && i - (10 - ty) <= 9; i++) {
      s16 py = col.y + i * 16;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((col.x >> 3) & 0x1E)] + (col.x & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src += 15;
    }
    chunkId += l->layout->stride;
    src = &l->chunks[*chunkId][tx];
    for (; i <= 12; i++) {
      s16 py = col.y + i * 16;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((col.x >> 3) & 0x1E)] + (col.x & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src += 15;
    }
  }

  // 新しく見えた行
  if (!(skip & 2)) {
    chunkId = (const u8*)(l->layout + 1) + row.x / 240 + (row.y / 160) * l->layout->stride;
    tx = (row.x % 240) >> 4;
    ty = (row.y % 160) >> 4;
    src = &l->chunks[*chunkId][tx] + ty * 15;
    // 行は横に 20 タイル, 横に並んだチャンク 3 つから描く, 1 つ目は tx 列目から
    for (i = 0; i < 15 - tx; i++) {
      s16 px = row.x + i * 16;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((row.y << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
    // 右のチャンクへ, i - (15 - tx) がそのチャンクの中での列
    chunkId++;
    src = &l->chunks[*chunkId][ty * 15];
    for (; i <= 19 && i - (15 - tx) <= 14; i++) {
      s16 px = row.x + i * 16;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((row.y << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
    // さらに右のチャンク
    src = &l->chunks[chunkId[1]][ty * 15];
    for (; i <= 19; i++) {
      s16 px = row.x + i * 16;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((row.y << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
  }

  // BG のスクロール値 (512 ピクセルで折り返す) と, 次に比べるための今の位置
  l->bgofs[0] = lefttop->x & 0x1FF;
  l->bgofs[1] = lefttop->y & 0x1FF;
  (l->drawnTopLeft).x = lefttop->x;
  (l->drawnTopLeft).y = lefttop->y;
#else
  INCFUNC("asm/func/LayerRenderer_ScrollChunks.inc");
#endif
}

// チャンク 1 つ (15x10 タイル) を BG マップの左上から描く
static void UNUSED LayerRenderer_DrawChunk(BgMapEntry* dst, Tile* tiles, TileID* chunk) {
  s16 i, j;
  for (i = 0; i < 10; i++) {
    for (j = 0; j < 15; j++) {
      // 16x16 タイル 1 つは BG マップの 2x2 エントリ, 1 行 32 エントリなので 1 段は 64 エントリ
      u32* p = (u32*)&dst[i * 64 + j * 2];
      // 16x16 タイルの上の 8x8 タイル 2 つを書き, その 1 行下 (32 エントリ先) に下の 2 つを書く
      p[0] = *(u32*)&tiles[chunk[i * 15 + j]][0];
      p[16] = *(u32*)&tiles[chunk[i * 15 + j]][2];
    }
  }
}

// チャンク 1 つ (15x10 タイル) を BG マップの左上から描き, 1 スクリーン (16x16 タイル) の残りを空にする
// 残差は行の末尾に入れる 0 がループの外 (r9) に出されること, 原典は 0 をループ内で作り MemFill32 の値にも使い回す, Tier A の一部 (p の持ち方, 0 の書き方, CpuFastFill / MemFill32) は試済
// 未: 0 をループの外に出させない形 (loop.c の movable 判定), Tier C
NON_MATCH static void UNUSED LayerRenderer_DrawChunkAndClearRest(BgMapEntry* dst, Tile* tiles, TileID* chunk) {
#ifdef NONMATCHING_C
  s16 i, j;
  for (i = 0; i < 10; i++) {
    for (j = 0; j < 15; j++) {
      // 16x16 タイル 1 つは BG マップの 2x2 エントリ, 1 行 32 エントリなので 1 段は 64 エントリ
      u32* p = (u32*)&dst[i * 64 + j * 2];
      // 16x16 タイルの上の 8x8 タイル 2 つを書き, その 1 行下 (32 エントリ先) に下の 2 つを書く
      p[0] = *(u32*)&tiles[chunk[i * 15 + j]][0];
      p[16] = *(u32*)&tiles[chunk[i * 15 + j]][2];
    }
    // 画面の 16 列目は空にする
    *(u32*)&dst[i * 64 + j * 2] = 0;
    *(u32*)&dst[i * 64 + j * 2 + 32] = 0;
  }
  // 残りの 6 段 (11 段目から 16 段目) を空にする
  MemFill32(0, &dst[10 * 64], 6 * 64 * 2);
#else
  INCFUNC("asm/func/LayerRenderer_DrawChunkAndClearRest.inc");
#endif
}

// 画面左上から 16x11 タイルぶんを, チャンク 2x2 から BG マップに描き, スクロール値を更新する (余白なしの LayerRenderer_RedrawChunks)
// 残差は割り当て (他の NON_MATCH と同じ症状), 先頭 45 命令と c.y の下位 16 ビットをスタックに写す命令列は一致
// 番地は ((py << 2) & 0x3C0) + ((px >> 3) & 0x1E) が原典の計算の形, col は宣言で 0 に初期化すると命令数が近づく
NON_MATCH static void UNUSED LayerRenderer_RedrawChunks16x11(LayerRenderer* l, PixelCoords* lefttop, BgMapEntry* dst) {
#ifdef NONMATCHING_C
  const u8* chunkId;
  PixelCoords c = *lefttop;
  TileID* src;
  s16 tx, ty;
  s16 row, rowStart, colStart;
  s16 col = 0;

  // 画面の左上があるチャンク (1 チャンク = 240x160 ピクセル = 15x10 タイル) と, その中のタイルの位置 (tx, ty), チャンクマップの本体は ChunkLayout の直後から
  chunkId = (const u8*)(l->layout + 1) + c.x / 240 + (c.y / 160) * l->layout->stride;
  tx = (c.x % 240) >> 4;
  ty = (c.y % 160) >> 4;
  src = &l->chunks[*chunkId][tx] + ty * 15;

  // 画面の 16x11 タイルは, 縦横 2x2 のチャンクにまたがる
  // 左上のチャンク
  for (row = 0; row < 10 - ty; row++) {
    s16 py = c.y + row * 16;
    for (col = 0; col < 15 - tx; col++) {
      s16 px = c.x + col * 16;
      u32* tile = (u32*)l->tiledata[*src];
      // BG マップ (32x32 エントリの画面を横に 2 枚並べた 64x32) の, この 16x16 タイルの左上のエントリ, x が 256 ピクセル以上なら 2 枚目の画面 (2KB 先)
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      // 16x16 タイルの上の 8x8 タイル 2 つを書き, その 1 行下 (32 エントリ先) に下の 2 つを書く
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
    // チャンクの中で次の行の先頭へ (チャンクは横 15 タイル)
    src += 15 - col;
  }

  // 右上のチャンク
  chunkId++;
  src = &l->chunks[*chunkId][ty * 15];
  // 左のチャンクで描いた列の続きから
  colStart = col;
  for (row = 0; row < 10 - ty; row++) {
    s16 py = c.y + row * 16;
    for (col = colStart; col <= 15; col++) {
      s16 px = c.x + col * 16;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
    src += 15 - (col - colStart);
  }

  // 左下のチャンク
  // 1 段下の左のチャンク
  chunkId = chunkId + l->layout->stride - 1;
  src = &l->chunks[*chunkId][tx];
  // 上のチャンクで描いた行の続きから
  rowStart = row;
  for (row = rowStart; row <= 10; row++) {
    s16 py = c.y + row * 16;
    for (col = 0; col < 15 - tx; col++) {
      s16 px = c.x + col * 16;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
    src += 15 - col;
  }

  // 右下のチャンク
  src = l->chunks[chunkId[1]];
  colStart = col;
  for (row = rowStart; row <= 10; row++) {
    s16 py = c.y + row * 16;
    for (col = colStart; col <= 15; col++) {
      s16 px = c.x + col * 16;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
    src += 15 - (col - colStart);
  }

  // BG のスクロール値 (512 ピクセルで折り返す) と, 次に比べるための今の位置
  l->bgofs[0] = lefttop->x & 0x1FF;
  l->bgofs[1] = lefttop->y & 0x1FF;
  (l->drawnTopLeft).x = lefttop->x;
  (l->drawnTopLeft).y = lefttop->y;
#else
  INCFUNC("asm/func/LayerRenderer_RedrawChunks16x11.inc");
#endif
}

/**
 * @brief 画面全体のタイルを, レイヤのチャンクから BG マップに描き直し, スクロール値を更新する
 * @param l 描画内容
 * @param lefttop 画面左上のワールド座標(ピクセル単位)
 * @param dst 描画先のBGマップのVRAMアドレス, e.g. 0x6000800
 * @note MAP_LAYER_1, MAP_LAYER_2 用, スクロール量が少しなら LayerRenderer_ScrollChunks で差分だけ描く
 * @note 0x08005A70
 */
// 命令数は 2 つ少ない (346 / 348), 先頭 64 命令は一致, 残差は l->chunks をスタックに保つかどうかなど割り当て, c をスタックに置く並び (chunkId を先に宣言) と分岐の形は一致
// 2 つ目のチャンクの境目は row - (10 - ty) / col - (15 - tx) と書く (row - 10 + ty だと fold が row + (ty - 10) に組み替える), col = 0 の初期化も原典どおり, 試済: map / chunks をローカルに取る位置
NON_MATCH void LayerRenderer_RedrawChunks(LayerRenderer* l, PixelCoords* lefttop, BgMapEntry* dst) {
#ifdef NONMATCHING_C
  const u8* chunkId;
  PixelCoords c;
  TileID* src;
  s16 tx, ty;
  s16 row, col, rowStart, colStart, cx, cy;

  // 画面の左上から 2 タイル左, 1 タイル上を起点にする (ステージの外は 0 に切り詰める)
  c = *lefttop;
  if (lefttop->x - 32 > 0) {
    c.x = lefttop->x - 32;
  } else {
    c.x = 0;
  }
  if (lefttop->y - 16 > 0) {
    c.y = lefttop->y - 16;
  } else {
    c.y = 0;
  }
  // 描き始めの位置があるチャンク (1 チャンク = 240x160 ピクセル = 15x10 タイル) と, その中のタイルの位置 (tx, ty), チャンクマップの本体は ChunkLayout の直後から
  chunkId = (const u8*)(l->layout + 1) + c.x / 240 + (c.y / 160) * l->layout->stride;
  tx = (c.x % 240) >> 4;
  ty = (c.y % 160) >> 4;
  src = &l->chunks[*chunkId][tx] + ty * 15;
  rowStart = 0;
  colStart = 0;
  col = 0;
  // チャンク 3x3 を左上から順に, 横 20, 縦 13 タイルの範囲に入る分だけ描く
  for (cy = 0; cy < 3; cy++) {
    for (cx = 0; cx < 3; cx++) {
      for (row = rowStart;; row++) {
        s16 py;
        // 1 段目のチャンクは ty 行目から, 2 段目は row - (10 - ty) がそのチャンクの中での行
        if (cy == 0) {
          if (row >= 10 - ty) break;
        } else if (cy == 1) {
          if (row > 12 || row - (10 - ty) > 9) break;
        } else {
          if (row > 12) break;
        }
        py = c.y + row * 16;
        for (col = colStart;; col++) {
          s16 px;
          u32* tile;
          u32* p;
          // 1 列目のチャンクは tx 列目から, 2 列目は col - (15 - tx) がそのチャンクの中での列
          if (cx == 0) {
            if (col >= 15 - tx) break;
          } else if (cx == 1) {
            if (col > 19 || col - (15 - tx) > 14) break;
          } else {
            if (col > 19) break;
          }
          px = c.x + col * 16;
          tile = (u32*)l->tiledata[*src];
          // BG マップ (32x32 エントリの画面を横に 2 枚並べた 64x32) の, この 16x16 タイルの左上のエントリ, x が 256 ピクセル以上なら 2 枚目の画面 (2KB 先)
          p = (u32*)&dst[((py >> 4) & 0xF) * 64 + ((px >> 4) & 0xF) * 2] + (px & 0x100) * 2;
          // 16x16 タイルの上の 8x8 タイル 2 つを書き, その 1 行下 (32 エントリ先) に下の 2 つを書く
          p[0] = tile[0];
          p[16] = tile[1];
          src++;
        }
        // チャンクの中で次の行の, 描き始めの列へ (チャンクは横 15 タイル)
        src += 15 - (col - colStart);
      }
      // 右のチャンクは, ここまでに描いた列の続きから
      colStart = col;
      if (cx == 2) break;
      chunkId++;
      // 1 段目のチャンクは ty 行目から読む
      if (cy == 0) {
        src = &l->chunks[*chunkId][ty * 15];
      } else {
        src = l->chunks[*chunkId];
      }
    }
    if (cy == 2) break;
    // 1 段下の左端のチャンクへ, 行はここまでに描いた行の続きから
    chunkId = chunkId + l->layout->stride - 2;
    src = &l->chunks[*chunkId][tx];
    rowStart = row;
    colStart = 0;
  }
  // BG のスクロール値 (512 ピクセルで折り返す) と, 次に比べるための今の位置
  l->bgofs[0] = lefttop->x & 0x1FF;
  l->bgofs[1] = lefttop->y & 0x1FF;
  (l->drawnTopLeft).x = lefttop->x;
  (l->drawnTopLeft).y = lefttop->y;
#else
  INCFUNC("asm/func/LayerRenderer_RedrawChunks.inc");
#endif
}

// rect (タイル単位の x, y, 幅, 高さ) の範囲を, レイヤのチャンクから BG マップに描く
// 命令数は一致 (563), 残差は足し算の左右 (rect->x + col, 画面のずれ + 番地) と割り当て
// 先頭の位置は RedrawChunks などと同じ 1 つの式, タイル単位からピクセル単位へはシフト (<< 4) で書く (* 16 だと fold が (y + row) * 16 にまとめる)
NON_MATCH static void UNUSED LayerRenderer_DrawChunkRect(LayerRenderer* l, TileShift* rect, BgMapEntry* dst) {
#ifdef NONMATCHING_C
  const u8* chunkId;
  TileID* src;
  s16 tx, ty;
  s16 row, col, rowStart, colStart;

  // rect の左上があるチャンク (1 チャンク = 15x10 タイル) と, その中のタイルの位置 (tx, ty)
  chunkId = (const u8*)(l->layout + 1) + rect->x / 15 + (rect->y / 10) * l->layout->stride;
  tx = rect->x % 15;
  ty = rect->y % 10;
  src = &l->chunks[*chunkId][tx] + ty * 15;
  row = 0;
  col = 0;

  // rect は縦横 2x2 のチャンクにまたがる, どのチャンクも rect の幅と高さを超えない分だけ描く
  // 左上のチャンク
  for (row = 0; row < 10 - ty && row < rect->height; row++) {
    // rect の左上から row タイル下, col タイル右のピクセル位置
    s16 py = (rect->y << 4) + row * 16;
    for (col = 0; col < 15 - tx && col < rect->width; col++) {
      s16 px = (rect->x + col) << 4;
      u32* tile = (u32*)l->tiledata[*src];
      // BG マップ (32x32 エントリの画面を横に 2 枚並べた 64x32) の, この 16x16 タイルの左上のエントリ, x が 256 ピクセル以上なら 2 枚目の画面 (2KB 先)
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      // 16x16 タイルの上の 8x8 タイル 2 つを書き, その 1 行下 (32 エントリ先) に下の 2 つを書く
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
    // チャンクの中で次の行の先頭へ (チャンクは横 15 タイル)
    src += 15 - col;
  }

  // 右上のチャンク
  chunkId++;
  src = &l->chunks[*chunkId][ty * 15];
  // 左のチャンクで描いた列の続きから
  colStart = col;
  for (row = 0; row < 10 - ty && row < rect->height; row++) {
    s16 py = (rect->y << 4) + row * 16;
    for (col = colStart; col < rect->width; col++) {
      s16 px = (rect->x + col) << 4;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
    src += 15 - (col - colStart);
  }

  // 左下のチャンク
  // 1 段下の左のチャンク
  chunkId = chunkId + l->layout->stride - 1;
  src = &l->chunks[*chunkId][tx];
  // 上のチャンクで描いた行の続きから
  rowStart = row;
  for (row = rowStart; row < rect->height; row++) {
    s16 py = (rect->y << 4) + row * 16;
    for (col = 0; col < 15 - tx && col < rect->width; col++) {
      s16 px = (rect->x + col) << 4;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
    src += 15 - col;
  }

  // 右下のチャンク
  src = l->chunks[chunkId[1]];
  colStart = col;
  for (row = rowStart; row < rect->height; row++) {
    s16 py = (rect->y << 4) + row * 16;
    for (col = colStart; col < rect->width; col++) {
      s16 px = (rect->x + col) << 4;
      u32* tile = (u32*)l->tiledata[*src];
      u32* p = (u32*)&dst[((py << 2) & 0x3C0) + ((px >> 3) & 0x1E)] + (px & 0x100) * 2;
      p[0] = tile[0];
      p[16] = tile[1];
      src++;
    }
    src += 15 - (col - colStart);
  }
#else
  INCFUNC("asm/func/LayerRenderer_DrawChunkRect.inc");
#endif
}

// LayerRenderer_Reset と同じ設定をしてから LayerRenderer_RedrawChunksAffine と同じ描画をする
// 命令列は一致, 残差はスタックの置き場所の順のみ (原典は l->chunks / l->layout の値が一番前, こちらは rowStart / colStart などの後)
// こちらはループ内の l->layout の読み込みを loop.c が外に出して新しい疑似レジスタにするので番号が大きい, 原典はそれより前 (GCSE) で先頭の値を使い回していたと思われる, 試済: 本体で引数 chunks / map を使う, LayerRenderer_Reset を inline にして呼ぶ
NON_MATCH static void UNUSED LayerRenderer_ResetRedrawChunksAffine(LayerRenderer* l, PixelCoords* lefttop, u16* dst, Tile* tiles, Chunk* chunks, const ChunkLayout* map) {
#ifdef NONMATCHING_C
  const u8* chunkId;
  PixelCoords c;
  TileID* src;
  s16 tx, ty;
  s16 row, col, rowStart, colStart, cx, cy;

  (l->drawnTopLeft).x = lefttop->x, (l->drawnTopLeft).y = lefttop->y;
  l->tiledata = tiles;
  l->chunks = chunks;
  l->layout = map;
  l->bgofs[0] = lefttop->x & 0x1FF, l->bgofs[1] = lefttop->y & 0x1FF;
  // 画面の左上から 1 タイル左上を起点にする (ステージの外は 0 に切り詰める)
  if (lefttop->x - 16 > 0) {
    c.x = lefttop->x - 16;
  } else {
    c.x = 0;
  }
  if (lefttop->y - 16 > 0) {
    c.y = lefttop->y - 16;
  } else {
    c.y = 0;
  }
  // 描き始めの位置があるチャンク (1 チャンク = 240x160 ピクセル = 15x10 タイル) と, その中のタイルの位置 (tx, ty), チャンクマップの本体は ChunkLayout の直後から
  chunkId = (const u8*)(l->layout + 1) + c.x / 240 + (c.y / 160) * l->layout->stride;
  tx = (c.x % 240) >> 4;
  ty = (c.y % 160) >> 4;
  src = &l->chunks[*chunkId][tx] + ty * 15;
  // 起点をタイル単位にする, マップの上での位置になる
  c.x >>= 4;
  c.y >>= 4;
  rowStart = 0;
  colStart = 0;
  col = 0;
  // チャンク 3x3 を左上から順に, 横 20, 縦 13 タイルの範囲に入る分だけ描く
  for (cy = 0; cy < 3; cy++) {
    for (cx = 0; cx < 3; cx++) {
      for (row = rowStart;; row++) {
        s16 py;
        // 1 段目のチャンクは ty 行目から, 2 段目は row - (10 - ty) がそのチャンクの中での行
        if (cy == 0) {
          if (row >= 10 - ty) break;
        } else if (cy == 1) {
          if (row > 12 || row - (10 - ty) > 9) break;
        } else {
          if (row > 12) break;
        }
        // マップは 32x32 タイルで折り返す
        py = (c.y + row) & 0x1F;
        for (col = colStart;; col++) {
          s16 px;
          u16* tile;
          // 1 列目のチャンクは tx 列目から, 2 列目は col - (15 - tx) がそのチャンクの中での列
          if (cx == 0) {
            if (col >= 15 - tx) break;
          } else if (cx == 1) {
            if (col > 19 || col - (15 - tx) > 14) break;
          } else {
            if (col > 19) break;
          }
          px = (c.x + col) & 0x1F;
          tile = l->tiledata[*src];
          // 回転拡大縮小 BG のマップは 1 タイル 1 バイトで 1 行 64 バイト, 16x16 タイルは 2x2 バイト, タイル番号の下位 8 ビットだけを取って左右 2 つを u16 にまとめ, 上下の 2 行に書く
          (dst + px)[py * 64] = (tile[0] & 0xFF) | ((tile[1] & 0xFF) << 8);
          (dst + px)[py * 64 + 32] = (tile[2] & 0xFF) | ((tile[3] & 0xFF) << 8);
          src++;
        }
        // チャンクの中で次の行の, 描き始めの列へ (チャンクは横 15 タイル)
        src += 15 - (col - colStart);
      }
      // 右のチャンクは, ここまでに描いた列の続きから
      colStart = col;
      if (cx == 2) break;
      chunkId++;
      // 1 段目のチャンクは ty 行目から読む
      if (cy == 0) {
        src = &l->chunks[*chunkId][ty * 15];
      } else {
        src = l->chunks[*chunkId];
      }
    }
    if (cy == 2) break;
    // 1 段下の左端のチャンクへ, 行はここまでに描いた行の続きから
    chunkId = chunkId + l->layout->stride - 2;
    src = &l->chunks[*chunkId][tx];
    rowStart = row;
    colStart = 0;
  }
#else
  INCFUNC("asm/func/LayerRenderer_ResetRedrawChunksAffine.inc");
#endif
}

// LayerRenderer_RedrawChunks の回転拡大縮小 BG 版, l の座標を更新し, 左上から 16 ピクセル手前を起点にチャンク 3x3 ぶんを描く
static void UNUSED LayerRenderer_RedrawChunksAffine(LayerRenderer* l, PixelCoords* lefttop, u16* dst) {
  const u8* chunkId;
  PixelCoords c;
  TileID* src;
  s16 tx, ty;
  s16 row, col, colStart, rowStart, cx, cy;

  (l->drawnTopLeft).x = lefttop->x;
  (l->drawnTopLeft).y = lefttop->y;
  l->bgofs[0] = lefttop->x & 0x1FF;
  l->bgofs[1] = lefttop->y & 0x1FF;
  // 画面の左上から 1 タイル左上を起点にする (ステージの外は 0 に切り詰める)
  if (lefttop->x - 16 > 0) {
    c.x = lefttop->x - 16;
  } else {
    c.x = 0;
  }
  if (lefttop->y - 16 > 0) {
    c.y = lefttop->y - 16;
  } else {
    c.y = 0;
  }
  // 描き始めの位置があるチャンク (1 チャンク = 240x160 ピクセル = 15x10 タイル) と, その中のタイルの位置 (tx, ty), チャンクマップの本体は ChunkLayout の直後から
  chunkId = (const u8*)(l->layout + 1) + c.x / 240 + (c.y / 160) * l->layout->stride;
  tx = (c.x % 240) >> 4;
  ty = (c.y % 160) >> 4;
  src = &l->chunks[*chunkId][tx] + ty * 15;
  // 起点をタイル単位にする, マップの上での位置になる
  c.x >>= 4;
  c.y >>= 4;
  rowStart = 0;
  colStart = 0;
  col = 0;
  // チャンク 3x3 を左上から順に, 横 20, 縦 13 タイルの範囲に入る分だけ描く
  for (cy = 0; cy < 3; cy++) {
    for (cx = 0; cx < 3; cx++) {
      for (row = rowStart;; row++) {
        s16 py;
        // 1 段目のチャンクは ty 行目から, 2 段目は row - (10 - ty) がそのチャンクの中での行
        if (cy == 0) {
          if (row >= 10 - ty) break;
        } else if (cy == 1) {
          if (row > 12 || row - (10 - ty) > 9) break;
        } else {
          if (row > 12) break;
        }
        // マップは 32x32 タイルで折り返す
        py = (c.y + row) & 0x1F;
        for (col = colStart;; col++) {
          s16 px;
          u16* tile;
          // 1 列目のチャンクは tx 列目から, 2 列目は col - (15 - tx) がそのチャンクの中での列
          if (cx == 0) {
            if (col >= 15 - tx) break;
          } else if (cx == 1) {
            if (col > 19 || col - (15 - tx) > 14) break;
          } else {
            if (col > 19) break;
          }
          px = (c.x + col) & 0x1F;
          tile = l->tiledata[*src];
          // 回転拡大縮小 BG のマップは 1 タイル 1 バイトで 1 行 64 バイト, 16x16 タイルは 2x2 バイト, タイル番号の下位 8 ビットだけを取って左右 2 つを u16 にまとめ, 上下の 2 行に書く
          (dst + px)[py * 64] = (tile[0] & 0xFF) | ((tile[1] & 0xFF) << 8);
          (dst + px)[py * 64 + 32] = (tile[2] & 0xFF) | ((tile[3] & 0xFF) << 8);
          src++;
        }
        // チャンクの中で次の行の, 描き始めの列へ (チャンクは横 15 タイル)
        src += 15 - (col - colStart);
      }
      // 右のチャンクは, ここまでに描いた列の続きから
      colStart = col;
      if (cx == 2) break;
      chunkId++;
      // 1 段目のチャンクは ty 行目から読む
      if (cy == 0) {
        src = &l->chunks[*chunkId][ty * 15];
      } else {
        src = l->chunks[*chunkId];
      }
    }
    if (cy == 2) break;
    // 1 段下の左端のチャンクへ, 行はここまでに描いた行の続きから
    chunkId = chunkId + l->layout->stride - 2;
    src = &l->chunks[*chunkId][tx];
    rowStart = row;
    colStart = 0;
  }
}

// LayerRenderer_Reset と同じ設定をし, pos (タイル単位) を左上として, 回転拡大縮小 BG (64x64 タイル, 1 タイル 1 バイト) のマップ全体をチャンクから描く
static void UNUSED LayerRenderer_ResetAffine(LayerRenderer* l, Coords32* pos, u16* dst, Tile* tiles, Chunk* chunks, const ChunkLayout* map) {
  const u8* chunkRow;
  const u8* chunkId;
  TileID* src;
  s16 tx, ty;
  s16 row, col, rowStart, colStart, cx, cy;

  l->tiledata = tiles;
  l->chunks = chunks;
  l->layout = map;
  // pos (タイル単位) があるチャンク (1 チャンク = 15x10 タイル) と, その中のタイルの位置 (tx, ty)
  chunkId = chunkRow = (const u8*)(map + 1) + pos->x / 15 + (pos->y / 10) * map->stride;
  tx = pos->x % 15;
  ty = pos->y % 10;
  src = &chunks[*chunkId][tx] + ty * 15;
  rowStart = 0;
  colStart = 0;
  col = 0;
  // チャンク 5x4 を左上から順に, マップ (32x32 タイル) に入る分だけ描く
  for (cy = 0; cy < 5; cy++) {
    for (cx = 0; cx < 4; cx++) {
      for (row = rowStart;; row++) {
        // 1 段目のチャンクは ty 行目から, 2 段目は row - (10 - ty) がそのチャンクの中での行, 3 段目からはマップの下端 (32 タイル) でも止める
        if (cy == 0) {
          if (row >= 10 - ty) break;
        } else if (cy == 1) {
          if (row - (10 - ty) > 9) break;
        } else if (cy == 2) {
          if (row > 31 || row - 20 + ty > 9) break;
        } else if (cy == 3) {
          if (row > 31 || row - 30 + ty > 9) break;
        } else {
          if (row > 31) break;
        }
        for (col = colStart;; col++) {
          u16* tile;
          // 1 列目のチャンクは tx 列目から, 2 列目は col - (15 - tx) がそのチャンクの中での列, 3 列目からはマップの右端 (32 タイル) でも止める
          if (cx == 0) {
            if (col >= 15 - tx) break;
          } else if (cx == 1) {
            if (col - (15 - tx) > 14) break;
          } else if (cx == 2) {
            if (col > 31 || col - 30 + tx > 14) break;
          } else {
            if (col > 31) break;
          }
          tile = l->tiledata[*src];
          // 回転拡大縮小 BG のマップは 1 タイル 1 バイトで 1 行 64 バイト, 16x16 タイルは 2x2 バイト, タイル番号の下位 8 ビットだけを取って左右 2 つを u16 にまとめ, 上下の 2 行に書く
          (dst + col)[row * 64] = (tile[0] & 0xFF) | ((tile[1] & 0xFF) << 8);
          (dst + col)[row * 64 + 32] = (tile[2] & 0xFF) | ((tile[3] & 0xFF) << 8);
          src++;
        }
        // チャンクの中で次の行の, 描き始めの列へ (チャンクは横 15 タイル)
        src += 15 - (col - colStart);
      }
      // 右のチャンクは, ここまでに描いた列の続きから
      colStart = col;
      if (cx == 3) break;
      chunkId++;
      if (cy == 2) {  // 1 段目 (cy == 0) の書き間違いと思われる
        src = &l->chunks[*chunkId][ty * 15];
      } else {
        src = l->chunks[*chunkId];
      }
    }
    if (cy == 4) break;
    // 1 段下の左端のチャンクへ, 行はここまでに描いた行の続きから
    chunkRow += l->layout->stride;
    chunkId = chunkRow;
    src = &l->chunks[*chunkId][tx];
    rowStart = row;
    colStart = 0;
  }
}

// BG マップの 1 スクリーン (16x16 タイル) を tiles[id] だけで埋める, dst の 1 要素は 16x16 タイル 1 段ぶん (BG マップ 2 行)
static void UNUSED LayerRenderer_FillScreenWithTile(BgMapEntry (*dst)[64], Tile* tiles, TileID id) {
  s32 i, j;
  for (i = 0; i < 16; i++) {
    for (j = 0; j < 16; j++) {
      // 16x16 タイルの上の 8x8 タイル 2 つを書き, その 1 行下 (32 エントリ先) に下の 2 つを書く
      *(u32*)&dst[i][j * 2] = *(u32*)&tiles[id][0];
      *(u32*)&dst[i][j * 2 + 32] = *(u32*)&tiles[id][2];
    }
  }
}

/**
 * @brief tilemap から, lefttop を左上とする 16x11 タイル分を dst に描き直し, スクロール値を更新する
 * @param l 描画内容
 * @param lefttop 画面左上のワールド座標(ピクセル単位)
 * @param dst 描画先のBGマップ, EWRAMのバッファ (gWorld.bgmap) or VRAM
 * @param tilemap 描画内容のタイルマップ (先頭の u16 が幅, その後ろにタイル ID が並ぶ), MAP_LAYER_TERRAIN は動的に変更されることのあるレイヤなので, チャンクではなくここから取る, 多分常に gWorld.map.tilemap
 * @note スクロール量が大きいときに全体を描き直すのに使う (少しなら LayerRenderer_ScrollTilemap で差分だけ描く)
 * @note 0x08006A10
 */
void LayerRenderer_RedrawTilemap16x11(LayerRenderer* l, PixelCoords* lefttop, u32* dst, TileID* tilemap) {
  s16 i, j;
  PixelCoords t = *lefttop;
  TileID* id;
  // 画面の左上のタイル単位の位置
  t.x = lefttop->x >> 4;
  t.y = lefttop->y >> 4;
  // tilemap[0] はマップの幅 (タイル数), タイル ID は tilemap[2] から並ぶ
  id = &tilemap[2 + t.x] + t.y * tilemap[0];
  for (i = 0; i < 11; i++) {
    // BG マップは 16 段 (256 ピクセル) で縦に折り返す, 1 段は 32 エントリの行 2 つ (u32 で 32 個)
    u32* row = &dst[((i + t.y) & 0xF) * 32];
    for (j = 0; j < 16; j++) {
      s32 X = j + t.x;
      // 横は 16 タイルで 1 枚の画面, 17 タイル目からは 2 枚目の画面 (2KB 先)
      u32* p = &row[X & 0xF] + (X & 0x10) * 32;
      // 16x16 タイルの上の 8x8 タイル 2 つを書き, その 1 行下 (32 エントリ先) に下の 2 つを書く
      p[0] = *(u32*)&l->tiledata[*id][0];
      p[16] = *(u32*)&l->tiledata[*id][2];
      id++;
    }
    // マップの次の行の, 描き始めの列へ
    id = id + tilemap[0] - 16;
  }
  // BG のスクロール値 (512 ピクセルで折り返す) と, 次に比べるための今の位置
  l->bgofs[0] = lefttop->x & 0x1FF;
  l->bgofs[1] = lefttop->y & 0x1FF;
  (l->drawnTopLeft).x = lefttop->x;
  (l->drawnTopLeft).y = lefttop->y;
}

/**
 * @brief tilemap から, lefttop を左上とする 18x12 タイル分を BG マップに描き直し, スクロール値を更新する
 * @param l 描画内容
 * @param lefttop 画面左上のワールド座標(ピクセル単位)
 * @param dst 描画先のBGマップ (VRAM, 2 スクリーンブロック分)
 * @param tilemap 描画内容のタイルマップ (先頭の u16 が幅, その後ろにタイル ID が並ぶ), 多分常に gWorld.map.tilemap
 * @note LayerRenderer_RedrawTilemap16x11 より 1 回り大きい範囲を描く版で, スクロール量が大きいときに全体を描き直すのに使う (少しなら LayerRenderer_ScrollTilemap で差分だけ描く)
 * @note 旧居住区 と アナトレーの森 で使われている
 * @note 0x08006AE0
 */
void LayerRenderer_RedrawTilemap18x12(LayerRenderer* l, PixelCoords* lefttop, u32* dst, TileID* tilemap) {
  s16 i, j;
  PixelCoords t = *lefttop;
  TileID* id;
  // 1 タイル左上を起点にして, ステージの外は 0 に切り詰める (LayerRenderer_ScrollChunks と同じ形)
  // ただしすぐ下で lefttop から求め直すので, この結果は使われない (原典の消し忘れ, 引き算だけが命令に残る)
  t.x = lefttop->x - 16;
  t.y = lefttop->y - 16;
  if (t.x < 0) {
    t.x = 0;
  }
  if (t.y < 0) {
    t.y = 0;
  }
  // 画面の左上のタイル単位の位置
  t.x = lefttop->x >> 4;
  t.y = lefttop->y >> 4;
  // tilemap[0] はマップの幅 (タイル数), タイル ID は tilemap[2] から並ぶ
  id = &tilemap[2 + t.x] + t.y * tilemap[0];
  for (i = 0; i < 12; i++) {
    // BG マップは 16 段 (256 ピクセル) で縦に折り返す, 1 段は 32 エントリの行 2 つ (u32 で 32 個)
    u32* row = &dst[((i + t.y) & 0xF) * 32];
    for (j = 0; j < 18; j++) {
      s32 X = j + t.x;
      // 横は 16 タイルで 1 枚の画面, 17 タイル目からは 2 枚目の画面 (2KB 先)
      u32* p = &row[X & 0xF] + (X & 0x10) * 32;
      // 16x16 タイルの上の 8x8 タイル 2 つを書き, その 1 行下 (32 エントリ先) に下の 2 つを書く
      p[0] = *(u32*)&l->tiledata[*id][0];
      p[16] = *(u32*)&l->tiledata[*id][2];
      id++;
    }
    // マップの次の行の, 描き始めの列へ
    id = id + tilemap[0] - 18;
  }
  // BG のスクロール値 (512 ピクセルで折り返す) と, 次に比べるための今の位置
  l->bgofs[0] = lefttop->x & 0x1FF;
  l->bgofs[1] = lefttop->y & 0x1FF;
  (l->drawnTopLeft).x = lefttop->x;
  (l->drawnTopLeft).y = lefttop->y;
}

/**
 * @brief スクロールで新しく見えた列と行のタイルだけを, tilemap から dst に描き足し, スクロール値を更新する
 * @param l 描画内容
 * @param lefttop 画面左上のワールド座標(ピクセル単位)
 * @param dst 描画先のBGマップ, EWRAMのバッファ (gWorld.bgmap) or VRAM
 * @param tilemap 描画内容のタイルマップ (先頭の u16 が幅, その後ろにタイル ID が並ぶ), MAP_LAYER_TERRAIN は動的に変更されることのあるレイヤなので, チャンクではなくここから取る, 多分常に gWorld.map.tilemap
 * @note スクロール量が大きいときは LayerRenderer_RedrawTilemap16x11 か LayerRenderer_RedrawTilemap18x12 で全体を描き直す
 * @note 0x08006BB4
 */
// 残差はレジスタ割り当て (原典は l が r8, 列の基点が ip, 列のループの tiles がスタック, こちらは l が ip) と, それに伴う 4 命令, 分岐と計算の形は一致
// 試済: 列と行の始点を PixelCoords に持つ (改善), 2 次元配列で添字 (命令数は揃うが列の基点が外に出ない), i と id をブロックごとに宣言, 末尾を構造体コピー (l は r8 になるが末尾で読み直す), 未: 16x11 と共通の l の優先度の原因
NON_MATCH void LayerRenderer_ScrollTilemap(LayerRenderer* l, PixelCoords* lefttop, u32* dst, TileID* tilemap) {
#ifdef NONMATCHING_C
  s16 i;
  u32 skip = 0;
  PixelCoords col, row;
  TileID* id;

  // 前回描いた位置 (l->drawnTopLeft) から x が 16 ピクセルの境目をまたいだら, 新しく見えた列を描く
  if ((lefttop->x & 0x10) != ((l->drawnTopLeft).x & 0x10)) {
    if (lefttop->x > (l->drawnTopLeft).x) {
      // 右へ進んだなら画面の右端の外の列, 左なら左端の列 (タイル単位)
      col.x = (lefttop->x + DISPLAY_WIDTH) >> 4;
    } else {
      col.x = lefttop->x >> 4;
    }
    col.y = lefttop->y >> 4;
  } else {
    skip = 1;
  }
  // y が 16 ピクセルの境目をまたいだら, 新しく見えた行を描く
  if ((lefttop->y & 0x10) != ((l->drawnTopLeft).y & 0x10)) {
    if (lefttop->y > (l->drawnTopLeft).y) {
      // 下へ進んだなら画面の下端の外の行, 上なら上端の行 (タイル単位)
      row.y = (lefttop->y + DISPLAY_HEIGHT) >> 4;
    } else {
      row.y = lefttop->y >> 4;
    }
    row.x = lefttop->x >> 4;
  } else {
    skip |= 2;
  }

  if (!(skip & 1)) {
    u32* column;
    // tilemap[0] はマップの幅 (タイル数), タイル ID は tilemap[2] から並ぶ
    id = &tilemap[2 + col.x] + col.y * tilemap[0];
    // その列の BG マップ上の位置, 16 タイルで 2 枚目の画面 (2KB 先) へ
    column = &dst[col.x & 0xF] + (col.x & 0x10) * 32;
    // 列は縦に 11 タイル, BG マップは 16 段で縦に折り返す
    for (i = 0; i < 11; i++) {
      u32* p = &column[((i + col.y) & 0xF) * 32];
      // 16x16 タイルの上の 8x8 タイル 2 つを書き, その 1 行下 (32 エントリ先) に下の 2 つを書く
      p[0] = *(u32*)&l->tiledata[*id][0];
      p[16] = *(u32*)&l->tiledata[*id][2];
      // マップの 1 行下へ
      id += tilemap[0];
    }
  }
  if (!(skip & 2)) {
    u32* line;
    id = &tilemap[2 + row.x] + row.y * tilemap[0];
    line = &dst[(row.y & 0xF) * 32];
    // 行は横に 16 タイル
    for (i = 0; i < 16; i++) {
      s32 X = i + row.x;
      u32* p = &line[X & 0xF] + (X & 0x10) * 32;
      p[0] = *(u32*)&l->tiledata[*id][0];
      p[16] = *(u32*)&l->tiledata[*id][2];
      id++;
    }
  }

  // BG のスクロール値 (512 ピクセルで折り返す) と, 次に比べるための今の位置
  l->bgofs[0] = lefttop->x & 0x1FF;
  l->bgofs[1] = lefttop->y & 0x1FF;
  (l->drawnTopLeft).x = lefttop->x;
  (l->drawnTopLeft).y = lefttop->y;
#else
  INCFUNC("asm/func/LayerRenderer_ScrollTilemap.inc");
#endif
}

static void UNUSED LayerRenderer_ClearScreen(BgMapEntry* dst) { MemFill32(0, dst, 2048); }

static void UNUSED LayerRenderer_FastCopy(void* dst, const void* src, u32 bytesize) {  // CpuFastSetとCpuSetを組み合わせて細かい単位でも高速にコピー
  u32 n = (bytesize & 0xFFFFFFE0);
  CpuFastCopy(src, dst, n);
  if ((bytesize & 0x1F) != 0) CpuCopy32(src + n, dst + n, bytesize & 0x1F);
}

void LayerRenderer_UpdateBgOfs(LayerRenderer* l, BgOfs* bgofs) {
  bgofs->x = l->bgofs[0];
  bgofs->y = l->bgofs[1];
}
