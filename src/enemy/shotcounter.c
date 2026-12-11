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
#include "vfx/enemy_debris.h"
#include "world.h"

typedef struct Shotcounter {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 initX;          // 0xB4
  s32 travel;         // 0xB8, Mode1 で進んだ x の距離, PIXEL(84) を越えると減速し PIXEL(96) で止まる
  u8 xflip;           // 0xBC, 向き (X_FLIP を立てるか)
  u8 unk_bd;          // 0xBD
  u8 hitSide;         // 0xBE, シールドブーメランなどで倒されたときの攻撃の来た側, 0xFF: 右, 0xFE: 左
  u8 elementHit;      // 0xBF, 受けた属性 (1: 電撃, 2: 氷), 0 なら受けていない
  Entity* elfx;       // 0xC0, 属性攻撃を受けたときのエフェクト
} Shotcounter;
static_assert(sizeof(Shotcounter) == sizeof(Enemy));

typedef bool32 (*ShotcounterBoolFunc)(Shotcounter*);
typedef void (*ShotcounterFunc)(Shotcounter*);

struct ShotcounterBullet* CreateShotcounterBullet(Coords32* c, Coords32* d, bool8 xflip, u8 collides);
EnemyDebris* CreateShotcounterDebrisBody(Coords32* c, u8 n);
Entity* CreateShotcounterDebrisParts(Coords32* c, u8 kind, MotionID m, u32 val);

bool8 Shotcounter_ApplyElementHit(Shotcounter* p);

static const HitboxDef sShotcounterHitboxDefs[];

static void Shotcounter_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

static void Shotcounter_Init(Shotcounter* p);
static void Shotcounter_Update(Shotcounter* p);
static void Shotcounter_Die(Shotcounter* p);

const EnemyRoutine gShotcounterRoutine = {
    [ENTITY_INIT] = (EnemyFunc)Shotcounter_Init,
    [ENTITY_UPDATE] = (EnemyFunc)Shotcounter_Update,
    [ENTITY_DIE] = (EnemyFunc)Shotcounter_Die,
    [ENTITY_DISAPPEAR] = (EnemyFunc)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

// Unused
static Entity* CreateShotcounter(Coords32* c, u8 r1) {
  Shotcounter* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_SHOTCOUNTER);
    p->pos = *c;
    p->work[0] = r1;
  }
  return (void*)p;
}

// 改造カードで HP を決めて当たり判定を付け, work[0] で向きを決めて Mode1 から始める
static void Shotcounter_Init(Shotcounter* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (FLAG(gSystemSaveData.flags, MOD_104) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sShotcounterHitboxDefs, 12, NULL);
  } else {
    INIT_BODY(p, sShotcounterHitboxDefs, 8, NULL);
  }
  HitboxBody_SetOnHit(Shotcounter_OnHit, &p->body);
  p->initX = p->pos.x;
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  if (p->work[0] == 0) {
    p->xflip = 0;
  } else {
    p->xflip = 1;
  }
  p->elfx = NULL;
  p->unk_bd = 0;
  p->travel = 0;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 0));
    UpdateSpriteAnimation(p);
    if (p->xflip == 0) {
      SET_FACING(p, FALSE);
      VELOCITY(p)->x = 0;
      UNK_COORD(p)->x = -PIXEL(1);
    } else {
      SET_FACING(p, TRUE);
      VELOCITY(p)->x = 0;
      UNK_COORD(p)->x = PIXEL(1);
    }
    VELOCITY(p)->y = 0;
  }
  p->elementHit = 0;
  p->hitSide = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  Shotcounter_Update(p);
}

static bool32 true_080665e0(Shotcounter* _);
static bool32 true_080665e8(Shotcounter* _);
bool32 true_080667b8(Shotcounter* p);
bool32 true_08066978(Shotcounter* p);
bool32 true_08066ad0(Shotcounter* p);
bool32 true_08066ad8(Shotcounter* p);
bool32 true_08066b30(Shotcounter* p);
bool32 true_08066b38(Shotcounter* p);
bool32 true_08066bdc(Shotcounter* p);

static void Shotcounter_Mode0(Shotcounter* _);
void Shotcounter_Mode1(Shotcounter* p);
void Shotcounter_Mode2(Shotcounter* p);
void Shotcounter_Mode3(Shotcounter* p);
void Shotcounter_Mode4(Shotcounter* p);
void Shotcounter_Mode5(Shotcounter* p);
void Shotcounter_Mode6(Shotcounter* p);
void Shotcounter_Mode7(Shotcounter* p);
void Shotcounter_Mode8(Shotcounter* p);

static void Shotcounter_Update(Shotcounter* p) {
  static const ShotcounterBoolFunc sShotcounterUpdates1[9] = {
      true_080665e0,
      true_080665e8,
      true_080667b8,
      true_08066978,
      true_08066ad0,
      true_08066ad8,
      true_08066b30,
      true_08066b38,
      true_08066bdc,
  };

  static const ShotcounterFunc sShotcounterUpdates2[9] = {
      Shotcounter_Mode0,
      Shotcounter_Mode1,
      Shotcounter_Mode2,
      Shotcounter_Mode3,
      Shotcounter_Mode4,
      Shotcounter_Mode5,
      Shotcounter_Mode6,
      Shotcounter_Mode7,
      Shotcounter_Mode8,
  };

  if (((p->body).status & BODY_STATUS_DEAD) && (p->mode[1] != 8 || IsFrozen(p))) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Shotcounter_Die(p);
    return;
  }
  (sShotcounterUpdates1[p->mode[1]])(p);
  Shotcounter_ApplyElementHit(p);
  if (p->mode[1] == 8 || p->mode[1] == 5 || p->mode[1] == 7 || !IsFrozen(p)) {
    (sShotcounterUpdates2[p->mode[1]])(p);
  }
}

// メットール化で消え, 斬られたら破片を飛ばして落ち, 地形に当たるか 68 フレームで爆発する, そうでなければその場で爆発する, どちらもアイテム, スコア, ディスクの判定をする
static void Shotcounter_Die(Shotcounter* p) {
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
      SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 6));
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
      SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 6));
      UpdateSpriteAnimation(p);
      p->work[3] = 0;
      VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateShotcounterDebrisBody(&c, p->xflip);
      if (p->xflip == 0) {
        c.x -= PIXEL(8);
        c.y += PIXEL(8);
      } else {
        c.x += PIXEL(8);
        c.y += PIXEL(8);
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
      p->work[2] = 68;
      p->mode[2]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 16;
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
          CreateShotcounterDebrisParts(&c2, p->xflip, MOTION(OM004_SHOTCOUNTER, 9), n);
          CreateShotcounterDebrisParts(&c2, p->xflip, MOTION(OM004_SHOTCOUNTER, 10), n);
          CreateShotcounterDebrisParts(&c2, p->xflip, MOTION(OM004_SHOTCOUNTER, 11), n);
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
        CreateShotcounterDebrisParts(&c2, p->xflip, MOTION(OM004_SHOTCOUNTER, 9), n);
        CreateShotcounterDebrisParts(&c2, p->xflip, MOTION(OM004_SHOTCOUNTER, 10), n);
        CreateShotcounterDebrisParts(&c2, p->xflip, MOTION(OM004_SHOTCOUNTER, 11), n);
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
        CreateShotcounterDebrisParts(&c2, p->xflip, MOTION(OM004_SHOTCOUNTER, 9), n);
        CreateShotcounterDebrisParts(&c2, p->xflip, MOTION(OM004_SHOTCOUNTER, 10), n);
        CreateShotcounterDebrisParts(&c2, p->xflip, MOTION(OM004_SHOTCOUNTER, 11), n);
      }
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
  }
}

static bool32 true_080665e0(Shotcounter* _) { return TRUE; }

static void Shotcounter_Mode0(Shotcounter* _) { return; }

static bool32 true_080665e8(Shotcounter* _) { return TRUE; }

static const HitboxDef sShotcounterHitboxDefs[12] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           remaining : 4,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(26), PIXEL(26)},
           },
    [1] = {
           kind : HITBOX_GUARD,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           hardness : METAL,
           remaining : 3,
           range : {-PIXEL(12), PIXEL(0), PIXEL(8), PIXEL(30)},
           },
    [2] = {
           kind : HITBOX_GUARD,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           hardness : METAL,
           remaining : 2,
           layer : {noDamage : 0xFFFFFFFF},
           range : {-PIXEL(6), PIXEL(12), PIXEL(12), PIXEL(8)},
           },
    [3] = {
           kind : HITBOX_GUARD,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           hardness : METAL,
           remaining : 1,
           layer : {noDamage : 0xFFFFFFFF},
           range : {-PIXEL(6), -PIXEL(12), PIXEL(12), PIXEL(8)},
           },
    [4] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(14), PIXEL(0), PIXEL(8), PIXEL(22)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(26)},
           },
    [6] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), PIXEL(0), PIXEL(12), PIXEL(26)},
           },
    [7] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 2,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(26), PIXEL(26)},
           },
    [8] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 1,
           range : {-PIXEL(10), PIXEL(0), PIXEL(8), PIXEL(18)},
           },
    [9] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(14), PIXEL(0), PIXEL(8), PIXEL(22)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_NEUTRAL,
           damage : 2,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(26), PIXEL(26)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_NEUTRAL,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(26), PIXEL(26)},
           },
};  // 0x08365D64

static const Coords32 sShotcounterElementCoord = {0, 0};

// 向いている方へ加速しながら進み, PIXEL(84) 進んだら減速して PIXEL(96) で Mode2 に移る, 壁に当たったら押し戻される
void Shotcounter_Mode1(Shotcounter* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->xflip == 0) {
        SET_FACING(p, FALSE);
        VELOCITY(p)->x = 0;
        UNK_COORD(p)->x = -PIXEL(1);
      } else {
        SET_FACING(p, TRUE);
        VELOCITY(p)->x = 0;
        UNK_COORD(p)->x = PIXEL(1);
      }
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (UNK_COORD(p)->x < 0) {
        SET_FACING(p, FALSE);
        p->xflip = 0;
      } else {
        SET_FACING(p, TRUE);
        p->xflip = 1;
      }
      SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 0));
      p->unk_bd = 0;
      Hitbox_SetDefs(&p->body, &sShotcounterHitboxDefs[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      s32 n;
      p->pos.x += VELOCITY(p)->x;
      p->travel += abs(VELOCITY(p)->x);
      UpdateSpriteAnimation(p);
      if (p->travel > PIXEL(84)) {
        VELOCITY(p)->x += Q8_MUL_FLOOR((UNK_COORD(p)->x >> 2) - VELOCITY(p)->x, Q8(0.125));
      } else {
        VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.063));
      }
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(16), p->pos.y + PIXEL(16));
        if (n == 0) n = Collision_PushOutLeft(p->pos.x + PIXEL(16), p->pos.y - PIXEL(16));
      } else {
        n = Collision_PushOutRight(p->pos.x - PIXEL(16), p->pos.y + PIXEL(16));
        if (n == 0) n = Collision_PushOutRight(p->pos.x - PIXEL(16), p->pos.y - PIXEL(16));
      }
      if (n != 0) p->pos.x += n;
      if (p->travel >= PIXEL(96)) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_080667b8(Shotcounter* _) { return TRUE; }

// 殻を開いて向いている方へ弾を 1 発撃ち, 閉じてから Mode3 で振り返る
void Shotcounter_Mode2(Shotcounter* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 1));
      PlaySound(SE_UNK_103);
      p->unk_bd = 1;
      Hitbox_SetDefs(&p->body, &sShotcounterHitboxDefs[7]);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (++p->work[2] == 2) {
        p->unk_bd = 1;
        Hitbox_SetDefs(&p->body, &sShotcounterHitboxDefs[7]);
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 12;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) || (p->work[2] != 0 && --p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 2));
      p->work[2] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        Coords32 c, d;
        c.y = p->pos.y;
        d.y = 0;
        if (p->xflip == 0) {
          c.x = p->pos.x - PIXEL(14);
          d.x = -PIXEL(2.5);
        } else {
          c.x = p->pos.x + PIXEL(14);
          d.x = PIXEL(2.5);
        }
        CreateShotcounterBullet(&c, &d, p->xflip, 0);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        PlaySound(SE_ENEMY_SHOT);
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 5: {
      p->work[2] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) || (p->work[2] != 0 && --p->work[2] == 0)) p->mode[2]++;
      break;
    }
    case 7: {
      SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 3));
      PlaySound(SE_UNK_103);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->unk_bd = 1;
        Hitbox_SetDefs(&p->body, &sShotcounterHitboxDefs[0]);
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 true_08066978(Shotcounter* _) { return TRUE; }

// 止まって振り返りのアニメを流し, 途中で向きを変えて Mode1 に戻る
void Shotcounter_Mode3(Shotcounter* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 4));
      if (p->xflip == 0) {
        SET_FACING(p, FALSE);
        VELOCITY(p)->x = 0;
      } else {
        SET_FACING(p, TRUE);
        VELOCITY(p)->x = 0;
      }
      VELOCITY(p)->y = 0;
      p->travel = 0;
      Hitbox_SetDefs(&p->body, &sShotcounterHitboxDefs[5]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM004_SHOTCOUNTER, 5));
      p->xflip ^= 1;
      if (p->xflip == 0) {
        SET_FACING(p, FALSE);
        VELOCITY(p)->x = 0;
      } else {
        SET_FACING(p, TRUE);
        VELOCITY(p)->x = 0;
      }
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_08066ad0(Shotcounter* _) { return TRUE; }

void Shotcounter_Mode4(Shotcounter* _) {}

bool32 true_08066ad8(Shotcounter* _) { return TRUE; }

// 電撃でしびれている間, エフェクトが消えたら Mode1 に戻る
void Shotcounter_Mode5(Shotcounter* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sShotcounterHitboxDefs[8]);
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->elementHit = 0;
    p->elfx = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
    Hitbox_SetDefs(&p->body, &sShotcounterHitboxDefs[7]);
    p->mode[2] = 1;
  }
}

bool32 true_08066b30(Shotcounter* _) { return TRUE; }

void Shotcounter_Mode6(Shotcounter* _) {}

bool32 true_08066b38(Shotcounter* _) { return TRUE; }

// 凍っている間は床まで落ちて止まり, エフェクトが消えたら Mode1 に戻る
void Shotcounter_Mode7(Shotcounter* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sShotcounterHitboxDefs[8]);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y + VELOCITY(p)->y + PIXEL(16))) {
        VELOCITY(p)->y = 0;
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(16);
      } else {
        p->pos.y += VELOCITY(p)->y;
      }
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    p->elementHit = 0;
    p->elfx = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
    Hitbox_SetDefs(&p->body, &sShotcounterHitboxDefs[7]);
    p->mode[2] = 1;
  }
}

bool32 true_08066bdc(Shotcounter* _) { return TRUE; }

// リコイルロッドで飛ばされて減速しながら飛び, 壁に当たるか体力が残っていなければ倒れる, 飛び終わったら受けた属性に応じたモードへ移る
void Shotcounter_Mode8(Shotcounter* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sShotcounterHitboxDefs[10]);
      p->mode[3] = (pZero2->flags & X_FLIP) != 0;
      p->work[2] = 26;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      TileAttr attr;
      attr = Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x + PIXEL(16), p->pos.y + VELOCITY(p)->y + PIXEL(16));
      if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        return;
      }
      attr = Collision_GetAttrAt(p->pos.x - VELOCITY(p)->x - PIXEL(16), p->pos.y + VELOCITY(p)->y + PIXEL(16));
      if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        return;
      }
      attr = Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x + PIXEL(16), p->pos.y + VELOCITY(p)->y - PIXEL(16));
      if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        return;
      }
      attr = Collision_GetAttrAt(p->pos.x - VELOCITY(p)->x - PIXEL(16), p->pos.y + VELOCITY(p)->y - PIXEL(16));
      if (attr != 0 && !(attr & TATTR_SOFT_PLATFORM)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        return;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.06));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.06));
      if (Element_IsEffectDone(p->elfx)) {
        p->elementHit = 0;
        p->elfx = NULL;
      }
      if (--p->work[2] == 0) {
        p->travel = 0;
        if (p->elfx != NULL) {
          if (p->elementHit == 1) {
            if ((p->body).hp <= 1) {
              SET_ENEMY_ROUTINE(p, ENTITY_DIE);
            } else {
              p->mode[1] = 5, p->mode[2] = 0;
            }
          } else if (p->elementHit == 2) {
            if ((p->body).hp <= 1) {
              SET_ENEMY_ROUTINE(p, ENTITY_DIE);
            } else {
              p->mode[1] = 7, p->mode[2] = 0;
            }
          } else {
            if ((p->body).hp <= 1) {
              SET_ENEMY_ROUTINE(p, ENTITY_DIE);
            } else {
              p->mode[1] = 1, p->mode[2] = 0;
            }
          }
        } else {
          if ((p->body).hp <= 1) {
            SET_ENEMY_ROUTINE(p, ENTITY_DIE);
          } else {
            p->mode[1] = 1, p->mode[2] = 0;
          }
        }
      }
      break;
    }
  }
}

// 属性攻撃を受けたらエフェクトを付け, 電撃なら Mode5, 氷なら Mode7 に移る, リコイルロッドで飛ばされている間 (Mode8) は属性だけ覚える
bool8 Shotcounter_ApplyElementHit(Shotcounter* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sShotcounterElementCoord);
    if (p->mode[1] != 8) {
      if (p->elfx != NULL) {
        if ((p->body).hitElement == ELEMENT_THUNDER) {
          p->elementHit = 1;
          p->mode[1] = 5, p->mode[2] = 0;
        } else if ((p->body).hitElement == ELEMENT_ICE) {
          p->elementHit = 2;
          p->mode[1] = 7, p->mode[2] = 0;
        }
      }
    } else if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        p->elementHit = 1;
      } else if ((p->body).hitElement == ELEMENT_ICE) {
        p->elementHit = 2;
      }
    }
  }
  return TRUE;
}

// シールドブーメランなどで倒されたら吹き飛ぶ向きを決め, リコイルロッドで突かれたら (凍っていなければ HP を 1 残して) ゼロから離れる向きに吹き飛ぶ (Mode8)
static void Shotcounter_OnHit(HitboxBody* body, Coords32* c1, Coords32* _) {
  const HitboxDef* def = (body->opponent)->hitDef;
  Shotcounter* p;
  if ((def->attr.atk.type == ATK_SHIELD_BOOMERANG) || (def->attr.atk.type == ATK_UNK14) || (def->attr.atk.type == ATK_UNK15)) {
    p = (Shotcounter*)body->owner;
    if ((p->body).status & BODY_STATUS_DEAD) {
      if (p->pos.x < c1->x) {
        p->hitSide = 0xFF;
      } else {
        p->hitSide = 0xFE;
      }
    }
  }
  // type == ATK_ROD かつ flags に ATKFLAG_ENCHANTABLE (ゼロのリコイルロッド) を 1 ワードで見る
  if ((def->attr.hurtMask & (0xFF | (ATKFLAG_ENCHANTABLE << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16))) {
    p = (Shotcounter*)body->owner;
    if (p->mode[1] != 8) {
      s32 dx, dy, y, len;
      if (((p->body).status & BODY_STATUS_DEAD) && !IsFrozen((Entity*)p)) (p->body).hp = 1;
      UNK_COORD(p)->x = dx = p->pos.x - pZero2->pos.x;
      y = p->pos.y + PIXEL(16);
      UNK_COORD(p)->y = dy = y - pZero2->pos.y;
      len = Sqrt((dx >> 2) * (dx >> 2) + (dy >> 2) * (dy >> 2)) * 4;
      if (len != 0) {
        UNK_COORD(p)->x = (UNK_COORD(p)->x * PIXEL(1)) / len;
        UNK_COORD(p)->y = (UNK_COORD(p)->y * PIXEL(1)) / len;
      } else {
        if (pZero2->pos.x > p->pos.x) {
          UNK_COORD(p)->x = -PIXEL(1);
        } else {
          UNK_COORD(p)->x = PIXEL(1);
        }
        UNK_COORD(p)->y = len;
      }
      VELOCITY(p)->x = Q8_MUL_FLOOR(UNK_COORD(p)->x, PIXEL(7));
      VELOCITY(p)->y = Q8_MUL_FLOOR(UNK_COORD(p)->y, PIXEL(7));
      p->mode[1] = 8, p->mode[2] = 0;
    }
  }
}
