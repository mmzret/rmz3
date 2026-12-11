#include "enemy/claveker.h"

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
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef void (*ClavekerFunc)(Claveker*);

typedef bool32 (*ClavekerBoolFunc)(Claveker*);

Entity* FUN_080aed8c(Entity*, Coords32*, Coords32*, u8);
Entity* CreateClavekerDebrisBody(Coords32*, u8);
Entity* CreateClavekerDebrisParts(Coords32*, u8, MotionID, u32);

static const HitboxDef sClavekerHitboxDefs[3];
static const Coords32 sClavekerElementCoord;

static void Claveker_Init(Claveker* p);
static void Claveker_Update(Claveker* p);
void Claveker_Die(Claveker* p);

const EnemyRoutine gClavekerRoutine = {
    [ENTITY_INIT] = (void*)Claveker_Init,
    [ENTITY_UPDATE] = (void*)Claveker_Update,
    [ENTITY_DIE] = (void*)Claveker_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static Claveker* Unused_CreateClaveker(Coords32* c, u8 n) {
  Claveker* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CLAVEKER);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static void Claveker_OnHit(HitboxBody* body, Coords32* c, Coords32* _);

static void Claveker_Init(Claveker* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (FLAG(gSystemSaveData.flags, MOD_CLAVEKER) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, &sClavekerHitboxDefs[1], 14, NULL);
  } else {
    INIT_BODY(p, &sClavekerHitboxDefs[1], 10, NULL);
  }
  HitboxBody_SetOnHit(Claveker_OnHit, &p->body);
  p->pos.y = Collision_FindCeilingY(p->pos.x, p->pos.y);
  p->initX = p->pos.x;
  p->xflip = 0;
  p->elfx = NULL;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 0));
    UpdateSpriteAnimation(p);
  }
  p->hitSide = 0;
  Claveker_Update(p);
}

static bool32 FUN_0808eb20(Claveker* p);
static bool32 FUN_0808ebb0(Claveker* p);
static bool32 FUN_0808effc(Claveker* p);
static bool32 FUN_0808f158(Claveker* p);
static bool32 FUN_0808f198(Claveker* p);
static bool32 FUN_0808f1a0(Claveker* p);

void Claveker_Mode0(Claveker* p);
void Claveker_Mode1(Claveker* p);
void Claveker_Mode2(Claveker* p);
static void Claveker_Mode3(Claveker* p);
static void Claveker_Mode4(Claveker* p);
static void Claveker_Mode5(Claveker* p);

static bool8 Claveker_ApplyElementHit(Claveker* p);

static void Claveker_Update(Claveker* p) {
  static const ClavekerBoolFunc sClavekerUpdates1[6] = {
      FUN_0808eb20,
      FUN_0808ebb0,
      FUN_0808effc,
      FUN_0808f158,
      FUN_0808f198,
      FUN_0808f1a0,
  };
  static const ClavekerFunc sClavekerUpdates2[6] = {
      Claveker_Mode0,
      Claveker_Mode1,
      Claveker_Mode2,
      Claveker_Mode3,
      Claveker_Mode4,
      Claveker_Mode5,
  };

  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Claveker_Die(p);
    return;
  }

  (sClavekerUpdates1[p->mode[1]])(p);
  Claveker_ApplyElementHit(p);

  if (IsFrozen(p) && p->mode[1] != 2 && p->mode[1] != 3 && p->mode[1] != 5 && p->mode[1] != 4) {
    p->mode[1] = 0, p->mode[2] = 0;
  }
  if (p->elfx == NULL && IsFrozen(p)) {
    p->unk_ba = p->mode[1];
    return;
  }
  if (IsFrozen(p)) {
    p->mode[1] = 0, p->mode[2] = 0;
  }
  if (p->elfx != NULL) {
    if (Element_IsEffectDone(p->elfx)) {
      Hitbox_SetDefs(&p->body, &sClavekerHitboxDefs[1]);
      p->elfx = NULL;
      p->mode[1] = 0, p->mode[2] = 0;
    } else {
      Hitbox_SetDefs(&p->body, &sClavekerHitboxDefs[2]);
    }
  } else {
    (sClavekerUpdates2[p->mode[1]])(p);
  }
}

// 倒されたとき, 斬られていれば破片を飛ばして跳ねてから, そうでなければその場で, 煙と破片を出して消える
void Claveker_Die(Claveker* p) {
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
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 5));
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
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 5));
      UpdateSpriteAnimation(p);
      p->work[3] = 0;
      VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateClavekerDebrisBody(&c, p->xflip);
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
      TryDropItem(1, &p->pos);
      VELOCITY(p)->y = PIXEL(0.5);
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
          CreateClavekerDebrisParts(&c2, p->xflip, MOTION(OM117_CLAVEKER, 7), n);
          CreateClavekerDebrisParts(&c2, p->xflip, MOTION(OM117_CLAVEKER, 8), n);
          CreateClavekerDebrisParts(&c2, p->xflip, MOTION(OM117_CLAVEKER, 9), n);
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
        CreateClavekerDebrisParts(&c2, p->xflip, MOTION(OM117_CLAVEKER, 7), n);
        CreateClavekerDebrisParts(&c2, p->xflip, MOTION(OM117_CLAVEKER, 8), n);
        CreateClavekerDebrisParts(&c2, p->xflip, MOTION(OM117_CLAVEKER, 9), n);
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
      TryDropItem(1, &p->pos);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreateClavekerDebrisParts(&c2, p->xflip, MOTION(OM117_CLAVEKER, 7), n);
        CreateClavekerDebrisParts(&c2, p->xflip, MOTION(OM117_CLAVEKER, 8), n);
        CreateClavekerDebrisParts(&c2, p->xflip, MOTION(OM117_CLAVEKER, 9), n);
      }
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
  }
}

static bool32 FUN_0808eb20(Claveker* p) { return TRUE; }

// 画面に近づくまで待ち, 近づいたら天井に張り付いて 32 フレーム後にモード 1 へ
void Claveker_Mode0(Claveker* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 0));
      Hitbox_SetDefs(&p->body, &sClavekerHitboxDefs[1]);
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (Camera_GetDistance(CAM, &p->pos) < PIXEL(64)) {
        p->pos.y = Collision_FindCeilingY(p->pos.x, p->pos.y);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 FUN_0808ebb0(Claveker* p) { return TRUE; }

// 天井を伝ってゼロの 48 ドット手前まで横に歩き (最初から近ければ離れる), 壁や足場の切れ目で向きを変え, 着いたら撃つモードへ
void Claveker_Mode1(Claveker* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 1));
      Hitbox_SetDefs(&p->body, &sClavekerHitboxDefs[1]);
      if (pZero2->pos.x > p->pos.x) {
        UNK_COORD(p)->x = pZero2->pos.x - PIXEL(48);
        if ((pZero2->pos.x - p->pos.x > 0) ? (pZero2->pos.x - p->pos.x >= PIXEL(48)) : (p->pos.x - pZero2->pos.x >= PIXEL(48))) {
          p->mode[3] = FALSE;
        } else {
          p->mode[3] = TRUE;
        }
      } else {
        UNK_COORD(p)->x = pZero2->pos.x + PIXEL(48);
        if ((p->pos.x - pZero2->pos.x > 0) ? (p->pos.x - pZero2->pos.x >= PIXEL(48)) : (pZero2->pos.x - p->pos.x >= PIXEL(48))) {
          p->mode[3] = FALSE;
        } else {
          p->mode[3] = TRUE;
        }
      }
      p->work[2] = RANDOM(gRng) % 20 + 60;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx;
      if (p->mode[3] == 0) {
        if (pZero2->pos.x > p->pos.x) {
          if (Collision_FindCeilingY(p->pos.x + PIXEL(20), p->pos.y + PIXEL(10)) < p->pos.y) {
            p->mode[2] = 3;
          } else {
            p->pos.x += PIXEL(3);
            dx = Collision_PushOutLeft(p->pos.x + PIXEL(20), p->pos.y);
            if (dx != 0) {
              p->work[3] = 1;
              p->pos.x += dx;
              p->mode[2] = 3;
            } else if ((pZero2->pos.x - p->pos.x > 0) ? (pZero2->pos.x - p->pos.x < PIXEL(48)) : (p->pos.x - pZero2->pos.x < PIXEL(48))) {
              p->pos.x = pZero2->pos.x - PIXEL(48);
              p->mode[2]++;
            }
          }
        } else {
          if (Collision_FindCeilingY(p->pos.x - PIXEL(20), p->pos.y + PIXEL(10)) < p->pos.y) {
            p->mode[2] = 3;
          } else {
            p->pos.x -= PIXEL(3);
            dx = Collision_PushOutRight(p->pos.x - PIXEL(20), p->pos.y);
            if (dx != 0) {
              p->work[3] = 1;
              p->pos.x += dx;
              p->mode[2] = 3;
            } else if ((p->pos.x - pZero2->pos.x > 0) ? (p->pos.x - pZero2->pos.x < PIXEL(48)) : (pZero2->pos.x - p->pos.x < PIXEL(48))) {
              p->pos.x = pZero2->pos.x + PIXEL(48);
              p->mode[2]++;
            }
          }
        }
      } else {
        if (pZero2->pos.x > p->pos.x) {
          if (Collision_FindCeilingY(p->pos.x - PIXEL(20), p->pos.y + PIXEL(10)) < p->pos.y) {
            p->mode[2] = 3;
          } else {
            p->pos.x -= PIXEL(3);
            dx = Collision_PushOutRight(p->pos.x - PIXEL(20), p->pos.y);
            if (dx != 0) {
              p->work[3] = 1;
              p->pos.x += dx;
              p->mode[2] = 3;
            } else if ((p->pos.x - pZero2->pos.x > 0) ? (p->pos.x - pZero2->pos.x >= PIXEL(48)) : (pZero2->pos.x - p->pos.x >= PIXEL(48))) {
              p->pos.x = pZero2->pos.x - PIXEL(48);
              p->mode[2]++;
            }
          }
        } else {
          if (Collision_FindCeilingY(p->pos.x + PIXEL(20), p->pos.y + PIXEL(10)) < p->pos.y) {
            p->mode[2] = 3;
          } else {
            p->pos.x += PIXEL(3);
            dx = Collision_PushOutLeft(p->pos.x + PIXEL(20), p->pos.y);
            if (dx != 0) {
              p->work[3] = 1;
              p->pos.x += dx;
              p->mode[2] = 3;
            } else if ((pZero2->pos.x - p->pos.x > 0) ? (pZero2->pos.x - p->pos.x >= PIXEL(48)) : (p->pos.x - pZero2->pos.x >= PIXEL(48))) {
              p->pos.x = pZero2->pos.x + PIXEL(48);
              p->mode[2]++;
            }
          }
        }
      }
      if ((p->pos.x - p->initX > 0) ? (p->pos.x - p->initX > PIXEL(160)) : (p->initX - p->pos.x > PIXEL(160))) {
        if (p->pos.x > p->initX) {
          p->pos.x = p->initX + PIXEL(160);
        } else {
          p->pos.x = p->initX - PIXEL(160);
        }
        if ((p->pos.x - pZero2->pos.x > 0) ? (p->pos.x - pZero2->pos.x < PIXEL(48)) : (pZero2->pos.x - p->pos.x < PIXEL(48))) {
          p->mode[2] = 2;
        } else {
          p->mode[2] = 3;
        }
      }
      if (p->mode[2] == 2 && (p->motion).cmdIdx == 0) SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 0));
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if ((p->motion).cmdIdx == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
        break;
      }
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx == 7) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 11));
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      break;
    }
    case 4: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->pos.x == p->initX + PIXEL(160)) {
        if (pZero2->pos.x < p->initX + PIXEL(208)) {
          p->mode[1] = 2, p->mode[2] = 0;
        }
      } else {
        if (pZero2->pos.x > p->pos.x - PIXEL(48)) {
          p->mode[1] = 2, p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

static bool32 FUN_0808effc(Claveker* p) { return TRUE; }

// 構えてから黄色い弾を 6 フレームごとに 8 発撃ち, 構えを解いてモード 1 に戻る
void Claveker_Mode2(Claveker* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 0));
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 4: {
      p->work[2] = 8;
      p->unk_b9 = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      Coords32 c;
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 3));
      p->work[3] = 6;
      c.x = p->pos.x;
      c.y = p->pos.y + PIXEL(26);
      FUN_080aed8c((Entity*)p, &c, &c, 0);
      PlaySound(SE_CLAVEKER_ATK);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (--p->work[3] == 0) {
        if (--p->work[2] == 0) {
          p->mode[2]++;
        } else {
          p->mode[2] = 5;
        }
      }
      break;
    }
    case 7: {
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 9: {
      SetSpriteAnimation(p, MOTION(OM117_CLAVEKER, 0));
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 11: {
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 FUN_0808f158(Claveker* p) { return TRUE; }

static void Claveker_Mode3(Claveker* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sClavekerHitboxDefs[2]);
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

static bool32 FUN_0808f198(Claveker* p) { return TRUE; }

static void Claveker_Mode4(Claveker* p) {}

static bool32 FUN_0808f1a0(Claveker* p) { return TRUE; }

static void Claveker_Mode5(Claveker* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sClavekerHitboxDefs[2]);
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

static bool8 Claveker_ApplyElementHit(Claveker* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sClavekerElementCoord);
    if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        p->mode[1] = 3, p->mode[2] = 0;
      } else if ((p->body).hitElement == ELEMENT_ICE) {
        p->mode[1] = 5, p->mode[2] = 0;
      }
    }
  }
  return TRUE;
}

static void Claveker_OnHit(HitboxBody* body, Coords32* c, Coords32* _) {
  const u8 atktype = (body->opponent)->hitDef->attr.atk.type;
  if ((atktype == ATK_SHIELD_BOOMERANG) || (atktype == ATK_UNK14) || (atktype == ATK_UNK15)) {
    Claveker* p = (Claveker*)body->owner;
    if ((p->body).status & BODY_STATUS_DEAD) {
      if (p->pos.x < c->x) {
        p->hitSide = 0xFF;
      } else {
        p->hitSide = 0xFE;
      }
    }
  }
}

static const HitboxDef sClavekerHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(11), PIXEL(30), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(11), PIXEL(30), PIXEL(22)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), PIXEL(11), PIXEL(30), PIXEL(22)},
     },
};

static const Coords32 sClavekerElementCoord = {PIXEL(0), PIXEL(12)};
