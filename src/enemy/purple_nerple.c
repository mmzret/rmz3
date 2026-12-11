#include "boss/wormer.h"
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
#include "world.h"

void FUN_080b84f4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);
void FUN_080b857c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

// トゲ付きの機雷, プロペラで飛んでゼロに寄ってくる, プロペラを壊されると落ちて, しばらくして爆発する
// work[0] 0: 機雷本体, 1: プロペラ (本体に付いて回る), 2: 割れた殻の半分 (work[1] で左右), 3: Wormer が出したもの (Init で 0 になる)
typedef struct PurpleNerple {
  HITBOX_ENTITY_HDR;    // 0x00
  Entity* elfx;         // 0xB4, Element FX
  bool8 propellerLost;  // 0xB8, プロペラ (work[0] == 1) を壊された
  bool8 fromWormer;     // 0xB9, Wormer 戦で出てきたもの, 流砂に落ちると Wormer へ流れて沈む
  u8 unk_ba[2];         // 0xBA
  s32 wormerX;          // 0xBC, 出した Wormer の x
  s32 homeX;            // 0xC0, 出てきたときの x, Mode2 でここから離れすぎると上へ逃げる
} PurpleNerple;
static_assert(sizeof(PurpleNerple) == sizeof(Enemy));

typedef void (*PurpleNerpleFunc)(PurpleNerple*);

static void PurpleNerple_Init(PurpleNerple* p);
static void PurpleNerple_Update(PurpleNerple* p);
static void PurpleNerple_Die(PurpleNerple* p);

const EnemyRoutine gPurpleNerpleRoutine = {
    [ENTITY_INIT] = (void*)PurpleNerple_Init,
    [ENTITY_UPDATE] = (void*)PurpleNerple_Update,
    [ENTITY_DIE] = (void*)PurpleNerple_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static void nop_08076140(PurpleNerple* p);
static void PurpleNerple_CheckFallOrRecoil(PurpleNerple* p);
static void PurpleNerple_CheckRecoil(PurpleNerple* p);
static void PurpleNerple_CheckRecoilWhileLit(PurpleNerple* p);
static void PurpleNerple_WaitElement(PurpleNerple* p);

static const PurpleNerpleFunc sPurpleNerpleUpdates1[10] = {
    PurpleNerple_WaitElement,
    PurpleNerple_CheckFallOrRecoil,
    PurpleNerple_CheckFallOrRecoil,
    nop_08076140,
    PurpleNerple_CheckRecoil,
    nop_08076140,
    PurpleNerple_CheckRecoilWhileLit,
    nop_08076140,
    nop_08076140,
    PurpleNerple_CheckRecoil,
};

static void PurpleNerple_Mode0(PurpleNerple* p);
static void PurpleNerple_Mode1(PurpleNerple* p);
static void PurpleNerple_Mode2(PurpleNerple* p);
void PurpleNerple_Mode3(PurpleNerple* p);
static void PurpleNerple_Mode4(PurpleNerple* p);
static void PurpleNerple_Mode5(PurpleNerple* p);
static void PurpleNerple_Mode6(PurpleNerple* p);
static void PurpleNerple_Mode7(PurpleNerple* p);
static void PurpleNerple_Mode8(PurpleNerple* p);
static void PurpleNerple_Mode9(PurpleNerple* p);

static const PurpleNerpleFunc sPurpleNerpleUpdates2[10] = {
    PurpleNerple_Mode0,
    PurpleNerple_Mode1,
    PurpleNerple_Mode2,
    PurpleNerple_Mode3,
    PurpleNerple_Mode4,
    PurpleNerple_Mode5,
    PurpleNerple_Mode6,
    PurpleNerple_Mode7,
    PurpleNerple_Mode8,
    PurpleNerple_Mode9,
};

static void PurpleNerple_Death0(PurpleNerple* p);
static void PurpleNerple_Death1(PurpleNerple* p);
static void PurpleNerple_Death2(PurpleNerple* p);
static void PurpleNerple_Death3(PurpleNerple* p);
static void PurpleNerple_Death4(PurpleNerple* p);
static void PurpleNerple_Mode8(PurpleNerple* p);

static const PurpleNerpleFunc sPurpleNerpleDeads[6] = {
    PurpleNerple_Death0,
    PurpleNerple_Death1,
    PurpleNerple_Death2,
    PurpleNerple_Death3,
    PurpleNerple_Death4,
    PurpleNerple_Mode8,
};

static const HitboxDef sPurpleNerpleHitboxDefs[] = {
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
     range : {PIXEL(0), -PIXEL(5), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(5), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(18), PIXEL(22), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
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
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(5), PIXEL(14), PIXEL(14)},
     },
};  // 0x08367138

static const Coords32 sPurpleNerpleElementCoord = {PIXEL(0), -PIXEL(8)};

static const u8 sPurpleNerpleInitModes[4] = {1, 3, 7, 0};

static const MotionID sPurpleNerpleMotions[9] = {
    MOTION(OM042_PURPLE_NERPLE, 17),
    MOTION(OM042_PURPLE_NERPLE, 18),
    MOTION(OM042_PURPLE_NERPLE, 17),
    MOTION(OM042_PURPLE_NERPLE, 13),
    MOTION(OM042_PURPLE_NERPLE, 14),
    MOTION(OM042_PURPLE_NERPLE, 15),
    MOTION(OM042_PURPLE_NERPLE, 16),
    MOTION(OM042_PURPLE_NERPLE, 17),
    MOTION(OM042_PURPLE_NERPLE, 18),
};  // 0x083671EC

// コンベアの上なら流され, 砂地獄なら沈み, そうでなければ近くの床に吸い付く
static void PurpleNerple_MoveWithFloor(PurpleNerple* p) {
  bool32 sink = FALSE;
  s32 n = Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(2));
  if (n != 0) {
    if (n < 0) {
      p->pos.x -= PIXEL(0.5);
      if (GetTileAttr(p->pos.x - PIXEL(2), p->pos.y + PIXEL(2)) & TATTR_ANTTRAP) sink = TRUE;
    } else {
      p->pos.x += PIXEL(0.5);
      if (GetTileAttr(p->pos.x + PIXEL(2), p->pos.y + PIXEL(2)) & TATTR_ANTTRAP) sink = TRUE;
    }
  } else {
    if (GetTileAttr(p->pos.x, p->pos.y + PIXEL(2)) & TATTR_ANTTRAP) sink = TRUE;
  }
  if (!sink) {
    if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(6))) {
      n = Collision_FindFloorY(p->pos.x, p->pos.y);
      n -= p->pos.y;
      if ((n > -PIXEL(4)) && (n < PIXEL(4))) p->pos.y += n;
    }
  } else {
    p->pos.y += PIXEL(0.5);
  }
}

// 機雷 parent に付くプロペラ (work[0] = 1) を作る
static void CreatePurpleNerplePropeller(PurpleNerple* parent, bool8 fromWormer) {
  PurpleNerple* p = (PurpleNerple*)AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_PURPLE_NERPLE);
    p->work[0] = 1;
    p->owner = (Entity*)parent;
    p->fromWormer = fromWormer;
  }
}

// 爆発した機雷 p の位置に割れた殻の左右の半分 (work[0] = 2) を作る
static void CreatePurpleNerpleShells(PurpleNerple* p) {
  s32 i;
  for (i = 0; i < 2; i++) {
    PurpleNerple* s = (PurpleNerple*)AllocEntityFirst(gEnemyHeaderPtr);
    if (s != NULL) {
      INIT_ENEMY_ROUTINE(s, ENEMY_PURPLE_NERPLE);
      s->work[0] = 2;
      s->work[1] = i;
      s->pos.x = p->pos.x;
      s->pos.y = p->pos.y;
      s->fromWormer = FALSE;
    }
  }
}

// Wormer が吐き出す殻の半分 (work[0] = 2, 左右はランダム) を (x, y) に速度 (dx, dy) で作る
void CreatePurpleNerpleShellFromWormer(s32 x, s32 y, s32 dx, s32 dy) {
  PurpleNerple* p = (PurpleNerple*)AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_PURPLE_NERPLE);
    p->work[0] = 2;
    p->work[1] = RANDOM(gRng) % 2;
    p->pos.x = x;
    p->pos.y = y;
    VELOCITY(p)->x = dx;
    VELOCITY(p)->y = dy;
    p->fromWormer = TRUE;
  }
}

// Wormer が呼ぶ機雷 (work[0] = 3) を画面の上の x に作る
void CreatePurpleNerpleFromWormer(Wormer* wormer, s32 x) {
  PurpleNerple* p = (PurpleNerple*)AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_PURPLE_NERPLE);
    p->work[0] = 3;
    p->pos.x = x;
    p->pos.y = CAM->pos.y - PIXEL(112);
    p->owner = (Entity*)wormer;
    p->wormerX = wormer->pos.x;
  }
}

static void PurpleNerple_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// 倒されたら倒れ方を決めて Die に回す, プロペラは機雷本体に壊されたことを伝える
static bool8 PurpleNerple_TryKill(PurpleNerple* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    switch (p->work[0]) {
      case 0: {
        if ((p->body).status & BODY_STATUS_SLASHED) {
          p->mode[1] = 1;
        } else if ((p->body).status & BODY_STATUS_RECOILED) {
          p->mode[1] = 5;
        } else {
          p->mode[1] = 0;
        }
        break;
      }
      case 1: {
        PurpleNerple* parent = (PurpleNerple*)p->owner;
        if (parent != NULL) parent->propellerLost = TRUE;
        p->mode[1] = 2;
        break;
      }
      case 2: {
        p->mode[1] = 4;
        break;
      }
    }
    PurpleNerple_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 凍っている間は 1 フレームだけ今のモードを進めて止める, プロペラを失った機雷は凍ったまま床の動きに乗る, リコイルロッドで突かれたら凍結を抜ける
static bool8 PurpleNerple_UpdateFrozen(PurpleNerple* p) {
  if (p->mode[1] != 8 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (p->work[0] != 1 && IsFrozen(p)) {
          (sPurpleNerpleUpdates1[p->mode[1]])(p);
          (sPurpleNerpleUpdates2[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if ((p->work[0] == 0 || p->work[0] == 3) && p->propellerLost) {
          PurpleNerple_MoveWithFloor(p);
          SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 4));
          UpdateSpriteAnimation(p);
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

// 機雷本体が属性攻撃を受けたら属性の効果を付けて Mode0 に移る, リコイルロッドなら Mode8 で吹き飛ぶ
static void PurpleNerple_ApplyElementHit(PurpleNerple* p) {
  if (p->work[0] == 0 && p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 8, p->mode[2] = 0;
    } else {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sPurpleNerpleElementCoord);
      if (p->elfx != NULL) p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

static void PurpleNerple_Init(PurpleNerple* p) {
  if (p->work[0] == 0) p->fromWormer = FALSE;
  if (p->work[0] == 3) {
    p->fromWormer = TRUE;
    p->work[0] = 0;
  }
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sPurpleNerpleInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  p->elfx = NULL;
  switch (p->work[0]) {
    case 0: {
      CreatePurpleNerplePropeller(p, p->fromWormer);
      if (FLAG(gSystemSaveData.flags, MOD_PURPLE_NERPLE) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
        INIT_BODY(p, sPurpleNerpleHitboxDefs, 8, NULL);
      } else {
        INIT_BODY(p, sPurpleNerpleHitboxDefs, 4, NULL);
      }
      p->propellerLost = FALSE;
      p->homeX = p->pos.x;
      break;
    }
    case 1: {
      INIT_BODY(p, sPurpleNerpleHitboxDefs, 2, PurpleNerple_OnHit);
      break;
    }
    case 2: {
      INIT_BODY(p, sPurpleNerpleHitboxDefs, 2, PurpleNerple_OnHit);
      break;
    }
  }
  PurpleNerple_Update(p);
}

// メットールモードでは Wormer のもの以外の部品は消える, Wormer が倒れたら覚えている Wormer を捨てる, 倒れたか, 属性攻撃, 凍結を見てから今のモードの処理をする
static void PurpleNerple_Update(PurpleNerple* p) {
  if (p->work[0] != 0 && !p->fromWormer && IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->work[0] == 0 && p->fromWormer && (p->owner)->mode[0] > ENTITY_UPDATE) p->owner = NULL;
  if (PurpleNerple_TryKill(p)) return;
  PurpleNerple_ApplyElementHit(p);
  if (PurpleNerple_UpdateFrozen(p)) return;
  (sPurpleNerpleUpdates1[p->mode[1]])(p);
  (sPurpleNerpleUpdates2[p->mode[1]])(p);
}

static void PurpleNerple_Die(PurpleNerple* p) {
  if (!p->fromWormer && IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sPurpleNerpleDeads[p->mode[1]])(p);
}

static void nop_08076140(PurpleNerple* _) {}

// プロペラを壊されたら Mode4 で落ち, リコイルロッドで突かれたら Mode8 で吹き飛ぶ
static void PurpleNerple_CheckFallOrRecoil(PurpleNerple* p) {
  if (p->propellerLost) p->mode[1] = 4, p->mode[2] = 0;
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 8, p->mode[2] = 0;
}

// リコイルロッドで突かれたら Mode8 で吹き飛ぶ
static void PurpleNerple_CheckRecoil(PurpleNerple* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 8, p->mode[2] = 0;
}

// 爆発待ちの間, リコイルロッドで突かれたら Mode8 で吹き飛ぶ (PurpleNerple_CheckRecoil と同じ中身)
static void PurpleNerple_CheckRecoilWhileLit(PurpleNerple* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 8, p->mode[2] = 0;
}

// 属性の効果が切れて凍結も解けたら, プロペラがあれば Mode2 で飛び, 無ければ Mode4 で落ちる
static void PurpleNerple_WaitElement(PurpleNerple* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[1]);
    if (!IsFrozen(p)) {
      if (p->propellerLost) {
        p->mode[1] = 4;
      } else {
        p->mode[1] = 2;
      }
      p->mode[2] = 0;
    }
  }
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 8, p->mode[2] = 0;
}

// 属性の効果を受けている間は落ちて床に乗る (プロペラを失っていたら床の動きにも乗る)
static void PurpleNerple_Mode0(PurpleNerple* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      if (p->propellerLost) {
        SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 4));
        p->work[2] = 0;
      } else {
        SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 2));
        p->work[2] = 1;
      }
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->propellerLost) {
        if (p->work[2]) {
          p->work[2] = 0;
          SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 4));
          UpdateSpriteAnimation(p);
        }
        PurpleNerple_MoveWithFloor(p);
      }
      if (!IsFrozen(p)) {
        s32 n;
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0 && n > -PIXEL(8)) {
          VELOCITY(p)->y = 0;
          p->pos.y += n;
        }
      }
      break;
    }
  }
}

// 画面の上に張り付いて待ち, 画面の内側に入ったら (Wormer のものはすぐ) ゼロの高さまで降りて Mode2 に移る
static void PurpleNerple_Mode1(PurpleNerple* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[1]);
      SET_FACING(p, p->pos.x < pZero2->pos.x);
      SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y = CAM->pos.y - PIXEL(112);
      if ((p->pos.x - (CAM->pos.x - PIXEL(120)) > PIXEL(32) && p->pos.x - (CAM->pos.x + PIXEL(120) - 1) < -PIXEL(32)) || p->fromWormer) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      VELOCITY(p)->y = PIXEL(3);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > pZero2->pos.y) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 上下に揺れながら横へ飛び, 出てきた場所から離れすぎたら上へ逃げる, Wormer のものは画面から離れたら消える
static void PurpleNerple_Mode2(PurpleNerple* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 2));
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(1.25);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(1.25) * 2 : 0;
      VELOCITY(p)->y = 0;
      UNK_COORD(p)->x = 0;
      UNK_COORD(p)->y = p->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->pos.x - p->homeX < -PIXEL(360) || p->pos.x - p->homeX > PIXEL(360)) {
        VELOCITY(p)->y -= 64;
        p->pos.y += VELOCITY(p)->y;
      } else {
        UNK_COORD(p)->x++;
        p->pos.x += VELOCITY(p)->x;
        // FAKEMATCH(staged-store)
        p->pos.y = UNK_COORD(p)->y;
        p->pos.y += SIN(UNK_COORD(p)->x * 256 / 76) * 24;
      }
      UpdateSpriteAnimation(p);
      if (p->fromWormer && Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// プロペラは見えない当たり判定として機雷本体に付いて回り, 本体が倒れたら Mode5 で見える姿になって飛び去る
// 残差は Mode5 へ移すときの 0 のレジスタだけ (原典は死んだ parent の r5 を使う, こちらは r1), if/else の向き, return で抜ける形, 分けた代入, parent の型は試済
// parent->mode[0] == ENTITY_EXIT の枝は > ENTITY_UPDATE に含まれて通らないが, 原典の命令にも cmp #4 で残っている
NON_MATCH void PurpleNerple_Mode3(PurpleNerple* p) {
#ifdef NONMATCHING_C
  PurpleNerple* parent = (PurpleNerple*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[3]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = parent->pos.x;
      p->pos.y = parent->pos.y;
      break;
    }
  }
  if (parent->mode[0] > ENTITY_UPDATE) {
    p->mode[1] = 5, p->mode[2] = 0;
  } else if (parent->mode[0] == ENTITY_EXIT) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
#else
  INCFUNC("asm/func/PurpleNerple_Mode3.inc");
#endif
}

// プロペラを失って落ち, 床に着いたら Mode6 で爆発を待つ (Wormer のものは Mode9 で流砂に流される), 深く埋まったら倒れる
static void PurpleNerple_Mode4(PurpleNerple* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        if (n > -PIXEL(8)) {
          p->pos.y += n;
          if (p->fromWormer) {
            p->mode[1] = 9;
          } else {
            p->mode[1] = 6;
          }
          p->mode[2] = 0;
        } else {
          SET_ENEMY_ROUTINE(p, ENTITY_DIE);
          p->mode[1] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 床に落ちた機雷は少し待ってから点滅し, 爆発して殻を左右に飛ばす, その間もコンベアに流され砂地獄に沈む
static void PurpleNerple_Mode6(PurpleNerple* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 4));
      p->work[2] = 100;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 60;
      SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 3;
        CreatePurpleNerpleShells(p);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  n = Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(2));
  if (n != 0) {
    if (n < 0) {
      p->pos.x -= PIXEL(0.5);
      if (GetTileAttr(p->pos.x - PIXEL(2), p->pos.y + PIXEL(2)) & TATTR_ANTTRAP) p->work[3] = 1;
    } else {
      p->pos.x += PIXEL(0.5);
      if (GetTileAttr(p->pos.x + PIXEL(2), p->pos.y + PIXEL(2)) & TATTR_ANTTRAP) p->work[3] = 1;
    }
  } else {
    if (GetTileAttr(p->pos.x, p->pos.y + PIXEL(2)) & TATTR_ANTTRAP) p->work[3] = 1;
  }
  if (p->work[3] == 0) {
    VELOCITY(p)->y += PIXEL(0.25);
    if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
    p->pos.y += VELOCITY(p)->y;
    n = Collision_PushOutUp(p->pos.x, p->pos.y);
    if (n < 0) {
      p->pos.y += n;
      VELOCITY(p)->y = 0;
    }
  } else {
    p->pos.y += PIXEL(0.5);
  }
}

// 機雷本体を失ったプロペラは上へ飛び去り, 画面から離れたら消える
static void PurpleNerple_Mode5(PurpleNerple* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      VELOCITY(p)->y = 0;
      Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y -= 32;
      if (VELOCITY(p)->y < -PIXEL(7)) VELOCITY(p)->y = -PIXEL(7);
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

// 割れた殻の半分は左右に跳ねて落ち, 何かに当たったら Death4 で砕ける
static void PurpleNerple_Mode7(PurpleNerple* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[4]);
      SetSpriteAnimation(p, p->work[1] == 0 ? MOTION(OM042_PURPLE_NERPLE, 6) : MOTION(OM042_PURPLE_NERPLE, 7));
      if (!p->fromWormer) {
        // IDIOM(plus-minus-n)
        VELOCITY(p)->x = p->work[1] * PIXEL(2.4) - PIXEL(1.2);
        VELOCITY(p)->y = -PIXEL(4.875);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 4;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// リコイルロッドで突かれたらゼロから離れる向きに吹き飛び, 壁か床か何かに当たったら倒れる
static void PurpleNerple_Mode8(PurpleNerple* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[6]);
      if (p->propellerLost) {
        SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 4));
      } else {
        SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 2));
      }
      VELOCITY(p)->x = p->pos.x - pZero2->pos.x;
      VELOCITY(p)->y = p->pos.y - (pZero2->pos.y + PIXEL(24));
      n = (VELOCITY(p)->x >> 8) * (VELOCITY(p)->x >> 8);
      n += (VELOCITY(p)->y >> 8) * (VELOCITY(p)->y >> 8);
      n = Sqrt(n) << 8;
      if (n != 0) {
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / n;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / n;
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
      if (p->propellerLost) {
        SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 4));
      } else {
        SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 2));
      }
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x < 0) {
        n = Collision_PushOutRight(p->pos.x, p->pos.y);
        if (n > 0) {
          p->pos.x += n;
          PurpleNerple_Death0(p);
          break;
        }
      } else {
        n = Collision_PushOutLeft(p->pos.x, p->pos.y);
        if (n < 0) {
          p->pos.x += n;
          PurpleNerple_Death0(p);
          break;
        }
      }
      if ((p->body).status & BODY_STATUS_HIT) {
        PurpleNerple_Death0(p);
        break;
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) {
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0) {
          p->pos.y += n;
          PurpleNerple_Death0(p);
        }
      }
      break;
    }
  }
}

// Wormer 戦で砂地に落ちたら Wormer の方へ流され, 手前で沈み切ったら Wormer に知らせて消える
static void PurpleNerple_Mode9(PurpleNerple* p) {
  Wormer* wormer = (Wormer*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPurpleNerpleHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += PIXEL(0.5);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      if (p->pos.x > p->wormerX - PIXEL(16)) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += PIXEL(0.5);
      p->pos.y += PIXEL(0.5);
      if (--p->work[2] == 0) {
        if (wormer != NULL) wormer->swallowedNerple = TRUE;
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

// 倒されたら煙と破片を出し, アイテム, スコア, ディスクの判定をして消える (Wormer のものは破片の飛び方が違う)
static void PurpleNerple_Death0(PurpleNerple* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  if (p->fromWormer) {
    FUN_080b7ffc((Entity*)p, &c, (MotionID*)sPurpleNerpleMotions, 3);
  } else {
    FUN_080b7f70((Entity*)p, &c, (MotionID*)sPurpleNerpleMotions, 3);
  }
  TryDropItem(3, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたら斬られた姿の破片を飛ばし, 落ちながら滑って 24 フレームか何かに当たったら Death0 で倒れる
static void PurpleNerple_Death1(PurpleNerple* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = pZero2->pos.x - p->pos.x > 0;
      SET_FACING(p, isRight);
      p->pos.x -= isRight * PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM042_PURPLE_NERPLE, 12));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      // FAKEMATCH(plus-minus-n)
      c.x = PIXEL(0.375);
      c.x -= isRight * PIXEL(0.75);
      c.y = PIXEL(0.375);
      VELOCITY(p)->x = c.x >> 1;
      if (p->fromWormer) {
        FUN_080b857c((Entity*)p, &p->pos, &c, 64, (MotionID*)&sPurpleNerpleMotions[3], 24);
      } else {
        FUN_080b84f4((Entity*)p, &p->pos, &c, 64, (MotionID*)&sPurpleNerpleMotions[3], 24);
      }
      p->work[2] = 24;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y)) PurpleNerple_Death0(p);
      break;
    }
  }
}

// 壊されたプロペラが煙と破片を出して消える
static void PurpleNerple_Death2(PurpleNerple* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)&sPurpleNerpleMotions[4], 3);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 爆発待ちが終わって自分で爆発し, 煙を出して消える
static void PurpleNerple_Death3(PurpleNerple* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(8);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 殻の破片が何かに当たって, 煙と細かい破片を出して消える
static void PurpleNerple_Death4(PurpleNerple* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y;
  CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)&sPurpleNerpleMotions[7], 2);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}
