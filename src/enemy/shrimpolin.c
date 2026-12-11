#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

void FUN_080b8080(Enemy* e, Coords32* c, MotionID* motions, u8 len, u8 palID);
void FUN_080b869c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame, u8 renderPrio, u8 palID);
void CreateShrimporinPopOut(s32 x, s32 y, u8 frame);
void CreateShrimporinShards(s32 x, s32 y, u8 frame);
void CreateShrimporinBurrow(s32 x, s32 y, u8 frame);

typedef struct ShrimporinObject {
  HITBOX_ENTITY_HDR;
  Entity* elfx;  // 0xB4, Element Effect
  s32 homeX;     // 0xB8, 置かれた x
  u8 unk_bc[8];  // 0xBC
} ShrimporinObject;
static_assert(sizeof(ShrimporinObject) == sizeof(Enemy));

typedef void (*ShrimporinObjectFunc)(ShrimporinObject*);

// 8px 浮かせて上向きの速さ vy で跳ばせ, frames フレーム数える
// インラインにして引数 (frames が先) を先に用意させる形でないと Shrimporin_PopOut の 24 を置く位置が合わない
static inline void Shrimporin_Jump(ShrimporinObject* p, u8 frames, s32 vy) {
  VELOCITY(p)->y = vy;
  p->pos.y -= PIXEL(8);
  p->work[2] = frames;
}

static const ShrimporinObjectFunc sShrimporinUpdates1[8];
static const ShrimporinObjectFunc sShrimporinUpdates2[8];
static const HitboxDef sShrimporinHitboxDefs[6];
static const Coords32 sShrimporinElementCoord;
static const u8 sShrimporinInitModes[4];
static const MotionID sShrimporinMotions[4];

static void Shrimporin_Init(ShrimporinObject* p);
static void Shrimporin_Update(ShrimporinObject* p);
static void Shrimporin_Die(ShrimporinObject* p);

const EnemyRoutine gShrimporinRoutine = {
    [ENTITY_INIT] = (void*)Shrimporin_Init,
    [ENTITY_UPDATE] = (void*)Shrimporin_Update,
    [ENTITY_DIE] = (void*)Shrimporin_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateShrimporin(s32 x, s32 y, u8 n, bool8 r3) {
  ShrimporinObject* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_SHRIMPORIN);
    p->pos.x = x, p->pos.y = y;
    p->work[2] = n;
    if (r3) {
      p->work[0] = 5;
    } else {
      p->work[0] = 2;
    }
  }
}

void nop_08069874(HitboxBody* body, Coords32* c1, Coords32* c2) {}

static bool8 tryKillShrimporin(ShrimporinObject* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if (p->work[0] == 2) {
      p->mode[1] = 3;
    } else if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 2;
    } else {
      p->mode[1] = 0;
    }
    Shrimporin_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 凍ったら 1 回だけ更新してから止める, 雪に潜っている間は凍っていても雪煙を出し続け, リコイルロッドで突かれたら動きを戻す
static bool8 Shrimporin_UpdateFrozen(ShrimporinObject* p) {
  if (p->mode[1] != 7 && p->work[0] != 2 && p->work[0] != 5 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sShrimporinUpdates1[p->mode[1]])(p);
          (sShrimporinUpdates2[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if (p->mode[1] == 2) {
          if (p->work[3] % 4 == 0) CreateShrimporinBurrow(p->pos.x, p->pos.y, p->work[1]);
          p->work[3]++;
        }
        if (IsFrozen(p)) {
          if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
            p->mode[3] = 0;
            return FALSE;
          }
          return TRUE;
        }
        p->mode[3] = 0;
        break;
      }
    }
  }
  return FALSE;
}

void shrimporin_08069994(ShrimporinObject* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if (((p->body).status & BODY_STATUS_RECOILED)) {
      p->mode[1] = 7, p->mode[2] = 0;
    } else {
      p->elfx = (void*)Element_ApplyEffect(0, (HitboxEntity*)p, &sShrimporinElementCoord);
      if (p->elfx != NULL) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
    }
  }
}

static void FUN_080699e0(ShrimporinObject* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// 種類 3..5 は 0..2 の色違い (palID 1), 種類 2 以外は床に置いて体力を決め, 当たり判定を初期化して最初の更新をする
static void Shrimporin_Init(ShrimporinObject* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  if (p->work[0] > 2) {
    p->work[0] -= 3;
    p->work[1] = 1;
  } else {
    p->work[1] = 0;
  }
  p->mode[1] = sShrimporinInitModes[p->work[0]];
  if (p->work[0] != 2) {
    p->homeX = p->pos.x;
    p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
    if (FLAG(gSystemSaveData.flags, MOD_SHRIMPORIN) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, sShrimporinHitboxDefs, 12, NULL);
    } else {
      INIT_BODY(p, sShrimporinHitboxDefs, 8, NULL);
    }
  } else {
    INIT_BODY(p, sShrimporinHitboxDefs, 1, NULL);
  }
  p->elfx = NULL;
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  p->palID = p->work[1];
  HitboxBody_SetOnHit(nop_08069874, &p->body);
  Shrimporin_Update(p);
}

static void FUN_080699e0(ShrimporinObject* p);
static void nop_08069c20(ShrimporinObject* p);
static void shrimporin_08069c24(ShrimporinObject* p);

static const ShrimporinObjectFunc sShrimporinUpdates1[8] = {
    shrimporin_08069c24,
    nop_08069c20,
    nop_08069c20,
    FUN_080699e0,
    FUN_080699e0,
    nop_08069c20,
    FUN_080699e0,
    nop_08069c20,
};

void Shrimporin_Mode0(ShrimporinObject* p);
void Shrimporin_Mode1(ShrimporinObject* p);
void Shrimporin_BurrowSnow(ShrimporinObject* p);
void Shrimporin_PopOut(ShrimporinObject* p);
void Shrimporin_Spin(ShrimporinObject* p);
void Shrimporin_Ice(ShrimporinObject* p);
void Shrimporin_Mode6(ShrimporinObject* p);
void Shrimporin_Mode7(ShrimporinObject* p);

static const ShrimporinObjectFunc sShrimporinUpdates2[8] = {
    Shrimporin_Mode0,
    Shrimporin_Mode1,
    Shrimporin_BurrowSnow,
    Shrimporin_PopOut,
    Shrimporin_Spin,
    Shrimporin_Ice,
    Shrimporin_Mode6,
    Shrimporin_Mode7,
};

static void Shrimporin_Update(ShrimporinObject* p) {
  if (p->work[0] == 2) {
    if (IS_METTAUR) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if (tryKillShrimporin(p)) {
      return;
    }
  } else {
    if (tryKillShrimporin(p)) {
      return;
    }
    shrimporin_08069994(p);
    if (Shrimporin_UpdateFrozen(p)) {
      return;
    }
  }

  (sShrimporinUpdates1[p->mode[1]])(p);
  (sShrimporinUpdates2[p->mode[1]])(p);
}

void Shrimporin_Death0(ShrimporinObject* p);
void Shrimporin_Death1(ShrimporinObject* p);
void Shrimporin_Mode7(ShrimporinObject* p);
void Shrimporin_Death3(ShrimporinObject* p);

static void Shrimporin_Die(ShrimporinObject* p) {
  static const ShrimporinObjectFunc sShrimporinDeads[4] = {
      Shrimporin_Death0,
      Shrimporin_Death1,
      Shrimporin_Mode7,
      Shrimporin_Death3,
  };

  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sShrimporinDeads[p->mode[1]])(p);
}

static void nop_08069c20(ShrimporinObject* p) { return; }

static void shrimporin_08069c24(ShrimporinObject* p) {
  Entity* elfx = p->elfx;
  if (elfx == NULL || Element_IsEffectDone(elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sShrimporinHitboxDefs[1]);
    if (!IsFrozen(p)) p->mode[1] = 6, p->mode[2] = 0;
  }

  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

static const HitboxDef sShrimporinHitboxDefs[6] = {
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
           damage : 2,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(24)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(24)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [4] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x04,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_NEUTRAL,
           damage : 2,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(24)},
           },
};

static const Coords32 sShrimporinElementCoord = {0, 0};

static const u8 sShrimporinInitModes[4] = {1, 1, 5, 0};

static const MotionID sShrimporinMotions[4] = {
    MOTION(OM013_SHRIMPOLIN, 7),
    MOTION(OM013_SHRIMPOLIN, 8),
    MOTION(OM013_SHRIMPOLIN, 8),
    MOTION(OM013_SHRIMPOLIN, 5),
};

// 属性エフェクトが付いている間, 凍っていなければ落ちて床に乗り, コンベアに流される
void Shrimporin_Mode0(ShrimporinObject* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      Hitbox_SetDefs(&p->body, &sShrimporinHitboxDefs[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 d;
      if (!IsFrozen(p)) {
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
        d = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y + PIXEL(8));
        if (d < 0) {
          VELOCITY(p)->y = 0;
          p->pos.y += d;
        }
      }
      d = Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(12));
      p->pos.x += d;
      break;
    }
  }
}

// 雪に潜ったまま隠れて待ち, ゼロが前 120px 以内に来たら (種類 1 は 120px より離れたら) 出てくる
void Shrimporin_Mode1(ShrimporinObject* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sShrimporinHitboxDefs[0]);
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx = pZero2->pos.x - p->pos.x;
      if (p->work[0] == 0) {
        if (dx < PIXEL(120)) p->mode[1] = 2, p->mode[2] = 0;
      } else {
        if (dx > PIXEL(120)) p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 雪に潜ってゼロの前後へ寄っていき (homeX から 360px まで), 段差や壁で止まった回数も数えて 120 を超えたら飛び出す (mode 3), 足元に雪が無ければ落ちる (mode 6)
// 残差: 命令数は一致, 押し出し量 d が r1 (原典は r2) と, x の読み込みと ±12 の定数の順が逆, ox を押し出しの前に決めて引数にも使うと ox の写しは消える
// 試済: 床の高さを別の変数に, 押し出し量を枝の中の変数に, 宣言の順 (x, d, ox / d, x, ox), 床の判定の足し算の順
NON_MATCH void Shrimporin_BurrowSnow(ShrimporinObject* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      Hitbox_SetDefs(&p->body, &sShrimporinHitboxDefs[0]);
      VELOCITY(p)->x = 0;
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 x, ox, d;
      bool8 hit;
      if (p->work[3] % 4 == 0) CreateShrimporinBurrow(p->pos.x, p->pos.y, p->work[1]);
      p->work[3]++;
      if (++p->work[2] > 120) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      x = pZero2->pos.x;
      x -= PIXEL(64);
      if (pZero2->flags & X_FLIP) x += PIXEL(128);
      x += PIXEL(32);
      x -= ((p->work[2] >> 4) & 1) * PIXEL(64);
      // FAKEMATCH(plus-minus-n)
      UNK_COORD(p)->x = PIXEL(5);
      UNK_COORD(p)->x -= (x - p->pos.x < 0) ? PIXEL(5) * 2 : 0;
      VELOCITY(p)->x += Q8_MUL(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.094));
      if (VELOCITY(p)->x > PIXEL(3)) {
        VELOCITY(p)->x = PIXEL(3);
      } else if (VELOCITY(p)->x < -PIXEL(3)) {
        VELOCITY(p)->x = -PIXEL(3);
      }
      p->pos.x += VELOCITY(p)->x;
      if (p->pos.x - p->homeX > PIXEL(360)) {
        p->pos.x = p->homeX + PIXEL(360);
      } else if (p->pos.x - p->homeX < -PIXEL(360)) {
        p->pos.x = p->homeX - PIXEL(360);
      }
      hit = FALSE;
      if (VELOCITY(p)->x > 0) {
        ox = PIXEL(12);
        d = Collision_PushOutLeftTilesOnly(p->pos.x + ox, p->pos.y - PIXEL(8));
        if (d < 0) {
          hit = TRUE;
          p->pos.x += d;
        }
      } else {
        ox = -PIXEL(12);
        d = Collision_PushOutRightTilesOnly(p->pos.x + ox, p->pos.y - PIXEL(8));
        if (d > 0) {
          hit = TRUE;
          p->pos.x += d;
        }
      }
      d = Collision_FindFloorYTilesOnly(p->pos.x + ox, p->pos.y);
      if (!((d - p->pos.y >= -PIXEL(15)) && (d - p->pos.y < PIXEL(15)))) {
        hit = TRUE;
        p->pos.x -= VELOCITY(p)->x;
      }
      p->work[2] += hit;
      SET_FACING(p, VELOCITY(p)->x < 0);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8)) == 0) {
        SetSpriteAnimation(p, MOTION(OM013_SHRIMPOLIN, 2));
        UpdateSpriteAnimation(p);
        p->mode[1] = 6, p->mode[2] = 0;
      } else {
        p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Shrimporin_BurrowSnow.inc");
#endif
}

// 姿を見せて 16 フレーム待ち, 雪を散らしてゼロの方を向いて跳び上がり, 24 フレームたったら mode 4 に移る
void Shrimporin_PopOut(ShrimporinObject* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_55);
      p->flags |= DISPLAY;
      GotoSpriteAnimation(p, MOTION(OM013_SHRIMPOLIN, 1), 1, 1);
      UpdateSpriteAnimation(p);
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sShrimporinHitboxDefs[1]);
      CreateShrimporinPopOut(p->pos.x, p->pos.y, p->work[1]);
      SetSpriteAnimation(p, MOTION(OM013_SHRIMPOLIN, 2));
      SET_FACING(p, pZero2->pos.x - p->pos.x > 0);
      Shrimporin_Jump(p, 24, -PIXEL(5.665));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (--p->work[2] == 0) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 回りながら, 途中のコマで向いている側に小さなシュリンポリンを 1 匹出し, アニメが終わったら mode 6 に移る
void Shrimporin_Spin(ShrimporinObject* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM013_SHRIMPOLIN, 3));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 6, p->mode[2] = 0;
      }
      if (p->motion.cmdIdx == 5 && p->work[2] == 0) {
        s32 x;
        p->work[2] = 1;
        x = p->pos.x - PIXEL(7);
        if (p->flags & X_FLIP) x = p->pos.x + PIXEL(7);
        CreateShrimporin(x, p->pos.y + PIXEL(15), (p->flags & X_FLIP) != 0, p->work[1]);
      }
      break;
    }
  }
}

// 小さなシュリンポリン (種類 2): 向いている側にゼロがいればゼロの 24px 上へ, いなければ真下へ飛び, 何かに当たるか 255 フレームたつと壊れる
void Shrimporin_Ice(ShrimporinObject* p) {
  switch (p->mode[2]) {
    case 0: {
      u8 dir;
      Hitbox_SetDefs(&p->body, &sShrimporinHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM013_SHRIMPOLIN, 6));
      VELOCITY(p)->x = pZero2->pos.x - p->pos.x;
      dir = p->work[2];
      if ((VELOCITY(p)->x > 0 && dir != 1) || (VELOCITY(p)->x <= 0 && dir != 0)) {
        VELOCITY(p)->x = 0;
        VELOCITY(p)->y = PIXEL(2.5);
      } else {
        s32 len;
        VELOCITY(p)->y = pZero2->pos.y - PIXEL(24) - p->pos.y;
        len = (VELOCITY(p)->x >> 8) * (VELOCITY(p)->x >> 8);
        len += (VELOCITY(p)->y >> 8) * (VELOCITY(p)->y >> 8);
        len = Sqrt(len) << 8;
        if (len != 0) {
          // FAKEMATCH(staged-store)
          VELOCITY(p)->x = (VELOCITY(p)->x * PIXEL(1)) / len;
          VELOCITY(p)->y = (VELOCITY(p)->y * PIXEL(1)) / len;
          VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, PIXEL(2.5));
          VELOCITY(p)->y = Q8_MUL(VELOCITY(p)->y, PIXEL(2.5));
        } else {
          VELOCITY(p)->x = PIXEL(2.5);
          VELOCITY(p)->y = 0;
        }
      }
      p->work[2] = 0xFF;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      p->work[2]--;
      if (Collision_GetAttrAtTilesOnly(p->pos.x, p->pos.y) || ((p->body).status & BODY_STATUS_HIT) || p->work[2] == 0) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 3;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 落ちて雪に潜る, 着地したら置かれた x (homeX) を 360px 以内に引き寄せ, 雪を散らして mode 2 に戻る, ステージの外に出たら消える
void Shrimporin_Mode6(ShrimporinObject* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 d;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (VELOCITY(p)->x != 0) {
        if (VELOCITY(p)->x > 0) {
          d = Collision_PushOutLeftTilesOnly(p->pos.x + PIXEL(12), p->pos.y - PIXEL(8));
          if (d < 0) p->pos.x += d;
        } else {
          d = Collision_PushOutRightTilesOnly(p->pos.x - PIXEL(12), p->pos.y - PIXEL(8));
          if (d > 0) p->pos.x += d;
        }
      }
      d = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y + PIXEL(6));
      if (IsOutOfStage(p->pos.x, p->pos.y)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      if (d < 0) {
        if (VELOCITY(p)->x != 0) {
          if (p->pos.x > p->homeX) {
            if (p->pos.x > p->homeX + PIXEL(360)) p->homeX = p->pos.x - PIXEL(360);
          } else {
            if (p->pos.x < p->homeX - PIXEL(360)) p->homeX = p->pos.x + PIXEL(360);
          }
        }
        p->pos.y += d;
        CreateShrimporinPopOut(p->pos.x, p->pos.y, p->work[1]);
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 倒されたとき, 煙と色違いに合わせた破片を出してアイテム, スコア, ディスクの判定をして消える
void Shrimporin_Death0(ShrimporinObject* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b8080((Enemy*)p, &c, (MotionID*)sShrimporinMotions, 3, p->work[1]);
  TryDropItem(2, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたとき, 斬られた姿で破片を飛ばしながら落ち, 地形に当たるか 24 フレームたつと爆発する (Shrimporin_Death0)
void Shrimporin_Death1(ShrimporinObject* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = (pZero2->pos.x - p->pos.x > 0);
      SetSpriteAnimation(p, MOTION(OM013_SHRIMPOLIN, 4));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      // FAKEMATCH(plus-minus-n)
      c.x = PIXEL(0.375);
      c.x -= isRight * PIXEL(0.75);
      c.y = PIXEL(0.375);
      FUN_080b869c((Entity*)p, &p->pos, &c, 64, (MotionID*)&sShrimporinMotions[3], 24, 1, p->work[1]);
      p->work[2] = 24;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 48;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0 || Collision_GetAttrAtTilesOnly(p->pos.x, p->pos.y)) Shrimporin_Death0(p);
      break;
    }
  }
}

// 氷漬けのもの (種類 2) が壊されたとき, 氷が割れる音を出して破片を散らして消える
void Shrimporin_Death3(ShrimporinObject* p) {
  EXIT_BODY(p);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  if (p->work[1] == 0) {
    PlaySound(SE_ICE_BREAK);
  } else {
    PlaySound(SE_UNK_122);
  }
  CreateShrimporinShards(p->pos.x, p->pos.y, p->work[1]);
}

// リコイルロッドで突かれて, ゼロと反対の向きへ飛ばされ, 壁か何かに当たるか雪に落ちたら倒れる
void Shrimporin_Mode7(ShrimporinObject* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx, y, dy, len;
      GotoSpriteAnimation(p, MOTION(OM013_SHRIMPOLIN, 3), 6, 1);
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = dx = p->pos.x - pZero2->pos.x;
      y = p->pos.y + PIXEL(24);
      VELOCITY(p)->y = dy = y - pZero2->pos.y;
      len = (dx >> 8) * (dx >> 8);
      len += (dy >> 8) * (dy >> 8);
      len = Sqrt(len) << 8;
      if (len != 0) {
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = (VELOCITY(p)->x * PIXEL(1)) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y * PIXEL(1)) / len;
        VELOCITY(p)->x *= 4;
        VELOCITY(p)->y *= 4;
      } else {
        VELOCITY(p)->x = PIXEL(4);
        VELOCITY(p)->y = 0;
      }
      Hitbox_SetDefs(&p->body, &sShrimporinHitboxDefs[5]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 d;
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->x != 0) {
        if (VELOCITY(p)->x > 0) {
          d = Collision_PushOutLeftTilesOnly(p->pos.x + PIXEL(12), p->pos.y - PIXEL(8));
          if (d < 0) {
            p->pos.x += d;
            Shrimporin_Death0(p);
            return;
          }
        } else {
          d = Collision_PushOutRightTilesOnly(p->pos.x - PIXEL(12), p->pos.y - PIXEL(8));
          if (d > 0) {
            p->pos.x += d;
            Shrimporin_Death0(p);
            return;
          }
        }
      }
      if ((p->body).status & BODY_STATUS_HIT) {
        Shrimporin_Death0(p);
        return;
      }
      d = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y);
      if (d < 0) {
        if (VELOCITY(p)->x != 0) {
          if (p->pos.x > p->homeX) {
            if (p->pos.x > p->homeX + PIXEL(360)) p->homeX = p->pos.x - PIXEL(360);
          } else {
            if (p->pos.x < p->homeX - PIXEL(360)) p->homeX = p->pos.x + PIXEL(360);
          }
        }
        p->pos.y += d;
        CreateShrimporinPopOut(p->pos.x, p->pos.y, p->work[1]);
        Shrimporin_Death0(p);
      }
      break;
    }
  }
}
