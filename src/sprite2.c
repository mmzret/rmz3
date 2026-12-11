#include "entity.h"
#include "gfx.h"
#include "global.h"
#include "oam.h"
#include "renderer.h"

// リンクされる場所的に カプコン か インティクリエイツ で使いまわしてるライブラリの可能性がある (= ビルドフラグとか色々違う可能性がある)
// ホットパス (スプライトごとに毎フレーム呼ばれる描画処理) なので, agbcc (gcc) の出力を元に人が手で最適化したアセンブリか, gcc 3.x 系でコンパイルされたものかもしれない
// (agbcc は r4-r7 を積むとき必ず lr も積み, 分岐の前に必ず cmp を出すが, ここの関数には lr を積まない push, cmp を省いた分岐, orrs rX, rX がある)

extern const u8* const sSpriteSize[2];
extern const u8* const sAffineSpriteSize[2];

typedef struct OamDataRegular {
  u32 y : 8;
  u32 affineMode : 2;  // 0x1, 0x2 = 0x3
  u32 objMode : 2;     // 0x4, 0x8 = 0xC
  u32 mosaic : 1;      // 0x10
  u32 bpp : 1;         // 0x20
  u32 shape : 2;       // 0x40, 0x80
  u32 x : 9;
  u32 unused : 3;
  u32 xflip : 1;
  u32 yflip : 1;
  u32 size : 2;

  u16 tileNum : 10;
  u16 priority : 2;
  u16 paletteNum : 4;
  u16 _;
} OamDataRegular;

NON_MATCH void TaskCB_DrawRegularSprite(Sprite* s, Viewport* vp) {
#ifdef NONMATCHING_C
  Coords32* c = s->c;
  Metasprite* h = &s->sprites[s->spriteIdx];
  Subsprite* ss = (Subsprite*)(PTR_U32(&(s->sprites)->subspriteOfs) + h->subspriteOfs);
  s32 len = h->subspriteCount;
  if (PTR_U32(gOamManager.next) < (PTR_U32(&gOamManager.next) - (len * sizeof(OamData)))) {
    for (; len != 0; len--) {
      s32 Y = (c->y - (vp->topLeft).y) >> 8;
      if (s->yflip) {
        Y = (Y - ss->y) - sSpriteSize[1][ss->size | (ss->shape << 2)];
      } else {
        Y = (Y + ss->y);
      }
      if (Y < DISPLAY_HEIGHT) {
        s32 X = (c->x - (vp->topLeft).x) >> 8;
        if (s->xflip) {
          X = (X - ss->x) - sSpriteSize[0][ss->size | (ss->shape << 2)];
        } else {
          X = (X + ss->x);
        }
        if (X < DISPLAY_WIDTH + 6) {
          OamDataRegular* oam = (OamDataRegular*)gOamManager.next;
          oam->y = s->oam.y | Y;
          oam->x = s->oam.x | X;
          oam->affineMode = s->oam.affineMode;
          oam->objMode = s->oam.objMode;
          oam->mosaic = s->oam.mosaic;
          oam->bpp = s->oam.bpp;
          oam->xflip = s->oam.xflip ^ ss->xflip;
          oam->yflip = s->oam.yflip ^ ss->yflip;
          oam->size = s->oam.size | ss->size;
          oam->shape = s->oam.shape | ss->shape;
          oam->tileNum = s->oam.tileNum + ss->tileNum;
          oam->paletteNum = s->oam.paletteNum;
          oam->priority = s->oam.priority;

          gOamManager.next = &gOamManager.next[1];
        }
      }
      ss = &ss[1];
    }
  }
#else
  INCFUNC("asm/func/TaskCB_DrawRegularSprite.inc");
#endif
}

NON_MATCH void TaskCB_DrawRotatableSprite(Sprite* s, Viewport* vp) {
#ifdef NONMATCHING_C
  Coords32* c = s->c;
  Metasprite* h = &s->sprites[s->spriteIdx];
  Subsprite* ss = (Subsprite*)(PTR_U32(&(s->sprites)->subspriteOfs) + h->subspriteOfs);
  s32 len = h->subspriteCount;
  if (PTR_U32(gOamManager.next) < (PTR_U32(&gOamManager.next) - (len * sizeof(OamData)))) {
    u8 angle = s->angle;
    s16 sin, cos;
    if (s->xflip != s->yflip) {
      angle = -angle;
    }

    sin = SIN(angle);
    cos = COS(angle);

    for (; len != 0; len--) {
      s32 X, Y;

      const u32 shape = ss->size | (ss->shape << 2);
      const s32 W = sAffineSpriteSize[0][shape];
      const s32 H = sAffineSpriteSize[1][shape];

      s32 x = sin * (ss->x + W);
      s32 y;
      if (s->xflip) {
        x = -x;
      }
      y = cos * (ss->y + H);
      if (s->yflip) {
        y = -y;
      }
      Y = ((x + y) >> 8) - (H * 2) + ((c->y - (vp->topLeft).y) >> 8);

      if (Y < DISPLAY_HEIGHT) {
        s32 x = cos * (ss->x + W);
        s32 y;
        if (s->xflip) {
          x = -x;
        }
        y = sin * (ss->y + H);
        if (s->yflip) {
          y = -y;
        }
        X = ((x + y) >> 8) - (W * 2) + ((c->x - (vp->topLeft).x) >> 8);

        if (x < DISPLAY_WIDTH + 6) {
          OamData* oam = gOamManager.next;
          *(u32*)oam = *(u32*)&s->oam;
          oam->y |= Y;
          oam->x |= X;
          oam->size |= ss->size;
          oam->shape |= ss->shape;
          oam->tileNum = s->oam.tileNum + ss->tileNum;
          oam->paletteNum = s->oam.paletteNum;
          oam->priority = s->oam.priority;

          gOamManager.next = &gOamManager.next[1];
        }
      }
      ss = &ss[1];
    }
  }
#else
  INCFUNC("asm/func/TaskCB_DrawRotatableSprite.inc");
#endif
}

NON_MATCH void Sprite_Rotate(Sprite* s, s32 angle) {
#ifdef NONMATCHING_C
  OamData* oam = &gOamManager.buf[s->oam.matrixNum * 4];
  s->angle = angle;
  if (s->xflip != s->yflip) {
    angle = (-angle) & 0xFF;
  }

  oam[0].affineParam = COS(angle);
  oam[1].affineParam = SIN(angle);
  if (s->xflip) {
    oam[0].affineParam = -COS(angle);
    oam[1].affineParam = -SIN(angle);
  }

  oam[2].affineParam = -SIN(angle);
  oam[3].affineParam = COS(angle);
  if (s->yflip) {
    oam[2].affineParam = SIN(angle);
    oam[3].affineParam = -COS(angle);
  }
#else
  INCFUNC("asm/func/Sprite_Rotate.inc");
#endif
}

NON_MATCH void Sprite_ScaleRotate(Sprite* s, s32 angle) {
#ifdef NONMATCHING_C
  u8 angle1, angle2;
  OamData* oam = &gOamManager.buf[s->oam.matrixNum * 4];
  s->angle = angle;
  if (s->xflip != s->yflip) {
    angle = (u8)(-angle);
  }

  if (s->xflip) {
    oam[0].affineParam = -((COS(angle) << 8) / (s->mag.x + 22));
    oam[1].affineParam = -((SIN(angle) << 8) / (s->mag.x + 22));
  } else {
    oam[0].affineParam = ((COS(angle) << 8) / (s->mag.x + 22));
    oam[1].affineParam = ((SIN(angle) << 8) / (s->mag.x + 22));
  }

  if (s->yflip) {
    oam[2].affineParam = ((SIN(angle) << 8) / (s->mag.y + 22));
    oam[3].affineParam = -((COS(angle) << 8) / (s->mag.y + 22));
  } else {
    oam[2].affineParam = -((SIN(angle) << 8) / (s->mag.y + 22));
    oam[3].affineParam = ((COS(angle) << 8) / (s->mag.y + 22));
  }
#else
  INCFUNC("asm/func/Sprite_ScaleRotate.inc");
#endif
}

const u8 sSpriteWidth[12] = {
    0x07,
    0x0F,
    0x1F,
    0x3F,
    0x0F,
    0x1F,
    0x1F,
    0x3F,
    0x07,
    0x07,
    0x0F,
    0x1F,
};

const u8 sSpriteHeight[12] = {
    0x07,
    0x0F,
    0x1F,
    0x3F,
    0x07,
    0x07,
    0x0F,
    0x1F,
    0x0F,
    0x1F,
    0x1F,
    0x3F,
};

const u8* const sSpriteSize[2] = {
    sSpriteWidth,
    sSpriteHeight,
};  // 0x080006A0

const u8 sSpriteAffineWidth[12] = {
    0x04,
    0x08,
    0x10,
    0x20,
    0x08,
    0x10,
    0x10,
    0x20,
    0x04,
    0x04,
    0x08,
    0x10,
};

const u8 sSpriteAffineHeight[12] = {
    0x04,
    0x08,
    0x10,
    0x20,
    0x04,
    0x04,
    0x08,
    0x10,
    0x08,
    0x10,
    0x10,
    0x20,
};

const u8* const sAffineSpriteSize[2] = {
    sSpriteAffineWidth,
    sSpriteAffineHeight,
};
