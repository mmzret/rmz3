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
#include "vfx/bubble.h"
#include "world.h"

typedef struct {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 initX;          // 0xB4, 置かれた x
  bool8 inAir;        // 0xB8, 海面より上に出て落ちているか
  u8 dir;             // 0xB9, 泳いでいく向き (EnemyPAqua_GetZeroDir の 8 方向)
  u8 attackWait;      // 0xBA, 次に攻撃を選べるまでの残り
  u8 hitSide;         // 0xBB, 倒されたときに投げたシールドブーメランが当たった側, 0xFF: 右, 0xFE: 左
  Entity* elfx;       // 0xBC, 属性攻撃を受けたときのエフェクト
  s32 initY;          // 0xC0, 置かれた y
} EnemyPAqua;
static_assert(sizeof(EnemyPAqua) == sizeof(Enemy));

typedef bool32 (*EnemyPAquaBoolFunc)(EnemyPAqua*);
typedef void (*EnemyPAquaFunc)(EnemyPAqua*);

static const HitboxDef sPantheonAquaHitboxDefs[];
static const Coords32 sPantheonAquaElementCoord;
static void EnemyPAqua_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static u8 sPantheonAqua_080ff00c[80] = {
    0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xB5, 0x00, 0x00, 0x00, 0x4B, 0xFF, 0xFF, 0xFF, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xB5, 0x00, 0x00, 0x00, 0xB5, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x4B, 0xFF, 0xFF, 0xFF, 0xB5, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x4B, 0xFF, 0xFF, 0xFF, 0x4B, 0xFF, 0xFF, 0xFF,
};

Entity* CreatePAquaVFXBubbleSpray(Coords32* c, Coords32* d, u8 n);
u32 EnemyPAqua_StayUnderSea(EnemyPAqua* p);
Entity* CreatePAquaHarpoon(Coords32* c1, Coords32* c2, u8 n);
Entity* CreatePAquaVFXBubble3(Coords32* c, u8 n);
Entity* CreatePAquaVFXBubble4(Coords32* c, u8 n, u8 xflip);
Entity* CreatePAquaVFXBody(Coords32* c, u8 n);
Entity* CreatePAquaVFXDebris(Coords32* c, bool8 isRight, MotionID m, u32 speedIdx);
Entity* CreatePAquaVFXBubblePop(Coords32* c, u8 n);
void EnemyPAqua_SprayBubbles(EnemyPAqua* p, u32 _);
u32 EnemyPAqua_GetZeroDir(EnemyPAqua* p);
u32 EnemyPAqua_PickAttack(EnemyPAqua* p);

void EnemyPAqua_Init(EnemyPAqua* p);
void EnemyPAqua_Update(EnemyPAqua* p);
void EnemyPAqua_Die(EnemyPAqua* p);

const EnemyRoutine gPantheonAquaRoutine = {
    [ENTITY_INIT] = (void*)EnemyPAqua_Init,
    [ENTITY_UPDATE] = (void*)EnemyPAqua_Update,
    [ENTITY_DIE] = (void*)EnemyPAqua_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

EnemyPAqua* CreateEnemyPAqua(Coords32* c, u8 kind) {
  EnemyPAqua* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA);
    p->pos = *c;
    p->work[0] = kind;
  }
  return p;
}

static const EnemyPAquaBoolFunc sPantheonAquaUpdates1[8];
static const EnemyPAquaFunc sPantheonAquaUpdates2[8];
s32 true_08073368(EnemyPAqua* p);
bool32 EnemyPAqua_ApplyElementHit(EnemyPAqua* p);
void EnemyPAqua_Die(EnemyPAqua* p);

// 改造カードで HP を増やし, 海面より上に置かれていたら消え, そうでなければ向きを決めて最初の更新をする
void EnemyPAqua_Init(EnemyPAqua* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (FLAG(gSystemSaveData.flags, MOD_P_AQUA) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sPantheonAquaHitboxDefs, 16, NULL);
  } else {
    INIT_BODY(p, sPantheonAquaHitboxDefs, 12, NULL);
  }
  if (gWorld.sea > p->pos.y) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
  } else {
    SET_FACING(p, TRUE);
  }
  HitboxBody_SetOnHit(EnemyPAqua_OnHit, &p->body);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  UNK_COORD(p)->x = UNK_COORD(p)->y = 0;
  p->elfx = NULL;
  p->dir = 0;
  p->attackWait = 0;
  p->inAir = FALSE;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  p->initX = p->pos.x;
  p->initY = p->pos.y;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 0));
    UpdateSpriteAnimation(p);
  }
  p->hitSide = 0;
  EnemyPAqua_Update(p);
}

// 倒されたら Die へ, 置かれた所から離れすぎたら戻らせ, 海面より上に出ていたら落とし, そうでなければモードに応じた処理を呼ぶ
void EnemyPAqua_Update(EnemyPAqua* p) {
  s32 sea;
  if (((p->body).status & BODY_STATUS_DEAD) || !true_08073368(p)) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    EnemyPAqua_Die(p);
    return;
  }
  if ((((p->pos.x - p->initX > 0) ? p->pos.x - p->initX : p->initX - p->pos.x) > PIXEL(148)) && p->mode[1] != 3) p->mode[1] = 3, p->mode[2] = 0;
  (sPantheonAquaUpdates1[p->mode[1]])(p);
  EnemyPAqua_ApplyElementHit(p);
  if (p->mode[1] != 4 && p->mode[1] != 6 && IsFrozen(p)) return;
  sea = gWorld.sea;
  if (sea > p->pos.y - PIXEL(30)) {
    if (p->inAir == FALSE) {
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 0));
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y = 0;
    }
    p->inAir = TRUE;
    VELOCITY(p)->y += 32;
    if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
    p->pos.y += VELOCITY(p)->y;
  } else {
    if (p->inAir == TRUE) p->mode[1] = 0, p->mode[2] = 0;
    p->inAir = FALSE;
    (sPantheonAquaUpdates2[p->mode[1]])(p);
  }
}

// 倒されたら泡を出しながら沈み, 底か時間切れで爆発して消える
void EnemyPAqua_Die(EnemyPAqua* p) {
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
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 8));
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
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      break;
    }
    case 2: {
      VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y;
      if (!(p->flags & X_FLIP)) {
        c.y += PIXEL(8);
      } else {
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
      p->work[2] = 1;
      p->mode[2]++;
      break;
    }
    case 3: {
      c = p->pos;
      c.y -= RANDOM(gRng) & 0x7FF;
      c.x -= PIXEL(4);
      c.x += RANDOM(gRng) & 0x7FF;
      CreatePAquaVFXBubblePop(&c, 0);
      CreatePAquaVFXBubblePop(&c, 1);
      CreatePAquaVFXBubblePop(&c, 1);
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.016));
      p->pos.x += VELOCITY(p)->x;
      if (p->work[2] != 0 && --p->work[2] != 0 && Collision_GetAttrAt(p->pos.x, p->pos.y) == 0) return;
      CreatePAquaVFXBody(&p->pos, (p->flags >> 4) & 1);
      EnableSpriteAnimation_Affine(p);
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 9));
      (p->spr).mag.x = 0x100;
      (p->spr).mag.y = 0x100;
      p->mode[3] = 0;
      p->angle = 0;
      UpdateSpriteAnimation(p);
      p->work[2] = 68;
      p->mode[2]++;
      break;
    }
    case 4: {
      p->work[3]++;
      UpdateSpriteAnimation(p);
      if (p->work[2] % 3 == 0) p->angle = --p->mode[3];
      if (p->work[3] % 10 == 0) {
        c = p->pos;
        c.y -= RANDOM(gRng) & 0x7FF;
        c.x -= PIXEL(4);
        c.x += RANDOM(gRng) & 0x7FF;
        CreatePAquaVFXBubblePop(&c, 0);
        CreatePAquaVFXBubblePop(&c, 1);
        CreatePAquaVFXBubblePop(&c, 1);
      }
      VELOCITY(p)->y += 4;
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
          CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 16), n);
          CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 17), n);
          CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 18), n);
          CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 19), n);
          CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 20), n);
          CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 21), n);
        }
        PlaySound(SE_UNK_31);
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
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 16), n);
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 17), n);
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 18), n);
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 19), n);
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 20), n);
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 21), n);
      }
      PlaySound(SE_UNK_31);
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
    case 11: {
      VELOCITY(p)->y = 0;
      p->work[2] = 50;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 12: {
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      VELOCITY(p)->y += 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->work[2] % 10 == 0) {
        c = p->pos;
        c.y -= RANDOM(gRng) & 0x7FF;
        c.x -= PIXEL(4);
        c.x += RANDOM(gRng) & 0x7FF;
        CreatePAquaVFXBubblePop(&c, 0);
        CreatePAquaVFXBubblePop(&c, 1);
        CreatePAquaVFXBubblePop(&c, 1);
      }
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      return;
    }
    case 13: {
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      PlaySound(SE_UNK_31);
      TryDropItem(4, &p->pos);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 16), n);
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 17), n);
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 18), n);
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 19), n);
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 20), n);
        CreatePAquaVFXDebris(&c2, (p->flags >> 4) & 1, MOTION(OM039_PANTHEON_AQUA, 21), n);
      }
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

bool32 nop_080726a8(EnemyPAqua* p) { return TRUE; }

// ゼロの方を向いて漂い, ゼロと高さが近ければ攻撃を選び, しばらくしたら Mode1 で泳ぎ出す
void EnemyPAqua_Mode0(EnemyPAqua* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 0));
      p->work[3] = 0;
      Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      u32 n;
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.043));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.043));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      EnemyPAqua_StayUnderSea(p);
      if (p->pos.x > pZero2->pos.x) {
        SET_FACING(p, FALSE);
      } else {
        SET_FACING(p, TRUE);
      }
      if (p->work[3]++ % 28 == 0) EnemyPAqua_SprayBubbles(p, 0);
      UpdateSpriteAnimation(p);
      if (p->attackWait == 0) {
        n = EnemyPAqua_PickAttack(p);
      } else {
        p->attackWait--;
        n = 0;
      }
      if (n == 2) {
        p->mode[1] = 2, p->mode[2] = 0;
      } else if (n == 1) {
        p->dir = EnemyPAqua_GetZeroDir(p);
        p->mode[1] = 1, p->mode[2] = 0;
      } else if (p->work[2] != 0) {
        p->work[2]--;
      }
      if (p->work[2] == 0) {
        p->dir = EnemyPAqua_GetZeroDir(p);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 true_08072800(EnemyPAqua* p) { return TRUE; }

// ゼロの方へ泳ぎ, 攻撃を選んだら Mode2, しばらくしたら Mode0 に戻る
void EnemyPAqua_Mode1(EnemyPAqua* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 v;
      s32 len, y;
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 1));
      p->work[2] = 64;
      p->work[3] = 0;
      Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[0]);
      v.x = pZero2->pos.x - p->pos.x;
      y = p->pos.y - PIXEL(6);
      v.y = pZero2->pos.y - y;
      if (v.x != 0 || v.y != 0) {
        len = Sqrt((v.x >> 2) * (v.x >> 2) + (v.y >> 2) * (v.y >> 2)) << 2;
        v.x = (v.x << 8) / len;
        v.y = (v.y << 8) / len;
      } else {
        v.x = PIXEL(1);
      }
      UNK_COORD(p)->x = Q8_MUL_FLOOR(v.x, PIXEL(0.75));
      UNK_COORD(p)->y = Q8_MUL_FLOOR(v.y, PIXEL(0.75));
      if (p->pos.x > pZero2->pos.x) {
        SET_FACING(p, FALSE);
      } else {
        SET_FACING(p, TRUE);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.125));
      VELOCITY(p)->y += Q8_MUL_FLOOR(UNK_COORD(p)->y - VELOCITY(p)->y, Q8(0.125));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      EnemyPAqua_StayUnderSea(p);
      if (p->work[3]++ % 12 == 0) EnemyPAqua_SprayBubbles(p, 0);
      UpdateSpriteAnimation(p);
      if ((p->attackWait == 0 || --p->attackWait == 0) && EnemyPAqua_PickAttack(p) == 2) {
        if (p->pos.x > pZero2->pos.x) {
          SET_FACING(p, FALSE);
        } else {
          SET_FACING(p, TRUE);
        }
        p->mode[1] = 2, p->mode[2] = 0;
      } else if (p->work[2] != 0) {
        p->work[2]--;
      }
      if (p->work[2] == 0) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_080729e8(EnemyPAqua* p) { return TRUE; }

// 泡を吹きながら溜めて弾を撃ち, 泡を散らしてから Mode1 に戻る
void EnemyPAqua_Mode2(EnemyPAqua* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 2));
      Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[0]);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (++p->work[2] % 4 == 0) {
        Coords32 c2;
        if (!(p->flags & X_FLIP)) {
          c2.x = -PIXEL(16);
        } else {
          c2.x = PIXEL(16);
        }
        // FAKEMATCH(staged-store)
        c2.x = p->pos.x + c2.x;
        c2.y = p->pos.y - PIXEL(16);
        c2.x += PIXEL((RANDOM(gRng) & 7) - 3);
        c2.y += PIXEL((RANDOM(gRng) & 7) - 3);
        CreatePAquaVFXBubble3(&c2, RANDOM(gRng) & 1);
      }
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.043));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.043));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      EnemyPAqua_StayUnderSea(p);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 3));
      p->work[2] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.043));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.043));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      EnemyPAqua_StayUnderSea(p);
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.043));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.043));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      EnemyPAqua_StayUnderSea(p);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 5));
      Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[2]);
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.043));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.043));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      EnemyPAqua_StayUnderSea(p);
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 8: {
      s32 i;
      if (!(p->flags & X_FLIP)) {
        c.x = -PIXEL(30);
      } else {
        c.x = PIXEL(30);
      }
      c.y = -PIXEL(29);
      c.x = p->pos.x + c.x;
      c.y = p->pos.y + c.y;
      EnemyPAqua_StayUnderSea(p);
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 6));
      CreatePAquaHarpoon(&c, &c, (p->flags >> 4) & 1);
      PlaySound(SE_UNK_63);
      for (i = 0; i < 8; i++) {
        if ((i & 3) == 0) {
          if (!(p->flags & X_FLIP)) {
            // FAKEMATCH(plus-minus-n)
            c.x = p->pos.x - PIXEL(48);
            c.x += PIXEL(RANDOM(gRng) % 12 + i);
          } else {
            // FAKEMATCH(plus-minus-n)
            c.x = p->pos.x + PIXEL(48);
            c.x -= PIXEL(RANDOM(gRng) % 12 + i);
          }
          // FAKEMATCH(staged-store)
          c.y = p->pos.y - PIXEL(29);
          c.y += PIXEL((RANDOM(gRng) & 3) - 1);
          CreatePAquaVFXBubble4(&c, i & 1, (p->flags & X_FLIP) != 0);
        }
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.043));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.043));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      EnemyPAqua_StayUnderSea(p);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 7));
      Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[0]);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.043));
      VELOCITY(p)->y += Q8_MUL_FLOOR(-VELOCITY(p)->y, Q8(0.043));
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      EnemyPAqua_StayUnderSea(p);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && (p->work[2] == 0 || --p->work[2] == 0)) {
        if (p->pos.x > pZero2->pos.x) {
          SET_FACING(p, FALSE);
        } else {
          SET_FACING(p, TRUE);
        }
        p->dir = EnemyPAqua_GetZeroDir(p);
        p->attackWait = 30;
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 true_08072e40(EnemyPAqua* p) { return TRUE; }

// 置かれた所へ泳いで戻り, 近づいたら Mode1 に移る
void EnemyPAqua_Mode3(EnemyPAqua* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx, dy, len;
      VELOCITY(p)->x = dx = p->initX - p->pos.x;
      VELOCITY(p)->y = dy = p->initY - p->pos.y;
      len = Sqrt((dx >> 2) * (dx >> 2) + (dy >> 2) * (dy >> 2)) << 2;
      if (len != 0) {
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
      }
      UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(0.5));
      UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, PIXEL(0.5));
      if (p->pos.x > p->initX) {
        SET_FACING(p, FALSE);
      } else {
        SET_FACING(p, TRUE);
      }
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 1));
      p->work[2] = 240;
      p->work[3] = 0;
      Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      EnemyPAqua_StayUnderSea(p);
      if (p->work[3]++ % 12 == 0) EnemyPAqua_SprayBubbles(p, 0);
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[1] = 1, p->mode[2] = 0;
      if (((p->pos.x - p->initX > 0) ? p->pos.x - p->initX : p->initX - p->pos.x) < PIXEL(80)) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_08072fac(EnemyPAqua* p) { return TRUE; }

// 凍っている間, エフェクトが消えたら当たり判定を戻して Mode0 に戻る
void EnemyPAqua_Mode4(EnemyPAqua* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[1]);
      p->mode[2]++;
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[0]);
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

bool32 true_08072ff8(EnemyPAqua* p) { return TRUE; }

void EnemyPAqua_Mode5(EnemyPAqua* p) {}

bool32 true_08073000(EnemyPAqua* p) { return TRUE; }

// 凍っている間は海の底まで沈み, エフェクトが消えたら当たり判定を戻して Mode0 に戻る
void EnemyPAqua_Mode6(EnemyPAqua* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[1]);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(3.5)) VELOCITY(p)->y = PIXEL(3.5);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y + VELOCITY(p)->y) != 0) {
        if (((p->pos.y - Collision_FindFloorY(p->pos.x, p->pos.y) > 0) ? p->pos.y - Collision_FindFloorY(p->pos.x, p->pos.y) : Collision_FindFloorY(p->pos.x, p->pos.y) - p->pos.y) < PIXEL(7)) {
          VELOCITY(p)->y = 0;
          p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
        }
      } else {
        p->pos.y += VELOCITY(p)->y;
      }
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[0]);
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

bool32 true_080730cc(EnemyPAqua* p) { return TRUE; }

// リコイルロッドで突かれてゼロの向いている方へ押され, 壁に当たったら倒れ, 止まったら Mode0 に戻る
void EnemyPAqua_Mode7(EnemyPAqua* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonAquaHitboxDefs[6]);
      p->mode[3] = (pZero2->flags >> 4) & 1;
      if (p->mode[3] == 0) {
        VELOCITY(p)->x = -PIXEL(2.5);
        UNK_COORD(p)->x = PIXEL(1);
      } else {
        VELOCITY(p)->x = PIXEL(2.5);
        UNK_COORD(p)->x = -PIXEL(1);
      }
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 floorY;
      TileAttr attr = Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y + VELOCITY(p)->y);
      if ((attr & 0xF) == SHAPE_BLOCK) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        break;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.032));
      floorY = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(32));
      if (floorY - p->pos.y <= 64) p->pos.y = floorY;
      EnemyPAqua_StayUnderSea(p);
      if (p->mode[3] == 0) {
        if (VELOCITY(p)->x >= 0) p->mode[1] = 0, p->mode[2] = 0;
      } else {
        if (VELOCITY(p)->x <= 0) p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 炎の攻撃は泡になって消え, 雷なら Mode4, 氷なら Mode6 に移る
bool32 EnemyPAqua_ApplyElementHit(EnemyPAqua* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if ((p->body).hitElement == ELEMENT_FLAME) {
      Coords32 c = p->pos;
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 1);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 0);
      // IDIOM(plus-minus-n)
      c.x += PIXEL((RANDOM(gRng) & 0xF) - 8);
      // IDIOM(plus-minus-n)
      c.y += PIXEL((RANDOM(gRng) & 0xF) - 8);
      CreateBubble(c.x, c.y, 0);
    } else {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sPantheonAquaElementCoord);
      if (p->elfx != NULL) {
        if ((p->body).hitElement == ELEMENT_THUNDER) {
          p->mode[1] = 4, p->mode[2] = 0;
        } else if ((p->body).hitElement == ELEMENT_ICE) {
          p->mode[1] = 6, p->mode[2] = 0;
        }
      }
    }
  }
  return TRUE;
}

s32 true_08073368(EnemyPAqua* p) { return TRUE; }

bool32 nop_080726a8(EnemyPAqua* p);
bool32 true_08072800(EnemyPAqua* p);
bool32 true_080729e8(EnemyPAqua* p);
bool32 true_08072e40(EnemyPAqua* p);
bool32 true_08072fac(EnemyPAqua* p);
bool32 true_08072ff8(EnemyPAqua* p);
bool32 true_08073000(EnemyPAqua* p);
bool32 true_080730cc(EnemyPAqua* p);

static const EnemyPAquaBoolFunc sPantheonAquaUpdates1[8] = {
    nop_080726a8,
    true_08072800,
    true_080729e8,
    true_08072e40,
    true_08072fac,
    true_08072ff8,
    true_08073000,
    true_080730cc,
};

void EnemyPAqua_Mode0(EnemyPAqua* p);
void EnemyPAqua_Mode1(EnemyPAqua* p);
void EnemyPAqua_Mode2(EnemyPAqua* p);
void EnemyPAqua_Mode3(EnemyPAqua* p);
void EnemyPAqua_Mode4(EnemyPAqua* p);
void EnemyPAqua_Mode5(EnemyPAqua* p);
void EnemyPAqua_Mode6(EnemyPAqua* p);
void EnemyPAqua_Mode7(EnemyPAqua* p);

static const EnemyPAquaFunc sPantheonAquaUpdates2[8] = {
    EnemyPAqua_Mode0,
    EnemyPAqua_Mode1,
    EnemyPAqua_Mode2,
    EnemyPAqua_Mode3,
    EnemyPAqua_Mode4,
    EnemyPAqua_Mode5,
    EnemyPAqua_Mode6,
    EnemyPAqua_Mode7,
};

static const HitboxDef sPantheonAquaHitboxDefs[] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(21), PIXEL(28), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(22), PIXEL(30), PIXEL(38)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(21), PIXEL(28), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 2,
     range : {PIXEL(0), -PIXEL(22), PIXEL(30), PIXEL(38)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(21), -PIXEL(29), PIXEL(19), PIXEL(9)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {-PIXEL(21), -PIXEL(29), PIXEL(19), PIXEL(9)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(21), PIXEL(28), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(22), PIXEL(30), PIXEL(38)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(22), PIXEL(30), PIXEL(38)},
     },
};  // 0x08366C10

static const Coords32 sPantheonAquaElementCoord = {PIXEL(0), -PIXEL(23)};  // 0x08366CE8

// シールドブーメランで倒されたら当たった側を覚える
static void EnemyPAqua_OnHit(HitboxBody* body, Coords32* r1, Coords32* _) {
  const u8 atktype = (body->opponent)->hitDef->attr.atk.type;
  if ((atktype == ATK_SHIELD_BOOMERANG) || (atktype == ATK_UNK14) || (atktype == ATK_UNK15)) {
    EnemyPAqua* p = (EnemyPAqua*)body->owner;
    if ((p->body).status & BODY_STATUS_DEAD) {
      if (p->pos.x < r1->x) {
        p->hitSide = 0xFF;
      } else {
        p->hitSide = 0xFE;
      }
    }
  }
}

// 口の前から泡を 2 本吹き出す
void EnemyPAqua_SprayBubbles(EnemyPAqua* p, u32 _) {
  Coords32 c, d;
  if (!(p->flags & X_FLIP)) {
    c.x = PIXEL(19);
    d.x = (RANDOM(gRng) & 0x1F) + 360;
  } else {
    c.x = -PIXEL(19);
    d.x = -360 - (RANDOM(gRng) & 0x1F);
  }
  c.x = p->pos.x + c.x;
  c.y = p->pos.y - PIXEL(24);
  d.y = 360;
  CreatePAquaVFXBubbleSpray(&c, &d, 0);
  if (!(p->flags & X_FLIP)) {
    c.x = -PIXEL(4);
  } else {
    c.x = PIXEL(4);
  }
  c.x += p->pos.x;
  c.y = p->pos.y - PIXEL(24);
  if (!(p->flags & X_FLIP)) {
    d.x = (RANDOM(gRng) & 0x1F) + 328;
  } else {
    d.x = -328 - (RANDOM(gRng) & 0x1F);
  }
  d.y = 392;
  CreatePAquaVFXBubbleSpray(&c, &d, 1);
}

// ゼロのいる向きを 8 方向で返す (0: 上, 時計回り)
u32 EnemyPAqua_GetZeroDir(EnemyPAqua* p) {
  Coords32 v;
  s32 len, y;
  u32 dir;
  v.x = pZero2->pos.x - p->pos.x;
  y = p->pos.y + PIXEL(12);
  v.y = pZero2->pos.y - y;
  len = Sqrt((v.x >> 2) * (v.x >> 2) + (v.y >> 2) * (v.y >> 2)) << 2;
  if (len != 0) {
    v.x = (v.x << 8) / len;
    v.y = (v.y << 8) / len;
  }
  if (v.x > 0) {
    if (abs(v.y) < 237) {
      if (abs(v.y) < 97) {
        dir = 2;
      } else if (v.y > 0) {
        dir = 3;
      } else {
        dir = 1;
      }
    } else if (v.y > 0) {
      dir = 4;
    } else {
      dir = 0;
    }
  } else if (abs(v.y) >= 237) {
    if (v.y > 0) {
      dir = 4;
    } else {
      dir = 0;
    }
  } else if (abs(v.y) < 97) {
    dir = 6;
  } else if (v.y > 0) {
    dir = 5;
  } else {
    dir = 7;
  }
  return dir;
}

// ゼロと高さが近ければ, 乱数で 1 か 2 (どちらの攻撃か), 遠ければ 0 を返す
u32 EnemyPAqua_PickAttack(EnemyPAqua* p) {
  if (abs(p->pos.y - pZero2->pos.y) < PIXEL(32)) {
    u32 n = RANDOM(gRng) & 0xF;
    if (sPantheonAqua_080ff00c[n] == 1) {
      return 2;
    } else {
      return 1;
    }
  }
  return 0;
}

// 海面が画面の下の方にあれば海面より 38 ピクセル下を保ち, 海面が画面の下へ外れたら沈んでいく
u32 EnemyPAqua_StayUnderSea(EnemyPAqua* p) {
  s32 sea = gWorld.sea;
  if (sea < CAM->pos.y + PIXEL(80) - 1) {
    if (sea > p->pos.y - PIXEL(38)) p->pos.y = sea + PIXEL(38);
  } else {
    p->pos.y += PIXEL(2);
  }
}
