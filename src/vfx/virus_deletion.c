#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "stagerun.h"
#include "vfx.h"

// MMBN4 のウイルスが倒されたときの消滅演出 (Swordy_Die, Puffy_Die, Beetank_Die)

static void VirusDeletion_Init(VFX*);
static void VirusDeletion_Update(VFX*);
static void VirusDeletion_Die(VFX*);

const VFXRoutine gVirusDeletionRoutine = {
    [ENTITY_INIT] = (void*)VirusDeletion_Init,
    [ENTITY_UPDATE] = (void*)VirusDeletion_Update,
    [ENTITY_DIE] = (void*)VirusDeletion_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

VFX* CreateVirusDeletion(Coords32* c, bool8 xflip) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_VIRUS_DELETION);
    p->work[0] = xflip, p->work[1] = 0;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

static void VirusDeletion_Init(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }
  VELOCITY(p)->y = 0;
  p->work[2] = 0xFF;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  VirusDeletion_Update(p);
}

static void VirusDeletion_Play(VFX*);

static void VirusDeletion_Update(VFX* p) {
  static const VFXFunc sVirusDeletionModes[1] = {
      VirusDeletion_Play,
  };
  if (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED) || gStageRun.vm.actors[1].entity != NULL) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sVirusDeletionModes[p->mode[1]])(p);
}

static void VirusDeletion_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 黒い円を 20 フレーム点滅させてから, 音を鳴らして砕け散るアニメを流して消える
static void VirusDeletion_Play(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM061_VIRUS_DELETION, 0));
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2]-- & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM061_VIRUS_DELETION, 1));
      PlaySound(SE_VIRUS_DELETION);
      p->flags |= DISPLAY;
      p->mode[2]++;
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}
