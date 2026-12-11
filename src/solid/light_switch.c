#include "element.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "palette_animation.h"
#include "progress.h"
#include "solid.h"
#include "world_collision.h"

static const HitboxDef sLightSwitchHitboxDef;
static const Rect sLightSwitchSize;
static const Coords32 sLightSwitchElfxOffsets;

static void LightSwitch_Init(Solid*);
static void LightSwitch_Update(Solid*);
static void LightSwitch_Die(Solid*);
static void LightSwitch_Disappear(Solid*);

const SolidRoutine gLightSwitchRoutine = {
    [ENTITY_INIT] = (void*)LightSwitch_Init,
    [ENTITY_UPDATE] = (void*)LightSwitch_Update,
    [ENTITY_DIE] = (void*)LightSwitch_Die,
    [ENTITY_DISAPPEAR] = (void*)LightSwitch_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void LightSwitch_Init(Solid* p) {
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM223_LIGHT_SWITCH, 0));
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sLightSwitchSize;
  p->physicsAttr = SHAPE_BLOCK;
  p->flags2 &= ~WHITE_PAINTABLE;
  p->invincibleID = p->uniqueID;
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  if (gRunProgress.progress.eFacilityLitAreas & (1 << p->work[0])) {
    p->mode[3] = 2;
  } else {
    p->mode[3] = 0;
  }
  LightSwitch_Update(p);
}

// 攻撃を受けると work[0] 番のエリアの照明を点けて点灯状態に移る
static void LightSwitch_Update(Solid* p) {
  switch (p->mode[3]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM223_LIGHT_SWITCH, 0));
      INIT_BODY(p, &sLightSwitchHitboxDef, 0, NULL);
      RemovePaletteAnimation(PANIM_189);
      StartPaletteAnimation(PANIM_190, (GetEntityPaletteID(p) << 5) | 0x200);
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_WHITE) {
        PlaySound(SE_ELECTRIC);
        Element_ApplyEffect(0, (HitboxEntity*)p, &sLightSwitchElfxOffsets);
        gRunProgress.progress.eFacilityLitAreas |= (1 << p->work[0]);
        p->mode[3]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM223_LIGHT_SWITCH, 1));
      EXIT_BODY(p);
      RemovePaletteAnimation(PANIM_190);
      StartPaletteAnimation(PANIM_189, (GetEntityPaletteID(p) << 5) | 0x200);
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (((gRunProgress.progress.eFacilityLitAreas >> p->work[0]) & 1) == 0) {
        gRunProgress.progress.eFacilityLitAreas ^= (1 << p->work[0]);
        p->mode[3] = 0;
      }
      break;
    }
  }
  StepPaletteAnimation(PANIM_189);
  StepPaletteAnimation(PANIM_190);
}

static void LightSwitch_Die(Solid* _) {}

static void LightSwitch_Disappear(Solid* p) {
  RemovePaletteAnimation(PANIM_189);
  RemovePaletteAnimation(PANIM_190);
  DeleteSolid((void*)p);
}

static const HitboxDef sLightSwitchHitboxDef = {
  kind : HITBOX_HURT,
  faction : FACTION_ENEMY,
  attr : {hurtMask : 0xFFFFFFFF},
  hitzone : 0xFF,
  remaining : 0,
  layer : {noDamage : 0xFFFDEF7B},
  range : {PIXEL(0), PIXEL(-16), PIXEL(16), PIXEL(32)},
};

static const Rect sLightSwitchSize = {PIXEL(0), PIXEL(-16), PIXEL(16), PIXEL(32)};  // 0x083714B4

static const Coords32 sLightSwitchElfxOffsets = {PIXEL(0), PIXEL(-16)};  // 0x083714bc
