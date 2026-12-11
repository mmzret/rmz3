#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "solid.h"
#include "stage/sunken_library.h"
#include "stagerun.h"
#include "system_data.h"
#include "vm.h"
#include "world_collision.h"

// Z軸方向にある上ボタンで入れるドア
// 水没した図書館のデータの落ちてる部屋のドアの一部分(スプライト部分)
typedef struct Door3D {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* z;          // 0xB4
  union {
    Coords32* ptr;   // ワープの行き先
  } dest;            // 0xB8, 原典でも共用体だったと見られる (読むたびにメモリから読み直されるため)
  bool8 allowXFlip;  // 0xBC, 左右反転が許されているか
  u16 msgID;         // 0xBE
  u8 unk_c0;         // 0xC0
  u8 unk_c1;         // 0xC1
  u16 unk_c2;        // 0xC2
} Door3D;            // 196 bytes
static_assert(sizeof(Door3D) == sizeof(Solid));

typedef void (*Door3DFunc)(Door3D*);

// ドアの種類 (work[0]), sDoor3DMotions の添字, 偶数は閉まる音が SE_UNK_111, 奇数は SE_RBASE_DOOR_CLOSE
enum Door3DKind {
  DOOR_OLD_RESIDENTIAL,   // 旧住宅地のドア (CM192_OLA_DOOR)
  DOOR_RBASE,             // レジスタンスベースのドア (CM193_BASE_DOOR)
  DOOR_SUNKEN_LIB,        // 水没した図書館のドア (CM195_UNK), 出た先は SunkenLibrary_GetReturnCoord で決める
  DOOR_RBASE_ANDREW_1UP,  // ベースのドア, 改造カード MOD_ANDREW_1UP が有効なときだけ出る
  DOOR_3D_4,              // CM195_UNK のドア
  DOOR_RBASE_5,           // ベースのドア, ミサイル工場をクリアしてから後半の 4 つのミッションを終えるまでは出ない
};

// ドアの動き (mode[1]), Door3D_Update の関数表の添字
enum Door3DMode {
  DOOR_3D_ENTER,  // ゼロが前で上を押すのを待ち, ドアを開けて行き先へ移す
  DOOR_3D_CLOSE,  // 開いたドアを閉める
  DOOR_3D_WARP,   // ゼロが入ったら画面を暗くして行き先へ移す (work[1] が 0 でない当たり判定だけの片割れ)
};

void GetMetatileOriginOffset(s32 x, s32 y, Coords32* c);
Coords32* GetWarpDestination1(Coords32* c);
Coords32* GetWarpDestination2(Coords32* c);

static const HitboxDef sDoor3DHitboxDefs[6];
static const MotionID sDoor3DMotions[6][4];

static void Door3D_OnHit(HitboxBody*, Coords32*, Coords32*);

static void Door3D_Init(Door3D*);
static void Door3D_Update(Door3D*);
static void Door3D_Die(Door3D*);

const SolidRoutine gDoor3DRoutine = {
    [ENTITY_INIT] = (void*)Door3D_Init,
    [ENTITY_UPDATE] = (void*)Door3D_Update,
    [ENTITY_DIE] = (void*)Door3D_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

#define ALL_DISKS_UNLOCKED(disks) (IS_DISK_UNLOCKED(disks, DISK_ID(DISK_FILE_D)) && IS_DISK_UNLOCKED(disks, DISK_ID(DISK_FILE_K)) && IS_DISK_UNLOCKED(disks, DISK_ID(DISK_FILE_J)) && IS_DISK_UNLOCKED(disks, DISK_ID(DISK_FILE_L)))

// 種類と進み具合でドアを出すかを決める, 本体はメタタイルに合わせて置き, ゼロが近くにいれば閉まるところから始める
static void Door3D_Init(Door3D* p) {
  if (p->work[1] != 0) {
    if (p->work[0] == DOOR_SUNKEN_LIB && ALL_DISKS_UNLOCKED(gStageDiskManager.disk)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sDoor3DHitboxDefs[2], 0, Door3D_OnHit);
    p->z = NULL;
    p->pos.y += PIXEL(8);
    SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = DOOR_3D_WARP;
    p->mode[2] = p->mode[3] = 0;
    Door3D_Update(p);
    return;
  }
  if (p->work[0] == DOOR_RBASE_ANDREW_1UP && !FLAG(gSystemSaveData.flags, MOD_ANDREW_1UP)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->work[0] == DOOR_RBASE_5 && FLAG(gRunProgress.progress.flags, FLAG_MISSILE_DONE) && !FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  {
    Coords32 c;
    EnableSpriteAnimation_Normal(p);
    SetSpriteTableChara(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    INIT_BODY(p, sDoor3DHitboxDefs, 0, NULL);
    GetMetatileOriginOffset(p->pos.x, p->pos.y, &c);
    p->pos.x += PIXEL(8);
    p->pos.y += PIXEL(16) - 1 + c.y;
    SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
    if (((pZero2->pos.x - p->pos.x >= -PIXEL(32)) && (pZero2->pos.x - p->pos.x <= PIXEL(32))) && ((pZero2->pos.y - p->pos.y >= -PIXEL(32)) && (pZero2->pos.y - p->pos.y <= PIXEL(32)))) {
      p->mode[1] = DOOR_3D_CLOSE;
      p->mode[2] = p->mode[3] = 0;
    } else {
      p->mode[1] = DOOR_3D_ENTER;
      p->mode[2] = p->mode[3] = 0;
    }
    Door3D_Update(p);
  }
}

static void Door3D_Enter(Door3D*);
static void Door3D_Close(Door3D*);
static void Door3D_Warp(Door3D*);

static void Door3D_Update(Door3D* p) {
  static const Door3DFunc sDoor3DUpdates[] = {
      Door3D_Enter,
      Door3D_Close,
      Door3D_Warp,
  };
  (sDoor3DUpdates[p->mode[1]])(p);
}

static void Door3D_Die(Door3D* p) {
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

// 0x080CD320
static void Door3D_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Door3D* door = (Door3D*)body->owner;
  Player* player = (Player*)(body->opponent)->owner;
  if (player->kind == ENTITY_PLAYER) {
    door->z = player;
    gStageRun.vm.areaChange |= AREA_CHANGE_DOOR;
    ZERO_B4(player)->isAreaChange = TRUE;
  }
}

static void Door3D_Enter(Door3D* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, sDoor3DMotions[p->work[0]][0]);
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, sDoor3DHitboxDefs);
      p->mode[2]++;
      break;
    }
    case 1: {
      if (p->mode[3] == 0) {
        if (Camera_GetDistance(CAM, &p->pos) <= PIXEL(48)) {
          p->texture = 0xFF;
          p->mode[3] = 1;
        }
      } else if (Camera_GetDistance(CAM, &p->pos) > PIXEL(48)) {
        p->mode[3] = 0;
      }
      UpdateSpriteAnimation(p);
      if (gStageRun.missionStatus & MISSION_B1) {
        Hitbox_SetDefs(&p->body, &sDoor3DHitboxDefs[4]);
        p->mode[2] = 5;
        break;
      }
      if (gIsUsingDoor3D || (gStageRun.vm.areaChange & AREA_CHANGE_DOOR)) {
        if (!(((pZero2->pos.x - p->pos.x >= -PIXEL(32)) && (pZero2->pos.x - p->pos.x <= PIXEL(32))) && ((pZero2->pos.y - p->pos.y >= -PIXEL(32)) && (pZero2->pos.y - p->pos.y <= PIXEL(32))) && ((p->body).status & BODY_STATUS_DOOR))) {
          p->mode[2] = 4;
          break;
        }
        if ((p->work[0] & 1) == 0) {
          PlaySound(SE_UNK_111);
        } else {
          PlaySound(SE_RBASE_DOOR_OPEN);
        }
        SetSpriteAnimation(p, sDoor3DMotions[p->work[0]][1]);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (!((pZero2->body).status & BODY_STATUS_DOOR)) {
          p->mode[1] = DOOR_3D_CLOSE;
          p->mode[2] = p->mode[3] = 0;
        } else {
          SetSpriteAnimation(p, sDoor3DMotions[p->work[0]][2]);
          gStageRun.vm.transition = TRANSITION_OUT;
          p->mode[2]++;
        }
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (gStageRun.vm.transition == TRANSITION_NONE) {
        gIsUsingDoor3D = FALSE;
        gStageRun.vm.transition = TRANSITION_IN;
        if (p->work[0] != DOOR_SUNKEN_LIB) {
          p->dest.ptr = GetWarpDestination1(&p->pos);
        } else {
          p->dest.ptr = SunkenLibrary_GetDoorDestination(&p->pos);
        }
        if (p->dest.ptr != NULL) {
          pZero2->pos.x = (p->dest.ptr)->x;
          pZero2->pos.y = (p->dest.ptr)->y;
          if (((p->dest.ptr)->x >> 8) % 240 < 120) {
            SET_FACING_2(pZero2, TRUE);
          } else {
            SET_FACING_2(pZero2, FALSE);
          }
          Player_ResetSatelliteElfPosition(pZero2);
          gStageRun.vm.areaChange &= ~AREA_CHANGE_DOOR;
          CAM->chaseMode = CHASE_MODE_B3;
          CAM->counter = 0;
          p->mode[2] = 0;
        }
      }
      break;
    }
    case 4: {
      if (!gIsUsingDoor3D && !(gStageRun.vm.areaChange & AREA_CHANGE_DOOR)) {
        if (((pZero2->pos.x - p->pos.x >= -PIXEL(32)) && (pZero2->pos.x - p->pos.x <= PIXEL(32))) && ((pZero2->pos.y - p->pos.y >= -PIXEL(32)) && (pZero2->pos.y - p->pos.y <= PIXEL(32)))) {
          p->mode[1] = DOOR_3D_CLOSE;
          p->mode[2] = p->mode[3] = 0;
        } else {
          p->mode[1] = DOOR_3D_ENTER;
          p->mode[2] = p->mode[3] = 0;
        }
      }
      break;
    }
    case 5: {
      if (!(gStageRun.missionStatus & MISSION_B1)) {
        Hitbox_SetDefs(&p->body, sDoor3DHitboxDefs);
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static void Door3D_Close(Door3D* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, sDoor3DMotions[p->work[0]][2]);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] == 0) {
        if ((p->work[0] & 1) == 0) {
          PlaySound(SE_UNK_111);
        } else {
          PlaySound(SE_RBASE_DOOR_CLOSE);
        }
        SetSpriteAnimation(p, sDoor3DMotions[p->work[0]][3]);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = DOOR_3D_ENTER;
        p->mode[2] = p->mode[3] = 0;
      }
    }
  }
}

static void Door3D_Warp(Door3D* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->z == NULL) {
        return;
      }
      gStageRun.vm.transition = TRANSITION_OUT;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (gStageRun.vm.transition == TRANSITION_NONE) {
        ZERO_B4(p->z)->isAreaChange = FALSE;
        gStageRun.vm.transition = TRANSITION_IN;

        if (p->work[0] != DOOR_SUNKEN_LIB) {
          p->dest.ptr = GetWarpDestination2(&p->pos);  // それ以外
        } else {
          p->dest.ptr = SunkenLibrary_GetReturnCoord(&p->pos);  // 水没した図書館
        }
        if (p->dest.ptr != NULL) {
          pZero2->pos.y = Collision_FindFloorY((p->dest.ptr)->x, (p->dest.ptr)->y);
          pZero2->pos.x = (p->dest.ptr)->x;
          Player_ResetSatelliteElfPosition(pZero2);
          gStageRun.vm.areaChange &= ~AREA_CHANGE_DOOR;

          CAM->chaseMode = CHASE_MODE_B3;
          CAM->counter = 0;
          p->z = NULL;
          p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

static const HitboxDef sDoor3DHitboxDefs[6] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_DOOR_3D,
           damage : 255,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-4), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_DOOR_3D,
           damage : 255,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 255,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-16), PIXEL(18), PIXEL(32)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           damage : 255,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
    [4] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
};

static const MotionID sDoor3DMotions[6][4] = {
    {
     MOTION(CM192_OLA_DOOR,  3),
     MOTION(CM192_OLA_DOOR,  0),
     MOTION(CM192_OLA_DOOR,  1),
     MOTION(CM192_OLA_DOOR,  2),
     },
    {
     MOTION(CM193_BASE_DOOR,                      3),
     MOTION(CM193_BASE_DOOR, 0),
     MOTION(CM193_BASE_DOOR, 1),
     MOTION(CM193_BASE_DOOR, 2),
     },
    {
     MOTION(CM195_UNK, 3),
     MOTION(CM195_UNK,                      0),
     MOTION(CM195_UNK,       1),
     MOTION(CM195_UNK,       2),
     },
    {
     MOTION(CM193_BASE_DOOR,       3),
     MOTION(CM193_BASE_DOOR,       0),
     MOTION(CM193_BASE_DOOR,                      1),
     MOTION(CM193_BASE_DOOR, 2),
     },
    {
     MOTION(CM195_UNK, 3),
     MOTION(CM195_UNK, 0),
     MOTION(CM195_UNK, 1),
     MOTION(CM195_UNK,                      2),
     },
    {
     MOTION(CM193_BASE_DOOR,       3),
     MOTION(CM193_BASE_DOOR,       0),
     MOTION(CM193_BASE_DOOR,       1),
     MOTION(CM193_BASE_DOOR,       2),
     },
};
