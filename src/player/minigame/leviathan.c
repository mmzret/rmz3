#include "entity.h"
#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "player/minigame.h"
#include "trig.h"
#include "world.h"

// ミニゲームで操作するレヴィアタン
// see src/game/minigame/leviathan.c

// レヴィアタンの動き (mode[1]), LeviathanMini_Update の 2 つの関数表の添字
enum LeviathanMiniMode {
  LEVIATHAN_MINI_FLOAT,   // 止まって浮き沈みしている, 十字キーの左右で泳ぎ, B ボタンで攻撃する
  LEVIATHAN_MINI_SWIM,    // 十字キーの左右で泳ぐ, B ボタンで攻撃する
  LEVIATHAN_MINI_ATTACK,  // 槍を下へ向けて潜る, B ボタンを離すか水底に着くと浮き沈みへ戻る
};

static const HitboxDef sLeviathanMiniHitboxDefs[3];
static const u8 sLeviathanMiniInitModes[4];

static void LeviathanMini_Init(Player*);
static void LeviathanMini_Update(Player*);
static void LeviathanMini_Die(Player*);

const PlayerRoutine gLeviathanMiniRoutine = {
    [ENTITY_INIT] = (void*)LeviathanMini_Init,
    [ENTITY_UPDATE] = (void*)LeviathanMini_Update,
    [ENTITY_DIE] = (void*)LeviathanMini_Die,
    [ENTITY_DISAPPEAR] = (void*)RemovePlayer,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 横の速さを 0 へ近づけていき, 0 を越えたら TRUE を返す
bool8 LeviathanMini_SlowDown(Player* p) {
  if (VELOCITY(p)->x > 0) {
    VELOCITY(p)->x -= 4;
    if (VELOCITY(p)->x < 0) {
      return TRUE;
    }
  } else {
    VELOCITY(p)->x += 4;
    if (VELOCITY(p)->x > 0) {
      return TRUE;
    }
  }
  return FALSE;
}

// 浮き沈みの中心 (unk_coord.x) が初めの高さ (unk_coord.y) より下にあれば, 少しずつ初めの高さへ戻す
void LeviathanMini_Resurface(Player* p) {
  s32 x, y;
  x = UNK_COORD(p)->x;
  y = UNK_COORD(p)->y;
  if (x > y) {
    UNK_COORD(p)->x += Q8_MUL(y - x, Q8(0.05));
    if (UNK_COORD(p)->x < y) {
      UNK_COORD(p)->x = y;
    }
  }
}

Entity* CreatePlayerLeviathan(void* q, s32 x, s32 y) {
  Entity* p = Player_Alloc();
  if (p != NULL) {
    p->renderPrio = 16;
    INIT_PLAYER_ROUTINE(p, PLAYER_MINIGAME_LEVIATHAN);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    p->owner = q;
  }
  return p;
}

static void LeviathanMini_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static void LeviathanMini_Init(Player* p) {
  SET_PLAYER_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sLeviathanMiniInitModes[p->work[0]];

  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  SET_FACING_2(p, TRUE);
  INIT_BODY(p, &sLeviathanMiniHitboxDefs[0], 6, LeviathanMini_OnHit);
  (p->mg).leviathan.x = p->pos.x;
  UNK_COORD(p)->y = p->pos.y;
  p->work[3] = 0;
  VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;

  LeviathanMini_Update(p);
}

static void LeviathanMini_Mode0Input(Player*);
static void LeviathanMini_Mode1Input(Player*);
static void LeviathanMini_Mode2Input(Player*);

static void LeviathanMini_Mode0(Player*);
static void LeviathanMini_Mode1(Player*);
static void LeviathanMini_Mode2(Player*);

static void LeviathanMini_Update(Player* p) {
  static const PlayerFunc sLeviathanMiniUpdates1[3] = {
      LeviathanMini_Mode0Input,
      LeviathanMini_Mode1Input,
      LeviathanMini_Mode2Input,
  };
  static const PlayerFunc sLeviathanMiniUpdates2[3] = {
      LeviathanMini_Mode0,
      LeviathanMini_Mode1,
      LeviathanMini_Mode2,
  };

  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  if (s->hitStop == 0) {
    (sLeviathanMiniUpdates1[p->mode[1]])(p);
    (sLeviathanMiniUpdates2[p->mode[1]])(p);
  }

  {
    s32 min_x, max_x;
    min_x = (p->mg).leviathan.x - PIXEL(108);
    if (p->pos.x <= min_x) {
      p->pos.x = min_x, VELOCITY(p)->x = 0;
    }
    max_x = (p->mg).leviathan.x + PIXEL(108);
    if (p->pos.x >= max_x) {
      p->pos.x = max_x, VELOCITY(p)->x = 0;
    }
  }
}

static void LeviathanMini_Die(Player* p) { SET_PLAYER_ROUTINE(p, ENTITY_EXIT); }

static void LeviathanMini_Mode0Input(Player* p) {
  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  if (s->input & (DPAD_RIGHT | DPAD_LEFT)) {
    p->mode[1] = LEVIATHAN_MINI_SWIM, p->mode[2] = 0;
  }
  if (s->pressed & B_BUTTON) {
    p->mode[1] = LEVIATHAN_MINI_ATTACK, p->mode[2] = 0;
  }
}

static void LeviathanMini_Mode1Input(Player* p) {
  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  if (s->pressed & B_BUTTON) {
    p->mode[1] = LEVIATHAN_MINI_ATTACK, p->mode[2] = 0;
  }
}

static void LeviathanMini_Mode2Input(Player* _) {}

// その場で浮き沈みしながら, 横の速さを落としていく
static void LeviathanMini_Mode0(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sLeviathanMiniHitboxDefs[0]);
      UNK_COORD(p)->x = p->pos.y;
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      LeviathanMini_Resurface(p);
      // FAKEMATCH(staged-store)
      p->pos.y = UNK_COORD(p)->x;
      p->pos.y += Q8_MUL(SIN(p->work[2]), PIXEL(2.5));
      p->work[2] += 2;
      if (LeviathanMini_SlowDown(p)) {
        VELOCITY(p)->x = 0;
      }
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 十字キーの左右で加速して泳ぎ, 離して止まったら泳ぎ終わりのアニメーションの後に浮き沈みへ戻る
static void LeviathanMini_Mode1(Player* p) {
  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sLeviathanMiniHitboxDefs[0]);
      SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool32 swimming;
      LeviathanMini_Resurface(p);
      p->pos.y = UNK_COORD(p)->x;
      swimming = FALSE;
      if (s->input & DPAD_LEFT) {
        VELOCITY(p)->x -= 16;
        if (VELOCITY(p)->x < -PIXEL(3)) {
          VELOCITY(p)->x = -PIXEL(3);
        }
        swimming = TRUE;
        SET_FACING_2(p, FALSE);
      } else if (s->input & DPAD_RIGHT) {
        VELOCITY(p)->x += 16;
        if (VELOCITY(p)->x > PIXEL(3)) {
          VELOCITY(p)->x = PIXEL(3);
        }
        swimming = TRUE;
        SET_FACING_2(p, TRUE);
      }
      if (LeviathanMini_SlowDown(p) && !swimming) {
        VELOCITY(p)->x = 0;
        p->mode[2]++;
      }
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      LeviathanMini_Resurface(p);
      p->pos.y = UNK_COORD(p)->x;
      UpdateSpriteAnimation(p);
      if (s->input & (DPAD_RIGHT | DPAD_LEFT)) {
        p->mode[2] = 0;
      } else if (IsSpriteAnimEnd(p)) {
        p->mode[1] = LEVIATHAN_MINI_FLOAT, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 構えてから槍を下へ向けて潜り, 潜っている間も十字キーの左右で横へ動ける
static void LeviathanMini_Mode2(Player* p) {
  LeviathanMinigameState* s = (LeviathanMinigameState*)p->owner;
  bool32 swimming;

  switch (p->mode[2]) {
    case 0: {
      s->streak = 0;
      SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 23));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx == 2) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      PlaySound(SE_LEVIATHAN_ATK);
      Hitbox_SetDefs(&p->body, &sLeviathanMiniHitboxDefs[1]);
      VELOCITY(p)->y = PIXEL(2);
      SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 25));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 dy;
      if ((p->body).status & BODY_STATUS_HIT) {
        VELOCITY(p)->x /= 2;
      }
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(3)) {
        VELOCITY(p)->y = PIXEL(3);
      }
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y + PIXEL(35));
      if (!(s->input & B_BUTTON)) {
        UNK_COORD(p)->x = p->pos.y;
        p->mode[1] = LEVIATHAN_MINI_FLOAT, p->mode[2] = 0;
        return;
      }
      if (dy < 0) {
        VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.375));
        p->pos.y += dy;
        UNK_COORD(p)->x = p->pos.y;
        p->mode[1] = LEVIATHAN_MINI_FLOAT, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }

  swimming = FALSE;
  if (s->input & DPAD_LEFT) {
    VELOCITY(p)->x -= 16;
    if (VELOCITY(p)->x < -PIXEL(3)) {
      VELOCITY(p)->x = -PIXEL(3);
    }
    swimming = TRUE;
  } else if (s->input & DPAD_RIGHT) {
    VELOCITY(p)->x += 16;
    if (VELOCITY(p)->x > PIXEL(3)) {
      VELOCITY(p)->x = PIXEL(3);
    }
    swimming = TRUE;
  }
  if (LeviathanMini_SlowDown(p) && !swimming) {
    VELOCITY(p)->x = 0;
  }
  p->pos.x += VELOCITY(p)->x;
}

static const HitboxDef sLeviathanMiniHitboxDefs[3] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-10), PIXEL(22), PIXEL(12), PIXEL(9)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-10), PIXEL(31), PIXEL(8), PIXEL(27)},
           },
};  // 0x0835EC18

static const u8 sLeviathanMiniInitModes[4] = {0, 0, 0, 0};  // 0x0835EC60
