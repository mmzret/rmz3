#include "enemy/hell_bouncer.h"

#include "boss.h"
#include "boss/tretista.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "random.h"
#include "score.h"
#include "vfx.h"
#include "world.h"

Entity* CreateTretistaArmorDebris(Coords32* c, u8 kind, MotionID m, u32 n);
void nop_0807fd1c(HitboxBody* body, Coords32* c1, Coords32* c2);

typedef bool32 (*HellBouncerBoolFunc)(HellBouncer*);
typedef void (*HellBouncerFunc)(HellBouncer*);

static const HitboxDef sHellBouncerHitboxDefs[9];
static const HellBouncerBoolFunc sHellBouncerUpdates1[3];
static const HellBouncerFunc sHellBouncerUpdates2[3];

void HellBouncer_Init(HellBouncer* p);
void HellBouncer_Update(HellBouncer* p);
void HellBouncer_Die(HellBouncer* p);

const EnemyRoutine gHellBouncerRoutine = {
    [ENTITY_INIT] = (void*)HellBouncer_Init,
    [ENTITY_UPDATE] = (void*)HellBouncer_Update,
    [ENTITY_DIE] = (void*)HellBouncer_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

HellBouncer* CreateHellBouncer(Entity* q, Coords32* c, u8 r2, u8 idx) {
  HellBouncer* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_HELL_BOUNCER);
    p->pos = *c;
    p->work[0] = r2, p->work[1] = idx;
    p->owner = q;
  }
  return p;
}

bool32 true_0807e5f0(HellBouncer* p);
bool32 true_0807ead8(HellBouncer* p);
bool32 true_0807f644(HellBouncer* p);

static const HellBouncerBoolFunc sHellBouncerUpdates1[3] = {
    true_0807e5f0,
    true_0807ead8,
    true_0807f644,
};

void HellBouncer_Mode0(HellBouncer* p);
void HellBouncer_Mode1(HellBouncer* p);
void HellBouncer_Mode2(HellBouncer* p);

static const HellBouncerFunc sHellBouncerUpdates2[3] = {
    HellBouncer_Mode0,
    HellBouncer_Mode1,
    HellBouncer_Mode2,
};

// トレテスタの部品として, 本体と同じ無敵の白塗りにし, work[0] == 1 なら本体の向きに合わせて始める
// 保留: 原典は p が r6, onHit の NULL が r5 で, 使われない 0 を r7 に置く (こちらは 2 命令少ない, mode の 0 の格納は原典と同じ形になった), 同じ INIT_BODY を if と else に置く / ハンドラを INIT_BODY に渡す / lastHp を先に書くのは試済
NON_MATCH void HellBouncer_Init(HellBouncer* p) {
#ifdef NONMATCHING_C
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags &= ~DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, sHellBouncerHitboxDefs, 64, NULL);
  p->lastHp = 64;
  HitboxBody_SetOnHit(nop_0807fd1c, &p->body);
  p->flags2 |= WHITE_PAINTABLE;
  p->invincibleID = (p->owner)->uniqueID;
  if (p->work[0] == 1) SET_FACING(p, ((p->owner)->flags & X_FLIP) != 0);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->unk_bc = 0;
  p->sync = 0;
  p->unk_b8 = p->work[1];
  p->damage = 0;
  p->unk_c1 = 0;
  p->soundWait = 0;
  if (p->work[0] == 1) {
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 27));
    UpdateSpriteAnimation(p);
  }
  HellBouncer_Update(p);
#else
  INCFUNC("asm/func/HellBouncer_Init.inc");
#endif
}

// トレテスタ本体と同じ白塗りと無敵にし, 受けたダメージを本体にも与える, 本体が倒れたら破片を出して消える
void HellBouncer_Update(HellBouncer* p) {
  Coords32 c;
  HitboxEntity* parent;
  p->damage = 0;
  if (gWhitePaintFlags[(p->owner)->invincibleID >> 5] & (1 << ((p->owner)->invincibleID & 0x1F))) {
    PaintEntityWhite((Entity*)p);
  } else {
    UpdateEntityPaletteID((Entity*)p);
  }
  if ((((HitboxEntity*)p->owner)->body).invincibleTime) {
    (p->body).invincibleTime = INVINCIBLE_LOCKED;
  } else {
    (p->body).invincibleTime &= ~INVINCIBLE_LOCKED;
  }
  if ((p->body).status & BODY_STATUS_WHITE) {
    s32 damage = p->lastHp - (p->body).hp;
    p->damage = damage;
    parent = (HitboxEntity*)p->owner;
    if ((parent->body).invincibleTime == 0) Hitbox_ApplySpikeDamage(&parent->body, p->damage);
  }
  if (p->soundWait == 0) {
    if ((p->body).status & BODY_STATUS_HIT) {
      p->soundWait = 60;
      PlaySound(SE_HANU_REFLECT);
    }
  } else {
    p->soundWait--;
  }
  if ((p->owner)->mode[0] > ENTITY_UPDATE) {
    u32 n;
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    n = RANDOM(gRng) & 3;
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateTretistaArmorDebris(&c, p->unk_b8, MOTION(CM171_TRETISTA, 40), n);
    CreateTretistaArmorDebris(&c, p->unk_b8, MOTION(CM171_TRETISTA, 41), n);
    CreateTretistaArmorDebris(&c, p->unk_b8, MOTION(CM171_TRETISTA, 42), n);
    CreateTretistaArmorDebris(&c, p->unk_b8, MOTION(CM171_TRETISTA, 43), n);
    HellBouncer_Die(p);
    return;
  }
  (sHellBouncerUpdates1[p->mode[1]])(p);
  if (IsFrozen(p)) {
    p->frozenMode = p->mode[1];
    return;
  }
  (sHellBouncerUpdates2[p->mode[1]])(p);
  p->lastHp = (p->body).hp;
}

// 倒されたとき, スコアとディスクの判定をして消える
void HellBouncer_Die(HellBouncer* p) {
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  p->flags &= ~DISPLAY;
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

bool32 true_0807e5f0(HellBouncer* _) { return TRUE; }

// トレテスタの横から跳ね出て画面の外から本体の前へ落ちてきて (重力 64 で 30 フレーム後に本体の高さへ着く速さ), 着地して構え, 振り向いて mode 1 に移る
// 着地の姿に替える高さは原典のまま本体のポインタから Boss 0x4000 個ぶん前を読む (本体の y - PIXEL(64) のつもりと思われる)
void HellBouncer_Mode0(HellBouncer* p) {
  s32 tx;
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 27));
      p->renderPrio = 25;
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[7]);
      if (p->unk_b8 == 0) {
        SET_FACING(p, FALSE);
        VELOCITY(p)->x = -PIXEL(8);
      } else {
        SET_FACING(p, TRUE);
        VELOCITY(p)->x = PIXEL(8);
      }
      VELOCITY(p)->y = -PIXEL(3.625);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        if (p->unk_b8 != 0) {
          p->mode[2] = 20;
        } else {
          p->mode[2]++;
        }
      }
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[5]);
      p->renderPrio = 23;
      if (!((p->owner)->flags & X_FLIP)) {
        SET_FACING(p, TRUE);
        p->pos.x = (p->owner)->pos.x - PIXEL(140);
        tx = (p->owner)->pos.x - PIXEL(16);
      } else {
        SET_FACING(p, FALSE);
        p->pos.x = (p->owner)->pos.x + PIXEL(140);
        tx = (p->owner)->pos.x + PIXEL(16);
      }
      p->pos.y = (p->owner)->pos.y - PIXEL(160);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 5));
      p->work[2] = 30;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -((p->work[2] * p->work[2] * 32 - ((p->owner)->pos.y - p->pos.y)) / p->work[2]);
      p->work[2]--;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] == 0 && p->pos.y > (&(((Boss*)p->owner) - PIXEL(64))->pos)->y) {
        p->work[3] = 1;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 6));
      }
      UpdateSpriteAnimation(p);
      if (p->pos.y > (p->owner)->pos.y) {
        p->pos.y = (p->owner)->pos.y;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 7));
      PlaySound(SE_TRETISTA_VOICE_d3);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5:
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 9));
      p->work[2] = 15;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
        SET_FACING(p, !(p->flags & X_FLIP));
      }
      break;
    }
    case 9: {
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 1));
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
    case 20: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[5]);
      p->renderPrio = 23;
      if (!((p->owner)->flags & X_FLIP)) {
        SET_FACING(p, FALSE);
        p->pos.x = (p->owner)->pos.x + PIXEL(140);
        tx = (p->owner)->pos.x - PIXEL(48);
      } else {
        SET_FACING(p, TRUE);
        p->pos.x = (p->owner)->pos.x - PIXEL(140);
        tx = (p->owner)->pos.x + PIXEL(48);
      }
      p->pos.y = (p->owner)->pos.y - PIXEL(160);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 5));
      p->work[2] = 30;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -((p->work[2] * p->work[2] * 32 - ((p->owner)->pos.y - p->pos.y)) / p->work[2]);
      p->work[2]--;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] == 0 && p->pos.y > (&(((Boss*)p->owner) - PIXEL(64))->pos)->y) {
        p->work[3] = 1;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 6));
      }
      UpdateSpriteAnimation(p);
      if (p->pos.y > (p->owner)->pos.y) {
        p->pos.y = (p->owner)->pos.y;
        p->mode[2]++;
      }
      break;
    }
    case 22: {
      PlaySound(SE_TRETISTA_VOICE_d3);
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 24: {
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 1));
      p->work[2] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 25: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_0807ead8(HellBouncer* _) { return TRUE; }

// ゼロに向かって跳ね回り, 壁に当たると折り返し, 最後はトレテスタ本体に戻る
void HellBouncer_Mode1(HellBouncer* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[1]);
      if (!(p->flags & X_FLIP)) {
        if (p->pos.x < pZero2->pos.x) {
          p->mode[2]++;
        } else {
          p->mode[2] = 4;
        }
      } else {
        if (p->pos.x > pZero2->pos.x) {
          p->mode[2]++;
        } else {
          p->mode[2] = 4;
        }
      }
      break;
    }
    case 1: {
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 9));
      p->work[2] = 15;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
        SET_FACING(p, !(p->flags & X_FLIP));
      }
      break;
    }
    case 4: {
      s32 tx;
      if (!(p->flags & X_FLIP)) {
        tx = p->pos.x - PIXEL(160);
      } else {
        tx = p->pos.x + PIXEL(160);
      }
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 2));
      if (p->work[1] == 0) {
        p->work[2] = 28;
      } else {
        p->work[2] = 40;
      }
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -(p->work[2] * ((p->work[2] + 1) >> 1) * 64 / p->work[2]);
      p->work[2]--;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 6: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 3));
      PlaySound(SE_TRETISTA_VOICE_d3);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      s32 dy, dx;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] == 0 && p->pos.y < (p->owner)->pos.y - PIXEL(18)) {
        p->work[3]++;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 4));
      } else if (p->work[3] == 1 && VELOCITY(p)->y > 0) {
        p->work[3]++;
        Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[5]);
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 5));
      } else if (p->work[3] == 2 && p->pos.y > (p->owner)->pos.y - PIXEL(18)) {
        p->work[3]++;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 6));
      }
      UpdateSpriteAnimation(p);
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy != 0 && abs(dy) < PIXEL(8)) {
        p->pos.y += dy;
        p->mode[2]++;
      } else if (!(p->flags & X_FLIP)) {
        dx = Collision_PushOutRight(p->pos.x - PIXEL(20), p->pos.y - PIXEL(8));
        if (dx != 0) {
          p->pos.x += dx;
          p->mode[2] = 10;
        } else if (p->pos.x - PIXEL(20) < ((Tretista*)p->owner)->leftWallX) {
          p->pos.x = ((Tretista*)p->owner)->leftWallX;
          p->mode[2] = 10;
        }
      } else {
        dx = Collision_PushOutLeft(p->pos.x + PIXEL(20), p->pos.y - PIXEL(8));
        if (dx != 0) {
          p->pos.x += dx;
          p->mode[2] = 10;
        } else if (p->pos.x + PIXEL(20) > ((Tretista*)p->owner)->rightWallX) {
          p->pos.x = ((Tretista*)p->owner)->rightWallX;
          p->mode[2] = 10;
        }
      }
      break;
    }
    case 8: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3:
    case 9: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2] = 4;
      break;
    }
    case 10: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 10));
      p->work[2] = 8;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) p->work[2]--;
      if (p->work[2] == 0 && p->work[3] == 0) {
        p->work[3] = 1;
        SET_FACING(p, !(p->flags & X_FLIP));
      }
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 12: {
      s32 tx;
      if (!(p->flags & X_FLIP)) {
        tx = p->pos.x - PIXEL(160);
      } else {
        tx = p->pos.x + PIXEL(160);
      }
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 3));
      PlaySound(SE_TRETISTA_VOICE_d3);
      if (p->work[1] == 0) {
        p->work[2] = 28;
      } else {
        p->work[2] = 40;
      }
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -((p->work[2] * ((p->work[2] + 1) >> 1) * 64 - (p->pos.y - (p->owner)->pos.y)) / p->work[2]);
      p->work[2]--;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 13: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] == 0 && p->pos.y < (p->owner)->pos.y - PIXEL(64)) {
        p->work[3]++;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 4));
      } else if (p->work[3] == 1 && VELOCITY(p)->y > 0) {
        p->work[3]++;
        Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[5]);
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 5));
      } else if (p->work[3] == 2 && p->pos.y > (p->owner)->pos.y - PIXEL(32)) {
        p->work[3]++;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 6));
      }
      UpdateSpriteAnimation(p);
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy != 0 && abs(dy) < PIXEL(8)) {
        p->pos.y += dy;
        p->mode[2] = 20;
      }
      break;
    }
    case 14: {
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 15: {
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 16: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[5]);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 6));
      p->pos.x = pZero2->pos.x;
      p->pos.y = (p->owner)->pos.y - PIXEL(180);
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = PIXEL(6);
      UNK_COORD(p)->y = (p->owner)->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 17: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->pos.y > UNK_COORD(p)->y) {
        p->pos.y = UNK_COORD(p)->y;
        p->mode[2]++;
      }
      break;
    }
    case 18: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[1]);
      PlaySound(SE_TRETISTA_VOICE_d3);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 19: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 1));
      p->work[2] = 6;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 22: {
      UpdateSpriteAnimation(p);
      if (p->work[1] == 0) {
        if (p->pos.x > (p->owner)->pos.x - PIXEL(32)) {
          if (p->flags & X_FLIP) {
            p->mode[2]++;
          } else {
            p->mode[2] = 30;
          }
        } else {
          if (!(p->flags & X_FLIP)) {
            p->mode[2]++;
          } else {
            p->mode[2] = 30;
          }
        }
      } else {
        if (p->pos.x > (p->owner)->pos.x + PIXEL(32)) {
          if (p->flags & X_FLIP) {
            p->mode[2]++;
          } else {
            p->mode[2] = 30;
          }
        } else {
          if (!(p->flags & X_FLIP)) {
            p->mode[2]++;
          } else {
            p->mode[2] = 30;
          }
        }
      }
      p->mode[2] = 40;
      break;
    }
    case 23: {
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 9));
      p->work[2] = 15;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 24: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
        SET_FACING(p, !(p->flags & X_FLIP));
      }
      break;
    }
    case 25: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2] = 30;
      break;
    }
    case 30: {
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 31: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 32: {
      s32 tx;
      if (p->work[1] == 0) {
        tx = (p->owner)->pos.x - PIXEL(32);
      } else {
        tx = (p->owner)->pos.x + PIXEL(32);
      }
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 3));
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[3]);
      PlaySound(SE_TRETISTA_VOICE_d3);
      p->work[2] = 20;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -PIXEL(3.125);
      p->work[2]--;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 33: {
      VELOCITY(p)->y += 80;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] == 0 && p->pos.y < (&(((Boss*)p->owner) - PIXEL(32))->pos)->y) {
        p->work[3]++;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 4));
      } else if (p->work[3] == 1 && VELOCITY(p)->y > 0) {
        p->work[3]++;
        Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[5]);
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 5));
      } else if (p->work[3] == 2 && p->pos.y > (&(((Boss*)p->owner) - PIXEL(32))->pos)->y) {
        p->work[3]++;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 6));
      }
      UpdateSpriteAnimation(p);
      if (p->pos.y >= (p->owner)->pos.y) {
        p->pos.y = (p->owner)->pos.y;
        p->mode[2]++;
      }
      break;
    }
    case 34: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 35: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 36: {
      if (p->work[1] == 0) {
        if (p->flags & X_FLIP) {
          p->mode[2] = 40;
        } else {
          p->mode[2]++;
        }
      } else {
        if (!(p->flags & X_FLIP)) {
          p->mode[2] = 40;
        } else {
          p->mode[2]++;
        }
      }
      p->mode[2] = 40;
      break;
    }
    case 37: {
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 9));
      p->work[2] = 15;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 38: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
        SET_FACING(p, !(p->flags & X_FLIP));
      }
      break;
    }
    case 39: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2] = 40;
      break;
    }
    case 40: {
      p->sync = 1;
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 41: {
      UpdateSpriteAnimation(p);
      if (p->sync == 2) p->mode[2]++;
      break;
    }
    case 42: {
      if (p->work[1] == 0) {
        VELOCITY(p)->x = PIXEL(5.5);
      } else {
        VELOCITY(p)->x = -PIXEL(5.5);
      }
      VELOCITY(p)->y = -PIXEL(7.5);
      SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 2));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 43: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 44: {
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[3]);
      PlaySound(SE_TRETISTA_VOICE_d3);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 45: {
      VELOCITY(p)->y += 8;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] == 0 && p->pos.y < (&(((Boss*)p->owner) - PIXEL(48))->pos)->y) p->work[3]++;
      UpdateSpriteAnimation(p);
      if (p->pos.y < (p->owner)->pos.y - PIXEL(180)) p->mode[2]++;
      break;
    }
    case 46: {
      Entity* parent;
      s32 v;
      p->renderPrio = 25;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 27));
      Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[7]);
      p->work[2] = 18;
      if (p->work[1] == 0) {
        SET_FACING(p, FALSE);
        parent = p->owner;
        p->pos.x = parent->pos.x - PIXEL(160);
        v = p->pos.x + PIXEL(17);
      } else {
        SET_FACING(p, TRUE);
        parent = p->owner;
        p->pos.x = parent->pos.x + PIXEL(160);
        v = p->pos.x - PIXEL(17);
      }
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = parent->pos.x - v;
      VELOCITY(p)->x /= p->work[2];
      parent = p->owner;
      v = parent->pos.y;
      p->pos.y = v - PIXEL(160);
      v = p->pos.y + PIXEL(43);
      // FAKEMATCH(staged-store)
      VELOCITY(p)->y = parent->pos.y - v;
      VELOCITY(p)->y /= p->work[2];
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 47: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->sync = 3;
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

bool32 true_0807f644(HellBouncer* _) { return TRUE; }

// 画面の端から跳ねて出てきてトレテスタ本体の上に戻る, work[1] で 1 体目と 2 体目の動きを分ける
void HellBouncer_Mode2(HellBouncer* p) {
  if (p->work[1] == 0) {
    switch (p->mode[2]) {
      case 0: {
        p->cuePartner = FALSE;
        p->flags |= DISPLAY;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 8));
        p->renderPrio = 25;
        VELOCITY(p)->x = -PIXEL(2);
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        p->pos.x += VELOCITY(p)->x;
        UpdateSpriteAnimation(p);
        if ((p->motion).state == 4) PlaySound(SE_TRETISTA_VOICE_d3);
        if (p->pos.x < UNK_COORD(p)->x + PIXEL(96)) p->cuePartner = TRUE;
        if (p->pos.x < UNK_COORD(p)->x + PIXEL(64)) p->mode[2]++;
        break;
      }
      case 2: {
        p->sync = 1;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 11));
        VELOCITY(p)->y = -PIXEL(2.5);
        VELOCITY(p)->x = PIXEL(1.5);
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 3: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) p->mode[2]++;
        break;
      }
      case 4: {
        PlaySound(SE_TRETISTA_VOICE_d3);
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 12));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 5: {
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        UpdateSpriteAnimation(p);
        if (p->pos.y > pZero2->pos.y) {
          p->pos.y = pZero2->pos.y;
          p->mode[2]++;
        }
        break;
      }
      case 6: {
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 13));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 7: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) p->mode[2]++;
        break;
      }
      case 8: {
        p->sync = 1;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 1));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 9: {
        UpdateSpriteAnimation(p);
        if (p->sync == 2) p->mode[2]++;
        break;
      }
      case 10: {
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 9));
        p->work[2] = 15;
        p->work[3] = 0;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 11: {
        UpdateSpriteAnimation(p);
        if ((p->work[2] == 0 || --p->work[2] == 0) && p->work[3] == 0) {
          p->work[3] = 1;
          SET_FACING(p, !(p->flags & X_FLIP));
        }
        if (IsSpriteAnimEnd(p)) p->mode[2]++;
        break;
      }
      case 12: {
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 2));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 13: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) p->mode[2]++;
        break;
      }
      case 14: {
        VELOCITY(p)->x = PIXEL(6);
        VELOCITY(p)->y = -PIXEL(7);
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 3));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 15: {
        VELOCITY(p)->y += 32;
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        UpdateSpriteAnimation(p);
        if (p->pos.y < (p->owner)->pos.y - PIXEL(120)) p->mode[2]++;
        break;
      }
      case 16: {
        Entity* parent;
        s32 v;
        p->renderPrio = 25;
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 27));
        Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[7]);
        p->work[2] = 32;
        SET_FACING(p, TRUE);
        parent = p->owner;
        p->pos.x = parent->pos.x + PIXEL(160);
        v = p->pos.x - PIXEL(17);
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = parent->pos.x - v;
        VELOCITY(p)->x /= p->work[2];
        v = parent->pos.y;
        p->pos.y = v - PIXEL(160);
        v = p->pos.y + PIXEL(43);
        // FAKEMATCH(staged-store)
        VELOCITY(p)->y = parent->pos.y - v;
        VELOCITY(p)->y /= p->work[2];
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 17: {
        UpdateSpriteAnimation(p);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        if (p->work[2] == 0 || --p->work[2] == 0) {
          p->sync = 3;
          SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        }
        break;
      }
    }
  } else {
    switch (p->mode[2]) {
      case 0: {
        p->flags &= ~DISPLAY;
        p->cuePartner = FALSE;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        if (((HellBouncer*)p->link)->cuePartner == TRUE) p->mode[2]++;
        break;
      }
      case 2: {
        s32 tx;
        p->flags |= DISPLAY;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 5));
        p->renderPrio = 23;
        SET_FACING(p, TRUE);
        tx = UNK_COORD(p)->x + PIXEL(132);
        p->work[2] = 40;
        VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
        VELOCITY(p)->y = -((p->work[2] * p->work[2] * 32 - (pZero2->pos.y - p->pos.y)) / p->work[2]);
        p->work[3] = 0;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 3: {
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        if (p->work[3] == 0 && p->pos.y > pZero2->pos.y - PIXEL(96)) {
          p->work[3]++;
          SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 6));
        }
        UpdateSpriteAnimation(p);
        if (p->work[2] == 0 || --p->work[2] == 0) {
          p->pos.y = pZero2->pos.y;
          p->mode[2]++;
        }
        break;
      }
      case 4: {
        p->sync = 1;
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 7));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 5: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) p->mode[2]++;
        break;
      }
      case 6: {
        PlaySound(SE_TRETISTA_VOICE_d3);
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 9));
        p->work[2] = 15;
        p->work[3] = 0;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 7: {
        UpdateSpriteAnimation(p);
        if ((p->work[2] == 0 || --p->work[2] == 0) && p->work[3] == 0) {
          p->work[3] = 1;
          SET_FACING(p, !(p->flags & X_FLIP));
        }
        if (IsSpriteAnimEnd(p)) p->mode[2]++;
        break;
      }
      case 8: {
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 1));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 9: {
        UpdateSpriteAnimation(p);
        if (p->sync == 2) p->mode[2]++;
        break;
      }
      case 10: {
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 2));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 11: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) p->mode[2]++;
        break;
      }
      case 12: {
        VELOCITY(p)->x = -PIXEL(6);
        VELOCITY(p)->y = -PIXEL(7);
        SetSpriteAnimation(p, MOTION(CM172_TRETISTA_HELLBOUNCER, 3));
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 13: {
        VELOCITY(p)->y += 32;
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        UpdateSpriteAnimation(p);
        if (p->pos.y < (p->owner)->pos.y - PIXEL(120)) p->mode[2]++;
        break;
      }
      case 14: {
        Entity* parent;
        s32 v;
        p->renderPrio = 25;
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 27));
        Hitbox_SetDefs(&p->body, &sHellBouncerHitboxDefs[7]);
        p->work[2] = 32;
        SET_FACING(p, FALSE);
        parent = p->owner;
        p->pos.x = parent->pos.x - PIXEL(160);
        v = p->pos.x + PIXEL(17);
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = parent->pos.x - v;
        VELOCITY(p)->x /= p->work[2];
        v = parent->pos.y;
        p->pos.y = v - PIXEL(160);
        v = p->pos.y + PIXEL(43);
        // FAKEMATCH(staged-store)
        VELOCITY(p)->y = parent->pos.y - v;
        VELOCITY(p)->y /= p->work[2];
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 15: {
        UpdateSpriteAnimation(p);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        if (p->work[2] == 0 || --p->work[2] == 0) {
          p->sync = 3;
          SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        }
        break;
      }
    }
  }
}

void nop_0807fd1c(HitboxBody* body, Coords32* c1, Coords32* c2) {}

static const HitboxDef sHellBouncerHitboxDefs[9] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(5), -PIXEL(17), PIXEL(58), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {-PIXEL(26), -PIXEL(16), PIXEL(20), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(5), -PIXEL(36), PIXEL(37), PIXEL(56)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {-PIXEL(24), -PIXEL(69), PIXEL(22), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(5), -PIXEL(33), PIXEL(61), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {-PIXEL(22), -PIXEL(27), PIXEL(22), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(5), -PIXEL(17), PIXEL(55), PIXEL(23)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {-PIXEL(5), -PIXEL(17), PIXEL(55), PIXEL(23)},
     },
};  // 0x08367D98
