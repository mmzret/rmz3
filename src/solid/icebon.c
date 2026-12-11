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
#include "solid.h"
#include "sound.h"
#include "system_data.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/bubble.h"
#include "world.h"

static const Coords32 sIcebonEffectOffset;
static const Rect sIcebonSize;
static const u8 sIcebonInitModes[2];
static const MotionID sIcebonMotions[4];

void FUN_080b83d4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void CreateIcebonIceCube(Entity* e, u8 n);
void CreateIcebonIceMakingMist(s32 x, s32 y);

typedef struct Icebon {
  HITBOX_ENTITY_HDR;
  void* elfx;     // 0xB4
  u8 unk_04[12];  // 0xB8
} Icebon;
static_assert(sizeof(Icebon) == sizeof(Solid));

typedef void (*IcebonFunc)(Icebon*);

static const SolidFunc sIcebonDies[2];
const HitboxDef sIcebonHitboxDefs[3];

static void Icebon_Init(Icebon* p);
static void Icebon_Update(Icebon* p);
static void Icebon_Die(Icebon* p);

const SolidRoutine gIcebonRoutine = {
    [ENTITY_INIT] = (SolidFunc)Icebon_Init,
    [ENTITY_UPDATE] = (SolidFunc)Icebon_Update,
    [ENTITY_DIE] = (SolidFunc)Icebon_Die,
    [ENTITY_DISAPPEAR] = (SolidFunc)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

void Icebon_OnHit(HitboxBody* _) { return; }

// 0x080C9E94
static void Icebon_CreateElementEffect(Icebon* p) {
  if ((p->elfx == NULL) && ((p->body).status & BODY_STATUS_WHITE)) {
    if (((p->pos.y - PIXEL(15)) <= gWorld.sea) || ((p->body).hitElement != ELEMENT_FLAME)) {
      p->elfx = Element_ApplyEffect(0, (HitboxEntity*)p, &sIcebonEffectOffset);
      if (p->elfx != NULL) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
    }
  }
}

static bool8 Icebon_TryKill(Icebon* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_SOLID_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    Icebon_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void Icebon_Init(Icebon* p) {
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sIcebonSize;
  p->physicsAttr = SHAPE_BLOCK;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sIcebonInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (FLAG(gSystemSaveData.flags, MOD_ICEBON) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sIcebonHitboxDefs, 12, NULL);
  } else {
    INIT_BODY(p, sIcebonHitboxDefs, 8, NULL);
  }
  HitboxBody_SetOnHit(Icebon_OnHit, &p->body);
  p->elfx = NULL;
  p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
  p->work[2] = 64;
  p->work[3] = 0;
  VELOCITY(p)->y = 0;
  Icebon_Update(p);
}

static void Icebon_PreUpdateMode0(Icebon* p);
static void Icebon_PreUpdateNop(Icebon* _);

static void Icebon_Mode0(Icebon* p);
static void Icebon_Mode1(Icebon* p);
static void Icebon_Mode2(Icebon* p);

static void Icebon_Update(Icebon* p) {
  static const IcebonFunc sIcebonPreUpdates[3] = {
      Icebon_PreUpdateMode0,
      Icebon_PreUpdateNop,
      Icebon_PreUpdateNop,
  };
  static const IcebonFunc sIcebonModes[3] = {
      Icebon_Mode0,
      Icebon_Mode1,
      Icebon_Mode2,
  };

  if (!Icebon_TryKill(p)) {
    s32 delta;

    Icebon_CreateElementEffect(p);
    (sIcebonPreUpdates[p->mode[1]])(p);
    (sIcebonModes[p->mode[1]])(p);
    VELOCITY(p)->y += PIXEL(1) / 4;
    if (VELOCITY(p)->y > PIXEL(7)) {
      VELOCITY(p)->y = PIXEL(7);
    }
    p->pos.y += VELOCITY(p)->y;

    delta = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y);
    if (delta < 0) {
      VELOCITY(p)->y = 0;
      p->pos.y = p->pos.y + delta;
    }
  }
}

static void Icebon_DieNormal(Icebon* p);
static void Icebon_DieSlashed(Icebon* p);

static void Icebon_Die(Icebon* p) {
  static const IcebonFunc sIcebonDies[2] = {
      Icebon_DieNormal,
      Icebon_DieSlashed,
  };
  (sIcebonDies[p->mode[1]])(p);
}

static void Icebon_PreUpdateNop(Icebon* _) { return; }

static void Icebon_PreUpdateMode0(Icebon* p) {
  if ((p->elfx == NULL) || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

static void Icebon_Mode0(Icebon* p) {
  if (p->mode[2] == 0) {
    Hitbox_SetDefs(&p->body, &sIcebonHitboxDefs[2]);
    p->mode[2]++;
  }
}

static void Icebon_Mode1(Icebon* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sIcebonHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM016_ICEBON, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 氷の粒を吹き出し, 海面より上にいれば氷の塊を作る
// 残差は氷の粒の x を入れる局所の Coords32 が目標ではスタックに置かれる (こちらはレジスタに載る) のみ
// 試済: Coords32 を関数の先頭で宣言, スカラーにして2文で代入 (悪化)
NON_MATCH static void Icebon_Mode2(Icebon* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_106);
      SetSpriteAnimation(p, MOTION(OM016_ICEBON, 0));
      UpdateSpriteAnimation(p);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if (p->work[2] % 12 == 0) {
        Coords32 c;
        c.x = p->pos.x;
        c.x -= PIXEL(4);
        CreateIcebonIceMakingMist(c.x + (RANDOM(gRng) & 0x7FF), p->pos.y - PIXEL(21));
      }
      if (p->work[2] > 43) {
        if (p->pos.y - PIXEL(52) > gWorld.sea) {
          CreateIcebonIceCube((Entity*)p, p->work[3] == 2);
          p->work[3]++;
          p->work[3] %= 3;
        }
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[2] % 12 == 0) {
        s32 x = p->pos.x - PIXEL(4);
        CreateIcebonIceMakingMist(x + (RANDOM(gRng) & 0x7FF), p->pos.y - PIXEL(21));
      }
      if (--p->work[2] == 0) {
        p->work[2] = 225;
        p->mode[1] = 1;
        p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Icebon_Mode2.inc");
#endif
}

// 爆発して破片を飛ばし, アイテムとディスクを落として消える, 水中なら泡も出す
static void Icebon_DieNormal(Icebon* p) {
  Coords32 c;
  s32 i;

  p->flags2 &= ~ENTI_PHYSICS;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  if (p->pos.y - PIXEL(15) > gWorld.sea) {
    // 水中なら泡を出す
    for (i = 0; i < 5; i++) {
      if ((RANDOM(gRng) & 1) == 0) {
        // IDIOM(plus-minus-n)
        CreateBubble(p->pos.x + JITTER(gRng, PIXEL(14)), (p->pos.y - PIXEL(15)) + JITTER(gRng, PIXEL(15)), 0);
      } else {
        // IDIOM(plus-minus-n)
        CreateBubble(p->pos.x + JITTER(gRng, PIXEL(14)), (p->pos.y - PIXEL(15)) + JITTER(gRng, PIXEL(15)), 1);
      }
    }
    c.x = p->pos.x;
    c.y = p->pos.y - PIXEL(16);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    PlaySound(SE_UNK_31);
  } else {
    c.x = p->pos.x;
    c.y = p->pos.y - PIXEL(16);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
    PlaySound(SE_ENEMY_EXPLODE);
  }
  FUN_080b81a0((Entity*)p, &c, (MotionID*)sIcebonMotions, 3);
  TryDropItem(3, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたら破片を飛ばしながら滑っていき, しばらくして通常の倒され方に移る
static void Icebon_DieSlashed(Icebon* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight;
      p->flags2 &= ~ENTI_PHYSICS;
      isRight = (pZero2->pos.x - p->pos.x > 0);
      SetSpriteAnimation(p, MOTION(OM016_ICEBON, 1));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      {
        // 破片を飛ばす速さ, ゼロと反対の向きへ飛ばす
        s32 speed = PIXEL(0.5);
        c.x = speed - isRight * PIXEL(1);
        c.y = 0;
      }
      FUN_080b83d4((Entity*)p, &p->pos, &c, 0, (MotionID*)&sIcebonMotions[3], 24);
      p->work[2] = 24;
      VELOCITY(p)->x = c.x / 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        Icebon_DieNormal(p);
      }
      break;
    }
  }
}

const HitboxDef sIcebonHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(16), PIXEL(32), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x04,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(32), PIXEL(32)},
     },
};  // 0x0836FC38

static const Coords32 sIcebonEffectOffset = {PIXEL(0), -PIXEL(16)};

static const Rect sIcebonSize = {PIXEL(0), -PIXEL(16), PIXEL(24), PIXEL(32)};  // 0x0836FC88

static const u8 sIcebonInitModes[2] = {1, 0};

static const MotionID sIcebonMotions[4] = {
    MOTION(OM016_ICEBON, 3),
    MOTION(OM016_ICEBON, 4),
    MOTION(OM016_ICEBON, 5),
    MOTION(OM016_ICEBON, 2),
};  // 0x0836FC92
