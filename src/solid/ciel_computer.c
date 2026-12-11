#include "game.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "palette_animation.h"
#include "solid.h"
#include "world_collision.h"

static void CielComputer_Init(Solid*);
static void CielComputer_Update(Solid*);
static void CielComputer_Die(Solid*);

const SolidRoutine gCielComputerRoutine = {
    [ENTITY_INIT] = (void*)CielComputer_Init,
    [ENTITY_UPDATE] = (void*)CielComputer_Update,
    [ENTITY_DIE] = (void*)CielComputer_Die,
    [ENTITY_DISAPPEAR] = (void*)CielComputer_Die,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static const MotionID sCielComputerMotions[5] = {
    MOTION(OM144_CIEL_COMP_0, 0),
    MOTION(OM145_CIEL_COMP_1, 0),
    MOTION(OM146_CIEL_COMP_2, 0),
    MOTION(OM147_CIEL_COMP_3, 0),
    MOTION(OM148_CIEL_COMP_4, 0),
};  // 0x08371838

static void CielComputer_Init(Solid* p) {
  static const HitboxDef sCielComputerHitboxDefs[] = {
      {
       kind : HITBOX_ATTACK,
       faction : FACTION_NEUTRAL,
       role : ROLE_CHAT,
       damage : 0xFF,
       layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
       range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(1)},
       },
      {
       kind : HITBOX_HURT,
       faction : FACTION_NEUTRAL,
       role : ROLE_CHAT,
       damage : 0xFF,
       attr : {hurtMask : 0xFFFFFFFF},
       remaining : 0,
       range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
       },
  };  // 0x08371844

  SpriteID id;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  SET_FACING(p, FALSE);
  SetSpriteAnimation(p, sCielComputerMotions[gSystemSaveData.cielComputer]);
  id = sCielComputerMotions[gSystemSaveData.cielComputer] >> 8;
  LOAD_OBJECT_GRAPHIC(id);
  INIT_BODY(p, sCielComputerHitboxDefs, 0, NULL);
  p->pos.x += PIXEL(8);
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) + 1;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  CielComputer_Update(p);
}

static void CielComputer_Update(Solid* p) {
  UpdateSpriteAnimation(p);
  switch (p->mode[1]) {
    case 0: {
      if (!((p->body).status & BODY_STATUS_CHAT)) return;
      if (!gInChat) return;
      if (gHitboxManager.talkTo != &p->body) return;
      if (gSystemSaveData.cielComputer <= 3) {
        SetSpriteAnimation(p, sCielComputerMotions[gSystemSaveData.cielComputer] | 1);
        if (gSystemSaveData.cielComputer == 3) {
          StartPaletteAnimation(PANIM_241, (GetEntityPaletteID(p) << 5) | 0x200);
        }
      }
      if (gSystemSaveData.cielComputer == 4) {
        StartPaletteAnimation(PANIM_242, (GetEntityPaletteID(p) << 5) | 0x200);
      }
      PlaySound(0x12A);
      SetGameMode(&gGameState, 0x00060400);
      p->mode[1]++;
      break;
    }
    case 1: {
      StepPaletteAnimation(PANIM_241);
      StepPaletteAnimation(PANIM_242);
      if (gGameState.mode[2] == 0) {
        RemovePaletteAnimation(PANIM_241);
        RemovePaletteAnimation(PANIM_242);
        if (gSystemSaveData.cielComputer > 2) {
          SpriteID id = sCielComputerMotions[gSystemSaveData.cielComputer] >> 8;
          REQUEST_OBJECT_GRAPHIC(id);
        }
        SetSpriteAnimation(p, sCielComputerMotions[gSystemSaveData.cielComputer]);
        gInChat = 0;
        p->mode[1] = 0;
      }
      break;
    }
  }
}

static void CielComputer_Die(Solid* p) { DeleteSolid((void*)p); }
