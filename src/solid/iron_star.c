#include "entity.h"
#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "progress.h"
#include "solid.h"
#include "world.h"

/*
  ファントムのミニゲーム (kind 2) と海のステージに出てくるトゲ付き鉄球
*/

static const SolidFunc sIronStarPreUpdates[2];
static const SolidFunc sIronStarModes[2];
static const HitboxDef sIronStarHitboxDefs[3];
static const Rect sIronStarSize;

static void IronStar_Init(Solid* p);
static void IronStar_Update(Solid* p);
static void IronStar_Die(Solid* p);
static void IronStar_PreUpdateNop(Solid* _);
static void IronStar_Platform(Solid* p);
static void IronStar_Mine(Solid* p);

const SolidRoutine gIronStarRoutine = {
    [ENTITY_INIT] = IronStar_Init,
    [ENTITY_UPDATE] = IronStar_Update,
    [ENTITY_DIE] = IronStar_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

void CreateIronStar(PhantomMinigameState* s, s32 x, s32 y) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_IRON_STAR);
    p->work[0] = 2;
    p->pos.x = x;
    p->pos.y = y;
    p->owner = (Entity*)s;
  }
}

static void IronStar_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  // NOP
  return;
}

// 海面ボタンを 3 つ以上押したかどうかで, kind 3, 4 は消え kind 5, 6 は現れる
// 残差は gSolidFnTable / 定数 1 / 押されたボタン数のレジスタ割り当て (r3/r2/r4 と r4/r3/r2) のみ
// Tier A-C は試済 (早期 return と if/else, u8 の数, ブロック内の変数, if で数える形)
NON_MATCH static void IronStar_Init(Solid* p) {
#ifdef NONMATCHING_C
  s32 pressed;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  pressed = (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_1) != 0) + (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_2) != 0) + (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_3) != 0) + (FLAG(gRunProgress.progress.flags, FLAG_OCEAN_BTN_4) != 0);
  if ((((p->work[0] == 3) || (p->work[0] == 4)) && (pressed > 2)) || (((p->work[0] == 5) || (p->work[0] == 6)) && (pressed <= 2))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if ((p->work[0] == 0) || (p->work[0] == 3) || (p->work[0] == 5)) {
    p->mode[1] = 0;
  } else {
    p->mode[1] = 1;
  }
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sIronStarHitboxDefs[0], 1, IronStar_OnHit);
  IronStar_Update(p);
#else
  INCFUNC("asm/func/IronStar_Init.inc");
#endif
}

// ミニゲームの鉄球はファントムから 192 ピクセル以上後ろに離れたら消え, それまでは画面と一緒に流れる
static void IronStar_Update(Solid* p) {
  if (p->work[0] == 2) {
    PhantomMinigameState* s = (PhantomMinigameState*)p->owner;
    if (s->phantom->pos.x - p->pos.x > PIXEL(192)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    p->pos.x += s->scrollDx;
  }
  (sIronStarPreUpdates[p->mode[1]])(p);
  (sIronStarModes[p->mode[1]])(p);
}

static void IronStar_Die(Solid* p) {
  p->flags2 &= ~ENTI_PHYSICS;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void IronStar_PreUpdateNop(Solid* _) {}

// 海面に浮かぶ足場になり, プレイヤーが乗ると少し沈む
static void IronStar_Platform(Solid* p) {
  s32 dy;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      p->flags2 |= ENTI_PHYSICS;
      p->size = (Rect*)&sIronStarSize;
      p->physicsAttr = TATTR_B11 | SHAPE_BLOCK;
      SetSpriteAnimation(p, MOTION(OM045_MINE, 1));
      p->pos.y = gWorld.sea;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((p->body).status & BODY_STATUS_HIT) && (p->pos.y > pZero2->pos.y)) {
        UNK_COORD(p)->y = PIXEL(8);
      } else {
        UNK_COORD(p)->y = 0;
      }
      dy = gWorld.sea + UNK_COORD(p)->y - p->pos.y;
      if (dy < 0) {
        dy += 7;
      }
      p->pos.y += (dy >> 3);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 触れるとダメージを受ける鉄球として海面 (ミニゲームでは置かれた高さ) に浮かぶ
static void IronStar_Mine(Solid* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sIronStarHitboxDefs[2]);
      SetSpriteAnimation(p, MOTION(OM045_MINE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[0] != 2) {
        p->pos.y = gWorld.sea;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const SolidFunc sIronStarPreUpdates[2] = {
    IronStar_PreUpdateNop,
    IronStar_PreUpdateNop,
};

static const SolidFunc sIronStarModes[2] = {
    IronStar_Platform,
    IronStar_Mine,
};

static const HitboxDef sIronStarHitboxDefs[3] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(6), PIXEL(26), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(-10), PIXEL(32), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(24)},
     },
};

static const Rect sIronStarSize = {PIXEL(0), -PIXEL(4), PIXEL(32), PIXEL(16)};
