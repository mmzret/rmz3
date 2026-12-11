#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "score.h"
#include "vfx.h"
#include "vfx/battle.h"

// x が lo 以上 hi 未満かを, 符号なしの 1 回の比較で調べる
// 幅は hi - lo のまま渡す (2 * 距離 の定数に書き直すと, 比べる値が 1 小さく正規化されて一致しない)
#define IN_RANGE(x, lo, hi) ((u32)((x) - (lo)) < (u32)((hi) - (lo)))

typedef struct PillerCannon {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 x_b4;           // 0xB4
  u8 unk_b8;          // 0xB8, 0 なら砲身を添字 0 から, 1 なら 6 から回す
  bool8 opened;       // 0xB9, 開いていてリコイルロッドで倒せるか
  u8 unk_ba;          // 0xBA
  u8 aimIdx;          // 0xBB, ゼロを向いたときの砲身の向き (sPillerCannonMotions の添字), 撃ったあとここから回し始める
  Entity* elfx;       // 0xBC, Element FX
  u8 stopTimer;       // 0xC0, 炎の攻撃でエフェクトが付かなかったとき止まる残りフレーム
  u8 unk_c1[3];       // 0xC1
} PillerCannon;
static_assert(sizeof(PillerCannon) == sizeof(Enemy));

typedef bool32 (*PillerCannonBoolFunc)(PillerCannon*);
typedef void (*PillerCannonFunc)(PillerCannon*);

static const HitboxDef sPillerCannonHitboxDefs[14];
static const MotionID sPillerCannonMotions[7];
static const Coords32 sPillerCannonElementCoord;
static const s32 sPillerCannonHitboxIdx[7];

static void PillerCannon_Init(PillerCannon* p);
static void PillerCannon_Update(PillerCannon* p);
static void PillerCannon_Die(PillerCannon* p);

const EnemyRoutine gPillerCannonRoutine = {
    [ENTITY_INIT] = (void*)PillerCannon_Init,
    [ENTITY_UPDATE] = (void*)PillerCannon_Update,
    [ENTITY_DIE] = (void*)PillerCannon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static PillerCannon* Unused_CreatePillerCannon(Coords32* c, u8 n) {
  PillerCannon* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_PILLER_CANNON);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

void PillerCannon_OnHit(HitboxBody* body, Coords32* c1, Coords32* _);

static void PillerCannon_Init(PillerCannon* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (FLAG(gSystemSaveData.flags, MOD_PILLER_CANNON) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sPillerCannonHitboxDefs, 12, NULL);
  } else {
    INIT_BODY(p, sPillerCannonHitboxDefs, 8, NULL);
  }
  HitboxBody_SetOnHit(PillerCannon_OnHit, &p->body);
  p->x_b4 = p->pos.x;
  (*VELOCITY(p)) = p->pos;
  p->unk_b8 = 0;
  p->elfx = NULL;
  p->opened = 0;
  p->aimIdx = 0;
  p->stopTimer = 0;
  p->pos.x += PIXEL(8);
  if (p->work[0] == 0) {
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM008_PILLAR_CANNON, 0));
    UpdateSpriteAnimation(p);
  }
  PillerCannon_Update(p);
}

bool32 FUN_0806860c(PillerCannon* p);
bool32 FUN_08068614(PillerCannon* p);
bool32 FUN_080686b0(PillerCannon* p);
bool32 FUN_08068780(PillerCannon* p);
bool32 FUN_08068ad8(PillerCannon* p);
bool32 FUN_08068c84(PillerCannon* p);
bool32 FUN_08068e60(PillerCannon* p);
bool32 FUN_08068eb0(PillerCannon* p);
bool32 FUN_08068eb8(PillerCannon* p);

void PillerCannon_Mode0(PillerCannon* p);
static void PillerCannon_Mode1(PillerCannon* p);
static void PillerCannon_Mode2(PillerCannon* p);
void PillerCannon_Mode3(PillerCannon* p);
void PillerCannon_Mode4(PillerCannon* p);
void PillerCannon_Mode5(PillerCannon* p);
void PillerCannon_Mode6(PillerCannon* p);
void PillerCannon_Mode7(PillerCannon* p);
void PillerCannon_Mode8(PillerCannon* p);

bool32 PillerCannon_ApplyElementHit(PillerCannon* p);

void PillerCannon_Update(PillerCannon* p) {
  static const PillerCannonBoolFunc sPillerCannonUpdates1[9] = {
      FUN_0806860c,
      FUN_08068614,
      FUN_080686b0,
      FUN_08068780,
      FUN_08068ad8,
      FUN_08068c84,
      FUN_08068e60,
      FUN_08068eb0,
      FUN_08068eb8,
  };
  static const PillerCannonFunc sPillerCannonUpdates2[9] = {
      PillerCannon_Mode0,
      PillerCannon_Mode1,
      PillerCannon_Mode2,
      PillerCannon_Mode3,
      PillerCannon_Mode4,
      PillerCannon_Mode5,
      PillerCannon_Mode6,
      PillerCannon_Mode7,
      PillerCannon_Mode8,
  };

  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    PillerCannon_Die(p);
    return;
  }
  (sPillerCannonUpdates1[p->mode[1]])(p);
  PillerCannon_ApplyElementHit(p);

  if (p->mode[1] != 6 && p->mode[1] != 8 && IsFrozen(p)) {
    p->unk_ba = p->mode[1];
    return;
  }
  if (p->elfx != NULL) {
    if (!Element_IsEffectDone(p->elfx)) {
      Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[12]);
      return;
    }
    Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[11]);
    p->elfx = NULL;
  }
  if (p->stopTimer > 0) {
    p->stopTimer--;
    return;
  }
  (sPillerCannonUpdates2[p->mode[1]])(p);
}

static void PillerCannon_Die(PillerCannon* p) {
  Coords32 c;
  if (FLAG(gRunProgress.progress.flags, METTAUR_ENABLED)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      EXIT_BODY(p);
      FALLTHROUGH;
    }
    case 1: {
      c.x = p->pos.x, c.y = p->pos.y;  // ??
      p->mode[2]++;
      break;
    }
    case 2: {
      c.x = VELOCITY(p)->x, c.y = VELOCITY(p)->y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      PlaySound(SE_ENEMY_EXPLODE);
      TryDropItem(4, &p->pos);
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

bool32 FUN_0806860c(PillerCannon* p) { return TRUE; }

void PillerCannon_Mode0(PillerCannon* p) {}

bool32 FUN_08068614(PillerCannon* p) { return TRUE; }

// 閉じて当たり判定を戻し, 付いていた属性エフェクトを消して, ゼロが前後 96 ドットに入ったら開くモードへ
static void PillerCannon_Mode1(PillerCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM008_PILLAR_CANNON, 0));
      p->opened = 0;
      Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[0]);
      if (p->elfx != NULL) {
        Entity* elfx;
        (p->elfx)->flags &= ~DISPLAY;
        elfx = p->elfx;
        elfx->flags &= ~DISPLAY;
        elfx->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(elfx, ENTITY_DISAPPEAR);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IN_RANGE(pZero2->pos.x, p->pos.x - PIXEL(96), p->pos.x + PIXEL(96))) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_080686b0(PillerCannon* p) { return TRUE; }

// 閉じて待ち, ゼロが前後 56 ドットに入ってから出ていったら開くモードへ
static void PillerCannon_Mode2(PillerCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM008_PILLAR_CANNON, 0));
      p->opened = 0;
      Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[0]);
      if (p->elfx != NULL) {
        Entity* elfx;
        (p->elfx)->flags &= ~DISPLAY;
        elfx = p->elfx;
        elfx->flags &= ~DISPLAY;
        elfx->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(elfx, ENTITY_DISAPPEAR);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IN_RANGE(pZero2->pos.x, p->pos.x - PIXEL(56), p->pos.x + PIXEL(56))) p->mode[2]++;
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (!IN_RANGE(pZero2->pos.x, p->pos.x - PIXEL(56), p->pos.x + PIXEL(56))) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_08068780(PillerCannon* p) { return TRUE; }

// ゼロの側へ砲身を 1 コマずつ回し, ゼロの方を向いたら撃つモードへ, 回りきったら閉じてモード 1 に戻る
void PillerCannon_Mode3(PillerCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 0) {
        if (p->pos.x > pZero2->pos.x) {
          p->unk_b8 = 0;
          SET_FACING(p, FALSE);
        } else {
          p->unk_b8 = 1;
          SET_FACING(p, TRUE);
        }
      } else {
        if (p->pos.x > pZero2->pos.x) {
          p->unk_b8 = 1;
          SET_FACING(p, TRUE);
        } else {
          p->unk_b8 = 0;
          SET_FACING(p, FALSE);
        }
      }
      if (!p->unk_b8) {
        p->work[3] = 0;
        p->mode[2] = 1;
      } else {
        p->work[3] = 6;
        p->mode[2] = 2;
      }
      SetSpriteAnimation(p, sPillerCannonMotions[p->work[3]]);
      p->opened = 0;
      Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[sPillerCannonHitboxIdx[p->work[3]]]);
      p->work[2] = 6;
      UpdateSpriteAnimation(p);
      break;
    }
    case 1: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        if (p->work[3] > 5) {
          p->mode[2] = 10;
        } else {
          p->work[3]++;
          if (p->work[3] == 3) SET_FACING(p, TRUE);
          SetSpriteAnimation(p, sPillerCannonMotions[p->work[3]]);
          p->work[2] = 6;
          Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[sPillerCannonHitboxIdx[p->work[3]]]);
        }
      }
      if (p->pos.x > pZero2->pos.x) {
        if (p->work[3] == 2) {
          p->aimIdx = p->work[3];
          p->mode[1] = 4, p->mode[2] = 0;
        }
      } else {
        if (p->work[3] == 4) {
          p->aimIdx = p->work[3];
          p->mode[1] = 4, p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        if (p->work[3] == 0) {
          p->mode[2] = 10;
        } else {
          p->work[3]--;
          if (p->work[3] == 3) SET_FACING(p, FALSE);
          SetSpriteAnimation(p, sPillerCannonMotions[p->work[3]]);
          p->work[2] = 6;
          Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[sPillerCannonHitboxIdx[p->work[3]]]);
        }
      }
      if (p->pos.x > pZero2->pos.x) {
        if (p->work[3] == 2) {
          p->aimIdx = p->work[3];
          p->mode[1] = 4, p->mode[2] = 0;
        }
      } else {
        if (p->work[3] == 4) {
          p->aimIdx = p->work[3];
          p->mode[1] = 4, p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(OM008_PILLAR_CANNON, 0));
      Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[0]);
      if (p->elfx != NULL) {
        Entity* elfx;
        (p->elfx)->flags &= ~DISPLAY;
        elfx = p->elfx;
        elfx->flags &= ~DISPLAY;
        elfx->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(elfx, ENTITY_DISAPPEAR);
      }
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        // 種類で分けているが, どちらもモード 1 へ戻る
        if (p->work[0] == 0) {
          p->mode[1] = 1, p->mode[2] = 0;
        } else {
          p->mode[1] = 1, p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

bool32 FUN_08068ad8(PillerCannon* p) { return TRUE; }

// 開いて 3 発レモン弾を撃ち, 閉じてから開いたまま待つモードへ
// 保留: 命令数は一致, 弾を撃つところで原典は速さ (r6) と使われない 0 (r7) を callee-saved に置き, push {r4-r7} になる
// 速さと角度を変数にする (初期値あり / なし) は試済, 命令数が減る
NON_MATCH void PillerCannon_Mode4(PillerCannon* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 22;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      PlaySound(SE_UNK_103);
      SetSpriteAnimation(p, MOTION(OM008_PILLAR_CANNON, 5));
      p->opened = 0;
      p->work[2] = 22;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->opened = 1;
        Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[11]);
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 5: {
      SetSpriteAnimation(p, MOTION(OM008_PILLAR_CANNON, 6));
      p->work[2] = 8;
      p->work[3] = 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        Coords32 c;
        c.y = p->pos.y;
        if (!(p->flags & X_FLIP)) {
          c.x = p->pos.x - PIXEL(24);
          CreateLemon(&c, PIXEL(2.5), 0);
        } else {
          c.x = p->pos.x + PIXEL(24);
          CreateLemon(&c, PIXEL(2.5), 128);
        }
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        PlaySound(SE_ENEMY_SHOT);
        p->work[2] = 8;
        p->work[3]--;
      }
      UpdateSpriteAnimation(p);
      if (p->work[3] == 0) p->mode[2]++;
      break;
    }
    case 7: {
      p->work[2] = 22;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 9: {
      PlaySound(SE_UNK_103);
      SetSpriteAnimation(p, MOTION(OM008_PILLAR_CANNON, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->opened = 0;
        Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[7]);
        p->mode[1] = 5, p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/PillerCannon_Mode4.inc");
#endif
}

bool32 FUN_08068c84(PillerCannon* p) { return TRUE; }

// 砲身を 1 コマずつ回して向きを変え, 回りきったら閉じて 30 フレーム待ち, モード 1 へ戻る
void PillerCannon_Mode5(PillerCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      if (!p->unk_b8) {
        p->work[3] = p->aimIdx;
        p->mode[2] = 1;
      } else {
        p->work[3] = p->aimIdx;
        p->mode[2] = 2;
      }
      SetSpriteAnimation(p, sPillerCannonMotions[p->work[3]]);
      p->work[2] = 6;
      UpdateSpriteAnimation(p);
      break;
    }
    case 1: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        if (p->work[3] > 5) {
          p->mode[2] = 10;
        } else {
          p->work[3]++;
          if (p->work[3] == 3) SET_FACING(p, TRUE);
          SetSpriteAnimation(p, sPillerCannonMotions[p->work[3]]);
          p->work[2] = 6;
          Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[sPillerCannonHitboxIdx[p->work[3]]]);
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        if (p->work[3] == 0) {
          p->mode[2] = 10;
        } else {
          p->work[3]--;
          if (p->work[3] == 3) SET_FACING(p, FALSE);
          SetSpriteAnimation(p, sPillerCannonMotions[p->work[3]]);
          p->work[2] = 6;
          Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[sPillerCannonHitboxIdx[p->work[3]]]);
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(OM008_PILLAR_CANNON, 0));
      Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[0]);
      if (p->elfx != NULL) {
        Entity* elfx;
        (p->elfx)->flags &= ~DISPLAY;
        elfx = p->elfx;
        elfx->flags &= ~DISPLAY;
        elfx->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(elfx, ENTITY_DISAPPEAR);
      }
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] == 0) {
        // 種類で分けているが, どちらもモード 1 へ戻る
        if (p->work[0] == 0) {
          p->mode[1] = 1, p->mode[2] = 0;
        } else {
          p->mode[1] = 1, p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

bool32 FUN_08068e60(PillerCannon* p) { return TRUE; }

void PillerCannon_Mode6(PillerCannon* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[12]);
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->elfx)) {
    Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[11]);
    p->elfx = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

bool32 FUN_08068eb0(PillerCannon* p) { return TRUE; }

void PillerCannon_Mode7(PillerCannon* p) {}

bool32 FUN_08068eb8(PillerCannon* p) { return TRUE; }

static const HitboxDef sPillerCannonHitboxDefs[14] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           hardness : 0x01,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(28), PIXEL(28)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(26), PIXEL(26)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : 0x01,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(28), PIXEL(28)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-19), PIXEL(0), PIXEL(18), PIXEL(20)},
           },
    [4] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : 0x01,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(-19), PIXEL(0), PIXEL(18), PIXEL(20)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-15), PIXEL(0), PIXEL(33), PIXEL(20)},
           },
    [6] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : 0x01,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(-15), PIXEL(0), PIXEL(33), PIXEL(20)},
           },
    [7] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-7), PIXEL(0), PIXEL(36), PIXEL(20)},
           },
    [8] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : 0x01,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(-7), PIXEL(0), PIXEL(36), PIXEL(20)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(20)},
           },
    [10] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : 0x01,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(20)},
           },
    [11] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-12), PIXEL(0), PIXEL(29), PIXEL(32)},
           },
    [12] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : 0x01,
           remaining : 1,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(-12), PIXEL(0), PIXEL(29), PIXEL(32)},
           },
    [13] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           remaining : 0,
           range : {PIXEL(-20), PIXEL(0), PIXEL(13), PIXEL(16)},
           },
};  // 0x0836609C

static const Coords32 sPillerCannonElementCoord = {-PIXEL(11), PIXEL(0)};

static const MotionID sPillerCannonMotions[7] = {
    MOTION(OM008_PILLAR_CANNON, 1),
    MOTION(OM008_PILLAR_CANNON, 2),
    MOTION(OM008_PILLAR_CANNON, 3),
    MOTION(OM008_PILLAR_CANNON, 4),
    MOTION(OM008_PILLAR_CANNON, 3),
    MOTION(OM008_PILLAR_CANNON, 2),
    MOTION(OM008_PILLAR_CANNON, 1),
};  // 0x083661F4

static const s32 sPillerCannonHitboxIdx[7] = {
    3,
    5,
    7,
    9,
    7,
    5,
    3,
};

// 凍っている間, エフェクトが消えたら当たり判定を戻してモード 1 へ
void PillerCannon_Mode8(PillerCannon* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[12]);
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->elfx)) {
    Hitbox_SetDefs(&p->body, &sPillerCannonHitboxDefs[11]);
    p->elfx = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

// 属性攻撃を受けたらエフェクトを付け, 付かなかった炎の攻撃なら 100 フレーム止まる
bool32 PillerCannon_ApplyElementHit(PillerCannon* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    // 向きで分けているが, どちらも同じ座標を渡している
    if (!(p->flags & X_FLIP)) {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sPillerCannonElementCoord);
    } else {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sPillerCannonElementCoord);
    }
    if (p->elfx == NULL && (p->body).hitElement == ELEMENT_FLAME && p->stopTimer == 0) p->stopTimer = 100;
  }
  return TRUE;
}

// 当たった位置を d に覚え, 開いているときにリコイルロッドで突かれたら倒される
void PillerCannon_OnHit(HitboxBody* body, Coords32* c1, Coords32* _) {
  const HitboxDef* def = (body->opponent)->hitDef;
  PillerCannon* p;
  *VELOCITY((PillerCannon*)body->owner) = *c1;
  if ((def->attr.hurtMask & (0xFF | (ATKFLAG_ENCHANTABLE << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16))) {
    p = (PillerCannon*)body->owner;
    if (p->opened) SET_ENEMY_ROUTINE(p, ENTITY_DIE);
  }
}
