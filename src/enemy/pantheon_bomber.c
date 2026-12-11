#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "score.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct PantheonBomber {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 x_b4;           // 0xB4
  u8 xflip;           // 0xB8, 向き (X_FLIP を立てるか)
  u8 unk_b9;          // 0xB9
  u8 hitSide;         // 0xBA, シールドブーメランなどで倒されたときの攻撃の来た側, 0xFF: 右, 0xFE: 左
  u8 unk_bb;          // 0xBB
  void* elfx;         // 0xBC, Element FX
  u8 unk_c0[4];       // 0xC0
} PantheonBomber;
static_assert(sizeof(PantheonBomber) == sizeof(Enemy));

typedef bool32 (*PantheonBomberBoolFunc)(PantheonBomber*);
typedef void (*PantheonBomberFunc)(PantheonBomber*);

static const HitboxDef sPantheonBomberHitboxDefs[5];
static const Coords32 sPantheonBomberElementCoord;

static void PantheonBomber_Init(PantheonBomber* p);
static void PantheonBomber_Update(PantheonBomber* p);
static void PantheonBomber_Die(PantheonBomber*);

const EnemyRoutine gPantheonBomberRoutine = {
    [ENTITY_INIT] = (void*)PantheonBomber_Init,
    [ENTITY_UPDATE] = (void*)PantheonBomber_Update,
    [ENTITY_DIE] = (void*)PantheonBomber_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Projectile* CreatePantheonBomb(Coords32*, Coords32*, u8);
Entity* CreatePBomberDebrisBody(Coords32*, u8);
Entity* CreatePBomberDebrisParts(Coords32*, u8, MotionID, u32);

PantheonBomber* Unused_CreatePantheonBomber(Coords32* c, u8 mode) {
  PantheonBomber* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_BOMBER);
    p->pos = *c;
    p->work[0] = mode;
  }
  return p;
}

static void PantheonBomber_OnHit(HitboxBody* body, Coords32* c, Coords32* _);

static void PantheonBomber_Init(PantheonBomber* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (FLAG(gSystemSaveData.flags, MOD_P_BOMBER) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sPantheonBomberHitboxDefs, 12, NULL);
  } else {
    INIT_BODY(p, sPantheonBomberHitboxDefs, 8, NULL);
  }
  HitboxBody_SetOnHit(PantheonBomber_OnHit, &p->body);
  p->x_b4 = p->pos.x;
  (*VELOCITY(p)) = p->pos;
  p->xflip = 0;
  p->elfx = NULL;
  p->unk_b9 = 0;
  p->pos.x -= PIXEL(8);
  p->pos.y += PIXEL(8);
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 3));
    UpdateSpriteAnimation(p);
  }
  p->hitSide = 0;
  PantheonBomber_Update(p);
}

static bool32 nop_08086338(PantheonBomber* p);
static bool32 nop_080863a0(PantheonBomber* p);
static bool32 nop_08086414(PantheonBomber* p);
static bool32 nop_080865d0(PantheonBomber* p);
static bool32 nop_080865f8(PantheonBomber* p);
static bool32 nop_08086600(PantheonBomber* p);

static void PantheonBomber_Mode0(PantheonBomber* p);
static void PantheonBomber_Mode1(PantheonBomber*);
static void PantheonBomber_Mode2(PantheonBomber*);
static void PantheonBomber_Mode3(PantheonBomber* p);
static void PantheonBomber_Mode4(PantheonBomber* p);
static void PantheonBomber_Mode5(PantheonBomber* p);

static bool8 pBomber_08086628(PantheonBomber* p);

static void PantheonBomber_Update(PantheonBomber* p) {
  static const PantheonBomberBoolFunc sPantheonBomberUpdates1[6] = {
      nop_08086338,
      nop_080863a0,
      nop_08086414,
      nop_080865d0,
      nop_080865f8,
      nop_08086600,
  };
  static const PantheonBomberFunc sPantheonBomberUpdates2[6] = {
      PantheonBomber_Mode0,
      PantheonBomber_Mode1,
      PantheonBomber_Mode2,
      PantheonBomber_Mode3,
      PantheonBomber_Mode4,
      PantheonBomber_Mode5,
  };

  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    PantheonBomber_Die(p);
    return;
  }

  (sPantheonBomberUpdates1[p->mode[1]])(p);
  pBomber_08086628(p);

  if (p->elfx == NULL && IsFrozen(p)) return;
  if (p->elfx != NULL) {
    if (Element_IsEffectDone(p->elfx)) {
      Hitbox_SetDefs(&p->body, &sPantheonBomberHitboxDefs[1]);
      p->elfx = NULL;
    } else {
      Hitbox_SetDefs(&p->body, &sPantheonBomberHitboxDefs[2]);
    }
  } else {
    (sPantheonBomberUpdates2[p->mode[1]])(p);
  }
}

// 倒されたとき, 斬られていれば破片を飛ばして跳ね上がってから落ちて, そうでなければその場で, 煙と破片を出して消える
static void PantheonBomber_Die(PantheonBomber* p) {
  Coords32 c;
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 6));
      if ((p->body).status & BODY_STATUS_DEAD) {
        if ((p->body).status & BODY_STATUS_SLASHED) {
          p->mode[2] = 1;
        } else {
          p->mode[2] = 10;
        }
      } else {
        p->mode[2] = 10;
      }
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      FALLTHROUGH;
    }
    case 1:
    case 10: {
      p->mode[2]++;
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 6));
      UpdateSpriteAnimation(p);
      p->work[3] = 0;
      VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreatePBomberDebrisBody(&c, p->xflip);
      if (p->xflip == 0) {
        c.x -= PIXEL(8);
        c.y += PIXEL(8);
        VELOCITY(p)->x = PIXEL(0.5);
      } else {
        c.x += PIXEL(8);
        c.y += PIXEL(8);
        VELOCITY(p)->x = -PIXEL(0.5);
      }
      if (p->hitSide == 0xFF) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else if (p->hitSide == 0xFE) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      } else if (pZero2->pos.x > p->pos.x) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      }
      TryDropItem(4, &p->pos);
      VELOCITY(p)->y = -PIXEL(1.5);
      p->work[2] = 50;
      p->mode[2]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.016));
      p->pos.x += VELOCITY(p)->x;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        {
          u32 n = RANDOM(gRng) & 3;
          Coords32 c2;
          c2.x = p->pos.x;
          c2.y = p->pos.y;
          CreatePBomberDebrisParts(&c2, p->xflip, MOTION(OM105_PANTHEON_BOMBER, 8), n);
          CreatePBomberDebrisParts(&c2, p->xflip, MOTION(OM105_PANTHEON_BOMBER, 9), n);
          CreatePBomberDebrisParts(&c2, p->xflip, MOTION(OM105_PANTHEON_BOMBER, 10), n);
        }
        PlaySound(SE_ENEMY_EXPLODE);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        return;
      }
      if (p->work[2] == 0 || --p->work[2] != 0) return;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreatePBomberDebrisParts(&c2, p->xflip, MOTION(OM105_PANTHEON_BOMBER, 8), n);
        CreatePBomberDebrisParts(&c2, p->xflip, MOTION(OM105_PANTHEON_BOMBER, 9), n);
        CreatePBomberDebrisParts(&c2, p->xflip, MOTION(OM105_PANTHEON_BOMBER, 10), n);
      }
      PlaySound(SE_ENEMY_EXPLODE);
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
    case 11: {
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      PlaySound(SE_ENEMY_EXPLODE);
      TryDropItem(4, &p->pos);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreatePBomberDebrisParts(&c2, p->xflip, MOTION(OM105_PANTHEON_BOMBER, 8), n);
        CreatePBomberDebrisParts(&c2, p->xflip, MOTION(OM105_PANTHEON_BOMBER, 9), n);
        CreatePBomberDebrisParts(&c2, p->xflip, MOTION(OM105_PANTHEON_BOMBER, 10), n);
      }
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
  }
}

static bool32 nop_08086338(PantheonBomber* p) { return TRUE; }

static void PantheonBomber_Mode0(PantheonBomber* p) {
  switch (p->mode[2]) {
    case 0: {
      GotoSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 4), 2, 1);
      Hitbox_SetDefs(&p->body, &sPantheonBomberHitboxDefs[0]);
      p->unk_b9 = 0;
      p->work[2] = 48;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 nop_080863a0(PantheonBomber* p) { return TRUE; }

// アニメの決まったコマで当たり判定を元に戻し, 32 フレームでモード 2 へ
static void PantheonBomber_Mode1(PantheonBomber* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 4));
      p->unk_b9 = 0;
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx == 2 && (p->motion).duration == 1) Hitbox_SetDefs(&p->body, &sPantheonBomberHitboxDefs[0]);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 nop_08086414(PantheonBomber* p) { return TRUE; }

// 構えてから向きを変え, 爆弾を投げて, 少し待ってからモード 1 に戻る
static void PantheonBomber_Mode2(PantheonBomber* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 3));
      p->unk_b9 = 0;
      Hitbox_SetDefs(&p->body, &sPantheonBomberHitboxDefs[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx == 2 && (p->motion).duration == 1) Hitbox_SetDefs(&p->body, &sPantheonBomberHitboxDefs[1]);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 0));
      p->unk_b9 = 1;
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 5));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx == 3 && p->work[2] == 0) {
        Coords32 c;
        c.x = p->pos.x - PIXEL(8);
        c.y = p->pos.y - PIXEL(14);
        CreatePantheonBomb(&c, &c, RANDOM(gRng) & 1);
        p->work[2] = 1;
      }
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 6: {
      p->work[2] = 18;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 8: {
      if (RANDOM(gRng) & 1) {
        SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 1));
      } else {
        SetSpriteAnimation(p, MOTION(OM105_PANTHEON_BOMBER, 2));
      }
      p->work[2] = 64;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 10: {
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 nop_080865d0(PantheonBomber* p) { return TRUE; }

static void PantheonBomber_Mode3(PantheonBomber* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sPantheonBomberHitboxDefs[2]);
    p->mode[2]++;
  }
}

static bool32 nop_080865f8(PantheonBomber* p) { return TRUE; }

static void PantheonBomber_Mode4(PantheonBomber* p) {}

static bool32 nop_08086600(PantheonBomber* p) { return TRUE; }

static void PantheonBomber_Mode5(PantheonBomber* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sPantheonBomberHitboxDefs[2]);
    p->mode[2]++;
  }
}

static bool8 pBomber_08086628(PantheonBomber* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sPantheonBomberElementCoord);
  }
  return TRUE;
}

static void PantheonBomber_OnHit(HitboxBody* body, Coords32* c, Coords32* _) {
  const u8 atktype = (body->opponent)->hitDef->attr.atk.type;
  if ((atktype == ATK_SHIELD_BOOMERANG) || (atktype == ATK_UNK14) || (atktype == ATK_UNK15)) {
    PantheonBomber* p = (PantheonBomber*)body->owner;
    if ((p->body).status & BODY_STATUS_DEAD) {
      if (p->pos.x < c->x) {
        p->hitSide = 0xFF;
      } else {
        p->hitSide = 0xFE;
      }
    }
  }
}

static const HitboxDef sPantheonBomberHitboxDefs[5] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(7), PIXEL(22), PIXEL(19)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(7), PIXEL(22), PIXEL(19)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(7), PIXEL(22), PIXEL(19)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(7), PIXEL(22), PIXEL(19)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(7), PIXEL(22), PIXEL(19)},
     },
};

static const Coords32 sPantheonBomberElementCoord = {PIXEL(0), PIXEL(0)};
