#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "quake.h"
#include "solid.h"
#include "stage/old_residential.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

// 旧居住区の崩れる岩の足場, プレイヤーが乗ると地形の岩と入れ替わり, しばらく揺れてから落ちる

static const Rect sCrumblingRockSize;

static const HitboxDef sCrumblingRockHitboxDefs[2];
static const HitboxDef sCrumblingRockFallHitboxDefs[2];

static const s32 sCrumblingRockShakeX[8];
static const s32 sCrumblingRockShakeY[8];

static void CrumblingRock_Init(Solid* p);
static void CrumblingRock_Update(Solid* p);
static void CrumblingRock_Die(Solid* p);

const SolidRoutine gCrumblingRockRoutine = {
    [ENTITY_INIT] = CrumblingRock_Init,
    [ENTITY_UPDATE] = CrumblingRock_Update,
    [ENTITY_DIE] = CrumblingRock_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static void CrumblingRock_Init(Solid* p) {
  if (GetTileAttr(p->pos.x, p->pos.y) == 0) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  INIT_BODY(p, &sCrumblingRockHitboxDefs[0], 0, NULL);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->pos.x += PIXEL(8);
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) + 1;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  CrumblingRock_Update(p);
}

static void CrumblingRock_Update(Solid* p) {
  if ((p->body).status & BODY_STATUS_HIT) {
    if ((ZERO_B4(pZero2)->status).body != BODY_CHIP_LIGHT) {
      INIT_BODY(p, &sCrumblingRockFallHitboxDefs[0], 0, NULL);
      p->flags |= DISPLAY;
      p->flags |= FLIPABLE;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM068_OLD_RESIDENTIAL_FALL_ROCK, 0) | p->work[0]);
      SET_SOLID_ROUTINE(p, ENTITY_DIE);
      CrumblingRock_Die(p);
    }
  }
}

// 地形の岩を消して自分が代わりに足場になり, 45 フレーム揺れて土煙を出したあと落ち, 地面かプレイヤーに当たると割れて点滅しながら落ちていく
static void CrumblingRock_Die(Solid* p) {
  Coords32 c;
  switch (p->mode[1]) {
    case 0: {
      OldResidential_RemoveCrumblingRock(&p->pos);
      p->flags2 |= ENTI_PHYSICS;
      p->size = (Rect*)&sCrumblingRockSize;
      p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
      p->spr.c = UNK_COORD(p);
      if (!isSoundPlaying(SE_UNK_11d)) {
        PlaySound(SE_UNK_11d);
      }
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      UNK_COORD(p)->x = p->pos.x + PIXEL(sCrumblingRockShakeX[p->work[2] & 7]);
      UNK_COORD(p)->y = p->pos.y + PIXEL(sCrumblingRockShakeY[p->work[2] & 7]);
      p->work[2]++;
      if ((p->work[2] & 3) == 0) {
        c.y = p->pos.y + PIXEL(p->work[2]);
        if (p->work[2] & 4) {
          c.x = p->pos.x + PIXEL(17);
        } else {
          c.x = p->pos.x - PIXEL(17);
        }
        if (GetTileAttr(c.x, c.y) != 0) {
          CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        }
      }
      if (p->work[2] < 45) {
        break;
      }
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 2: {
      c.x = p->pos.x - PIXEL(8);
      c.y = p->pos.y + PIXEL(16);
      if (((p->body).status & BODY_STATUS_HIT) || (Collision_PushOutUpTilesOnly(c.x, c.y) != 0) || (Collision_PushOutUpTilesOnly(c.x + PIXEL(16), c.y) != 0)) {
        EXIT_BODY(p);
        p->flags2 &= ~ENTI_PHYSICS;
        SetSpriteAnimation(p, MOTION(OM068_OLD_RESIDENTIAL_FALL_ROCK, 3));
        VELOCITY(p)->y = 0;
        AppendQuake(2, &p->pos);
        p->work[3] = 0;
        if (!isSoundPlaying(SE_UNK_41)) {
          PlaySound(SE_UNK_41);
        }
        p->mode[1]++;
      }
      FALLTHROUGH;
    }
    case 3: {
      if (p->mode[1] == 3) {
        if (p->work[3]++ & 1) {
          p->flags &= ~DISPLAY;
        } else {
          p->flags |= DISPLAY;
        }
      }
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y < PIXEL(7)) {
        VELOCITY(p)->y += PIXEL(0.125);
      }
      UNK_COORD(p)->y = p->pos.y += VELOCITY(p)->y;
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(48)) {
        p->flags &= ~DISPLAY;
        EXIT_BODY(p);
        p->flags2 &= ~ENTI_PHYSICS;
        SET_SOLID_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}

static const HitboxDef sCrumblingRockHitboxDefs[2] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 255,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(5), PIXEL(34), PIXEL(12)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           damage : 255,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
};

static const HitboxDef sCrumblingRockFallHitboxDefs[2] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(16), PIXEL(8), PIXEL(18)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           damage : 1,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
};

static const Rect sCrumblingRockSize = {
    PIXEL(0),
    PIXEL(8),
    PIXEL(32),
    PIXEL(16),
};

static const s32 sCrumblingRockShakeX[8] = {
    -1,
    0,
    1,
    0,
    -1,
    0,
    1,
    0,
};

static const s32 sCrumblingRockShakeY[8] = {
    -1,
    1,
    0,
    -1,
    1,
    -1,
    0,
    1,
};
