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
#include "stage/energy_facility.h"
#include "vfx.h"
#include "vfx/battle.h"

void* CreateMothjiroScaleDust(Coords32* c, u8 kind);
void* CreateMothjiroDebrisBody(Coords32* c, u8 kind);
Entity* CreateMothjiroDebrisParts(Coords32* c, u8 kind, MotionID m, u32 val);
typedef struct Mothjiro {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 dist;           // 0xB4, 目指す場所までの残りの距離
  Coords32 c_b8;      // 0xB8
  void* enti_c0;      // 0xC0, Entity*
} Mothjiro;
static_assert(sizeof(Mothjiro) == sizeof(Enemy));

typedef bool32 (*MothjiroBoolFunc)(Mothjiro*);
typedef void (*MothjiroFunc)(Mothjiro*);

bool32 Mothjiro_FindTarget(Mothjiro* p);

static const HitboxDef sMothjiroHitboxDefs[3];
static const Coords32 sMothjiroElementCoord;

void Mothjiro_Init(Mothjiro* p);
void Mothjiro_Update(Mothjiro* p);
void Mothjiro_Die(Mothjiro* p);

const EnemyRoutine gMothjiroRoutine = {
    [ENTITY_INIT] = (void*)Mothjiro_Init,
    [ENTITY_UPDATE] = (void*)Mothjiro_Update,
    [ENTITY_DIE] = (void*)Mothjiro_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Mothjiro* Unused_CreateMothjiro(Coords32* c, u8 r1) {
  Mothjiro* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_MOTHJIRO);
    p->pos = *c;
    p->work[0] = r1;
  }
  return p;
}

static const MothjiroBoolFunc sMothjiroUpdates1[7];
static const MothjiroFunc sMothjiroUpdates2[7];
bool8 Mothjiro_ApplyElementHit(Mothjiro* p);
void Mothjiro_OnHit(HitboxBody*, Coords32*, Coords32*);

// 改造カードに合わせて体力を決め, 置かれた位置を覚えて最初の更新をする
// 残差 (103 対 105 命令): 原典は c_b8 を決めるときに pos.x を読み直す, こちらは unk_coord.x に入れた値 (r2) を持ち回して 2 命令少ない
//   unk_coord を構造体の代入 ((*UNK_COORD(p)) = p->pos) にすると c_b8 の読み直しは一致するが, 原典は unk_coord を x, y の 2 文で写している (ldr / str が 2 組) ので, そこが崩れる
//   形の似た一致済みの PantheonBomber_Init は x_b4 = pos.x と d = pos の構造体代入で, c_b8 に当たる処理はない
// 試済: unk_coord / d / c_b8 をメンバのアドレス経由で書く, pos をアドレス経由で読む, unk_coord と d の連鎖代入, c_b8 をカンマで 1 行, c_b8 をポインタ変数で書く
// 未: unk_coord.x と y の間で別のメンバを書く順, d の代入を c_b8 のあとに動かした上で原典の並びに戻す方法, Tier C
NON_MATCH void Mothjiro_Init(Mothjiro* p) {
#ifdef NONMATCHING_C
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (FLAG(gSystemSaveData.flags, MOD_MOTHJIRO) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, &sMothjiroHitboxDefs[1], 10, NULL);
  } else {
    INIT_BODY(p, &sMothjiroHitboxDefs[1], 6, NULL);
  }
  HitboxBody_SetOnHit(Mothjiro_OnHit, &p->body);
  UNK_COORD(p)->x = p->pos.x;
  UNK_COORD(p)->y = p->pos.y;
  (*VELOCITY(p)) = p->pos;
  p->enti_c0 = NULL;
  (&p->c_b8)->x = p->pos.x - PIXEL(64);
  (&p->c_b8)->y = p->pos.y - PIXEL(80);
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM107_MOTHJIRO, 0));
    UpdateSpriteAnimation(p);
  }
  p->work[1] = 0;
  Mothjiro_Update(p);
#else
  INCFUNC("asm/func/Mothjiro_Init.inc");
#endif
}

void Mothjiro_Update(Mothjiro* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Mothjiro_Die(p);
    return;
  }

  (sMothjiroUpdates1[p->mode[1]])(p);
  Mothjiro_ApplyElementHit(p);
  if (p->enti_c0 == NULL && IsFrozen(p)) {
    return;
  }
  if (p->enti_c0 != NULL) {
    if (Element_IsEffectDone(p->enti_c0)) {
      Hitbox_SetDefs(&p->body, &sMothjiroHitboxDefs[1]);
      p->enti_c0 = NULL;
    }
  } else {
    (sMothjiroUpdates2[p->mode[1]])(p);
  }
}

// 倒されたとき, 斬られていれば羽を散らして胴が落ち, 地面に着くか 50 フレームたつと爆発する, そうでなければすぐ爆発する
void Mothjiro_Die(Mothjiro* p) {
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
      SetSpriteAnimation(p, MOTION(OM107_MOTHJIRO, 1));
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
      SetSpriteAnimation(p, MOTION(OM107_MOTHJIRO, 1));
      UpdateSpriteAnimation(p);
      p->work[3] = 0;
      VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateMothjiroDebrisBody(&c, (p->flags & X_FLIP) != 0);
      if (!(p->flags & X_FLIP)) {
        c.x -= PIXEL(8);
        c.y += PIXEL(8);
        VELOCITY(p)->x = PIXEL(0.5);
      } else {
        c.x += PIXEL(8);
        c.y += PIXEL(8);
        VELOCITY(p)->x = -PIXEL(0.5);
      }
      if (p->work[1] == 0xFF) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else if (p->work[1] == 0xFE) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      } else if (pZero2->pos.x > p->pos.x) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      }
      TryDropItem(2, &p->pos);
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
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        {
          Coords32 c2;
          u32 n = RANDOM(gRng) & 3;
          c2.x = p->pos.x, c2.y = p->pos.y;
          CreateMothjiroDebrisParts(&c2, (p->flags & X_FLIP) != 0, MOTION(OM107_MOTHJIRO, 4), n);
          CreateMothjiroDebrisParts(&c2, (p->flags & X_FLIP) != 0, MOTION(OM107_MOTHJIRO, 5), n);
          CreateMothjiroDebrisParts(&c2, (p->flags & X_FLIP) != 0, MOTION(OM107_MOTHJIRO, 6), n);
        }
        PlaySound(SE_ENEMY_EXPLODE);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        {
          Coords32 c2;
          u32 n = RANDOM(gRng) & 3;
          c2.x = p->pos.x, c2.y = p->pos.y;
          CreateMothjiroDebrisParts(&c2, (p->flags & X_FLIP) != 0, MOTION(OM107_MOTHJIRO, 4), n);
          CreateMothjiroDebrisParts(&c2, (p->flags & X_FLIP) != 0, MOTION(OM107_MOTHJIRO, 5), n);
          CreateMothjiroDebrisParts(&c2, (p->flags & X_FLIP) != 0, MOTION(OM107_MOTHJIRO, 6), n);
        }
        PlaySound(SE_ENEMY_EXPLODE);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
    case 11: {
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      PlaySound(SE_ENEMY_EXPLODE);
      TryDropItem(2, &p->pos);
      {
        Coords32 c2;
        u32 n = RANDOM(gRng) & 3;
        c2.x = p->pos.x, c2.y = p->pos.y;
        CreateMothjiroDebrisParts(&c2, (p->flags & X_FLIP) != 0, MOTION(OM107_MOTHJIRO, 4), n);
        CreateMothjiroDebrisParts(&c2, (p->flags & X_FLIP) != 0, MOTION(OM107_MOTHJIRO, 5), n);
        CreateMothjiroDebrisParts(&c2, (p->flags & X_FLIP) != 0, MOTION(OM107_MOTHJIRO, 6), n);
      }
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

bool32 nop_080881d8(Mothjiro* p) { return TRUE; }

// 置かれた位置から左右 192px, 上下 12px (8 往復ごとに 24px) を飛び回り, 120px 以内に狙う場所が見つかったら mode 1 で向かう
void Mothjiro_Mode0(Mothjiro* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM107_MOTHJIRO, 0));
      Hitbox_SetDefs(&p->body, &sMothjiroHitboxDefs[1]);
      p->work[2] = RANDOM(gRng) & 1;
      if (p->work[0] == 0) {
        SET_FACING(p, FALSE);
      } else {
        SET_FACING(p, TRUE);
      }
      p->work[3] = 0;
      p->mode[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Coords32 v;
      if (p->work[0] == 0) {
        if (!(p->flags & X_FLIP)) {
          p->pos.x -= PIXEL(1.5);
          if (UNK_COORD(p)->x - p->pos.x > PIXEL(192)) {
            p->pos.x = UNK_COORD(p)->x - PIXEL(192);
            SET_FACING(p, !(p->flags & X_FLIP));
          }
        } else {
          p->pos.x += PIXEL(1.5);
          if (UNK_COORD(p)->x - p->pos.x < 0) {
            p->pos.x = UNK_COORD(p)->x;
            SET_FACING(p, !(p->flags & X_FLIP));
          }
        }
      } else {
        if (!(p->flags & X_FLIP)) {
          p->pos.x -= PIXEL(1.5);
          if (p->pos.x - UNK_COORD(p)->x < 0) {
            p->pos.x = UNK_COORD(p)->x;
            SET_FACING(p, !(p->flags & X_FLIP));
          }
        } else {
          p->pos.x += PIXEL(1.5);
          if (p->pos.x - UNK_COORD(p)->x > PIXEL(192)) {
            p->pos.x = UNK_COORD(p)->x + PIXEL(192);
            SET_FACING(p, !(p->flags & X_FLIP));
          }
        }
      }
      if (p->work[3] <= 7) {
        if (p->work[2] == 0) {
          p->pos.y -= PIXEL(5);
          if (UNK_COORD(p)->y - p->pos.y > PIXEL(12)) {
            p->pos.y = UNK_COORD(p)->y - PIXEL(12);
            p->work[2] ^= 1;
            p->work[3]++;
          }
        } else {
          p->pos.y += PIXEL(5);
          if (p->pos.y - UNK_COORD(p)->y > PIXEL(12)) {
            p->pos.y = UNK_COORD(p)->y + PIXEL(12);
            p->work[2] ^= 1;
            p->work[3]++;
          }
        }
      } else {
        if (p->work[2] == 0) {
          p->pos.y -= PIXEL(5);
          if (UNK_COORD(p)->y - p->pos.y > PIXEL(24)) {
            p->pos.y = UNK_COORD(p)->y - PIXEL(24);
            p->work[2] ^= 1;
            p->work[3]++;
          }
        } else {
          p->pos.y += PIXEL(5);
          if (p->pos.y - UNK_COORD(p)->y > PIXEL(24)) {
            p->pos.y = UNK_COORD(p)->y + PIXEL(24);
            p->work[2] ^= 1;
            p->work[3]++;
          }
        }
        if (p->work[3] > 10) p->work[3] = 0;
      }
      if ((++p->mode[3] % 12) == 0) CreateMothjiroScaleDust(&p->pos, (p->flags & X_FLIP) != 0);
      UpdateSpriteAnimation(p);
      if (Mothjiro_FindTarget(p)) {
        s32 len;
        v.x = (p->c_b8).x - p->pos.x;
        v.y = (p->c_b8).y - p->pos.y;
        len = Sqrt((v.x >> 2) * (v.x >> 2) + (v.y >> 2) * (v.y >> 2)) << 2;
        if (len < PIXEL(120)) {
          p->dist = len;
          p->mode[1] = 1, p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

bool32 nop_080884a0(Mothjiro* p) { return TRUE; }

// c_b8 へ向けて 1 フレーム 2px で飛び, 鱗粉を撒きながら近づいたら mode 2, 狙う場所が無くなったら mode 3 に移る
void Mothjiro_Mode1(Mothjiro* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 len;
      SetSpriteAnimation(p, MOTION(OM107_MOTHJIRO, 0));
      VELOCITY(p)->x = (p->c_b8).x - p->pos.x;
      VELOCITY(p)->y = (p->c_b8).y - p->pos.y;
      len = Sqrt((VELOCITY(p)->x >> 2) * (VELOCITY(p)->x >> 2) + (VELOCITY(p)->y >> 2) * (VELOCITY(p)->y >> 2)) << 2;
      if (len != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x * PIXEL(1)) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y * PIXEL(1)) / len;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(2));
      VELOCITY(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, PIXEL(2));
      if (VELOCITY(p)->x > 0) {
        SET_FACING(p, TRUE);
      } else {
        SET_FACING(p, FALSE);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx, dy;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((++p->mode[3] % 12) == 0) CreateMothjiroScaleDust(&p->pos, (p->flags & X_FLIP) != 0);
      dx = ((p->c_b8).x - p->pos.x > 0) ? (p->c_b8).x - p->pos.x : p->pos.x - (p->c_b8).x;
      if (dx < PIXEL(80)) {
        dy = ((p->c_b8).y - p->pos.y > 0) ? (p->c_b8).y - p->pos.y : p->pos.y - (p->c_b8).y;
        if (dy < PIXEL(24)) {
          p->mode[1] = 2;
          p->mode[2] = 0;
        }
      }
      if (!Mothjiro_FindTarget(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

bool32 nop_080885f8(Mothjiro* p) { return TRUE; }

// 狙う場所の周りに決めた点を中心に左右 48px, 上下 12px (8 往復ごとに 24px) を飛び回り, 狙う場所が無くなったら mode 3 で元の位置へ戻る
void Mothjiro_Mode2(Mothjiro* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM107_MOTHJIRO, 0));
      Hitbox_SetDefs(&p->body, &sMothjiroHitboxDefs[1]);
      (*VELOCITY(p)) = (*UNK_COORD(p));
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      UNK_COORD(p)->x = (p->c_b8).x;
      // IDIOM(plus-minus-n)
      UNK_COORD(p)->x += JITTER(gRng, PIXEL(16));
      UNK_COORD(p)->y = (p->c_b8).y + RANDOM(gRng) % PIXEL(16);
      p->work[2] = RANDOM(gRng) & 1;
      p->work[3] = 0;
      p->mode[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[0] == 0) {
        if (!(p->flags & X_FLIP)) {
          p->pos.x -= PIXEL(1.5);
          if (UNK_COORD(p)->x - p->pos.x > PIXEL(48)) {
            p->pos.x = UNK_COORD(p)->x - PIXEL(48);
            SET_FACING(p, !(p->flags & X_FLIP));
          }
        } else {
          p->pos.x += PIXEL(1.5);
          if (p->pos.x - UNK_COORD(p)->x > PIXEL(48)) {
            p->pos.x = UNK_COORD(p)->x + PIXEL(48);
            SET_FACING(p, !(p->flags & X_FLIP));
          }
        }
      } else {
        if (!(p->flags & X_FLIP)) {
          p->pos.x -= PIXEL(1.5);
          if (UNK_COORD(p)->x - p->pos.x > PIXEL(48)) {
            p->pos.x = UNK_COORD(p)->x - PIXEL(48);
            SET_FACING(p, !(p->flags & X_FLIP));
          }
        } else {
          p->pos.x += PIXEL(1.5);
          if (p->pos.x - UNK_COORD(p)->x > PIXEL(48)) {
            p->pos.x = UNK_COORD(p)->x + PIXEL(48);
            SET_FACING(p, !(p->flags & X_FLIP));
          }
        }
      }
      if (p->work[3] <= 7) {
        if (p->work[2] == 0) {
          p->pos.y -= PIXEL(5);
          if (UNK_COORD(p)->y - p->pos.y > PIXEL(12)) {
            p->pos.y = UNK_COORD(p)->y - PIXEL(12);
            p->work[2] ^= 1;
            p->work[3]++;
          }
        } else {
          p->pos.y += PIXEL(5);
          if (p->pos.y - UNK_COORD(p)->y > PIXEL(12)) {
            p->pos.y = UNK_COORD(p)->y + PIXEL(12);
            p->work[2] ^= 1;
            p->work[3]++;
          }
        }
      } else {
        if (p->work[2] == 0) {
          p->pos.y -= PIXEL(5);
          if (UNK_COORD(p)->y - p->pos.y > PIXEL(24)) {
            p->pos.y = UNK_COORD(p)->y - PIXEL(24);
            p->work[2] ^= 1;
            p->work[3]++;
          }
        } else {
          p->pos.y += PIXEL(5);
          if (p->pos.y - UNK_COORD(p)->y > PIXEL(24)) {
            p->pos.y = UNK_COORD(p)->y + PIXEL(24);
            p->work[2] ^= 1;
            p->work[3]++;
          }
        }
        if (p->work[3] > 10) p->work[3] = 0;
      }
      if ((++p->mode[3] % 12) == 0) CreateMothjiroScaleDust(&p->pos, (p->flags & X_FLIP) != 0);
      UpdateSpriteAnimation(p);
      if (!Mothjiro_FindTarget(p)) {
        (*UNK_COORD(p)) = (*VELOCITY(p));
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 nop_0808889c(Mothjiro* p) { return TRUE; }

// 置かれた位置 (unk_coord) へ 1 フレーム 2px で戻り, 着いたら mode 0, 途中で 120px 以内に狙う場所が見つかったら mode 1 に移る
void Mothjiro_Mode3(Mothjiro* p) {
  Coords32 v;
  switch (p->mode[2]) {
    case 0: {
      s32 len;
      SetSpriteAnimation(p, MOTION(OM107_MOTHJIRO, 0));
      VELOCITY(p)->x = UNK_COORD(p)->x - p->pos.x;
      VELOCITY(p)->y = UNK_COORD(p)->y - p->pos.y;
      len = Sqrt((VELOCITY(p)->x >> 2) * (VELOCITY(p)->x >> 2) + (VELOCITY(p)->y >> 2) * (VELOCITY(p)->y >> 2)) << 2;
      if (len != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x * PIXEL(1)) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y * PIXEL(1)) / len;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(2));
      VELOCITY(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, PIXEL(2));
      p->dist = len;
      if (VELOCITY(p)->x > 0) {
        SET_FACING(p, TRUE);
      } else {
        SET_FACING(p, FALSE);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if ((++p->mode[3] % 12) == 0) CreateMothjiroScaleDust(&p->pos, (p->flags & X_FLIP) != 0);
      p->dist -= PIXEL(2);
      if (p->dist <= 0) p->mode[1] = 0, p->mode[2] = 0;
      if (Mothjiro_FindTarget(p)) {
        s32 len;
        v.x = (p->c_b8).x - p->pos.x;
        v.y = (p->c_b8).y - p->pos.y;
        len = Sqrt((v.x >> 2) * (v.x >> 2) + (v.y >> 2) * (v.y >> 2)) << 2;
        if (len < PIXEL(120)) {
          p->dist = len;
          p->mode[1] = 1, p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

bool32 nop_08088a1c(Mothjiro* p) { return TRUE; }

void Mothjiro_Mode4(Mothjiro* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sMothjiroHitboxDefs[2]);
    p->mode[2]++;
  }
}

bool32 nop_08088a44(Mothjiro* p) { return TRUE; }

void Mothjiro_Mode5(Mothjiro* p) {}

bool32 nop_08088a4c(Mothjiro* p) { return TRUE; }

void Mothjiro_Mode6(Mothjiro* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sMothjiroHitboxDefs[2]);
    p->mode[2]++;
  }
}

// 攻撃を受けたら属性エフェクトを付け, 雷か氷なら当たり判定を替える
bool8 Mothjiro_ApplyElementHit(Mothjiro* p) {
  if (p->enti_c0 == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->enti_c0 = (void*)Element_ApplyEffect(0, (HitboxEntity*)p, &sMothjiroElementCoord);
    if (p->enti_c0 != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        Hitbox_SetDefs(&p->body, &sMothjiroHitboxDefs[2]);
      } else if ((p->body).hitElement == ELEMENT_ICE) {
        Hitbox_SetDefs(&p->body, &sMothjiroHitboxDefs[2]);
      }
    }
  }
  return TRUE;
}

// エネルギー施設のエリアごとの狙う場所があれば c_b8 に入れる
bool32 Mothjiro_FindTarget(Mothjiro* p) {
  Coords32* r = EnergyFacility_GetAreaTarget(&p->pos);
  if (r != NULL) {
    (p->c_b8).x = r->x;
    (p->c_b8).y = r->y;
    return TRUE;
  }
  return FALSE;
}

void Mothjiro_OnHit(HitboxBody* body, Coords32* c, Coords32* _) {
  const u8 atktype = (body->opponent)->hitDef->attr.atk.type;
  if ((atktype == ATK_SHIELD_BOOMERANG) || (atktype == ATK_UNK14) || (atktype == ATK_UNK15)) {
    Mothjiro* p = (Mothjiro*)body->owner;
    if ((p->body).status & BODY_STATUS_DEAD) {
      if (p->pos.x < c->x) {
        p->work[1] = 0xFF;
      } else {
        p->work[1] = 0xFE;
      }
    }
  }
}

static const MothjiroBoolFunc sMothjiroUpdates1[7] = {
    nop_080881d8,
    nop_080884a0,
    nop_080885f8,
    nop_0808889c,
    nop_08088a1c,
    nop_08088a44,
    nop_08088a4c,
};

void Mothjiro_Mode0(Mothjiro* p);
void Mothjiro_Mode1(Mothjiro* p);
void Mothjiro_Mode2(Mothjiro* p);
void Mothjiro_Mode3(Mothjiro* p);

static const MothjiroFunc sMothjiroUpdates2[7] = {
    Mothjiro_Mode0,
    Mothjiro_Mode1,
    Mothjiro_Mode2,
    Mothjiro_Mode3,
    Mothjiro_Mode4,
    Mothjiro_Mode5,
    Mothjiro_Mode6,
};

static const HitboxDef sMothjiroHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(5), PIXEL(26), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(5), PIXEL(26), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(5), PIXEL(26), PIXEL(20)},
     },
};

static const Coords32 sMothjiroElementCoord = {PIXEL(0), -PIXEL(4)};
