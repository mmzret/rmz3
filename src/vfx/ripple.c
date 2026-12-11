#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "player/zero.h"
#include "vfx.h"
#include "world.h"

// 水の波紋
typedef struct {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  u8 unk_74[8];   // 0x74
  s32 prevX;      // 0x7C, 前のフレームの x, 動いているかを見る
  u8 unk_80[4];   // 0x80
} Ripple;
static_assert(sizeof(Ripple) == sizeof(VFX));

static void Ripple_Init(Ripple*);
static void Ripple_Update(Ripple*);
static void Ripple_Die(Ripple*);
static void Ripple_Disappear(Ripple*);

const VFXRoutine gRippleRoutine = {
    [ENTITY_INIT] = (void*)Ripple_Init,
    [ENTITY_UPDATE] = (void*)Ripple_Update,
    [ENTITY_DIE] = (void*)Ripple_Die,
    [ENTITY_DISAPPEAR] = (void*)Ripple_Disappear,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

VFX* CreateRipple(Player* z, bool8 outOfSea) {
  Ripple* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_RIPPLE);
    p->owner = (Entity*)z;
    SET_YFLIP(p, outOfSea);
    p->work[0] = 0, p->work[1] = 0;
    ZERO_B4(z)->ripple = TRUE;
  }
  return (VFX*)p;
}

static void Ripple_Init(Ripple* p) {
  Player* z = (Player*)p->owner;
  EnableSpriteAnimation_Normal(p);
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 19));
  p->flags |= DISPLAY;
  SET_FACING(p, FALSE);
  if (!((z->body).status & BODY_STATUS_DEAD) && ((z->body).hp != 0)) {
    PlaySound(SE_WATER_SURFACE);
  }
  p->pos.x = z->pos.x;
  p->pos.y = gWorld.sea;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  Ripple_Update(p);
}

// ゼロが海面を出入りした水しぶきを出し終えたら, ゼロの足もとの海面で波紋を出し続ける, ゼロが動くと波紋の絵を変え, 海面から離れたら消える
static void Ripple_Update(Ripple* p) {
  Player* z = (Player*)p->owner;
  UpdateSpriteAnimation(p);
  if (((z->body).status & BODY_STATUS_DEAD) || ((z->body).hp == 0)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    Ripple_Die(p);
    return;
  }
  p->prevX = p->pos.x;
  if (p->mode[1] == 0) {
    // 水しぶきの出始めの間は, 海面から跳び上がれる
    if (!(p->flags & Y_FLIP) && (p->motion).cmdIdx <= 1) {
      ZERO_B4(z)->canSplashJump = TRUE;
    }
    if (IsSpriteAnimEnd(p)) {
      p->mode[1]++;
    }
    return;
  }
  p->pos.x = z->pos.x;
  p->pos.y = gWorld.sea;
  switch (p->mode[1]) {
    case 1: {
      SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 20));
      UpdateSpriteAnimation(p);
      SET_YFLIP(p, FALSE);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 2: {
      if (p->prevX != p->pos.x) {
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 21));
      UpdateSpriteAnimation(p);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 4: {
      if (p->prevX == p->pos.x) {
        p->mode[1] = 1;
      }
      break;
    }
  }
  // ゼロの体が海面にかかっていなければ消える
  if (z->pos.y - gZeroTerrainBoxes[ZERO_B4(z)->bodyShape].h > gWorld.sea || z->pos.y < gWorld.sea) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    Ripple_Die(p);
  }
}

// 見えなくして, ゼロに波紋が無くなったことを伝えてから消える
static void Ripple_Die(Ripple* p) {
  Player* z = (Player*)p->owner;
  p->flags &= ~DISPLAY;
  ZERO_B4(z)->ripple = FALSE;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 波紋が消えるときに, ゼロに波紋が無くなったことを伝える
static void Ripple_Disappear(Ripple* p) {
  ZERO_B4((Player*)p->owner)->ripple = FALSE;
  DeleteVFX((Entity*)p);
}
