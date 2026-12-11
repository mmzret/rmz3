#include "camera.h"
#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world_collision.h"

typedef struct GrandCannon {
  HITBOX_ENTITY_HDR;  // 0x00
  struct GrandCannonProps {
    Entity* elfx;  // 0xB4, ElementEffect
    u8 swayPhase;  // 0xB8, 砲身の狙いをサインで揺らす位相
    u8 unk_005;
    u16 unk_006;
    bool8 is_right;
    u8 unk_009;
    u8 unk_00a;
    u8 unk_00b;
    u8 unk_00c[4];
  } props;  // 0xB4
} GrandCannon;
static_assert(sizeof(GrandCannon) == sizeof(Enemy));

typedef void (*GrandCannonFunc)(GrandCannon*);

void CreateGrandCannonBomb(Coords32* c, s32 amplitude, u8 angle);
void FUN_080b834c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

static const HitboxDef sGrandCannonHitboxDefs[3];
static const Rect sGrandCannonSize;
static const MotionID sGrandCannonMotions[4];
static const Coords32 sGrandCannonElementCoord;
static const u8 sGrandCannonInitModes[2];

static void GrandCannon_Init(GrandCannon* p);
static void GrandCannon_Update(GrandCannon* p);
static void GrandCannon_Die(GrandCannon* p);
static void GrandCannon_Dissappear(GrandCannon* p);

const EnemyRoutine gGrandCannonRoutine = {
    [ENTITY_INIT] = (void*)GrandCannon_Init,
    [ENTITY_UPDATE] = (void*)GrandCannon_Update,
    [ENTITY_DIE] = (void*)GrandCannon_Die,
    [ENTITY_DISAPPEAR] = (void*)GrandCannon_Dissappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// グランドキャノンの砲台の方を生成
static void CreateGrandCannonBattery(GrandCannon* turret) {
  GrandCannon* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    p->owner = (void*)turret;
    INIT_ENEMY_ROUTINE(p, ENEMY_GRAND_CANNON);
    p->work[0] = GRAND_CANNON_BATTERY;
    p->flags2 |= WHITE_PAINTABLE;
    p->invincibleID = turret->uniqueID;
  }
}

static void GrandCannon_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_WHITE) {
    Entity* q = (body->opponent)->owner;
    GrandCannon* p = (GrandCannon*)body->owner;
    if (q->kind == ENTITY_PROJECTILE && q->id == 3) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      p->mode[1] = 0;
    }
  }
}

static bool8 tryKillGrandCannon(GrandCannon* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    GrandCannon_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void nop_0806937c(GrandCannon* p);
static void grandcannon_08069380(GrandCannon* p);

static const GrandCannonFunc sGrandCannonUpdates1[4] = {
    nop_0806937c,
    nop_0806937c,
    nop_0806937c,
    grandcannon_08069380,
};

static void GrandCannon_Mode0(GrandCannon* p);
void GrandCannon_MoveTurret(GrandCannon* p);
void GrandCannon_BombShot(GrandCannon* p);
void GrandCannon_Mode3(GrandCannon* p);

static const GrandCannonFunc sGrandCannonUpdates2[4] = {
    GrandCannon_Mode0,
    GrandCannon_MoveTurret,
    GrandCannon_BombShot,
    GrandCannon_Mode3,
};

static bool8 FUN_08069098(GrandCannon* p) {
  if ((p->props).elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sGrandCannonUpdates1[p->mode[1]])(p);
          (sGrandCannonUpdates2[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if (IsFrozen(p)) return TRUE;
        p->mode[3] = 0;
        break;
      }
    }
  }
  return FALSE;
}

static void FUN_0806910c(GrandCannon* p) {
  if ((p->props).elfx == NULL) {
    if ((p->body).status & BODY_STATUS_WHITE) {
      (p->props).elfx = Element_ApplyEffect(0, (HitboxEntity*)p, &sGrandCannonElementCoord);
      if ((p->props).elfx != NULL) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
    }
  }
}

static void GrandCannon_Init(GrandCannon* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sGrandCannonInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);

  if (p->work[0] == GRAND_CANNON_TURRET) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    if (FLAG(gSystemSaveData.flags, MOD_105) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, sGrandCannonHitboxDefs, 12, NULL);
    } else {
      INIT_BODY(p, sGrandCannonHitboxDefs, 8, NULL);
    }
    HitboxBody_SetOnHit(GrandCannon_OnHit, &p->body);
    CreateGrandCannonBattery(p);
    (p->props).elfx = NULL;
  } else {
    (p->props).swayPhase = 0;
  }

  GrandCannon_Update(p);
}

// 砲台 (GRAND_CANNON_BATTERY) は本体 (owner) が倒れたら一緒に消え, 本体はやられ判定と凍結を処理してから行動する
static void GrandCannon_Update(GrandCannon* p) {
  if (p->work[0] == GRAND_CANNON_BATTERY) {
    Entity* turret = p->owner;
    if (IS_METTAUR) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if (turret->mode[0] == ENTITY_EXIT) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if (turret->mode[0] > ENTITY_UPDATE) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      p->mode[1] = 2;
      GrandCannon_Die(p);
      return;
    }
  } else {
    if (tryKillGrandCannon(p)) return;
    FUN_0806910c(p);
    if (FUN_08069098(p)) return;
  }
  (sGrandCannonUpdates1[p->mode[1]])(p);
  (sGrandCannonUpdates2[p->mode[1]])(p);
}

void GrandCannon_Death0(GrandCannon* p);
void GrandCannon_Death1(GrandCannon* p);
void GrandCannon_Death2(GrandCannon* p);

static void GrandCannon_Die(GrandCannon* p) {
  static const GrandCannonFunc sGrandCannonDeads[3] = {
      GrandCannon_Death0,
      GrandCannon_Death1,
      GrandCannon_Death2,
  };
  if (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sGrandCannonDeads[p->mode[1]])(p);
}

static void GrandCannon_Dissappear(GrandCannon* p) {
  p->flags2 &= ~ENTI_PHYSICS;
  DeleteEnemy((Entity*)p);
}

static void nop_0806937c(GrandCannon* p) { return; }

static void grandcannon_08069380(GrandCannon* p) {
  Entity* elfx = (p->props).elfx;
  if (elfx == NULL || Element_IsEffectDone(elfx)) {
    (p->props).elfx = NULL;
    Hitbox_SetDefs(&p->body, sGrandCannonHitboxDefs);
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

static void GrandCannon_Mode0(GrandCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sGrandCannonHitboxDefs[1]);
      p->flags2 |= ENTI_PHYSICS;
      p->size = &sGrandCannonSize;
      p->physicsAttr = TATTR_SLIP | SHAPE_BLOCK;
      SetSpriteAnimation(p, MOTION(OM007_GRAND_CANNON, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sGrandCannonHitboxDefs[3] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(4), PIXEL(0), PIXEL(8), PIXEL(16)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-9), PIXEL(28), PIXEL(22)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-8), PIXEL(28), PIXEL(24)},
           },
};  // 0x08366260

static const Coords32 sGrandCannonElementCoord = {PIXEL(0), 0xFFFFF000};  // 0x083662A8

static const u8 sGrandCannonInitModes[2] = {0, 1};  // 0x083662B0

static const Rect sGrandCannonSize = {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(38)};  // 0x083662B4

static const MotionID sGrandCannonMotions[4] = {
    MOTION(OM007_GRAND_CANNON, 5),
    MOTION(OM007_GRAND_CANNON, 6),
    MOTION(OM007_GRAND_CANNON, 7),
    MOTION(OM007_GRAND_CANNON, 2),
};  // 0x083662BC

// 砲身をゼロの方へゆっくり向け, 一定時間たって画面内にいれば爆弾を撃つ (GrandCannon_BombShot)
void GrandCannon_MoveTurret(GrandCannon* p) {
  GrandCannon* turret = (GrandCannon*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM007_GRAND_CANNON, 3));
      p->work[2] = 120;
      p->pos.x = turret->pos.x;
      p->pos.y = turret->pos.y - PIXEL(6);
      UNK_COORD(p)->x = pZero2->pos.x - p->pos.x;
      p->angle = 0x40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx;
      UpdateSpriteAnimation(p);
      if ((turret->props).elfx != NULL) break;
      if (IsFrozen(turret)) break;
      p->pos.x = turret->pos.x;
      p->pos.y = turret->pos.y - PIXEL(6);
      dx = pZero2->pos.x - p->pos.x;
      dx -= UNK_COORD(p)->x;
      UNK_COORD(p)->x += dx / 16;
      dx = UNK_COORD(p)->x + SIN((p->props).swayPhase) * 8;
      (p->props).swayPhase += 4;
      if (dx > 0) {
        if (dx < PIXEL(16)) {
          dx = PIXEL(16);
        } else if (dx > PIXEL(120)) {
          dx = PIXEL(120);
        }
        dx -= PIXEL(16);
        dx = 0x40 - (dx * 40) / PIXEL(104);
      } else {
        if (dx > -PIXEL(16)) {
          dx = -PIXEL(16);
        } else if (dx < -PIXEL(120)) {
          dx = -PIXEL(120);
        }
        dx += PIXEL(16);
        dx = (dx * 40) / -PIXEL(104) + 0x40;
      }
      p->angle = -dx - 0x80;
      if (--p->work[2] == 0) {
        if (Camera_GetDistance(CAM, &p->pos) < PIXEL(16)) {
          p->mode[1] = 2, p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

// 砲口の向きに爆弾を撃ち, 少し待ってから砲台の旋回 (GrandCannon_MoveTurret) に戻る
void GrandCannon_BombShot(GrandCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      u8 angle;
      PlaySound(SE_ENEMY_BOMB);
      angle = p->angle + 0x80;
      // FAKEMATCH(staged-store)
      c.x = p->pos.x;
      c.x += COS(angle) * 28;
      c.y = p->pos.y;
      c.y += SIN(angle) * 28;
      PlaySound(SE_ENEMY_BOMB);
      CreateGrandCannonBomb(&c, PIXEL(5), angle);
      p->work[2] = 4;
      SetSpriteAnimation(p, MOTION(OM007_GRAND_CANNON, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1] = 1;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

void GrandCannon_Mode3(GrandCannon* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sGrandCannonHitboxDefs[2]);
    p->mode[2]++;
  }
}

// 爆発して破片を飛ばし, アイテムとディスクを落として消える
void GrandCannon_Death0(GrandCannon* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sGrandCannonMotions, 3);
  TryDropItem(3, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  p->flags2 &= ~ENTI_PHYSICS;
}

// 斬られたとき, ゼロの方を向いて斬られた姿になり, 破片を飛ばしてから爆発する (GrandCannon_Death0)
void GrandCannon_Death1(GrandCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = (pZero2->pos.x - p->pos.x > 0);
      SET_FACING(p, isRight);
      p->pos.x -= isRight * PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM007_GRAND_CANNON, 1));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      {
        // 破片を飛ばす速さ, ゼロと反対の向きへ飛ばす
        s32 speed = PIXEL(0.375);
        c.x = speed - isRight * PIXEL(0.75);
        c.y = PIXEL(0.25);
      }
      FUN_080b834c((Entity*)p, &p->pos, &c, 0, (MotionID*)&sGrandCannonMotions[3], 24);
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) GrandCannon_Death0(p);
      break;
    }
  }
}

// 本体 (owner) が消えるのを待って, 一緒に消える
void GrandCannon_Death2(GrandCannon* p) {
  if ((p->owner)->mode[0] == ENTITY_EXIT) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}
