#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "solid.h"
#include "world.h"

// エネルギーしせつの(鉄骨リフトの)トグルスイッチ
// 兵器再生工場の(コンベアの)トグルスイッチと同じグラフィックだけど、色が黄色(兵器再生工場のは赤)

static void Solid52_Init(Solid* p);
static void Solid52_Update(Solid* p);
static void Solid52_Die(Solid* _);

const SolidRoutine gToggleSwitchYellowRoutine = {
    [ENTITY_INIT] = (SolidFunc)Solid52_Init,
    [ENTITY_UPDATE] = (SolidFunc)Solid52_Update,
    [ENTITY_DIE] = (SolidFunc)Solid52_Die,
    [ENTITY_DISAPPEAR] = (SolidFunc)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static void Solid52_Init(Solid* p) {
  static const HitboxDef sSolid52HitboxDef = {
    kind : HITBOX_HURT,
    faction : FACTION_ENEMY,
    attr : {hurtMask : 0xFFFFFFFF},
    hitzone : 1,
    hardness : METAL,
    layer : {noDamage : 0xFFFFFFFF},
    range : {PIXEL(0), PIXEL(8), PIXEL(32), PIXEL(16)},
  };  // 0x0837191C

  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  SET_YFLIP(p, TRUE);
  INIT_BODY(p, &sSolid52HitboxDef, 0, NULL);
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) + PIXEL(2) + 1;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Solid52_Update(p);
}

static void Solid52_Update(Solid* p) {
  switch (p->mode[3]) {
    case 0: {
      if ((p->work[0] = gWorld.state[0]) == 0) {
        SetSpriteAnimation(p, MOTION(OM210_LEVER_SWITCH_YELLOW, 1));
      } else {
        SetSpriteAnimation(p, MOTION(OM210_LEVER_SWITCH_YELLOW, 2));
      }
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_HIT_NO_DAMAGE) {
        gWorld.state[0] ^= 1;
      }
      if (p->work[0] != gWorld.state[0]) {
        if (p->work[0] == 0) {
          SetSpriteAnimation(p, MOTION(OM210_LEVER_SWITCH_YELLOW, 3));
        } else {
          SetSpriteAnimation(p, MOTION(OM210_LEVER_SWITCH_YELLOW, 4));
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

static void Solid52_Die(Solid* _) {}
