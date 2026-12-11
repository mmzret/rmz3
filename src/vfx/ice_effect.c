#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "vfx/element_effect.h"

static void IceEffect_Init(ElementEffect*);
static void IceEffect_Update(ElementEffect*);
static void IceEffect_Die(ElementEffect*);

const VFXRoutine gIceEffectRoutine = {
    [ENTITY_INIT] = (void*)IceEffect_Init,
    [ENTITY_UPDATE] = (void*)IceEffect_Update,
    [ENTITY_DIE] = (void*)IceEffect_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

ElementEffect* CreateIceEffect(Entity* e, Coords32* c, u8 life) {
  ElementEffect* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_ICE_EFFECT);
    p->owner = e;
    (p->c).x = c->x, (p->c).y = c->y;
    p->work[2] = life;
    *((u8*)&(p->c).y) = life;
  }
  return p;
}

static void IceEffect_Init(ElementEffect* p) {
  EnableSpriteAnimation_Normal(p);
  SET_FACING(p, (RANDOM(gRng) & 1));
  SET_YFLIP(p, (RANDOM(gRng) & 1));
  if ((RANDOM(gRng) & 3) == 0) {
    SetSpriteAnimation(p, MOTION(OM028_ICE_EFFECT, 1));
  } else {
    SetSpriteAnimation(p, MOTION(OM028_ICE_EFFECT, 2));
  }
  p->flags |= DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  IceEffect_Update(p);
}

// 親の位置 (回転と反転を含む) に付いて, 寿命が残り少なくなるほど速く点滅する
// 残差は寿命 (c.y の下位 8 ビット) を ldrb で読んだあと原典だけが lsls 24 / lsrs 25 で揃え直す 2 命令と, sine 表の読み込み位置 (FlameEffect_Update と同じ)
// 試済: u8/u32 ローカル, 先頭で読む, (u8)(p->c).y (lsls は出るが c.y の読み込みが後で使い回される), if/else 連鎖, u8 引数の inline 判定関数, 共用体経由, 反転判定を q->flags & X_FLIP にする (0x30 のマスクと >> 4 が消えて悪化)
NON_MATCH static void IceEffect_Update(ElementEffect* p) {
#ifdef NONMATCHING_C
  Entity* q = p->owner;
  if (q->mode[0] > ENTITY_UPDATE && p->work[2] > 15) {
    p->work[2] &= 15;
  }
  p->work[2]--;
  {
    u8 life = *(u8*)&(p->c).y;
    if (p->work[2] > life / 2 || (p->work[2] > life / 4 && !(p->work[2] & 1)) || !(p->work[2] & 3)) {
      p->flags |= DISPLAY;
    } else {
      p->flags &= ~DISPLAY;
    }
  }
  if (q->flags & AFFINE) {
    s32 sin = SIN(0xFF - q->angle);
    s32 cos = COS(0xFF - q->angle);
    s32 x, y;
    if (((q->flags & (X_FLIP | Y_FLIP)) >> 4) & (X_FLIP >> 4)) {
      x = -(p->c).x;
    } else {
      x = (p->c).x;
    }
    if (((q->flags & (X_FLIP | Y_FLIP)) >> 4) & (Y_FLIP >> 4)) {
      y = -(p->c).y;
    } else {
      y = (p->c).y;
    }
    p->pos.x = q->pos.x + Q8_MUL_FLOOR(cos, x) + Q8_MUL_FLOOR(sin, y);
    p->pos.y = q->pos.y - Q8_MUL_FLOOR(sin, x) + Q8_MUL_FLOOR(cos, y);
  } else {
    if (((q->flags & (X_FLIP | Y_FLIP)) >> 4) & (X_FLIP >> 4)) {
      p->pos.x = q->pos.x - (p->c).x;
    } else {
      p->pos.x = q->pos.x + (p->c).x;
    }
    if (((q->flags & (X_FLIP | Y_FLIP)) >> 4) & (Y_FLIP >> 4)) {
      p->pos.y = q->pos.y - (p->c).y;
    } else {
      p->pos.y = q->pos.y + (p->c).y;
    }
  }
  UpdateSpriteAnimation(p);
  if (p->work[2] == 0 || q->mode[0] > ENTITY_DIE) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
#else
  INCFUNC("asm/func/IceEffect_Update.inc");
#endif
}

// 割れた氷が飛び散り, 点滅しながら落ちて地形に当たるか寿命が尽きると消える
static void IceEffect_Die(ElementEffect* p) {
  if (p->mode[1] == 0) {
    SetSpriteAnimation(p, MOTION(OM028_ICE_EFFECT, 0));
    if (!isSoundPlaying(SE_ICE_BREAK)) PlaySound(SE_ICE_BREAK);
    // IDIOM(plus-minus-n)
    VELOCITY(p)->x = (RANDOM(gRng) & 0x3FF) - PIXEL(2);
    VELOCITY(p)->y = -PIXEL(2) - (RANDOM(gRng) & 0x1FF);
    p->work[2] = (RANDOM(gRng) & 0x1F) + 32;
    p->mode[1]++;
  }
  p->work[2]--;
  if (!(p->work[2] & 1)) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  UpdateSpriteAnimation(p);
  if (p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_VFX_ROUTINE(p, ENTITY_EXIT);
  }
}
