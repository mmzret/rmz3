#include "world.h"

#include "bg.h"
#include "camera.h"
#include "gba/gba.h"
#include "gfx.h"
#include "global.h"
#include "graphic.h"
#include "layer_renderer.h"
#include "memory.h"
#include "palette.h"
#include "renderer.h"
#include "stagerun.h"

// ステージの地形 (World) を扱う
//  - 読み込みと描画: ステージの MapDef からタイルセット, チャンク, マップレイヤーを読み込み, カメラに合わせて BG に描く (World_*, MapLayer_*)
//  - 地形の問い合わせ: 座標のタイルの属性 (GetTileAttr) や, 座標からチャンクを引く表 (gChunkY)
//  - 地形との当たり判定: タイルの形ごとの押し出し (Shape_*) と, 地形と Collider (マップに置かれた動く足場など) に対する判定 (Collision_*, Collider_GetAttrAt)

#define TILE_SIZE 16

World gWorld;  // 0x02002200

extern const u32 gStageTilesetOffsets[];  // 0x087044B0

#define SCREEN_LEFT(posx) ((((posx) >> 8) + -120) << 8)  // Screen center -> Screen left
#define SCREEN_TOP(posy) ((((posy) >> 8) + -80) << 8)    // Screen center -> Screen top

static inline void* getchunk(const StageTileData* h) {
  u32 offset = h->chunks;
  u32 ptr = (u32)((void*)h);
  return (void*)(offset + ptr);
}

static const MapDef* UpdateStageTileset(Coords32* lefttop);
static void LoadTerrainLayerAllChunks(const MapDef* mapDef, const ChunkLayout* map);
static void RenderTask_World(World*, Viewport*);
static void MapLayer_Update(MapLayer* l, const MapDef* mapDef, Coords32* c);
static u32 GetChunkScrollType(s32 x, s32 y);
static void MapLayer_Reset(s32 n, const MapDef* mapDef);

void ResetTerrainMapTemplate(TerrainMapTemplate* tmpl, TileAttr* attr, Tile* tiles, Chunk* chunks, const ChunkLayout* map);

static const MapDef* const sMapDefs[STAGE_COUNT];

// ステージのロードに関係
// 残差 (132 対 132 命令, 並びは一致): ResetTerrainMapTemplate の前後でプール定数を置くレジスタが 1 つずつずれる (原典 r2 / r3 / r0 / r2 / r3 ..., こちら r1 / r2 / r3 / r0 / r1 ...), 最初のずれは gStageTileDatas の番地 (原典 r2, こちら r1)
// これより前の命令列は完全に一致しているので, reload が退避レジスタを巡回する位置 (last_spill_reg) が 1 つずれていると見ている, stageID は [sp, #4] に退避されている, タイルデータのオフセットは値 + 番地で足すと一致する
// 試済: getchunk 型のインラインを 3 つ, 3 つを ResetTerrainMapTemplate の引数に直接書く (悪化), mapDef->id を別の u8 変数に受ける (悪化), (1 << 7) | stageID, tilesets[0] = 0xFFFF, 未: pos の書き方, Tier C の残り
NON_MATCH void World_Reset(s32 stageID, Coords32* cameraPos) {
#ifdef NONMATCHING_C
  s16 i;
  const MapDef* mapDef;
  Coords32* pos;

  pos = &gWorld.map.cameraPos;
  pos->x = cameraPos->x;
  pos->y = cameraPos->y;

  mapDef = sMapDefs[stageID];
  stageID = mapDef->id;
  gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
  SetTaskCallback(&gWorld.r.node, RenderTask_World);
  gWorld.r.ptr = &gWorld;
  gWorld.map.reload_graphic = FALSE;
  gWorld.map.id = stageID | (1 << 7);

  {
    const StageTileData* set;
    Tile* tiles;
    TileAttr* attrs;
    Chunk* chunks;

    set = &gStageTileDatas[stageID];
    tiles = (Tile*)(set->tiles + (u32)set);
    chunks = (Chunk*)(set->chunks + (u32)set);
    attrs = (TileAttr*)(set->attrs + (u32)set);
    ResetTerrainMapTemplate(&gWorld.map.hdr, attrs, tiles, chunks, mapDef->maps[MAP_LAYER_TERRAIN]);
  }
  gWorld.map.tilesets[0] = -1;
  gWorld.map.tilesets[1] = -1;
  gWorld.map.conveyor[0] = (mapDef->conveyor)[0];
  gWorld.map.conveyor[1] = (mapDef->conveyor)[1];
  LoadTerrainLayerAllChunks(mapDef, mapDef->maps[MAP_LAYER_TERRAIN]);

  for (i = 0; i < 3; i++) {
    MapLayer_Reset(i, mapDef);
  }

  gWorld.sea = 0x7FFFFFFF;
  gWorld.unused_2c010 = 0x7FFFFFFF;
  gWorld.range.left = 0;
  gWorld.range.top = 0;
  gWorld.range.right = MAX_X;
  gWorld.range.bottom = MAX_Y;
  gWorld.map.colliderLen = 0;
  gWorld.map.colliderLenPrev = 0;

  for (i = 0; i < 4; i++) {
    gWorld.state[i] = 0;
  }
#else
  INCFUNC("asm/func/World_Reset.inc");
#endif
}

void World_Update(Coords32* cameraPos) {
  const MapDef* mapDef;
  s32 i;
  Coords32 lefttop;
  Coords32* pos = &gWorld.map.cameraPos;
  pos->x = cameraPos->x;
  pos->y = cameraPos->y;
  lefttop.x = SCREEN_LEFT(cameraPos->x);
  lefttop.y = SCREEN_TOP(cameraPos->y);
  mapDef = UpdateStageTileset(&lefttop);

  // If bit7 is set, do initialization
  if (gWorld.map.id != mapDef->id) {
    gWorld.map.id = mapDef->id;
    ((mapDef->fn)[0])(&lefttop);  // e.g. ResistanceBase_Init
  }
  ((mapDef->fn)[1])(&lefttop);  // e.g. ResistanceBase_Update

  for (i = 0; i < 3; i++) {
    MapLayer* l = &gWorld.layer[i];
    MapLayer_Update(l, mapDef, &lefttop);
    if (l->fn[LAYER_UPDATE] != NULL) (l->fn[LAYER_UPDATE])(l, mapDef);  // Volcano_Layer2Update (0x0800c604)
  }
}

void World_Draw(Renderer* r) {
  Renderer_PrependTask(r, &gWorld.r.node);  // -> RenderTask_World
}

void World_SaveDispRegister(void) {
  gWorld.map.enabledBg = (gVideoRegBuffer.dispcnt & 0xF00) >> 8;
  gWorld.map.savedBgCnt[0] = SHADOW_BGCNT(1);
  gWorld.map.savedBgCnt[1] = SHADOW_BGCNT(2);
  gWorld.map.savedBgCnt[2] = SHADOW_BGCNT(3);
}

// World_RestoreBackground で使う
static inline void RestoreTileset(s32 slot) {
  ColorGraphic* g;
  const tileset_t t = gWorld.map.tilesets[slot];
  const u8 id = t >> 8;
  if (id != 0xFF) {
    const u8 subID = t;
    if (subID != 0xFF) {
      // 表の値は自分の番地からのオフセット
      const u32* ptr = &gStageTilesetOffsets[id];
      g = (ColorGraphic*)(*ptr + (u32)ptr) + subID;
      LoadGraphic(&g->g, BG_CHAR_OFFSET(1));
      g = (ColorGraphic*)(*ptr + (u32)ptr) + subID;
      LoadPalette(&g->pal, 0);
    }
  }
}

// メニューやイベントからWorldに戻ってきたときに呼び出されてる
// 0x08008C88
// 残差 (116 対 116 命令, 並びは一致): gStageTilesetOffsets を置くレジスタ (原典 r2, こちら r0) と, 2 つ目のタイルセットのオフセット 0x7D6 を置くレジスタ (原典 r1, こちら r2) だけ
//   1 つ目のブロックで表を r2 に置くと r0 が ldr r0, [r5] の行き先として空く, 原典は表の擬似レジスタが添字を足したあとも少し長く生きている可能性がある
//   自己相対ポインタは値 + 番地の順 (*ptr + (u32)ptr) で足すと adds r0, r0, r5 が一致する (SELF_REL_PTR は番地 + 値で, gfx.c / palette.c はそちらで一致するのでマクロは変えない)
// 試済: id / subID / t の型 (u32 / s32 / 非 const), ptr を使わず毎回 &表[id] (push が増えて悪化), gStageTilesetOffsets + id, インラインをやめて 2 回書く, 1 つの式で書く
// 試済 (2): RestoreTileset の引数をタイルセットの値そのものにする, 表の番地を変数で受ける, id と subID を変数に取らず 1 つの条件で書く (どれも残差は同じ)
// 未: Tier C の残り
NON_MATCH void World_RestoreBackground(void) {
#ifdef NONMATCHING_C
  gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);

  RestoreTileset(0);
  RestoreTileset(1);

  {
    s32 i;
    for (i = 0; i < 3; i++) {
      MapLayer* l = &gWorld.layer[i];
      l->prevViewportLeftTopPixel.x += 0x2000;
      l->prevViewportLeftTopPixel.y += 0x2000;
      l->prevScrollOffset.x += 0x2000;
      l->prevScrollOffset.y += 0x2000;
    }
  }

  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  gVideoRegBuffer.dispcnt |= (gWorld.map.enabledBg << 8);
  SHADOW_BGCNT(1) = gWorld.map.savedBgCnt[0];
  SHADOW_BGCNT(2) = gWorld.map.savedBgCnt[1];
  SHADOW_BGCNT(3) = gWorld.map.savedBgCnt[2];
  gWorld.map.reload_graphic = TRUE;
#else
  INCFUNC("asm/func/World_RestoreBackground.inc");
#endif
}

/*
  エスケープ時やステージクリア時に実行される
  ベースからステージへの転送では実行されない(ベースで死ぬと実行されるが)
*/
/**
 * @brief MapDef.fn[3] と 各ステージレイヤの LAYER_EXIT を呼び出す
 * @note 0x08008D9C
 */
void World_Exit(void) {
  s32 i;

  const Coords32* pos = &gWorld.map.cameraPos;
  Coords32 lt = {SCREEN_LEFT(pos->x), SCREEN_TOP(pos->y)};
  const u16 id = gWorld.map.id & 0x7F;
  const MapDef* mapDef = sMapDefs[id];
  ((mapDef->fn)[3])(&lt);  // e.g. Volcano_Exit

  for (i = 0; i < MAP_LAYER_NUM; i++) {
    MapLayer* l = &gWorld.layer[i];
    if (l->fn[LAYER_EXIT] != NULL) (l->fn[LAYER_EXIT])(l, mapDef);  // e.g. Volcano_Layer7Exit
  }
  gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
}

// 0x08008E10
static s16 UNUSED World_GetTileID(s32 x, s32 y) {
  const s32 tx = x >> 12;
  const s32 ty = y >> 12;
  // Chunk0..127 の範囲 に収まっているかチェック
  if ((tx < 0) || (tx >= ((DISPLAY_WIDTH * 127) / 16)) || (ty < 0) || (ty >= ((DISPLAY_HEIGHT * 127) / 16))) {
    return -1;  // 範囲外
  }
  return gWorld.map.tilemap[MAP_OFFSET(gWorld.map.tilemap, tx, ty)];
}

// (x, y)のタイルブロックの TileAttr を取得する
TileAttr GetTileAttr(s32 x, s32 y) {
  const s32 tx = x >> 12;
  const s32 ty = y >> 12;
  // Chunk0..127 の範囲 に収まっているかチェック
  if ((tx < 0) || (tx >= ((DISPLAY_WIDTH * 127) / 16)) || (ty < 0) || (ty >= ((DISPLAY_HEIGHT * 127) / 16))) {
    return TATTR_B11 | TATTR_B9 | SHAPE_BLOCK;  // 範囲外
  }
  return MAP_ATTR(&gWorld.map, tx, ty);
}

/**
 * @brief 与えられた座標(x, y) に対応する MapDef.behavior のエントリの上位4bitが0xF なら TRUE, そうでなければ FALSE を返す
 * @retval TRUE 上位4bitが0xFの場合 (落下死地帯, 壁の中, シュリンポリンの潜伏空間, etc...)
 */
bool8 IsOutOfStage(s32 x, s32 y) { return ((u8)GetChunkScrollType(x, y)) == 0xF0; }

// 座標 (x, y) から, それを含むメタタイルの左上までのずれを c に入れる
void GetMetatileOriginOffset(s32 x, s32 y, Coords32* c) {
  s32 tx = x >> 12;
  s32 ty = y >> 12;
  c->x = PIXEL(tx * 16) - x;
  c->y = PIXEL(ty * 16) - y;
}

/**
 * @brief カメラが今いるスクロール区域からはみ出さないように, カメラの中心をずらす量を求める
 * @details 中心のあるチャンクと, 画面の左右の端 (中心 ± 120 ピクセル) と上下の端 (中心 ± 80 ピクセル) にあるチャンクのスクロールの種類 (GetChunkScrollType) を比べ,
 *          種類が同じか ±1 でない (つながっていない) 端は, 画面の端がチャンクの境目に来るまで中心を押し戻す,
 *          中心のチャンクの種類が 14 なら 1 つ下, ステージの外 (0xF0) か不正な座標 (0x0F) なら 1 つ上のチャンクの縦の真ん中に中心を合わせる
 * @param pos カメラが行きたい中心の座標
 * @param ofs pos に足すずれを入れる (押し戻さない方向は 0)
 * @note 0x08008ED0
 */
void World_GetCameraScrollClamp(Coords32* pos, Coords32* ofs) {
  ofs->x = ofs->y = 0;
  {
    // カメラの中心があるチャンクのスクロールの種類
    u8 a = GetChunkScrollType(pos->x, pos->y);
    // 隣のチャンクのスクロールの種類が a と ±1 より離れているかの判定, == の列挙や u8 の差の変数で書くと一致しない
    // 画面の左端がつながっていない区域に入っていたら, 左端がチャンクの境目に来るまで右へ押し戻す
    {
      u32 b = GetChunkScrollType(pos->x - PIXEL(120), pos->y) - 1;
      if ((u8)(a - b) > 2) {
        ofs->x += PIXEL(120) - (pos->x % PIXEL(120));
      }
    }
    // 右端も同じで, 右端がチャンクの境目に来るまで左へ押し戻す
    {
      u32 b = GetChunkScrollType(pos->x + PIXEL(120), pos->y) - 1;
      if ((u8)(a - b) > 2) {
        ofs->x -= pos->x % PIXEL(120);
      }
    }

    if (a < 14) {
      // 画面の上端 (中心から 80 ピクセル上) がつながっていない区域に入っていたら, 上端がチャンクの境目に来るまで下へ押し戻す
      {
        u32 b = GetChunkScrollType(pos->x, pos->y - PIXEL(80)) - 1;
        if ((u8)(a - b) > 2) {
          ofs->y += PIXEL(80) - (pos->y % PIXEL(80));
        }
      }
      // 下端も同じで, 下端がチャンクの境目に来るまで上へ押し戻す
      {
        u32 b = GetChunkScrollType(pos->x, pos->y + PIXEL(80)) - 1;
        if ((u8)(a - b) > 2) {
          ofs->y -= pos->y % PIXEL(80);
        }
      }
    } else if (a == 14) {
      // 1 つ下のチャンクの縦の真ん中に合わせる
      ofs->y = PIXEL(240) - (pos->y % PIXEL(160));
    } else {
      // ステージの外 (0xF0) や不正な座標 (0x0F) なら, 1 つ上のチャンクの縦の真ん中に合わせる
      ofs->y = -PIXEL(80) - (pos->y % PIXEL(160));
    }
  }
}

/**
 * @brief ROM から 地形レイヤ(MAP_LAYER_TERRAIN) を gWorld.map.tilemap にロードする (1チャンクだけではなく、ステージ全体をロードする)
 * @param mapDef チャンクデータ(=タイルID)を取得するのに必要
 * @param layout 地形レイヤのチャンクマップ, 常に MapDef.maps[MAP_LAYER_TERRAIN]
 * @note データが自己相対ポインタを使っている + タイルマップのレイアウトがチャンクの2次元マッピング というこの世の終わりのようなデータ構造のせいで、無駄にコードが複雑になっている(まだコンパイル結果は一致しないですが、ロジックは問題ないです)
 * @note 0x08008FD0
 */
// 149 対 157 命令, 原典はパディング, null の ID, 高さ, 幅, 幅 * 15, 戻り量 (15 - 幅 * 150) をループの前に変数に取る形 (前の下書きの 133 命令より近い)
// 残差は割り当て: 原典は callee-saved を使い切って dst を r3 に置き, CpuFastSet と CopyMemory のたびに [sp, #0x28] へ退避する, 内側のループの前に幅 * 30 を r7 に, x << 16 を r5 に置く
// 試済: 幅 * 15 を u16 / u32, dst を塗りつぶしの前に取る, map を先に宣言, 高さを s16, 未: Tier C の残り
NON_MATCH static void LoadTerrainLayerAllChunks(const MapDef* mapDef, const ChunkLayout* layout) {
#ifdef NONMATCHING_C
  s16 x, y;
  u16* map = gWorld.map.tilemap;
  s16 pad = layout->stride - layout->width;  // ROM 上のチャンクマップは横幅が 32 の倍数になるようにパディングされている
  u8 nullID = layout->nullChunkID;
  s16 h = layout->height;
  const u8* chunkIdList = (const u8*)(layout + 1);
  Chunk* chunks = getchunk(mapDef->tileData);  // e.g. gWeilLabo_Chunks
  u8 w = layout->width;
  u32 w15 = w * 15;  // ステージ全体の横幅(タイル単位)
  s16 back;
  TileID* dst;

  map[0] = w15;
  dst = &map[2];
  back = 15 - w15 * 10;  // チャンクの 1 番下の行から, 1 番上の行の右隣のチャンクへ

  // nullチャンク (の先頭のタイルID) で タイルマップをクリア, tilemap_duty も巻き込まれているが最後に 0 クリアされてるので問題なし
  CpuFastFill(chunks[nullID][0] | (chunks[nullID][0] << 16), dst, sizeof(TileMap));

  // チャンクマップ から チャンクID を読み取って　タイルマップに　チャンクIDの指すチャンクの内容(タイルID)をコピーしていく
  for (y = 0; y < h; y++) {
    for (x = 0; x < w; x++) {
      u8 chunkID = *chunkIdList++;
      if (chunkID == nullID) {
        dst += 15;  // 次の(右隣の)チャンクへ
      } else {
        s16 i;
        TileID* src = chunks[chunkID];
        for (i = 0; i < (DISPLAY_HEIGHT / TILE_SIZE); i++) {
          CopyMemory(src, dst, 15 * 2);
          dst += w15, src += 15;  // 次の行へ (+16px)
        }
        dst += back;
      }
    }
    chunkIdList += pad;
    dst += w15 * (10 - 1);  // 次のチャンク行へ
  }
  gWorld.map.tilemap_duty = FALSE;
#else
  INCFUNC("asm/func/LoadTerrainLayerAllChunks.inc");
#endif
}

// 0x0800911C
// (s->x, s->y) から 横 s->width, 縦 s->height のタイルを (x16, y16) にコピーする
void ShiftTiles(s32 x16, s32 y16, const TileShift* s) {
  s32 i;
  const u8 id = gWorld.map.id & 0x7F;
  const MapDef* mapDef = sMapDefs[id];
  u16* dst = &gWorld.map.tilemap[2];
  u16* src = &gWorld.map.tilemap[2];

  // 1番下の行から上にコピーしていく
  u32 w = (u32)((mapDef->maps[0])->width) * 15;  // ステージの横幅(タイル単位)
  dst = &dst[TILEMAP_OFFSET(w, x16, y16 + s->height)];
  src = &src[TILEMAP_OFFSET(w, s->x, s->y + s->height)];
  for (i = 0; i < s->height; i++) {
    dst -= w, src -= w;  // 上の行へ (-16px)
    CopyMemory(src, dst, s->width << 1);
  }
  gWorld.map.tilemap_duty = TRUE;
}

/**
 * @brief ステージのタイルマップ (x16, y16) から (x16 + patch->w, y16 + patch->h) の内容を変更する
 * @param x16 変更先のx座標(16px単位)
 * @param y16 変更先のy座標(16px単位)
 * @param patch 変更内容の (TilePatch) のポインタ, コンパイル内容的に u16* だと思われる
 * @note 0x080091B0
 */
// 残差 10 hunk (命令数は一致), 原典は s16 の i と h を << 16 したまま毎回比べ (h の符号拡張をループの外に出さない), 行の幅 (バイト) と dst の歩幅 w * 2 を sl / sb に出す, こちらは h を符号拡張して外に出す
// 試済: 行のバイト数で patch を進める (73 命令に増える), 行数を s16 / u16 で (s16) 比較, while 形, w を s32, i を u16, 未: Tier C
NON_MATCH void PatchTileMap(s32 x16, s32 y16, const u16* patch) {
#ifdef NONMATCHING_C
  s16 i;
  const u8 id = gWorld.map.id & 0x7F;
  const MapDef* mapDef = sMapDefs[id];
  u16* dst = &gWorld.map.tilemap[2];

  s16 col = *patch++ << 1;  // bytesize
  u16 row = *patch++;

  u32 w = ((mapDef->maps[0])->width) * 15;  // ステージの横幅(タイル単位)
  dst += TILEMAP_OFFSET(w, x16, y16);

  for (i = 0; i < row; i++) {
    CopyMemory((u16*)patch, dst, col);
    patch += col >> 1, dst += w;  // 次の行へ (+16px)
  }
  gWorld.map.tilemap_duty = TRUE;
#else
  INCFUNC("asm/func/PatchTileMap.inc");
#endif
}

/**
 * @brief chunkID で指定したチャンクで chunkX, chunkY を上書きする
 * @param chunkID 08649444 とかの Chunk[] の idx
 * @note ステージ全体の読み込みは LoadTerrainLayerAllChunks で行い、 LoadChunk はステージ全体の読み込みが終わった後に、チャンクを上書きするために呼び出される
 * @note 0x08009250
 */
void LoadChunk(s32 chunkX, s32 chunkY, u16 chunkID) {
  s16 i;
  u32 chunkW, w;
  const u8 id = gWorld.map.id & 0x7F;
  const MapDef* mapDef = sMapDefs[id];
  u16* dst = &gWorld.map.tilemap[2];

  u16* src = (u16*)getchunk(mapDef->tileData);
  src += chunkID * (15 * 10);

  chunkW = (u32)((mapDef->maps[0])->width);  // ステージの横幅(チャンク単位)
  w = chunkW * 15;                           // ステージの横幅(タイル単位)
  dst += (w * chunkY) * 10 + (chunkX * 15);  // つまり、 dst += TILEMAP_OFFSET(w, chunkX * 15, chunkY * 10);

  for (i = 0; i < 10; i++) {  // 1チャンク = 高さ160px = タイル10行分
    CopyMemory(src, dst, 15 * 2);
    dst += chunkW * 15, src += 15;  // 次の行へ (+16px)
  }

  gWorld.map.tilemap_duty = TRUE;
}

/**
 * @brief Reset gWorld.layer[n]
 * @param n このステージレイヤのタイプ(0: 地形データ, 1: 水面や草など(=前景?), 2: 雲などの背景)
 * @note 0x080092E0
 */
void MapLayer_Reset(s32 n, const MapDef* mapDef) {
  MapLayer* l = &gWorld.layer[n];
  const StageTileData* set = mapDef->tileData;
  PixelCoords* lefttop;
  Tile* tiles;
  Chunk* chunks;

  l->type = n;
  l->unk_0f = 0;
  l->phase = 0;
  l->unk_10 = l->unk_12 = 0;
  lefttop = &l->viewportLeftTopPixel;
  l->prevViewportLeftTopPixel.x = l->prevViewportLeftTopPixel.y = -0x7FFFFFFF;
  lefttop->x = lefttop->y = -0x7FFFFFFF;
  l->prevScrollOffset.x = l->prevScrollOffset.y = -0x7FFFFFFF;
  l->fn[0] = NULL;
  l->fn[1] = (void*)1;
  l->fn[2] = NULL;
  tiles = (Tile*)(set->tiles + PTR_U32(set));
  chunks = (Chunk*)(set->chunks + PTR_U32(set));

  if (n == MAP_LAYER_TERRAIN) {
    LayerRenderer_Reset(&l->gfx, lefttop, gWorld.bgmap, tiles, chunks, mapDef->maps[MAP_LAYER_TERRAIN]);
  } else {
    LayerRenderer_Reset(&l->gfx, lefttop, SCREEN_ADDR(l->bg >> 4), tiles, chunks, mapDef->maps[n]);
  }
}

static void unused_080093a0(s32 n) {
  MapLayer* l = &gWorld.layer[n];
  l->fn[LAYER_UPDATE] = NULL;
  l->fn[LAYER_DRAW] = NULL;
}

// ステージレイヤ を GBAのBGマップ形式で描画する関数
// RenderTask_World から呼び出される
void MapLayer_DrawGeneral(MapLayer* l, const MapDef* _) {
  PixelCoords c;
  PixelCoords prev_c;
  s32 dx, dy;
  LayerRenderer* g = &l->gfx;
  c.x = Q8_MUL_FLOOR((l->viewportLeftTopPixel).x, (l->scrollRate).x) + (l->scrollOffset).x;
  c.y = Q8_MUL_FLOOR((l->viewportLeftTopPixel).y, (l->scrollRate).y) + (l->scrollOffset).y;

  prev_c.x = Q8_MUL_FLOOR((l->prevViewportLeftTopPixel).x, (l->scrollRate).x) + (l->prevScrollOffset).x;
  prev_c.y = Q8_MUL_FLOOR((l->prevViewportLeftTopPixel).y, (l->scrollRate).y) + (l->prevScrollOffset).y;

  dx = c.x - prev_c.x + 15;
  dy = c.y - prev_c.y + 15;
  c.x += ((l->viewportOffset).x >> 8);
  c.y += ((l->viewportOffset).y >> 8);

  // MAP_LAYER_TERRAIN は .tilemap から描画範囲を切り出して (GBAのBGマップ形式に変換して) .bgmap に書き込む(VRAMへの書き込みは別の関数で行う)
  // 他のステージレイヤは 実VRAMに直接描画する (大丈夫?)
  if (l->type != MAP_LAYER_TERRAIN) {
    if (((u32)dx >= 31) || ((u32)dy >= 31)) {
      LayerRenderer_RedrawChunks(g, &c, SCREEN_ADDR(l->bg >> 4));
    } else {
      LayerRenderer_ScrollChunks(g, &c, SCREEN_ADDR(l->bg >> 4));
    }
  } else {
    if ((((u32)dx >= 31) || ((u32)dy >= 31)) || gWorld.map.tilemap_duty) {
      LayerRenderer_RedrawTilemap16x11(g, &c, (u32*)gWorld.bgmap, gWorld.map.tilemap);
    } else {
      LayerRenderer_ScrollTilemap(g, &c, (u32*)gWorld.bgmap, gWorld.map.tilemap);
    }
    gWorld.map.tilemap_duty = FALSE;
  }
  LayerRenderer_UpdateBgOfs(g, &gVideoRegBuffer.bgofs[l->bg >> 4]);
}

/**
 * @brief 座標にあるチャンクのスクロールの種類 (LAYER_CB の scroll_type) を返す
 * @return 0x0F: 不正な座標, 0xF0: MapDef.behavior のエントリの上位4bitが0xFの場合, 0x00..0x0E: MapDef.behavior のエントリの上位4bit
 * @note 0x080094F0
 */
static u32 GetChunkScrollType(s32 x, s32 y) {
  const u16* arr;
  u32 chunkX, chunkY;
  u16 result;
  const MapDef* mapDef;
  // Chunk0..127 の範囲 に収まっているかチェック
  if ((x < 0) || (y < 0)) return 0x0F;
  if ((x >= PIXEL(30480)) || (y >= PIXEL(20320))) return 0x0F;

  mapDef = sMapDefs[gWorld.map.id & 0x7F];
  chunkX = gChunkX[x >> 12];
  chunkY = gChunkY[y >> 12];
  arr = mapDef->behavior;
  result = (arr[(chunkY << arr[0]) + chunkX + 4]) >> 12;
  if (result == 0xF) {
    return 0xF0;
  }
  return result;
}

// 引数(lefttop)は画面左上の座標
// 0x0800956C
// 命令数は一致 (135), 残差 5 hunk はレジスタだけ: gStageTilesetOffsets の番地を原典は r4 に置き, こちらは r0 (World_RestoreBackground の r2 / r0 と同じ形)
// 効いたもの: lefttop の x, y を先に読む, 表を値 + 番地で引く, ニブルを比べる用に 1 度だけ変数に取る, 1 つ目のタイルセットを goto でなく 1 つの条件で書く (18 → 5 hunk), 試済: ptr を関数の先頭で宣言, 未: Tier C の残り
NON_MATCH static const MapDef* UpdateStageTileset(Coords32* lefttop) {
#ifdef NONMATCHING_C
  tileset_ofs_t tileset;
  const u16 stageID = gWorld.map.id & 0x7F;
  const MapDef* mapDef = sMapDefs[stageID];
  const s32 x = lefttop->x, y = lefttop->y;
  const u32 chunkX = gChunkX[TILE_POS(x)];
  const u32 chunkY = gChunkY[TILE_POS(y)];

  const u8* arr = mapDef->tilesetOffset;
  if (chunkX >= arr[2]) return mapDef;
  if (chunkY >= arr[3]) return mapDef;

  tileset = arr[(chunkY << arr[0]) + chunkX + 4];

  // Tileset 0
  {
    const u32* ptr;
    const u8 idx = tileset >> 4;
    if ((gWorld.map.tilesets[0] >> 8) == stageID ? idx != (gWorld.map.tilesets[0] & 0xFF) : idx != 0xFF) {
      ptr = &gStageTilesetOffsets[stageID];
      RequestGraphicTransfer((void*)&((const ColorGraphic*)(*ptr + (u32)ptr) + (tileset >> 4))->g, (void*)0x4000);
      LoadPalette((void*)&((const ColorGraphic*)(*ptr + (u32)ptr) + (tileset >> 4))->pal, 0);
      gWorld.map.tilesets[0] = (tileset >> 4) | (stageID << 8);
    }
  }

  // Tileset 1
  {
    const u32* ptr;
    const u8 idx = tileset & 0xF;
    if ((gWorld.map.tilesets[1] >> 8) == stageID) {
      if (idx == (gWorld.map.tilesets[1] & 0xFF)) {
        return mapDef;
      }
    } else if (idx == 0xFF) {
      return mapDef;
    }
    ptr = &gStageTilesetOffsets[stageID];
    RequestGraphicTransfer((void*)&((const ColorGraphic*)(*ptr + (u32)ptr) + (tileset & 0xF))->g, (void*)0x4000);
    LoadPalette((void*)&((const ColorGraphic*)(*ptr + (u32)ptr) + (tileset & 0xF))->pal, 0);
    gWorld.map.tilesets[1] = (tileset & 0xF) | (stageID << 8);
  }

  return mapDef;
#else
  INCFUNC("asm/func/UpdateStageTileset.inc");
#endif
}

/**
 * @brief MapDef.fn[2] の実行 と 各ステージレイヤのVRAMへの描画をする
 * @details LAYER_DRAW によって MAP_LAYER_TERRAIN は gWorld.bgmap に、 MAP_LAYER_1, MAP_LAYER_2 は 実VRAMに描画される。 (gWorld.bgmap は 最後のRequestBgMapTransfer で VRAMに転送される)
 * @note 0x080096B8
 */
static void RenderTask_World(World* _, Viewport* vp) {
  s32 i;
  const u32 id = gWorld.map.id & 0x7F;
  const MapDef* mapDef = sMapDefs[id];
  (mapDef->fn[2])(&vp->center);  // ほとんどの場合が nop, e.g. GiantElevator_Draw

  for (i = 0; i < 3; i++) {
    MapLayer* l = &gWorld.layer[i];
    (l->viewportOffset).x = (vp->offset).x;
    (l->viewportOffset).y = (vp->offset).y;
    if ((u32)l->fn[LAYER_DRAW] > 1) {    // l->fn[LAYER_DRAW] != NULL だとコンパイル結果が一致しない
      ((l->fn[LAYER_DRAW])(l, mapDef));  // ほとんどの場合が、 MapLayer_DrawGeneral (それ以外の関数でも独自処理をした後で内部で MapLayer_DrawGeneral を呼び出すことが多い)
    }
  }
  RequestBgMapTransfer(gWorld.bgmap, (void*)SCREEN_BASE(gWorld.layer[0].bg >> 4), 0x1000);
  gWorld.map.reload_graphic = FALSE;
}

/**
 * @brief 引数の s と lefttop をもとに MapLayer を更新する。 また bgFns が変化したら LAYER_EXIT を呼び出す
 * @param lefttop 現在の画面"左上"の座標
 * @note 0x08009754
 */
// 165 対 154 命令, 11 hunk, 範囲外でも今の 3 つの関数を update / draw / exit に入れて同じ比較へ流す形, bg / prio / screenBase は読んだ値をそのまま使う (前の下書きは 20 hunk)
// 残差: scrollRate と scroll の写しで, 原典は mapDef + type * 8 を 1 度作って [r1, #0x3c] などで読む (こちらは要素ごとに足す), 構造体ごと代入すると命令数は 154 で揃うが mapDef と exit のレジスタが入れ替わる (74 行の差), bgFns の ldr を添字の掛け算より先に置く所
// 試済: 構造体ごとの代入, ルーチンの添字を変数に取る, update / draw / exit の宣言順, 未: Tier C の残り
NON_MATCH static void MapLayer_Update(MapLayer* l, const MapDef* mapDef, Coords32* lefttop) {
#ifdef NONMATCHING_C
  const u16 type = l->type;
  PixelCoords* vp = &l->viewportLeftTopPixel;
  u8 chunkX, chunkY;
  MapLayerFunc update, draw, exit;
  u32 bg, prio, screenBase;

  (l->prevViewportLeftTopPixel).x = vp->x;
  (l->prevViewportLeftTopPixel).y = vp->y;
  (l->prevScrollOffset).x = (l->scrollOffset).x;
  (l->prevScrollOffset).y = (l->scrollOffset).y;
  vp->x = lefttop->x >> 8;
  vp->y = lefttop->y >> 8;

  chunkX = gChunkX[vp->x >> 4];
  chunkY = gChunkY[TILE_POS(lefttop->y)];
  if ((chunkX >= mapDef->tilesetOffset[2]) || (chunkY >= mapDef->tilesetOffset[3])) {
    // ステージの外なら今のまま
    update = l->fn[LAYER_UPDATE];
    draw = l->fn[LAYER_DRAW];
    exit = l->fn[LAYER_EXIT];
  } else {
    const MapLayerFunc* fns = mapDef->bgFns[(mapDef->behavior[(chunkY << mapDef->behavior[0]) + chunkX + 4] >> ((2 - type) * 4)) & 0xF];
    update = fns[LAYER_UPDATE];
    draw = fns[LAYER_DRAW];
    exit = fns[LAYER_EXIT];
  }

  if ((l->fn[LAYER_UPDATE] != update) || (l->fn[LAYER_DRAW] != draw)) {
    if (l->fn[LAYER_EXIT] != NULL) (l->fn[LAYER_EXIT])(l, mapDef);
    l->fn[LAYER_UPDATE] = update;
    l->fn[LAYER_DRAW] = draw;
    l->fn[LAYER_EXIT] = exit;

    l->bg = bg = mapDef->bg[type];
    l->prio = prio = mapDef->prio[type];
    l->screenBase = screenBase = mapDef->screenBase[type];
    (l->scrollRate).x = mapDef->scrollRate[type].x;
    (l->scrollRate).y = mapDef->scrollRate[type].y;
    (l->scrollOffset).x = mapDef->scrollOffset[type].x;
    (l->scrollOffset).y = mapDef->scrollOffset[type].y;

    if ((update == NULL) && (draw == NULL)) {
      gVideoRegBuffer.dispcnt &= ~(bg << 8);
    } else {
      SHADOW_BGCNT(bg >> 4) = prio | screenBase | (BGCNT_TXT512x256 | BGCNT_WRAP | BGCNT_MOSAIC | BGCNT_CHARBASE(1));  // 0x6044
      gVideoRegBuffer.dispcnt |= bg << 8;
    }
    (l->prevViewportLeftTopPixel).x = (l->prevViewportLeftTopPixel).y = -0x7FFFFFFF;
    (l->prevScrollOffset).x = (l->prevScrollOffset).y = -0x7FFFFFFF;
    l->unk_0f = 0;
    l->phase = 0;
    l->unk_10 = l->unk_12 = 0;
  }
#else
  INCFUNC("asm/func/MapLayer_Update.inc");
#endif
}

// Collider_GetAttrAt が見つけた Collider の移動量, Collision_GetConveyorSpeedAt がコンベアの速さとして返す, .x しか使われていない
static Coords32 sConveyor;  // 0x02000028

typedef s32 (*ShapePushOutFunc)(s32 along, s32 depth);

static const ShapePushOutFunc sShapePushOutUp[16];
static const ShapePushOutFunc sShapePushOutDown[16];
static const ShapePushOutFunc sShapePushOutLeft[16];
static const ShapePushOutFunc sShapePushOutRight[16];

static TileAttr Collider_GetAttrAt(s32 x, s32 y);

/**
 * @brief 座標 (x, y) が地形の中にあれば, その地形または Collider の TileAttr を返す
 * @details 地形の中でないときは Collider も調べる
 * @param x Coord X
 * @param y Coord Y
 * @return 地形の中ならその attr (地形でなければ Collider_GetAttrAt の結果), マップの範囲外なら 0x0A01
 */
TileAttr Collision_GetAttrAt(s32 x, s32 y) {
  const s32 tx = x >> 12;
  const s32 ty = y >> 12;
  if (((tx < 0) || (tx >= ((DISPLAY_WIDTH * 127) / 16))) || ((ty < 0) || ty >= ((DISPLAY_HEIGHT * 127) / 16))) {  // Chunk0..127 の範囲かチェック
    return 0x0A01;
  } else {
    TileAttr attr = MAP_ATTR(&gWorld.map, tx, ty);
    if ((sShapePushOutUp[attr & 0xF])(x & 0xFFF, y & 0xFFF)) {
      return attr;
    }
    return Collider_GetAttrAt(x, y);
  }
}

/**
 * @brief 座標 (x, y) が地形の中にあれば, そのタイルの TileAttr を返す
 * @param x Coord X
 * @param y Coord Y
 * @return 地形の中ならその attr, そうでなければ 0
 * @note マップの範囲チェックはしない
 */
TileAttr Collision_GetAttrAtTilesOnly(s32 x, s32 y) {
  const s32 tx = x >> 12;
  const s32 ty = y >> 12;
  TileAttr attr = MAP_ATTR(&gWorld.map, tx, ty);
  if ((attr & 0x0F) == SHAPE_EMPTY) {
    return 0;
  }
  if ((attr & 0x0F) == SHAPE_BLOCK) {
    return attr;
  }
  if ((sShapePushOutUp[attr & 0xF])(x & 0xFFF, y & 0xFFF) != 0) {  // (坂道の)空中部分
    return attr;
  }
  return 0;
}

static s32 Collider_PushOutUp(s32, s32);

/**
 * @brief 座標 (x, y) が地形にめり込んでいれば上へ押し出し, さらに Collider からも上へ押し出す
 * @details はしご (TILE_LADDER) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return 押し出した移動量 (0 以下), 16 タイル分押し出しても抜けられなければ 1
 */
s32 Collision_PushOutUp(s32 x, s32 y) {
  s32 i;
  s32 prev_y = y;
  for (i = 0; i < 16; i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, (x >> 12), (y >> 12));
    u32 shape = attr & 0xF;
    if ((shape == SHAPE_EMPTY) || (attr == TILE_LADDER)) break;

    if (shape == SHAPE_BLOCK) {
      y = (y & 0xFFFFF000) - 1;
    } else {
      s32 tmp;
      s32 dy = (sShapePushOutUp[shape])(x & 0xFFF, y & 0xFFF);
      if (dy == 0) break;
      tmp = y;
      y += dy;
      if (((tmp ^ y) & PIXEL(16)) == 0) break;  // yのタイル座標が変化しない
    }
  }

  return (i > 15) ? 1 : (Collider_PushOutUp(x, y) - prev_y);
}

/**
 * @brief 座標 (x, y) が地形にめり込んでいれば上へ押し出す (Collider は調べない)
 * @details はしご (TILE_LADDER) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return 押し出した移動量 (0 以下), 16 タイル分押し出しても抜けられなければ 1
 */
s32 Collision_PushOutUpTilesOnly(s32 x, s32 y) {
  s32 i;
  s32 prev_y = y;
  for (i = 0; i < 16; i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, TILE_POS(x), TILE_POS(y));
    u32 shape = attr & 0xF;

    if ((shape == 0) || (attr == TILE_LADDER)) return y - prev_y;

    if (shape == SHAPE_BLOCK) {
      y = (y & 0xFFFFF000) - 1;
    } else {
      s32 tmp;
      s32 dy = (sShapePushOutUp[shape])(x & 0xFFF, y & 0xFFF);
      if (dy == 0) return y - prev_y;
      tmp = y;
      y += dy;
      if (((tmp ^ y) & PIXEL(16)) == 0) return y - prev_y;  // yのmetacorrdが変化しない
    }
  }
  return 1;
}

s32 Collider_PushOutDown(s32 x, s32 y);

/**
 * @brief 座標 (x, y) が地形にめり込んでいれば下へ押し出し, さらに Collider からも下へ押し出す
 * @details すり抜け床や徐々に沈む床 (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return 押し出した移動量 (0 以上), 16 タイル分押し出しても抜けられなければ -1
 */
s32 Collision_PushOutDown(s32 x, s32 y) {
  s32 i;
  s32 prev_y = y;
  for (i = 0; i < 16; i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, TILE_POS(x), TILE_POS(y));
    u32 shape = attr & 0xF;
    if ((shape == 0) || (attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) break;

    if (shape == SHAPE_BLOCK) {
      y = (y + PIXEL(16)) & 0xFFFFF000;
    } else {
      s32 tmp;
      s32 dy = (sShapePushOutDown[shape])(x & 0xFFF, (~y) & 0xFFF);
      if (dy == 0) break;
      tmp = y;
      y -= dy;
      if (((tmp ^ y) & PIXEL(16)) == 0) break;  // yのmetacorrdが変化しない
    }
  }
  return (i > 15) ? -1 : (Collider_PushOutDown(x, y) - prev_y);
}

/**
 * @brief 座標 (x, y) が地形にめり込んでいれば下へ押し出す (Collider は調べない)
 * @details すり抜け床や徐々に沈む床 (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return 押し出した移動量 (0 以上), 16 タイル分押し出しても抜けられなければ -1
 */
// 残差 (87 対 80 命令): 0xFFF がループの外に出され, x と一緒に高位レジスタへ逃がされること (原典はループ内で毎回 0xFFF を読み, r8 / r9 の 2 つだけ push する, こちらは r8-r10 と sp を使う)
//   loop.c の 2 回目で 0xFFF の寿命が 5 (~y の not の分 Up より 1 長い), 63 命令に対して move_movables が移動を選ぶ
//   一致済みの兄弟は Collision_PushOutLeftTilesOnly (~ がない) と, Collider も調べる Collision_PushOutDown (break で抜けて最後に Collider_PushOutDown を呼ぶ形) で, どちらも ~y & 0xFFF を含む TilesOnly の手本にはならない
// 試済: ~y の書き方 7 通り ((0xFFF - y) & 0xFFF, (y ^ 0xFFF) & 0xFFF, ~(y & 0xFFF) & 0xFFF, (-y - 1) & 0xFFF, 0xFFF - (y & 0xFFF), 0xFFF & ~y, (PIXEL(16) - 1 - y) & 0xFFF), Collision_PushOutDown と同じく break で抜けて最後に返す形 (88 命令)
// 未: 0xFFF を変数や引数で渡す形, ループを while で書く, Tier C
NON_MATCH s32 Collision_PushOutDownTilesOnly(s32 x, s32 y) {
#ifdef NONMATCHING_C
  s32 i;
  s32 prev_y = y;
  for (i = 0; i < 16; i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, TILE_POS(x), TILE_POS(y));
    u32 shape = attr & 0xF;
    if ((shape == 0) || (attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) return y - prev_y;

    if (shape == SHAPE_BLOCK) {
      y = (y + PIXEL(16)) & 0xFFFFF000;
    } else {
      s32 tmp;
      s32 dy = (sShapePushOutDown[shape])(x & 0xFFF, (~y) & 0xFFF);
      if (dy == 0) return y - prev_y;
      tmp = y;
      y -= dy;
      if (((tmp ^ y) & PIXEL(16)) == 0) return y - prev_y;  // yのmetacorrdが変化しない
    }
  }

  return -1;
#else
  INCFUNC("asm/func/Collision_PushOutDownTilesOnly.inc");
#endif
}

s32 Collider_PushOutLeft(s32 x, s32 y);

/**
 * @brief 座標 (x, y) が地形にめり込んでいれば左へ押し出し, さらに Collider からも左へ押し出す
 * @details すり抜け床や徐々に沈む床 (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return 押し出した移動量 (0 以下), 16 タイル分押し出しても抜けられなければ 1
 */
s32 Collision_PushOutLeft(s32 x, s32 y) {
  s32 i;
  s32 prev_x = x;
  for (i = 0; i < 16; i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, TILE_POS(x), TILE_POS(y));
    u32 shape = attr & 0xF;
    if ((shape == 0) || (attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) break;

    if (shape == SHAPE_BLOCK) {
      x = (x & 0xFFFFF000) - 1;
    } else {
      s32 tmp;
      s32 dx = (sShapePushOutLeft[shape])(y & 0xFFF, x & 0xFFF);
      if (dx == 0) break;
      tmp = x;
      x += dx;
      if (((tmp ^ x) & PIXEL(16)) == 0) break;  // xのmetacorrdが変化しない
    }
  }

  return (i > 15) ? 1 : (Collider_PushOutLeft(x, y) - prev_x);
}

/**
 * @brief 座標 (x, y) が地形にめり込んでいれば左へ押し出す (Collider は調べない)
 * @details すり抜け床や徐々に沈む床 (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return 押し出した移動量 (0 以下), 16 タイル分押し出しても抜けられなければ 1
 */
s32 Collision_PushOutLeftTilesOnly(s32 x, s32 y) {
  s32 i;
  s32 prev_x = x;
  for (i = 0; i < 16; i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, TILE_POS(x), TILE_POS(y));
    u32 shape = attr & 0xF;
    if ((shape == 0) || (attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) return x - prev_x;

    if (shape == SHAPE_BLOCK) {
      x = (x & 0xFFFFF000) - 1;
    } else {
      s32 tmp;
      s32 dx = (sShapePushOutLeft[shape])(y & 0xFFF, x & 0xFFF);
      if (dx == 0) return x - prev_x;
      tmp = x;
      x += dx;
      if (((tmp ^ x) & PIXEL(16)) == 0) return x - prev_x;  // xのmetacorrdが変化しない
    }
  }

  return 1;
}

s32 Collider_PushOutRight(s32 x, s32 y);

/**
 * @brief 座標 (x, y) が地形にめり込んでいれば右へ押し出し, さらに Collider からも右へ押し出す
 * @details すり抜け床や徐々に沈む床 (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return 押し出した移動量 (0 以上), 16 タイル分押し出しても抜けられなければ -1
 */
s32 Collision_PushOutRight(s32 x, s32 y) {
  s32 i;
  s32 prev_x = x;
  for (i = 0; i < 16; i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, TILE_POS(x), TILE_POS(y));
    u32 shape = attr & 0xF;
    if ((shape == 0) || (attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) break;

    if (shape == SHAPE_BLOCK) {
      x = (x + PIXEL(16)) & 0xFFFFF000;
    } else {
      s32 tmp;
      s32 dx = (sShapePushOutRight[shape])(y & 0xFFF, (~x) & 0xFFF);
      if (dx == 0) break;
      tmp = x;
      x -= dx;
      if (((tmp ^ x) & PIXEL(16)) == 0) break;  // yのmetacorrdが変化しない
    }
  }
  return (i > 15) ? -1 : (Collider_PushOutRight(x, y) - prev_x);
}

/**
 * @brief 座標 (x, y) が地形にめり込んでいれば右へ押し出す (Collider は調べない)
 * @details すり抜け床や徐々に沈む床 (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return 押し出した移動量 (0 以上), 16 タイル分押し出しても抜けられなければ -1
 */
// 残差 (87 対 80 命令) は Collision_PushOutDownTilesOnly と同じ (0xFFF がループの外に出され, y と一緒に高位レジスタへ逃がされる), break で抜けて最後に返す形は試済 (88 命令), ~x の書き方の言い換えは Down でだけ試した (どれも効かなかった)
NON_MATCH s32 Collision_PushOutRightTilesOnly(s32 x, s32 y) {
#ifdef NONMATCHING_C
  s32 i;
  s32 prev_x = x;
  for (i = 0; i < 16; i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, TILE_POS(x), TILE_POS(y));
    u32 shape = attr & 0xF;
    if ((shape == 0) || (attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) return x - prev_x;

    if (shape == SHAPE_BLOCK) {
      x = (x + PIXEL(16)) & 0xFFFFF000;
    } else {
      s32 tmp;
      s32 dx = (sShapePushOutRight[shape])(y & 0xFFF, (~x) & 0xFFF);
      if (dx == 0) return x - prev_x;
      tmp = x;
      x -= dx;
      if (((tmp ^ x) & PIXEL(16)) == 0) return x - prev_x;  // xのmetacorrdが変化しない
    }
  }

  return -1;
#else
  INCFUNC("asm/func/Collision_PushOutRightTilesOnly.inc");
#endif
}

s32 Collider_SweepUp(s32 x, s32 fromY, s32 toY);

/**
 * @brief 座標 (x, y) から下へ床を探し, 床面 (地形または Collider の上端) の Y 座標を返す
 * @details 地形の床が見つからないときは Collider の上端だけで探す, Entity を地面に立たせるのに使う
 * @param x Coord X
 * @param y Coord Y
 * @return 床面の Y, X がマップの範囲外なら -1, 床から押し出せなければ 0
 */
s32 Collision_FindFloorY(s32 x, s32 y) {
  s32 prev_y = y;
  const s32 mx = TILE_POS(x);
  s32 my = TILE_POS(y);
  s32 i;

  if ((mx < 0) || (mx >= ((DISPLAY_WIDTH * 128) / 16))) {
    return -1;
  }

  // 下へ 128 回まで, マップの縦の範囲 (Chunk0..127) を出るまで調べる
  for (i = 0; (i < 128) && ((my >= 0) && (my < ((DISPLAY_HEIGHT * 128) / 16))); i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, mx, my);
    if ((sShapePushOutUp[attr & 0xF])(x & 0xFFF, y & 0xFFF) && (attr != TILE_LADDER)) {
      break;  // 固体 (はしごを除く) に入った
    }
    // 今のマスの下端と次のマスの上端を交互に調べる
    if (i & 1) {
      y++;
    } else {
      y = ((TILE_POS(y + PIXEL(16))) << 12) - 1;
    }
    my = TILE_POS(y);
  }

  // 地形の床までの間にある Collider の上端で止める
  if (i > 127) {
    return Collider_SweepUp(x, prev_y, 0x7FFFFFFF);
  }

  // 見つけた床の上まで押し出す, my は押し出し量の置き場に使い回す
  my = Collision_PushOutUp(x, y);
  if (my > 0) {
    return 0;
  }
  return Collider_SweepUp(x, prev_y, y + my);
}

/**
 * @brief 座標 (x, y) から下へ地形の床を探し, 床面の Y 座標を返す (Collider は調べない)
 * @param x Coord X
 * @param y Coord Y
 * @return 床面の Y, 見つからなければ 0x7FFFFFFF, 床から押し出せなければ 0
 */
s32 Collision_FindFloorYTilesOnly(s32 x, s32 y) {
  const s32 mx = TILE_POS(x);
  s32 my = TILE_POS(y);
  s32 i;

  // 下へ 128 回まで, マップの縦の範囲 (Chunk0..127) を出るまで調べる
  for (i = 0; (i < 128) && ((my >= 0) && (my < ((DISPLAY_HEIGHT * 128) / 16))); i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, mx, my);
    if ((sShapePushOutUp[attr & 0xF])(x & 0xFFF, y & 0xFFF) && (attr != TILE_LADDER)) {
      break;  // 固体 (はしごを除く) に入った
    }
    // 今のマスの下端と次のマスの上端を交互に調べる
    if (i & 1) {
      y++;
    } else {
      y = ((TILE_POS(y + PIXEL(16))) << 12) - 1;
    }
    my = TILE_POS(y);
  }

  if (i > 127) {
    return 0x7FFFFFFF;
  }

  // 見つけた床の上まで押し出す, my は押し出し量の置き場に使い回す (別の変数にすると一致しない)
  my = Collision_PushOutUpTilesOnly(x, y);
  if (my > 0) {
    return 0;
  }
  return y + my;
}

s32 Collider_SweepDown(s32 x, s32 fromY, s32 toY);

/**
 * @brief 座標 (x, y) から上へ天井を探し, 天井 (地形または Collider の下端) のすぐ下の Y 座標を返す
 * @details 地形の天井が見つからないときは Collider の下端だけで探す
 * @param x Coord X
 * @param y Coord Y
 * @return 天井のすぐ下の Y, X がマップの範囲外なら -1, 天井から押し出せなければ 0x7FFFFFFF
 */
s32 Collision_FindCeilingY(s32 x, s32 y) {
  // tx を prev_y より先に宣言する (寿命と参照数で決まる優先度が同点で, 擬似レジスタの番号が若い方が先に割り当てられる)
  s32 tx;
  s32 prev_y = y;
  s32 ty;
  s32 i;

  tx = x >> 12;
  ty = y >> 12;
  if ((tx < 0) || (tx >= ((DISPLAY_WIDTH * 128) / 16))) {
    return -1;
  }

  // 上へ 128 回まで, マップの縦の範囲 (Chunk0..127) を出るまで調べる
  for (i = 0; (i < 128) && ((ty >= 0) && (ty < ((DISPLAY_HEIGHT * 128) / 16))); i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, tx, ty);
    if ((sShapePushOutDown[attr & 0xF])(x & 0xFFF, (~y) & 0xFFF) && !(attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP))) {
      break;  // 固体 (すり抜け床と徐々に沈む床を除く) に入った
    }
    // 今のマスの上端と 1 つ上のマスの下端を交互に調べる
    if (i & 1) {
      y--;
    } else {
      y = TILE_POS(y) << 12;
    }
    ty = TILE_POS(y);
  }

  // 地形の天井までの間にある Collider の下端で止める
  if (i > 127) {
    return Collider_SweepDown(x, prev_y, 0);
  }

  // 見つけた天井の下まで押し出す, ty は押し出し量の置き場に使い回す
  ty = Collision_PushOutDown(x, y);
  if (ty < 0) {
    return 0x7FFFFFFF;
  }
  return Collider_SweepDown(x, prev_y, y + ty);
}

s32 Collider_SweepLeft(s32 fromX, s32 y, s32 toX);

/**
 * @brief 座標 (x, y) から右へ壁を探し, 壁 (地形または Collider) のすぐ左の X 座標を返す
 * @param x Coord X
 * @param y Coord Y
 * @return 壁のすぐ左の X, Y がマップの範囲外なら -1, 壁から押し出せなければ 0
 */
s32 Collision_FindRightWallX(s32 x, s32 y) {
  s32 prev_x = x;
  s32 tx = x >> 12;
  const s32 ty = y >> 12;
  s32 i;

  if ((ty < 0) || (ty >= ((DISPLAY_HEIGHT * 128) / 16))) {
    return -1;
  }

  // 右へ 128 回まで, マップの横の範囲 (Chunk0..127) を出るまで調べる
  for (i = 0; (i < 128) && ((tx >= 0) && (tx < ((DISPLAY_WIDTH * 128) / 16))); i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, tx, ty);
    if ((attr != TILE_LADDER) && (sShapePushOutLeft[attr & 0xF])(y & 0xFFF, x & 0xFFF)) {
      break;  // 固体 (はしごを除く) に入った
    }
    // 今のマスの右端と 1 つ右のマスの左端を交互に調べる
    if (i & 1) {
      x++;
    } else {
      x = (((x + PIXEL(16)) >> 12) << 12) - 1;
    }
    tx = x >> 12;
  }

  // 地形の壁までの間にある Collider の左端で止める
  if (i > 127) {
    return Collider_SweepLeft(prev_x, y, 0x7FFFFFFF);
  }

  // 見つけた壁の左まで押し出す, tx は押し出し量の置き場に使い回す
  tx = Collision_PushOutLeft(x, y);
  if (tx > 0) {
    return 0;
  }
  return Collider_SweepLeft(prev_x, y, x + tx);
}

s32 Collider_SweepRight(s32 fromX, s32 y, s32 toX);

/**
 * @brief 座標 (x, y) から左へ壁を探し, 壁 (地形または Collider) のすぐ右の X 座標を返す
 * @param x Coord X
 * @param y Coord Y
 * @return 壁のすぐ右の X, Y がマップの範囲外なら -1, 壁から押し出せなければ 0x7FFFFFFF
 */
s32 Collision_FindLeftWallX(s32 x, s32 y) {
  s32 prev_x = x;
  s32 tx = x >> 12;
  const s32 ty = y >> 12;
  s32 i;

  if ((ty < 0) || (ty >= ((DISPLAY_HEIGHT * 128) / 16))) {
    return -1;
  }

  // 左へ 128 回まで, マップの横の範囲 (Chunk0..127) を出るまで調べる
  for (i = 0; (i < 128) && ((tx >= 0) && (tx < ((DISPLAY_WIDTH * 128) / 16))); i++) {
    TileAttr attr = MAP_ATTR(&gWorld.map, tx, ty);
    if ((attr != TILE_LADDER) && (sShapePushOutRight[attr & 0xF])(y & 0xFFF, (~x) & 0xFFF)) {
      break;  // 固体 (はしごを除く) に入った
    }
    // 今のマスの左端と 1 つ左のマスの右端を交互に調べる
    if (i & 1) {
      x--;
    } else {
      x = (x >> 12) << 12;
    }
    tx = x >> 12;
  }

  // 地形の壁までの間にある Collider の右端で止める
  if (i > 127) {
    return Collider_SweepRight(prev_x, y, 0);
  }

  // 見つけた壁の右まで押し出す, tx は押し出し量の置き場に使い回す
  tx = Collision_PushOutRight(x, y);
  if (tx < 0) {
    return 0x7FFFFFFF;
  }
  return Collider_SweepRight(prev_x, y, x + tx);
}

/**
 * @brief 座標 (x, y) の地形または Collider がコンベアなら, その速さを返す
 * @param x Coord X
 * @param y Coord Y
 * @return コンベアの速さ, コンベアでなければ 0
 */
// 残差は戻り値の読み出し 3 か所の合流先だけ (原典は return 0 が sConveyor より前に並び, sConveyor のブロックがエピローグへ落ちる)
//   原典の末尾: bl Collider_GetAttrAt / ands / cmp / bne sConveyor 側 / (ラベル) movs r0, #0 / b 終わり / ldr r0, =sConveyor / (ラベル) ldr r0, [r0], conveyor[1] と [0] は番地だけ作って共通の ldr r0, [r0] へ飛ぶ
//   形の似た一致済みの Collision_GetConveyorSpeedAtTilesOnly は Collider の判定がなく, return 0 が 1 か所なのでこの並びの手本にならない
// Tier A は試済 (三項演算子, 否定の早期 return, 範囲外の早期 return, Collider の判定を否定して return 0 を先に書く, 範囲の中にも return 0 を置く), 共有ポインタ + goto だと残差は return 0 の位置だけになる
// 未: 共有ポインタを NULL で始めて最後に NULL なら 0 を返す形, Tier C
NON_MATCH s32 Collision_GetConveyorSpeedAt(s32 x, s32 y) {
#ifdef NONMATCHING_C
  const s32 tx = x >> 12;
  const s32 ty = y >> 12;
  if (((u32)tx < 0x771) && ((u32)ty < 0x4F6)) {
    MapState* map = &gWorld.map;
    u32 attr = MAP_ATTR(map, tx, ty);
    if ((sShapePushOutUp[attr & 0xF])(x & 0xFFF, y & 0xFFF)) {
      if (attr & TATTR_CONVEYOR1) return map->conveyor[1];
      if (attr & TATTR_CONVEYOR0) return map->conveyor[0];
    }
    if ((Collider_GetAttrAt(x, y) & TATTR_CONVEYOR1)) return sConveyor.x;
  }

  return 0;
#else
  INCFUNC("asm/func/Collision_GetConveyorSpeedAt.inc");
#endif
}

/**
 * @brief 座標 (x, y) の地形がコンベアなら, その速さを返す (Collider は調べない)
 * @param x Coord X
 * @param y Coord Y
 * @return コンベアの速さ, コンベアでなければ 0
 */
s32 Collision_GetConveyorSpeedAtTilesOnly(s32 x, s32 y) {
  const s32 mx = TILE_POS(x);
  const s32 my = TILE_POS(y);
  if (((u32)mx < 0x771) && ((u32)my < 0x4F6)) {
    MapState* map = &gWorld.map;
    u32 attr = MAP_ATTR(map, mx, my);
    if ((sShapePushOutUp[attr & 0xF])(x & 0xFFF, y & 0xFFF)) {
      if (attr & TATTR_CONVEYOR1) return map->conveyor[1];
      if (attr & TATTR_CONVEYOR0) return map->conveyor[0];
    }
  }
  return 0;
}

// 座標 (x, y) を含む最初の Collider の添字を返す (見つからなければ -1)
static s32 UNUSED Collider_GetIndexAt(s32 x, s32 y) { return Collider_FindIndexAt(-1, x, y); }

// ファントムのミニゲームでだけ使われる
s32 Collider_FindIndexAt(s32 i, s32 x, s32 y) {
  for (i++; i < gWorld.map.colliderLen; i++) {
    if ((u32)(COLLIDER(i).hw * 2) > (u32)(x - COLLIDER(i).center.x + COLLIDER(i).hw)) {
      if ((u32)(COLLIDER(i).hh * 2) > (u32)(y - COLLIDER(i).center.y + COLLIDER(i).hh - 1)) {
        return i;
      }
    }
  }
  return -1;
}

/**
 * @brief Collider を gWorld.map.colliders に 1 つ登録する
 * @details 同じ ID の Collider が前のフレームにあれば, その中心を prevCenter に入れる (なければ今の中心), 登録できるのは 31 個まで
 * @param id Collider の ID (前のフレームの Collider と対応させるのに使う)
 * @param attr Collider の TileAttr
 * @param c 基準の座標
 * @param size c からの中心のずれと大きさ
 */
void Collider_Add(u16 id, u16 attr, const Coords32* c, const Rect* size) {
  if (gWorld.map.colliderLen + 1 < 32) {
    s32 i;
    s32 n = gWorld.map.colliderLen++;

    COLLIDER(n).id = id;
    COLLIDER(n).attr = attr;
    COLLIDER(n).center.x = c->x + size->x;
    COLLIDER(n).center.y = c->y + size->y;

    // 前のフレームで同じ ID の Collider を探す
    for (i = 0; i < gWorld.map.colliderLenPrev; i++) {
      if (gWorld.map.collidersPrev[i].id == COLLIDER(n).id) {
        break;
      }
    }

    if (i < gWorld.map.colliderLenPrev) {
      COLLIDER(n).prevCenter.x = gWorld.map.collidersPrev[i].center.x;
      COLLIDER(n).prevCenter.y = gWorld.map.collidersPrev[i].center.y;
    } else {
      // 今のフレームで現れた Collider は動いていないことにする
      COLLIDER(n).prevCenter.x = COLLIDER(n).center.x;
      COLLIDER(n).prevCenter.y = COLLIDER(n).center.y;
    }

    COLLIDER(n).hw = ((u16)size->w) >> 1;
    COLLIDER(n).hh = ((u16)size->h) >> 1;
  }
}

// タイル形状 (SHAPE_*) ごとの押し出し関数
// タイル 1 枚の中のローカル座標 (along, depth) を受け取り, そこが固体の中なら押し出し量を返す (固体の外なら 0)
// along は押し出す面に沿った座標, depth は押し出す向きの座標で, どちらも 0..PIXEL(16)-1
// 押し出し量は depth に足すと固体の表面 (SHAPE_BLOCK ならタイルのすぐ外) に出る値で, 0 以外なら固体の中を意味する

static s32 Shape_PushOutNone(s32, s32);
static s32 Shape_PushOutBlock(s32, s32);
static s32 Shape_PushOutUpSlope2(s32, s32);
static s32 Shape_PushOutUpSlope3(s32, s32);
static s32 Shape_PushOutUpSlope4(s32, s32);
static s32 Shape_PushOutUpSlope5(s32, s32);
static s32 Shape_PushOutUpSlope6(s32, s32);
static s32 Shape_PushOutUpSlope7(s32, s32);
static s32 Shape_PushOutUpSlope8(s32, s32);
static s32 Shape_PushOutUpSlope9(s32, s32);
static s32 Shape_PushOutUpSlope10(s32, s32);
static s32 Shape_PushOutUpSlope11(s32, s32);
static s32 Shape_PushOutUpSlope12(s32, s32);
static s32 Shape_PushOutUpSlope13(s32, s32);
static s32 Shape_PushOutDownSlope2(s32, s32);
static s32 Shape_PushOutDownSlope3(s32, s32);
static s32 Shape_PushOutDownSlope4(s32, s32);
static s32 Shape_PushOutDownSlope5(s32, s32);
static s32 Shape_PushOutDownSlope6(s32, s32);
static s32 Shape_PushOutDownSlope7(s32, s32);
static s32 Shape_PushOutDownSlope8(s32, s32);
static s32 Shape_PushOutDownSlope9(s32, s32);
static s32 Shape_PushOutDownSlope10(s32, s32);
static s32 Shape_PushOutDownSlope11(s32, s32);
static s32 Shape_PushOutDownSlope12(s32, s32);
static s32 Shape_PushOutDownSlope13(s32, s32);
static s32 Shape_PushOutLeftSlope3(s32, s32);
static s32 Shape_PushOutLeftSlope2(s32, s32);
static s32 Shape_PushOutLeftSlope7(s32, s32);
static s32 Shape_PushOutLeftSlope6(s32, s32);
static s32 Shape_PushOutLeftSlope5(s32, s32);
static s32 Shape_PushOutLeftSlope4(s32, s32);
static s32 Shape_PushOutLeftSlope9(s32, s32);
static s32 Shape_PushOutLeftSlope8(s32, s32);
static s32 Shape_PushOutLeftSlope13(s32, s32);
static s32 Shape_PushOutLeftSlope12(s32, s32);
static s32 Shape_PushOutLeftSlope11(s32, s32);
static s32 Shape_PushOutLeftSlope10(s32, s32);

// 上への押し出し, along = x, depth = y
static const ShapePushOutFunc sShapePushOutUp[16] = {
    [SHAPE_EMPTY] = Shape_PushOutNone,
    [SHAPE_BLOCK] = Shape_PushOutBlock,
    [SHAPE_SLOPE2] = Shape_PushOutUpSlope2,
    [SHAPE_SLOPE3] = Shape_PushOutUpSlope3,
    [SHAPE_SLOPE4] = Shape_PushOutUpSlope4,
    [SHAPE_SLOPE5] = Shape_PushOutUpSlope5,
    [SHAPE_SLOPE6] = Shape_PushOutUpSlope6,
    [SHAPE_SLOPE7] = Shape_PushOutUpSlope7,
    [SHAPE_SLOPE8] = Shape_PushOutUpSlope8,
    [SHAPE_SLOPE9] = Shape_PushOutUpSlope9,
    [SHAPE_SLOPE10] = Shape_PushOutUpSlope10,
    [SHAPE_SLOPE11] = Shape_PushOutUpSlope11,
    [SHAPE_SLOPE12] = Shape_PushOutUpSlope12,
    [SHAPE_SLOPE13] = Shape_PushOutUpSlope13,
    [SHAPE_ONE_WAY] = Shape_PushOutBlock,
    [SHAPE_LADDER] = Shape_PushOutBlock,
};

// 下への押し出し, along = x, depth = ~y (上下を反転して渡す)
static const ShapePushOutFunc sShapePushOutDown[16] = {
    [SHAPE_EMPTY] = Shape_PushOutNone,
    [SHAPE_BLOCK] = Shape_PushOutBlock,
    [SHAPE_SLOPE2] = Shape_PushOutDownSlope2,
    [SHAPE_SLOPE3] = Shape_PushOutDownSlope3,
    [SHAPE_SLOPE4] = Shape_PushOutDownSlope4,
    [SHAPE_SLOPE5] = Shape_PushOutDownSlope5,
    [SHAPE_SLOPE6] = Shape_PushOutDownSlope6,
    [SHAPE_SLOPE7] = Shape_PushOutDownSlope7,
    [SHAPE_SLOPE8] = Shape_PushOutDownSlope8,
    [SHAPE_SLOPE9] = Shape_PushOutDownSlope9,
    [SHAPE_SLOPE10] = Shape_PushOutDownSlope10,
    [SHAPE_SLOPE11] = Shape_PushOutDownSlope11,
    [SHAPE_SLOPE12] = Shape_PushOutDownSlope12,
    [SHAPE_SLOPE13] = Shape_PushOutDownSlope13,
    [SHAPE_ONE_WAY] = Shape_PushOutNone,
    [SHAPE_LADDER] = Shape_PushOutBlock,
};

// 左への押し出し, along = y, depth = x
static const ShapePushOutFunc sShapePushOutLeft[16] = {
    [SHAPE_EMPTY] = Shape_PushOutNone,
    [SHAPE_BLOCK] = Shape_PushOutBlock,
    [SHAPE_SLOPE2] = Shape_PushOutLeftSlope2,
    [SHAPE_SLOPE3] = Shape_PushOutLeftSlope3,
    [SHAPE_SLOPE4] = Shape_PushOutLeftSlope4,
    [SHAPE_SLOPE5] = Shape_PushOutLeftSlope5,
    [SHAPE_SLOPE6] = Shape_PushOutLeftSlope6,
    [SHAPE_SLOPE7] = Shape_PushOutLeftSlope7,
    [SHAPE_SLOPE8] = Shape_PushOutLeftSlope8,
    [SHAPE_SLOPE9] = Shape_PushOutLeftSlope9,
    [SHAPE_SLOPE10] = Shape_PushOutLeftSlope10,
    [SHAPE_SLOPE11] = Shape_PushOutLeftSlope11,
    [SHAPE_SLOPE12] = Shape_PushOutLeftSlope12,
    [SHAPE_SLOPE13] = Shape_PushOutLeftSlope13,
    [SHAPE_ONE_WAY] = Shape_PushOutNone,
    [SHAPE_LADDER] = Shape_PushOutBlock,
};

// 右への押し出し, along = y, depth = ~x (左右を反転して渡すので, 左右反転した形状の Shape_PushOutLeftSlope* を使う)
static const ShapePushOutFunc sShapePushOutRight[16] = {
    [SHAPE_EMPTY] = Shape_PushOutNone,
    [SHAPE_BLOCK] = Shape_PushOutBlock,
    [SHAPE_SLOPE2] = Shape_PushOutLeftSlope9,
    [SHAPE_SLOPE3] = Shape_PushOutLeftSlope8,
    [SHAPE_SLOPE4] = Shape_PushOutLeftSlope13,
    [SHAPE_SLOPE5] = Shape_PushOutLeftSlope12,
    [SHAPE_SLOPE6] = Shape_PushOutLeftSlope11,
    [SHAPE_SLOPE7] = Shape_PushOutLeftSlope10,
    [SHAPE_SLOPE8] = Shape_PushOutLeftSlope3,
    [SHAPE_SLOPE9] = Shape_PushOutLeftSlope2,
    [SHAPE_SLOPE10] = Shape_PushOutLeftSlope7,
    [SHAPE_SLOPE11] = Shape_PushOutLeftSlope6,
    [SHAPE_SLOPE12] = Shape_PushOutLeftSlope5,
    [SHAPE_SLOPE13] = Shape_PushOutLeftSlope4,
    [SHAPE_ONE_WAY] = Shape_PushOutNone,
    [SHAPE_LADDER] = Shape_PushOutBlock,
};

static s32 Shape_PushOutNone(s32 along, s32 depth) { return 0; }

static s32 Shape_PushOutBlock(s32 along, s32 depth) { return ~depth; }

static s32 Shape_PushOutUpSlope2(s32 along, s32 depth) {
  depth += (along >> 1) - PIXEL(16);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

static s32 Shape_PushOutUpSlope3(s32 along, s32 depth) {
  depth += (along >> 1) - PIXEL(8);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

static s32 Shape_PushOutUpSlope4(s32 along, s32 depth) {
  depth += (along >> 2) - PIXEL(16);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

static s32 Shape_PushOutUpSlope5(s32 along, s32 depth) {
  depth += (along >> 2) - PIXEL(12);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

static s32 Shape_PushOutUpSlope6(s32 along, s32 depth) {
  depth += (along >> 2) - PIXEL(8);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

static s32 Shape_PushOutUpSlope7(s32 along, s32 depth) {
  depth += (along >> 2) - PIXEL(4);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

// depth > along/2
static s32 Shape_PushOutUpSlope8(s32 along, s32 depth) {
  depth -= (along >> 1);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

// depth > along/2 + 8
static s32 Shape_PushOutUpSlope9(s32 along, s32 depth) {
  depth -= (along >> 1) + PIXEL(8);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

// depth > along/4
static s32 Shape_PushOutUpSlope10(s32 along, s32 depth) {
  depth -= (along >> 2);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

static s32 Shape_PushOutUpSlope11(s32 along, s32 depth) {
  depth -= (along >> 2) + PIXEL(4);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

static s32 Shape_PushOutUpSlope12(s32 along, s32 depth) {
  depth -= (along >> 2) + PIXEL(8);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

static s32 Shape_PushOutUpSlope13(s32 along, s32 depth) {
  depth -= (along >> 2) + PIXEL(12);
  if (depth > 0) {
    return -depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope2(s32 along, s32 depth) {
  if (depth < (along >> 1)) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope3(s32 along, s32 depth) {
  if (depth < ((along >> 1) + PIXEL(8))) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope4(s32 along, s32 depth) {
  if (depth < (along >> 2)) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope5(s32 along, s32 depth) {
  if (depth < ((along >> 2) + PIXEL(4))) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope6(s32 along, s32 depth) {
  if (depth < ((along >> 2) + PIXEL(8))) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope7(s32 along, s32 depth) {
  if (depth < ((along >> 2) + PIXEL(12))) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope8(s32 along, s32 depth) {
  if (depth < (PIXEL(16) - (along >> 1))) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope9(s32 along, s32 depth) {
  if (depth < (PIXEL(16) - (along >> 1))) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope10(s32 along, s32 depth) {
  if (depth < (PIXEL(16) - (along >> 2))) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope11(s32 along, s32 depth) {
  if (depth < (PIXEL(12) - (along >> 2))) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope12(s32 along, s32 depth) {
  if (depth < (PIXEL(8) - (along >> 2))) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutDownSlope13(s32 along, s32 depth) {
  if (depth < (PIXEL(4) - (along >> 2))) {
    return ~depth;
  }
  return 0;
}

static s32 Shape_PushOutLeftSlope3(s32 along, s32 depth) {
  s32 val;
  if (along >= PIXEL(8)) {
    return ~depth;
  }
  depth -= PIXEL(16);
  val = depth + (along << 1);
  if (val > 0) {
    return -val;
  }
  return 0;
}

static s32 Shape_PushOutLeftSlope2(s32 along, s32 depth) {
  s32 val;
  if (along >= PIXEL(8)) {
    depth -= PIXEL(16);
    val = depth + ((along - PIXEL(8)) << 1);
    if (val <= 0) {
      return 0;
    }
  } else {
    return 0;
  }
  return -val;
}

static s32 Shape_PushOutLeftSlope7(s32 along, s32 depth) {
  s32 Y;
  if (along >= PIXEL(4)) {
    return ~depth;
  }
  depth -= PIXEL(16);
  Y = depth + (along << 2);
  if (Y > 0) {
    return -Y;
  }
  return 0;
}

static s32 Shape_PushOutLeftSlope6(s32 along, s32 depth) {
  s32 Y;
  if (along < PIXEL(4)) {
    return 0;
  }
  if (along >= PIXEL(8)) {
    return ~depth;
  }

  depth -= PIXEL(16);
  Y = depth + ((along - PIXEL(4)) << 2);
  if (Y > 0) {
    return -Y;
  }
  return 0;
}

static s32 Shape_PushOutLeftSlope5(s32 along, s32 depth) {
  s32 Y;
  if (along < PIXEL(8)) return 0;
  if (along >= PIXEL(12)) return ~depth;

  depth -= PIXEL(16);
  Y = depth + ((along - PIXEL(8)) << 2);
  if (Y > 0) return -Y;
  return 0;
}

static s32 Shape_PushOutLeftSlope4(s32 along, s32 depth) {
  s32 Y;
  if (along < PIXEL(12)) return 0;

  depth -= PIXEL(16);
  Y = depth + ((along - PIXEL(12)) << 2);
  if (Y > 0) return -Y;
  return 0;
}

static s32 Shape_PushOutLeftSlope9(s32 along, s32 depth) {
  if (along < PIXEL(8)) {
    return 0;
  }
  if (depth >= (along - PIXEL(8)) * 2) {
    return 0;
  }
  return ~depth;
}

static s32 Shape_PushOutLeftSlope8(s32 along, s32 depth) {
  if (along >= PIXEL(8)) {
    return ~depth;
  }
  if (depth >= along * 2) {
    return 0;
  }
  return ~depth;
}

static s32 Shape_PushOutLeftSlope13(s32 along, s32 depth) {
  if (along < PIXEL(12)) {
    return 0;
  }
  if (depth >= (along - PIXEL(12)) * 4) {
    return 0;
  }
  return ~depth;
}

static s32 Shape_PushOutLeftSlope12(s32 along, s32 depth) {
  if (along < PIXEL(8)) {
    return 0;
  }
  if (along >= PIXEL(12)) {
    return ~depth;
  }
  if (depth >= (along - PIXEL(8)) * 4) {
    return 0;
  }
  return ~depth;
}

static s32 Shape_PushOutLeftSlope11(s32 along, s32 depth) {
  if (along < PIXEL(4)) {
    return 0;
  }
  if (along >= PIXEL(8)) {
    return ~depth;
  }
  if (depth >= (along - PIXEL(4)) * 4) {
    return 0;
  }
  return ~depth;
}

static s32 Shape_PushOutLeftSlope10(s32 along, s32 depth) {
  if (along >= PIXEL(4)) {
    return ~depth;
  }
  if (depth >= along * 4) {
    return 0;
  }
  return ~depth;
}

/**
 * @brief 座標 (x, y) を含む Collider を探し, その Collider の TileAttr を返す
 * @param x Coord X
 * @param y Coord Y
 * @return 見つかった Collider の attr (どの Collider にも含まれない場合は 0)
 * @note 見つかったときは sConveyor.x にその Collider の X 方向の移動量 (center.x - prevCenter.x) を入れる
 */
static TileAttr Collider_GetAttrAt(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < gWorld.map.colliderLen; i++) {
    if ((u32)(COLLIDER(i).hw * 2) > (u32)(x - COLLIDER(i).center.x + COLLIDER(i).hw)) {
      if ((u32)(COLLIDER(i).hh * 2) > (u32)(y - COLLIDER(i).center.y + COLLIDER(i).hh - 1)) {
        sConveyor.x = COLLIDER(i).center.x - COLLIDER(i).prevCenter.x;
        return COLLIDER(i).attr;
      }
    }
  }
  return 0;
}

/**
 * @brief 座標 (x, y) が Collider (物理的に干渉する Entity) によって上に押し出された後の Y 座標を返す
 * @param x Coord X
 * @param y Coord Y
 * @return Collider の上端まで押し出した後の Y (干渉する Collider がない場合は引数の y と同じ値)
 */
static s32 Collider_PushOutUp(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < gWorld.map.colliderLen; i++) {
    if ((u32)(COLLIDER(i).hw * 2) > (u32)(x - COLLIDER(i).center.x + COLLIDER(i).hw)) {  // (x > (center_x - hw)) && (x < (center_x + hw))
      if ((u32)(COLLIDER(i).hh * 2) > (u32)(y - COLLIDER(i).center.y + COLLIDER(i).hh - 1)) {
        y = COLLIDER(i).center.y - COLLIDER(i).hh;
        return Collider_PushOutUp(x, y);
      }
    }
  }
  return y;
}

/**
 * @brief 座標 (x, y) が Collider (物理的に干渉する Entity) によって下に押し出された後の Y 座標を返す
 * @details すり抜け床や徐々に沈む床の Collider (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return Collider の下端の 1 つ下まで押し出した後の Y (干渉する Collider がない場合は引数の y と同じ値)
 * @note 0x0800AD50
 */
s32 Collider_PushOutDown(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < gWorld.map.colliderLen; i++) {
    if ((u32)(COLLIDER(i).hw * 2) > (u32)(x - COLLIDER(i).center.x + COLLIDER(i).hw)) {
      if ((u32)(COLLIDER(i).hh * 2) > (u32)(y - COLLIDER(i).center.y + COLLIDER(i).hh - 1)) {
        if ((COLLIDER(i).attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP)) == 0) {
          y = COLLIDER(i).center.y + COLLIDER(i).hh + 1;
          return Collider_PushOutDown(x, y);  // 押し出した先に、別のColliderがあるかもしれないので、押し出した先で再度チェックが必要
        }
      }
    }
  }
  return y;
}

/**
 * @brief 座標 (x, y) が Collider (物理的に干渉する Entity) によって左に押し出された後の X 座標を返す
 * @details すり抜け床や徐々に沈む床の Collider (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return Collider の左端の 1 つ左まで押し出した後の X (干渉する Collider がない場合は引数の x と同じ値)
 */
s32 Collider_PushOutLeft(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < gWorld.map.colliderLen; i++) {
    if ((u32)(COLLIDER(i).hw * 2) > (u32)(x - COLLIDER(i).center.x + COLLIDER(i).hw)) {
      if ((u32)(COLLIDER(i).hh * 2) > (u32)(y - COLLIDER(i).center.y + COLLIDER(i).hh - 1)) {
        if ((COLLIDER(i).attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP)) == 0) {
          x = (COLLIDER(i).center.x - COLLIDER(i).hw) - 1;
          return Collider_PushOutLeft(x, y);  // 押し出した先に、別のColliderがあるかもしれないので、押し出した先で再度チェックが必要
        }
      }
    }
  }
  return x;
}

/**
 * @brief 座標 (x, y) が Collider (物理的に干渉する Entity) によって右に押し出された後の X 座標を返す
 * @details すり抜け床や徐々に沈む床の Collider (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param x Coord X
 * @param y Coord Y
 * @return Collider の右端のすぐ右まで押し出した後の X (干渉する Collider がない場合は引数の x と同じ値)
 */
s32 Collider_PushOutRight(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < gWorld.map.colliderLen; i++) {
    if ((u32)(COLLIDER(i).hw * 2) > (u32)(x - COLLIDER(i).center.x + COLLIDER(i).hw)) {
      if ((u32)(COLLIDER(i).hh * 2) > (u32)(y - COLLIDER(i).center.y + COLLIDER(i).hh - 1)) {
        if ((COLLIDER(i).attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP)) == 0) {
          x = COLLIDER(i).center.x + COLLIDER(i).hw;
          return Collider_PushOutRight(x, y);  // 押し出した先に、別のColliderがあるかもしれないので、押し出した先で再度チェックが必要
        }
      }
    }
  }
  return x;
}

/**
 * @brief X 座標 x の縦線上を fromY から下へ toY まで動いたとき, 最初にぶつかる Collider の上端の Y 座標を返す
 * @param x Coord X
 * @param fromY 動き始めの Y
 * @param toY 動き終わりの Y
 * @return 上端にぶつかった Y (ぶつからない場合は toY), toY < fromY のときは Collider_PushOutUp(x, toY) の結果
 */
s32 Collider_SweepUp(s32 x, s32 fromY, s32 toY) {
  s32 i, half;
  if (toY < fromY) {
    return Collider_PushOutUp(x, toY);
  }
  half = (toY - fromY) >> 1;
  fromY += half;
  for (i = 0; i < gWorld.map.colliderLen; i++) {
    if ((u32)(COLLIDER(i).hw * 2) > (u32)(x - COLLIDER(i).center.x + COLLIDER(i).hw)) {
      const u32 hh = COLLIDER(i).hh + half;
      if ((u32)(hh * 2) > (u32)(fromY - COLLIDER(i).center.y + hh)) {
        s32 top = COLLIDER(i).center.y - COLLIDER(i).hh;
        if (toY > top) {
          toY = top;
        }
      }
    }
  }
  return toY;
}

/**
 * @brief X 座標 x の縦線上を fromY から上へ toY まで動いたとき, 最初にぶつかる Collider の下端の 1 つ下の Y 座標を返す
 * @details すり抜け床や徐々に沈む床の Collider (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param x Coord X
 * @param fromY 動き始めの Y
 * @param toY 動き終わりの Y
 * @return 下端にぶつかった Y (ぶつからない場合は toY), toY > fromY のときは Collider_PushOutDown(x, toY) の結果
 */
s32 Collider_SweepDown(s32 x, s32 fromY, s32 toY) {
  s32 i, half;
  if (toY > fromY) {
    return Collider_PushOutDown(x, toY);
  }
  half = (fromY - toY) >> 1;
  fromY -= half;
  for (i = 0; i < gWorld.map.colliderLen; i++) {
    if ((u32)(COLLIDER(i).hw * 2) > (u32)(x - COLLIDER(i).center.x + COLLIDER(i).hw)) {
      const u32 hh = COLLIDER(i).hh + half;
      if ((u32)(hh * 2) >= (u32)(fromY - COLLIDER(i).center.y + hh)) {
        s32 bottom = COLLIDER(i).center.y + COLLIDER(i).hh + 1;
        if (toY < bottom) {
          if ((COLLIDER(i).attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP)) == 0) {
            toY = bottom;
          }
        }
      }
    }
  }
  return toY;
}

/**
 * @brief Y 座標 y の横線上を fromX から右へ toX まで動いたとき, 最初にぶつかる Collider の左端の 1 つ左の X 座標を返す
 * @details すり抜け床や徐々に沈む床の Collider (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param fromX 動き始めの X
 * @param y Coord Y
 * @param toX 動き終わりの X
 * @return 左端にぶつかった X (ぶつからない場合は toX), toX < fromX のときは Collider_PushOutLeft(toX, y) の結果
 */
s32 Collider_SweepLeft(s32 fromX, s32 y, s32 toX) {
  s32 i, half;
  if (toX < fromX) {
    return Collider_PushOutLeft(toX, y);
  }
  half = (toX - fromX) >> 1;
  fromX += half;
  for (i = 0; i < gWorld.map.colliderLen; i++) {
    if ((u32)(COLLIDER(i).hh * 2) > (u32)(y - COLLIDER(i).center.y + COLLIDER(i).hh)) {
      const u32 hw = COLLIDER(i).hw + half;
      if ((u32)(hw * 2) > (u32)(fromX - COLLIDER(i).center.x + hw)) {
        s32 left = COLLIDER(i).center.x - COLLIDER(i).hw;
        if (toX > left) {
          if ((COLLIDER(i).attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP)) == 0) {
            toX = left - 1;
          }
        }
      }
    }
  }
  return toX;
}

/**
 * @brief Y 座標 y の横線上を fromX から左へ toX まで動いたとき, 最初にぶつかる Collider の右端のすぐ右の X 座標を返す
 * @details すり抜け床や徐々に沈む床の Collider (TATTR_SOFT_PLATFORM, TATTR_ANTTRAP) は無視する
 * @param fromX 動き始めの X
 * @param y Coord Y
 * @param toX 動き終わりの X
 * @return 右端のすぐ右の X (ぶつからない場合は toX), toX > fromX のときは Collider_PushOutRight(toX, y) の結果
 */
s32 Collider_SweepRight(s32 fromX, s32 y, s32 toX) {
  s32 i, half;
  if (toX > fromX) {
    return Collider_PushOutRight(toX, y);
  }
  half = (fromX - toX) >> 1;
  fromX -= half;
  for (i = 0; i < gWorld.map.colliderLen; i++) {
    if ((u32)(COLLIDER(i).hh * 2) > (u32)(y - COLLIDER(i).center.y + COLLIDER(i).hh)) {
      const u32 hw = COLLIDER(i).hw + half;
      if ((u32)(hw * 2) > (u32)(fromX - COLLIDER(i).center.x + hw)) {
        s32 right = COLLIDER(i).center.x + COLLIDER(i).hw;
        if (toX < right) {
          if ((COLLIDER(i).attr & (TATTR_SOFT_PLATFORM | TATTR_ANTTRAP)) == 0) {
            toX = right;
          }
        }
      }
    }
  }
  return toX;
}

// i / n を i = base から 1024 個並べる (gChunkY, gChunkX を作るため)
#define DIV1(i, n) ((i) / (n))
#define DIV4(i, n) DIV1(i, n), DIV1((i) + 1, n), DIV1((i) + 2, n), DIV1((i) + 3, n)
#define DIV16(i, n) DIV4(i, n), DIV4((i) + 4, n), DIV4((i) + 8, n), DIV4((i) + 12, n)
#define DIV64(i, n) DIV16(i, n), DIV16((i) + 16, n), DIV16((i) + 32, n), DIV16((i) + 48, n)
#define DIV256(i, n) DIV64(i, n), DIV64((i) + 64, n), DIV64((i) + 128, n), DIV64((i) + 192, n)
#define DIV1024(i, n) DIV256(i, n), DIV256((i) + 256, n), DIV256((i) + 512, n), DIV256((i) + 768, n)

// タイル座標 (TILE_POS(y)) からチャンクの段を引く表 (= TILE_POS(y) / 10), 詳しくは chunk.h
const u8 gChunkY[2048] = {DIV1024(0, DISPLAY_HEIGHT / 16), DIV1024(1024, DISPLAY_HEIGHT / 16)};  // 0x08338EE8

// タイル座標 (TILE_POS(x)) からチャンクの列を引く表 (= TILE_POS(x) / 15)
const u8 gChunkX[3072] = {DIV1024(0, DISPLAY_WIDTH / 16), DIV1024(1024, DISPLAY_WIDTH / 16), DIV1024(2048, DISPLAY_WIDTH / 16)};  // 0x083396E8

static const MapDef* const sMapDefs[STAGE_COUNT] = {
    [ST_NONE] = &gStage0MapDef,
    [ST_SPACECRAFT] = &gSpacecraftMapDef,
    [ST_VOLCANO] = &gVolcanoMapDef,
    [ST_OCEAN] = &gOceanMapDef,
    [ST_REPAIR_FACTORY] = &gRepairFactoryMapDef,
    [ST_OLD_RESIDENTIAL] = &gOldResidentialMapDef,
    [ST_MISSILE_FACTORY] = &gMissileFactoryMapDef,
    [ST_TWILIGHT_DESERT] = &gTwilightDesertMapDef,
    [ST_ANATRE_FOREST] = &gAnatreForestMapDef,
    [ST_ICE_BASE] = &gIceBaseMapDef,
    [ST_AREA_X2] = &gAreaX2MapDef,
    [ST_E_FACILITY] = &gEnergyFacilityMapDef,
    [ST_SNOWY_PLAINS] = &gSnowyPlainsMapDef,
    [ST_SUNKEN_LIBRARY] = &gSunkenLibraryMapDef,
    [ST_GIANT_ELEVATOR] = &gGiantElevatorMapDef,
    [ST_SUB_ARCADIA] = &gSubArcadiaMapDef,
    [ST_WEILS_LABO] = &gWeilLaboMapDef,
    [ST_BASE] = &gResistanceBaseMapDef,
};  // 0x0833A2E8
