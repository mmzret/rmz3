#ifndef __INCLUDE_MOTION_H__
#define __INCLUDE_MOTION_H__

#include "constants/constants.h"
#include "types.h"
//
#include "animation.h"

// Entity の animation

#define MOTION_VALUE(enti) ((((u16)((Entity*)(enti))->spriteID) << 8) | (((Entity*)(enti))->motion.id))

#define IsSpriteAnimEnd(enti) ((((Entity*)(enti))->motion).state == ANIM_END)

struct Metasprite {
  u16 subspriteOfs;   // 0x00, $+subspriteOfs = Subsprite[]のアドレス
  s8 subspriteCount;  // 0x02, ゼロのモーションならゼロを構成するスプライトの数(死にかけ状態だと基本的に、頭、体、腕、足の4つのスプライト、つまりこの値は 4)
  u8 texture;         // 0x03, sheet/{texture}.png, 複数のテクスチャを持つ(CHARA)スプライトのときに、どのテクスチャを使うか
};
static_assert(sizeof(Metasprite) == 4);

// 複数のスプライトを組み合わせて巨大な論理スプライト(メタスプライト)作る際、パーツとなる1つ1つのGBAスプライトのこと
typedef struct Subsprite {
  u16 tileNum : 10;  // 0x00.0, タイル番号
  u16 xflip : 1;     // 0x00.10
  u16 yflip : 1;     // 0x00.11
  u16 size : 2;      // 0x00.12, OAMと同じ
  u16 shape : 2;     // 0x00.14, OAMと同じ
  s8 x;              // 0x02, Offset
  s8 y;              // 0x03, Offset
} Subsprite;
static_assert(sizeof(Subsprite) == 4);

extern const AnimCmd** gCharaAnimationsTable[CHARA_SPRITE_COUNT];
extern const AnimCmd** gObjectAnimationsTable[OBJECT_SPRITE_COUNT];
extern const Metasprite* gObjectMetaspriteTable[OBJECT_SPRITE_COUNT];
extern Metasprite* gCharaMetaspriteTable[CHARA_SPRITE_COUNT];

extern u16 gCharaPalIDs[CHARA_SPRITE_COUNT + 56];
extern u16 gObjectPalIDs[OBJECT_SPRITE_COUNT + 2];

extern const u32 gCharaGraphicOffsets[CHARA_SPRITE_COUNT];
extern u16 gCharaTilenums[CHARA_SPRITE_COUNT + 56];

void Entity_SetMotion(Entity* p, MotionID m);
// Entity_SetMotion は直接呼ばずにこっちを使う
#define SetSpriteAnimation(enti, id) (Entity_SetMotion(((Entity*)(enti)), id))

void Entity_InitCharaSprite(Entity* p);
#define SetSpriteTableChara(enti) (Entity_InitCharaSprite(((Entity*)(enti))))

void Entity_GotoMotion(Entity* p, MotionID id, u16 cmdIdx, u16 duration);
#define GotoSpriteAnimation(enti, id, cmdIdx, duration) (Entity_GotoMotion(((Entity*)(enti)), (id), (cmdIdx), (duration)))

void InitSpriteVramBases(void);

void Entity_InitSprite(Entity* p);
#define EnableSpriteAnimation_Normal(enti) (Entity_InitSprite(((Entity*)(enti))))

void Entity_InitRotatableSprite(Entity* p);
#define EnableSpriteAnimation_Rotatable(enti) (Entity_InitRotatableSprite(((Entity*)(enti))))

void Entity_InitAffineSprite(Entity* p);
#define EnableSpriteAnimation_Affine(enti) (Entity_InitAffineSprite(((Entity*)(enti))))

void Entity_InitAffineSprite2(Entity* p);
#define EnableSpriteAnimation_Affine2(enti) (Entity_InitAffineSprite2(((Entity*)(enti))))

void _ForceEntityPalette(Entity* p, u8 palID);
#define ForceEntityPalette(enti, palID) (_ForceEntityPalette(((Entity*)(enti)), (palID)))

void Entity_UpdateMotion(Entity* p);
// Entity_UpdateMotion は直接呼ばずにこっちを使う
#define UpdateSpriteAnimation(enti) (Entity_UpdateMotion(((Entity*)(enti))))

void FUN_0801779c(Entity* p);
#define _FUN_0801779c(enti) (FUN_0801779c(((Entity*)(enti))))

void UpdateEntityPaletteID(Entity* p);
void PaintEntityWhite(Entity* p);

u8 _GetEntityPaletteID(Entity* p);
static inline u8 GetEntityPaletteID(void* enti) { return _GetEntityPaletteID((Entity*)enti); }

#endif  // __INCLUDE_MOTION_H__
