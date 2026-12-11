#include "enemy.h"
#include "game.h"
#include "global.h"
#include "hitbox.h"
#include "input.h"

// シエルのミニゲーム (じゅえるイロイロ) で, あみだくじを落ちていくジュエル

// sCielMinigameBarDirections
enum CielMinigameBarDirection {
  BARDIR_NONE,   // 横棒に着いていない
  BARDIR_RIGHT,  // 右の列へ渡る
  BARDIR_LEFT,   // 左の列へ渡る
};

typedef struct CielMinigameEnemy {
  HITBOX_ENTITY_HDR;   // 0x00
  Coords32 prevCoord;  // 0xB4, このフレームで動く前の位置
  u8 bar;              // 0xBC, 渡っている横棒の idx
  u8 unk_bd[3];        // 0xBD
  s32 barEndX;         // 0xC0, 渡っている横棒の行き先の x
} CielMinigameEnemy;
static_assert(sizeof(CielMinigameEnemy) == sizeof(Enemy));

static void CielMinigameEnemy_Init(CielMinigameEnemy* p);
static void CielMinigameEnemy_Update(CielMinigameEnemy* p);
static void CielMinigameEnemy_Die(CielMinigameEnemy* p);
static u8 CielMinigameEnemy_FindBar(CielMinigameEnemy* p);

const EnemyRoutine gCielMinigameEnemy1Routine = {
    [ENTITY_INIT] = (void*)CielMinigameEnemy_Init,
    [ENTITY_UPDATE] = (void*)CielMinigameEnemy_Update,
    [ENTITY_DIE] = (void*)CielMinigameEnemy_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

// 列ごとに, その列から出ている横棒の idx, 0xFF で終わり, 横棒 n は上から n / 2 段目
static const u8 sCielMinigameColumnBars[5][6] = {
    {0x00, 0x04, 0x08, 0xFF, 0x00, 0x00},
    {0x00, 0x02, 0x04, 0x06, 0x08, 0xFF},
    {0x01, 0x02, 0x05, 0x06, 0x09, 0xFF},
    {0x01, 0x03, 0x05, 0x07, 0x09, 0xFF},
    {0x03, 0x07, 0xFF, 0x00, 0x00, 0x00},
};

// sCielMinigameColumnBars のそれぞれの横棒を, その列からどちらへ渡るか
static const u8 sCielMinigameBarDirections[5][5] = {
    {1, 1, 1, 0, 0},
    {2, 1, 2, 1, 2},
    {1, 2, 1, 2, 1},
    {2, 1, 2, 1, 2},
    {2, 2, 0, 0, 0},
};

// 列 column の上から, 色 color のジュエルを落とす
CielMinigameEnemy* CreateCielMinigameJewel(Entity* g, u8 column, u8 color) {
  CielMinigameEnemy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CIEL_MG_1);
    p->owner = g;
    p->work[0] = column, p->work[1] = color;
  }
  return p;
}

static void CielMinigameEnemy_Init(CielMinigameEnemy* p) {
  GameState* g = (GameState*)p->owner;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM233_UNK, 0));
  UpdateSpriteAnimation(p);
  ForceEntityPalette(p, p->work[1] + 5);
  SET_FACING(p, FALSE);
  p->pos.x = PIXEL(p->work[0] * 32 + 24);
  p->pos.y = 0;
  VELOCITY(p)->y = (g->scene).mg.ciel.fallSpeed;
  VELOCITY(p)->x = (g->scene).mg.ciel.fallSpeed;
  p->work[3] = 0;
  CielMinigameEnemy_Update(p);
}

// 上から出て少し止まってからあみだくじを落ち, 横棒に着いたら隣の列へ渡る, L/R で速くなる, 下まで落ちたら箱の色と合っていれば得点
static void CielMinigameEnemy_Update(CielMinigameEnemy* p) {
  GameState* g = (GameState*)p->owner;
  (p->prevCoord).x = p->pos.x;
  (p->prevCoord).y = p->pos.y;
  switch (p->mode[1]) {
    case 0: {
      p->pos.y += PIXEL(0.5);
      if (p->pos.y >= PIXEL(7)) {
        p->pos.y = PIXEL(7);
        p->work[2] = 60;
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      if (p->work[2]-- == 0) {
        p->work[2] = 20;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      p->pos.y += PIXEL(0.125);
      if (p->work[2]-- == 0) {
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      u8 dir;
      p->pos.y += VELOCITY(p)->y;
      if ((&(g->scene).mg.ciel)->phase <= 3) {
        if (gInput[0].held & R_BUTTON) {
          p->pos.y += VELOCITY(p)->y;
        }
        if (gInput[0].held & L_BUTTON) {
          p->pos.y += VELOCITY(p)->y;
        }
      }
      dir = CielMinigameEnemy_FindBar(p);
      if (dir != BARDIR_NONE) {
        if (dir == BARDIR_RIGHT) {
          p->barEndX = p->pos.x + PIXEL(32);
          VELOCITY(p)->x = VELOCITY(p)->y;
        } else {
          p->barEndX = p->pos.x - PIXEL(32);
          VELOCITY(p)->x = -VELOCITY(p)->y;
        }
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      p->pos.x += VELOCITY(p)->x;
      if ((&(g->scene).mg.ciel)->phase <= 3) {
        if (gInput[0].held & R_BUTTON) {
          p->pos.x += VELOCITY(p)->x;
        }
        if (gInput[0].held & L_BUTTON) {
          p->pos.x += VELOCITY(p)->x;
        }
      }
      // 横棒を渡りきったら, また落ちる
      if (VELOCITY(p)->x > 0) {
        if (p->pos.x > p->barEndX) {
          (g->scene).mg.ciel.barJewels[p->bar]--;
          p->pos.x = p->barEndX;
          p->mode[1] = 3;
        }
      } else {
        if (p->pos.x < p->barEndX) {
          (g->scene).mg.ciel.barJewels[p->bar]--;
          p->pos.x = p->barEndX;
          p->mode[1] = 3;
        }
      }
      break;
    }
  }

  // 下まで落ちたら, 落ちた列の箱の色と合っているか数えて消える
  if (p->pos.y > PIXEL(128)) {
    if ((&(g->scene).mg.ciel)->phase <= 3) {
      s32 x = (p->pos.x >> 8) - 24;
      if ((u8)(x / 32) == p->work[1]) {
        (g->scene).mg.ciel.boxJewels[x / 32]++;
        if ((&(g->scene).mg.ciel)->phase <= 3) {
          (&(g->scene).mg.ciel)->score += 10;
          if ((&(g->scene).mg.ciel)->score > 99999) {
            (&(g->scene).mg.ciel)->score = 99999;
          }
        }
      } else {
        (g->scene).mg.ciel.misses++;
      }
    }
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
  }
}

static void CielMinigameEnemy_Die(CielMinigameEnemy* p) { SET_ENEMY_ROUTINE(p, ENTITY_EXIT); }

// このフレームで横棒の高さを通り過ぎたら, その高さに止めて渡る向きを返す
static u8 CielMinigameEnemy_FindBar(CielMinigameEnemy* p) {
  GameState* g = (GameState*)p->owner;
  u8 column = ((p->pos.x >> 8) - 24) / 32;
  u8 i;
  for (i = 0; i < 6; i++) {
    u8 bar;
    s32 y;
    if (sCielMinigameColumnBars[column][i] == 0xFF) {
      return BARDIR_NONE;
    }
    bar = sCielMinigameColumnBars[column][i];
    y = PIXEL(40) + (bar >> 1) * PIXEL(16);
    if ((&(g->scene).mg.ciel)->bars[bar] != 0xFF && (p->prevCoord).y < y && p->pos.y >= y) {
      p->bar = bar;
      (&(g->scene).mg.ciel)->barJewels[p->bar]++;
      p->pos.y = y;
      return sCielMinigameBarDirections[column][i];
    }
  }
  return BARDIR_NONE;
}
