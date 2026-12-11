#include "boss/omega1.h"
#include "enemy.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "quake.h"
#include "random.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Omega1wHand {
  HITBOX_ENTITY_HDR;
  Coords32 unk_b4;  // 0xB4, オメガ本体からの距離?
  s32 sweepX;       // 0xBC, Mode4 で横に振るときの本体の決まった位置からの x
  u8 unk_c0[4];     // 0xC0
} Omega1wHand;
static_assert(sizeof(Omega1wHand) == sizeof(Enemy));

typedef void (*Omega1wHandFunc)(Omega1wHand*);
typedef bool32 (*Omega1wHandBoolFunc)(Omega1wHand*);

Entity* CreateOmega1wHoopShotHorizontal(Coords32* c, s32 unk_b8, s32 lifetime, Entity* q);
Entity* CreateOmega1wHoopShotVertical(Coords32* c, s32 unk_b8, s32 lifetime, Entity* q);

static const HitboxDef sOmegaWhiteHandHitboxDefs[];

static void Omega1wHand_Init(Omega1wHand* p);
static void Omega1wHand_Update(Omega1wHand* p);
static void Omega1wHand_Die(Omega1wHand* p);

const EnemyRoutine gOmegaWhiteHandRoutine = {
    [ENTITY_INIT] = (void*)Omega1wHand_Init,
    [ENTITY_UPDATE] = (void*)Omega1wHand_Update,
    [ENTITY_DIE] = (void*)Omega1wHand_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateOmega1wHand(Coords32* c, bool8 isLeftHand, Entity* omega) {
  Omega1wHand* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_OMEGA1W_HAND);
    p->pos = *c;
    p->work[0] = isLeftHand;
    p->owner = omega;
  }
  return (Entity*)p;
}

static void Omega1wHand_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static void Omega1wHand_Init(Omega1wHand* p) {
  EnableSpriteAnimation_Affine(p);
  p->angle = 0;
  SET_FACING(p, FALSE);
  p->flags &= ~DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, sOmegaWhiteHandHitboxDefs, 1, Omega1wHand_OnHit);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 1;
  if (p->work[0] == 0) {  // 右手
    p->spr.oam.priority = 3;
    (p->unk_b4).x = -PIXEL(19);
    (p->unk_b4).y = -PIXEL(58);
  } else {               // 左手
    p->renderPrio = 23;  // 重なったら、右手の方が見えるようにする
    (p->unk_b4).x = PIXEL(21);
    (p->unk_b4).y = -PIXEL(56);
    SET_YFLIP(p, FALSE);  // 左手は上下反転させない
  }
  p->flags2 |= WHITE_PAINTABLE;
  p->invincibleID = (p->owner)->uniqueID;  // オメガが白くなったら、手も白くするで

  Omega1wHand_Update(p);
}

bool32 true_0806aa9c(Omega1wHand* p);
bool32 true_0806ae90(Omega1wHand* p);
bool32 Omega1wHand_WaitSweep(Omega1wHand* p);
bool32 true_0806b094(Omega1wHand* p);
bool32 true_0806b120(Omega1wHand* p);
bool32 true_0806b8cc(Omega1wHand* p);

void Omega1wHand_Mode0Right(Omega1wHand* p);
void Omega1wHand_Mode1Right(Omega1wHand* p);
void Omega1wHand_Mode2Right(Omega1wHand* p);
void Omega1wHand_Mode3Right(Omega1wHand* p);
void Omega1wHand_Mode4Right(Omega1wHand* p);
void Omega1wHand_Mode5Right(Omega1wHand* p);

void Omega1wHand_Mode0Left(Omega1wHand* p);
void Omega1wHand_Mode1Left(Omega1wHand* p);
void Omega1wHand_Mode2Left(Omega1wHand* p);
void Omega1wHand_Mode3Left(Omega1wHand* p);
void Omega1wHand_Mode4Left(Omega1wHand* p);
void Omega1wHand_Mode5Left(Omega1wHand* p);

static void Omega1wHand_Update(Omega1wHand* p) {
  static const Omega1wHandBoolFunc sOmegaWhiteHandUpdates[6] = {
      true_0806aa9c,
      true_0806ae90,
      Omega1wHand_WaitSweep,
      true_0806b094,
      true_0806b120,
      true_0806b8cc,
  };  // 0x083663E0

  static const Omega1wHandFunc sUpdateRights[6] = {
      Omega1wHand_Mode0Right,
      Omega1wHand_Mode1Right,
      Omega1wHand_Mode2Right,
      Omega1wHand_Mode3Right,
      Omega1wHand_Mode4Right,
      Omega1wHand_Mode5Right,
  };  // 0x083663F8

  static const Omega1wHandFunc sUpdateLefts[6] = {
      Omega1wHand_Mode0Left,
      Omega1wHand_Mode1Left,
      Omega1wHand_Mode2Left,
      Omega1wHand_Mode3Left,
      Omega1wHand_Mode4Left,
      Omega1wHand_Mode5Left,
  };  // 0x08366410

  Omega1* omega = (Omega1*)p->owner;
  if (omega->mode[0] >= ENTITY_DISAPPEAR) {
    // 本体が消えるときは、手も消える
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if ((omega->handSignals & 2) && (p->mode[1] != 5)) {
    p->mode[1] = 5, p->mode[2] = 0;
  }
  (sOmegaWhiteHandUpdates[p->mode[1]])(p);

  if (p->work[0] == 0) {  // 右手
    (sUpdateRights[p->mode[1]])(p);
  } else {  // 左手
    (sUpdateLefts[p->mode[1]])(p);
  }
}

void Omega1wHand_Death0(Omega1wHand* p);
void Omega1wHand_Death1(Omega1wHand* p);

static void Omega1wHand_Die(Omega1wHand* p) {
  static const Omega1wHandFunc sOmegaWhiteHandDeinitializers[2] = {
      Omega1wHand_Death0,
      Omega1wHand_Death1,
  };  // 0x08366428
  (sOmegaWhiteHandDeinitializers[(p->mode)[1]])(p);
}

// 本体がやられたら, 当たり判定を消して本体の決まった位置へ寄っていき, 合図を待ってから Mode1 で出直す
void Omega1wHand_Death0(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 1) {
        p->flags |= DISPLAY;
        SET_FACING(p, FALSE);
        SET_YFLIP(p, FALSE);
        p->angle = 0;
        SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      } else {
        p->flags |= DISPLAY;
        SET_FACING(p, FALSE);
        SET_YFLIP(p, FALSE);
        p->angle = 0;
        SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      }
      EXIT_BODY(p);
      VELOCITY(p)->y = VELOCITY(p)->x = 0;
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[0] == 1) {
        Entity* omega = p->owner;
        s32 n = p->pos.y + PIXEL(56);
        p->pos.y += Q8_MUL_FLOOR(omega->pos.y - n, Q8(0.094));
      } else {
        Entity* omega = p->owner;
        s32 n = p->pos.x + PIXEL(19);
        p->pos.x += Q8_MUL_FLOOR(omega->pos.x - n, Q8(0.094));
        n = p->pos.y + PIXEL(58);
        p->pos.y += Q8_MUL_FLOOR(omega->pos.y - n, Q8(0.094));
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 3: {
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

// 煙を出して消える
void Omega1wHand_Death1(Omega1wHand* p) {
  if (p->mode[2] == 0) {
    Coords32 c;
    c.x = p->pos.x;
    c.y = p->pos.y;
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    PlaySound(SE_ENEMY_EXPLODE);
    p->flags &= ~DISPLAY;
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  }
}

bool32 true_0806aa9c(Omega1wHand* _) { return TRUE; }

// 本体の合図で床に出てきて, 揺れながら間隔を詰めて震えたあと, 本体の横へ戻って Mode2 に移る
void Omega1wHand_Mode0Right(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((Omega1*)p->owner)->handSignals & 1) p->mode[2]++;
      break;
    }
    case 2: {
      Entity* omega;
      p->flags |= DISPLAY;
      omega = p->owner;
      p->pos.y = omega->pos.y - PIXEL(24);
      p->pos.x = omega->pos.x;
      p->pos.x = (p->unk_b4).x + omega->pos.x;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      UNK_COORD(p)->y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(4));
      p->pos.y = UNK_COORD(p)->y - PIXEL(24);
      UNK_COORD(p)->x = p->pos.x;
      VELOCITY(p)->x = PIXEL(32);
      if (p->mode[3] == 1) {
        p->work[2] = 128;
        p->work[3] = 0;
        SET_FACING(p, FALSE);
        p->mode[2] += 2;
      } else {
        p->work[2] = 60;
        p->work[3] = RANDOM(gRng) % 20;
        SET_FACING(p, FALSE);
        p->work[3] = 0;
        p->mode[2]++;
      }
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->work[3]++;
      if (p->work[3] % p->work[2] == 0) {
        p->work[2] -= 10;
        // IDIOM(plus-minus-n)
        p->pos.x += PIXEL(JITTER(gRng, 3));
      }
      if (p->work[2] == 0) {
        p->work[2] = 128;
        p->work[3] = 0;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      if (p->work[2] & 1) {
        p->pos.x = (p->unk_b4).x + (p->owner->pos).x + (p->work[2] >> 3) * PIXEL(1);
        p->pos.y += Q8_MUL_FLOOR((p->unk_b4).y + (p->owner->pos).y - p->pos.y, Q8(0.032));
      } else {
        p->pos.x = (p->unk_b4).x + (p->owner->pos).x - (p->work[2] >> 3) * PIXEL(1);
        p->pos.y += Q8_MUL_FLOOR((p->unk_b4).y + (p->owner->pos).y - p->pos.y, Q8(0.032));
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 5: {
      p->flags |= DISPLAY;
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 本体の合図で床に出てきて, 揺れながら間隔を詰めて震えたあと, 本体の横へ戻って Mode2 に移る
void Omega1wHand_Mode0Left(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((Omega1*)p->owner)->handSignals & 1) p->mode[2]++;
      break;
    }
    case 2: {
      Entity* omega;
      p->flags |= DISPLAY;
      omega = p->owner;
      p->pos.y = omega->pos.y - PIXEL(24);
      p->pos.x = omega->pos.x;
      p->pos.x = (p->unk_b4).x + omega->pos.x;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      UNK_COORD(p)->y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(16));
      p->pos.y = UNK_COORD(p)->y - PIXEL(24);
      UNK_COORD(p)->x = p->pos.x;
      VELOCITY(p)->x = PIXEL(32);
      if (p->mode[3] == 1) {
        p->work[2] = 128;
        p->work[3] = 0;
        SET_FACING(p, FALSE);
        p->mode[2] += 2;
      } else {
        p->work[2] = 60;
        p->work[3] = RANDOM(gRng) % 20;
        SET_FACING(p, FALSE);
        p->mode[2]++;
      }
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->work[3]++;
      if (p->work[3] % p->work[2] == 0) {
        p->work[2] -= 10;
        // IDIOM(plus-minus-n)
        p->pos.x += PIXEL((RANDOM(gRng) & 7) - 4);
      }
      if (p->work[2] == 0) {
        p->work[2] = 128;
        p->work[3] = 0;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      if (p->work[2] & 1) {
        p->pos.x = (p->unk_b4).x + (p->owner->pos).x + (p->work[2] >> 3) * PIXEL(1);
        p->pos.y += Q8_MUL_FLOOR((p->unk_b4).y + (p->owner->pos).y - p->pos.y, Q8(0.032));
      } else {
        p->pos.x = (p->unk_b4).x + (p->owner->pos).x - (p->work[2] >> 3) * PIXEL(1);
        p->pos.y += Q8_MUL_FLOOR((p->unk_b4).y + (p->owner->pos).y - p->pos.y, Q8(0.032));
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 5: {
      p->flags |= DISPLAY;
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_0806ae90(Omega1wHand* _) { return TRUE; }

// 本体の位置に出てきてアニメを始め, Mode2 に移る
void Omega1wHand_Mode1Right(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      p->pos.y = (p->owner->pos).y;
      p->pos.x = (p->owner->pos).x;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 本体の位置に出てきてアニメを始め, Mode2 に移る
void Omega1wHand_Mode1Left(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      p->pos.y = (p->owner->pos).y;
      p->pos.x = (p->owner->pos).x;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// オメガ本体が mode[1] 5 に入ったら Mode4 に移る
bool32 Omega1wHand_WaitSweep(Omega1wHand* p) {
  if (p->owner->mode[1] == 5) p->mode[1] = 4, p->mode[2] = 0;
  return TRUE;
}

// 本体の横に付いて上下にゆらゆら揺れる
void Omega1wHand_Mode2Right(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = p->owner->uniqueID;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      SET_FACING(p, FALSE);
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[0]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      p->work[2] += 2;
      dy = SIN(p->work[2]);
      p->pos.y = (p->unk_b4).y + (p->owner->pos).y + dy;
      p->pos.x = (p->unk_b4).x + (p->owner->pos).x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 本体の横に付いて上下にゆらゆら揺れる
void Omega1wHand_Mode2Left(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = p->owner->uniqueID;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[3]);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      p->work[2] += 2;
      dy = SIN(p->work[2]) * 2;
      p->pos.y = (p->unk_b4).y + (p->owner->pos).y + dy;
      p->pos.x = (p->unk_b4).x + (p->owner->pos).x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 true_0806b094(Omega1wHand* _) { return TRUE; }

// 向きを戻して止まり, アニメだけ流す
void Omega1wHand_Mode3Right(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 向きを戻して止まり, アニメだけ流す
void Omega1wHand_Mode3Left(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 true_0806b120(Omega1wHand* _) { return TRUE; }

// 上に浮いてから左右に 4 回振り, 振るたびにフープショットを撃ち, 終わったら本体の横へ降りて本体の mode[1] 5 が終わるのを待つ
void Omega1wHand_Mode4Right(Omega1wHand* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y -= 64;
      if (VELOCITY(p)->y < -PIXEL(3)) VELOCITY(p)->y = -PIXEL(3);
      p->pos.y += VELOCITY(p)->y;
      n = (p->owner->pos).y - PIXEL(122);
      if (p->pos.y < n) {
        p->pos.y = n;
        p->work[2] = 20;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 3: {
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[1]);
      p->mode[3] = 4;
      p->work[2] = 64;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      SET_FACING(p, TRUE);
      p->angle = 0;
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[5]);
      p->sweepX = 0;
      VELOCITY(p)->x = -PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->sweepX < -PIXEL(120)) {
        VELOCITY(p)->x -= 64;
        if (VELOCITY(p)->x < -PIXEL(0.5)) VELOCITY(p)->x = -PIXEL(0.5);
      }
      p->sweepX += VELOCITY(p)->x;
      p->pos.x = p->sweepX + (p->owner->pos).x - PIXEL(19);
      UpdateSpriteAnimation(p);
      if (p->sweepX < -PIXEL(128)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 6;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[5]);
      p->sweepX = -PIXEL(128);
      VELOCITY(p)->x = PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (p->sweepX > -PIXEL(8)) {
        VELOCITY(p)->x += 64;
        if (VELOCITY(p)->x > PIXEL(0.5)) VELOCITY(p)->x = PIXEL(0.5);
      }
      p->sweepX += VELOCITY(p)->x;
      p->pos.x = p->sweepX + (p->owner->pos).x - PIXEL(19);
      UpdateSpriteAnimation(p);
      if (p->pos.x > (p->owner->pos).x - PIXEL(19)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 4;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 10: {
      Coords32 c;
      p->work[2] = 30;
      if (p->mode[3] & 1) {
        c.x = p->pos.x + PIXEL(6);
      } else {
        c.x = p->pos.x - PIXEL(6);
      }
      c.y = p->pos.y + PIXEL(14);
      PlaySound(SE_OMEGA1_HOOP);
      CreateOmega1wHoopShotHorizontal(&c, 0x140, 7, (Entity*)p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 12: {
      p->work[2] = 64;
      if (p->mode[3] & 1) {
        p->mode[2] = 7;
      } else {
        p->mode[2] = 5;
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      p->angle = 0;
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[1]);
      p->pos.x = (p->owner->pos).x - PIXEL(19);
      VELOCITY(p)->y = 0;
      p->work[2] = 40;
      p->mode[2]++;
      break;
    }
    case 21: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[0]);
        SET_FACING(p, FALSE);
        p->mode[2]++;
      }
      break;
    }
    case 22: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 128;
      if (VELOCITY(p)->y > PIXEL(3)) VELOCITY(p)->y = PIXEL(3);
      p->pos.y += VELOCITY(p)->y;
      n = (p->owner->pos).y - PIXEL(58);
      if (p->pos.y > n) {
        p->pos.y = n;
        p->mode[2]++;
      }
      break;
    }
    case 23: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 24: {
      UpdateSpriteAnimation(p);
      if (p->owner->mode[1] != 5) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 下に降りてから上下に 4 回振り, 振るたびにフープショットを撃ち, 終わったら本体の横へ上がって本体の mode[1] 5 が終わるのを待つ
void Omega1wHand_Mode4Left(Omega1wHand* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      SET_FACING(p, TRUE);
      SET_YFLIP(p, TRUE);
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[5]);
      p->work[3] = 0;
      p->angle = 0;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] < 64) p->work[3] += 4;
      p->angle = ~p->work[3];
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(3)) VELOCITY(p)->y = PIXEL(3);
      p->pos.y += VELOCITY(p)->y;
      n = (p->owner->pos).y - PIXEL(2);
      if (p->pos.y > n) {
        p->pos.y = n;
        p->work[2] = 20;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 3: {
      p->mode[3] = 4;
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      SET_FACING(p, TRUE);
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[5]);
      p->sweepX = 0;
      VELOCITY(p)->y = -PIXEL(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->sweepX < -PIXEL(46.5)) {
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > -PIXEL(0.25)) VELOCITY(p)->y = -PIXEL(0.25);
      }
      p->sweepX += VELOCITY(p)->y;
      p->pos.y = p->sweepX + (p->owner->pos).y - PIXEL(2);
      UpdateSpriteAnimation(p);
      if (p->sweepX < -PIXEL(48)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 6;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[5]);
      p->sweepX = -PIXEL(48);
      VELOCITY(p)->y = PIXEL(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (p->sweepX > -PIXEL(1.5)) {
        VELOCITY(p)->y -= 64;
        if (VELOCITY(p)->y < PIXEL(0.25)) VELOCITY(p)->y = PIXEL(0.25);
      }
      p->sweepX += VELOCITY(p)->y;
      p->pos.y = p->sweepX + (p->owner->pos).y - PIXEL(2);
      UpdateSpriteAnimation(p);
      if (p->pos.y > (p->owner->pos).y - PIXEL(2)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 4;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 10: {
      Coords32 c;
      p->work[2] = 60;
      c.x = p->pos.x - PIXEL(18);
      c.y = p->pos.y;
      PlaySound(SE_OMEGA1_HOOP);
      CreateOmega1wHoopShotVertical(&c, 0x200, 7, (Entity*)p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 12: {
      p->work[2] = 64;
      if (p->mode[3] & 1) {
        p->mode[2] = 7;
      } else {
        p->mode[2] = 5;
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      p->angle = 0;
      Hitbox_SetDefs(&p->body, &sOmegaWhiteHandHitboxDefs[3]);
      p->pos.x = (p->owner->pos).x + PIXEL(21);
      VELOCITY(p)->y = 0;
      p->work[2] = 50;
      p->mode[2]++;
      break;
    }
    case 21: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 22: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y -= 4;
      if (VELOCITY(p)->y < -PIXEL(0.625)) VELOCITY(p)->y = -PIXEL(0.625);
      p->pos.y += VELOCITY(p)->y;
      n = (p->owner->pos).y - PIXEL(56);
      if (p->pos.y < n) {
        p->pos.y = n;
        p->mode[2]++;
      }
      break;
    }
    case 23: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 24: {
      UpdateSpriteAnimation(p);
      if (p->owner->mode[1] != 5) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_0806b8cc(Omega1wHand* _) { return TRUE; }

// 本体のビットで地面に落ちて 2 回弾み, 間をおいて本体の横へ寄るのを繰り返す, 本体の bit3 で床の上の決まった位置に戻って Mode0 へ
void Omega1wHand_Mode5Right(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      p->angle = 0;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      EXIT_BODY(p);
      VELOCITY(p)->y = VELOCITY(p)->x = 0;
      RANDOM(gRng);
      p->work[2] = 0;
      p->mode[2] += 2;
      break;
    }
    case 1: {
      Entity* omega;
      s32 n;
      UpdateSpriteAnimation(p);
      omega = p->owner;
      n = p->pos.x + PIXEL(19);
      p->pos.x += Q8_MUL_FLOOR(omega->pos.x - n, Q8(0.094));
      n = p->pos.y + PIXEL(58);
      p->pos.y += Q8_MUL_FLOOR(omega->pos.y - n, Q8(0.094));
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      s32 n;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(3.5)) VELOCITY(p)->y = PIXEL(3.5);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(24));
      if (n != 0) {
        AppendQuake(4, &p->pos);
        PlaySound(SE_UNK_91);
        p->pos.y += n;
        if (p->work[2] == 0) {
          p->work[2]++;
          VELOCITY(p)->y = -PIXEL(0.91);
        } else {
          p->mode[2]++;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 3: {
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 5: {
      p->work[2] = RANDOM(gRng) % 5 + 5;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        p->work[2] = RANDOM(gRng) % 10 + 40;
        p->mode[2]++;
      }
      break;
    }
    case 7: {
      Coords32* ofs;
      Entity* omega;
      UpdateSpriteAnimation(p);
      ofs = &p->unk_b4;
      omega = p->owner;
      if (p->pos.x > ofs->x + omega->pos.x) {
        p->pos.x -= PIXEL(3);
        if (p->pos.x < ofs->x + omega->pos.x) {
          p->pos.x = ofs->x + omega->pos.x;
          p->mode[2]++;
        }
      } else {
        p->pos.x += PIXEL(3);
        if (p->pos.x > ofs->x + omega->pos.x) {
          p->pos.x = ofs->x + omega->pos.x;
          p->mode[2]++;
        }
      }
      UpdateSpriteAnimation(p);
      if (p->mode[2] != 8 && p->work[2] != 0 && --p->work[2] == 0) p->mode[2] = 4;
      break;
    }
    case 8: {
      break;
    }
  }
  if (((Omega1*)p->owner)->handSignals & 8) {
    p->pos.x = (p->unk_b4).x + (p->owner->pos).x;
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(8)) - PIXEL(24);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  }
}

// 本体のビットで地面に落ちて 2 回弾み, 間をおいて本体の横へ寄るのを繰り返す, 本体の bit3 で床の上の決まった位置に戻って Mode0 へ
void Omega1wHand_Mode5Left(Omega1wHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      p->angle = 0;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      VELOCITY(p)->y = VELOCITY(p)->x = 0;
      RANDOM(gRng);
      p->work[2] = 0;
      p->mode[2] += 2;
      break;
    }
    case 1: {
      Entity* omega;
      s32 n;
      UpdateSpriteAnimation(p);
      omega = p->owner;
      n = p->pos.y + PIXEL(56);
      p->pos.y += Q8_MUL_FLOOR(omega->pos.y - n, Q8(0.094));
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      s32 n;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(3.5)) VELOCITY(p)->y = PIXEL(3.5);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(24));
      if (n != 0) {
        AppendQuake(4, &p->pos);
        PlaySound(SE_UNK_91);
        p->pos.y += n;
        if (p->work[2] == 0) {
          p->work[2]++;
          VELOCITY(p)->y = -PIXEL(0.91);
        } else {
          p->mode[2]++;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 3: {
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 5: {
      RANDOM(gRng);
      p->work[2] = 5;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        RANDOM(gRng);
        p->work[2] = 40;
        p->mode[2]++;
      }
      break;
    }
    case 7: {
      Coords32* ofs;
      Entity* omega;
      UpdateSpriteAnimation(p);
      ofs = &p->unk_b4;
      omega = p->owner;
      if (p->pos.x > ofs->x + omega->pos.x) {
        p->pos.x -= PIXEL(3.5);
        if (p->pos.x < ofs->x + omega->pos.x) {
          p->pos.x = ofs->x + omega->pos.x;
          p->mode[2]++;
        }
      } else {
        p->pos.x += PIXEL(3.5);
        if (p->pos.x > ofs->x + omega->pos.x) {
          p->pos.x = ofs->x + omega->pos.x;
          p->mode[2]++;
        }
      }
      UpdateSpriteAnimation(p);
      if (p->mode[2] != 8 && p->work[2] != 0 && --p->work[2] == 0) p->mode[2] = 4;
      break;
    }
    case 8: {
      break;
    }
  }
  if (((Omega1*)p->owner)->handSignals & 8) {
    p->pos.x = (p->unk_b4).x + (p->owner->pos).x;
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(8)) - PIXEL(24);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  }
}

// 0x0806BE0C
static void Omega1wHand_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static const HitboxDef sOmegaWhiteHandHitboxDefs[7] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(1), PIXEL(24), PIXEL(43)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(1), PIXEL(22), PIXEL(41)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(1), PIXEL(24), PIXEL(43)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(1), PIXEL(22), PIXEL(41)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(1), PIXEL(24), PIXEL(43)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(4), PIXEL(2), PIXEL(30), PIXEL(40)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(4), PIXEL(2), PIXEL(32), PIXEL(42)},
     },
};  // 0x08366430
