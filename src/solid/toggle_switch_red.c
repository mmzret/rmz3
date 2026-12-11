#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "solid.h"
#include "world.h"

// 赤いトグルスイッチ (兵器再生工場のコンベアの向きを変えるやつ)

static void Solid34_Init(Solid* p);
static void Solid34_Update(Solid* p);
static void Solid34_Die(Solid* _);

const SolidRoutine gToggleSwitchRedRoutine = {
    [ENTITY_INIT] = (void*)Solid34_Init,
    [ENTITY_UPDATE] = (void*)Solid34_Update,
    [ENTITY_DIE] = (void*)Solid34_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Solid34_Init(Solid* p) {
  static const HitboxDef sSolid34HitboxDef = {
    kind : HITBOX_HURT,
    faction : FACTION_ENEMY,
    attr : {hurtMask : 0xFFFFFFFF},
    hitzone : 1,
    hardness : METAL,
    layer : {noDamage : 0xFFFFFFFF},
    range : {PIXEL(0), PIXEL(8), PIXEL(32), PIXEL(16)},
  };

  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sSolid34HitboxDef, 0, NULL);
  p->pos.y = Collision_FindCeilingY(p->pos.x, p->pos.y);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Solid34_Update(p);
}

static void Solid34_Update(Solid* p) {
  switch (p->mode[3]) {
    case 0: {
      p->work[0] = gWorld.state[0];
      if (p->work[0] == 0) {
        SetSpriteAnimation(p, MOTION(OM118_LEVER_SWITCH_RED, 1));
      } else {
        SetSpriteAnimation(p, MOTION(OM118_LEVER_SWITCH_RED, 2));
      }
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_HIT_NO_DAMAGE) gWorld.state[0] ^= 1;
      if (p->work[0] != gWorld.state[0]) {
        if (p->work[0] == 0) {
          SetSpriteAnimation(p, MOTION(OM118_LEVER_SWITCH_RED, 3));
        } else {
          SetSpriteAnimation(p, MOTION(OM118_LEVER_SWITCH_RED, 4));
        }
        p->work[2] = 30;
        p->mode[3]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[3] = 0;
      }
      break;
    }
  }
}

static void Solid34_Die(Solid* _) {}
