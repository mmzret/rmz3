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
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

void FUN_080b84f4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void FUN_080b85fc(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame, u8 renderPrio);

typedef struct GeneratorCannon {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, Element Effect
  bool8 launched;     // 0xB8, 砲台がゼロへ飛び出したか, 斬られたときの破片の出し方が変わる
  u8 unk_b9[11];      // 0xB9
} GeneratorCannon;
static_assert(sizeof(GeneratorCannon) == sizeof(Enemy));

typedef void (*GeneratorCannonFunc)(GeneratorCannon*);

void GeneratorCannon_Init(GeneratorCannon* p);
void GeneratorCannon_Update(GeneratorCannon* p);
void GeneratorCannon_Die(GeneratorCannon* p);

const EnemyRoutine gGeneratorCannonRoutine = {
    [ENTITY_INIT] = (void*)GeneratorCannon_Init,
    [ENTITY_UPDATE] = (void*)GeneratorCannon_Update,
    [ENTITY_DIE] = (void*)GeneratorCannon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

// 0x0808C388
static void CreateGeneratorCannon(s32 x, s32 y, u8 n) {
  GeneratorCannon* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_GENERATOR_CANNON);
    p->work[0] = 1, p->work[2] = n;
    p->pos.x = x, p->pos.y = y;
  }
}

static void GeneratorCannon_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) { return; }

void nop_0808c760(GeneratorCannon* p);
void GeneratorCannon_CheckRecoil(GeneratorCannon* p);
void GeneratorCannon_WaitElement(GeneratorCannon* p);

static const GeneratorCannonFunc sGeneratorCannonUpdates1[8] = {
    GeneratorCannon_WaitElement,
    nop_0808c760,
    nop_0808c760,
    nop_0808c760,
    nop_0808c760,
    GeneratorCannon_CheckRecoil,
    GeneratorCannon_CheckRecoil,
    nop_0808c760,
};

void GeneratorCannon_Mode0(GeneratorCannon* p);
void GeneratorCannon_Mode1(GeneratorCannon* p);
void GeneratorCannon_Mode2(GeneratorCannon* p);
void GeneratorCannon_Mode3(GeneratorCannon* p);
void GeneratorCannon_Mode4(GeneratorCannon* p);
void GeneratorCannon_Mode5(GeneratorCannon* p);
void GeneratorCannon_Mode6(GeneratorCannon* p);
void GeneratorCannon_Mode7(GeneratorCannon* p);

static const GeneratorCannonFunc sGeneratorCannonUpdates2[8] = {
    GeneratorCannon_Mode0,
    GeneratorCannon_Mode1,
    GeneratorCannon_Mode2,
    GeneratorCannon_Mode3,
    GeneratorCannon_Mode4,
    GeneratorCannon_Mode5,
    GeneratorCannon_Mode6,
    GeneratorCannon_Mode7,
};

void GeneratorCannon_Death0(GeneratorCannon* p);
void GeneratorCannon_Death1(GeneratorCannon* p);
void GeneratorCannon_Death2(GeneratorCannon* p);

static const GeneratorCannonFunc sGeneratorCannonDeads[4] = {
    GeneratorCannon_Death0,
    GeneratorCannon_Death1,
    GeneratorCannon_Death2,
    GeneratorCannon_Mode7,
};

static const HitboxDef sGeneratorCannonHitboxDefs[18] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(21), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(21), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(16), -PIXEL(37), PIXEL(17), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(16), -PIXEL(37), PIXEL(17), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(12), PIXEL(66), PIXEL(40)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(13), PIXEL(66), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(19), -PIXEL(35), PIXEL(13), PIXEL(11)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(19), -PIXEL(35), PIXEL(13), PIXEL(11)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(12), PIXEL(66), PIXEL(40)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(13), PIXEL(66), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(12), PIXEL(66), PIXEL(40)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(13), PIXEL(66), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(36), PIXEL(51), PIXEL(11)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(40), PIXEL(23), PIXEL(19)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(12), PIXEL(66), PIXEL(40)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(13), PIXEL(66), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(21), PIXEL(12)},
     },
};  // 0x08368F58

static const Coords32 sGeneratorCannonElementCoord = {PIXEL(0), PIXEL(0)};

static const u8 sGeneratorCannonInitModes[4] = {1, 5, 0, 0};

static const Rect sGeneratorCannonSize = {PIXEL(0), -PIXEL(13), PIXEL(60), PIXEL(36)};

static const u8 sGeneratorCannonHitboxDefIdxs1[4] = {3, 7, 11, 11};
static const u8 sGeneratorCannonHitboxDefIdxs2[4] = {11, 7, 3, 0};

static const MotionID sGeneratorCannonMotions[7] = {
    MOTION(OM113_GENERATOR_CANNON, 3),
    MOTION(OM113_GENERATOR_CANNON, 4),
    MOTION(OM113_GENERATOR_CANNON, 5),
    MOTION(OM113_GENERATOR_CANNON, 3),
    MOTION(OM113_GENERATOR_CANNON, 4),
    MOTION(OM113_GENERATOR_CANNON, 5),
    MOTION(OM114_KEATON, 3),
};  // 0x08369124

// 体力が尽きたら, 発電機か, 斬られたかリコイルロッドかで倒れ方を選んで ENTITY_DIE に移る
bool8 GeneratorCannon_TryKill(GeneratorCannon* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if (p->work[0] == 0) {
      p->mode[1] = 0;
    } else if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 2;
    } else if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 3;
    } else {
      p->mode[1] = 1;
    }
    GeneratorCannon_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 凍ったら 1 回だけ更新してから止める, 凍っている間に砲台がリコイルロッドで突かれたら動きを戻す
bool8 GeneratorCannon_UpdateFrozen(GeneratorCannon* p) {
  if (p->mode[1] != 7 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sGeneratorCannonUpdates1[p->mode[1]])(p);
          (sGeneratorCannonUpdates2[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if (IsFrozen(p)) {
          if (p->work[0] == 1 && ((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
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

// 砲台 (work[0] == 1) が攻撃を受けたら, リコイルロッドなら吹き飛び, そうでなければ属性エフェクトを付ける
void GeneratorCannon_ApplyElementHit(GeneratorCannon* p) {
  if (p->work[0] == 1 && p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if (((p->body).status & BODY_STATUS_RECOILED)) {
      p->mode[1] = 7, p->mode[2] = 0;
    } else {
      p->elfx = (void*)Element_ApplyEffect(0, (HitboxEntity*)p, &sGeneratorCannonElementCoord);
      if (p->elfx != NULL) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
    }
  }
}

// 発電機 (work[0] == 0) は床に置いて足場にし, 改造カードに合わせて体力を決める, 砲台は体力 5 で始める
void GeneratorCannon_Init(GeneratorCannon* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sGeneratorCannonInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  p->elfx = NULL;
  if (p->work[0] == 0) {
    p->flags2 |= ENTI_PHYSICS;
    p->size = (Rect*)&sGeneratorCannonSize;
    p->physicsAttr = TATTR_B11 | SHAPE_BLOCK;
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    if (FLAG(gSystemSaveData.flags, MOD_GENERATOR_CANNON) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, sGeneratorCannonHitboxDefs, 24, NULL);
    } else {
      INIT_BODY(p, sGeneratorCannonHitboxDefs, 20, NULL);
    }
  } else {
    p->launched = FALSE;
    INIT_BODY(p, sGeneratorCannonHitboxDefs, 5, NULL);
  }
  HitboxBody_SetOnHit(GeneratorCannon_OnHit, &p->body);
  GeneratorCannon_Update(p);
}

// キーナイト系のエルフか, 砲台はメットール出現中に消える, そのあと倒されたか, 属性攻撃を受けたか, 凍っているかを見てから mode[1] の処理を呼ぶ
void GeneratorCannon_Update(GeneratorCannon* p) {
  if (FLAG(gRunProgress.progress.flags, ARMOR_ELF_ENABLED)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->work[0] == 1 && IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (GeneratorCannon_TryKill(p)) return;
  GeneratorCannon_ApplyElementHit(p);
  if (GeneratorCannon_UpdateFrozen(p)) return;
  (sGeneratorCannonUpdates1[p->mode[1]])(p);
  (sGeneratorCannonUpdates2[p->mode[1]])(p);
}

// メットール出現中は消え, それ以外は倒れ方ごとの処理を呼ぶ
void GeneratorCannon_Die(GeneratorCannon* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sGeneratorCannonDeads[p->mode[1]])(p);
}

void nop_0808c760(GeneratorCannon* p) {}

// リコイルロッドで突かれたら吹き飛ぶ (mode 7)
void GeneratorCannon_CheckRecoil(GeneratorCannon* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// 属性エフェクトが消えたら攻撃判定を戻し, 凍っていなければ動き出す (mode 6)
void GeneratorCannon_WaitElement(GeneratorCannon* p) {
  Entity* elfx = p->elfx;
  if (elfx == NULL || Element_IsEffectDone(elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sGeneratorCannonHitboxDefs[1]);
    if (!IsFrozen(p)) p->mode[1] = 6, p->mode[2] = 0;
  }

  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// 属性エフェクトが付いている間, 凍っていなければ落ちて床に乗る
void GeneratorCannon_Mode0(GeneratorCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM114_KEATON, 0));
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y = 0;
      p->work[2] = 0;
      Hitbox_SetDefs(&p->body, &sGeneratorCannonHitboxDefs[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!IsFrozen(p)) {
        s32 dy;
        if (p->work[2] == 0) {
          VELOCITY(p)->y += PIXEL(0.25);
          if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
          p->pos.y += VELOCITY(p)->y;
        }
        dy = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (dy < 0) {
          p->work[2] = 1;
          if (dy > -PIXEL(8)) p->pos.y += dy;
        }
      }
      break;
    }
  }
}

// 発電機が 48 フレーム待ち, そのあと画面の近くに来たら mode 2 に移る
void GeneratorCannon_Mode1(GeneratorCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sGeneratorCannonHitboxDefs[13]);
      p->work[2] = 48;
      SetSpriteAnimation(p, MOTION(OM113_GENERATOR_CANNON, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0) {
        if (Camera_GetDistance(CAM, &p->pos) < PIXEL(16)) p->mode[1] = 2, p->mode[2] = 0;
      } else {
        p->work[2]--;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 発電機が 12 フレームおきに砲台を 3 つまで出し, 48 フレームたったら mode 3 に移る
void GeneratorCannon_Mode2(GeneratorCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 48;
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM113_GENERATOR_CANNON, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] % 12) == 0 && p->work[3] <= 2) {
        CreateGeneratorCannon(p->pos.x, p->pos.y - PIXEL(16), p->work[3]);
        p->work[3]++;
      }
      if (--p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sGeneratorCannonHitboxDefs[sGeneratorCannonHitboxDefIdxs1[p->motion.cmdIdx]]);
      break;
    }
  }
}

// 発電機が閉じて 80 フレーム待ち, mode 4 に移る
void GeneratorCannon_Mode3(GeneratorCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM113_GENERATOR_CANNON, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      Hitbox_SetDefs(&p->body, &sGeneratorCannonHitboxDefs[sGeneratorCannonHitboxDefIdxs2[p->motion.cmdIdx]]);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sGeneratorCannonHitboxDefs[13]);
      p->work[2] = 80;
      SetSpriteAnimation(p, MOTION(OM113_GENERATOR_CANNON, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 発電機が左右へレモンを 1 発ずつ 3 回撃って mode 1 に戻る
void GeneratorCannon_Mode4(GeneratorCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Coords32 c;
      PlaySound(SE_ENEMY_SHOT);
      c.x = p->pos.x - PIXEL(37);
      c.y = p->pos.y - PIXEL(14);
      CreateLemon(&c, PIXEL(3), 0);
      c.x = p->pos.x + PIXEL(37);
      c.y = p->pos.y - PIXEL(14);
      CreateLemon(&c, PIXEL(3), 0x80);
      SetSpriteAnimation(p, MOTION(OM113_GENERATOR_CANNON, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (--p->work[2] == 0) {
          p->mode[1] = 1, p->mode[2] = 0;
        } else {
          p->mode[2] = 1;
        }
      }
      break;
    }
  }
}

// 砲台が発電機から上へ出て, 出た順に合わせて待ってから mode 6 に移る, その間ずっとゼロの方を向く
void GeneratorCannon_Mode5(GeneratorCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sGeneratorCannonHitboxDefs[1]);
      p->renderPrio = 25;
      p->work[3] = (2 - p->work[2]) * 8 + 16;
      SetSpriteAnimation(p, MOTION(OM114_KEATON, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      SET_FACING(p, p->pos.x < pZero2->pos.x);
      p->pos.y -= PIXEL(3);
      UpdateSpriteAnimation(p);
      if (--p->work[3] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[3] = p->work[2] * 12 + 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[3] == 0) {
        p->mode[1] = 6, p->mode[2] = 0;
      }
      SET_FACING(p, p->pos.x < pZero2->pos.x);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 砲台がゼロの 24px 上へ向けて 1 フレーム 4px で飛び, 画面から離れたら消える
void GeneratorCannon_Mode6(GeneratorCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx, dy, len;
      if (Camera_GetDistance(CAM, &p->pos) < PIXEL(64)) PlaySound(SE_UNK_10a);
      p->launched = TRUE;
      p->renderPrio = 24;
      Hitbox_SetDefs(&p->body, &sGeneratorCannonHitboxDefs[1]);
      dx = pZero2->pos.x - p->pos.x;
      dy = pZero2->pos.y - PIXEL(24) - p->pos.y;
      len = Sqrt((dx >> 8) * (dx >> 8) + (dy >> 8) * (dy >> 8)) << 8;
      dx = (dx * PIXEL(1)) / len;
      dy = (dy * PIXEL(1)) / len;
      VELOCITY(p)->x = dx * 4;
      VELOCITY(p)->y = dy * 4;
      SET_FACING(p, VELOCITY(p)->x > 0);
      SetSpriteAnimation(p, MOTION(OM114_KEATON, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 砲台がリコイルロッドで突かれて, ゼロと反対の向きへ飛ばされ, 地形か何かに当たったら倒れる
void GeneratorCannon_Mode7(GeneratorCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx, y, dy, len;
      Hitbox_SetDefs(&p->body, &sGeneratorCannonHitboxDefs[17]);
      SetSpriteAnimation(p, MOTION(OM114_KEATON, 0));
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
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) || ((p->body).status & BODY_STATUS_HIT)) GeneratorCannon_Death1(p);
      break;
    }
  }
}

// 発電機が倒されたとき, 足場をやめ, 煙と破片を出してアイテム, スコア, ディスクの判定をして消える
void GeneratorCannon_Death0(GeneratorCannon* p) {
  Coords32 c;
  p->flags2 &= ~ENTI_PHYSICS;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sGeneratorCannonMotions, 3);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sGeneratorCannonMotions, 3);
  TryDropItem(3, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 砲台が倒されたとき, 煙と破片を出してアイテム, スコア, ディスクの判定をして消える
void GeneratorCannon_Death1(GeneratorCannon* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)&sGeneratorCannonMotions[3], 3);
  TryDropItem(0, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 砲台が斬られたとき, ゼロと反対へ斬られた姿で破片を飛ばしながら落ち, 地形に当たるか 24 フレームたつと爆発する (GeneratorCannon_Death1)
void GeneratorCannon_Death2(GeneratorCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = (pZero2->pos.x - p->pos.x > 0);
      p->pos.x -= isRight * PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM114_KEATON, 2));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      c.x = PIXEL(0.5) - isRight * PIXEL(1);
      c.y = PIXEL(0.375);
      if (p->launched) {
        FUN_080b84f4((Entity*)p, &p->pos, &c, 32, (MotionID*)&sGeneratorCannonMotions[6], 24);
      } else {
        FUN_080b85fc((Entity*)p, &p->pos, &c, 32, (MotionID*)&sGeneratorCannonMotions[6], 24, 25);
      }
      VELOCITY(p)->x = c.x / 2;
      VELOCITY(p)->y = 0;
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += 21;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y)) GeneratorCannon_Death1(p);
      break;
    }
  }
}
