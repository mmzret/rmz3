#include "enemy.h"
#include "game.h"
#include "global.h"
#include "hitbox.h"

typedef struct CielMinigameEnemy2 {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 home;      // 0xB4, もとの位置, 色が変わるときは 16 ピクセル下へずれてからここへ戻る
  u8 unk_bc[8];       // 0xBC
} CielMinigameEnemy2;
static_assert(sizeof(CielMinigameEnemy2) == sizeof(Enemy));

static void CielMinigameEnemy2_Init(CielMinigameEnemy2* p);
static void CielMinigameEnemy2_Update(CielMinigameEnemy2* p);
static void CielMinigameEnemy2_Die(CielMinigameEnemy2* p);

const EnemyRoutine gCielMinigameEnemy2Routine = {
    [ENTITY_INIT] = (void*)CielMinigameEnemy2_Init,
    [ENTITY_UPDATE] = (void*)CielMinigameEnemy2_Update,
    [ENTITY_DIE] = (void*)CielMinigameEnemy2_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateCielMinigameNextJewel(Entity* g, u8 n, u8 b) {
  CielMinigameEnemy2* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CIEL_MG_2);
    p->owner = g;
    p->work[0] = n, p->work[1] = b;
  }
  return (void*)p;
}

// 次に落ちてくるジュエルを画面の右に並べて見せる, work[0] は待ち行列の何番目か
// 残差は SET_FACING の 0 だけ, 原典は 0 を X_FLIP を落とす ands の後に r1 へ作るが, こちらはマクロのブロックの頭で r2 に作る
// 試済: SET_FACING を展開した文 (0 が d.x の 0 と共有されて r6 に上がる), bool8 の局所変数を後で作る形, d.x を if/else
NON_MATCH static void CielMinigameEnemy2_Init(CielMinigameEnemy2* p) {
#ifdef NONMATCHING_C
  GameState* g = (GameState*)p->owner;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM233_UNK, 0));
  UpdateSpriteAnimation(p);
  SET_FACING(p, FALSE);
  (p->spr).oam.priority = 3;
  p->work[2] = (g->scene).mg.ciel.nextJewels[p->work[0]];
  ForceEntityPalette(p, p->work[2] + 5);
  p->pos.x = PIXEL(216);
  p->pos.y = PIXEL(48 - p->work[0] * 16);
  if (p->work[0] == 3) {
    p->pos.x = PIXEL(232);
  }
  VELOCITY(p)->x = (p->work[0] == 0 || p->work[0] == 3) ? -PIXEL(1) : 0;
  (p->home).x = p->pos.x;
  (p->home).y = p->pos.y;
  VELOCITY(p)->y = PIXEL(1);
  CielMinigameEnemy2_Update(p);
#else
  INCFUNC("asm/func/CielMinigameEnemy2_Init.inc");
#endif
}

static void CielMinigameEnemy2_Update(CielMinigameEnemy2* p) {
  GameState* g = (GameState*)p->owner;

  switch (p->mode[1]) {
    case 0: {
      if ((g->scene).mg.ciel.minFreeEnemySlots <= gEnemyHeaderPtr->remaining && !(g->scene).mg.ciel.jewelSpawned) {
        p->work[2] = (g->scene).mg.ciel.nextJewels[p->work[0]];
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y >= (p->home).y + PIXEL(16)) {
        ForceEntityPalette(p, p->work[2] + 5);
        p->pos.x = (p->home).x;
        p->pos.y = (p->home).y;
        p->mode[1] = 0;
      }
      break;
    }
  }
  UpdateSpriteAnimation(p);
}

static void CielMinigameEnemy2_Die(CielMinigameEnemy2* p) { SET_ENEMY_ROUTINE(p, ENTITY_EXIT); }
