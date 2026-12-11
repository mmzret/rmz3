#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/debris.h"
#include "world.h"

typedef struct ChildreObj {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 areaCenterX;    // 0xB4
  s32 floorY;         // 0xB8
  u8 unk_bc[8];       // 0xBC
} ChildreObj;
static_assert(sizeof(ChildreObj) == sizeof(Enemy));

typedef void (*ChildreObjFunc)(ChildreObj*);

static const HitboxDef sChildreObjHitboxDefs[2 * 4];
static const u8 sChildreObjInitModes[4];

static void ChildreObj_Init(ChildreObj* p);
static void ChildreObj_Update(ChildreObj* p);
static void ChildreObj_Die(ChildreObj* p);

const EnemyRoutine gChildreObjRoutine = {
    [ENTITY_INIT] = (void*)ChildreObj_Init,
    [ENTITY_UPDATE] = (void*)ChildreObj_Update,
    [ENTITY_DIE] = (void*)ChildreObj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

// スプリットマインの爆弾を1つ作成
void CreateSplitMineBomb(s32 x, s32 y) {
  ChildreObj* p;

  CreateChildreSplash(x, y);
  p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CHILDRE_OBJ);
    p->work[0] = 0;
    p->pos.x = x;
    p->pos.y = y;
  }
}

// スプリットマインを爆発させて破片にさせる
void ExplodeSplitMine(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < 3; i++) {
    ChildreObj* p = AllocEntityFirst(gEnemyHeaderPtr);
    if (p != NULL) {
      INIT_ENEMY_ROUTINE(p, ENEMY_CHILDRE_OBJ);
      p->work[0] = 1;
      p->work[1] = i;
      p->pos.x = x;
      p->pos.y = y;
      VELOCITY(p)->x = Q8_MUL(COS(182 + i * 10), PIXEL(1.5));
      VELOCITY(p)->y = -Q8_MUL(SIN(182 + i * 10), PIXEL(1.5));
    }
  }
}

void CreateChildreScrewIce(s32 x, s32 y, u8 n) {
  ChildreObj* p;

  CreateChildreSplash(x, y);
  p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CHILDRE_OBJ);
    p->work[0] = 2;
    p->pos.x = x;
    p->pos.y = y;
    p->work[2] = n;
  }
}

void CreateChildreMissile(s32 x, s32 y, u8 n) {
  ChildreObj* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CHILDRE_OBJ);
    p->work[0] = 3;
    p->pos.x = x;
    p->pos.y = y;
    p->work[2] = n;
  }
}

static void ChildreObj_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  // NOP
  return;
}

static bool8 ChildreObj_CheckDeath(ChildreObj* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = p->work[0];
    ChildreObj_Die(p);
    return TRUE;
  }
  return FALSE;
}

// 種類 (work[0]) ごとの当たり判定を付けて最初の更新をする
static void ChildreObj_Init(ChildreObj* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sChildreObjInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  switch (p->work[0]) {
    case 0: {
      INIT_BODY(p, &sChildreObjHitboxDefs[0], 6, NULL);
      break;
    }
    case 1: {
      INIT_BODY(p, &sChildreObjHitboxDefs[2], 6, NULL);
      break;
    }
    case 2: {
      INIT_BODY(p, &sChildreObjHitboxDefs[4], 7, NULL);
      break;
    }
    case 3: {
      INIT_BODY(p, &sChildreObjHitboxDefs[6], 6, NULL);
      break;
    }
  }
  HitboxBody_SetOnHit(ChildreObj_OnHit, &p->body);
  ChildreObj_Update(p);
}

static void nop_080739a8(ChildreObj* p);

void ChildreObj_Mode0(ChildreObj* p);
void ChildreObj_Mode1(ChildreObj* p);
void ChildreObj_Mode2(ChildreObj* p);
void ChildreObj_Mode3(ChildreObj* p);

static void ChildreObj_Update(ChildreObj* p) {
  static const ChildreObjFunc sChildreObjUpdates1[4] = {
      nop_080739a8,
      nop_080739a8,
      nop_080739a8,
      nop_080739a8,
  };
  static const ChildreObjFunc sChildreObjUpdates2[4] = {
      ChildreObj_Mode0,
      ChildreObj_Mode1,
      ChildreObj_Mode2,
      ChildreObj_Mode3,
  };

  bool8 isDead = ChildreObj_CheckDeath(p);
  if (!isDead) {
    (sChildreObjUpdates1[p->mode[1]])(p);
    (sChildreObjUpdates2[p->mode[1]])(p);
  }
}

void ChildreObj_Death0(ChildreObj* p);
void ChildreObj_Death1(ChildreObj* p);
void ChildreObj_Death2(ChildreObj* p);
void ChildreObj_Death3(ChildreObj* p);

static void ChildreObj_Die(ChildreObj* p) {
  static const ChildreObjFunc sChildreObjDeads[4] = {
      ChildreObj_Death0,
      ChildreObj_Death1,
      ChildreObj_Death2,
      ChildreObj_Death3,
  };
  (sChildreObjDeads[p->mode[1]])(p);
}

static void nop_080739a8(ChildreObj* p) {
  // nop
  return;
}

static const HitboxDef sChildreObjHitboxDefs[2 * 4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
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
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 4,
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
};

static const u8 sChildreObjInitModes[4] = {0, 1, 2, 3};

static const MotionID sChildreObjMotions[8] = {
    MOTION(OM036_UNK, 8),
    MOTION(OM036_UNK, 7),
    MOTION(OM036_UNK, 6),
    MOTION(OM036_UNK, 5),
    MOTION(OM036_UNK, 4),
    MOTION(OM036_UNK, 11),
    MOTION(OM036_UNK, 10),
    MOTION(OM036_UNK, 9),
};  // 0x08366DF8

static const s8 s8_ARRAY_ARRAY_08366e08[8][2] = {
    {-6, 0 },
    {-4, 4 },
    {0,  6 },
    {4,  4 },
    {6,  0 },
    {4,  -4},
    {0,  -6},
    {-4, -4},
};  // 0x08366E08

static const s32 s32_08366e18 = MOTION(OM036_UNK, 12);  // 0x08366E18

// スプリットマインの爆弾, 64 フレーム後に 3 つの破片に分かれて消える
void ChildreObj_Mode0(ChildreObj* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 64;
      SetSpriteAnimation(p, MOTION(OM036_UNK, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        ExplodeSplitMine(p->pos.x, p->pos.y);
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = p->work[0];
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// スプリットマインの破片, 決まった速度で飛び, 壁に当たったら消える
void ChildreObj_Mode1(ChildreObj* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM036_UNK, 1) + p->work[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = p->work[0];
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// スクリューアイス, work[2] の向きにまっすぐ飛び, 壁に当たったら壊れる
void ChildreObj_Mode2(ChildreObj* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Rotatable(p);
      p->angle = 0x80 - p->work[2];
      SetSpriteAnimation(p, MOTION(OM037_EAR_SHOT, 2));
      VELOCITY(p)->x = Q8_MUL(COS(p->work[2]), PIXEL(2.5));
      VELOCITY(p)->y = -Q8_MUL(SIN(p->work[2]), PIXEL(2.5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = p->work[0];
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// チルドレのミサイル, 跳ね上がって海に落ちたら, ゼロの高さへ寄りながら横に進み, 部屋の外に出るか当たったら壊れる, 進む向きで絵を変えて泡を出す
// 保留: 命令数は一致 (265 vs 266), 残差はレジスタ割当だけ, Sqrt の結果 << 8 が r1 経由になる, 目標 vy の * 2 と範囲判定の引き算の行き先, 末尾の dy が違う
// dx, dy, angle, i を関数先頭に置くと case 3 の前半が一致した, len を変数にする / 外す, vy や ofs を別変数にするのは試済
NON_MATCH void ChildreObj_Mode3(ChildreObj* p) {
#ifdef NONMATCHING_C
  s32 dx, dy;
  u8 angle, i;
  switch (p->mode[2]) {
    case 0: {
      p->work[3] = 0;
      p->areaCenterX = ((p->pos.x / PIXEL(240)) * PIXEL(240)) + PIXEL(120);
      p->floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
      SetSpriteAnimation(p, MOTION(OM036_UNK, 6));
      UpdateSpriteAnimation(p);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[2] * PIXEL(2) - PIXEL(1);
      VELOCITY(p)->y = -PIXEL(4);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0 && p->pos.y > gWorld.sea) p->mode[2]++;
      break;
    }
    case 2: {
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[2] * PIXEL(4) - PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 y, len;
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      dx = pZero2->pos.x - p->pos.x;
      y = p->pos.y + PIXEL(24);
      dy = pZero2->pos.y - y;
      len = PIXEL(Sqrt((dx >> 8) * (dx >> 8) + (dy >> 8) * (dy >> 8)));
      dy = (dy * PIXEL(1)) / len * 2;
      VELOCITY(p)->y += (dy - VELOCITY(p)->y) / 8;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += Q8_MUL(VELOCITY(p)->y, PIXEL(1.75));
      if (p->pos.y < gWorld.sea) p->pos.y = gWorld.sea;
      if (p->pos.y > p->floorY) p->pos.y = p->floorY;
      dx = p->areaCenterX - p->pos.x;
      if (!((dx >= -PIXEL(104)) && (dx <= PIXEL(104))) || ((p->body).status & BODY_STATUS_HIT)) {
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        p->mode[1] = p->work[0];
      }
      break;
    }
  }
  {
    dx = p->pos.x - UNK_COORD(p)->x;
    dy = UNK_COORD(p)->y - p->pos.y;
    angle = ArcTan2(dx, dy) >> 8;
    i = (u8)(angle + 16) >> 5;
    GotoSpriteAnimation(p, sChildreObjMotions[i], (p->motion).cmdIdx, (p->motion).duration);
    UpdateSpriteAnimation(p);
    p->work[3]++;
    if (p->work[3] % 6 == 0) {
      Coords32 c, d;
      c.x = p->pos.x + (s8_ARRAY_ARRAY_08366e08[i][0] << 8);
      c.y = p->pos.y + (s8_ARRAY_ARRAY_08366e08[i][1] << 8);
      d.x = 0, d.y = 0;
      FUN_080b834c((Entity*)p, &c, &d, 0, (MotionID*)&s32_08366e18, 15);
    }
  }
#else
  INCFUNC("asm/func/ChildreObj_Mode3.inc");
#endif
}

// 当たり判定を消して煙を出し, 爆発音を鳴らして消える
void ChildreObj_Death0(ChildreObj* p) {
  CreateChildreSplash(p->pos.x, p->pos.y);
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
  PlaySound(SE_ENEMY_EXPLODE);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 当たり判定を消して煙を出して消える
void ChildreObj_Death1(ChildreObj* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 氷が割れる音を鳴らして破片を出し, 当たり判定を消して消える
void ChildreObj_Death2(ChildreObj* p) {
  PlaySound(SE_ICE_BREAK);
  CreateChildreIceShards(p->pos.x, p->pos.y);
  EXIT_BODY(p);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 当たり判定を消して煙を出して消え, 爆発音を鳴らす
void ChildreObj_Death3(ChildreObj* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  PlaySound(SE_UNK_35);
}
