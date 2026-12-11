#include "sprite.h"

#include "entity.h"
#include "gfx.h"
#include "global.h"
#include "oam.h"
#include "progress.h"
#include "renderer.h"

void ViewCenter_Init(ViewCenter* p, Coords32* pos, u32 _, void* nullVal) {
  static const Coords32 offset = {0x0, 0x0};
  p->pos = pos;
  p->offset = (Coords32*)&offset;
  p->_ = nullVal;
}

static void unused_080046ac(u16* param_1) {
  s16 val1, val2;
  param_1[0] = 0, param_1[1] = 0;

  val1 = 0x280;
  param_1[2] = val1;
  val2 = 0x1c0;
  param_1[3] = val2;
  param_1[4] = (val1 >> 1), param_1[5] = (val2 >> 1);
}

static void unused_080046c8(u16* p, u32 x, u32 y) { p[4] = x, p[5] = y; }

void Viewport_Compute(Viewport* p, ViewCenter* center, void* _) {
  if (center != NULL) {
    (p->center).x = (center->pos)->x;
    (p->center).y = (center->pos)->y;

    (p->topLeft).x = PIXEL((center->pos->x >> 8) + ((center->offset)->x >> 8) - (DISPLAY_WIDTH / 2));
    (p->topLeft).y = PIXEL((center->pos->y >> 8) + ((center->offset)->y >> 8) - (DISPLAY_HEIGHT / 2));

    (p->offset).x = (center->offset)->x;
    (p->offset).y = (center->offset)->y;
    return;
  }

  (p->center).x = (p->center).y = 0;
  (p->topLeft).x = (p->topLeft).y = 0;
  (p->offset).x = (p->offset).y = 0;
}

void SetTaskCallback(RenderNode* t, void* cb) { t->fn = cb; }

static void UNUSED ClearTaskCallback(RenderNode* t) { t->fn = NULL; }

static void unused_08004730(RenderNode* t) { t->next = NULL; }

static void unused_08004738(u32* a, u32* b) { *b = *a, *a = (u32)b; }

static void unused_08004740(u32* a, u32 b, u32* c) { *c = *a, *a = b; }

void Sprite_InitRegular(Sprite* s, Metasprite* sprites, Coords32* c) {
  MemFill32(0, &s->sprites, 24);  // Clear 8..32 bytes

  SetTaskCallback((void*)s, TaskCB_DrawRegularSprite);
  (s->oam).mosaic = 1;
  (s->oam).priority = 2;
  s->sprites = sprites;
  s->c = c;
}

void Sprite_InitRotatable(Sprite* s, Metasprite* sprites, Coords32* c) {
  MemFill32(0, &s->sprites, 24);  // Clear 8..32 bytes

  SetTaskCallback((void*)s, TaskCB_DrawRotatableSprite);
  (s->oam).mosaic = 1;
  (s->oam).priority = 2;
  s->sprites = sprites;
  s->c = c;
  (s->oam).affineMode = ST_OAM_AFFINE_DOUBLE;
}

void Sprite_InitScaleRotateDouble(Sprite* s, Metasprite* sprites, Coords32* c) {
  MemFill32(0, &s->sprites, 24);  // Clear 8..32 bytes

  SetTaskCallback((void*)s, TaskCB_DrawScaleRotateSpriteDouble);
  (s->oam).mosaic = 1;
  (s->oam).priority = 2;
  s->sprites = sprites;
  s->c = c;
  s->mag.x = Q8(1), s->mag.y = Q8(1);
  (s->oam).affineMode = ST_OAM_AFFINE_DOUBLE;
}

void Sprite_InitScaleRotate(Sprite* s, Metasprite* sprites, Coords32* c) {
  MemFill32(0, s, 32);
  SetTaskCallback((void*)s, TaskCB_DrawScaleRotateSprite);
  (s->oam).mosaic = 1;
  (s->oam).priority = 2;
  s->sprites = sprites;
  s->c = c;
  s->mag.x = Q8(1), s->mag.y = Q8(1);
  (s->oam).affineMode = ST_OAM_AFFINE_NORMAL;
}

// 拡大回転するスプライトの半分の幅 (Q8), 添字は shape * 4 + size
static const s16 sSpriteHalfWidths[12] = {0x0400, 0x0800, 0x1000, 0x2000, 0x0800, 0x1000, 0x1000, 0x2000, 0x0400, 0x0400, 0x0800, 0x1000};

// 拡大回転するスプライトの半分の高さ (Q8), 添字は shape * 4 + size
static const s16 sSpriteHalfHeights[12] = {0x0400, 0x0800, 0x1000, 0x2000, 0x0400, 0x0400, 0x0800, 0x1000, 0x0800, 0x1000, 0x1000, 0x2000};

const s16 s16_ARRAY_08338d04[24] = {
    0x0001, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFC00, 0xF000, 0x1800, 0x2000, 0x0001, 0x0000, 0xFFFF, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, 0xFC00, 0xF000, 0x1800, 0x2000,
};

// 242 対 235 命令, 22 hunk, TaskCB_DrawScaleRotateSprite と同じ形で, 違いは中心からのずれを 2 倍して足すところだけ, 残差もあちらと同じ (角度の符号反転, 形の添字の読み方, 割り当て)
NON_MATCH void TaskCB_DrawScaleRotateSpriteDouble(Sprite* s, Viewport* vp) {
#ifdef NONMATCHING_C
  Metasprite* h = &s->sprites[s->spriteIdx];
  Subsprite* ss = (Subsprite*)((u8*)s->sprites + h->subspriteOfs);
  OamData* oam = gOamManager.next;
  if ((PTR_U32(&gOamManager.next) - PTR_U32(oam)) / sizeof(OamData) >= (u8)h->subspriteCount) {
    u8 len;
    Coords32* c;
    for (len = h->subspriteCount, c = s->c; len != 0; len--) {
      u8 flip = s->xflip ^ s->yflip;
      u8 angle = (s->angle ^ -flip) + flip;
      u32 shape = ((*(u16*)ss >> 14) << 2) | ((*(u16*)ss >> 12) & 3);
      s32 sx = ss->x << 8;
      s32 cx = sx + sSpriteHalfWidths[shape];
      s32 sy = ss->y << 8;
      s32 cy = sSpriteHalfHeights[shape] + sy;
      s32 sin = SIN(angle);
      s32 cos = COS(angle);
      s32 X, Y;
      Y = (((((((cx ^ -(s->xflip & 1)) + s->xflip) * sin * s->mag.x >> 8) + (((cy ^ -(s->yflip & 1)) + s->yflip) * cos * s->mag.y >> 8)) >> 8) + (sy - cy) * 2) >> 8) + ((c->y - (vp->topLeft).y) >> 8);
      if ((Y >= -64) && (Y < DISPLAY_HEIGHT)) {
        X = (((((((cx ^ -(s->xflip & 1)) + s->xflip) * cos * s->mag.x >> 8) + (((cy ^ -(s->yflip & 1)) + s->yflip) * -sin * s->mag.y >> 8)) >> 8) + (sx - cx) * 2) >> 8) + ((c->x - (vp->topLeft).x) >> 8);
        if ((X >= -128) && (X < DISPLAY_WIDTH)) {
          *(u32*)oam = *(u32*)&s->oam | (((*(u16*)ss & 0x3C00) << 18) | (*(u16*)ss & 0xC000) | (Y & 0xFF) | ((X & 0x1FF) << 16));
          *((u16*)oam + 2) = *((u16*)&s->oam + 2);
          *((u16*)oam + 2) += *(u16*)ss & 0x3FF;
          oam++;
        }
      }
      ss++;
    }
    gOamManager.next = oam;
  }
#else
  INCFUNC("asm/func/TaskCB_DrawScaleRotateSpriteDouble.inc");
#endif
}

// 232 対 227 命令, 18 hunk, 形は大筋で合っているが, 原典は角度の符号反転を flip * 255 で作り, 形の添字を Subsprite を u32 で読んで作る, ほかはレジスタとスタックの割り当て
// 試済: 角度を (angle ^ flip * 0xFF) + flip, 形を *(u32*) で読む (どちらも 237 命令に増える), 未: Tier B-C
NON_MATCH void TaskCB_DrawScaleRotateSprite(Sprite* s, Viewport* vp) {
#ifdef NONMATCHING_C
  Metasprite* h = &s->sprites[s->spriteIdx];
  Subsprite* ss = (Subsprite*)((u8*)s->sprites + h->subspriteOfs);
  OamData* oam = gOamManager.next;
  if ((PTR_U32(&gOamManager.next) - PTR_U32(oam)) / sizeof(OamData) >= (u8)h->subspriteCount) {
    u8 len;
    Coords32* c;
    for (len = h->subspriteCount, c = s->c; len != 0; len--) {
      u8 flip = s->xflip ^ s->yflip;
      u8 angle = (s->angle ^ -flip) + flip;
      u32 shape = ((*(u16*)ss >> 14) << 2) | ((*(u16*)ss >> 12) & 3);
      s32 sx = ss->x << 8;
      s32 cx = sx + sSpriteHalfWidths[shape];
      s32 sy = ss->y << 8;
      s32 cy = sSpriteHalfHeights[shape] + sy;
      s32 sin = SIN(angle);
      s32 cos = COS(angle);
      s32 X, Y;
      Y = ((((((cx ^ -(s->xflip & 1)) + s->xflip) * sin * s->mag.x >> 8) + (((cy ^ -(s->yflip & 1)) + s->yflip) * cos * s->mag.y >> 8)) >> 8) + (sy - cy) + c->y - (vp->topLeft).y) >> 8;
      if ((Y >= -64) && (Y < DISPLAY_HEIGHT)) {
        X = ((((((cx ^ -(s->xflip & 1)) + s->xflip) * cos * s->mag.x >> 8) + (((cy ^ -(s->yflip & 1)) + s->yflip) * -sin * s->mag.y >> 8)) >> 8) + (sx - cx) + c->x - (vp->topLeft).x) >> 8;
        if ((X >= -128) && (X < DISPLAY_WIDTH)) {
          *(u32*)oam = *(u32*)&s->oam | (((*(u16*)ss & 0x3C00) << 18) | (*(u16*)ss & 0xC000) | (Y & 0xFF) | ((X & 0x1FF) << 16));
          *((u16*)oam + 2) = *((u16*)&s->oam + 2);
          *((u16*)oam + 2) += *(u16*)ss & 0x3FF;
          oam++;
        }
      }
      ss++;
    }
    gOamManager.next = oam;
  }
#else
  INCFUNC("asm/func/TaskCB_DrawScaleRotateSprite.inc");
#endif
}
