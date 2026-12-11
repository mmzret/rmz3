#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "player/zero_mode.h"
#include "progress.h"
#include "solid.h"
#include "stagerun.h"
#include "vm.h"
#include "world_collision.h"

typedef struct PhantomTeleporter {
  HITBOX_ENTITY_HDR;      // 0x00
  void* player;           // 0xB4
  Coords32* destination;  // 0xB8
  u8 _[8];                // 0xBC, padding
} PhantomTeleporter;
static_assert(sizeof(PhantomTeleporter) == sizeof(Solid));

typedef void (*PhantomTeleporterFunc)(PhantomTeleporter*);

static const u16 u16_ARRAY_08371064[10];
static const HitboxDef sPhantomTeleporterHitboxDefs[2];

Coords32* GetWarpDestination1(Coords32* c);

static void PhantomTeleporter_Init(PhantomTeleporter*);
static void PhantomTeleporter_Update(PhantomTeleporter*);
static void PhantomTeleporter_Die(PhantomTeleporter*);

const SolidRoutine gPhantomTeleporterRoutine = {
    [ENTITY_INIT] = (void*)PhantomTeleporter_Init,
    [ENTITY_UPDATE] = (void*)PhantomTeleporter_Update,
    [ENTITY_DIE] = (void*)PhantomTeleporter_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void PhantomTeleporter_Init(PhantomTeleporter* p) {
  if ((p->work[0] == 8) && (!FLAG(gRunProgress.progress.flags, IN_CYBERSPACE))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  EnableSpriteAnimation_Normal(p);
  p->spr.oam.priority = 1;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  p->pos.x += PIXEL(8);
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) + PIXEL(1);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = p->mode[3] = 0;
  PhantomTeleporter_Update(p);
}

static void updatePhantomTeleporter(PhantomTeleporter*);

static void PhantomTeleporter_Update(PhantomTeleporter* p) {
  static const PhantomTeleporterFunc sPhantomTeleporterUpdates[1] = {
      updatePhantomTeleporter,
  };
  (sPhantomTeleporterUpdates[p->mode[1]])(p);
}

static void PhantomTeleporter_Die(PhantomTeleporter* p) {
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

// 0x080D87C8
static void PhantomTeleporter_OnHit(HitboxBody* body, Coords32* _, Coords32* __) {
  PhantomTeleporter* p = (PhantomTeleporter*)body->owner;
  Entity* q = (Entity*)(body->opponent)->owner;
  if (q->kind == ENTITY_PLAYER) p->player = q;
}

// 0x080D87E4
static void updatePhantomTeleporter(PhantomTeleporter* p) {
  switch (p->mode[2]) {
    case 0: {
      if (!FLAG(gRunProgress.progress.flags, u16_ARRAY_08371064[p->work[0]])) {
        SetSpriteAnimation(p, MOTION(OM123_TELEPORTAL, 1));
        INIT_BODY(p, sPhantomTeleporterHitboxDefs, 0, PhantomTeleporter_OnHit);
        p->player = NULL;
      } else {
        SetSpriteAnimation(p, MOTION(OM123_TELEPORTAL, 0));
        EXIT_BODY(p);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (gInTransport || (gStageRun.vm.areaChange & AREA_CHANGE_DOOR)) {
        if ((p->body).status & BODY_STATUS_TELEPORTAL) {
          if (p->player != NULL) {
            gStageRun.vm.areaChange |= AREA_CHANGE_TELEPORTER;
            p->work[2] = 30;
            p->mode[2]++;
          }
        }
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
        break;
      }
      PlaySound(SE_TELEPORT);
      SetSpriteAnimation(p, MOTION(OM123_TELEPORTAL, 2));
      p->work[2] = 20;
      p->mode[2]++;
      break;
    }
    case 3: {
      // FAKEMATCH(register)
      register Coords32* dest asm("r1");
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
        break;
      }
      Camera_SetMode(CAM, CM1);
      dest = GetWarpDestination1(&p->pos);
      p->destination = dest;
      if (dest != NULL) {
        pZero2->pos.x = (p->destination)->x;
        pZero2->pos.y = (p->destination)->y;
        Player_ResetSatelliteElfPosition(pZero2);
      }
      SET_FACING_2(pZero2, TRUE);
      p->work[2] = 90;
      p->mode[2]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
        break;
      }
      PlaySound(SE_TENSOU_BACK);
      SetSpriteAnimation(p, MOTION(OM123_TELEPORTAL, 3));
      gStageRun.vm.transition = TRANSITION_OUT;
      p->mode[2]++;
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (gStageRun.vm.transition == TRANSITION_NONE) {
        gStageRun.vm.areaChange &= ~AREA_CHANGE_TELEPORTER;
        Camera_SetMode(CAM, CM6);
        CAM->chaseMode = CHASE_MODE_B3;
        CAM->counter = 0;
        gStageRun.vm.transition = TRANSITION_IN;
        gInTransport = FALSE;
        PlaySound(SE_TENSOU);
        Player_ResetSatelliteElfPosition(pZero2);
        pZero2->mode[1] = ZERO_TELEPORT, pZero2->mode[2] = TELEPORT_STEP_4, pZero2->mode[3] = 0;
        p->player = NULL;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static const HitboxDef sPhantomTeleporterHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_TELEPORTAL,
     damage : 255,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-4), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_TELEPORTAL,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};

static const u16 u16_ARRAY_08371064[10] = {
    0x0018,
    0x0019,
    0x001A,
    0x001B,
    0x001C,
    0x001D,
    0x001E,
    0x001F,
    0x0017,
    0x0000,
};
