#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"

// キュービット・フォクスターの VFX (弾から昇る炎など)
typedef struct CubitVFX {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  u8 unk_74[8];   // 0x74
  u8 flameKind;   // 0x7C, sCubitVFXFlameMotions の添字
  u8 unk_7d[7];   // 0x7D
} CubitVFX;
static_assert(sizeof(CubitVFX) == sizeof(VFX));

// Entity.work[1]
enum {
  CUBIT_BODY = 0,  // 未使用, 本体の一部の絵 (CM176_CUBIT anim 28), 最後に煙を出して消える
  CUBIT_FLAME,     // 昇っていく炎, 絵は flameKind で sCubitVFXFlameMotions から選ぶ (CubitProj_TravelingFlame)
};

typedef void (*CubitVFXFunc)(CubitVFX*);

static const MotionID sCubitVFXFlameMotions[3];

static void CubitVFX_Init(CubitVFX*);
static void CubitVFX_Update(CubitVFX*);
static void CubitVFX_Die(CubitVFX*);

const VFXRoutine gCubitVFXRoutine = {
    [ENTITY_INIT] = (void*)CubitVFX_Init,
    [ENTITY_UPDATE] = (void*)CubitVFX_Update,
    [ENTITY_DIE] = (void*)CubitVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

CubitVFX* Unused_CreateCubitBody(Entity* q, Coords32* c, u8 kind) {
  CubitVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CUBIT);
    p->work[0] = kind, p->work[1] = CUBIT_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = q;
  }
  return p;
}

Entity* CreateCubitFlame(Coords32* c1, Coords32* c2, u8 xflip, u8 flameKind) {
  CubitVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_CUBIT);
    p->work[0] = xflip;
    p->flameKind = flameKind;
    p->work[1] = CUBIT_FLAME;
    p->pos.x = c1->x, p->pos.y = c1->y;
    UNK_COORD(p)->x = c2->x, UNK_COORD(p)->y = c2->y;
  }
  return (void*)p;
}

static void CubitVFX_Init(CubitVFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);

  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
    VELOCITY(p)->x = PIXEL(1) / 2;
  } else {
    SET_FACING(p, TRUE);
    VELOCITY(p)->x = -PIXEL(1) / 2;
  }
  VELOCITY(p)->y = 0;

  if (p->work[1] == CUBIT_BODY) {
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  }

  VELOCITY(p)->y = 0;
  p->work[2] = 0xFF;
  CubitVFX_Update(p);
}

static void CubitVFX_UpdateFlame(CubitVFX*);
static void CubitVFX_UpdateBody(CubitVFX*);

static void CubitVFX_Update(CubitVFX* p) {
  static const CubitVFXFunc sCubitVFXModes[2] = {
      CubitVFX_UpdateFlame,
      CubitVFX_UpdateBody,
  };  // 0x0836F178
  (sCubitVFXModes[p->mode[1]])(p);
}

static void CubitVFX_Die(CubitVFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void CubitVFX_UpdateFlame(CubitVFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, sCubitVFXFlameMotions[p->flameKind]);
      p->renderPrio = 9;
      p->work[3] = 10;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y -= 32;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[3] == 0 || --p->work[3] == 0) {
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// 親の横へ寄っていき親と一緒に表示を切り替える, mode[2] が 2 のときはスクリプトの合図で煙を出して消える
static void CubitVFX_UpdateBody(CubitVFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM176_CUBIT, 28));
      p->work[2] = 30;
      if (VELOCITY(p)->x > 0) {
        UNK_COORD(p)->x = (p->owner->pos).x + PIXEL(12);
      } else {
        UNK_COORD(p)->x = (p->owner->pos).x - PIXEL(12);
      }
      VELOCITY(p)->y = 128;
      UNK_COORD(p)->y = (p->owner->pos).y + PIXEL(6);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.063));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.063));
      UpdateSpriteAnimation(p);
      if (p->owner->flags & DISPLAY) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      break;
    }
    case 2: {
      if ((p->owner->actor)->signals & (1 << 7)) {
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
        PlaySound(SE_ENEMY_EXPLODE);
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static const MotionID sCubitVFXFlameMotions[3] = {
    MOTION(CM177_CUBIT_FLAME, 9),
    MOTION(CM177_CUBIT_FLAME, 10),
    MOTION(CM177_CUBIT_FLAME, 11),
};  // 0x0836F180
