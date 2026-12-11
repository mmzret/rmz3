#include "gfx.h"

#include "gba/gba.h"
#include "global.h"
#include "graphic.h"
#include "motion.h"

// GraphicTransfer.type
enum TransferType {
  TT_GRAPHIC,    // Graphic
  TT_BG_MAP,     // BG map
  TT_VRAM_FILL,  // VRAM fill
};

/**
 * @brief 0x080036cc の関数で src -> dst に転送が行われる (Transfer gfx data from src to dest by 0x080036cc)
 * @details Graphic構造体、Bgmapなどさまざまなグラフィックデータを転送する (gfx data is Graphic struct, Bgmap, etc...)
 */
typedef struct GraphicTransfer {
  u32 type : 2;       // 0x00.0, see TransferType
  u32 bytesize : 30;  // 0x00.2
  void* dst;          // 0x04
  void* src;          // 0x08
} GraphicTransfer;
static_assert(sizeof(GraphicTransfer) == 12);

typedef struct {
  u32 bytesize;  // 0x00, buffer のサイズ
  void* buffer;  // 0x04, BGマップのバッファ
  u32 dst;       // 0x08, buffer の転送先
  u32 backdrop;  // 0x0C, BG0に何も描画されないときのデフォルトカラー
} BG0Manager;
static_assert(sizeof(GraphicTransfer) == 12);

// グラフィックデータを転送するタスクマネージャ (Graphic transfer task manager)
// 毎フレーム、ここに入っているタスクが 関数 0x080036cc で実行されグラフィックデータが転送される
typedef struct GraphicTransferManager {
  s32 len;                    // 0x00, .tasks のうち、有効なタスク数(.tasks length)
  GraphicTransfer tasks[16];  // 0x04
  BG0Manager bg0;             // 0xC4
} GraphicTransferManager;
static_assert(sizeof(GraphicTransferManager) == 212);

static GraphicTransferManager gGraphicTransferManager;  // 0x02001F00

/**
 * @brief VRAM全体を 0x11111111 で埋める (Reset VRAM by filling 0x11111111)
 */
void ClearVRAM(void) {
  gGraphicTransferManager.len = 0;
  gGraphicTransferManager.bg0.buffer = NULL;
  DmaFill32(3, 0x11111111, VRAM, VRAM_SIZE);
}

/**
 * @brief 0x02001f00 のタスクどおりに転送を行う
 */
void doGraphicTransferTasks(void) {
  s32 i;
  GraphicTransferManager* gtman = &gGraphicTransferManager;
  s32 len = gtman->len;

  if ((gtman->bg0).buffer != NULL) {
    // buffer を dst に転送した後で, backdrop で buffer をクリア
    DmaCopy32(3, (gtman->bg0).buffer, (void*)(VRAM + (gtman->bg0).dst), (gtman->bg0).bytesize);
    DmaFill32(3, (gtman->bg0).backdrop, (gtman->bg0).buffer, (gtman->bg0).bytesize);
  }

  while (len != 0) {
    GraphicTransfer* t = &gGraphicTransferManager.tasks[--len];
    u32 type = t->type;
    if (type != TT_GRAPHIC) {
      if (type == TT_BG_MAP) {
        // 1: BG map
        if (t->bytesize < 32) {
          CpuCopy16(t->src, VRAM + t->dst, t->bytesize);
        } else {
          CpuFastCopy(t->src, VRAM + t->dst, t->bytesize);
        }
      } else {
        // 2, 3: VRAM fill
        CpuFastFill(t->src, VRAM + t->dst, t->bytesize);
      }
    } else {
      LoadGraphic((void*)t->src, t->dst);  // 0: Graphic
    }
  }

  gGraphicTransferManager.len = 0;
}

// このグラフィックを構成するGBAタイル1枚あたりのバイト数(e.g. 4bpp: AGB_TILESIZE(g) = 32, 8bpp: 64)
#define AGB_TILESIZE(g) ((u32)g->tilesize << 3)

// 0x080037C0
void LoadGraphic(const Graphic* g, void* dst_vram_offset) {
  if (g->size != 0) {
    dst_vram_offset += g->tileId * AGB_TILESIZE(g);

    // VRAM layout
    if (g->map2d) {
      void* src = SELF_REL_PTR(&g->src);
      s32 size = g->size;

      if (g->lz77) {
        while (size > 0) {
          // block
          //   u32 bytesize : 30;   // bit0..30
          //   u32 compressed : 1;  // bit31
          //   u8 data[.bytesize];
          if ((*(u32*)src) & (1 << 31)) {
            u32 buf[8];
            CpuFastCopy(VRAM + dst_vram_offset + g->rowsize, buf, 32);
            LZ77UnCompVram(src + 4, VRAM + dst_vram_offset);
            CpuFastCopy(buf, VRAM + dst_vram_offset + g->rowsize, 32);
          } else {
            CpuFastCopy(src + 4, VRAM + dst_vram_offset, g->rowsize);
          }
          // Next row
          dst_vram_offset += AGB_TILESIZE(g) << 5;  // BGマップは 1行32タイルなので (<< 5) で次の行に移動
          size -= (*(u32*)src) & 0x7FFFFFFF;
          src += (*(u32*)src) & 0x7FFFFFFF;
        }

      } else if (g->rlu) {
        while (size > 0) {
          // block
          //   u32 bytesize : 30;   // bit0..30
          //   u32 compressed : 1;  // bit31
          //   u8 data[.bytesize];
          if ((*(u32*)src) & (1 << 31)) {
            RLUnCompVram(src + 4, VRAM + dst_vram_offset);
          } else {
            CpuFastCopy(src + 4, VRAM + dst_vram_offset, g->rowsize);
          }
          // Next row
          dst_vram_offset += AGB_TILESIZE(g) << 5;  // BGマップは 1行32タイルなので (<< 5) で次の行に移動
          size -= (*(u32*)src) & 0x7FFFFFFF;
          src += (*(u32*)src) & 0x7FFFFFFF;
        }

      } else {
        while (size > 0) {
          CpuFastCopy((void*)src, VRAM + dst_vram_offset, g->rowsize);
          // Next row
          dst_vram_offset += AGB_TILESIZE(g) << 5;  // BGマップは 1行32タイルなので (<< 5) で次の行に移動
          src += g->rowsize;
          size -= g->rowsize;
        }
      }

    } else {
      if (g->lz77) {
        LZ77UnCompVram(SELF_REL_PTR(&g->src), VRAM + dst_vram_offset);
      } else if (g->rlu) {
        RLUnCompVram(SELF_REL_PTR(&g->src), VRAM + dst_vram_offset);
      } else {
        CpuFastCopy(SELF_REL_PTR(&g->src), VRAM + dst_vram_offset, g->size);
      }
    }
  }
}

/**
 * @brief Graphic構造体を gGraphicTransferManager(0x02001f00) に追加する
 * @note 0x08003934
 */
s32 RequestGraphicTransfer(const void* g, void* dst_vram_offset) {
  u32 i;

  // Check same request
  for (i = 0; i < gGraphicTransferManager.len; i++) {
    if (((Graphic*)gGraphicTransferManager.tasks[i].src == g) && (gGraphicTransferManager.tasks[i].dst == dst_vram_offset)) {
      return 0;  // Already requested
    }
  }
  if ((u32)gGraphicTransferManager.len < 16) {
    gGraphicTransferManager.tasks[i].dst = dst_vram_offset;
    gGraphicTransferManager.tasks[i].type = TT_GRAPHIC;
    gGraphicTransferManager.tasks[i].src = (void*)g;
    gGraphicTransferManager.len++;
    return 0;
  }
  return -1;
}

/**
 * @brief BGマップを gGraphicTransferManager(0x02001f00) に追加する
 * @return 0(success), -1(fail)
 * @note 0x080039AC
 */
s32 RequestBgMapTransfer(u16* src, void* dst_vram_offset, s32 bytesize) {
  const s32 len = gGraphicTransferManager.len;
  if (len < 16) {
    gGraphicTransferManager.tasks[len].type = TT_BG_MAP;
    gGraphicTransferManager.tasks[len].bytesize = bytesize;
    gGraphicTransferManager.tasks[len].dst = dst_vram_offset;
    gGraphicTransferManager.tasks[len].src = src;
    gGraphicTransferManager.len++;
    return 0;
  }
  return -1;
}

/**
 * @return 0(success), -1(fail)
 * @note 0x08003A08
 * @remark バイル研究所くらいでしか使ってない
 */
s32 RequestVRAMFill(u32 fillval, void* dst_vram_offset, s32 bytesize) {
  const s32 len = gGraphicTransferManager.len;
  if (len < 16) {
    gGraphicTransferManager.tasks[len].type = TT_VRAM_FILL;
    gGraphicTransferManager.tasks[len].bytesize = bytesize;
    gGraphicTransferManager.tasks[len].dst = dst_vram_offset;
    gGraphicTransferManager.tasks[len].src = (void*)fillval;
    gGraphicTransferManager.len++;
    return 0;
  }
  return -1;
}

// 0x08003A64
void EnableBG0(BgMapEntry* buffer, u32 dst, u32 bytesize, u16 backdrop) {
  gGraphicTransferManager.bg0.buffer = (void*)buffer;
  gGraphicTransferManager.bg0.dst = dst;
  gGraphicTransferManager.bg0.bytesize = bytesize;
  gGraphicTransferManager.bg0.backdrop = ((((u32)backdrop) << 16) | backdrop);
  DmaFill32(3, gGraphicTransferManager.bg0.backdrop, buffer, bytesize);
}

// Disable BG0 (HUD layer)
void DisableBG0(void) {
  gGraphicTransferManager.bg0.buffer = NULL;
  return;
}
