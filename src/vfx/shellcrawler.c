#include "entity_pool.h"
#include "global.h"
#include "progress.h"
#include "sound.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world_collision.h"

// シェルクローラー撃破時の残骸 (殻のない本体, 飛び散る破片, 割れた殻)

// Entity.work[0]
enum {
  DEBRIS_BODY = 0,  // 殻のない本体, 着地すると DEBRIS_PART を 3 つ出す (Shellcrawler_Death1)
  DEBRIS_PART,      // 脚と胴の部品, 3 つ 1 組で出す (Shellcrawler_Death0, Shellcrawler_Death2, DEBRIS_BODY)
  DEBRIS_SHELL,     // 割れた殻, 2 つ 1 組で出す (Shellcrawler_OnHit, Shellcrawler_Death1)
};

static void ShellcrawlerDebris_Init(VFX*);
void ShellcrawlerDebris_Update(VFX*);
void ShellcrawlerDebris_Die(VFX*);

const VFXRoutine gShellcrawlerDebrisRoutine = {
    [ENTITY_INIT] = ShellcrawlerDebris_Init,
    [ENTITY_UPDATE] = ShellcrawlerDebris_Update,
    [ENTITY_DIE] = ShellcrawlerDebris_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

VFX* CreateShellcrawlerDebrisBody(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_SHELLCRAWLER_DEBRIS);
    p->work[0] = DEBRIS_BODY;
    p->owner = e;
  }
  return p;
}

void CreateShellcrawlerDebrisParts(Entity* e, Coords32* c) {
  s32 i;
  for (i = 0; i < 3; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_SHELLCRAWLER_DEBRIS);
      p->work[0] = DEBRIS_PART;
      p->work[1] = i;
      p->owner = e;
      p->pos.x = c->x;
      p->pos.y = c->y;
    }
  }
}

void CreateShellcrawlerDebrisShell(Entity* e, u8 n) {
  s32 i;
  for (i = 0; i < 2; i++) {
    VFX* p = AllocEntityLast(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_SHELLCRAWLER_DEBRIS);
      p->work[0] = DEBRIS_SHELL;
      p->work[1] = i;
      p->work[2] = n;
      p->owner = e;
    }
  }
}

static const MotionID sShellcrawlerDebrisPartMotions[3];
static const MotionID sShellcrawlerDebrisShellMotions[2];

static void ShellcrawlerDebris_InitBody(VFX*);
static void ShellcrawlerDebris_InitPart(VFX*);
static void ShellcrawlerDebris_InitShell(VFX*);

static void ShellcrawlerDebris_Init(VFX* p) {
  static const VFXFunc sShellcrawlerDebrisInits[3] = {
      [DEBRIS_BODY] = ShellcrawlerDebris_InitBody,
      [DEBRIS_PART] = ShellcrawlerDebris_InitPart,
      [DEBRIS_SHELL] = ShellcrawlerDebris_InitShell,
  };
  (sShellcrawlerDebrisInits[p->work[0]])(p);
}

static void ShellcrawlerDebris_UpdateBody(VFX*);
static void ShellcrawlerDebris_UpdatePart(VFX*);
static void ShellcrawlerDebris_UpdateShell(VFX*);

void ShellcrawlerDebris_Update(VFX* p) {
  static const VFXFunc sShellcrawlerDebrisUpdates[3] = {
      [DEBRIS_BODY] = ShellcrawlerDebris_UpdateBody,
      [DEBRIS_PART] = ShellcrawlerDebris_UpdatePart,
      [DEBRIS_SHELL] = ShellcrawlerDebris_UpdateShell,
  };
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sShellcrawlerDebrisUpdates[p->work[0]])(p);
}

void ShellcrawlerDebris_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 親の位置と勢いを引き継いだ本体を出す
static void ShellcrawlerDebris_InitBody(VFX* p) {
  Entity* q = p->owner;
  Coords32* c = &q->pos;
  s32 flip = (q->flags >> 4) & 1;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM219_SHELLCRAWLER, 10));
  SET_FACING(p, flip);
  p->pos.x = c->x;
  p->pos.y = c->y;
  VELOCITY(p)->x = Q8_MUL(VELOCITY(q)->x, Q8(0.625));
  VELOCITY(p)->y = VELOCITY(q)->y;
  p->work[3] = (q->mode[3] == 1);
  p->work[2] = 22;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  ShellcrawlerDebris_Update(p);
}

// 殻のない本体, 滑りながら減速し, 時間が来るか空中から着地すると部品と煙を出して消える
static void ShellcrawlerDebris_UpdateBody(VFX* p) {
  p->pos.x += VELOCITY(p)->x;
  VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.9));
  if (p->work[3] != 0) {
    VELOCITY(p)->y += 32;
    if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  }
  UpdateSpriteAnimation(p);
  p->work[2]--;
  if (p->work[3] != 0) {
    if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
      p->work[2] = 0;
    }
  } else {
    s32 y = Collision_FindFloorY(p->pos.x, p->pos.y);
    if (p->pos.y > y) {
      p->pos.y = y;
    }
  }
  if (p->work[2] == 0) {
    CreateShellcrawlerDebrisParts(p->owner, &p->pos);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 部品を出す, 番号で向きを分けて左右に散らし, 上へ跳ね上げる
static void ShellcrawlerDebris_InitPart(VFX* p) {
  bool8 flip = (p->owner->flags >> 4) & 1;
  s32 n = p->work[1];
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SET_FACING(p, flip);
  SetSpriteAnimation(p, sShellcrawlerDebrisPartMotions[n]);
  if (flip) {
    n = 2 - n;
  }
  // IDIOM(plus-minus-n)
  VELOCITY(p)->x = (n - 1) * PIXEL(1) + (RANDOM(gRng) & 0x1FF) - PIXEL(1);
  VELOCITY(p)->y = -PIXEL(2) - (RANDOM(gRng) & 0x1FF);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  ShellcrawlerDebris_Update(p);
}

// 脚と胴の部品, 点滅しながら放物線を描いて落ち, 地形に当たると煙を出して消える
static void ShellcrawlerDebris_UpdatePart(VFX* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  UpdateSpriteAnimation(p);
  p->work[2]++;
  if (p->work[2] & 1) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 割れた殻を出す, 攻撃を受けた向きと殻の左右で飛ばす速さと手前奥を変える
static void ShellcrawlerDebris_InitShell(VFX* p) {
  Entity* q = p->owner;
  Coords32* c = &q->pos;
  bool8 flip = (q->flags & X_FLIP) != 0;
  s32 n = p->work[1];
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SET_FACING(p, flip);
  SetSpriteAnimation(p, sShellcrawlerDebrisShellMotions[n]);
  p->pos.x = c->x;
  p->pos.y = c->y;
  // FAKEMATCH(staged-store)
  VELOCITY(p)->x = PIXEL(1.5) - p->work[2] * PIXEL(3);
  VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, p->work[1] * 96 + PIXEL(1.25));
  VELOCITY(p)->y = -PIXEL(2) - (p->work[1] ^ 1) * PIXEL(1.25);
  (p->spr).oam.priority = (p->work[1] ^ 1) + 2;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  ShellcrawlerDebris_Update(p);
}

// 割れた殻, 放物線を描いて落ち, 地形に当たると煙を出して消える
static void ShellcrawlerDebris_UpdateShell(VFX* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  UpdateSpriteAnimation(p);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
    if (p->work[1] == 1) {
      PlaySound(SE_ENEMY_EXPLODE);
    }
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

static const MotionID sShellcrawlerDebrisPartMotions[3] = {
    MOTION(OM219_SHELLCRAWLER, 11),
    MOTION(OM219_SHELLCRAWLER, 11),
    MOTION(OM219_SHELLCRAWLER, 12),
};  // 0x0836F854

static const MotionID sShellcrawlerDebrisShellMotions[2] = {
    MOTION(OM219_SHELLCRAWLER, 6),
    MOTION(OM219_SHELLCRAWLER, 7),
};  // 0x0836F85A
