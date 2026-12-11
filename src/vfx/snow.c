#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// レジスタンスベースに降ってくる雪1つ1つ
typedef struct SnowVFX {
  ENTITY_HDR;     // 0x00
  ENTITY_SPRITE;  // 0x28
  u32 life;       // 0x74, 消えるまでのフレーム数
  u8 _[12];       // 0x78, 不使用
} SnowVFX;
static_assert(sizeof(SnowVFX) == sizeof(VFX));

static void Snow_Init(SnowVFX*);
static void Snow_Update(SnowVFX*);
static void Snow_Die(SnowVFX*);

const VFXRoutine gSnowRoutine = {
    [ENTITY_INIT] = (void*)Snow_Init,
    [ENTITY_UPDATE] = (void*)Snow_Update,
    [ENTITY_DIE] = (void*)Snow_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

/**
 * @brief レジスタンスベースに降ってくる雪を1つ生成する
 * @param c 生成する座標
 * @param life 消えるまでのフレーム数
 */
void CreateSnow(Coords32* c, u32 life) {
  SnowVFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SNOW);
    p->pos = *c;
    p->life = life;
    p->work[0] = 0, p->work[1] = 0;
  }
}

static void Snow_Init(SnowVFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM179_SNOW, 0));
  UpdateSpriteAnimation(p);
  SET_FACING(p, RANDOM(gRng) & 1);
  SET_YFLIP(p, RANDOM(gRng) & 1);
  VELOCITY(p)->x = 0, VELOCITY(p)->y = PIXEL(0.5);
  UNK_COORD(p)->x = p->pos.x;
  p->work[2] = 0;
  Snow_Update(p);
}

static void Snow_Update(SnowVFX* p) {
  u32 life;
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  p->pos.x = UNK_COORD(p)->x + SIN(p->work[2]) * 8;
  p->work[2] += 3;
  p->pos.x += VELOCITY(p)->x;
  VELOCITY(p)->x += PIXEL(1) - (RANDOM(gRng) & 0x1FF);

  life = p->life--;
  if (life == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    Snow_Die(p);
  }
}

static void Snow_Die(SnowVFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }
