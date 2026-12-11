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
#include "vfx.h"
#include "vfx/battle.h"

// work[0] が 0, 1 は本体 (1 は向きが逆), 2, 3 は本体が撃つ弾 (2 は上下左右, 3 は斜め, 向きは work[1])
typedef struct Crossbyne {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, 属性攻撃を受けたときのエフェクト
  u8 unk_b8;          // 0xB8, 弾を撃つ前は 1, 撃つと 0 になり, 斬られたときの姿を選ぶのに使う
  u8 unk_b9[11];      // 0xB9
} Crossbyne;
static_assert(sizeof(Crossbyne) == sizeof(Enemy));

typedef void (*CrossbyneFunc)(Crossbyne*);

void FUN_080b83d4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

void Crossbyne_Init(Crossbyne* p);
void Crossbyne_Update(Crossbyne* p);
void Crossbyne_Die(Crossbyne* p);

const EnemyRoutine gCrossbyneRoutine = {
    [ENTITY_INIT] = (void*)Crossbyne_Init,
    [ENTITY_UPDATE] = (void*)Crossbyne_Update,
    [ENTITY_DIE] = (void*)Crossbyne_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

Crossbyne* CreateCrossbyne(s32 x, s32 y, u8 n) {
  Crossbyne* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CROSSBYNE);
    p->work[0] = n;
    p->pos.x = x, p->pos.y = y;
  }
  return p;
}

static const Coords16 Coord16_ARRAY_08367c14[4];

// 0x0807CC50
static void FUN_0807cc50(s32 x, s32 y) {
  s32 i;
  const Coords16* c = Coord16_ARRAY_08367c14;

  for (i = 0; i < (s32)ARRAY_COUNT(Coord16_ARRAY_08367c14); i++) {
    Crossbyne* p = AllocEntityFirst(gEnemyHeaderPtr);
    if (p != NULL) {
      INIT_ENEMY_ROUTINE(p, ENEMY_CROSSBYNE);
      p->work[0] = 2, p->work[1] = i;
      // FAKEMATCH(staged-store)
      p->pos.x = x;
      p->pos.x += c[i].x;
      p->pos.y = y;
      p->pos.y += c[i].y;
    }
  }
}

static ALIGNED(2) const Coords16 Coord16_ARRAY_08367c24[4];

static void FUN_0807cce0(s32 x, s32 y) {
  s32 i;
  const Coords16* c = Coord16_ARRAY_08367c24;

  for (i = 0; i < (s32)ARRAY_COUNT(Coord16_ARRAY_08367c24); i++) {
    Crossbyne* p = AllocEntityFirst(gEnemyHeaderPtr);
    if (p != NULL) {
      INIT_ENEMY_ROUTINE(p, ENEMY_CROSSBYNE);
      p->work[0] = 3, p->work[1] = i;
      // FAKEMATCH(staged-store)
      p->pos.x = x;
      p->pos.x += c[i].x;
      p->pos.y = y;
      p->pos.y += c[i].y;
    }
  }
}

// 0x0807CD70
static void Crossbyne_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

void nop_0807cf5c(Crossbyne* p);
void Crossbyne_WaitElfx(Crossbyne* p);

static const CrossbyneFunc sCrossbyneUpdates1[7] = {
    Crossbyne_WaitElfx,
    nop_0807cf5c,
    nop_0807cf5c,
    nop_0807cf5c,
    nop_0807cf5c,
    nop_0807cf5c,
    nop_0807cf5c,
};

void Crossbyne_Mode0(Crossbyne* p);
void Crossbyne_Mode1(Crossbyne* p);
void Crossbyne_Mode2(Crossbyne* p);
void Crossbyne_Mode3(Crossbyne* p);
void Crossbyne_Mode4(Crossbyne* p);
void Crossbyne_Mode5(Crossbyne* p);
void Crossbyne_Mode6(Crossbyne* p);

static const CrossbyneFunc sCrossbyneUpdates2[7] = {
    Crossbyne_Mode0,
    Crossbyne_Mode1,
    Crossbyne_Mode2,
    Crossbyne_Mode3,
    Crossbyne_Mode4,
    Crossbyne_Mode5,
    Crossbyne_Mode6,
};

void Crossbyne_Death0(Crossbyne* p);
void Crossbyne_Death1(Crossbyne* p);
void Crossbyne_Death2(Crossbyne* p);

static const CrossbyneFunc sCrossbyneDeads[3] = {
    Crossbyne_Death0,
    Crossbyne_Death1,
    Crossbyne_Death2,
};

static const HitboxDef sCrossbyneHitboxDefs[5] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(28), PIXEL(28)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(28), PIXEL(28)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
};  // 0x08367B9C

static ALIGNED(2) const Coords16 Coord16_ARRAY_08367c14[4] = {
    {-PIXEL(14), PIXEL(0)  },
    {PIXEL(14),  PIXEL(0)  },
    {PIXEL(0),   -PIXEL(14)},
    {PIXEL(0),   PIXEL(14) },
};  // 0x08367C14

static ALIGNED(2) const Coords16 Coord16_ARRAY_08367c24[4] = {
    {-PIXEL(9), -PIXEL(9)},
    {PIXEL(9),  -PIXEL(9)},
    {-PIXEL(9), PIXEL(9) },
    {PIXEL(9),  PIXEL(9) },
};

static const Coords32 sCrossbyneElementCoord = {PIXEL(0), PIXEL(0)};  // 0x08367C34

static const u8 sCrossbyneInitModes[4] = {1, 1, 5, 6};  // 0x08367C3C

// 本体の種類 (work[0]) ごとのモーション
static const MotionID sCrossbyneOpenMotions[2] = {MOTION(OM067_CROSSBYNE, 0), MOTION(OM067_CROSSBYNE, 1)};  // 0x08367C40
static const MotionID sCrossbyneAimMotions[2] = {MOTION(OM067_CROSSBYNE, 4), MOTION(OM067_CROSSBYNE, 5)};
static const MotionID sCrossbyneShootMotions[2] = {MOTION(OM067_CROSSBYNE, 16), MOTION(OM067_CROSSBYNE, 17)};
static const MotionID sCrossbyneCloseMotions[2] = {MOTION(OM067_CROSSBYNE, 2), MOTION(OM067_CROSSBYNE, 3)};
static const MotionID sCrossbyneDebrisMotions[3] = {MOTION(OM067_CROSSBYNE, 21), MOTION(OM067_CROSSBYNE, 22), MOTION(OM067_CROSSBYNE, 23)};

// 斬られたときの姿と飛ぶ破片, work[0] * 2 + unk_b8 で引く
static const MotionID sCrossbyneSlashedMotions[4] = {
    MOTION(OM067_CROSSBYNE, 9),
    MOTION(OM067_CROSSBYNE, 7),
    MOTION(OM067_CROSSBYNE, 13),
    MOTION(OM067_CROSSBYNE, 11),
};
static const MotionID sCrossbyneSlashedPartMotions[4] = {
    MOTION(OM067_CROSSBYNE, 8),
    MOTION(OM067_CROSSBYNE, 6),
    MOTION(OM067_CROSSBYNE, 12),
    MOTION(OM067_CROSSBYNE, 10),
};

// 倒されていれば, 本体は斬られたかどうかで, 弾はそれ用の倒され方で Die へ移って TRUE を返す
bool8 Crossbyne_CheckDeath(Crossbyne* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if (p->work[0] == 0 || p->work[0] == 1) {
      if ((p->body).status & BODY_STATUS_SLASHED) {
        p->mode[1] = 1;
      } else {
        p->mode[1] = 0;
      }
    } else {
      p->mode[1] = 2;
    }
    return TRUE;
  }
  return FALSE;
}

// 本体が開いている (モード 2) ときに属性攻撃を受けたらエフェクトを付けてモード 0 へ
void Crossbyne_ApplyElementHit(Crossbyne* p) {
  if ((p->work[0] == 0 || p->work[0] == 1) && p->mode[1] == 2 && p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sCrossbyneElementCoord);
    if (p->elfx != NULL) {
      p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

// 種類ごとの当たり判定を付け, 本体は改造カードで HP を増やして最初の更新をする
void Crossbyne_Init(Crossbyne* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sCrossbyneInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] > 1) {
    INIT_BODY(p, sCrossbyneHitboxDefs, 2, NULL);
  } else {
    if (FLAG(gSystemSaveData.flags, MOD_CROSSBYNE) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, sCrossbyneHitboxDefs, 8, NULL);
    } else {
      INIT_BODY(p, sCrossbyneHitboxDefs, 4, NULL);
    }
  }
  HitboxBody_SetOnHit(Crossbyne_OnHit, &p->body);
  p->elfx = NULL;
  p->unk_b8 = 1;
  p->renderPrio = 20;
  Crossbyne_Update(p);
}

// 倒されていなければ属性攻撃を見てから今のモードの処理をする
void Crossbyne_Update(Crossbyne* p) {
  bool8 isDead = Crossbyne_CheckDeath(p);
  if (!isDead) {
    Crossbyne_ApplyElementHit(p);
    (sCrossbyneUpdates1[p->mode[1]])(p);
    (sCrossbyneUpdates2[p->mode[1]])(p);
  }
}

// 倒され方ごとの処理をする
void Crossbyne_Die(Crossbyne* p) { (sCrossbyneDeads[p->mode[1]])(p); }

void nop_0807cf5c(Crossbyne* p) {}

// 属性攻撃のエフェクトが消えたらモード 2 へ
void Crossbyne_WaitElfx(Crossbyne* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 2, p->mode[2] = 0;
  }
}

void Crossbyne_Mode0(Crossbyne* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sCrossbyneHitboxDefs[2]);
    p->mode[2]++;
  }
}

// 開くアニメを流してモード 2 へ
void Crossbyne_Mode1(Crossbyne* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_12b);
      SetSpriteAnimation(p, sCrossbyneOpenMotions[p->work[0]]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 32 フレーム構えてから撃つ動きに入り, コマ 3 で撃つモードへ
void Crossbyne_Mode2(Crossbyne* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 32;
      Hitbox_SetDefs(&p->body, &sCrossbyneHitboxDefs[1]);
      SetSpriteAnimation(p, sCrossbyneAimMotions[p->work[0]]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx == 3) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 4 方向へ弾を撃ってモード 4 へ
void Crossbyne_Mode3(Crossbyne* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_ENEMY_SHOT);
      if (p->work[0] == 0) {
        FUN_0807cc50(p->pos.x, p->pos.y);
      } else {
        FUN_0807cce0(p->pos.x, p->pos.y);
      }
      p->unk_b8 = 0;
      SetSpriteAnimation(p, sCrossbyneShootMotions[p->work[0]]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 閉じるアニメが終わったら消える
void Crossbyne_Mode4(Crossbyne* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sCrossbyneHitboxDefs[0]);
      SetSpriteAnimation(p, sCrossbyneCloseMotions[p->work[0]]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 上下左右に飛ぶ弾, work[1] の向きへまっすぐ飛び, 画面から離れたら消える
void Crossbyne_Mode5(Crossbyne* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sCrossbyneHitboxDefs[3]);
      if (p->work[1] == 0 || p->work[1] == 1) {
        SetSpriteAnimation(p, MOTION(OM067_CROSSBYNE, 19));
        SET_FACING(p, p->work[1]);
        // IDIOM(plus-minus-n)
        VELOCITY(p)->x = p->work[1] * PIXEL(4) - PIXEL(2);
        VELOCITY(p)->y = 0;
      } else {
        SET_YFLIP(p, p->work[1] & 1);
        SetSpriteAnimation(p, MOTION(OM067_CROSSBYNE, 18));
        VELOCITY(p)->x = 0;
        // IDIOM(plus-minus-n)
        VELOCITY(p)->y = (p->work[1] & 1) * PIXEL(4) - PIXEL(2);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(16)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 斜めに飛ぶ弾, work[1] の bit0 が左右, bit1 が上下, 画面から離れたら消える
void Crossbyne_Mode6(Crossbyne* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sCrossbyneHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM067_CROSSBYNE, 20));
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(1.375);
      VELOCITY(p)->x += (p->work[1] & 1) * PIXEL(2.75);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->y = -PIXEL(1.375) + ((p->work[1] >> 1) & 1) * PIXEL(2.75);
      SET_FACING(p, p->work[1] & 1);
      SET_YFLIP(p, (p->work[1] >> 1) & 1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(16)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 本体が倒されたとき, 煙と破片を出してスコアとディスクの判定をして消える
void Crossbyne_Death0(Crossbyne* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y;
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7ffc((Entity*)p, &c, (MotionID*)sCrossbyneDebrisMotions, 3);
  TryDropItem(0, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 本体が斬られたとき, ゼロと反対へ斬られた姿になり, 破片を飛ばしてから爆発する (Crossbyne_Death0)
// 保留: 149 vs 153 命令, 向きの三項演算子で, 原典は真の側で切り詰めず偽の側で u8 に切り詰めるが, こちらは逆になる, CreateScaledBattleVFX の引数は & 0xFF で切り詰める
// isRight を s32 / bool8, xflip を s32, if / else で書く, ^ 1 と ^ work[0] は試済, 表は work[0] * 2 + unk_b8 の 1 次元で引くと合う
// CreateScaledBattleVFX の第 4 引数は bool16 (呼ばれる側が lsls #16 で広げる), 原典はここで両方の腕に & 0xFF をかけるので呼ぶ側は 8 ビットの型で渡している, 宣言を bool8 にしても bool16 にしても今の下書きの出力は同じ
// 試済 (2026-11-28): isRight を s32 にしても変化なし, xflip を s32 にして呼び出しを (bool8) でキャストすると 10 hunk に悪化
NON_MATCH void Crossbyne_Death1(Crossbyne* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = (pZero2->pos.x - p->pos.x > 0);
      bool8 xflip = (p->work[0] == 1) ? isRight ^ p->work[0] : isRight;
      SET_FACING(p, xflip);
      p->pos.x -= xflip * PIXEL(1);
      SetSpriteAnimation(p, sCrossbyneSlashedMotions[p->work[0] * 2 + p->unk_b8]);
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), (p->work[0] == 1) ? xflip ^ p->work[0] : xflip);
      // FAKEMATCH(plus-minus-n)
      c.x = PIXEL(0.375);
      c.x -= ((p->work[0] == 1) ? xflip ^ p->work[0] : xflip) * PIXEL(0.75);
      c.y = PIXEL(0.375);
      FUN_080b83d4((Entity*)p, &p->pos, &c, 0, (MotionID*)&sCrossbyneSlashedPartMotions[p->work[0] * 2 + p->unk_b8], 24);
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) Crossbyne_Death0(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/Crossbyne_Death1.inc");
#endif
}

// 弾が当たって消えるとき, 煙を出して消える
void Crossbyne_Death2(Crossbyne* p) {
  Coords32 c;
  EXIT_BODY(p);
  c.x = p->pos.x;
  c.y = p->pos.y;
  CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}
