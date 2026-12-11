#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "player.h"
#include "solid.h"
#include "stagerun.h"
#include "vm.h"

// Gray horizontal door

typedef struct Door2DGrayH {
  HITBOX_ENTITY_HDR;     // 0x00
  Player* z;             // 0xB4, ドアを通っているプレイヤー
  u8 unk_b8[4];          // 0xB8
  Coords32 cameraFocus;  // 0xBC, ドアを通る間にカメラが追う座標
} Door2DGrayH;           // 196 bytes
static_assert(sizeof(Door2DGrayH) == sizeof(Solid));

typedef void (*Door2DGrayHFunc)(Door2DGrayH*);

static const HitboxDef sDoor2DGrayHHitboxDefs[2];

static void Door2DGrayH_Init(Door2DGrayH* p);
static void Door2DGrayH_Update(Door2DGrayH* p);
static void Door2DGrayH_Die(Door2DGrayH* p);

const SolidRoutine gDoor2DGrayHRoutine = {
    [ENTITY_INIT] = (void*)Door2DGrayH_Init,
    [ENTITY_UPDATE] = (void*)Door2DGrayH_Update,
    [ENTITY_DIE] = (void*)Door2DGrayH_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Door2DGrayH_Init(Door2DGrayH* p) {
  LOAD_OBJECT_GRAPHIC(OM120_DOOR_2D_GRAY_H);
  p->pos.x -= PIXEL(7);
  p->pos.y += PIXEL(9);
  p->spr.oam.priority = 1;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0;
  p->mode[2] = 0;
  Door2DGrayH_Update(p);
}

static void Door2DGrayH_Mode0(Door2DGrayH* p);
static void Door2DGrayH_Mode1(Door2DGrayH* p);
static void Door2DGrayH_Mode2(Door2DGrayH* p);
static void Door2DGrayH_Mode3(Door2DGrayH* p);

static void Door2DGrayH_Update(Door2DGrayH* p) {
  static const Door2DGrayHFunc sDoor2DGrayHModes[] = {
      Door2DGrayH_Mode0,
      Door2DGrayH_Mode1,
      Door2DGrayH_Mode2,
      Door2DGrayH_Mode3,
  };
  (sDoor2DGrayHModes[p->mode[1]])(p);
}

static void Door2DGrayH_Die(Door2DGrayH* p) {
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

// プレイヤーが触れたとき, その向きから通れるならドアを開ける
// プレイヤーが触れたとき, その向きから通れるならドアを開ける
static void Door2DGrayH_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  Door2DGrayH* door = (Door2DGrayH*)body->owner;
  Player* player = (Player*)(body->opponent)->owner;
  if (player->kind == ENTITY_PLAYER) {
    if (door->pos.y > player->pos.y) {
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
    ZERO_B4(player)->isAreaChange = TRUE;
    gStageRun.vm.areaChange |= AREA_CHANGE_DOOR;
    door->z = player;
  }
}

static void Door2DGrayH_Mode0(Door2DGrayH* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM120_DOOR_2D_GRAY_H, 0));
      INIT_BODY(p, &sDoor2DGrayHHitboxDefs[0], 0, Door2DGrayH_OnHit);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ドアを開けて敵を消し, プレイヤーを下へ通したあと閉める
static void Door2DGrayH_Mode1(Door2DGrayH* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      p->flags2 &= ~ENTI_PHYSICS;
      SetSpriteAnimation(p, MOTION(OM120_DOOR_2D_GRAY_H, 2));
      (&p->cameraFocus)->x = p->pos.x + PIXEL(32);
      (&p->cameraFocus)->y = p->z->pos.y + PIXEL(64);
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
      UpdateSpriteAnimation(p);
      if (p->work[2] == 28) {
        PlaySound(SE_STAGE_DOOR);
      }
      if (--p->work[2] == 0) {
        p->work[2] = 64;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      s32 dx;
      UpdateSpriteAnimation(p);
      p->z->pos.y += PIXEL(1);
      dx = (&p->cameraFocus)->x - p->z->pos.x;
      if (dx > PIXEL(1)) {
        p->z->pos.x += PIXEL(1);
      } else if (dx < -PIXEL(1)) {
        p->z->pos.x -= PIXEL(1);
      }
      if (p->work[2] == 32) {
        CAM->player = &p->cameraFocus;
      }
      if (--p->work[2] == 0) {
        PlaySound(SE_STAGE_DOOR_CLOSE);
        SetSpriteAnimation(p, MOTION(OM120_DOOR_2D_GRAY_H, 3));
        p->work[2] = 32;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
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

// ドアを開けて敵を消し, プレイヤーを上へ通したあと閉める
static void Door2DGrayH_Mode2(Door2DGrayH* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      p->flags2 &= ~ENTI_PHYSICS;
      SetSpriteAnimation(p, MOTION(OM120_DOOR_2D_GRAY_H, 2));
      (&p->cameraFocus)->x = p->pos.x + PIXEL(32);
      (&p->cameraFocus)->y = p->z->pos.y - PIXEL(64);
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
      UpdateSpriteAnimation(p);
      if (p->work[2] == 28) {
        PlaySound(SE_STAGE_DOOR);
      }
      if (--p->work[2] == 0) {
        p->work[2] = 64;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      s32 dx;
      UpdateSpriteAnimation(p);
      p->z->pos.y -= PIXEL(1);
      dx = (&p->cameraFocus)->x - p->z->pos.x;
      if (dx > PIXEL(1)) {
        p->z->pos.x += PIXEL(1);
      } else if (dx < -PIXEL(1)) {
        p->z->pos.x -= PIXEL(1);
      }
      if (p->work[2] == 32) {
        CAM->player = &p->cameraFocus;
      }
      if (--p->work[2] == 0) {
        PlaySound(SE_STAGE_DOOR_CLOSE);
        SetSpriteAnimation(p, MOTION(OM120_DOOR_2D_GRAY_H, 3));
        p->work[2] = 32;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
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

static void Door2DGrayH_Mode3(Door2DGrayH* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM120_DOOR_2D_GRAY_H, 0));
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sDoor2DGrayHHitboxDefs[2] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 0xFF,
           attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(32), PIXEL(1), PIXEL(36), PIXEL(36)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           damage : 0xFF,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
};
