#ifndef __INCLUDE_ENEMY_GLACIERLE_ARM_H__
#define __INCLUDE_ENEMY_GLACIERLE_ARM_H__

#include "enemy.h"
#include "entity.h"
#include "gba/gba.h"

// グラチャー・レ・カクタンクの伸びる腕, work[0] が 0 は手, 1 は関節, 2 は吸盤
// 手の owner はグラチャー, link は手に一番近い関節, 関節は owner が手側, link が先側の隣, 吸盤の link は付いている関節
typedef struct GlacierleAtkArm {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 jointCount;      // 0xB4, 手: つながっている関節の数
  bool8 unk_b5;       // 0xB5, 手: 0 なら最初の 1 フレームだけアニメを進める
  u8 jointIdx;        // 0xB6, 関節: 手から何番目か
  u8 unk_b7[5];       // 0xB7
  Entity* glacierle;  // 0xBC, 関節と吸盤: 持ち主のグラチャー
  u8 unk_c0[4];       // 0xC0
} GlacierleAtkArm;
static_assert(sizeof(GlacierleAtkArm) == sizeof(Enemy));

GlacierleAtkArm* createGlacierleAtkHand(Entity* glacierle);
GlacierleAtkArm* GlacierleArm_AddJoint(GlacierleAtkArm* hand, Entity* glacierle);
GlacierleAtkArm* createGlacierleSucker(GlacierleAtkArm* joint, Entity* glacierle);
void GlacierleArm_RemoveJoint(GlacierleAtkArm* p);
void GlacierleArm_SetJointCount(GlacierleAtkArm* hand, Entity* glacierle, s32 x, s32 y);
u32 GlacierleArm_GetJointLength(GlacierleAtkArm* p);
void GlacierleArm_AddJointSpeed(GlacierleAtkArm* p, s32 x, s32 y);
void GlacierleArm_Stretch(GlacierleAtkArm* p, s32 x, s32 y);
bool8 GlacierleArm_UpdateRope(GlacierleAtkArm* p, bool8 swing);
void GlacierleArm_PlaceNext(GlacierleAtkArm* p, u8 angle);

#endif  // __INCLUDE_ENEMY_GLACIERLE_ARM_H__
