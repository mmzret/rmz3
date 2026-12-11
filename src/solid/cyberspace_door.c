#include "camera.h"
#include "game.h"
#include "game/play.h"
#include "gfx.h"
#include "global.h"
#include "hitbox.h"
#include "progress.h"
#include "solid.h"
#include "sprite.h"
#include "stagerun.h"
#include "vm.h"
#include "world.h"

static void RenderTask_CyberSpaceDoor(Sprite* s, Viewport* vp);

typedef struct CyberspaceDoor {
  HITBOX_ENTITY_HDR;    // 0x00
  Metasprite* sprites;  // 0xB4, .spr.sprites に自分を入れて描画タスクに渡すので, 本来のメタスプライトはここに置く
  u8 unk_b8[12];        // 0xB8
} CyberspaceDoor;
static_assert(sizeof(CyberspaceDoor) == sizeof(Solid));

typedef void (*CyberspaceDoorFunc)(CyberspaceDoor*);

static const HitboxDef sCyberSpaceDoorHitboxDefs[2];

static void CyberSpaceDoor_Init(CyberspaceDoor* p);
static void CyberSpaceDoor_Update(CyberspaceDoor* p);
static void CyberSpaceDoor_Die(CyberspaceDoor* p);
static void CyberSpaceDoor_Disappear(CyberspaceDoor* p);

const SolidRoutine gCyberSpaceDoorRoutine = {
    [ENTITY_INIT] = (void*)CyberSpaceDoor_Init,
    [ENTITY_UPDATE] = (void*)CyberSpaceDoor_Update,
    [ENTITY_DIE] = (void*)CyberSpaceDoor_Die,
    [ENTITY_DISAPPEAR] = (void*)CyberSpaceDoor_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 今いる空間 (通常かサイバー空間か) と合わないドアと, ハードモードでアンダー・アルカディア以外にあるドアは出さない
static void CyberSpaceDoor_Init(CyberspaceDoor* p) {
  if ((!FLAG(gRunProgress.progress.flags, IN_CYBERSPACE) && (p->work[0] != 0)) || (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE) && (p->work[0] == 0)) || (FLAG(gRunProgress.progress.flags, FLAG_HARD) && ((gWorld.map.id & 0x7F) != ST_SUB_ARCADIA))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->renderPrio = 31;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, &sCyberSpaceDoorHitboxDefs[0], 0, NULL);
  p->pos.x += PIXEL(8);
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  p->work[1] = 0;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  p->mode[2] = p->mode[3] = 0;
  CyberSpaceDoor_Update(p);
}

static void CyberSpaceDoor_Mode0(CyberspaceDoor* p);

static void CyberSpaceDoor_Update(CyberspaceDoor* p) {
  static const CyberspaceDoorFunc sCyberSpaceDoorModes[1] = {
      CyberSpaceDoor_Mode0,
  };
  (sCyberSpaceDoorModes[p->mode[1]])(p);
}

static void CyberSpaceDoor_Die(CyberspaceDoor* p) {
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void CyberSpaceDoor_Disappear(CyberspaceDoor* p) {
  s32* bound;
  s32 val;
  if ((p->work[1] != 0) && FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
    if ((gWorld.map.id & 0x7F) != ST_AREA_X2) {
      bound = &CAM->boundsX.max;
      val = PIXEL(15360);
    } else {
      bound = &CAM->boundsX.min;
      val = 0;
    }
    *bound = val;
  }
  DeleteSolid((void*)p);
}

// 0x080DBBD4
// 画面に入るとサイバー空間ではスクロールの端をドアの位置で止め, ドアに入るとサイバー空間に出入りする
static void CyberSpaceDoor_Mode0(CyberspaceDoor* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM198_CYBERSPACE_DOOR, 0));
      p->sprites = (p->spr).sprites;
      SetTaskCallback((void*)&p->spr, RenderTask_CyberSpaceDoor);
      (p->spr).sprites = (void*)p;
      p->flags &= ~USE_COMMON_OAM_RENDERER;
      p->flags |= USE_COMMON_OAM_RENDERER;
      Hitbox_SetDefs(&p->body, sCyberSpaceDoorHitboxDefs);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[1] == 0) {
        Camera* cam = CAM;
        if (!((p->pos.x >= cam->pos.x - PIXEL(168)) && (p->pos.x <= cam->pos.x + PIXEL(168) - 1) && (p->pos.y >= cam->pos.y - PIXEL(128)) && (p->pos.y <= cam->pos.y + PIXEL(208) - 1))) {
          break;
        }
        if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
          if ((gWorld.map.id & 0x7F) != ST_AREA_X2) {
            cam->boundsX.max = p->pos.x + PIXEL(128);
          } else {
            cam->boundsX.min = p->pos.x - PIXEL(128);
          }
        }
        p->texture = 0xFF;
        p->work[1] = 1;
      } else if (!((p->pos.x >= CAM->pos.x - PIXEL(168)) && (p->pos.x <= CAM->pos.x + PIXEL(168) - 1) && (p->pos.y >= CAM->pos.y - PIXEL(128)) && (p->pos.y <= CAM->pos.y + PIXEL(208) - 1))) {
        if (FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
          s32* bound;
          s32 val;
          if ((gWorld.map.id & 0x7F) != ST_AREA_X2) {
            bound = &CAM->boundsX.max;
            val = PIXEL(15360);
          } else {
            bound = &CAM->boundsX.min;
            val = 0;
          }
          *bound = val;
        }
        p->work[1] = 0;
        break;
      }
      if (gIsUsingDoor3D || (gStageRun.vm.areaChange & AREA_CHANGE_DOOR)) {
        if (!((p->body).status & BODY_STATUS_DOOR)) {
          p->mode[2] = 5;
          break;
        }
        gHitboxManager.disabled |= HITBOXMAN_DISABLED;
        if (!FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_SWITCH_CYBERSPACE, 0, 0));
        } else {
          SetGameMode(&gGameState, GAMEMODE(SCENE_PLAY, PLAY_STATE_SWITCH_CYBERSPACE, 0, 1));
        }
        SET_SOLID_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
    case 5: {
      if (!gIsUsingDoor3D && !(gStageRun.vm.areaChange & AREA_CHANGE_DOOR)) {
        p->mode[1] = 0;
        p->mode[2] = p->mode[3] = 0;
      }
      break;
    }
  }
}

// 0x080DBDF4
static void RenderTask_CyberSpaceDoor(Sprite* s, Viewport* vp) {
  CyberspaceDoor* p = (CyberspaceDoor*)s->sprites;
  if (!FLAG(gRunProgress.progress.flags, IN_CYBERSPACE)) {
    if (p->work[0] != 0) {
      return;
    }
  } else {
    if (p->work[0] == 0) {
      return;
    }
  }

  (p->spr).sprites = p->sprites;
  UpdateSpriteAnimation(p);
  TaskCB_DrawRegularSprite(s, vp);
  p->sprites = (p->spr).sprites;
  (p->spr).sprites = (void*)p;
}

static const HitboxDef sCyberSpaceDoorHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_DOOR_3D,
     damage : 255,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(4), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_DOOR_3D,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};
