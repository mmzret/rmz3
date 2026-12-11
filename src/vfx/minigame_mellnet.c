#include "entity.h"
#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/enemy_debris.h"

// ミニゲーム (メルネットたたき, とりでキルキル) でメルネットを倒したときに飛び散る破片
// CattatankDebris (cattatank.c) のほぼコピペ

static void MinigameMellnetDebris_Init(EnemyDebris*);
static void MinigameMellnetDebris_Update(EnemyDebris*);
static void MinigameMellnetDebris_Die(EnemyDebris*);

const VFXRoutine gMinigameMellnetDebrisRoutine = {
    [ENTITY_INIT] = (void*)MinigameMellnetDebris_Init,
    [ENTITY_UPDATE] = (void*)MinigameMellnetDebris_Update,
    [ENTITY_DIE] = (void*)MinigameMellnetDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static EnemyDebris* unused_CreateMinigameMellnetDebrisBody(Coords32* c, u8 n) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MINIGAME_MELLNET_DEBRIS);
    p->work[0] = n, p->work[1] = 0;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

Entity* CreateMinigameMellnetDebris(Coords32* c, u8 n, MotionID m, u32 val) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_MINIGAME_MELLNET_DEBRIS);
    p->work[0] = n, p->work[1] = 1;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m;
    p->speedIdx = val;
  }
  return (void*)p;
}

static void MinigameMellnetDebris_Init(EnemyDebris* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }

  if (p->work[0] == 0) {
    VELOCITY(p)->x = -PIXEL(1) / 2;
  } else {
    VELOCITY(p)->x = PIXEL(1) / 2;
  }
  VELOCITY(p)->y = 0;

  if (p->work[1] == 0) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    if (p->work[0] == 2) {
      p->work[1] = 1, p->palID = 2;
    } else if (p->work[0] == 1) {
      p->work[1] = 1, p->palID = 1;
    } else {
      p->work[1] = 0, p->palID = 0;
    }
    p->work[2] = 0x7F + (RANDOM(gRng) & 7);
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }

  MinigameMellnetDebris_Update(p);
}

static void MinigameMellnetDebris_Mode0(EnemyDebris*);
static void MinigameMellnetDebris_Body(EnemyDebris*);
static void MinigameMellnetDebris_Part(EnemyDebris*);

void MinigameMellnetDebris_Update(EnemyDebris* p) {
  static const EnemyDebrisFunc sMinigameMellnetDebrisUpdates[] = {
      MinigameMellnetDebris_Mode0,
      MinigameMellnetDebris_Body,
      MinigameMellnetDebris_Part,
  };
  (sMinigameMellnetDebrisUpdates[p->mode[1]])(p);
}

static void MinigameMellnetDebris_Die(EnemyDebris* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void MinigameMellnetDebris_Mode0(EnemyDebris* _) {}

// 跳ね上がって落ち, 時間が来ると煙を出して破片を 3 つばらまき消える (unused_CreateMinigameMellnetDebrisBody で作ったときだけ使う)
static void MinigameMellnetDebris_Body(EnemyDebris* p) {
  if (--p->work[2] == 0) {
    u32 n;
    Coords32 c;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    n = RANDOM(gRng) & 3;
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateMinigameMellnetDebris(&c, p->work[0], MOTION(OM071_MELLNET, 8), n);
    CreateMinigameMellnetDebris(&c, p->work[0], MOTION(OM071_MELLNET, 7), n);
    CreateMinigameMellnetDebris(&c, p->work[0], MOTION(OM071_MELLNET, 8), n);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 50;
      VELOCITY(p)->y = -PIXEL(1.5);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.0625);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const Coords32* const sMinigameMellnetDebrisSpeeds[3];

// モーションと val で決まる向きへ飛ぶ破片, 床に落ちるか時間が来たら消える, ハルピュイアのミニゲームではスクロールが戻った分だけ一緒に戻る
static void MinigameMellnetDebris_Part(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM) && VELOCITY(p)->y > 0) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sMinigameMellnetDebrisSpeeds[p->partMotion % 3];
      VELOCITY(p)->y = speeds[p->speedIdx].y + (RANDOM(gRng) & 0x1F);
      VELOCITY(p)->x = speeds[p->speedIdx].x - (RANDOM(gRng) & 0x3F);
      SetSpriteAnimation(p, p->partMotion);
      p->flags |= DISPLAY;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (p->work[1] == 0 && ((HarpuiaMinigameState*)p->owner)->scrollWrapped == TRUE) {
        p->pos.x -= PIXEL(960);
      }
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 破片の初速, モーション (MOTION(OM071_MELLNET, 7..9)) ごとに 4 通りあり, CreateMinigameMellnetDebris の val で選ぶ, CattatankDebris と同じ値
static const Coords32 sMinigameMellnetDebrisSpeedRows[3][4] = {
    {{PIXEL(1.125), -PIXEL(2)},       {-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)},   {PIXEL(1.125), -PIXEL(1.375)}  },
    {{-PIXEL(0.6875), -PIXEL(1.375)}, {-PIXEL(0.6875), -PIXEL(2)},     {PIXEL(1.125), -PIXEL(1.375)}, {PIXEL(1.125), -PIXEL(2)}      },
    {{-PIXEL(0.6875), -PIXEL(2)},     {PIXEL(1.125), -PIXEL(1.375)},   {PIXEL(1.125), -PIXEL(2)},     {-PIXEL(0.6875), -PIXEL(1.375)}},
};

static const Coords32* const sMinigameMellnetDebrisSpeeds[3] = {
    sMinigameMellnetDebrisSpeedRows[0],
    sMinigameMellnetDebrisSpeedRows[1],
    sMinigameMellnetDebrisSpeedRows[2],
};
