#include "boss/reactor_core.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "world_collision.h"

// リアクターコアの周りを回る押しボタン, 6 つあり, 全部押し込まれるとリアクターコアが倒れる
typedef struct ReactorCoreSwitch {
  HITBOX_ENTITY_HDR;  // 0x00
  u32 phase;          // 0xB4, 回る位置 (8640 で 1 区画, 6 区画で 1 周)
  u8 unk_b8[12];      // 0xB8
} ReactorCoreSwitch;
static_assert(sizeof(ReactorCoreSwitch) == sizeof(Enemy));

typedef void (*ReactorCoreSwitchFunc)(ReactorCoreSwitch*);

static void ReactorCoreSwitch_Init(ReactorCoreSwitch*);
static void ReactorCoreSwitch_Update(ReactorCoreSwitch*);
static void ReactorCoreSwitch_Die(ReactorCoreSwitch*);

const EnemyRoutine gReactorCoreSwitchRoutine = {
    [ENTITY_INIT] = (void*)ReactorCoreSwitch_Init,
    [ENTITY_UPDATE] = (void*)ReactorCoreSwitch_Update,
    [ENTITY_DIE] = (void*)ReactorCoreSwitch_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateReactorCoreSwitch(Entity* q, u8 idx, u8 val) {
  ReactorCoreSwitch* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_REACTOR_CORE_SWITCH);
    p->work[0] = 0;
    p->pos.x = q->pos.x;
    p->pos.y = (Collision_FindFloorY(q->pos.x, q->pos.y) - PIXEL(16 * (u32)val)) - PIXEL(28);
    p->work[2] = idx;
    p->owner = (void*)q;
  }
}

// 0x0809362C
static void ReactorCoreSwitch_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

static void ReactorCoreSwitch_PreUpdateNop(ReactorCoreSwitch*);

static const ReactorCoreSwitchFunc sReactorCoreSwitchUpdates1[1] = {
    ReactorCoreSwitch_PreUpdateNop,
};

static void ReactorCoreSwitch_Orbit(ReactorCoreSwitch*);

static const ReactorCoreSwitchFunc sReactorCoreSwitchUpdates2[1] = {
    ReactorCoreSwitch_Orbit,
};

static const HitboxDef sReactorCoreSwitchHitboxDefs[7] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(36), PIXEL(0), PIXEL(18), PIXEL(23)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(36), PIXEL(0), PIXEL(18), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(36), PIXEL(0), PIXEL(18), PIXEL(23)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {-PIXEL(36), PIXEL(0), PIXEL(18), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(36), PIXEL(0), PIXEL(18), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(36), PIXEL(0), PIXEL(18), PIXEL(23)},
     },
};

static const s8 sReactorCoreSwitchRenderPrios[24] = {
    -3, -3, -2, -2, -1, -1, 0, 0, 1, 1, 2, 2, 2, 2, 1, 1, 0, 0, -1, -1, -2, -2, -3, -3,
};

static const u8 sReactorCoreSwitchInitModes[4] = {0, 0, 0, 0};

static void ReactorCoreSwitch_Init(ReactorCoreSwitch* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sReactorCoreSwitchInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sReactorCoreSwitchHitboxDefs, 1, ReactorCoreSwitch_OnHit);
  p->phase = p->work[2] * 8640;
  ReactorCoreSwitch_Update(p);
}

// Reactor Core が倒されたら一緒に死ぬ
static void ReactorCoreSwitch_Update(ReactorCoreSwitch* p) {
  if (p->owner->mode[0] > ENTITY_UPDATE) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    return;
  }
  (sReactorCoreSwitchUpdates1[p->mode[1]])(p);
  (sReactorCoreSwitchUpdates2[p->mode[1]])(p);
}

// 当たり判定を消して, Reactor Core の死亡処理が終わるのを待ってから消える
static void ReactorCoreSwitch_Die(ReactorCoreSwitch* p) {
  Entity* q = p->owner;
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (q->mode[0] > ENTITY_DIE) SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

static void ReactorCoreSwitch_PreUpdateNop(ReactorCoreSwitch* p) {}

// Reactor Core の周りを回り, 一区画進むたびに 60 フレーム止まる, 叩かれた回数で見た目が変わり, 向きに応じて当たり判定と前後と表示を切り替える
// 残差: SetSpriteAnimation に渡すモーションの足し方の順 (原典は state * 24 + (dir + 0x8B00)) と, renderPrio の書き込みのレジスタのみ, Tier A-C 試済 (dir を 1 段ずつ代入, 変数の宣言位置, state の三項演算子, / 4, MOTION(.., dir))
NON_MATCH static void ReactorCoreSwitch_Orbit(ReactorCoreSwitch* p) {
#ifdef NONMATCHING_C
  u32 dir;
  s32 state;
  ReactorCore* core = (ReactorCore*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->x = 0;
      UNK_COORD(p)->x = 0;
      UNK_COORD(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (UNK_COORD(p)->y == 0) {
        p->phase += 432;
        UNK_COORD(p)->x += 432;
        if (UNK_COORD(p)->x >= 8640) {
          UNK_COORD(p)->x = 0;
          UNK_COORD(p)->y = 60;
        }
      } else {
        UNK_COORD(p)->y--;
      }
      p->phase %= 51840;
      dir = p->phase + 2160;
      dir %= 51840;
      dir /= 2160;
      dir = 23 - dir;

      if (core->switchHp[p->work[2]] != 0) {
        if ((p->body).status & BODY_STATUS_WHITE) {
          if ((p->body).status & BODY_STATUS_RECOILED) {
            core->switchHp[p->work[2]] = 0;
          } else {
            core->switchHp[p->work[2]]--;
          }
        }
      }
      if (core->switchHp[p->work[2]] == 0) {
        state = 2;
      } else {
        state = 1 - core->switchHp[p->work[2]] / 4;
      }

      if (dir == 4 || dir == 5 || dir == 6 || dir == 7) {
        if (core->switchHp[p->work[2]] == 0) {
          Hitbox_SetDefs(&p->body, &sReactorCoreSwitchHitboxDefs[5]);
        } else {
          Hitbox_SetDefs(&p->body, &sReactorCoreSwitchHitboxDefs[1]);
        }
      } else if (dir == 17 || dir == 18 || dir == 19 || dir == 20) {
        if (core->switchHp[p->work[2]] == 0) {
          Hitbox_SetDefs(&p->body, &sReactorCoreSwitchHitboxDefs[6]);
        } else {
          Hitbox_SetDefs(&p->body, &sReactorCoreSwitchHitboxDefs[3]);
        }
      } else {
        Hitbox_SetDefs(&p->body, &sReactorCoreSwitchHitboxDefs[0]);
      }

      if (((dir == 11 || dir == 12 || dir == 13) && state != 2) || ((dir == 10 || dir == 11 || dir == 12 || dir == 13 || dir == 14) && state == 2)) {
        p->flags &= ~DISPLAY;
      } else {
        p->flags |= DISPLAY;
        if (state == 2) {
          p->palID = 1;
        } else {
          p->palID = 0;
        }
        SetSpriteAnimation(p, MOTION(OM139_ENERGY_FACILITY_BTN, 0) + dir + state * 24);
        p->renderPrio = sReactorCoreSwitchRenderPrios[dir] + 24;
        UpdateSpriteAnimation(p);
      }

      if (VELOCITY(p)->x != state) {
        VELOCITY(p)->x = state;
        if (state == 1) {
          PlaySound(SE_UNK_91);
        } else if (state == 2) {
          PlaySound(SE_UNK_93);
        }
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/ReactorCoreSwitch_Orbit.inc");
#endif
}
