#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// ダッシュの砂煙 (player.c の PlayerVFX_InitDashStart と同じ絵) を, 回転と拡大率を指定して出す, 呼び出し元は見つかっていない
typedef struct ScaledDashDust {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  s8 rotation;    // 0x74, 0 で拡大率が等倍なら回転拡大を使わない
  u8 unk_75[3];   // 0x75
  s16 scale;      // 0x78, Q8
  u16 unk_7a;     // 0x7A
  u8 unk_7c[8];   // 0x7C
} ScaledDashDust;
static_assert(sizeof(ScaledDashDust) == sizeof(VFX));

static void ScaledDashDust_Init(ScaledDashDust*);
static void ScaledDashDust_Update(ScaledDashDust*);
static void ScaledDashDust_Die(ScaledDashDust*);

const VFXRoutine gScaledDashDustRoutine = {
    [ENTITY_INIT] = (VFXFunc)ScaledDashDust_Init,
    [ENTITY_UPDATE] = (VFXFunc)ScaledDashDust_Update,
    [ENTITY_DIE] = (VFXFunc)ScaledDashDust_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

void CreateScaledDashDust(Coords32* c, u8 xflip, u8 rotation, u16 scale) {
  ScaledDashDust* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SCALED_DASH_DUST);
    p->pos = *c;
    p->work[1] = xflip;
    p->rotation = rotation;
    p->scale = scale;
  }
}

static void ScaledDashDust_Init(ScaledDashDust* p) {
  if (p->rotation == 0 && p->scale == Q8(1)) {
    EnableSpriteAnimation_Normal(p);
  } else {
    EnableSpriteAnimation_Affine(p);
  }
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 11));
  SET_FACING(p, p->work[1]);
  p->angle = p->rotation;
  (p->spr).mag.x = p->scale;
  (p->spr).mag.y = p->scale;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  ScaledDashDust_Update(p);
}

static void ScaledDashDust_Update(ScaledDashDust* p) {
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
}

static void ScaledDashDust_Die(ScaledDashDust* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }
