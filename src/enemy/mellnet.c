#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

void FUN_080b84f4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void FUN_080b857c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

typedef struct Mellnet {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, Element Effect
  u8 cell;            // 0xB8, unk_coord を中心にした 3x3 マスのどこへ飛ぶか (0..8, 4 が中心)
  u8 unk_b9[11];      // 0xB9
} Mellnet;
static_assert(sizeof(Mellnet) == sizeof(Enemy));

typedef void (*MellnetFunc)(Mellnet*);

void Mellnet_Init(Mellnet* p);
void Mellnet_Update(Mellnet* p);
void Mellnet_Die(Mellnet* p);

const EnemyRoutine gMellnetRoutine = {
    [ENTITY_INIT] = (void*)Mellnet_Init,
    [ENTITY_UPDATE] = (void*)Mellnet_Update,
    [ENTITY_DIE] = (void*)Mellnet_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

void nop_0807d990(Mellnet* p);
void Mellnet_CheckRecoil(Mellnet* p);
void Mellnet_WaitElement(Mellnet* p);

static const MellnetFunc sMellnetUpdates1[7] = {
    Mellnet_WaitElement,
    Mellnet_CheckRecoil,
    Mellnet_CheckRecoil,
    Mellnet_CheckRecoil,
    Mellnet_CheckRecoil,
    Mellnet_CheckRecoil,
    nop_0807d990,
};

void Mellnet_Mode0(Mellnet* p);
void Mellnet_Mode1(Mellnet* p);
void Mellnet_Mode2(Mellnet* p);
void Mellnet_Mode3(Mellnet* p);
void Mellnet_Mode4(Mellnet* p);
void Mellnet_Mode5(Mellnet* p);
void Mellnet_Mode6(Mellnet* p);

static const MellnetFunc sMellnetUpdates2[7] = {
    Mellnet_Mode0,
    Mellnet_Mode1,
    Mellnet_Mode2,
    Mellnet_Mode3,
    Mellnet_Mode4,
    Mellnet_Mode5,
    Mellnet_Mode6,
};

void Mellnet_Death0(Mellnet* p);
void Mellnet_Death1(Mellnet* p);
void Mellnet_Mode6(Mellnet* p);

static const MellnetFunc sMellnetDeads[3] = {
    Mellnet_Death0,
    Mellnet_Death1,
    Mellnet_Mode6,
};

static const HitboxDef sMellnetHitboxDefs[4] = {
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
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(24)},
     },
};  // 0x08367CDC

static const Coords32 sMellnetElementCoord = {PIXEL(0), PIXEL(0)};
static const u8 sMellnetInitModes[2] = {1, 2};

static const MotionID sMellnetMode1Motions[2] = {MOTION(OM071_MELLNET, 0), MOTION(OM071_MELLNET, 10)};
static const MotionID sMellnetMode2Motions[2] = {MOTION(OM071_MELLNET, 0), MOTION(OM071_MELLNET, 10)};
static const MotionID sMellnetMode4Motions[3][2] = {
    {MOTION(OM071_MELLNET, 1), MOTION(OM071_MELLNET, 11)},
    {MOTION(OM071_MELLNET, 2), MOTION(OM071_MELLNET, 12)},
    {MOTION(OM071_MELLNET, 3), MOTION(OM071_MELLNET, 13)},
};
static const MotionID sMellnetMode5Motions[2] = {MOTION(OM071_MELLNET, 4), MOTION(OM071_MELLNET, 14)};
static const MotionID sMellnetDebrisMotions[3] = {MOTION(OM071_MELLNET, 7), MOTION(OM071_MELLNET, 8), MOTION(OM071_MELLNET, 9)};
static const MotionID sMellnetDeath1Motions[1] = {MOTION(OM071_MELLNET, 6)};
static const MotionID sMellnetMode6Motions[2] = {MOTION(OM071_MELLNET, 0), MOTION(OM071_MELLNET, 10)};

// ビーサーバーが放つメルネットを (x, y) に作る
void CreateMellnet(s32 x, s32 y, u8 xflip) {
  Mellnet* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_MELLNET);
    p->work[0] = 1;
    p->work[2] = xflip;
    p->pos.x = x, p->pos.y = y;
  }
}

static void Mellnet_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// 体力が尽きたら, 斬られたかリコイルロッドかで倒れ方を選んで ENTITY_DIE に移る
bool8 Mellnet_TryKill(Mellnet* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 2;
    } else {
      p->mode[1] = 0;
    }
    Mellnet_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 凍ったら 1 回だけ更新してから止める, 凍っている間にリコイルロッドで突かれたら動きを戻す
bool8 Mellnet_UpdateFrozen(Mellnet* p) {
  if (p->mode[1] != 6 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sMellnetUpdates1[p->mode[1]])(p);
          (sMellnetUpdates2[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if (IsFrozen(p)) {
          if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
            p->mode[3] = 0;
            break;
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

// 攻撃を受けたら, リコイルロッドなら吹き飛び, そうでなければ属性エフェクトを付ける
void Mellnet_ApplyElementHit(Mellnet* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if (((p->body).status & BODY_STATUS_RECOILED)) {
      p->mode[1] = 6, p->mode[2] = 0;
    } else {
      p->elfx = (void*)Element_ApplyEffect(0, (HitboxEntity*)p, &sMellnetElementCoord);
      if (p->elfx != NULL) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
    }
  }
}

// 置かれたものかビーサーバーが放ったものかで最初のモードを選び, 当たり判定を初期化して最初の更新をする
void Mellnet_Init(Mellnet* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sMellnetInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sMellnetHitboxDefs, 4, Mellnet_OnHit);
  p->elfx = NULL;
  Mellnet_Update(p);
}

// 倒されたか, 属性攻撃を受けたか, 凍っているかを見てから mode[1] の処理を呼ぶ
void Mellnet_Update(Mellnet* p) {
  if (Mellnet_TryKill(p)) return;
  Mellnet_ApplyElementHit(p);
  if (Mellnet_UpdateFrozen(p)) return;
  (sMellnetUpdates1[p->mode[1]])(p);
  (sMellnetUpdates2[p->mode[1]])(p);
}

// メットール出現中は置かれたメルネットを消し, それ以外は倒れ方ごとの処理を呼ぶ
void Mellnet_Die(Mellnet* p) {
  if (p->work[0] == 0 && IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sMellnetDeads[p->mode[1]])(p);
}

void nop_0807d990(Mellnet* p) {}

// リコイルロッドで突かれたら吹き飛ぶ (mode 6)
void Mellnet_CheckRecoil(Mellnet* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 6, p->mode[2] = 0;
  }
}

// 属性エフェクトが消えたら攻撃判定を戻し, 凍っていなければ動き出す (mode 4)
void Mellnet_WaitElement(Mellnet* p) {
  Entity* elfx = p->elfx;
  if (elfx == NULL || Element_IsEffectDone(elfx)) {
    Hitbox_SetDefs(&p->body, &sMellnetHitboxDefs[1]);
    p->elfx = NULL;
    if (!IsFrozen(p)) p->mode[1] = 4, p->mode[2] = 0;
  }

  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 6, p->mode[2] = 0;
  }
}

// 属性エフェクトが付いている間, 攻撃判定を外して喰らい判定だけにする
void Mellnet_Mode0(Mellnet* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sMellnetHitboxDefs[2]);
    p->mode[2]++;
  }
}

// 置かれたメルネットは 30 フレーム待ってから mode 3 に移る
void Mellnet_Mode1(Mellnet* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 30;
      Hitbox_SetDefs(&p->body, &sMellnetHitboxDefs[1]);
      SetSpriteAnimation(p, sMellnetMode1Motions[(p->flags & X_FLIP) != 0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ビーサーバーから左右に放たれて 21 フレーム横へ飛び, 16 フレーム止まってから mode 3 に移る
void Mellnet_Mode2(Mellnet* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 25;
      SET_FACING(p, p->work[2]);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[2] * PIXEL(6) - PIXEL(3);
      p->work[2] = 21;
      Hitbox_SetDefs(&p->body, &sMellnetHitboxDefs[1]);
      SetSpriteAnimation(p, sMellnetMode2Motions[(p->flags & X_FLIP) != 0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      if (--p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 16;
      p->renderPrio = 23;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 今いる位置 (unk_coord) を中心にした 3x3 マスをでたらめに 6 回飛び回ってから mode 4 に移る
void Mellnet_Mode3(Mellnet* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 6;
      p->cell = 4;
      UNK_COORD(p)->x = p->pos.x, UNK_COORD(p)->y = p->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 len, dy, dx;
      p->cell += 1 + (RANDOM(gRng) & 7);
      p->cell %= 9;
      dx = UNK_COORD(p)->x;
      dx -= PIXEL(16);
      dx += (u8)(p->cell % 3) * PIXEL(16);
      dx -= p->pos.x;
      dy = UNK_COORD(p)->y;
      dy -= PIXEL(16);
      dy += (u8)(p->cell / 3) * PIXEL(16);
      dy -= p->pos.y;
      len = (dx >> 8) * (dx >> 8);
      len += (dy >> 8) * (dy >> 8);
      len = Sqrt(len) << 8;
      // FAKEMATCH(staged-store)
      dx = (dx * PIXEL(1)) / len;
      dy = (dy * PIXEL(1)) / len;
      dx = Q8_MUL(dx, PIXEL(3.5));
      dy = Q8_MUL(dy, PIXEL(3.5));
      VELOCITY(p)->x = dx;
      VELOCITY(p)->y = dy;
      p->work[3] = len / PIXEL(3.5);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (--p->work[3] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 3: {
      p->work[3] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      if (--p->work[3] == 0) {
        p->work[2]--;
        if (p->work[2] == 0) {
          p->mode[1] = 4, p->mode[2] = 0;
        } else {
          p->mode[2] = 1;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ゼロの方を向いて身構え, ゼロの 24px 上へ向けて 1 フレーム 4px の速さを決めてから mode 5 で突っ込む
// 距離とコマ番号に同じ変数 n を使い回すと一致する (原典はどちらも r7 に載る)
void Mellnet_Mode4(Mellnet* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      s32 dx, y, dy;
      Hitbox_SetDefs(&p->body, &sMellnetHitboxDefs[1]);
      SET_FACING(p, p->pos.x < pZero2->pos.x);
      dx = pZero2->pos.x - p->pos.x;
      y = pZero2->pos.y - PIXEL(24);
      dy = y - p->pos.y;
      n = (dx >> 8) * (dx >> 8);
      n += (dy >> 8) * (dy >> 8);
      n = Sqrt(n) << 8;
      // FAKEMATCH(staged-store)
      dx = (dx * PIXEL(1)) / n;
      dy = (dy * PIXEL(1)) / n;
      dx *= 4;
      dy *= 4;
      VELOCITY(p)->x = dx;
      VELOCITY(p)->y = dy;
      n = p->motion.cmdIdx;
      GotoSpriteAnimation(p, sMellnetMode4Motions[0][(p->flags & X_FLIP) != 0], n, 3);
      p->work[2] = 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      n = p->motion.cmdIdx;
      GotoSpriteAnimation(p, sMellnetMode4Motions[1][(p->flags & X_FLIP) != 0], n, 3);
      p->work[2] = 15;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      n = p->motion.cmdIdx;
      GotoSpriteAnimation(p, sMellnetMode4Motions[2][(p->flags & X_FLIP) != 0], n, 3);
      p->work[2] = 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1] = 5, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 今のコマのまま飛ぶ姿に替えて d の向きへ飛び, ビーサーバーが放ったものは画面から離れると消える
void Mellnet_Mode5(Mellnet* p) {
  switch (p->mode[2]) {
    case 0: {
      u8 cmdIdx;
      PlaySound(SE_UNK_108);
      cmdIdx = p->motion.cmdIdx;
      GotoSpriteAnimation(p, sMellnetMode5Motions[(p->flags & X_FLIP) != 0], cmdIdx, 3);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[0] == 1 && Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 倒されたとき, 煙と破片を出してアイテム, スコア, ディスクの判定をして消える
void Mellnet_Death0(Mellnet* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y;
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  if (p->work[0] == 0) {
    FUN_080b7f70((Entity*)p, &c, (MotionID*)sMellnetDebrisMotions, 3);
  } else {
    FUN_080b7ffc((Entity*)p, &c, (MotionID*)sMellnetDebrisMotions, 3);
  }
  if (p->work[0] == 0) {
    TryDropItem(3, &p->pos);
  } else {
    TryDropItem(3, &p->pos);
  }
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたとき, ゼロと反対へ斬られた姿で破片を飛ばしながら落ち, 地形に当たるか 24 フレームたつと爆発する (Mellnet_Death0)
void Mellnet_Death1(Mellnet* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = (pZero2->pos.x - p->pos.x > 0);
      p->pos.x -= isRight * PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM071_MELLNET, 5));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      // FAKEMATCH(plus-minus-n)
      c.x = PIXEL(0.375);
      c.x -= isRight * PIXEL(0.75);
      c.y = PIXEL(0.375);
      if (p->work[0] == 0) {
        FUN_080b84f4((Entity*)p, &p->pos, &c, 64, (MotionID*)sMellnetDeath1Motions, 24);
      } else {
        FUN_080b857c((Entity*)p, &p->pos, &c, 64, (MotionID*)sMellnetDeath1Motions, 24);
      }
      VELOCITY(p)->x = c.x / 2;
      VELOCITY(p)->y = 0;
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y)) Mellnet_Death0(p);
      break;
    }
  }
}

// リコイルロッドで突かれて, ゼロと反対の向きへ飛ばされ, 地形か何かに当たったら倒れる
// 残差 (113 対 113 命令, 25 か所): p と len の callee-saved (原典は p=r5, len=r6) が入れ替わるだけ, 命令の並びは一致
//   モーションが定数の同形 Gallisni_Mode7 / GeneratorCannon_Mode7 は同じ C で一致する, モーションを if / else で 2 回 SetSpriteAnimation すると割り当ては原典どおりになる (残り 3 か所) が, 原典は表を引いている (rsbs / asrs 31 / & 2 で添字を作る) ので採らない
//   向きで表を引く式そのものが p の優先度を変えていると見ている
// 試済: 変数を関数先頭 / case 0 の中で宣言, 宣言順, dx, dy を使わない (Shellcrawler_Mode の形), if の向き, 添字を != 0 / !! / ポインタ演算 / キャストで書く (どれも同じか悪化)
//   len を使い回してモーションを受ける, dx を使い回して添字を受ける (どちらも同じか悪化)
// 未: 表を const なしで読む以外の Tier C
NON_MATCH void Mellnet_Mode6(Mellnet* p) {
#ifdef NONMATCHING_C
  s32 dx, y, dy, len;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sMellnetHitboxDefs[3]);
      SetSpriteAnimation(p, sMellnetMode6Motions[(p->flags & X_FLIP) ? 1 : 0]);
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = dx = p->pos.x - pZero2->pos.x;
      y = p->pos.y - PIXEL(24);
      VELOCITY(p)->y = dy = y - pZero2->pos.y;
      len = (dx >> 8) * (dx >> 8);
      len += (dy >> 8) * (dy >> 8);
      len = Sqrt(len) << 8;
      if (len != 0) {
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = (VELOCITY(p)->x * PIXEL(1)) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y * PIXEL(1)) / len;
        VELOCITY(p)->x *= 6;
        VELOCITY(p)->y *= 6;
      } else {
        VELOCITY(p)->x = PIXEL(6);
        VELOCITY(p)->y = 0;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) || ((p->body).status & BODY_STATUS_HIT)) Mellnet_Death0(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/Mellnet_Mode6.inc");
#endif
}
