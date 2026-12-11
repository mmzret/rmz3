#include "bg.h"
#include "boss/pantheon_aqua_mod.h"
#include "enemy.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "hitbox.h"
#include "intr.h"
#include "memory.h"
#include "palette.h"
#include "palette_animation.h"
#include "player.h"
#include "random.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "window.h"
#include "world.h"

// 0x34 (spr) は種類で使い方が違う, 種類 2 (なぎ払いレーザーの窓) は USE_COMMON_OAM_RENDERER を落として描画タスク (RenderData) として使い, ほかは Sprite
// 同じ型に両方があるので ENTITY_RENDER_TASK にはしていない (保留)
typedef struct PantheonAquaModObj {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 drawStart;       // 0xB4, なぎ払いレーザーの扇の描く範囲の始めの角度 (向きを反映したもの)
  u8 drawEnd;         // 0xB5, 同じく終わりの角度
  u8 tailAngle;       // 0xB6, 扇の根元側 (追いかけてくる側) の角度
  u8 headAngle;       // 0xB7, 扇の先頭の角度
  s32 grabDx;         // 0xB8, つかんだゼロの手からの x
  s32 grabDy;         // 0xBC, つかんだゼロの手からの y
  u8 unk_c0[4];       // 0xC0
} PantheonAquaModObj;
static_assert(sizeof(PantheonAquaModObj) == sizeof(Enemy));

typedef void (*PantheonAquaModObjFunc)(PantheonAquaModObj*);

void PantheonAquaModObj_Init(PantheonAquaModObj* p);
void PantheonAquaModObj_Update(PantheonAquaModObj* p);
void PantheonAquaModObj_Die(PantheonAquaModObj* p);

const EnemyRoutine gPantheonAquaModObjRoutine = {
    [ENTITY_INIT] = (void*)PantheonAquaModObj_Init,
    [ENTITY_UPDATE] = (void*)PantheonAquaModObj_Update,
    [ENTITY_DIE] = (void*)PantheonAquaModObj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void createPAquaModRubble(s32 x) {
  PantheonAquaModObj* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA_MOD_OBJ);
    p->work[0] = 8;
    p->pos.x = x;
  }
}

void CreatePAquaModElecFlash(Entity* e) {
  PantheonAquaModObj* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA_MOD_OBJ);
    p->work[0] = 6;
    p->pos.x = e->pos.x, p->pos.y = e->pos.y;
    p->owner = (void*)e;
  }
}

void CreateSweepLaserHit(Entity* e) {
  PantheonAquaModObj* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA_MOD_OBJ);
    p->work[0] = 3;
    p->owner = (void*)e;
  }
}

void CreatePAquaModCapturedAqua(Entity* e) {
  PantheonAquaModObj* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA_MOD_OBJ);
    p->work[0] = 0;
    p->pos.x = e->pos.x, p->pos.y = e->pos.y;
    p->owner = (void*)e;
  }
}

void CreatePAquaModDarkElf(Entity* e) {
  PantheonAquaModObj* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA_MOD_OBJ);
    p->work[0] = 1;
    p->pos.x = e->pos.x, p->pos.y = e->pos.y;
    p->owner = (void*)e;
  }
}

void createLaserSign2(Entity* e) {
  PantheonAquaModObj* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA_MOD_OBJ);
    p->work[0] = 2, p->work[1] = 1;
    p->pos.x = e->pos.x, p->pos.y = e->pos.y - PIXEL(12);
    p->owner = (void*)e;
  }
}

void createSweepLaserSign(Entity* e) {
  PantheonAquaModObj* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA_MOD_OBJ);
    p->work[0] = 2, p->work[1] = 1;
    p->pos.x = e->pos.x, p->pos.y = e->pos.y - PIXEL(12);
    p->owner = (void*)e;
  }
}

void createStretchedGrabArm(Entity* e, bool8 is_right_arm) {
  s32 i;
  PantheonAquaModObj* p = AllocEntityFirst(gEnemyHeaderPtr);  // hand
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA_MOD_OBJ);
    p->work[0] = 5, p->work[1] = is_right_arm;
    // FAKEMATCH(plus-minus-n)
    p->pos.x = e->pos.x - PIXEL(23);
    p->pos.x += is_right_arm * PIXEL(46);
    p->pos.y = e->pos.y - PIXEL(4);
    p->owner = (void*)e;
  }
  for (i = 0; i < 6; i++) {
    // joints
    PantheonAquaModObj* q = AllocEntityLast(gEnemyHeaderPtr);
    if (q != NULL) {
      INIT_ENEMY_ROUTINE(q, ENEMY_P_AQUA_MOD_OBJ);
      q->work[0] = 4, q->work[1] = is_right_arm;
      q->owner = (void*)e, q->link = (void*)p;
      q->work[2] = i + 1;
    }
  }
}

void createStretchedArms(Entity* e) {
  s32 i, j;
  for (i = 0; i < 2; i++) {
    PantheonAquaModObj* p = AllocEntityFirst(gEnemyHeaderPtr);  // hand
    if (p != NULL) {
      INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA_MOD_OBJ);
      p->work[0] = 7, p->work[1] = i;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = e->pos.x - PIXEL(23);
      p->pos.x += i * PIXEL(46);
      p->pos.y = e->pos.y + PIXEL(4);
      p->owner = (void*)e;
    }
    for (j = 0; j < 6; j++) {
      PantheonAquaModObj* q = AllocEntityLast(gEnemyHeaderPtr);  // joints
      if (q != NULL) {
        INIT_ENEMY_ROUTINE(q, ENEMY_P_AQUA_MOD_OBJ);
        q->work[0] = 4, q->work[1] = i;
        q->owner = (void*)e, q->link = (void*)p;
        q->work[2] = j + 1;
      }
    }
  }
}

void CreatePAquaModBubbleFlow(s32 x, s32 y) {
  PantheonAquaModObj* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_P_AQUA_MOD_OBJ);
    p->work[0] = 9;
    p->pos.x = x, p->pos.y = y;
  }
}

void nop_08080fe8(PantheonAquaModObj* p);
static const MotionID sPantheonAquaModObjMotions[8];
static const u8 sPantheonAquaModObjInitModes[10];
static const HitboxDef sPantheonAquaModObjHitboxDefs[10];
static const u8 u8_ARRAY_ARRAY_0836810a[3][3];
static void PAquaModObj_DrawLaserWindow(Sprite* s, Viewport* vp);
static void PantheonAquaModObj_OnHit(HitboxBody*, Coords32*, Coords32*);
Entity* CreatePAquaVFXBubble5(Coords32* c);
void CreatePAquaModRockShard(s32 x, s32 y);
void CreatePAquaModSparkle(s32 x, s32 y);
Entity* CreatePAquaVFXBubblePop(Coords32* c, u8 n);
void FUN_080b857c(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

static const PantheonAquaModObjFunc sPantheonAquaModObjUpdates1[10] = {
    nop_08080fe8,
    nop_08080fe8,
    nop_08080fe8,
    nop_08080fe8,
    nop_08080fe8,
    nop_08080fe8,
    nop_08080fe8,
    nop_08080fe8,
    nop_08080fe8,
    nop_08080fe8,
};

void PantheonAquaModObj_Mode0(PantheonAquaModObj* p);
void PantheonAquaModObj_Mode1(PantheonAquaModObj* p);
void PantheonAquaModObj_Mode2(PantheonAquaModObj* p);
void PantheonAquaModObj_Mode3(PantheonAquaModObj* p);
void PantheonAquaModObj_Mode4(PantheonAquaModObj* p);
void PantheonAquaModObj_Mode5(PantheonAquaModObj* p);
void PantheonAquaModObj_Mode6(PantheonAquaModObj* p);
void PantheonAquaModObj_Mode7(PantheonAquaModObj* p);
void PantheonAquaModObj_Mode8(PantheonAquaModObj* p);
void PantheonAquaModObj_Mode9(PantheonAquaModObj* p);

static const PantheonAquaModObjFunc sPantheonAquaModObjUpdates2[10] = {
    PantheonAquaModObj_Mode0,
    PantheonAquaModObj_Mode1,
    PantheonAquaModObj_Mode2,
    PantheonAquaModObj_Mode3,
    PantheonAquaModObj_Mode4,
    PantheonAquaModObj_Mode5,
    PantheonAquaModObj_Mode6,
    PantheonAquaModObj_Mode7,
    PantheonAquaModObj_Mode8,
    PantheonAquaModObj_Mode9,
};

static const HitboxDef sPantheonAquaModObjHitboxDefs[10] = {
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
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     bindFlags : 0x41,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     bindFlags : 0x41,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(64), PIXEL(64)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(18), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     bindFlags : 0x41,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), -PIXEL(128), -PIXEL(128)},
     },
};  // 0x08368000

static const u8 sPantheonAquaModObjInitModes[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

static const MotionID sPantheonAquaModObjMotions[8] = {
    MOTION(OM079_PANTHEON_AQUA_MOD_ROCK, 1),
    MOTION(OM079_PANTHEON_AQUA_MOD_ROCK, 2),
    MOTION(OM079_PANTHEON_AQUA_MOD_ROCK, 2),
    MOTION(OM039_PANTHEON_AQUA, 10),
    MOTION(OM039_PANTHEON_AQUA, 19),
    MOTION(OM039_PANTHEON_AQUA, 20),
    MOTION(OM039_PANTHEON_AQUA, 21),
    MOTION(OM039_PANTHEON_AQUA, 22),
};

static const u8 u8_ARRAY_ARRAY_0836810a[3][3] = {
    {0x3F, 0x3F, 0x3F},
    {0x3F, 0x0A, 0x3F},
    {0x3F, 0x0A, 0x3F},
};

// なぎ払いレーザーの扇の 2 辺を WIN1 の水平範囲として 1 ラインずつ描き, HBlank DMA で流す
// 227 対 238 命令, 原典は i を r9 に置きスタックを 0x24 使う (こちらは 0x1c), x / y / err を s32 / i を s32 / x0, y0 を s16 / sx, sy を三項演算子にするのは試済
NON_MATCH static void PAquaModObj_DrawLaserWindow(Sprite* s, Viewport* vp) {
#ifdef NONMATCHING_C
  PantheonAquaModObj* p = (PantheonAquaModObj*)s->sprites;
  u16* buf = Malloc(DISPLAY_HEIGHT * 2);
  if (buf != NULL) {
    u16 x0, y0;
    u8* angles;
    s16 i;
    FillMemory(0, buf, DISPLAY_HEIGHT * 2);
    x0 = (p->pos.x - (vp->topLeft).x) >> 8;
    y0 = (p->pos.y - (vp->topLeft).y) >> 8;
    angles = &p->drawStart;
    for (i = 0; i < 2; i++) {
      s16 ax = COS(angles[i]);
      s16 ay = SIN(angles[i]);
      s16 sx = 1, sy = 1;
      s16 x, y, err;
      if (ax < 0) sx = -1;
      if (ay < 0) sy = -1;
      if (ax < 0) ax = -ax;
      if (ay < 0) ay = -ay;
      if (ay < ax) {
        bool8 draw = TRUE;
        y = y0, x = x0;
        err = ax;
        do {
          do {
            if (draw) {
              buf[y] |= x << (i * 8);
              draw = FALSE;
            }
            x += sx;
            if ((u16)x >= DISPLAY_WIDTH) goto next;
            err -= ay;
          } while (err > 0);
          draw = TRUE;
          err += ax;
          y += sy;
        } while ((u16)y < DISPLAY_HEIGHT);
      } else {
        y = y0, x = x0;
        err = ay;
        while (TRUE) {
          buf[y] |= x << (i * 8);
          y += sy;
          if ((u16)y >= DISPLAY_HEIGHT) break;
          err -= ax;
          if (err <= 0) {
            err += ay;
            x += sx;
          }
        }
      }
    next:;
    }
    gWindowRegBuffer.winV.half[1] = DISPLAY_HEIGHT;
    gIntrManager.nextRasterDma.dst = REG_ADDR_WIN1H;
    gIntrManager.nextRasterDma.cnt = ((DMA_ENABLE | DMA_START_HBLANK | DMA_REPEAT | DMA_DEST_RELOAD | DMA_16BIT) << 16) | 1;
    gIntrManager.nextRasterDma.src = (u32)buf;
  }
#else
  INCFUNC("asm/func/PAquaModObj_DrawLaserWindow.inc");
#endif
}

static void PantheonAquaModObj_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// work[0] で決まるモードから始め, レーザーの印 (work[0] == 2) のほかは当たり判定を付ける
void PantheonAquaModObj_Init(PantheonAquaModObj* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sPantheonAquaModObjInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  if (p->work[0] != 2) {
    EnableSpriteAnimation_Normal(p);
    INIT_BODY(p, sPantheonAquaModObjHitboxDefs, 6, PantheonAquaModObj_OnHit);
  }
  PantheonAquaModObj_Update(p);
}

// 壊されたら Die へ, そうでなければモードに応じた処理を呼ぶ
void PantheonAquaModObj_Update(PantheonAquaModObj* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    PantheonAquaModObj_Die(p);
    return;
  }
  (sPantheonAquaModObjUpdates1[p->mode[1]])(p);
  (sPantheonAquaModObjUpdates2[p->mode[1]])(p);
}

// 壊れたら破片を散らして消える
void PantheonAquaModObj_Die(PantheonAquaModObj* p) {
  Coords32 c;
  EXIT_BODY(p);
  c.x = p->pos.x;
  c.y = p->pos.y;
  FUN_080b81a0((Entity*)p, &c, (MotionID*)sPantheonAquaModObjMotions, 3);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

void nop_08080fe8(PantheonAquaModObj* _) {}

// 捕まったパンテオン・アクア, 画面の決まった所で上下に揺れ, 本体の合図 (bit1) で泡を出して壊れる
void PantheonAquaModObj_Mode0(PantheonAquaModObj* p) {
  PAquaMod* body = (PAquaMod*)p->owner;
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 64;
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 0));
      // FAKEMATCH(staged-store)
      p->pos.x >>= 8;
      p->pos.x = p->pos.x / 240 * PIXEL(240) + PIXEL(208);
      p->pos.y >>= 8;
      p->pos.y = p->pos.y / 160 * PIXEL(160) + PIXEL(104);
      UNK_COORD(p)->y = p->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      // FAKEMATCH(staged-store)
      p->pos.y = UNK_COORD(p)->y;
      p->pos.y += SIN(p->work[2]) * 4;
      UpdateSpriteAnimation(p);
      if (body->partFlags & (1 << 1)) p->mode[2]++;
      break;
    }
    case 2: {
      PlaySound(SE_ENEMY_DAMAGE);
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(16);
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      c.x = 40;
      c.y = 48;
      FUN_080b857c((Entity*)p, &p->pos, &c, 0, (MotionID*)&sPantheonAquaModObjMotions[3], 24);
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 9));
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += 8;
      p->pos.y += 8;
      UpdateSpriteAnimation(p);
      if (p->work[2] % 8 == 0) {
        s32 i;
        for (i = 0; i < 3; i++) {
          // FAKEMATCH(plus-minus-n)
          c.x = p->pos.x - PIXEL(8);
          c.x += RANDOM(gRng) & 0xFFF;
          // FAKEMATCH(staged-store)
          c.y = p->pos.y - PIXEL(32);
          c.y += RANDOM(gRng) & 0x1FFF;
          CreatePAquaVFXBubblePop(&c, RANDOM(gRng) & 1);
        }
      }
      if (--p->work[2] == 0) {
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(8);
        FUN_080b81a0((Entity*)p, &c, (MotionID*)&sPantheonAquaModObjMotions[4], 4);
        c.y -= PIXEL(8);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        PlaySound(SE_UNK_31);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// ダークエルフ, 画面の決まった所で揺れ, スクリプトの合図で本体へ寄って光を散らし, 本体に合図 (bit0) してから飛び去る
void PantheonAquaModObj_Mode1(PantheonAquaModObj* p) {
  PAquaMod* body = (PAquaMod*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 32;
      SetSpriteAnimation(p, MOTION(OM081_DARK_ELF, 0));
      // FAKEMATCH(staged-store)
      p->pos.x >>= 8;
      p->pos.x = p->pos.x / 240 * PIXEL(240) + PIXEL(182);
      p->pos.y >>= 8;
      p->pos.y = p->pos.y / 160 * PIXEL(160) + PIXEL(56);
      UNK_COORD(p)->y = p->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2] += 2;
      // FAKEMATCH(staged-store)
      p->pos.y = UNK_COORD(p)->y;
      p->pos.y += SIN(p->work[2]) * 4;
      UpdateSpriteAnimation(p);
      if ((body->actor)->signals & (1 << 2)) p->mode[2]++;
      break;
    }
    case 2: {
      UNK_COORD(p)->x = p->pos.x - PIXEL(84);
      UNK_COORD(p)->y = p->pos.y - PIXEL(48);
      p->work[2] = 100;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 dx, dy;
      p->work[2]--;
      dx = UNK_COORD(p)->x - p->pos.x;
      dy = UNK_COORD(p)->y - p->pos.y;
      p->pos.x += Q8_MUL(dx, Q8(0.012));
      p->pos.y += dy / 16;
      if (p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      body->partFlags |= (1 << 0);
      p->work[2] = 160;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->work[2]--;
      if (p->work[2] % 4 == 0) {
        // IDIOM(plus-minus-n)
        CreatePAquaModSparkle(p->pos.x + JITTER(gRng, PIXEL(10)), p->pos.y);
      }
      if (p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (--p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 8: {
      VELOCITY(p)->y = -PIXEL(0.5);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      p->pos.x += PIXEL(2);
      VELOCITY(p)->y += 4;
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

// なぎ払いレーザーの印, 窓で扇を描き, 先頭を回して根元を追わせ, 振り切ったら根元を詰めて消える
void PantheonAquaModObj_Mode2(PantheonAquaModObj* p) {
  PAquaMod* body = (PAquaMod*)p->owner;
  u8 n;
  if (body->mode[0] > ENTITY_UPDATE || pZero2->mode[0] > ENTITY_UPDATE) {
    gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    body->partFlags |= (1 << 4);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      if (p->work[1] == 1) {
        CreateSweepLaserHit((Entity*)p);
        SET_FACING(p, pZero2->pos.x > p->pos.x);
      } else {
        SET_FACING(p, FALSE);
      }
      SetTaskCallback((void*)&p->spr, PAquaModObj_DrawLaserWindow);
      p->flags &= ~USE_COMMON_OAM_RENDERER;
      (p->spr).sprites = (void*)p;
      gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
      gWindowRegBuffer.winin[1] = 0x21;
      gWindowRegBuffer.winin[2] |= 0xE;
      p->tailAngle = 4;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->headAngle = (p->work[3] >> 3) + 4;
      if (++p->work[3] > 16) p->mode[2]++;
      n = p->work[3] % 3;
      gPaletteManager.buf[0] = u8_ARRAY_ARRAY_0836810a[n][2] << 10 | u8_ARRAY_ARRAY_0836810a[n][1] << 5 | u8_ARRAY_ARRAY_0836810a[n][0];
      break;
    }
    case 2: {
      p->work[2] = p->tailAngle;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 diff;
      n = p->work[3] % 3;
      gPaletteManager.buf[0] = u8_ARRAY_ARRAY_0836810a[n][2] << 10 | u8_ARRAY_ARRAY_0836810a[n][1] << 5 | u8_ARRAY_ARRAY_0836810a[n][0];
      p->headAngle += 2;
      if (p->headAngle > 24) body->partFlags |= (1 << 1);
      diff = p->headAngle - p->work[2];
      if (diff > 3) p->work[2] = p->headAngle - 3;
      p->tailAngle = p->headAngle;
      p->tailAngle -= diff * (n + 1) / 3;
      p->work[3]++;
      if (p->work[1] == 0) {
        if (p->headAngle > 0x20) p->mode[2]++;
      } else if (p->headAngle > 0x78) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (++p->tailAngle >= p->headAngle) {
        body->partFlags |= (1 << 4);
        gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      n = p->work[3] % 3;
      gPaletteManager.buf[0] = u8_ARRAY_ARRAY_0836810a[n][2] << 10 | u8_ARRAY_ARRAY_0836810a[n][1] << 5 | u8_ARRAY_ARRAY_0836810a[n][0];
      p->work[3]++;
      break;
    }
  }
  if (!(p->flags & X_FLIP)) {
    p->drawStart = p->tailAngle;
    p->drawEnd = p->headAngle;
  } else {
    p->drawEnd = 0x80 - p->tailAngle;
    p->drawStart = 0x80 - p->headAngle;
  }
}

// なぎ払いレーザーの当たり判定, 扇の真ん中の向きの上でゼロにいちばん近い所に置く
// 120 対 126 命令, 原典は cos を r8 に置き (表のアドレスも一度 r8 に入る), sin を ldrsh で読む, cos / sin を s32 にすると dx, dy が r9, r10 に乗る, angle の u8 / u32 / 2 文は試済
NON_MATCH void PantheonAquaModObj_Mode3(PantheonAquaModObj* p) {
#ifdef NONMATCHING_C
  PantheonAquaModObj* sign = (PantheonAquaModObj*)p->owner;
  if (sign->mode[0] == ENTITY_EXIT) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      Hitbox_SetDefs(&p->body, &sPantheonAquaModObjHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx, y, dy, len;
      s16 cos, sin;
      u32 angle;
      dx = pZero2->pos.x - sign->pos.x;
      y = sign->pos.y + PIXEL(24);
      dy = pZero2->pos.y - y;
      angle = sign->drawStart + sign->drawEnd;
      angle >>= 1;
      cos = COS(angle);
      sin = gSineTable[angle];
      len = Q8_MUL(dx, cos) + Q8_MUL(dy, sin);
      if (len < 0) len = 0;
      // FAKEMATCH(staged-store)
      p->pos.x = sign->pos.x;
      p->pos.x += Q8_MUL(len, cos);
      p->pos.y = sign->pos.y;
      p->pos.y += Q8_MUL(len, sin);
      break;
    }
  }
#else
  INCFUNC("asm/func/PantheonAquaModObj_Mode3.inc");
#endif
}

// 伸びた腕の関節, 本体の肩と手 (link) の間に work[2] / 6 の割合で並ぶ
void PantheonAquaModObj_Mode4(PantheonAquaModObj* p) {
  Entity* body = p->owner;
  Entity* hand;
  if (body->mode[0] > ENTITY_UPDATE || (hand = p->link)->mode[0] == ENTITY_EXIT) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 15;
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = body->uniqueID;
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 ofs, dx, y, dy;
      // IDIOM(plus-minus-n)
      ofs = p->work[1] * PIXEL(40) - PIXEL(20);
      dx = body->pos.x + ofs - hand->pos.x;
      y = body->pos.y - PIXEL(5);
      dy = y - hand->pos.y;
      // FAKEMATCH(staged-store)
      p->pos.x = hand->pos.x;
      p->pos.x += dx * p->work[2] / 6;
      p->pos.y = hand->pos.y;
      p->pos.y += dy * p->work[2] / 6;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// つかみに伸びる腕の手, ゼロの方へ伸びて当たったらつかんで運び, 離されたら縮んで消える
// 命令数は一致, 残差は case 0 のレジスタだけ (原典は pZero2 を r3, PIXEL(24) を r4, y を r2 に置き, SIN の 0 も r4), cross-jump の向きは case 5 で掴まれているかを肯定で先に書くと一致
// 試済: x / y の一時変数をなくす, 宣言順 3 通り, PIXEL(24) を左に, pZero2 を局所変数に, 未: Tier C の残り
NON_MATCH void PantheonAquaModObj_Mode5(PantheonAquaModObj* p) {
#ifdef NONMATCHING_C
  PAquaMod* body = (PAquaMod*)p->owner;
  if (body->mode[0] > ENTITY_UPDATE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      u8 angle;
      s32 x, dx, y, dy;
      Hitbox_SetDefs(&p->body, &sPantheonAquaModObjHitboxDefs[2]);
      p->renderPrio = 14;
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = body->uniqueID;
      UNK_COORD(p)->y = 0;
      x = p->pos.x;
      dx = x - pZero2->pos.x;
      y = p->pos.y + PIXEL(24);
      dy = y - pZero2->pos.y;
      angle = (ArcTan2(dx >> 8, dy >> 8) >> 8) + 0x80;
      if (p->work[1] == 0) {
        angle -= 0x48;
        if (angle > 0x40) angle = angle < 0xA0 ? 0x40 : 0;
        angle += 0x48;
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 5));
      } else {
        angle += 8;
        if (angle > 0x40) angle = angle < 0xA0 ? 0x40 : 0;
        angle -= 8;
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 10));
      }
      VELOCITY(p)->x = COS(angle) << 2;
      VELOCITY(p)->y = SIN(angle) << 2;
      UNK_COORD(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->body).status & BODY_STATUS_BINDING) {
        p->mode[2]++;
      } else {
        UNK_COORD(p)->x++;
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        if (Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x * 4, p->pos.y + VELOCITY(p)->y * 4) != 0) p->mode[2]++;
        UpdateSpriteAnimation(p);
      }
      break;
    }
    case 2: {
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      VELOCITY(p)->x /= -3;
      VELOCITY(p)->y /= -3;
      UNK_COORD(p)->x *= 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (--UNK_COORD(p)->x < 8) {
        if ((p->body).status & BODY_STATUS_BINDING) {
          p->mode[2]++;
        } else {
          if (p->work[1] == 0) {
            body->partFlags &= ~(1 << 7);
          } else {
            body->partFlags &= ~(1 << 8);
          }
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
          return;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      Hitbox_SetDefs(&p->body, &sPantheonAquaModObjHitboxDefs[9]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (!((p->body).status & BODY_STATUS_BINDING)) {
        if (p->work[1] == 0) {
          body->partFlags &= ~(1 << 7);
        } else {
          body->partFlags &= ~(1 << 8);
        }
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (UNK_COORD(p)->y != 0) {
    if (!((p->body).status & BODY_STATUS_BINDING)) {
      UNK_COORD(p)->y = 0;
      EXIT_BODY(p);
      if (p->work[1] == 0) {
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 5));
      } else {
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 10));
      }
      UpdateSpriteAnimation(p);
    } else {
      pZero2->pos.x = p->pos.x;
      pZero2->pos.x += p->grabDx;
      pZero2->pos.y = p->pos.y;
      pZero2->pos.y += p->grabDy;
    }
  } else if ((p->body).status & BODY_STATUS_BINDING) {
    Hitbox_SetDefs(&p->body, &sPantheonAquaModObjHitboxDefs[4]);
    body->partFlags |= (1 << 6);
    UNK_COORD(p)->y = 1;
    p->grabDx = pZero2->pos.x;
    p->grabDx -= p->pos.x;
    p->grabDy = pZero2->pos.y;
    p->grabDy -= p->pos.y;
    if (p->work[1] == 0) {
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 6));
    } else {
      SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 11));
    }
    UpdateSpriteAnimation(p);
  }
#else
  INCFUNC("asm/func/PantheonAquaModObj_Mode5.inc");
#endif
}

// 本体の電撃の間だけ光って点滅し, 本体の bit5 が落ちるか本体が倒れたら消える
void PantheonAquaModObj_Mode6(PantheonAquaModObj* p) {
  PAquaMod* parent = (PAquaMod*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_COPYX_ELECSHOT);
      p->renderPrio = 14;
      SetSpriteAnimation(p, MOTION(OM080_UNK, 0));
      StartPaletteAnimation(PANIM_85, (GetEntityPaletteID(p) << 5) | 0x200);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] & 3) == 0) {
        p->flags &= ~DISPLAY;
      } else {
        p->flags |= DISPLAY;
      }
      p->work[2]++;
      StepPaletteAnimation(PANIM_85);
      UpdateSpriteAnimation(p);
      if (!(parent->partFlags & (1 << 5)) || parent->mode[0] > ENTITY_UPDATE) {
        RemovePaletteAnimation(PANIM_85);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 伸びる腕の手, 壁に当たるまで伸び, 本体の合図 (bit10) で縮んで消える
void PantheonAquaModObj_Mode7(PantheonAquaModObj* p) {
  PAquaMod* body = (PAquaMod*)p->owner;
  if (body->mode[0] > ENTITY_UPDATE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = body->uniqueID;
      Hitbox_SetDefs(&p->body, &sPantheonAquaModObjHitboxDefs[8]);
      p->renderPrio = 14;
      if (p->work[1] == 0) {
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 5));
      } else {
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 10));
      }
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[1] * PIXEL(6) - PIXEL(3);
      VELOCITY(p)->y = -PIXEL(1);
      UNK_COORD(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UNK_COORD(p)->x++;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x * 2, p->pos.y) != 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (p->work[1] == 0) {
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 12));
      } else {
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 13));
      }
      body->partFlags |= (1 << 9);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (body->partFlags & (1 << 10)) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      if (p->work[1] == 0) {
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 5));
      } else {
        SetSpriteAnimation(p, MOTION(OM077_PANTHEON_AQUA_MOD, 10));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      p->pos.x -= VELOCITY(p)->x;
      p->pos.y -= VELOCITY(p)->y;
      if (--UNK_COORD(p)->x == 0) {
        if (p->work[1] == 0) {
          body->partFlags &= ~(1 << 7);
        } else {
          body->partFlags &= ~(1 << 8);
        }
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 画面の上から岩が欠片を散らしながら落ちてきて, 地面に当たったら壊れる
void PantheonAquaModObj_Mode8(PantheonAquaModObj* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 14;
      Hitbox_SetDefs(&p->body, &sPantheonAquaModObjHitboxDefs[6]);
      p->work[2] = 0;
      p->work[3] = 0;
      p->pos.y = CAM->pos.y - PIXEL(112);
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM079_PANTHEON_AQUA_MOD_ROCK, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      if (p->work[3] % 4 == 0) {
        // IDIOM(plus-minus-n)
        s32 dx = (RANDOM(gRng) & 0xFFF) - PIXEL(8);
        CreatePAquaModRockShard(p->pos.x + dx, p->pos.y);
      }
      VELOCITY(p)->y += 21;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] < 30) {
        p->work[2]++;
      } else if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(10)) != 0) {
        PlaySound(SE_UNK_e2);
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// 泡を吐きながら右へ流れ, 画面から離れたら消える
void PantheonAquaModObj_Mode9(PantheonAquaModObj* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      p->renderPrio = 27;
      SET_FACING(p, TRUE);
      SetSpriteAnimation(p, MOTION(OM039_PANTHEON_AQUA, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0) {
        Coords32 c;
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreatePAquaVFXBubble5(&c);
      }
      p->work[2]++;
      p->work[2] %= 10;
      p->pos.x += PIXEL(2.25);
      UpdateSpriteAnimation(p);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}
