#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "stage/old_residential.h"

// 旧居住区の燃やしてショートカットできる木

static void BurnableWood_Init(Enemy* p);
static void BurnableWood_Update(Enemy* p);
static void BurnableWood_Die(Enemy* p);

const EnemyRoutine gBurnableWoodRoutine = {
    [ENTITY_INIT] = BurnableWood_Init,
    [ENTITY_UPDATE] = BurnableWood_Update,
    [ENTITY_DIE] = BurnableWood_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void BurnableWood_Init(Enemy* p) {
  static const Rect sBurnableWoodSize = {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)};

  VELOCITY(p)->x = VELOCITY(p)->y = PIXEL(0);
  p->pos.x += PIXEL(8);
  p->pos.y += PIXEL(8) + 1;
  if (OldResidential_GetTileAt(p->pos.x, p->pos.y)) {
    p->flags2 |= ENTI_PHYSICS;
    p->size = &sBurnableWoodSize;
    p->physicsAttr = SHAPE_BLOCK;
  }
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  BurnableWood_Update(p);
}

static void BurnableWood_Update(Enemy* p) {
  if (OldResidential_GetTileAt(p->pos.x, p->pos.y) == 0) {
    p->flags2 &= ~ENTI_PHYSICS;
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
  }
}

static void BurnableWood_Die(Enemy* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  return;
}
