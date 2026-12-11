#include "game.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "sound.h"

static void CielMinigameProj_Init(Projectile* p);
static void CielMinigameProj_Update(Projectile* p);
static void CielMinigameProj_Die(Projectile* p);

const ProjectileRoutine gCielMinigameProjectileRoutine = {
    [ENTITY_INIT] = (void*)CielMinigameProj_Init,
    [ENTITY_UPDATE] = (void*)CielMinigameProj_Update,
    [ENTITY_DIE] = (void*)CielMinigameProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080B221C
Projectile* CreateCielMinigameProj(void* g, u8 kind1, u8 kind2) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_46);
    p->owner = g;
    p->work[0] = kind1, p->work[1] = kind2;
  }
  return p;
}

// 0x080B2270
Projectile* CreateCielMinigameProjChild(void* g, Entity* q, u8 kind1, u8 kind2) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_46);
    p->owner = g;
    p->link = q;
    p->work[0] = kind1, p->work[1] = kind2;
  }
  return p;
}

Entity* CreateCielMinigameJewel(Entity*, u8, u8);
void CreateCielBonus(Entity*, Coords32*, u8, u8);

static void CielMinigameProj_InitKind0(Projectile* p);
static void CielMinigameProj_InitKind1(Projectile* p);
static void CielMinigameProj_InitKind2(Projectile* p);

static void CielMinigameProj_Init(Projectile* p) {
  static const ProjectileFunc sCielMinigameProjInits[3] = {
      CielMinigameProj_InitKind0,
      CielMinigameProj_InitKind1,
      CielMinigameProj_InitKind2,
  };  // 0x0836D8B0
  (sCielMinigameProjInits[p->work[0]])(p);
}

static void CielMinigameProj_UpdateKind0(Projectile* p);
static void CielMinigameProj_UpdateKind1(Projectile* p);
static void CielMinigameProj_UpdateKind2(Projectile* p);

static void CielMinigameProj_Update(Projectile* p) {
  static const ProjectileFunc sCielMinigameProjUpdates[3] = {
      CielMinigameProj_UpdateKind0,
      CielMinigameProj_UpdateKind1,
      CielMinigameProj_UpdateKind2,
  };  // 0x0836D8BC
  (sCielMinigameProjUpdates[p->work[0]])(p);
}

static void CielMinigameProj_DieKind0(Projectile* p);
static void CielMinigameProj_DieKind1(Projectile* p);
static void CielMinigameProj_DieKind2(Projectile* p);

static void CielMinigameProj_Die(Projectile* p) {
  static const ProjectileFunc sCielMinigameProjDies[3] = {
      CielMinigameProj_DieKind0,
      CielMinigameProj_DieKind1,
      CielMinigameProj_DieKind2,
  };  // 0x0836D8C8
  (sCielMinigameProjDies[p->work[0]])(p);
}

static void CielMinigameProj_InitKind0(Projectile* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM234_UNK, 0));
  UpdateSpriteAnimation(p);
  SET_FACING(p, FALSE);
  p->pos.x = PIXEL((p->work[1] * 32) + 24);
  p->pos.y = PIXEL(0);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  CielMinigameProj_Update(p);
}

static void CielMinigameProj_InitKind1(Projectile* p) {
  GameState* g = (GameState*)p->owner;
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM233_UNK, 2));
  UpdateSpriteAnimation(p);
  ForceEntityPalette(p, p->work[1] + 5);
  SET_FACING(p, FALSE);
  p->pos.x = PIXEL((p->work[1] * 32) + 8);
  p->pos.y = PIXEL(120);
  p->work[2] = (g->scene).mg.ciel.boxJewels[p->work[1]];
  p->link = (Entity*)CreateCielMinigameProjChild(g, (Entity*)p, 2, p->work[1]);
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  CielMinigameProj_Update(p);
}

static void CielMinigameProj_InitKind2(Projectile* p) {
  GameState* g = (GameState*)p->owner;
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM233_UNK, 5));
  UpdateSpriteAnimation(p);
  ForceEntityPalette(p, p->work[1] + 5);
  p->renderPrio = 9;
  SET_FACING(p, FALSE);
  p->pos.x = PIXEL((p->work[1] * 32) + 8);
  p->pos.y = PIXEL(120);
  p->work[2] = (g->scene).mg.ciel.boxJewels[p->work[1]];
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  CielMinigameProj_Update(p);
}

// 列の上で待ち, 列に値が入ったら敵を出し, 敵が下りていくのを見届けてから列を空きに戻す
static void CielMinigameProj_UpdateKind0(Projectile* p) {
  GameState* g = (GameState*)p->owner;
  switch (p->mode[1]) {
    case 0: {
      if ((g->scene).mg.ciel.dropJewels[p->work[1]] != 0xFF) {
        p->link = CreateCielMinigameJewel((Entity*)g, p->work[1], (g->scene).mg.ciel.dropJewels[p->work[1]]);
        if (p->link != NULL) {
          (g->scene).mg.ciel.jewelSpawned = TRUE;
          p->mode[1]++;
        }
      }
      break;
    }
    case 1: {
      if (p->link->mode[1] >= 2) {
        SetSpriteAnimation(p, MOTION(OM234_UNK, 1));
        PlaySound(SE_UNK_139);
        p->mode[1]++;
      }
      FALLTHROUGH;
    }
    case 2: {
      if ((p->link->pos).y > PIXEL(16)) {
        SetSpriteAnimation(p, MOTION(OM234_UNK, 2));
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      if (IsSpriteAnimEnd(p)) {
        (g->scene).mg.ciel.dropJewels[p->work[1]] = 0xFF;
        p->mode[1] = 0;
      }
      break;
    }
  }
  UpdateSpriteAnimation(p);
}

// 列の下の箱, 列の値に追いつくまで 1 つずつ数えるアニメを流し, 4 つたまると列の値を 4 減らす
static void CielMinigameProj_UpdateKind1(Projectile* p) {
  GameState* g = (GameState*)p->owner;
  UpdateSpriteAnimation(p);
  if ((&(g->scene).mg.ciel)->phase > 3) {
    return;
  }
  switch (p->mode[1]) {
    case 0: {
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM233_UNK, 3));
        UpdateSpriteAnimation(p);
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      if (p->work[2] < (g->scene).mg.ciel.boxJewels[p->work[1]]) {
        SetSpriteAnimation(p, MOTION(OM233_UNK, 4));
        UpdateSpriteAnimation(p);
        PlaySound(SE_UNK_13a);
        p->work[2]++;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM233_UNK, 2));
        UpdateSpriteAnimation(p);
        p->mode[1] = 0;
        if (p->work[2] == 4) {
          (g->scene).mg.ciel.boxJewels[p->work[1]] -= 4;
          p->work[2] = 0;
        }
      }
      break;
    }
  }
}

// 箱の中身, 1 つずつ増えるアニメを流し, 4 つたまると演出を出してから空に戻る
static void CielMinigameProj_UpdateKind2(Projectile* p) {
  GameState* g = (GameState*)p->owner;
  UpdateSpriteAnimation(p);
  switch (p->mode[1]) {
    case 0: {
      if (((&(g->scene).mg.ciel)->phase <= 3) && (p->work[2] < (g->scene).mg.ciel.boxJewels[p->work[1]])) {
        SetSpriteAnimation(p, ((p->spriteID << 8) | p->motion.id) + 1);
        p->work[2]++;
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      if (p->work[2] == 4) {
        if (IsSpriteAnimEnd(p)) {
          if ((&(g->scene).mg.ciel)->phase <= 3) {
            CreateCielBonus((Entity*)g, &p->pos, 0, p->work[1]);
          }
          p->work[3] = 30;
          p->mode[1]++;
        }
      } else if ((p->motion).cmdIdx > 1) {
        p->mode[1] = 0;
      }
      break;
    }
    case 2: {
      if (--p->work[3] == 0xFF) {
        SetSpriteAnimation(p, MOTION(OM233_UNK, 10));
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM233_UNK, 5));
        UpdateSpriteAnimation(p);
        p->mode[1] = 0;
        p->work[2] = 0;
      }
      break;
    }
  }
}

static void CielMinigameProj_DieKind0(Projectile* p) { SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT); }

static void CielMinigameProj_DieKind1(Projectile* p) { SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT); }

static void CielMinigameProj_DieKind2(Projectile* p) { SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT); }
