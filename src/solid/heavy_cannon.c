#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "motion.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "solid.h"
#include "system_data.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

// 積み重なった砲台, 一番下 (天井から吊るされたものは一番上) の砲台がプレイヤーの方を向いて弾を撃ち, 上に積まれた砲台は下が壊れると落ちてくる

typedef struct HeavyCannon {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 floorY;         // 0xB4, 下に何もないときに落ちて止まる y (天井の砲台は天井の y)
  Entity* elfx;       // 0xB8, 属性攻撃を受けたときのエフェクト
  u8 unk_bc[8];       // 0xBC
} HeavyCannon;
static_assert(sizeof(HeavyCannon) == sizeof(Solid));

typedef void (*HeavyCannonFunc)(HeavyCannon*);

void CreateHeavyCannonBall(s32 x, s32 y, u8 kind);

static const HitboxDef sHeavyCannonHitboxDefs[];
static const HeavyCannonFunc sHeavyCannonPreUpdates[3];
static const HeavyCannonFunc sHeavyCannonModes[3];
static const u8 sHeavyCannonInitModes[6];
static const MotionID sHeavyCannonMotions[3];
static const Coords32 sHeavyCannonElfxOffset;
static const Rect sHeavyCannonSizes[2];

static void HeavyCannon_Init(HeavyCannon* p);
static void HeavyCannon_Update(HeavyCannon* p);
static void HeavyCannon_Die(HeavyCannon* p);
static void HeavyCannon_Disappear(HeavyCannon* p);
static void HeavyCannon_Stunned(HeavyCannon* p);

const SolidRoutine gHeavyCannonRoutine = {
    [ENTITY_INIT] = (void*)HeavyCannon_Init,
    [ENTITY_UPDATE] = (void*)HeavyCannon_Update,
    [ENTITY_DIE] = (void*)HeavyCannon_Die,
    [ENTITY_DISAPPEAR] = (void*)HeavyCannon_Disappear,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

static bool8 HeavyCannon_HandleDeath(HeavyCannon* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    Entity* next;
    if (p->work[0] < 4) {
      next = (Entity*)p->link;
      while (next != NULL) {
        SET_SOLID_ROUTINE(next, ENTITY_DIE);
        next = (Entity*)next->link;
      }
    } else {
      Entity* prev = (Entity*)p->owner;
      next = (Entity*)p->link;
      if (prev != NULL) prev->link = next;
      if (next != NULL) next->owner = prev;
    }
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    HeavyCannon_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 下の砲台の上か床まで落ちる
static void HeavyCannon_Fall(HeavyCannon* p) {
  Entity* below = p->link;
  if (below != NULL) {
    if (below->pos.y - p->pos.y > PIXEL(16)) {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
    } else {
      p->pos.y = below->pos.y - PIXEL(16);
      VELOCITY(p)->y = 0;
    }
  } else {
    VELOCITY(p)->y += PIXEL(0.25);
    if (VELOCITY(p)->y > PIXEL(7)) {
      VELOCITY(p)->y = PIXEL(7);
    }
    p->pos.y += VELOCITY(p)->y;
    if (p->pos.y > p->floorY) {
      p->pos.y = p->floorY;
      VELOCITY(p)->y = 0;
    }
  }
}

static void HeavyCannon_OnHit(HitboxBody* _, Coords32* r1, Coords32* r2) {}

static void HeavyCannon_Init(HeavyCannon* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sHeavyCannonInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] < 4) {
    HeavyCannon* prev;
    SetSpriteAnimation(p, MOTION(OM056_HEAVY_CANNON, 1));
    UpdateSpriteAnimation(p);
    prev = p;
    p->owner = NULL;
    if (p->work[0] != 3) {
      s32 y, i;
      SET_YFLIP(p, FALSE);
      y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->floorY = y;
      y -= PIXEL(16) * (p->work[0] + 1);
      p->pos.y = y;
      for (i = 0; i < p->work[0] + 1; i++) {
        HeavyCannon* q = AllocEntityLast(gSolidHeaderPtr);
        if (q != NULL) {
          y += PIXEL(16);
          INIT_SOLID_ROUTINE(q, SOLID_HEAVY_CANNON);
          q->work[0] = 4;
          q->pos.x = p->pos.x;
          q->pos.y = y;
          q->floorY = prev->floorY;
          q->owner = (Entity*)prev;
          prev->link = (Entity*)q;
          q->link = NULL;
          prev = q;
        }
      }
    } else {
      SET_YFLIP(p, TRUE);
      p->pos.y = Collision_FindCeilingY(p->pos.x, p->pos.y);
      p->floorY = p->pos.y;
      p->owner = p->link = NULL;
    }
    if (FLAG(gSystemSaveData.flags, MOD_HEAVY_CANNON) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, sHeavyCannonHitboxDefs, 20, NULL);
    } else {
      INIT_BODY(p, sHeavyCannonHitboxDefs, 16, NULL);
    }
  } else {
    if (FLAG(gSystemSaveData.flags, MOD_HEAVY_CANNON) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, sHeavyCannonHitboxDefs, 16, NULL);
    } else {
      INIT_BODY(p, sHeavyCannonHitboxDefs, 12, NULL);
    }
  }
  HitboxBody_SetOnHit(HeavyCannon_OnHit, &p->body);
  p->elfx = NULL;
  VELOCITY(p)->y = 0;
  HeavyCannon_Update(p);
}

// 積まれた砲台はメットール改造のときや下の砲台が消えたときに一緒に消える
static void HeavyCannon_Update(HeavyCannon* p) {
  if (p->work[0] == 4) {
    if (IS_METTAUR) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if ((p->owner != NULL) && (p->owner->mode[0] == ENTITY_EXIT)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
  }
  if (HeavyCannon_HandleDeath(p)) {
    return;
  }
  (sHeavyCannonPreUpdates[p->mode[1]])(p);
  (sHeavyCannonModes[p->mode[1]])(p);
}

// 煙と破片を出して壊れ, 一番下の砲台なら敵を倒したときと同じくアイテムとディスクを落とす
static void HeavyCannon_Die(HeavyCannon* p) {
  Coords32 c;
  p->flags2 &= ~ENTI_PHYSICS;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  // FAKEMATCH(plus-minus-n)
  c.y = p->pos.y - PIXEL(8);
  c.y += (p->flags & Y_FLIP) ? PIXEL(8) * 2 : 0;
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b82c0((Entity*)p, &c, (MotionID*)sHeavyCannonMotions, 3);
  if (p->work[0] != 4) {
    TryDropItem(0, &p->pos);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
  }
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void HeavyCannon_Disappear(HeavyCannon* p) {
  p->flags2 &= ~ENTI_PHYSICS;
  DeleteSolid((HitboxEntity*)p);
}

// 属性攻撃を受けたらエフェクトを付けて, 動きの止まる HeavyCannon_Stunned に移る
static void HeavyCannon_CheckElementHit(HeavyCannon* p) {
  if ((p->elfx == NULL) && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (HitboxEntity*)p, &sHeavyCannonElfxOffset);
    if (p->elfx != NULL) {
      p->mode[1] = 2, p->mode[3] = 0;
    }
  }
}

// 属性エフェクトが消えたら元のモードに戻る
static void HeavyCannon_CheckElementEnd(HeavyCannon* p) {
  if ((p->elfx == NULL) || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    if (p->work[0] < 4) {
      p->mode[1] = 0;
      Hitbox_SetDefs(&p->body, &sHeavyCannonHitboxDefs[3]);
    } else {
      p->mode[1] = 1;
      Hitbox_SetDefs(&p->body, &sHeavyCannonHitboxDefs[1]);
    }
  }
}

// 一番下の砲台, プレイヤーの方を向いて一定間隔で弾を撃つ
static void HeavyCannon_Shoot(HeavyCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 48;
      p->flags2 |= ENTI_PHYSICS;
      p->size = (Rect*)&sHeavyCannonSizes[(p->work[0] == 3) ? 1 : 0];
      p->physicsAttr = TATTR_B11 | SHAPE_BLOCK;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Hitbox_SetDefs(&p->body, &sHeavyCannonHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM056_HEAVY_CANNON, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      s8 isRight;
      p->work[2]--;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0) {
        p->mode[2] = 5;
        return;
      }
      // FAKEMATCH(is-behind-temp): ゼロが後ろにいるか
      isRight = p->pos.x < pZero2->pos.x;
      if (IS_BEHIND(p, isRight)) {
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM056_HEAVY_CANNON, 3));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->work[3] == 1) {
          p->mode[2] = 0;
          return;
        }
        SET_FACING(p, !(p->flags & X_FLIP));
        p->work[3]++;
        SetSpriteAnimation(p, MOTION(OM056_HEAVY_CANNON, 8));
        UpdateSpriteAnimation(p);
      }
      break;
    }
    case 5: {
      s32 x, y;
      x = p->pos.x - PIXEL(24);
      if (p->flags & X_FLIP) {
        x = p->pos.x + PIXEL(24);
      }
      y = p->pos.y - PIXEL(9);
      if (p->flags & Y_FLIP) {
        y = p->pos.y + PIXEL(9);
      }
      CreateHeavyCannonBall(x, y, (p->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(OM056_HEAVY_CANNON, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 112;
        p->mode[2] = 1;
      }
      break;
    }
  }
  HeavyCannon_Fall(p);
}

// 上に積まれた砲台, 何もせずに乗っている
static void HeavyCannon_Stay(HeavyCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sHeavyCannonHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM056_HEAVY_CANNON, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
  HeavyCannon_Fall(p);
}

static const HeavyCannonFunc sHeavyCannonPreUpdates[3] = {
    HeavyCannon_CheckElementHit,
    HeavyCannon_CheckElementHit,
    HeavyCannon_CheckElementEnd,
};

static const HeavyCannonFunc sHeavyCannonModes[3] = {
    HeavyCannon_Shoot,
    HeavyCannon_Stay,
    HeavyCannon_Stunned,
};

// 属性エフェクトが付いている間は撃たずに落ちるだけ
static void HeavyCannon_Stunned(HeavyCannon* p) {
  if (p->mode[3] == 0) {
    if (p->work[0] < 4) {
      Hitbox_SetDefs(&p->body, &sHeavyCannonHitboxDefs[5]);
    } else {
      Hitbox_SetDefs(&p->body, &sHeavyCannonHitboxDefs[2]);
    }
    p->mode[3]++;
  }
  HeavyCannon_Fall(p);
}

static const HitboxDef sHeavyCannonHitboxDefs[6] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(5), PIXEL(26), PIXEL(16)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(5), PIXEL(26), PIXEL(16)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(25), PIXEL(22), PIXEL(8)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(12), PIXEL(26), PIXEL(31)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(8), PIXEL(26), PIXEL(23)},
           },
};  // 0x0836FE8C

static const u8 sHeavyCannonInitModes[6] = {0, 0, 0, 0, 1, 0};  // 0x0836FF1C

static const MotionID sHeavyCannonMotions[3] = {
    MOTION(OM056_HEAVY_CANNON, 5),
    MOTION(OM056_HEAVY_CANNON, 6),
    MOTION(OM056_HEAVY_CANNON, 7),
};  // 0x0836FF22

static const Coords32 sHeavyCannonElfxOffset = {PIXEL(0), -PIXEL(8)};  // 0x0836FF28

static const Rect sHeavyCannonSizes[2] = {
    {PIXEL(0), PIXEL(9),  PIXEL(22), PIXEL(64)},
    {PIXEL(0), PIXEL(10), PIXEL(22), PIXEL(26)},
};  // 0x0836FF30
