#include "blend.h"
#include "camera.h"
#include "entity.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "progress.h"
#include "quake.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vm.h"
#include "world.h"

// ミッション選択のボスの顔アイコンと選択枠, 司令室の世界地図上のミッションの場所の点
// work[0], 種類
enum {
  KIND_NONE = 0,           // すぐに Die に移る, 呼び出し元はない
  KIND_BOSS_MUGSHOT,       // ミッション選択時のボス顔, work[1] はミッションの番号
  KIND_CURSOR,             // ミッション選択の選択枠
  KIND_MAP_POINT,          // レジスタンスベース司令室の世界地図上の黄色い点
  KIND_MAP_POINT_SPAWNER,  // 選べるミッションの KIND_MAP_POINT を作る, 司令室に置かれる
};

static const Coords32 sMissionLocation[];
static const u8 sMissionStageIDs[];

static void MissionSelect_Init(VFX*);
static void MissionSelect_Update(VFX*);
static void MissionSelect_Die(VFX*);

const VFXRoutine gMissionSelectRoutine = {
    [ENTITY_INIT] = (void*)MissionSelect_Init,
    [ENTITY_UPDATE] = (void*)MissionSelect_Update,
    [ENTITY_DIE] = (void*)MissionSelect_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// ミッション選択の選択枠と, いま選べるミッションのボスの顔アイコンを作り, 選択枠を返す (cursor は選んでいるミッションの番号)
VFX* CreateMissionSelect(s16* cursor) {
  VFX* frame;
  s16 i, first, count;
  LOAD_OBJECT_GRAPHIC(OM204_MISSION_SELECT);
  LOAD_OBJECT_GRAPHIC(OM207_MISSION_DONE_MUGSHOT);
  frame = AllocEntityLast(gVFXHeaderPtr);
  if (frame != NULL) {
    INIT_VFX_ROUTINE(frame, VFX_MISSION_SELECT);
    frame->work[0] = KIND_CURSOR;
    frame->owner = (Entity*)cursor;
  }
  if (!FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    count = 4, first = 0;
    LOAD_OBJECT_GRAPHIC(OM205_MISSION_MUGSHOT);
  } else if (!FLAG(gRunProgress.progress.flags, FLAG_MID3_DONE)) {
    count = 3, first = 4;
    LOAD_OBJECT_GRAPHIC(OM206_MISSION_MUGSHOT);
  } else if (!FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    count = 1, first = 7;
    LOAD_OBJECT_GRAPHIC(OM206_MISSION_MUGSHOT);
  } else {
    count = 4, first = 8;
    LOAD_OBJECT_GRAPHIC(OM208_MISSION_MUGSHOT);
  }
  for (i = first; i < first + count; i++) {
    VFX* q = AllocEntityLast(gVFXHeaderPtr);
    if (q != NULL) {
      INIT_VFX_ROUTINE(q, VFX_MISSION_SELECT);
      q->work[0] = KIND_BOSS_MUGSHOT, q->work[1] = i;
      q->owner = (Entity*)frame;
    }
  }
  return frame;
}

void CloseMissionSelect(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_DIE); }

static void MissionSelect_InitCommon(VFX*);
static void MissionSelect_InitMapPointSpawner(VFX*);

static void MissionSelect_Init(VFX* p) {
  static const VFXFunc sMissionSelectInitializers[] = {
      MissionSelect_InitCommon,
      MissionSelect_InitCommon,
      MissionSelect_InitCommon,
      MissionSelect_InitCommon,
      MissionSelect_InitMapPointSpawner,
  };
  (sMissionSelectInitializers[p->work[0]])(p);
}

static void MissionSelect_None(VFX*);
static void MissionSelect_BossMugshot(VFX*);
static void MissionSelect_Cursor(VFX*);
static void MissionSelect_MapPoint(VFX*);
static void MissionSelect_MapPointSpawner(VFX*);

void MissionSelect_Update(VFX* p) {
  static const VFXFunc sMissionSelectUpdates[] = {
      MissionSelect_None,
      MissionSelect_BossMugshot,
      MissionSelect_Cursor,
      MissionSelect_MapPoint,
      MissionSelect_MapPointSpawner,
  };
  (sMissionSelectUpdates[p->work[0]])(p);
}

static void MissionSelect_DieCommon(VFX*);
static void MissionSelect_CursorDie(VFX*);

static void MissionSelect_Die(VFX* p) {
  static const VFXFunc sMissionSelectDeinitializers[] = {
      MissionSelect_DieCommon,
      MissionSelect_DieCommon,
      MissionSelect_CursorDie,
      MissionSelect_DieCommon,
      MissionSelect_DieCommon,
  };
  (sMissionSelectDeinitializers[p->work[0]])(p);
}

static void MissionSelect_InitCommon(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  MissionSelect_Update(p);
}

static void MissionSelect_None(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_DIE);
  MissionSelect_Die(p);
}

static void MissionSelect_DieCommon(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// ミッション選択のボスの顔アイコン, 地図上の点から自分の枠へ飛んでいき, 閉じるときは縮んで消える, クリア済みのミッションは裏返しながら揺らす
// 残差 23 hunk, 原典は x を (場所 * t / 32 - PIXEL(120)) + カメラ + 枠の位置 * (32 - t) / 32 の順に足し, 枠の位置の掛け算も畳まない, 今の書き方では定数が式の後ろへ寄せられる
// 試済: PIXEL(n * 60 + 30) の形, n * PIXEL(60) + PIXEL(30) の形, 未: 補間を一時変数やマクロに分ける形 (MissionSelect_MapPoint と同じ足し順の問題)
NON_MATCH static void MissionSelect_BossMugshot(VFX* p) {
#ifdef NONMATCHING_C
  switch (p->mode[1]) {
    case 0: {
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      EnableSpriteAnimation_Affine2(p);
      (p->spr).oam.objMode = ST_OAM_OBJ_BLEND;
      (p->spr).oam.priority = 0;
      p->renderPrio = 1;
      if (gClearedMissions & (1 << sMissionStageIDs[p->work[1]])) {
        VELOCITY(p)->x = MOTION(OM207_MISSION_DONE_MUGSHOT, 0);
        SetSpriteAnimation(p, VELOCITY(p)->x);
      } else if (p->work[1] <= 3) {
        p->palID = p->work[1];
        VELOCITY(p)->x = MOTION(OM205_MISSION_MUGSHOT, 0) + p->work[1];
        SetSpriteAnimation(p, VELOCITY(p)->x);
      } else if (p->work[1] <= 7) {
        p->palID = p->work[1] - 4;
        VELOCITY(p)->x = MOTION(OM206_MISSION_MUGSHOT, 0) + p->work[1] - 4;
        SetSpriteAnimation(p, VELOCITY(p)->x);
      } else {
        p->palID = p->work[1] - 8;
        VELOCITY(p)->x = MOTION(OM208_MISSION_MUGSHOT, 0) + p->work[1] - 8;
        SetSpriteAnimation(p, VELOCITY(p)->x);
      }
      p->work[2] = 31;
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[1] <= 3) {
        p->pos.x = CAM->pos.x + sMissionLocation[p->work[1]].x * p->work[2] / 32 - PIXEL(DISPLAY_WIDTH / 2) + (p->work[1] * PIXEL(60) + PIXEL(30)) * (32 - p->work[2]) / 32;
      } else if (p->work[1] <= 6) {
        p->pos.x = CAM->pos.x + sMissionLocation[p->work[1]].x * p->work[2] / 32 - PIXEL(DISPLAY_WIDTH / 2) + ((p->work[1] - 4) * PIXEL(60) + PIXEL(60)) * (32 - p->work[2]) / 32;
      } else if (p->work[1] == 7) {
        p->pos.x = CAM->pos.x + sMissionLocation[p->work[1]].x * p->work[2] / 32 - PIXEL(DISPLAY_WIDTH / 2) + PIXEL(120) * (32 - p->work[2]) / 32;
      } else {
        p->pos.x = CAM->pos.x + sMissionLocation[p->work[1]].x * p->work[2] / 32 - PIXEL(DISPLAY_WIDTH / 2) + ((p->work[1] - 8) * PIXEL(60) + PIXEL(30)) * (32 - p->work[2]) / 32;
      }
      p->pos.y = CAM->pos.y + sMissionLocation[p->work[1]].y * p->work[2] / 32 - PIXEL(DISPLAY_HEIGHT / 2) + PIXEL(40) * (32 - p->work[2]) / 32;
      (p->spr).mag.x = (32 - p->work[2]) * 8;
      (p->spr).mag.y = (32 - p->work[2]) * 8;
      if (p->work[2] != 0) {
        p->work[2]--;
      } else {
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      EnableSpriteAnimation_Normal(p);
      (p->spr).oam.priority = 0;
      SetSpriteAnimation(p, VELOCITY(p)->x);
      if (gClearedMissions & (1 << sMissionStageIDs[p->work[1]])) {
        (p->spr).c = UNK_COORD(p);
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (((VFX*)p->owner)->mode[0] > ENTITY_UPDATE) {
        p->work[2] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      EnableSpriteAnimation_Affine2(p);
      (p->spr).oam.objMode = ST_OAM_OBJ_BLEND;
      (p->spr).oam.priority = 0;
      SetSpriteAnimation(p, VELOCITY(p)->x);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      p->work[2]++;
      (p->spr).mag.y = Q8(1) - SIN(p->work[2] * 4);
      if (p->work[2] > 8) (p->spr).mag.x = Q8(1) - SIN((p->work[2] - 8) * 8);
      if (p->work[2] == 16) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
  if (gClearedMissions & (1 << sMissionStageIDs[p->work[1]])) {
    p->work[3]++;
    SET_FACING(p, (p->work[3] >> 2) & 1);
    SET_YFLIP(p, (p->work[3] >> 3) & 1);
    UNK_COORD(p)->x = p->pos.x - PIXEL((p->work[3] >> 2) & 1);
    UNK_COORD(p)->y = p->pos.y - PIXEL((p->work[3] >> 3) & 1);
  }
#else
  INCFUNC("asm/func/MissionSelect_BossMugshot.inc");
#endif
}

// 選んでいるミッションの顔アイコンに選択枠を重ね, 出るときは半透明で浮かび上がらせる
static void MissionSelect_Cursor(VFX* p) {
  s16* cursor = (s16*)p->owner;
  if (*cursor <= 3) {
    p->pos.x = CAM->pos.x + PIXEL(*cursor * 60 - 90);
  } else if (*cursor <= 6) {
    p->pos.x = CAM->pos.x + PIXEL((*cursor - 4) * 60 - 60);
  } else if (*cursor == 7) {
    p->pos.x = CAM->pos.x;
  } else {
    p->pos.x = CAM->pos.x + PIXEL((*cursor - 8) * 60 - 90);
  }
  switch (p->mode[1]) {
    case 0: {
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      EnableSpriteAnimation_Normal(p);
      (p->spr).oam.objMode = ST_OAM_OBJ_BLEND;
      (p->spr).oam.priority = 0;
      p->renderPrio = 0;
      SetSpriteAnimation(p, MOTION(OM204_MISSION_SELECT, 1));
      p->pos.y = CAM->pos.y - PIXEL(40);
      gWorld.state[1] = 1;
      p->work[2] = 32;
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      gBlendRegBuffer.bldalpha = (((32 - p->work[2]) >> 1) & 0x1F) | ((p->work[2] >> 1) << 8);
      if (p->work[2] != 0) {
        p->work[2]--;
      } else {
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void MissionSelect_CursorDie(VFX* p) {
  switch (p->mode[1]) {
    case 0: {
      p->work[2] = 0x10;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      gBlendRegBuffer.bldalpha = (p->work[2] & 0x1F) | ((0x10 - p->work[2]) << 8);
      if (p->work[2] != 0) {
        p->work[2]--;
      } else {
        gWorld.state[1] = 0;
        p->flags &= ~DISPLAY;
        SET_VFX_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}

// 司令室の世界地図に, ミッションの場所の点を明滅させながら出す, ミッション選択の間は隠す
static void MissionSelect_MapPoint(VFX* p) {
  u16 alpha = 16;
  u16 mag = Q8(1);
  switch (p->mode[1]) {
    case 0: {
      Camera* cam;
      s32 dx, dy;
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      EnableSpriteAnimation_Affine(p);
      (p->spr).oam.objMode = ST_OAM_OBJ_BLEND;
      p->renderPrio = 30;
      SetSpriteAnimation(p, MOTION(OM204_MISSION_SELECT, 0));
      cam = CAM;
      dx = sMissionLocation[p->work[1]].x - PIXEL(DISPLAY_WIDTH / 2);
      p->pos.x = cam->pos.x + dx;
      dy = sMissionLocation[p->work[1]].y - PIXEL(DISPLAY_HEIGHT / 2);
      p->pos.y = cam->pos.y + dy;
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (gWorld.state[1] == 0) {
        p->flags |= DISPLAY;
        if (++p->work[2] == 65) p->work[2] = 0;
        if (p->work[2] > 32) alpha = 16 - ((p->work[2] - 32) >> 1);
        gBlendRegBuffer.bldalpha = (alpha & 0x1F) | (16 << 8);
        mag = Q8(2) - ((SIN(64 - p->work[2]) * 3) >> 1);
      } else {
        p->flags &= ~DISPLAY;
      }
      (p->spr).mag.x = mag;
      (p->spr).mag.y = mag;
      if (((VFX*)p->owner)->mode[0] > ENTITY_UPDATE) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 進み具合から, いま選べるミッションの場所の点を司令室の世界地図に出す
static void MissionSelect_InitMapPointSpawner(VFX* p) {
  s16 i, first, count;
  if (!FLAG(gRunProgress.progress.flags, FLAG_GOT_ROD_AND_SHIELD)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (!FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE)) {
    count = 4, first = 0;
  } else if (!FLAG(gRunProgress.progress.flags, FLAG_14)) {
    return;
  } else if (!FLAG(gRunProgress.progress.flags, FLAG_MID3_DONE)) {
    count = 3, first = 4;
  } else if (!FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE)) {
    count = 1, first = 7;
  } else if (!FLAG(gRunProgress.progress.flags, FLAG_17)) {
    return;
  } else if (FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE)) {
    return;
  } else {
    count = 4, first = 8;
  }
  for (i = first; i < first + count; i++) {
    VFX* q = AllocEntityLast(gVFXHeaderPtr);
    if (q != NULL) {
      INIT_VFX_ROUTINE(q, VFX_MISSION_SELECT);
      q->work[0] = KIND_MAP_POINT, q->work[1] = i;
      q->owner = (Entity*)p;
    }
  }
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
}

static void MissionSelect_MapPointSpawner(VFX* _) { return; }

static const Coords32 sMissionLocation[MISSION_COUNT] = {
    {PIXEL(83),  PIXEL(47)},
    {PIXEL(132), PIXEL(56)},
    {PIXEL(125), PIXEL(45)},
    {PIXEL(136), PIXEL(36)},
    {PIXEL(101), PIXEL(58)},
    {PIXEL(156), PIXEL(46)},
    {PIXEL(126), PIXEL(27)},
    {PIXEL(153), PIXEL(38)},
    {PIXEL(91),  PIXEL(33)},
    {PIXEL(107), PIXEL(28)},
    {PIXEL(109), PIXEL(49)},
    {PIXEL(153), PIXEL(38)},
};  // 0x0836F7BC

static const u8 sMissionStageIDs[MISSION_COUNT] = {
    ST_VOLCANO,
    ST_OCEAN,
    ST_REPAIR_FACTORY,
    ST_OLD_RESIDENTIAL,
    ST_TWILIGHT_DESERT,
    ST_ANATRE_FOREST,
    ST_ICE_BASE,
    ST_AREA_X2,
    ST_E_FACILITY,
    ST_SNOWY_PLAINS,
    ST_SUNKEN_LIBRARY,
    ST_GIANT_ELEVATOR,
};  // 0x0836F81C
