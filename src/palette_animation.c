#include "palette_animation.h"

#include "gba/gba.h"
#include "gfx.h"
#include "global.h"
#include "palette.h"

// パレットを時間経過で(指定した色に)変化させる処理 e.g. CMD室の世界地図のglowエフェクト

PaletteAnimationManager gPaletteAnimationManager;  // 0x02001FE0

extern const s32 gPlttAnimDataOffsets[];
extern const AnimCmd* const* const gPlttAnimScriptTable[];

// 0x08003DD8
void RemoveAllPaletteAnimations(void) {
  s32 i;
  for (i = 0; i < MAX_PLTT_ANIM; i++) {
    gPaletteAnimationManager.ids[i] = 0;
  }
}

static inline void TransferPalettes(PaletteAnimation* b, PlttAnimData* pal) {
  s16 len = (pal->end - pal->start) + 1;  // 転送する色数 (len * 2 = 転送するバイト数)
  // param は今回転送するパレットのインデックス
  if ((b->offsetByte & 0x1FF) == 0) {
    u16* src = (u16*)(pal + 1) + (b->m).table[(b->m).id][(b->m).cmdIdx].param * len;
    CpuCopy16(src, (u8*)gPaletteManager.buf + (b->offsetByte + (pal->start << 1)), len * 2);
  } else {
    u16* src = (u16*)(pal + 1) + (b->m).table[(b->m).id][(b->m).cmdIdx].param * len;
    CpuCopy16(src, (u8*)gPaletteManager.buf + (b->offsetByte + ((pal->start << 1) & 0x1F)), len * 2);
  }
}

/**
 * @brief 現在有効な PaletteAnimation の今の色を gPaletteManager.buf に転送する
 * @note アニメーションのステートの更新はしない
 * @note 0x08003DF4
 */
void TransferAnimatedPalettesToPaletteBuffer(void) {
  s32 i;
  for (i = 0; i < MAX_PLTT_ANIM; i++) {
    if (gPaletteAnimationManager.ids[i] != 0) {
      PaletteAnimation* b = &gPaletteAnimationManager.anims[i];
      if (!b->paused) TransferPalettes(b, b->pal);
    }
  }
}

/**
 * @brief すべてのパレットアニメーションを一時停止する, メニュー画面に入るときなど
 * @note 0x08003ECC
 */
void PauseAllPaletteAnimations(void) {
  s32 i;
  for (i = 0; i < MAX_PLTT_ANIM; i++) {
    if (gPaletteAnimationManager.ids[i] != 0) {
      gPaletteAnimationManager.anims[i].paused = TRUE;
    }
  }
}

/**
 * @brief メニュー画面から出る時
 * @note 0x08003EF4
 */
void ResumeAllPaletteAnimations(void) {
  s32 i;
  for (i = 0; i < MAX_PLTT_ANIM; i++) {
    if (gPaletteAnimationManager.ids[i] != 0) {
      if (gPaletteAnimationManager.anims[i].paused) {
        gPaletteAnimationManager.anims[i].paused = FALSE;
      } else {
        gPaletteAnimationManager.ids[i] = 0;
      }
    }
  }
}

/**
 * @brief IDで指定したパレットアニメーションを開始する
 * @param id パレットアニメーションのID 0x085be764 のidx
 * @param dst_byte_ofs アニメーション転送先のバイトオフセット ( PlttAnimData の示すオフセットにさらに加算される, ほどんどの場合　0)
 * @note 0x08003F2C
 */
void StartPaletteAnimation(u16 id, u16 dst_byte_ofs) {
  s32 i;

  for (i = 0; i < MAX_PLTT_ANIM; i++) {
    if (gPaletteAnimationManager.ids[i] == (id + 1)) {
      return;
    }
  }
  for (i = 0; i < MAX_PLTT_ANIM; i++) {
    if (gPaletteAnimationManager.ids[i] == 0) break;
  }
  if (i != MAX_PLTT_ANIM) {
    PaletteAnimation* b = &gPaletteAnimationManager.anims[i];
    PlttAnimData* pal;

    pal = (PlttAnimData*)&gPlttAnimDataOffsets[id];
    b->pal = (PlttAnimData*)(*(u32*)pal + (u32)pal);
    b->cmds = (AnimCmd**)gPlttAnimScriptTable[id];
    b->paused = FALSE;
    b->offsetByte = dst_byte_ofs;
    Anim_Init(&b->m, (const AnimCmd* const*)b->cmds);
    Anim_Play(&b->m, 0);
    pal = b->pal;
    TransferPalettes(b, pal);
    gPaletteAnimationManager.ids[i] = (id + 1);  // 0 は 空きエントリを意味するので、blinkIDに1を加えている
  }
}

/**
 * @brief idで指定したパレットアニメーションを1フレーム進める
 * @note 0x08004068
 */
u32 StepPaletteAnimation(u16 id) {
  PaletteAnimation* b;
  s32 i;

  id++;
  for (i = 0; i < MAX_PLTT_ANIM; i++) {
    if (gPaletteAnimationManager.ids[i] == id) break;
  }
  if (i == MAX_PLTT_ANIM) {
    return ANIM_END;
  }
  b = &gPaletteAnimationManager.anims[i];
  Anim_Update(&b->m);
  return b->m.state;
}

/**
 * @brief idで指定したパレットアニメーションを終了する
 * @note 0x080040B4
 */
void RemovePaletteAnimation(u16 id) {
  s32 i;

  id++;
  for (i = 0; i < MAX_PLTT_ANIM; i++) {
    if (gPaletteAnimationManager.ids[i] == id) break;
  }
  if (i != MAX_PLTT_ANIM) gPaletteAnimationManager.ids[i] = 0;
}
