#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "player/zero_mode.h"
#include "solid.h"
#include "sound.h"
#include "stagerun.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

// PantheonBase's snowboard
typedef struct Snowboard {
  HITBOX_ENTITY_HDR;  // 0x00
  u16 unk_b4;         // 0xB4
  s16 soundTimer;     // 0xB6, 滑る音を鳴らす間隔
  s32 frontY;         // 0xB8, ボードの先端の接地点の y, 段差を登るときに追いかける
  u8 unk_bc[8];       // 0xBC
} Snowboard;
static_assert(sizeof(Snowboard) == sizeof(Solid));

typedef void (*SnowboardFunc)(Snowboard*);

// 進んでいる向きのボードの先端の x 座標
static inline s32 Snowboard_GetFrontX(Snowboard* p) {
  s32 x = p->pos.x - PIXEL(30);
  if (VELOCITY(p)->x > 0) {
    x = p->pos.x + PIXEL(30);
  }
  return x;
}

static const HitboxDef sSnowboardHitboxDefs[2];
static const MotionID sSnowboardMotions[3];
static const u8 sSnowboardInitModes[4];
static const Rect sSnowboardSize;
static const SnowboardFunc sSnowboardPreUpdates[5];
static const SnowboardFunc sSnowboardModes[5];

struct Entity* CreatePantheonBaseOnSnowboard(struct Entity* board);

static void Snowboard_Init(Snowboard* p);
static void Snowboard_Update(Snowboard* p);
static void Snowboard_Die(Snowboard* p);

const SolidRoutine gSnowboardRoutine = {
    [ENTITY_INIT] = (void*)Snowboard_Init,
    [ENTITY_UPDATE] = (void*)Snowboard_Update,
    [ENTITY_DIE] = (void*)Snowboard_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

// 地面から 32 ピクセル上に浮くよう高さを合わせる, 進む先が登れない壁なら TRUE を返す
// 残差は高さ合わせの dy の下限クランプ (目標は比較のあと結果を使わず dy を計算し直す) と, それに伴うレジスタ割り当て
// 試済: 上限クランプ, 両側クランプ, 式を3回書くクランプ (いずれも不一致)
NON_MATCH static bool8 Snowboard_UpdateHeight(Snowboard* p) {
#ifdef NONMATCHING_C
  s32 floorY;
  s32 height;
  s32 push;
  bool8 soft;

  if (!Collision_GetAttrAt(p->pos.x, p->pos.y) && !Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8)) && !Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(16)) && !Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(24)) && !Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(32)) &&
      !Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(40))) {
    height = PIXEL(50);
    floorY = p->pos.y + height;
  } else {
    floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
    height = floorY - p->pos.y;
  }

  if (height < PIXEL(32)) {
    s32 dy;
    VELOCITY(p)->y = 0;
    dy = (PIXEL(32) - height) / 16;
    if (dy < -PIXEL(8)) {
      dy = -PIXEL(8);
    }
    p->pos.y -= dy;
  } else if (height < PIXEL(40)) {
    VELOCITY(p)->y = 0;
    p->pos.y = floorY - PIXEL(32);
  } else {
    VELOCITY(p)->y += 21;
    if (VELOCITY(p)->y > PIXEL(7)) {
      VELOCITY(p)->y = PIXEL(7);
    }
    p->pos.y += VELOCITY(p)->y;
  }

  soft = FALSE;
  push = Collision_PushOutUp(Snowboard_GetFrontX(p), p->frontY);
  if (GetTileAttr(Snowboard_GetFrontX(p), p->frontY) & TATTR_SOFT_PLATFORM) {
    soft = TRUE;
  }

  if (push != 0) {
    if ((push < 0) && (push > -PIXEL(10))) {
      p->frontY += push;
      return FALSE;
    }
    if (!soft) {
      return TRUE;
    }
    return FALSE;
  }

  if (!Collision_GetAttrAt(p->pos.x, p->frontY) && !Collision_GetAttrAt(p->pos.x, p->frontY + PIXEL(8)) && !Collision_GetAttrAt(p->pos.x, p->frontY + PIXEL(16)) && !Collision_GetAttrAt(p->pos.x, p->frontY + PIXEL(24)) && !Collision_GetAttrAt(p->pos.x, p->frontY + PIXEL(32)) &&
      !Collision_GetAttrAt(p->pos.x, p->frontY + PIXEL(40))) {
    p->frontY = p->pos.y;
  } else {
    floorY = Collision_FindFloorY(p->pos.x, p->frontY);
    if (floorY < p->pos.y) {
      p->frontY = floorY;
      return FALSE;
    }
    p->frontY = p->pos.y;
  }
  return FALSE;
#else
  INCFUNC("asm/func/Snowboard_UpdateHeight.inc");
#endif
}

static void Snowboard_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) { return; }

static void Snowboard_Init(Snowboard* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sSnowboardInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sSnowboardHitboxDefs, 24, Snowboard_OnHit);
  if (p->work[0] == 0) {
    p->pos.x = CAM->pos.x + PIXEL(168) - 1;
    SET_FACING(p, FALSE);
  } else {
    p->pos.x = CAM->pos.x - PIXEL(168);
    SET_FACING(p, TRUE);
  }
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(64);
  Hitbox_SetDefs(&p->body, sSnowboardHitboxDefs);
  p->unk_b4 = 0;
  p->link = CreatePantheonBaseOnSnowboard((Entity*)p);
  p->soundTimer = 0;
  Snowboard_Update(p);
}

// 画面から大きく離れたら消える, プレイヤーより下にあるときだけ乗れる足場になる
static void Snowboard_Update(Snowboard* p) {
  s32 dist = Camera_GetDistance(CAM, &p->pos);
  if ((IsOutOfStage(p->pos.x, p->pos.y) && (dist > PIXEL(64))) || (dist > PIXEL(128))) {
    p->flags2 &= ~ENTI_PHYSICS;
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if (pZero2->pos.y < p->pos.y - PIXEL(1)) {
    p->flags2 |= ENTI_PHYSICS;
    p->size = &sSnowboardSize;
    p->physicsAttr = TATTR_SOFT_PLATFORM | TATTR_B11 | SHAPE_BLOCK;
  } else {
    p->flags2 &= ~ENTI_PHYSICS;
  }

  p->soundTimer++;
  p->soundTimer %= 15;
  if ((p->soundTimer == 0) && (Camera_GetDistance(CAM, &p->pos) < PIXEL(64))) {
    if ((p->mode[1] == 1) || (p->mode[1] == 4)) {
      PlaySound(SE_UNK_127);
    } else {
      PlaySound(SE_UNK_126);
    }
  }
  (sSnowboardPreUpdates[p->mode[1]])(p);
  (sSnowboardModes[p->mode[1]])(p);
}

// 爆発して破片を飛ばし, 消える
static void Snowboard_Die(Snowboard* p) {
  Coords32 c;
  p->flags2 &= ~ENTI_PHYSICS;
  EXIT_BODY(p);
  c.x = p->pos.x - PIXEL(16);
  c.y = p->pos.y - PIXEL(8);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  c.x = p->pos.x + PIXEL(16);
  c.y = p->pos.y;
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sSnowboardMotions, 3);
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void Snowboard_PreUpdateNop(Snowboard* p) { return; }

static void Snowboard_Mode0(Snowboard* p) { return; }

// パンテオンベースを乗せて向いている方へ加速しながら滑る, 段差や壁に当たったら Mode2 で向きを変える
static void Snowboard_Mode1(Snowboard* p) {
  Entity* rider = p->link;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM109_PANTHEON_BASE, 13));
      Hitbox_SetDefs(&p->body, &sSnowboardHitboxDefs[0]);
      p->frontY = p->pos.y;
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      // FAKEMATCH(plus-minus-n)
      UNK_COORD(p)->x = -PIXEL(0.25);
      UNK_COORD(p)->x += (p->flags & X_FLIP) ? PIXEL(0.25) * 2 : 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x += UNK_COORD(p)->x;
      if (p->work[0] == 0) {
        if (VELOCITY(p)->x > PIXEL(3)) {
          VELOCITY(p)->x = PIXEL(3);
        }
        if (VELOCITY(p)->x < -PIXEL(3)) {
          VELOCITY(p)->x = -PIXEL(3);
        }
      } else {
        if (VELOCITY(p)->x > PIXEL(4)) {
          VELOCITY(p)->x = PIXEL(4);
        }
        if (VELOCITY(p)->x < -PIXEL(4)) {
          VELOCITY(p)->x = -PIXEL(4);
        }
      }
      UpdateSpriteAnimation(p);
      if (Snowboard_UpdateHeight(p)) {
        p->mode[1] = 2;
        p->mode[2] = 0;
      }
      break;
    }
  }
  if (rider->mode[0] >= ENTITY_DIE) {
    p->link = NULL;
    p->mode[1] = 3;
    p->mode[2] = 0;
  }
}

// 減速して止まったら向きを変える, 乗っているパンテオンベースが倒されたら Mode3 へ
static void Snowboard_Mode2(Snowboard* p) {
  Entity* rider = p->link;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 1;
      UNK_COORD(p)->x = -VELOCITY(p)->x;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      Snowboard_UpdateHeight(p);
      VELOCITY(p)->x += UNK_COORD(p)->x;
      if (--p->work[2] == 0) {
        SET_FACING(p, !(p->flags & X_FLIP));
        p->mode[1] = 1;
        p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (rider->mode[0] >= ENTITY_DIE) {
    p->link = NULL;
    p->mode[1] = 3;
    p->mode[2] = 0;
  }
}

// 乗り手がいなくなったので 32 フレームかけて止まり, 止まったあとプレイヤーが上に乗ったら Mode4 へ
static void Snowboard_Mode3(Snowboard* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM109_PANTHEON_BASE, 13));
      Hitbox_SetDefs(&p->body, &sSnowboardHitboxDefs[1]);
      p->work[2] = 32;
      p->work[3] = 0;
      UNK_COORD(p)->x = -VELOCITY(p)->x / p->work[2];
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0) {
        p->pos.x += VELOCITY(p)->x;
        VELOCITY(p)->x += UNK_COORD(p)->x;
        p->work[2]--;
      }
      if (Snowboard_UpdateHeight(p)) {
        VELOCITY(p)->x = -VELOCITY(p)->x;
        UNK_COORD(p)->x = -UNK_COORD(p)->x;
      }
      if ((p->work[2] == 0) && ((p->body).status & BODY_STATUS_HIT) && (pZero2->pos.y < p->pos.y - 8) && (pZero2->mode[1] == ZERO_GROUND)) {
        p->mode[1] = 4;
        p->mode[2] = 0;
      }
      p->work[3] = ((p->body).status & BODY_STATUS_HIT) != 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// プレイヤーを乗せて, プレイヤーの向きへ加速しながら滑る, 段差や壁に当たったら逆向きに滑る
static void Snowboard_Mode4(Snowboard* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sSnowboardHitboxDefs[0]);
      SetSpriteAnimation(p, MOTION(OM109_PANTHEON_BASE, 13));
      p->frontY = p->pos.y;
      VELOCITY(p)->x = 0;
      // FAKEMATCH(plus-minus-n)
      UNK_COORD(p)->x = -32;
      UNK_COORD(p)->x += (pZero2->flags & X_FLIP) ? 32 * 2 : 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x += UNK_COORD(p)->x;
      if (VELOCITY(p)->x > PIXEL(3.5)) {
        VELOCITY(p)->x = PIXEL(3.5);
      }
      if (VELOCITY(p)->x < -PIXEL(3.5)) {
        VELOCITY(p)->x = -PIXEL(3.5);
      }
      UpdateSpriteAnimation(p);
      if (Snowboard_UpdateHeight(p)) {
        VELOCITY(p)->x = -VELOCITY(p)->x;
        UNK_COORD(p)->x = -UNK_COORD(p)->x;
      }
      break;
    }
  }
}

static const SnowboardFunc sSnowboardPreUpdates[5] = {
    Snowboard_PreUpdateNop,
    Snowboard_PreUpdateNop,
    Snowboard_PreUpdateNop,
    Snowboard_PreUpdateNop,
    Snowboard_PreUpdateNop,
};

static const SnowboardFunc sSnowboardModes[5] = {
    Snowboard_Mode0,
    Snowboard_Mode1,
    Snowboard_Mode2,
    Snowboard_Mode3,
    Snowboard_Mode4,
};

static const HitboxDef sSnowboardHitboxDefs[2] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 16,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(7), PIXEL(62), PIXEL(22)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 255,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-1), PIXEL(58), PIXEL(8)},
           },
};

static const u8 sSnowboardInitModes[4] = {1, 1, 0, 0};
static const Rect sSnowboardSize = {0x0, 0x700, 0x3E00, 0x1000};

static const MotionID sSnowboardMotions[3] = {
    MOTION(OM109_PANTHEON_BASE, 14),
    MOTION(OM109_PANTHEON_BASE, 15),
    MOTION(OM109_PANTHEON_BASE, 15),
};
