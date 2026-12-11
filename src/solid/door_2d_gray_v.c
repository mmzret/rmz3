#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "solid.h"
#include "stagerun.h"
#include "tile.h"
#include "vm.h"
#include "world.h"

// 2D Door(Gray, Vertical)

typedef struct Door2DGrayV {
  HITBOX_ENTITY_HDR;     // 0x00
  Player* z;             // 0xB4, ドアを通っているプレイヤー
  u8 unk_b8[4];          // 0xB8
  Coords32 cameraFocus;  // 0xBC, ドアを通る間にカメラが追う座標
} Door2DGrayV;           // 196 bytes
static_assert(sizeof(Door2DGrayV) == sizeof(Solid));

typedef void (*Door2DGrayVFunc)(Door2DGrayV*);

static const HitboxDef sDoor2DGrayVHitboxDefs[2];

static void Door2DGrayV_Init(Door2DGrayV* p);
static void Door2DGrayV_Update(Door2DGrayV* p);
static void Door2DGrayV_Die(Door2DGrayV* p);

const SolidRoutine gDoor2DGrayVRoutine = {
    [ENTITY_INIT] = (void*)Door2DGrayV_Init,
    [ENTITY_UPDATE] = (void*)Door2DGrayV_Update,
    [ENTITY_DIE] = (void*)Door2DGrayV_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Door2DGrayV_Init(Door2DGrayV* p) {
  EnableSpriteAnimation_Normal(p);
  p->pos.x += PIXEL(8);
  p->pos.y += PIXEL(8);
  LOAD_OBJECT_GRAPHIC(OM122_DOOR_2D_GRAY_V);
  p->spr.oam.priority = 1;
  p->flags |= DISPLAY;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  p->mode[2] = 0;
  Door2DGrayV_Update(p);
}

static void Door2DGrayV_Mode0(Door2DGrayV* p);
static void Door2DGrayV_Mode1(Door2DGrayV* p);
static void Door2DGrayV_Mode2(Door2DGrayV* p);
static void Door2DGrayV_Mode3(Door2DGrayV* p);

static void Door2DGrayV_Update(Door2DGrayV* p) {
  static const Door2DGrayVFunc sDoor2DGrayVModes[4] = {
      Door2DGrayV_Mode0,
      Door2DGrayV_Mode1,
      Door2DGrayV_Mode2,
      Door2DGrayV_Mode3,
  };
  (sDoor2DGrayVModes[p->mode[1]])(p);
}

static void Door2DGrayV_Die(Door2DGrayV* p) {
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

// プレイヤーがドアの下端付近で触れたとき, その向きから通れるならドアを開ける
static void Door2DGrayV_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  Door2DGrayV* door = (Door2DGrayV*)body->owner;
  Player* player = (Player*)(body->opponent)->owner;
  if (player->kind == ENTITY_PLAYER) {
    if ((door->pos.y >= player->pos.y) && (door->pos.y - player->pos.y <= PIXEL(8))) {
      if (door->work[0] & 2) {
        if (FLAG(gRunProgress.progress.flags, FLAG_2)) {
          return;
        }
        if (door->pos.x > player->pos.x) {
          door->mode[1] = 1;
          door->mode[2] = 0;
        } else {
          door->mode[1] = 2;
          door->mode[2] = 0;
        }
      } else {
        if (door->pos.x > player->pos.x) {
          if (door->work[0] & 1) {
            return;
          }
          door->mode[1] = 1;
          door->mode[2] = 0;
        } else {
          if (!(door->work[0] & 1)) {
            return;
          }
          door->mode[1] = 2;
          door->mode[2] = 0;
        }
      }
      ZERO_B4(player)->isAreaChange = TRUE;
      gStageRun.vm.areaChange |= AREA_CHANGE_DOOR;
      door->z = player;
    }
  }
}

static void Door2DGrayV_Mode0(Door2DGrayV* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM122_DOOR_2D_GRAY_V, 0));
      INIT_BODY(p, &sDoor2DGrayVHitboxDefs[0], 0, Door2DGrayV_OnHit);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ドアを開けて敵を消し, プレイヤーを右へ通したあと閉める
static void Door2DGrayV_Mode1(Door2DGrayV* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      p->flags2 &= ~ENTI_PHYSICS;
      SetSpriteAnimation(p, MOTION(OM122_DOOR_2D_GRAY_V, 2));
      (&p->cameraFocus)->x = p->z->pos.x + PIXEL(56);
      (&p->cameraFocus)->y = p->z->pos.y;
      gHitboxManager.sweep |= (1 << FACTION_ENEMY);
      p->work[2] = 64;
      p->mode[2]++;
      break;
    }
    case 1: {
      gHitboxManager.sweep = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      SET_FACING_2(p->z, TRUE);
      UpdateSpriteAnimation(p);
      if (p->work[2] == 28) {
        PlaySound(SE_STAGE_DOOR);
      }
      if (--p->work[2] == 0) {
        p->work[2] = 56;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->z->pos.x += PIXEL(1);
      if (p->work[2] == 28) {
        CAM->player = &p->cameraFocus;
      }
      if (--p->work[2] == 0) {
        PlaySound(SE_STAGE_DOOR_CLOSE);
        SetSpriteAnimation(p, MOTION(OM122_DOOR_2D_GRAY_V, 3));
        p->work[2] = 32;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        if (Collision_GetAttrAtTilesOnly(p->z->pos.x, p->z->pos.y)) {
          p->z->pos.y = Collision_FindFloorYTilesOnly(p->z->pos.x, p->z->pos.y);
        }
        gStageRun.vm.areaChange &= ~AREA_CHANGE_DOOR;
        CAM->player = &p->z->pos;
        ZERO_B4(p->z)->isAreaChange = FALSE;
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

// ドアを開けて敵を消し, プレイヤーを左へ通したあと閉める
static void Door2DGrayV_Mode2(Door2DGrayV* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      p->flags2 &= ~ENTI_PHYSICS;
      SetSpriteAnimation(p, MOTION(OM122_DOOR_2D_GRAY_V, 2));
      (&p->cameraFocus)->x = p->z->pos.x - PIXEL(56);
      (&p->cameraFocus)->y = p->z->pos.y;
      gHitboxManager.sweep |= (1 << FACTION_ENEMY);
      p->work[2] = 64;
      p->mode[2]++;
      break;
    }
    case 1: {
      gHitboxManager.sweep = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      SET_FACING_2(p->z, FALSE);
      UpdateSpriteAnimation(p);
      if (p->work[2] == 28) {
        PlaySound(SE_STAGE_DOOR);
      }
      if (--p->work[2] == 0) {
        p->work[2] = 56;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->z->pos.x -= PIXEL(1);
      if (p->work[2] == 28) {
        CAM->player = &p->cameraFocus;
      }
      if (--p->work[2] == 0) {
        PlaySound(SE_STAGE_DOOR_CLOSE);
        SetSpriteAnimation(p, MOTION(OM122_DOOR_2D_GRAY_V, 3));
        p->work[2] = 32;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        if (Collision_GetAttrAtTilesOnly(p->z->pos.x, p->z->pos.y)) {
          p->z->pos.y = Collision_FindFloorYTilesOnly(p->z->pos.x, p->z->pos.y);
        }
        gStageRun.vm.areaChange &= ~AREA_CHANGE_DOOR;
        CAM->player = &p->z->pos;
        ZERO_B4(p->z)->isAreaChange = FALSE;
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static void Door2DGrayV_Mode3(Door2DGrayV* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM122_DOOR_2D_GRAY_V, 0));
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if ((p->work[0] & 2) && !FLAG(gRunProgress.progress.flags, FLAG_2)) {
        p->mode[1] = 0;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static const HitboxDef sDoor2DGrayVHitboxDefs[2] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 255,
           attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(32), PIXEL(34), PIXEL(66)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           damage : 255,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
};
