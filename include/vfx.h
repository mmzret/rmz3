#ifndef __INCLUDE_VFX_H__
#define __INCLUDE_VFX_H__

#include "constants/constants.h"
#include "entity.h"
#include "entity_macros.h"
#include "types.h"
#include "vfx_id.h"

// Entity.kind = 5(ENTITY_VFX), VFX: プレイヤーと干渉しない、グラフィックエフェクト的な存在 (Visual Effect -> VFX)
//   例: ダッシュの残像, パーティクル, ミッションアラート, ハンマー振り子のボールチェーン, エネミーが死んで飛び散った残骸, etc...
struct VFX {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  u8 buffer[16];  // 0x74
};
static_assert(sizeof(struct VFX) == 132);

extern EntityHeader* gVFXHeaderPtr;
extern VFX gVFXs[64];

void InitVFXHeader(EntityHeader* h, VFX* p, s16 len);
void UpdateVFXs(void);

typedef void (*VFXFunc)(VFX*);
typedef VFXFunc VFXRoutine[5];
extern const VFXRoutine* const gVFXFnTable[85];

#define INIT_VFX_ROUTINE(entity, entityID) INIT_RENDER_ENTITY(1, gVFXFnTable, entity, entityID)
#define SET_VFX_ROUTINE(entity, modeID) SET_ENTITY_ROUTINE(gVFXFnTable, entity, modeID)

void DeleteVFX(Entity* p);

VFX* CreateRipple(Player* z, bool8 outOfSea);
Entity* CreateEmotionBubble(u8 kind, Coords32* target, Coords32* c);
VFX* CreateMinigameVFXElement(Player* player, Coords32* c, u8 element);
Entity* CreateExlifeIndicator(u8 extraLife);
Entity* CreateElfParticleRing(Coords32* c, u8 priority);
Entity* CreateBossExplosion(Entity* boss, Coords32* c);

void CreateChildreSplash(s32 x, s32 y);
void CreateChildreIceShards(s32 x, s32 y);
void CreateIcicleParticle(s32 x, s32 y, s32 dy);
void FUN_080b81a0(Entity* e, Coords32* c, MotionID* motions, u8 len);
void FUN_080b82c0(Entity* e, Coords32* c, MotionID* motions, u8 len);
void FUN_080b7f70(Entity* e, Coords32* c, MotionID* motions, u8 len);
void FUN_080b7ffc(Entity* e, Coords32* c, MotionID* motions, u8 len);

struct ZChargeEffect;
struct ZChargeEffect* CreateChargeEffect(Player* z, struct ZChargeEffect* q, bool8 isSubWeapon);

#endif  // __INCLUDE_VFX_H__
