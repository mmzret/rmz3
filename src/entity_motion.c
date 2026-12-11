#include "entity.h"
#include "entity_macros.h"
#include "gfx.h"
#include "global.h"
#include "graphic.h"
#include "graphics/chara.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "palette.h"
#include "sprite.h"

// これらのデータの並び順が意味的に不自然なのは、おそらくこれらが1つのTU内で COMMON として定義されているからだろう (シンボル名に依存するらしい)
COMMON_DATA u16 gCharaPalIDs[CHARA_SPRITE_COUNT + 56] = {};     // 0x0202F390, CharaスプライトのパレットIDが入っている (gCharaGraphicOffsets)
COMMON_DATA u16 gObjectPalIDs[OBJECT_SPRITE_COUNT + 2] = {};    // 0x0202F590, ObjectスプライトのパレットIDが入っている (gObjectGraphics)
COMMON_DATA u16 gObjectTilenums[OBJECT_SPRITE_COUNT + 2] = {};  // 0x0202F790, Objectスプライトのタイル番号が入っている (gObjectGraphics)
COMMON_DATA u16 gCharaTilenums[CHARA_SPRITE_COUNT + 56] = {};   // 0x0202F990, Charaスプライトのタイル番号が入っている (gCharaGraphicOffsets)

static inline void* GetSelfRelPtr(const u32* p) { return (void*)(*p + (u32)p); }

/**
 * @note 直接呼ばずに EnableSpriteAnimation_Normal() を呼ぶ
 */
void Entity_InitSprite(Entity* p) {
  Sprite* spr = &p->spr;
  Anim_Init(&p->motion, gObjectAnimationsTable[0]);
  Sprite_InitRegular(spr, (Metasprite*)gObjectMetaspriteTable[0], &p->pos);

  SET_SPRITE_XFLIP(*spr, (p->flags & X_FLIP) != 0);
  SET_SPRITE_YFLIP(*spr, (p->flags & Y_FLIP) != 0);

  p->spriteID = 0xFF;
  p->flags |= USE_COMMON_OAM_RENDERER;
  p->flags &= ~AFFINE;
  p->flags2 &= ~SCALEROT;
  p->flags2 &= ~ENTITY_FLAG2_B1;
  p->flags2 &= ~CHARA;
  p->flags2 &= ~PALETTE_FORCED;
}

void Entity_InitRotatableSprite(Entity* p) {
  Sprite* spr = &p->spr;
  Anim_Init(&p->motion, gObjectAnimationsTable[0]);
  Sprite_InitRotatable(spr, (Metasprite*)gObjectMetaspriteTable[0], &p->pos);

  SET_SPRITE_XFLIP(*spr, (p->flags & X_FLIP) != 0);
  SET_SPRITE_YFLIP(*spr, (p->flags & Y_FLIP) != 0);

  p->spriteID = 0xFF;
  p->angle = 0;
  p->flags |= USE_COMMON_OAM_RENDERER;
  p->flags |= AFFINE;
  p->flags2 &= ~SCALEROT;
  p->flags2 &= ~ENTITY_FLAG2_B1;
  p->flags2 &= ~CHARA;
  p->flags2 &= ~PALETTE_FORCED;
}

void Entity_InitAffineSprite(Entity* p) {
  Sprite* spr = &p->spr;
  Anim_Init(&p->motion, gObjectAnimationsTable[0]);
  Sprite_InitScaleRotateDouble(spr, (Metasprite*)gObjectMetaspriteTable[0], &p->pos);

  SET_SPRITE_XFLIP(*spr, (p->flags & X_FLIP) != 0);
  SET_SPRITE_YFLIP(*spr, (p->flags & Y_FLIP) != 0);

  p->spriteID = 0xFF;
  p->angle = 0;
  (spr->mag).x = Q8(1), (spr->mag).y = Q8(1);
  p->flags |= USE_COMMON_OAM_RENDERER;
  p->flags |= AFFINE;
  p->flags2 |= SCALEROT;
  p->flags2 &= ~ENTITY_FLAG2_B1;
  p->flags2 &= ~CHARA;
  p->flags2 &= ~PALETTE_FORCED;
}

void Entity_InitAffineSprite2(Entity* p) {
  Sprite* spr = &p->spr;
  Anim_Init(&p->motion, gObjectAnimationsTable[0]);
  Sprite_InitScaleRotate(spr, (Metasprite*)gObjectMetaspriteTable[0], &p->pos);

  SET_SPRITE_XFLIP(*spr, (p->flags & X_FLIP) != 0);
  SET_SPRITE_YFLIP(*spr, (p->flags & Y_FLIP) != 0);

  p->spriteID = 0xFF;
  p->angle = 0;
  (spr->mag).x = Q8(1), (spr->mag).y = Q8(1);
  p->flags |= USE_COMMON_OAM_RENDERER;
  p->flags |= AFFINE;
  p->flags2 |= SCALEROT;
  p->flags2 &= ~ENTITY_FLAG2_B1;
  p->flags2 &= ~CHARA;
  p->flags2 &= ~PALETTE_FORCED;
}

void Entity_InitCharaSprite(Entity* p) {
  p->spriteID = 0xFF;
  p->texture = 0xFF;
  p->flags2 |= CHARA;
}

// 残差 (86 対 88 命令): CHARA でない側の 2 つの表引きと, そのあとの p の写し先 (p は ip に置かれ, 使うたびに下位レジスタへ写される)
//   原典: lsls r0, id, #2 / ldr r3, =gObjectAnimationsTable / adds r1, r0, r3 / ldr r1, [r1] / mov r3, ip / str r1, [r3, #0x6c] / ldr r1, =gObjectMetaspriteTable / adds r0, r0, r1 ...
//   こちら: lsls r1, id, #2 / ldr r0, =表 / adds r0, r1, r0 ... (添字が r1, 表が r0), これがずれると合流点の mov rN, ip と tileNum の足し算の読み順までずれて 2 命令増える
//   表を *(表 + id) で引くと CHARA 側は一致する (表[id] だと表の ldr が添字の lsls より先に出る)
// 試済: id を u32 / SpriteID, spriteID の書き込みを両腕に置く, spr を関数の頭で取る, 片方の表だけ添字で引く, tileNum / palID を *(表 + id) で引く (どれも else 側は変わらず)
// 未: else 側の表を 1 つのポインタ変数で受ける, 合流点まわりの文の並べ替え, p を別の変数に受ける (ip に置かれる理由を探る)
NON_MATCH void Entity_SetMotion(Entity* p, MotionID m) {
#ifdef NONMATCHING_C
  SpriteID id = m >> 8;
  if (id != p->spriteID) {
    if (p->flags2 & CHARA) {
      (p->motion).table = *(gCharaAnimationsTable + id);
      p->texture = 0xFF;
    } else {
      (p->motion).table = *(gObjectAnimationsTable + id);
      (p->spr).sprites = (Metasprite*)*(gObjectMetaspriteTable + id);
    }
    p->spriteID = id;
  }

  if (!(p->flags2 & CHARA)) {
    Sprite* spr = &p->spr;
    u16 tileNum = gObjectTilenums[id] + p->tileNum;
    u16 palID = gObjectPalIDs[id] + p->palID;

    (spr->oam).tileNum = tileNum;
    if (!(p->flags2 & PALETTE_FORCED)) {
      (spr->oam).paletteNum = palID;
      p->savedPalID = palID;
    }
  }
  Anim_Play(&p->motion, m);
#else
  INCFUNC("asm/func/Entity_SetMotion.inc");
#endif
}

// Entity_SetMotion は cmdIdx とかは 0 つまり motion の初めからになるが、これはmotionの途中状態にもセットできる
void Entity_GotoMotion(Entity* p, MotionID motion, u16 cmdIdx, u16 duration) {
  SetSpriteAnimation(p, motion);
  (p->motion).cmdIdx = cmdIdx;
  (p->motion).duration = duration;
}

// 0x0801765C
// 残差 (149 対 141 命令, 20 か所): gCharaGraphicOffsets の自己相対ポインタを作るところと, それに続くレジスタの割り当て
//   status_page.c の GetSelfRelPtr と同じ static inline (値 + 番地の順で足す) をファイル上部に置いて gCharaGraphicOffsets を引くと 141 対 141 命令 (12 か所) まで縮む, SELF_REL_PTR のままや値 + 番地を 1 つの式で書くのでは縮まない
//   そのうえで spriteIdx を spr->spriteIdx = spriteIdx = ... の連鎖でなく 2 文に分けると原典の adds r3, r0, #0 (写し) が出て命令数が揃う, 残りは spr (&p->spr) と tileNum の r6 / r7 の入れ替えと, CHARA 側でメタスプライトの表を引くとき原典は spriteID の ldrb を表の ldr より先に置く (こちらは表が先) ことだけ
// 試済 (インラインを使った形で): メタスプライトの表を *(表 + id) で引く, gCharaGraphicOffsets + id, spriteID を局所変数に受ける (CHARA の頭だけ / 全部, 悪化), spr を Anim_Update のあとで取る, tileNum / palID の宣言順
// 未: Tier C の残り, 兄弟の Entity_ApplyMotionFrame (NON_MATCH) も同じところで止まっている
NON_MATCH void Entity_UpdateMotion(Entity* p) {
#ifdef NONMATCHING_C
  u8 spriteIdx;
  Sprite* spr = &p->spr;
  Anim_Update(&p->motion);
  spr->spriteIdx = spriteIdx = (p->motion).table[(p->motion).id][(p->motion).cmdIdx].param;
  if (p->flags2 & CHARA) {
    u8 texture;
    Metasprite* metaspriteTable = gCharaMetaspriteTable[p->spriteID];
    if (spr->sprites != metaspriteTable) {
      (p->spr).sprites = metaspriteTable;
    }

    texture = metaspriteTable[spriteIdx].texture;
    if (texture != p->texture) {
      u16 tileNum, palID;

      p->texture = texture;

      tileNum = p->tileNum + gCharaTilenums[p->spriteID];
      palID = p->palID + gCharaPalIDs[p->spriteID];
      if (p->spriteID < 144) {
        Graphic* g = (Graphic*)SELF_REL_PTR(&gCharaGraphicOffsets[p->spriteID]) + texture;
        RequestGraphicTransfer((void*)g, (void*)((tileNum - g->tileId) * 32 + 0x10000));
      } else {
        ColorGraphic* g = (ColorGraphic*)SELF_REL_PTR(&gCharaGraphicOffsets[p->spriteID]) + texture;
        RequestGraphicTransfer((void*)g, (void*)((tileNum - (g->g).tileId) * 32 + 0x10000));
        LoadPalette(&g->pal, (palID - (g->pal).dst) * 32 + 512);
      }
      (spr->oam).tileNum = tileNum;
      if (!(p->flags2 & PALETTE_FORCED)) {
        (spr->oam).paletteNum = palID;
        p->savedPalID = palID;
      }
    }
  }
#else
  INCFUNC("asm/func/Entity_UpdateMotion.inc");
#endif
}

NON_MATCH void FUN_0801779c(Entity* p) {
#ifdef NONMATCHING_C
  Anim_Update(&p->motion);
  (p->spr).spriteIdx = (p->motion).table[(p->motion).id][(p->motion).cmdIdx].param;
  if (p->flags2 & CHARA) {
    u8 texture;
    if ((p->spr).sprites != gCharaMetaspriteTable[p->spriteID]) {
      (p->spr).sprites = gCharaMetaspriteTable[p->spriteID];
    }

    texture = (p->spr).sprites[(p->spr).spriteIdx].texture;
    if (texture != (p->texture & 0x7F)) {
      u16 tileNum, palID;
      p->texture = texture | 0x80;
      tileNum = gCharaTilenums[p->spriteID] + p->tileNum;
      palID = gCharaPalIDs[p->spriteID] + p->palID;

      (p->spr).oam.tileNum = tileNum;
      if (!(p->flags2 & PALETTE_FORCED)) {
        (p->spr).oam.paletteNum = palID;
        p->savedPalID = palID;
      }
    }
  }
#else
  INCFUNC("asm/func/FUN_0801779c.inc");
#endif
}

// アニメを進めずに, 今のコマの絵を表示に反映する (キャラなら絵とパレットも読み込み直す), 呼び出し元はない
// 命令数は一致 (138), 残差はレジスタだけ (spr と tileNum の r6 / r7 の入れ替え) と, メタスプライトの表を引くとき原典は spriteID の ldrb を表の ldr より先に置くこと (Entity_UpdateMotion と同じ)
// 試済: GetSelfRelPtr で自己相対ポインタを引く (22 → 16 hunk, 命令数が揃う), tileNum / palID の宣言位置, 表を式の中で引く
NON_MATCH static void UNUSED Entity_ApplyMotionFrame(Entity* p) {
#ifdef NONMATCHING_C
  u8 spriteIdx;
  Sprite* spr = &p->spr;
  spriteIdx = (p->motion).table[(p->motion).id][(p->motion).cmdIdx].param;
  spr->spriteIdx = spriteIdx;
  if (p->flags2 & CHARA) {
    u8 texture;
    Metasprite* metaspriteTable = gCharaMetaspriteTable[p->spriteID];
    if (spr->sprites != metaspriteTable) {
      (p->spr).sprites = metaspriteTable;
    }

    texture = metaspriteTable[spriteIdx].texture;
    if (texture != p->texture) {
      u16 tileNum, palID;

      p->texture = texture;

      tileNum = gCharaTilenums[p->spriteID] + p->tileNum;
      palID = gCharaPalIDs[p->spriteID] + p->palID;
      if (p->spriteID < 144) {
        Graphic* g = (Graphic*)GetSelfRelPtr(&gCharaGraphicOffsets[p->spriteID]) + texture;
        RequestGraphicTransfer((void*)g, (void*)((tileNum - g->tileId) * 32 + 0x10000));
      } else {
        ColorGraphic* g = (ColorGraphic*)GetSelfRelPtr(&gCharaGraphicOffsets[p->spriteID]) + texture;
        RequestGraphicTransfer((void*)g, (void*)((tileNum - (g->g).tileId) * 32 + 0x10000));
        LoadPalette(&g->pal, (palID - (g->pal).dst) * 32 + 512);
      }
      (spr->oam).tileNum = tileNum;
      if (!(p->flags2 & PALETTE_FORCED)) {
        (spr->oam).paletteNum = palID;
        p->savedPalID = palID;
      }
    }
  }
#else
  INCFUNC("asm/func/Entity_ApplyMotionFrame.inc");
#endif
}

void UpdateEntityPaletteID(Entity* p) {
  u16 pal;
  if (p->flags2 & CHARA) {
    pal = p->palID + gCharaPalIDs[p->spriteID];
  } else {
    pal = p->palID + gObjectPalIDs[p->spriteID];
  }
  (p->spr).oam.paletteNum = pal;
  p->savedPalID = pal;
  p->flags2 &= ~PALETTE_FORCED;
}

// NOTE: ラッパー関数の GetEntityPaletteID から呼び出す
u8 _GetEntityPaletteID(Entity* p) {
  u16 palID;
  if (p->flags2 & CHARA) {
    palID = p->palID + gCharaPalIDs[p->spriteID];
  } else {
    palID = p->palID + gObjectPalIDs[p->spriteID];
  }
  return palID;
}

// NOTE: ラッパー関数の ForceEntityPalette から呼び出す
void _ForceEntityPalette(Entity* p, u8 palID) {
  p->flags2 |= PALETTE_FORCED;
  (p->spr).oam.paletteNum = palID;
  p->savedPalID = palID;
}

void PaintEntityWhite(Entity* p) {
  u8 palID = 13;
  SET_FLAG32(gWhitePaintFlags, p->invincibleID);
  p->flags2 |= PALETTE_FORCED;
  (p->spr).oam.paletteNum = palID;
  p->savedPalID = palID;
}

// 絵の表から, オブジェクトとキャラの絵ごとに VRAM のタイル番号とパレット番号の初期値を写す
void InitSpriteVramBases(void) {
  s16 i, n;
  // 表の長さは持っていないので, 先頭の要素が指す先 (表のすぐ後ろ) までの距離から数を出す
  n = gObjectGraphic(0)->src / sizeof(ColorGraphic);
  for (i = n - 1; i >= 0; i--) {
    gObjectTilenums[i] = gObjectGraphic(sizeof(ColorGraphic) * i)->tileId;
    gObjectPalIDs[i] = gObjectPalette(sizeof(ColorGraphic) * i)->dst;
  }
  n = *(u32*)CHARA_GRAPHICS / sizeof(u32);
  for (i = n - 1; i >= 0; i--) {
    gCharaTilenums[i] = gCharaGraphic(sizeof(u32) * i + ((u32*)CHARA_GRAPHICS)[i])->tileId;
    if (i < 80) {
      gCharaPalIDs[i] = 0;
    } else if (i < 144) {
      gCharaPalIDs[i] = 0;
    } else {
      gCharaPalIDs[i] = gCharaPalette(sizeof(u32) * i + ((u32*)CHARA_GRAPHICS)[i])->dst;
    }
  }
}
