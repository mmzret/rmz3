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

typedef struct PantheonBase {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, 属性攻撃を受けたときのエフェクト
  u8 unk_b8[12];      // 0xB8
} PantheonBase;
static_assert(sizeof(PantheonBase) == sizeof(Enemy));

typedef void (*PantheonBaseFunc)(PantheonBase*);

void FUN_080b834c(Entity*, Coords32*, Coords32*, s32, MotionID*, u8);
static void PantheonBase_OnHit(HitboxBody*, Coords32*, Coords32*);
static bool8 PantheonBase_CheckDeath(PantheonBase*);
static void PantheonBase_ApplyElementHit(PantheonBase*);
static bool8 pBase_0808a194(PantheonBase*);

static void PantheonBase_Init(PantheonBase*);
static void PantheonBase_Update(PantheonBase*);
static void PantheonBase_Die(PantheonBase*);

const EnemyRoutine gPantheonBaseRoutine = {
    [ENTITY_INIT] = (void*)PantheonBase_Init,
    [ENTITY_UPDATE] = (void*)PantheonBase_Update,
    [ENTITY_DIE] = (void*)PantheonBase_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void pBase_0808a3f8(PantheonBase*);
static void nop_0808a3f4(PantheonBase*);

static const PantheonBaseFunc sPantheonBaseUpdates1[2] = {
    pBase_0808a3f8,
    nop_0808a3f4,
};

static void PantheonBase_Mode0(PantheonBase*);
static void PantheonBase_Mode1(PantheonBase*);

static const PantheonBaseFunc sPantheonBaseUpdates2[2] = {
    PantheonBase_Mode0,
    PantheonBase_Mode1,
};

static void PantheonBase_Death0(PantheonBase*);
static void PantheonBase_Death1(PantheonBase*);

static const PantheonBaseFunc sPantheonBaseDeads[2] = {
    PantheonBase_Death0,
    PantheonBase_Death1,
};

static const HitboxDef sPantheonBaseHitboxDefs[25] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(19), -PIXEL(53), PIXEL(24), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(1), -PIXEL(13), PIXEL(35), PIXEL(35)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(21), PIXEL(12), PIXEL(39)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 1,
     range : {-PIXEL(1), -PIXEL(18), PIXEL(35), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(23), PIXEL(12), PIXEL(31)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(35), -PIXEL(53), PIXEL(24), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(1), -PIXEL(13), PIXEL(35), PIXEL(35)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(21), PIXEL(12), PIXEL(39)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 1,
     range : {-PIXEL(1), -PIXEL(18), PIXEL(35), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(23), PIXEL(12), PIXEL(31)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(43), -PIXEL(56), PIXEL(24), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(1), -PIXEL(13), PIXEL(35), PIXEL(35)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(21), PIXEL(12), PIXEL(39)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 1,
     range : {-PIXEL(1), -PIXEL(18), PIXEL(35), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(23), PIXEL(12), PIXEL(31)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(3), -PIXEL(56), PIXEL(24), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(1), -PIXEL(13), PIXEL(35), PIXEL(35)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(21), PIXEL(12), PIXEL(39)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 1,
     range : {-PIXEL(1), -PIXEL(18), PIXEL(35), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(23), PIXEL(12), PIXEL(31)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(5), -PIXEL(56), PIXEL(24), PIXEL(23)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(1), -PIXEL(13), PIXEL(35), PIXEL(35)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(21), PIXEL(12), PIXEL(39)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 1,
     range : {-PIXEL(1), -PIXEL(18), PIXEL(35), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(23), PIXEL(12), PIXEL(31)},
     },
};

static const Coords32 sPantheonBaseElementCoord = {PIXEL(0), -PIXEL(16)};
static const u8 sPantheonBaseInitModes[1] = {1};

static const u8 sPantheonBaseHitboxDefIdxs[9] = {0, 5, 10, 5, 0, 15, 20, 15, 0};

static const MotionID sPantheonBaseMotions[10] = {
    MOTION(OM109_PANTHEON_BASE, 3),
    MOTION(OM109_PANTHEON_BASE, 4),
    MOTION(OM109_PANTHEON_BASE, 5),
    MOTION(OM109_PANTHEON_BASE, 6),
    MOTION(OM109_PANTHEON_BASE, 7),
    MOTION(OM109_PANTHEON_BASE, 8),
    MOTION(OM109_PANTHEON_BASE, 9),
    MOTION(OM109_PANTHEON_BASE, 10),
    MOTION(OM109_PANTHEON_BASE, 11),
    MOTION(OM109_PANTHEON_BASE, 2),
};

// スノーボードに乗ったパンテオンベースを出す
PantheonBase* CreatePantheonBaseOnSnowboard(Entity* board) {
  PantheonBase* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_BASE);
    p->work[0] = 0;
    p->owner = board;
  }
  return p;
}

static void PantheonBase_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

static bool8 PantheonBase_CheckDeath(PantheonBase* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    PantheonBase_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 凍っている間はスノーボードに合わせて動くだけにして, 更新を止める
static bool8 pBase_0808a194(PantheonBase* p) {
  if (p->elfx == NULL) {
    Entity* board = p->owner;
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sPantheonBaseUpdates1[p->mode[1]])(p);
          (sPantheonBaseUpdates2[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        p->pos.x = board->pos.x;
        p->pos.y = board->pos.y;
        if (IsFrozen(p)) return TRUE;
        p->mode[3] = 0;
        break;
      }
    }
  }
  return FALSE;
}

static void PantheonBase_ApplyElementHit(PantheonBase* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sPantheonBaseElementCoord);
    if (p->elfx != NULL) p->mode[1] = 0, p->mode[2] = 0;
  }
}

static void PantheonBase_Init(PantheonBase* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sPantheonBaseInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (FLAG(gSystemSaveData.flags, MOD_P_BASE) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sPantheonBaseHitboxDefs, 16, NULL);
  } else {
    INIT_BODY(p, sPantheonBaseHitboxDefs, 12, NULL);
  }
  HitboxBody_SetOnHit(PantheonBase_OnHit, &p->body);
  p->elfx = NULL;
  PantheonBase_Update(p);
}

static void PantheonBase_Update(PantheonBase* p) {
  Entity* board;
  if (FLAG(gRunProgress.progress.flags, ARMOR_ELF_ENABLED) || IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  board = p->owner;
  if (board->mode[0] > ENTITY_DIE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (PantheonBase_CheckDeath(p)) return;
  if (board->mode[0] > ENTITY_UPDATE) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    PantheonBase_Die(p);
    return;
  }
  PantheonBase_ApplyElementHit(p);
  if (pBase_0808a194(p)) return;
  (sPantheonBaseUpdates1[p->mode[1]])(p);
  (sPantheonBaseUpdates2[p->mode[1]])(p);
}

static void PantheonBase_Die(PantheonBase* p) { (sPantheonBaseDeads[p->mode[1]])(p); }

static void nop_0808a3f4(PantheonBase* p) {}

static void pBase_0808a3f8(PantheonBase* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sPantheonBaseHitboxDefs[0]);
    if (!IsFrozen(p)) p->mode[1] = 1, p->mode[2] = 0;
  }
}

// スノーボードに乗って一緒に動く
static void PantheonBase_Mode0(PantheonBase* p) {
  Entity* board = p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM109_PANTHEON_BASE, 0));
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sPantheonBaseHitboxDefs[3]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = board->pos.x;
      p->pos.y = board->pos.y;
      break;
    }
  }
}

// スノーボードに乗って向きを合わせ, アニメに合わせて当たり判定を変える
static void PantheonBase_Mode1(PantheonBase* p) {
  Entity* board = p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM109_PANTHEON_BASE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Hitbox_SetDefs(&p->body, &sPantheonBaseHitboxDefs[sPantheonBaseHitboxDefIdxs[(p->motion).cmdIdx]]);
      SET_FACING(p, (board->flags & X_FLIP) != 0);
      p->pos.x = board->pos.x;
      p->pos.y = board->pos.y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void PantheonBase_Death0(PantheonBase* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)&sPantheonBaseMotions[0], 3);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)&sPantheonBaseMotions[3], 3);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)&sPantheonBaseMotions[6], 3);
  TryDropItem(4, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたとき, 破片を飛ばしてスノーボードの勢いのまま落ち, 時間切れか床に着いたら爆発する
static void PantheonBase_Death1(PantheonBase* p) {
  Entity* board = p->owner;
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = (pZero2->pos.x - p->pos.x > 0);
      p->pos.x -= isRight * PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM109_PANTHEON_BASE, 1));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      c.x = VELOCITY(board)->x / 2;
      c.y = PIXEL(0.375);
      FUN_080b834c((Entity*)p, &p->pos, &c, 64, (MotionID*)&sPantheonBaseMotions[9], 24);
      p->work[2] = 24;
      VELOCITY(p)->x = VELOCITY(board)->x;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y - PIXEL(16))) PantheonBase_Death0(p);
      break;
    }
  }
}
