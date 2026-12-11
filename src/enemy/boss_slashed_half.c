#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

// 斬られて倒されたボスの片割れ, ブレイジンの切れた尻尾にも使い回している (work[1] が BOSS_SLASHED_HALF_BLAZIN_TAIL)
typedef struct BossSlashedHalf {
  HITBOX_ENTITY_HDR;     // 0x00
  MotionID charaMotion;  // 0xB4, ボスの絵 (キャラのモーション)
  u8 unk_b6[14];         // 0xB6
} BossSlashedHalf;
static_assert(sizeof(BossSlashedHalf) == sizeof(Enemy));

// BossSlashedHalf.work[1], 種類
#define BOSS_SLASHED_HALF_BODY 0         // 斬られたボスの片割れ, work[0] は右向きか
#define BOSS_SLASHED_HALF_BLAZIN_TAIL 1  // ブレイジンの切れた尻尾

typedef void (*BossSlashedHalfFunc)(BossSlashedHalf*);

static void BossSlashedHalf_Init(BossSlashedHalf*);
static void BossSlashedHalf_Update(BossSlashedHalf*);
static void BossSlashedHalf_Die(BossSlashedHalf*);

const EnemyRoutine gBossSlashedHalfRoutine = {
    [ENTITY_INIT] = (void*)BossSlashedHalf_Init,
    [ENTITY_UPDATE] = (void*)BossSlashedHalf_Update,
    [ENTITY_DIE] = (void*)BossSlashedHalf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void BossSlashedHalf_Drift(BossSlashedHalf*);
static void BossSlashedHalf_BlazinTail(BossSlashedHalf*);

static const BossSlashedHalfFunc sBossSlashedHalfUpdates[2] = {
    BossSlashedHalf_Drift,
    BossSlashedHalf_BlazinTail,
};

static const HitboxDef sBossSlashedHalfHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(1), -PIXEL(4), PIXEL(26), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 1,
     range : {PIXEL(1), -PIXEL(4), PIXEL(26), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(4), PIXEL(26), PIXEL(14)},
     },
};

// 斬られて倒されたボスの片割れ (m はその絵)
BossSlashedHalf* CreateBossSlashedHalf(Entity* e, Coords32* c, MotionID m, u8 xflip) {
  BossSlashedHalf* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_BOSS_SLASHED_HALF);
    p->pos = *c;
    p->work[0] = xflip;
    p->work[1] = BOSS_SLASHED_HALF_BODY;
    p->charaMotion = m;
    p->owner = e;
  }
  return p;
}

// ブレイジン・フリザードの切れた尻尾
BossSlashedHalf* CreateBlazinTail(Entity* e, Coords32* c) {
  BossSlashedHalf* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_BOSS_SLASHED_HALF);
    p->pos = *c;
    p->work[0] = 0;
    p->work[1] = BOSS_SLASHED_HALF_BLAZIN_TAIL;
    p->owner = e;
  }
  return p;
}

static void BossSlashedHalf_Init(BossSlashedHalf* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);
  if (p->work[1] == BOSS_SLASHED_HALF_BODY) {
    if (p->work[0] == 0) {
      SET_FACING(p, FALSE);
      VELOCITY(p)->x = PIXEL(0.5);
    } else {
      SET_FACING(p, TRUE);
      VELOCITY(p)->x = -PIXEL(0.5);
    }
    p->flags2 |= WHITE_PAINTABLE;
    p->invincibleID = p->owner->uniqueID;
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    p->work[2] = 255;
    INIT_BODY(p, &sBossSlashedHalfHitboxDefs[1], 16, NULL);
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  }
  BossSlashedHalf_Update(p);
}

static void BossSlashedHalf_Update(BossSlashedHalf* p) { (sBossSlashedHalfUpdates[p->mode[1]])(p); }

static void BossSlashedHalf_Die(BossSlashedHalf* p) {
  p->flags &= ~DISPLAY;
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたボスの片割れ: ボスの横 12 ドットへずれていき, スクリプトの合図で消える
static void BossSlashedHalf_Drift(BossSlashedHalf* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, p->charaMotion);
      p->work[2] = 30;
      if (VELOCITY(p)->x > 0) {
        UNK_COORD(p)->x = (p->owner->pos).x + PIXEL(12);
      } else {
        UNK_COORD(p)->x = (p->owner->pos).x - PIXEL(12);
      }
      VELOCITY(p)->y = PIXEL(0.5);
      UNK_COORD(p)->y = (p->owner->pos).y + PIXEL(6);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.063));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.063));
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if ((p->owner->actor)->signals & (1 << 7)) SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

// 切れた尻尾: 跳ねながら転がって壁で向きを変え, 壊されるか時間切れかブレイジンが倒されると煙を出して消える
static void BossSlashedHalf_BlazinTail(BossSlashedHalf* p) {
  if (p->owner->mode[0] > ENTITY_UPDATE) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    return;
  }

  if ((p->body).status & BODY_STATUS_DEAD) {
    Coords32 c = p->pos;
    c.x -= PIXEL(8);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
    c.x += PIXEL(8);
    c.y -= PIXEL(4);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    return;
  }

  if (--p->work[2] == 0) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM163_BLAZIN_PROJECTILE, 4));
      if (!(p->owner->flags & X_FLIP)) {
        VELOCITY(p)->x = PIXEL(0.75);
        SET_FACING(p, FALSE);
      } else {
        VELOCITY(p)->x = -PIXEL(0.75);
        SET_FACING(p, TRUE);
      }
      VELOCITY(p)->y = -PIXEL(4);
      p->work[3] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      if (p->work[3] != 0 && --p->work[3] == 0) Hitbox_SetDefs(&p->body, &sBossSlashedHalfHitboxDefs[1]);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy != 0) {
        p->pos.y += dy;
        VELOCITY(p)->y = -PIXEL(3);
      }
      if (VELOCITY(p)->x > 0) {
        s32 dx = Collision_PushOutLeft(p->pos.x + PIXEL(8), p->pos.y);
        if (dx != 0) {
          VELOCITY(p)->x = -VELOCITY(p)->x;
          SET_FACING(p, !(p->flags & X_FLIP));
          p->pos.x += dx;
        }
      } else {
        s32 dx = Collision_PushOutRight(p->pos.x - PIXEL(8), p->pos.y);
        if (dx != 0) {
          VELOCITY(p)->x = -VELOCITY(p)->x;
          SET_FACING(p, !(p->flags & X_FLIP));
          p->pos.x += dx;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}
