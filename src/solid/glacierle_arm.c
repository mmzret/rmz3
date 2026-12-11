#include "boss/glacierle.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "solid.h"
#include "stagerun.h"
#include "tile.h"
#include "vfx.h"
#include "world.h"

// グラチャー戦で天井から伸びるつらら, カクタスプレスの着地か壁へのハンマーパンチで部屋が揺れるか, プレイヤーが真下に来ると落ちて割れる

typedef struct GlacierleIcicle {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 home;      // 0xB4, 生えている天井の位置, 割れたあとはここに生え直す
  bool8 landed;       // 0xBC, 落ちて地面か画面外に着いて割れたか, 割れたときの破片を上に跳ねさせる
  bool8 byQuake;      // 0xBD, グラチャーが部屋を揺らしたせいで落ちるか, そうなら揺れた場所から遠いほど遅れて落ちる
  u8 unk_be[6];       // 0xBE
} GlacierleIcicle;
static_assert(sizeof(GlacierleIcicle) == sizeof(Solid));

typedef void (*GlacierleIcicleFunc)(GlacierleIcicle*);

static const GlacierleIcicleFunc sGlacierleIciclePreUpdates[2];
static const GlacierleIcicleFunc sGlacierleIcicleModes[2];
static const HitboxDef sGlacierleIcicleHitboxDefs[21];
static const u8 sGlacierleIcicleInitModes[2];
static const u8 sGlacierleIcicleShardCounts[10];
static const u8 sGlacierleIcicleHitboxDefIdx[10];
static const MotionID sGlacierleIcicleMotions[10];

static void GlacierleIcicle_Init(GlacierleIcicle* p);
static void GlacierleIcicle_Update(GlacierleIcicle* p);
static void GlacierleIcicle_Die(GlacierleIcicle* p);
static void GlacierleIcicle_PreUpdateNop(GlacierleIcicle* _);
static void GlacierleIcicle_Grow(GlacierleIcicle* p);
static void GlacierleIcicle_Fall(GlacierleIcicle* p);

const SolidRoutine gGlacierleIcicleRoutine = {
    [ENTITY_INIT] = (void*)GlacierleIcicle_Init,
    [ENTITY_UPDATE] = (void*)GlacierleIcicle_Update,
    [ENTITY_DIE] = (void*)GlacierleIcicle_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateGlacierleIcicle(Entity* e, s32 x, s32 y) {
  GlacierleIcicle* p = AllocEntityFirst(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_GLACIERLE_ICICLE);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    p->owner = (void*)e;
  }
}

void Unused_CreateGlacierleIcicleKind2(u32 x, u32 y) {
  GlacierleIcicle* p = AllocEntityFirst(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_GLACIERLE_ICICLE);
    p->work[0] = 2;
    p->pos.x = x;
    p->pos.y = y;
  }
}

static void GlacierleIcicle_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  // NOP
  return;
}

static void GlacierleIcicle_Init(GlacierleIcicle* p) {
  if ((p->work[0] == 0) || (p->work[0] == 2)) {
    p->work[2] = 0;
  } else {
    p->work[2] = 8;
  }
  if (p->work[0] == 2) {
    p->work[0]--;
  }
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sGlacierleIcicleInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sGlacierleIcicleHitboxDefs[0], 8, GlacierleIcicle_OnHit);
  p->pos.y = Collision_FindCeilingY(p->pos.x, p->pos.y);
  p->home.x = p->pos.x;
  p->home.y = p->pos.y;
  GlacierleIcicle_Update(p);
}

// ボスが倒れるか自分が壊されたら割れる
static void GlacierleIcicle_Update(GlacierleIcicle* p) {
  if ((p->work[0] == 0) && (p->owner->mode[0] >= ENTITY_DIE)) {
    p->landed = FALSE;
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    GlacierleIcicle_Die(p);
  }
  if ((p->body).status & BODY_STATUS_DEAD) {
    p->landed = FALSE;
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    GlacierleIcicle_Die(p);
  } else {
    (sGlacierleIciclePreUpdates[p->mode[1]])(p);
    (sGlacierleIcicleModes[p->mode[1]])(p);
  }
}

// 伸び具合に応じた数の破片を出して割れ, ボスのつららなら生え直しを作り, ステージのつららなら自分が生え直す
static void GlacierleIcicle_Die(GlacierleIcicle* p) {
  s32 i;
  PlaySound(SE_ICE_BREAK);
  EXIT_BODY(p);
  for (i = 0; i < sGlacierleIcicleShardCounts[p->work[2]]; i++) {
    CreateIcicleParticle(p->pos.x, p->pos.y + PIXEL(16), -PIXEL(p->landed * 3));
  }
  p->flags &= ~DISPLAY;
  if (p->work[0] == 0) {
    Entity* boss = p->owner;
    if (boss->mode[0] < ENTITY_DIE) {
      CreateGlacierleIcicle(boss, p->home.x, p->home.y);
    }
    SET_SOLID_ROUTINE(p, ENTITY_EXIT);
  } else {
    p->pos.x = p->home.x;
    p->pos.y = p->home.y;
    SET_SOLID_ROUTINE(p, ENTITY_INIT);
    p->work[0] = 2;
  }
}

static void GlacierleIcicle_PreUpdateNop(GlacierleIcicle* _) {}

// しばらくごとに 1 段ずつ伸び, 伸びきったら部屋が揺れるかプレイヤーが真下に来るのを待つ
static void GlacierleIcicle_Grow(GlacierleIcicle* p) {
  Glacierle* boss = (Glacierle*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      if (p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->work[3] = 120;
      } else {
        p->flags |= DISPLAY;
        SetSpriteAnimation(p, sGlacierleIcicleMotions[p->work[2]]);
        p->work[3] = 30;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Hitbox_SetDefs(&p->body, &sGlacierleIcicleHitboxDefs[sGlacierleIcicleHitboxDefIdx[p->work[2]]]);
      if (p->work[2] != 0) {
        UpdateSpriteAnimation(p);
      }
      if (p->work[0] == 0) {
        if (!(gStageRun.vm.active & VM_ACTIVE)) {
          p->work[3]--;
        }
        if (p->work[2] == 9) {
          s32 dx;
          if (boss->stateFlags & GLACIERLE_QUAKE) {
            p->byQuake = TRUE;
            p->mode[1] = 1, p->mode[2] = 0;
          }
          dx = pZero2->pos.x - p->pos.x;
          if ((dx >= -PIXEL(24)) && (dx < PIXEL(24))) {
            p->byQuake = FALSE;
            p->mode[1] = 1, p->mode[2] = 0;
          }
        }
      } else {
        p->work[3]--;
        if (p->work[2] == 9) {
          s32 dx = pZero2->pos.x - p->pos.x;
          if ((dx >= -PIXEL(24)) && (dx < PIXEL(24))) {
            s32 dy = pZero2->pos.y - p->pos.y;
            if ((dy >= 0) && (dy < PIXEL(128))) {
              p->byQuake = FALSE;
              p->mode[1] = 1, p->mode[2] = 0;
            }
          }
        }
      }
      if ((p->mode[1] == 0) && (p->work[3] == 0) && (p->work[2] != 9)) {
        p->work[2]++;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

// 少し待ってから揺れ, 落ちて地面に着くか画面外に出たら割れる
static void GlacierleIcicle_Fall(GlacierleIcicle* p) {
  switch (p->mode[2]) {
    case 0: {
      if ((p->work[0] == 0) && p->byQuake) {
        UNK_COORD(p)->x = p->pos.x - ((Glacierle*)p->owner)->quakeX;
        if (UNK_COORD(p)->x < 0) {
          UNK_COORD(p)->x = -UNK_COORD(p)->x;
        }
        UNK_COORD(p)->x *= 8;
        UNK_COORD(p)->x = UNK_COORD(p)->x / PIXEL(48) + 1;
      } else {
        UNK_COORD(p)->x = 1;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--UNK_COORD(p)->x == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[3] = 24;
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x = UNK_COORD(p)->x + UNK_COORD(p)->y;
      if (p->work[3] & 1) {
        UNK_COORD(p)->y = -UNK_COORD(p)->y;
      }
      UpdateSpriteAnimation(p);
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(23)) != 0) || (Camera_GetDistance(CAM, &p->pos) > PIXEL(96))) {
        p->landed = TRUE;
        SET_SOLID_ROUTINE(p, ENTITY_DIE);
        GlacierleIcicle_Die(p);
      }
      break;
    }
  }
}

static const GlacierleIcicleFunc sGlacierleIciclePreUpdates[2] = {
    GlacierleIcicle_PreUpdateNop,
    GlacierleIcicle_PreUpdateNop,
};

static const GlacierleIcicleFunc sGlacierleIcicleModes[2] = {
    GlacierleIcicle_Grow,
    GlacierleIcicle_Fall,
};

static const HitboxDef sGlacierleIcicleHitboxDefs[21] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(5), PIXEL(16), PIXEL(8)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(5), PIXEL(16), PIXEL(8)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(5), PIXEL(16), PIXEL(11)},
           },
    [4] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(5), PIXEL(16), PIXEL(11)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(4), PIXEL(16), PIXEL(8)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(10), PIXEL(8), PIXEL(8)},
           },
    [7] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 1,
           range : {PIXEL(0), PIXEL(4), PIXEL(16), PIXEL(8)},
           },
    [8] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(10), PIXEL(8), PIXEL(8)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(4), PIXEL(16), PIXEL(8)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(12), PIXEL(8), PIXEL(9)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 1,
           range : {PIXEL(0), PIXEL(4), PIXEL(16), PIXEL(8)},
           },
    [12] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(12), PIXEL(8), PIXEL(9)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(4), PIXEL(16), PIXEL(8)},
           },
    [14] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(15), PIXEL(8), PIXEL(14)},
           },
    [15] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 1,
           range : {PIXEL(0), PIXEL(4), PIXEL(16), PIXEL(8)},
           },
    [16] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(15), PIXEL(8), PIXEL(14)},
           },
    [17] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(4), PIXEL(16), PIXEL(8)},
           },
    [18] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(19), PIXEL(8), PIXEL(22)},
           },
    [19] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 1,
           range : {PIXEL(0), PIXEL(4), PIXEL(16), PIXEL(8)},
           },
    [20] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(19), PIXEL(8), PIXEL(22)},
           },
};

static const u8 sGlacierleIcicleInitModes[2] = {0, 0};
// 伸び具合 (work[2]) ごとの割れたときの破片の数
static const u8 sGlacierleIcicleShardCounts[10] = {0, 1, 2, 2, 2, 3, 3, 3, 4, 4};
static const u8 sGlacierleIcicleHitboxDefIdx[10] = {0, 1, 1, 1, 3, 5, 9, 13, 17, 17};

static const MotionID sGlacierleIcicleMotions[10] = {
    MOTION(OM090_ICICLE, 0),
    MOTION(OM090_ICICLE, 0),
    MOTION(OM090_ICICLE, 1),
    MOTION(OM090_ICICLE, 2),
    MOTION(OM090_ICICLE, 3),
    MOTION(OM090_ICICLE, 4),
    MOTION(OM090_ICICLE, 5),
    MOTION(OM090_ICICLE, 6),
    MOTION(OM090_ICICLE, 7),
    MOTION(OM090_ICICLE, 7),
};
