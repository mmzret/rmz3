#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "quake.h"
#include "score.h"
#include "trig.h"

typedef struct Flopper {
  HITBOX_ENTITY_HDR;
  // props (16bytes, offset: 0xB4..)
  Coords32 origin;  // 0xB4, 揺れの中心 (出現した位置)
  u32 phase;        // 0xBC, 上下 (左右) に揺れる位相, 上位 8 ビットがサインの添字
  u8 unk_0c[4];
} Flopper;
static_assert(sizeof(Flopper) == sizeof(Enemy));

typedef void (*FlopperFunc)(Flopper*);

Entity* CreateProjectile7(Coords32* c, s32 amplitude, u8 angle);

static const HitboxDef sFlopperHitboxDefs[2];
static const FlopperFunc sFlopperUpdates[4];

void Flopper_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static void Flopper_Init(Flopper* p);
static void Flopper_Update(Flopper* p);
void Flopper_Die(Flopper* p);

const EnemyRoutine gFlopperRoutine = {
    [ENTITY_INIT] = (EnemyFunc)Flopper_Init,
    [ENTITY_UPDATE] = (EnemyFunc)Flopper_Update,
    [ENTITY_DIE] = (EnemyFunc)Flopper_Die,
    [ENTITY_DISAPPEAR] = (EnemyFunc)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void Flopper_Init(Flopper* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  (p->origin).x = p->pos.x;
  (p->origin).y = p->pos.y;
  INIT_BODY(p, &sFlopperHitboxDefs[0], 1, Flopper_OnHit);
  p->flags |= FLIPABLE;
  p->mode[1] = p->work[0];
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  SetSpriteAnimation(p, MOTION(OM022_FLOPPER, 0));
  Flopper_Update(p);
}

static void Flopper_Update(Flopper* p) {
  if ((p->body).status & (BODY_STATUS_DEAD | BODY_STATUS_HIT)) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->work[2] = 0;
    EXIT_BODY(p);
    p->flags &= ~DISPLAY;
    p->phase = 0;
    p->work[2] = 0;
    Flopper_Die(p);
    return;
  }

  if (p->mode[3] == 0 && IsFrozen(p)) p->mode[3] = 1;
  if (p->mode[3] != 0) {
    if (p->mode[3] == 1) {
      UpdateSpriteAnimation(p);
      p->mode[3] = 2;
    }
    if (!IsFrozen(p)) p->mode[3] = 0;
    return;
  }
  (sFlopperUpdates[p->mode[1]])(p);
}

static const HitboxDef sFlopperHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     hitzone : 0x01,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x01,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
};

void Flopper_Mode0(Flopper* p);
void Flopper_Mode1(Flopper* p);
void Flopper_Mode2(Flopper* p);
void Flopper_Mode3(Flopper* p);

static const FlopperFunc sFlopperUpdates[4] = {
    Flopper_Mode0,
    Flopper_Mode1,
    Flopper_Mode2,
    Flopper_Mode3,
};

// 爆発しながら 8 方向に弾をばらまき, アイテムとディスクを落として消える
void Flopper_Die(Flopper* p) {
  Coords32 c;
  AppendQuake(4, &p->pos);
  c.x = p->pos.x;
  c.y = p->pos.y;
  if ((p->phase & 0xFF) == 0) {
    CreateProjectile7(&c, PIXEL(1.5), p->phase >> 3);
    p->work[2]++;
  }
  p->phase += 0x100;
  if (p->phase == 0x800) {
    p->flags &= ~DISPLAY;
    PlaySound(SE_UNK_35);
    TryDropItem(0, &p->pos);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  }
}

void Flopper_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

// 出現した位置を中心に上下に揺れる
void Flopper_Mode0(Flopper* p) {
  switch (p->mode[2]) {
    case 0: {
      p->phase = 0;
      SetSpriteAnimation(p, MOTION(OM022_FLOPPER, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // FAKEMATCH(staged-store)
      p->pos.y = (p->origin).y;
      p->pos.y += SIN(p->phase >> 8) * 45;
      p->phase = (p->phase + 0x200) & 0xFFFF;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 出現した位置を中心に左右に揺れる
void Flopper_Mode1(Flopper* p) {
  switch (p->mode[2]) {
    case 0: {
      p->phase = 0;
      SetSpriteAnimation(p, MOTION(OM022_FLOPPER, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // FAKEMATCH(staged-store)
      p->pos.x = (p->origin).x;
      p->pos.x += SIN(p->phase >> 8) * 45;
      p->phase = (p->phase + 0x200) & 0xFFFF;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 出現した位置を中心に斜め (右下と左上) に揺れる
void Flopper_Mode2(Flopper* p) {
  switch (p->mode[2]) {
    case 0: {
      p->phase = 0;
      SetSpriteAnimation(p, MOTION(OM022_FLOPPER, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // FAKEMATCH(staged-store)
      p->pos.x = (p->origin).x;
      p->pos.x += SIN(p->phase >> 8) * 45;
      p->pos.y = (p->origin).y;
      p->pos.y += SIN(p->phase >> 8) * 45;
      p->phase = (p->phase + 0x200) & 0xFFFF;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 出現した位置を中心に斜め (右上と左下) に揺れる
// 出現した位置を中心に斜め (左下と右上) に揺れる
void Flopper_Mode3(Flopper* p) {
  switch (p->mode[2]) {
    case 0: {
      p->phase = 0;
      SetSpriteAnimation(p, MOTION(OM022_FLOPPER, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // FAKEMATCH(staged-store)
      p->pos.x = (p->origin).x;
      p->pos.x -= SIN(p->phase >> 8) * 45;
      p->pos.y = (p->origin).y;
      p->pos.y += SIN(p->phase >> 8) * 45;
      p->phase = (p->phase + 0x200) & 0xFFFF;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}
