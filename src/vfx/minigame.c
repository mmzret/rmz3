#include "vfx/minigame.h"

#include "entity.h"
#include "entity_pool.h"
#include "game.h"
#include "game/minigame.h"
#include "global.h"
#include "input.h"
#include "vfx.h"

// ミニゲームの画面に出るアイコンや演出 (スロット枠, 属性アイコン, 顔アイコン, 光の演出)

// MGVFX_FACE で使う
typedef struct MinigameVFXFace {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  u8* life;       // 0x74, ミニゲームの状態の life, index がこれ以上になったら消える
  u8 unk_78[4];   // 0x78
  u8 index;       // 0x7C, 何個目の顔か (0..2)
  u8 unk_7d[7];   // 0x7D
} MinigameVFXFace;
static_assert(sizeof(MinigameVFXFace) == sizeof(VFX));

// Entity.work[0]
enum {
  MGVFX_COPYX_SLOT = 0,  // コピーXミニゲームの L/R 付きスロット枠 (CopyXMinigame_Init)
  MGVFX_ELEMENT,         // 雷・炎・氷の属性アイコン (src/player/minigame/copy_x.c)
  MGVFX_RING_FLASH,      // 光の点が輪になって広がる演出, 呼び出し元なし
  MGVFX_CHARGE,          // ゼロのチャージの光, 放射状の光線か光の粒 (ZeroMini_Mode1)
  MGVFX_FACE,            // ゼロ・コピーX・ハルピュイアの顔アイコン, work[1] で選ぶ (各ミニゲームの Init)
};

static void MinigameVFX_Init(VFX*);
static void MinigameVFX_Update(VFX*);
static void MinigameVFX_Die(VFX*);

static const VFXFunc sMinigameVFXModes[5];
const MotionID gMinigameVFXElementMotions[3];

const VFXRoutine gMinigameVFXRoutine = {
    [ENTITY_INIT] = (void*)MinigameVFX_Init,
    [ENTITY_UPDATE] = (void*)MinigameVFX_Update,
    [ENTITY_DIE] = (void*)MinigameVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

VFX* CreateMinigameVFXCopyXSlot(Coords32* c, u8 n) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MINIGAME);
    p->work[0] = MGVFX_COPYX_SLOT, p->work[1] = n;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

VFX* CreateMinigameVFXElement(Player* player, Coords32* c, u8 element) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MINIGAME);
    p->work[0] = MGVFX_ELEMENT, p->work[1] = element;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = (Entity*)player;
  }
  return p;
}

VFX* Unused_CreateMinigameVFXRingFlash(Coords32* c, u8 n) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MINIGAME);
    p->work[0] = MGVFX_RING_FLASH, p->work[1] = n;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

VFX* CreateMinigameVFXCharge(Entity* e, Coords32* c, bool8 particles) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MINIGAME);
    p->work[0] = MGVFX_CHARGE, p->work[1] = particles;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = e;
  }
  return p;
}

VFX* CreateMinigameVFXFace(void* state, Coords32* c, u8 face, u8* life, u8 index) {
  MinigameVFXFace* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MINIGAME);
    p->work[0] = MGVFX_FACE, p->work[1] = face;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = (Entity*)state;
    p->life = life;
    p->index = index;
  }
  return (VFX*)p;
}

static void MinigameVFX_Init(VFX* p) {
  u8 kind = p->work[0];
  if (kind == MGVFX_COPYX_SLOT) {
    SET_FACING(p, FALSE);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = kind, p->mode[2] = kind, p->mode[3] = kind;
  } else if (kind == MGVFX_ELEMENT) {
    SET_FACING(p, FALSE);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = kind, p->mode[2] = 0, p->mode[3] = 0;
  } else if (kind == MGVFX_RING_FLASH) {
    SET_FACING(p, FALSE);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = kind, p->mode[2] = 0, p->mode[3] = 0;
  } else if (kind == MGVFX_CHARGE) {
    SET_FACING(p, FALSE);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = kind, p->mode[2] = 0, p->mode[3] = 0;
  } else if (kind == MGVFX_FACE) {
    SET_FACING(p, FALSE);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = kind, p->mode[2] = 0, p->mode[3] = 0;
  }
  MinigameVFX_Update(p);
}

static void MinigameVFX_Update(VFX* p) { (sMinigameVFXModes[p->mode[1]])(p); }

static void MinigameVFX_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 画面の右下 (240, 160) に置いてアニメを流し続ける
static void MinigameVFX_UpdateCopyXSlot(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      p->pos.x = PIXEL(240), p->pos.y = PIXEL(160);
      SetSpriteAnimation(p, MOTION(OM244_COPYX_MINIGAME_SLOT, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 3 つ並んだ属性アイコンの 1 つ, turn が立つと横に縮んで隣の属性の絵に替わり, また広がる
static void MinigameVFX_UpdateElement(MinigameVFXElement* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 slot;
      EnableSpriteAnimation_Affine(p);
      p->angle = 0;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      p->turn = 0;
      p->pos.x = PIXEL(240), p->pos.y = PIXEL(160);
      slot = p->work[1];
      if (slot == 0) {
        p->pos.x = PIXEL(272), p->pos.y = PIXEL(168);
        p->work[3] = 0;
      } else if (slot == 1) {
        p->pos.x += PIXEL(8), p->pos.y += PIXEL(12);
        p->work[3] = slot;
      } else if (slot == 2) {
        p->pos.x += PIXEL(56), p->pos.y += PIXEL(12);
        p->work[3] = slot;
      }
      SetSpriteAnimation(p, gMinigameVFXElementMotions[p->work[3]]);
      VELOCITY(p)->y = Q8(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->turn != 0) {
        p->work[2] = 5;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      VELOCITY(p)->y -= 51;
      if (VELOCITY(p)->y < 0) VELOCITY(p)->y = 0;
      (p->spr).mag.x = VELOCITY(p)->y;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        (p->spr).mag.x = 0;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 3: {
      if (p->turn == 1) {
        if (p->work[3] != 0) {
          p->work[3]--;
        } else {
          p->work[3] = 2;
        }
      } else {
        if (p->work[3] < 2) {
          p->work[3]++;
        } else {
          p->work[3] = 0;
        }
      }
      SetSpriteAnimation(p, gMinigameVFXElementMotions[p->work[3] % 3]);
      VELOCITY(p)->y = 0;
      p->work[2] = 5;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      VELOCITY(p)->y += 51;
      if (VELOCITY(p)->y > Q8(1)) VELOCITY(p)->y = Q8(1);
      (p->spr).mag.x = VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->turn = 0;
        (p->spr).mag.x = Q8(1);
        p->mode[2] = 1;
      }
      break;
    }
  }
}

static void MinigameVFX_UpdateRingFlash(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// 持ち主の 16 ピクセル上に付き, 37 フレーム溜めると色を変え, B ボタンを離したら消える
static void MinigameVFX_UpdateCharge(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      if (p->work[1] == 0) {
        SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 8));
      } else {
        SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 18));
      }
      ForceEntityPalette(p, 14);
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos = p->owner->pos;
      p->pos.y -= PIXEL(16);
      if (++p->work[2] > 90) {
        p->work[2] = 90;
      }
      if (p->work[2] > 36 && p->work[3] == 0) {
        p->work[3] = 1;
        ForceEntityPalette(p, 15);
      }
      UpdateSpriteAnimation(p);
      if (!(gInput[0].held & B_BUTTON)) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// 顔アイコンを出し, index が life 以上になったら消える, ハルピュイアのときは UI の中心に合わせて並べる
static void MinigameVFX_UpdateFace(MinigameVFXFace* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      if (p->work[1] == 0) {
        SetSpriteAnimation(p, MOTION(OM158_ZERO_FACE_ICON, 0));
      } else if (p->work[1] == 2) {
        SetSpriteAnimation(p, MOTION(OM159_COPY_X_ICON, 0));
      } else {
        SetSpriteAnimation(p, MOTION(OM161_HARPUIA_ICON, 0));
      }
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      u8* life = p->life;
      if (p->work[1] == 3) {
        Coords32* center = &((GameState*)p->link)->unk_0dc4;
        s32 x = center->x + PIXEL(104) - p->index * PIXEL(16);
        p->pos.x = x - PIXEL(8);
        p->pos.y = center->y + PIXEL(56);
        if (((HarpuiaMinigameState*)p->owner)->phase == 1) {
          s32 base = x - PIXEL(10);
          p->pos.x = base + ((HarpuiaMinigameState*)p->owner)->scrollSpeed;
        }
      }
      UpdateSpriteAnimation(p);
      if (p->index >= *life) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->mode[2] = 3;
      FALLTHROUGH;
    }
    case 3: {
      SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

static const VFXFunc sMinigameVFXModes[5] = {
    MinigameVFX_UpdateCopyXSlot,
    (VFXFunc)MinigameVFX_UpdateElement,
    MinigameVFX_UpdateRingFlash,
    MinigameVFX_UpdateCharge,
    (VFXFunc)MinigameVFX_UpdateFace,
};

const MotionID gMinigameVFXElementMotions[3] = {
    MOTION(OM014_CHIPICON, 8),
    MOTION(OM014_CHIPICON, 7),
    MOTION(OM014_CHIPICON, 9),
};  // 0x0836F998
