#include "element.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "vfx/element_effect.h"

static void ThunderEffect_Init(ElementEffect*);
static void ThunderEffect_Update(ElementEffect*);
static void ThunderEffect_Die(ElementEffect*);

const VFXRoutine gThunderEffectRoutine = {
    [ENTITY_INIT] = (void*)ThunderEffect_Init,
    [ENTITY_UPDATE] = (void*)ThunderEffect_Update,
    [ENTITY_DIE] = (void*)ThunderEffect_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

ElementEffect* CreateThunderEffect(Entity* e, Coords32* c, u8 life) {
  ElementEffect* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_THUNDER_EFFECT);
    p->owner = e;
    (p->c).x = c->x, (p->c).y = c->y;
    p->work[2] = life;
    *((u8*)&(p->c).y) = life;
  }
  return p;
}

static void ThunderEffect_Init(ElementEffect* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM026_THUNDER_EFFECT, 5));
  p->flags |= DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  ThunderEffect_Update(p);
}

// 親の位置 (回転と反転を含む) に付いて点滅しながら光り, 雷のエフェクトが外されたら消える, ボスと id 13 の親には回転と反転を付けない
// 残差は FlameEffect_Update と同じ: 寿命 (c.y の下位 8 ビット) を ldrb で読んだあと原典だけが lsls 24 / lsrs 25 で揃え直す 2 命令と, sine 表の読み込み位置 (命令数 196 対 197)
// 試済: u8 ローカル, 1 バイトのビットフィールドで読む, << 24 した u32 で持つ, (u8)(life / 2) にする, 未: 寿命を別の型で持つ書き方
NON_MATCH static void ThunderEffect_Update(ElementEffect* p) {
#ifdef NONMATCHING_C
  Entity* q = p->owner;
  if (q->mode[0] > ENTITY_UPDATE && p->work[2] > 15) {
    p->work[2] &= 15;
  }
  p->work[2]--;
  if (gElFxManager.current == ELFX_THUNDER && gElFxManager.delay == 0) {
    u8 life = *(u8*)&(p->c).y;
    if (p->work[2] > life / 2 || (p->work[2] > life / 4 && !(p->work[2] & 1)) || !(p->work[2] & 3)) {
      p->flags |= DISPLAY;
    } else {
      p->flags &= ~DISPLAY;
    }
  } else {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (q->kind == ENTITY_BOSS || q->id == 13) {
    p->pos.x = q->pos.x + (p->c).x;
    p->pos.y = q->pos.y + (p->c).y;
  } else if (q->flags & AFFINE) {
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
  INCFUNC("asm/func/ThunderEffect_Update.inc");
#endif
}

static void ThunderEffect_Die(ElementEffect* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}
