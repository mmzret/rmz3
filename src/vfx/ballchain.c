#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "world.h"

// 兵器再生工場のハンマー振り子のボールチェーン (の玉1つ分)
typedef struct BallChain {
  ENTITY_HDR;       // 0x00
  ENTITY_SPRITE;    // 0x28
  u8 swingAngle;    // 0x74, 親 (ひとつ上の玉かハンマー) の angle の符号を反転したもの
  s32 chainLength;  // 0x78, 吊っている天井からの長さ
  Coords32 pivot;   // 0x7C, 吊っている天井の位置
} BallChain;
static_assert(sizeof(BallChain) == sizeof(VFX));

typedef void (*BallChainFunc)(BallChain*);

static void BallChain_Init(BallChain*);
static void BallChain_Update(BallChain*);
static void BallChain_Die(BallChain*);

const VFXRoutine gBallChainRoutine = {
    [ENTITY_INIT] = (VFXFunc)BallChain_Init,
    [ENTITY_UPDATE] = (VFXFunc)BallChain_Update,
    [ENTITY_DIE] = (VFXFunc)BallChain_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

// ボールチェーンは7つの玉が繋がっているけど、1つ生成すれば、再帰的に次の玉を生成していく
Entity* CreateBallChain(Coords32* c, Entity* e, u8 n) {
  BallChain* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BALLCHAIN);
    p->work[0] = 0;
    p->work[1] = n;
    p->owner = e;
    p->pos.x = c->x;
    p->pos.y = c->y;
  }
  return (Entity*)p;
}

static void BallChain_Init(BallChain* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  p->renderPrio = 24;
  VELOCITY(p)->y = VELOCITY(p)->y = 0;  // 多分 d.x を d.y と書き間違えている
  p->swingAngle = 0;
  if (p->work[1] < 7) {
    Coords32 c = p->pos;
    c.y -= PIXEL(8);
    CreateBallChain(&c, (void*)p, p->work[1] + 1);
  }
  (p->pivot).x = p->pos.x;
  (p->pivot).y = Collision_FindCeilingY(p->pos.x, p->pos.y + PIXEL(8));
  p->chainLength = p->pos.y - (p->pivot).y;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1;
  p->mode[2] = 0;
  p->mode[3] = 0;
  BallChain_Update(p);
}

static void nop_080bbe20(BallChain*);
static void BallChain_Swing(BallChain*);

static void BallChain_Update(BallChain* p) {
  static const BallChainFunc sBallChainUpdates[2] = {
      nop_080bbe20,
      BallChain_Swing,
  };
  (sBallChainUpdates[p->mode[1]])(p);
}

static void BallChain_Die(BallChain* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void nop_080bbe20(BallChain* _) {}

// 親の傾きに合わせて吊っている天井の周りを振れ, 親が更新中でなくなったら消える
static void BallChain_Swing(BallChain* p) {
  if (p->owner->mode[0] > ENTITY_UPDATE) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM041_HAMMER, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Coords32 c;
      p->swingAngle = -p->owner->angle;
      c.x = SIN(p->swingAngle);
      c.y = COS(p->swingAngle);
      p->pos.x = Q8_MUL_FLOOR(p->chainLength, c.x) + (p->pivot).x;
      p->pos.y = Q8_MUL_FLOOR(p->chainLength, c.y) + (p->pivot).y;
      p->angle = -p->swingAngle;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}
