#include "vfx/after_image.h"

#include "entity_pool.h"
#include "global.h"
#include "motion.h"
#include "vfx.h"

// ゼロ, オメガゼロ のダッシュの残像

static void AfterImage_Init(AfterImage*);
static void AfterImage_Update(AfterImage*);
static void AfterImage_Die(AfterImage*);

const VFXRoutine gDashAfterImageRoutine = {
    [ENTITY_INIT] = (void*)AfterImage_Init,
    [ENTITY_UPDATE] = (void*)AfterImage_Update,
    [ENTITY_DIE] = (void*)AfterImage_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateAfterImages(Entity* p) {
  Entity *s1, *s2, *s3;  // 残像は3つ作られる
  s1 = AllocEntityLast(gVFXHeaderPtr);
  if (s1 != NULL) {
    INIT_VFX_ROUTINE(s1, VFX_AFTER_IMAGE);
    s1->work[0] = 0, s1->work[1] = 0;
    s1->owner = p;
    s1->link = p;
  }
  s2 = AllocEntityLast(gVFXHeaderPtr);
  if (s2 != NULL) {
    INIT_VFX_ROUTINE(s2, VFX_AFTER_IMAGE);
    s2->work[0] = 1, s2->work[1] = 0;
    s2->owner = (void*)s1;
    s2->link = (void*)p;
  }
  s3 = AllocEntityLast(gVFXHeaderPtr);
  if (s3 != NULL) {
    INIT_VFX_ROUTINE(s3, VFX_AFTER_IMAGE);
    s3->work[0] = 2, s3->work[1] = 0;
    s3->owner = (void*)s2;
    s3->link = (void*)p;
  }
  return s1;
};

static void AfterImage_Init(AfterImage* p) {
  Entity* q = p->owner;
  Entity* parent = p->link;  // この残像を作った Entity, Zero or OmegaZero のどちらか

  Coords32* c1 = &p->drawPos;
  Coords32* c2 = &p->pos;

  if (q->mode[0] != 0) {
    s32 i;
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    (p->spr).c = c1;

    if (parent->kind != ENTITY_BOSS) {
      // Zero
      p->renderPrio = p->work[0] + 17;
      ForceEntityPalette(p, 12);
    } else {
      // Omega Zero
      p->renderPrio = p->work[0] + 25;
      ForceEntityPalette(p, 8);
    }

    for (i = 0; i < 3; i++) {
      c2[i].x = parent->pos.x;
      c2[i].y = parent->pos.y;
    }
    p->work[2] = 3;

    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    AfterImage_Update(p);
  }
}

// 前の残像 (先頭は本体) の位置を 3 フレーム遅れで追って本体と同じ絵を描き, 本体が消えるか見えなくなると順に消える
static void AfterImage_Update(AfterImage* p) {
  Entity* q = p->owner;
  Entity* parent = p->link;
  Coords32* c2 = &p->pos;
  s32 i;

  p->drawPos.x = c2[0].x;
  p->drawPos.y = c2[0].y;
  for (i = 0; i < 2; i++) {
    c2[i].x = c2[i + 1].x;
    c2[i].y = c2[i + 1].y;
  }
  if (p->work[0] == 0) {
    c2[2].x = q->pos.x;
    c2[2].y = q->pos.y;
  } else {
    c2[2].x = ((AfterImage*)q)->drawPos.x;
    c2[2].y = ((AfterImage*)q)->drawPos.y;
  }

  (p->spr).oam.tileNum = (parent->spr).oam.tileNum;
  (p->spr).sprites = (parent->spr).sprites;
  (p->spr).spriteIdx = (parent->spr).spriteIdx;
  SET_FACING(p, (parent->flags & X_FLIP) != 0);

  if ((q->mode[0] > ENTITY_UPDATE) || !(parent->flags & DISPLAY)) {
    if (p->work[0] == 0) {
      p->work[1] = 2;
    } else {
      p->work[1] = q->work[1];
    }
    p->owner = (Entity*)p;
  }

  if (p->work[1] == 2) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
  } else if (p->work[1] != 0) {
    if (--p->work[2] == 0xFF) {
      SET_VFX_ROUTINE(p, ENTITY_DIE);
      AfterImage_Die(p);
    }
  }
}

static void AfterImage_Die(AfterImage* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}
