#include "camera.h"
#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Seimeran {
  HITBOX_ENTITY_HDR;  // 0x00
  struct {
    Entity* elfx;                // 0xB4, Element Effect
    struct Seimeran* clones[2];  // 0xB8, 根 (SEIMERAN_ROOT) が生やした分身
    u8 stage;                    // 0xC0, 伸びた段階 (0..12), 12 で伸びきる
  } props;                       // 0xB4
} Seimeran;
static_assert(sizeof(Seimeran) == sizeof(Enemy));

typedef void (*SeimeranFunc)(Seimeran*);

// Entity.work[0]
enum {
  SEIMERAN_ROOT,
  SEIMERAN_CLONE,
  SEIMERAN_SEED,
};

static const Coords32 sSeimeranElementCoord;
static const u8 sSeimeranInitModes[3];
static const u8 sSeimeranHitboxDefIdxs[16];
static const HitboxDef sSeimeranHitboxDefs[15];

void FUN_080b834c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

void Seimeran_Init(Seimeran*);
void Seimeran_Update(Seimeran*);
void Seimeran_Die(Seimeran*);

const EnemyRoutine gSeimeranRoutine = {
    [ENTITY_INIT] = (void*)Seimeran_Init,
    [ENTITY_UPDATE] = (void*)Seimeran_Update,
    [ENTITY_DIE] = (void*)Seimeran_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x0808F27C
static Seimeran* CreateClone(Entity* q, s32 x, s32 y, u8 idx) {
  Seimeran* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_SEIMERAN);
    p->work[0] = SEIMERAN_CLONE;
    UNK_COORD(p)->x = x;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = idx;
    p->owner = (void*)q;
  }
  return p;
}

// 0x0808F2E4
static void CreateSeed(s32 x, s32 y, u8 idx) {
  Seimeran* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_SEIMERAN);
    p->work[0] = SEIMERAN_SEED;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = idx;
  }
}

// 0x0808F344
static void Seimeran_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

// 0x0808F348
static bool8 FUN_0808f348(Seimeran* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if ((p->work[0] != SEIMERAN_SEED) && ((p->body).status & BODY_STATUS_SLASHED) && ((p->props).stage > 9)) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    Seimeran_Die(p);
    return TRUE;
  }
  return FALSE;
}

void nop_0808f728(Seimeran*);
void Seimeran_WaitElementEnd(Seimeran*);

static const SeimeranFunc sSeimeranUpdates1[8] = {
    Seimeran_WaitElementEnd,
    nop_0808f728,
    nop_0808f728,
    nop_0808f728,
    nop_0808f728,
    nop_0808f728,
    nop_0808f728,
    nop_0808f728,
};  // 0x083693D4

void Seimeran_Mode0(Seimeran*);
void Seimeran_Mode1(Seimeran*);
void Seimeran_Mode2(Seimeran*);
void Seimeran_Mode3(Seimeran*);
void Seimeran_Mode4(Seimeran*);
void Seimeran_Mode5(Seimeran*);
void Seimeran_Mode6(Seimeran*);
void Seimeran_Mode7(Seimeran*);

static const SeimeranFunc sSeimeranUpdates2[8] = {
    Seimeran_Mode0,
    Seimeran_Mode1,
    Seimeran_Mode2,
    Seimeran_Mode3,
    Seimeran_Mode4,
    Seimeran_Mode5,
    Seimeran_Mode6,
    Seimeran_Mode7,
};  // 0x083693F4

// 0x0808F3A8
static bool8 FUN_0808f3a8(Seimeran* p) {
  if ((p->work[0] != SEIMERAN_SEED) && (p->props).elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sSeimeranUpdates1[p->mode[1]])(p);
          (sSeimeranUpdates2[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if (IsFrozen(p)) return TRUE;
        p->mode[3] = 0;
        break;
      }
    }
  }
  return FALSE;
}

// 0x0808F424
static void FUN_0808f424(Seimeran* p) {
  if ((p->props).elfx == NULL && (p->work[0] != SEIMERAN_SEED) && (p->mode[1] != 5) && (p->mode[1] != 6) && ((p->body).status & BODY_STATUS_WHITE)) {
    (p->props).elfx = Element_ApplyEffect(0, (HitboxEntity*)p, &sSeimeranElementCoord);
    if ((p->props).elfx != NULL) {
      p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

void Seimeran_Init(Seimeran* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sSeimeranInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (p->work[0] == SEIMERAN_SEED) {
    INIT_BODY(p, sSeimeranHitboxDefs, 4, NULL);
  } else {
    INIT_BODY(p, sSeimeranHitboxDefs, 6, NULL);
  }
  HitboxBody_SetOnHit(Seimeran_OnHit, &p->body);
  (p->props).elfx = NULL;
  if (p->work[0] == SEIMERAN_ROOT) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    (p->props).clones[0] = NULL;
    (p->props).clones[1] = NULL;
  }
  (p->props).stage = 0;
  Seimeran_Update(p);
}

// キーナイト系やメットール化のエルフ, 画面からの距離で消え, 根は消えた分身を, 分身は消えた根を忘れる
// 残差は IS_METTAUR の値 (原典 r3) と根のポインタ (原典 r5) のレジスタの入れ替わりのみ, 原典は根が NULL のときの EXIT_BODY の 0 に根のレジスタを使う (最後の EXIT_BODY も FUN_0808f3a8 の戻り値 r5 を 0 に使い, 尾が相乗りする)
// 根をローカルにしない, 関数スコープで宣言, ブロックスコープで宣言, 条件の向きを逆にする, IS_METTAUR をローカルに置く, else if の連鎖は試済
NON_MATCH void Seimeran_Update(Seimeran* p) {
#ifdef NONMATCHING_C
  if (FLAG(gRunProgress.progress.flags, ARMOR_ELF_ENABLED)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->work[0] == SEIMERAN_ROOT) {
    if ((p->props).clones[0] != NULL && (p->props).clones[0]->mode[0] > ENTITY_UPDATE) (p->props).clones[0] = NULL;
    if ((p->props).clones[1] != NULL && (p->props).clones[1]->mode[0] > ENTITY_UPDATE) (p->props).clones[1] = NULL;
    if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
  } else {
    if (IS_METTAUR) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if (p->work[0] == SEIMERAN_CLONE) {
      Entity* root = p->owner;
      if (root == NULL) {
        if (Camera_GetDistance(CAM, &p->pos) > PIXEL(16)) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
          return;
        }
      } else if (root->mode[0] > ENTITY_UPDATE) {
        p->owner = NULL;
      }
    }
  }
  if (FUN_0808f348(p)) return;
  FUN_0808f424(p);
  if (FUN_0808f3a8(p)) return;
  (sSeimeranUpdates1[p->mode[1]])(p);
  (sSeimeranUpdates2[p->mode[1]])(p);
  if (p->work[0] == SEIMERAN_CLONE && Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
#else
  INCFUNC("asm/func/Seimeran_Update.inc");
#endif
}

void Seimeran_Death0(Seimeran*);
void Seimeran_Death1(Seimeran*);

void Seimeran_Die(Seimeran* p) {
  static const SeimeranFunc sSeimeranDeads[2] = {
      Seimeran_Death0,
      Seimeran_Death1,
  };  // 0x08369414

  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sSeimeranDeads[p->mode[1]])(p);
}

void nop_0808f728(Seimeran* p) {}

// 属性エフェクトが消えたら当たり判定を戻し, 動けるようになっていれば元の行動に戻る
void Seimeran_WaitElementEnd(Seimeran* p) {
  if ((p->props).elfx == NULL || Element_IsEffectDone((p->props).elfx)) {
    (p->props).elfx = NULL;
    if ((p->props).stage == 12) {
      Hitbox_SetDefs(&p->body, &sSeimeranHitboxDefs[11]);
    } else {
      Hitbox_SetDefs(&p->body, &sSeimeranHitboxDefs[sSeimeranHitboxDefIdxs[(p->props).stage]]);
    }
    if (!IsFrozen(p)) {
      if ((p->props).stage == 12) {
        p->mode[1] = 2, p->mode[2] = 0;
      } else {
        p->mode[1] = 1, p->mode[2] = 3;
      }
    }
  }
}

// 属性エフェクト (elfx) がかかっている間, 伸びた段階に合わせた見た目と当たり判定で止まる
void Seimeran_Mode0(Seimeran* p) {
  if (p->mode[2] == 0) {
    if ((p->props).stage == 12) {
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 0));
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sSeimeranHitboxDefs[12]);
    } else {
      GotoSpriteAnimation(p, MOTION(OM119_SEIMERAN, 1), (p->props).stage, 3);
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sSeimeranHitboxDefs[sSeimeranHitboxDefIdxs[(p->props).stage] + 1]);
    }
    p->mode[2]++;
  }
}

// 少し待ってから伸びていき, アニメーションのコマに合わせて段階と当たり判定を更新する
void Seimeran_Mode1(Seimeran* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sSeimeranHitboxDefs[1]);
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      Hitbox_SetDefs(&p->body, &sSeimeranHitboxDefs[sSeimeranHitboxDefIdxs[(p->motion).cmdIdx]]);
      (p->props).stage = (p->motion).cmdIdx;
      break;
    }
  }
}

void Seimeran_Mode2(Seimeran* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sSeimeranHitboxDefs[11]);
      p->work[2] = 160;
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 0));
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

// 伸びきったら分身を 2 つ生やし, すでに分身がいれば (または分身なら) 種を 2 つ飛ばす
void Seimeran_Mode3(Seimeran* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_103);
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      if ((p->props).clones[0] == NULL && (p->props).clones[1] == NULL && p->work[0] == SEIMERAN_ROOT) {
        (p->props).clones[0] = CreateClone((Entity*)p, p->pos.x, p->pos.y - PIXEL(28), 0);
        (p->props).clones[1] = CreateClone((Entity*)p, p->pos.x, p->pos.y - PIXEL(28), 1);
      } else {
        PlaySound(SE_ENEMY_BOMB);
        CreateSeed(p->pos.x, p->pos.y - PIXEL(28), 0);
        CreateSeed(p->pos.x, p->pos.y - PIXEL(28), 1);
      }
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      break;
    }
  }
}

void Seimeran_Mode4(Seimeran* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_103);
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 4));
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

// 分身 (SEIMERAN_CLONE) として生まれ, 跳び上がってから落ちる
void Seimeran_Mode5(Seimeran* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sSeimeranHitboxDefs[1]);
      SET_FACING(p, p->work[2]);
      p->work[3] = Sqrt(PIXEL(2));
      VELOCITY(p)->y = -(p->work[3] * PIXEL(0.25));
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[3] == 0) {
        p->mode[1] = 6, p->mode[2] = 0;
      }
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 分身が左右に跳ねながら落ち, 地面に着いたら根を張って伸び始める (Seimeran_Mode1)
void Seimeran_Mode6(Seimeran* p) {
  s32 dx, dy;
  switch (p->mode[2]) {
    case 0: {
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[2] * PIXEL(2) - PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      break;
    }
  }

  p->pos.x += VELOCITY(p)->x;
  if (VELOCITY(p)->x > 0) {
    dx = Collision_PushOutLeft(p->pos.x + PIXEL(6), p->pos.y);
    if (dx < 0) p->pos.x += dx;
  } else {
    dx = Collision_PushOutRight(p->pos.x - PIXEL(6), p->pos.y);
    if (dx > 0) p->pos.x += dx;
  }

  VELOCITY(p)->y += 21;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  p->pos.y += VELOCITY(p)->y;
  dy = Collision_PushOutUp(p->pos.x, p->pos.y);
  if (dy < 0) {
    p->pos.y += dy;
    p->mode[1] = 1, p->mode[2] = 0;
  }

  // 生まれた位置から左右 44 ピクセルより外には出ない
  if (p->pos.x < UNK_COORD(p)->x - PIXEL(44)) {
    p->pos.x = UNK_COORD(p)->x - PIXEL(44);
  } else if (p->pos.x > UNK_COORD(p)->x + PIXEL(44)) {
    p->pos.x = UNK_COORD(p)->x + PIXEL(44);
  }
}

// 種 (SEIMERAN_SEED) として左右に放物線を描いて飛び, 地形に当たったら消える
void Seimeran_Mode7(Seimeran* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sSeimeranHitboxDefs[13]);
      SET_FACING(p, p->work[2]);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[2] * PIXEL(3) - PIXEL(1.5);
      p->work[3] = Sqrt(PIXEL(2));
      VELOCITY(p)->y = -(p->work[3] * PIXEL(0.25));
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(7)) != 0) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = 0;
      }
      break;
    }
  }
}

// 煙を出して消える, 種でなければアイテムとディスクを落とす
void Seimeran_Death0(Seimeran* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y;
  if (p->work[0] != SEIMERAN_SEED) c.y -= PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  if (p->work[0] != SEIMERAN_SEED) {
    PlaySound(SE_ENEMY_EXPLODE);
    TryDropItem(2, &p->pos);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
  } else {
    PlaySound(SE_UNK_35);
  }
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

static const MotionID sSeimeranMotions[1];

// 斬られたとき, ゼロの方を向いて斬られた姿になり, 破片を飛ばしてから消える (Seimeran_Death0)
void Seimeran_Death1(Seimeran* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = (pZero2->pos.x - p->pos.x > 0);
      SET_FACING(p, isRight);
      p->pos.x -= isRight * PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM119_SEIMERAN, 6));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      {
        // 破片を飛ばす速さ, ゼロと反対の向きへ飛ばす
        s32 speed = PIXEL(0.375);
        c.x = speed - isRight * PIXEL(0.75);
        c.y = speed;
      }
      FUN_080b834c((Entity*)p, &p->pos, &c, 0, (MotionID*)sSeimeranMotions, 24);
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) Seimeran_Death0(p);
      break;
    }
  }
}

static const HitboxDef sSeimeranHitboxDefs[15] = {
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
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(7), PIXEL(18), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(7), PIXEL(15), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(9), PIXEL(18), PIXEL(21)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(9), PIXEL(15), PIXEL(21)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(11), PIXEL(18), PIXEL(25)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(11), PIXEL(15), PIXEL(25)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(13), PIXEL(18), PIXEL(29)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(13), PIXEL(15), PIXEL(29)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(16), PIXEL(18), PIXEL(35)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(15), PIXEL(35)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(17), PIXEL(18), PIXEL(38)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(17), PIXEL(15), PIXEL(38)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(15), PIXEL(15)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(15), PIXEL(15)},
     },
};  // 0x0836941C

static const u8 sSeimeranHitboxDefIdxs[16] = {1, 1, 3, 3, 5, 5, 7, 7, 9, 9, 11, 11, 11, 0, 0, 0};  // 0x08369584

static const Coords32 sSeimeranElementCoord = {PIXEL(0), -PIXEL(8)};  // 0x08369594

static const u8 sSeimeranInitModes[3] = {1, 5, 7};

static const MotionID sSeimeranMotions[1] = {
    MOTION(OM119_SEIMERAN, 5),
};  // 0x083695A0
