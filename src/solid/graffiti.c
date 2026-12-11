#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "solid.h"

// 改造カードでベースに出現する 絵 と 落書き

enum Graffiti {
  GRAFFITI_MMBN = 0,  // MMBNのロックマンの絵
  GRAFFITI_ZERO1,     // ゼロの落書き
  GRAFFITI_CIEL1,     // シエルの落書き
  GRAFFITI_ZERO2,     // ゼロの落書き (ZERO1 と酷似した落書き + "ぜろ"という文字が入っている)
  GRAFFITI_CIEL2,     // シエルの絵(かわいい)
};

static void Graffiti_Init(Solid* p);
static void Graffiti_Update(Solid* p);
static void Graffiti_Die(Solid* p);

const SolidRoutine gGraffitiRoutine = {
    [ENTITY_INIT] = (SolidFunc)Graffiti_Init,
    [ENTITY_UPDATE] = (SolidFunc)Graffiti_Update,
    [ENTITY_DIE] = (SolidFunc)Graffiti_Die,
    [ENTITY_DISAPPEAR] = (SolidFunc)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

// 0x080DF420
static void Graffiti_Init(Solid* p) {
  static const MotionID sGraffitiMotions[5] = {
      MOTION(OM162_PAINTING_MMBN, 0),
      MOTION(OM163_GRAFFITI_ZERO1, 0),
      MOTION(OM164_GRAFFITI_CIEL, 0),
      MOTION(OM165_GRAFFITI_ZERO2, 0),
      MOTION(OM166_PAINTING_CIEL, 0),
  };  // 0x08371888

  static const u16 sFlags[] = {
      [GRAFFITI_MMBN] = MOD_POSTER,
      [GRAFFITI_ZERO1] = MOD_GRAFFITI,
      [GRAFFITI_CIEL1] = MOD_GRAFFITI,
      [GRAFFITI_ZERO2] = MOD_GRAFFITI,
      [GRAFFITI_CIEL2] = MOD_POSTER,
  };  // 0x08371892

  if (!FLAG(gSystemSaveData.flags, sFlags[p->work[0]])) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, sGraffitiMotions[p->work[0]]);
  SET_FACING(p, FALSE);
  p->renderPrio = 31;
  if (p->work[0] == GRAFFITI_CIEL2) {
    p->pos.x -= PIXEL(4);
    p->pos.y -= PIXEL(4);
  }
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Graffiti_Update(p);
}

static void Graffiti_Update(Solid* p) { UpdateSpriteAnimation(p); }

static void Graffiti_Die(Solid* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }
