#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// ゼロがシークレットディスクを拾ったときに出る 3 桁のディスク番号, 1 桁ごとに 1 体の VFX
// Entity.work[2] は表示する数字 (0..9), work[3] は桁 (0 が一の位)

// Entity.mode[1]
enum {
  SMALL_NUMBER_WAIT = 0,  // 桁ごとにずらして待つ
  SMALL_NUMBER_HOP,       // 跳ねて元の高さへ戻る
  SMALL_NUMBER_HOLD,      // 止まって見せる
  SMALL_NUMBER_BLINK,     // 点滅して消える
};

static void SmallNumber_Init(VFX*);
static void SmallNumber_Update(VFX*);
static void SmallNumber_Die(VFX*);

const VFXRoutine gSmallNumberRoutine = {
    [ENTITY_INIT] = (void*)SmallNumber_Init,
    [ENTITY_UPDATE] = (void*)SmallNumber_Update,
    [ENTITY_DIE] = (void*)SmallNumber_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 1 体でも作れなければ作った分を消して FALSE を返す
bool8 CreateSmallNumber(s32 x, s32 y, u8 value) {
  VFX* digits[3];
  bool8 failed = FALSE;
  s32 i;
  for (i = 0; i < 3; i++) {
    VFX* p = digits[i] = AllocEntityLast(gVFXHeaderPtr);
    if (p == NULL) {
      failed = TRUE;
    } else {
      INIT_VFX_ROUTINE(p, VFX_SMALL_NUMBER);
    }
  }
  if (failed) {
    for (i = 0; i < 3; i++) {
      VFX* p = digits[i];
      if (p != NULL) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
    }
    return FALSE;
  }
  x += PIXEL(8);
  for (i = 0; i < 3; i++) {
    digits[i]->pos.x = x;
    x -= PIXEL(8);
    digits[i]->pos.y = y;
    digits[i]->work[2] = value % 10;
    digits[i]->work[3] = i;
    value /= 10;
  }
  return TRUE;
}

static const u8 sSmallNumberInitModes[4];

static void SmallNumber_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sSmallNumberInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SmallNumber_Update(p);
}

static void SmallNumber_Wait(VFX*);
static void SmallNumber_Hop(VFX*);
static void SmallNumber_Hold(VFX*);
static void SmallNumber_Blink(VFX*);

static void SmallNumber_Update(VFX* p) {
  static const VFXFunc sSmallNumberUpdates[] = {
      SmallNumber_Wait,
      SmallNumber_Hop,
      SmallNumber_Hold,
      SmallNumber_Blink,
  };
  (sSmallNumberUpdates[p->mode[1]])(p);
}

static void SmallNumber_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static void SmallNumber_Wait(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      UNK_COORD(p)->x = p->work[3] * 4;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (UNK_COORD(p)->x == 0) {
        p->mode[1] = SMALL_NUMBER_HOP;
        p->mode[2] = 0;
      }
      UNK_COORD(p)->x--;
      break;
    }
  }
}

static void SmallNumber_Hop(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->spr.oam.priority = 0;
      p->renderPrio = 0;
      p->flags |= DISPLAY;
      UNK_COORD(p)->y = p->pos.y;
      VELOCITY(p)->y = -PIXEL(3);
      SetSpriteAnimation(p, MOTION(OM209_NUMBER, p->work[2]));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > UNK_COORD(p)->y) {
        p->pos.y = UNK_COORD(p)->y;
        p->mode[1] = SMALL_NUMBER_HOLD, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void SmallNumber_Hold(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->x = (2 - p->work[3]) * 4 + 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UNK_COORD(p)->x--;
      if (UNK_COORD(p)->x == 0) {
        p->mode[1] = SMALL_NUMBER_BLINK, p->mode[2] = 0;
      }
      break;
    }
  }
}

static void SmallNumber_Blink(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->x = 0x10;
      p->mode[2]++;
      break;
    }
    case 1: {
      if (UNK_COORD(p)->x & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UNK_COORD(p)->x--;
      if (UNK_COORD(p)->x == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static const u8 sSmallNumberInitModes[4] = {0, 0, 0, 0};
