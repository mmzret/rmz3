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

// 2Dドア(青色)

typedef struct Door2DBlue {
  HITBOX_ENTITY_HDR;     // 0x00
  Player* z;             // 0xB4, ドアを通っているプレイヤー
  u8 unk_b8[4];          // 0xB8
  Coords32 cameraFocus;  // 0xBC, ドアを通る間にカメラが追う座標
} Door2DBlue;            // 196 bytes
static_assert(sizeof(Door2DBlue) == sizeof(Solid));

typedef void (*Door2DBlueFunc)(Door2DBlue*);

static const HitboxDef sDoor2DBlueHitboxDefs[2];

static void Door2DBlue_Init(Door2DBlue* p);
static void Door2DBlue_Update(Door2DBlue* p);
static void Door2DBlue_Die(Door2DBlue* p);

const SolidRoutine gDoor2DBlueRoutine = {
    [ENTITY_INIT] = (void*)Door2DBlue_Init,
    [ENTITY_UPDATE] = (void*)Door2DBlue_Update,
    [ENTITY_DIE] = (void*)Door2DBlue_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 残差は gObjectTilenums のアドレスの読み込みが Ocean 判定の分岐より前に来る1命令のみ
// 試済: 両分岐に LOAD を書く (悪化), 配列を定数アドレス化, マクロを do-while 化, -fno-gcse/-fno-cse-follow-jumps/-fno-cse-skip-blocks (いずれも変化なし)
// 番地の ldr は分岐の直前 (ands と cmp の間) に入り, 合流後の LoadGraphic まで保たれる, 海なら LOAD_OBJECT_GRAPHIC_EX でパレット 10 を渡し, そうでなければ LOAD_OBJECT_GRAPHIC と書くと 162 命令に悪化
NON_MATCH static void Door2DBlue_Init(Door2DBlue* p) {
#ifdef NONMATCHING_C
  EnableSpriteAnimation_Normal(p);
  if (p->work[1] == 0) {
    // Otherside
    Door2DBlue* q = AllocEntityLast(gSolidHeaderPtr);
    if (q == NULL) {
      return;
    }
    p->pos.x += PIXEL(8);
    p->pos.y += PIXEL(9);
    INIT_SOLID_ROUTINE(q, SOLID_DOOR_2D_BLUE);
    q->work[1] = 1;
    q->owner = (void*)p;
    q->pos.x = p->pos.x - PIXEL(1);
    q->pos.y = p->pos.y;
    if ((gWorld.map.id & 0x7F) == ST_OCEAN) gObjectPalIDs[OM018_DOOR_2D_BLUE] = 10;
    LOAD_OBJECT_GRAPHIC(OM018_DOOR_2D_BLUE);
  } else {
    SetSpriteAnimation(p, MOTION(OM018_DOOR_2D_BLUE, 0));
    SET_FACING(p, TRUE);
  }

  p->spr.oam.priority = 1;
  p->flags |= DISPLAY;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0;
  Door2DBlue_Update(p);
#else
  INCFUNC("asm/func/Door2DBlue_Init.inc");
#endif
}

static void Door2DBlue_Mode0(Door2DBlue* p);
static void Door2DBlue_Mode1(Door2DBlue* p);
static void Door2DBlue_Mode2(Door2DBlue* p);
static void Door2DBlue_Mode3(Door2DBlue* p);

static void Door2DBlue_Update(Door2DBlue* p) {
  static const Door2DBlueFunc sDoor2DBlueModes[4] = {
      Door2DBlue_Mode0,
      Door2DBlue_Mode1,
      Door2DBlue_Mode2,
      Door2DBlue_Mode3,
  };

  if (p->work[1] != 0) {
    Entity* mainDoor = p->owner;  // 自分は左右反転した片割れで, 本体のドアを指す
    if (mainDoor->mode[0] >= 2) {
      SET_SOLID_ROUTINE(p, ENTITY_DIE);
      Door2DBlue_Die(p);
    } else {
      p->spr.sprites = (mainDoor->spr).sprites;
      p->spr.spriteIdx = (mainDoor->spr).spriteIdx;
    }
    return;
  }
  (sDoor2DBlueModes[p->mode[1]])(p);
}

static void Door2DBlue_Die(Door2DBlue* p) {
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

// プレイヤーがドアの下端付近で触れたとき, その向きから通れるならドアを開ける
static void Door2DBlue_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  Door2DBlue* door = (Door2DBlue*)body->owner;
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

static void Door2DBlue_Mode0(Door2DBlue* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM018_DOOR_2D_BLUE, 0));
      INIT_BODY(p, &sDoor2DBlueHitboxDefs[0], 0, Door2DBlue_OnHit);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ドアを開け, プレイヤーを右へ歩かせて通したあと閉める
static void Door2DBlue_Mode1(Door2DBlue* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      p->flags2 &= ~ENTI_PHYSICS;
      SetSpriteAnimation(p, MOTION(OM018_DOOR_2D_BLUE, 2));
      PlaySound(SE_DOOR_2D_OPEN);
      (&p->cameraFocus)->x = p->z->pos.x + PIXEL(56);
      (&p->cameraFocus)->y = p->z->pos.y;
      p->work[2] = 64;
      p->mode[2]++;
      break;
    }
    case 1: {
      if (!(p->work[0] & 2)) {
        gHitboxManager.sweep = 0;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      SET_FACING_2(p->z, TRUE);
      UpdateSpriteAnimation(p);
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
        PlaySound(SE_DOOR_2D_CLOSE);
        SetSpriteAnimation(p, MOTION(OM018_DOOR_2D_BLUE, 3));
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

// ドアを開け, プレイヤーを左へ歩かせて通したあと閉める
static void Door2DBlue_Mode2(Door2DBlue* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      p->flags2 &= ~ENTI_PHYSICS;
      SetSpriteAnimation(p, MOTION(OM018_DOOR_2D_BLUE, 2));
      PlaySound(SE_DOOR_2D_OPEN);
      (&p->cameraFocus)->x = p->z->pos.x - PIXEL(56);
      (&p->cameraFocus)->y = p->z->pos.y;
      p->work[2] = 64;
      p->mode[2]++;
      break;
    }
    case 1: {
      if (!(p->work[0] & 2)) {
        gHitboxManager.sweep = 0;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      SET_FACING_2(p->z, FALSE);
      UpdateSpriteAnimation(p);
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
        PlaySound(SE_DOOR_2D_CLOSE);
        SetSpriteAnimation(p, MOTION(OM018_DOOR_2D_BLUE, 3));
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

static void Door2DBlue_Mode3(Door2DBlue* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM018_DOOR_2D_BLUE, 0));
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

static const HitboxDef sDoor2DBlueHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-32), PIXEL(34), PIXEL(66)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 255,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
     },
};
