#include "boss.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"

static void HanumachineNecro_Init(Enemy* p);
static void HanumachineNecro_Update(Enemy* p);
static void HanumachineNecro_Die(Enemy* p);

const EnemyRoutine gHanumachineNecroRoutine = {
    [ENTITY_INIT] = HanumachineNecro_Init,
    [ENTITY_UPDATE] = HanumachineNecro_Update,
    [ENTITY_DIE] = HanumachineNecro_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

Enemy* CreateHanumachineNecro(Boss* hanu) {
  Enemy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_HANUMACHINE_NECRO);
    p->pos = hanu->pos;
    p->owner = (void*)hanu;
    SET_FACING(p, (hanu->flags & X_FLIP) != 0);
    p->work[0] = 0, p->work[1] = 0;
    return p;
  } else {
    return NULL;
  }
}

static void HanumachineNecro_Init(Enemy* p) {
  Boss* hanu;

  hanu = (Boss*)p->owner;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM181_HANUMACHINE, 4));
  p->flags2 |= WHITE_PAINTABLE;
  p->invincibleID = hanu->uniqueID;
  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = -(PIXEL(1) / 4);
    UNK_COORD(p)->x = 1;
  } else {
    VELOCITY(p)->x = PIXEL(1) / 4;
    UNK_COORD(p)->x = -1;
  }
  p->work[2] = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  HanumachineNecro_Update(p);
}

static void HanumachineNecro_Update(Enemy* p) {
  Entity* hanu;
  UpdateSpriteAnimation(p);
  if (p->mode[3] == 0) {
    u8 frame;
    p->pos.x += VELOCITY(p)->x;
    VELOCITY(p)->x += UNK_COORD(p)->x;
    frame = p->work[2]++;
    if (frame > 64) {
      p->mode[3]++;
      p->work[2] = 0;
    }
    return;
  }

  hanu = (Entity*)p->owner;
  if (hanu->mode[1] > 2) {
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

static void HanumachineNecro_Die(Enemy* p) {
  p->flags &= ~DISPLAY;
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}
