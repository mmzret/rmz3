#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "player/minigame.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/player.h"
#include "weapon.h"
#include "world.h"

// ミニゲームで操作するファーブニル
// see src/game/minigame/fefnir.c

// ファーブニルの動き (mode[1]), FefnirMini_Update の 2 つの関数表の添字
enum FefnirMiniMode {
  FEFNIR_MINI_STAND,     // 立っている, 十字キーの左右でダッシュし, B ボタンで撃つ
  FEFNIR_MINI_DASH,      // 十字キーの左右を押している間ダッシュする, 離すと立ち, B ボタンで撃つ
  FEFNIR_MINI_ATTACK,    // 左右の手から交互に撃つ
  FEFNIR_MINI_DEFEATED,  // 荷物を持ち去られて倒れる
};

static const HitboxDef sFefnirMiniHitboxDefs[3];
static const u8 sFefnirMiniInitModes[4];

static void FefnirMini_Init(Player*);
static void FefnirMini_Update(Player*);
static void FefnirMini_Die(Player*);

const PlayerRoutine gFefnirMiniRoutine = {
    [ENTITY_INIT] = (void*)FefnirMini_Init,
    [ENTITY_UPDATE] = (void*)FefnirMini_Update,
    [ENTITY_DIE] = (void*)FefnirMini_Die,
    [ENTITY_DISAPPEAR] = (void*)RemovePlayer,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreatePlayerFefnir(MinigameState* q, s32 x, s32 y) {
  Entity* p = Player_Alloc();
  if (p != NULL) {
    p->renderPrio = 16;
    INIT_PLAYER_ROUTINE(p, PLAYER_MINIGAME_FEFNIR);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    p->owner = (void*)q;
  }
}

static void FefnirMini_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static void FefnirMini_Init(Player* p) {
  SET_PLAYER_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sFefnirMiniInitModes[p->work[0]];

  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  INIT_BODY(p, &sFefnirMiniHitboxDefs[0], 6, FefnirMini_OnHit);
  p->work[3] = 0;
  p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);

  FefnirMini_Update(p);
}

static void FefnirMini_Mode0Input(Player*);
static void FefnirMini_Mode1Input(Player*);
static void FefnirMini_NoInput(Player*);

static void FefnirMini_Mode0(Player*);
static void FefnirMini_Mode1(Player*);
static void FefnirMini_Mode2(Player*);
static void FefnirMini_Mode3(Player*);

static void FefnirMini_Update(Player* p) {
  static const PlayerFunc sFefnirMiniUpdates1[4] = {
      FefnirMini_Mode0Input,
      FefnirMini_Mode1Input,
      FefnirMini_NoInput,
      FefnirMini_NoInput,
  };
  static const PlayerFunc sFefnirMiniUpdates2[4] = {
      FefnirMini_Mode0,
      FefnirMini_Mode1,
      FefnirMini_Mode2,
      FefnirMini_Mode3,
  };

  FefnirMinigameState* s = (FefnirMinigameState*)p->owner;
  if ((s->cargoLost != 0) && (p->mode[1] != FEFNIR_MINI_DEFEATED)) {
    p->mode[1] = FEFNIR_MINI_DEFEATED, p->mode[2] = 0;
  }
  (sFefnirMiniUpdates1[p->mode[1]])(p);
  (sFefnirMiniUpdates2[p->mode[1]])(p);
  if (p->pos.x <= PIXEL(9852)) {
    p->pos.x = PIXEL(9852);
    VELOCITY(p)->x = 0;
  }
  if (p->pos.x >= PIXEL(10068)) {
    p->pos.x = PIXEL(10068);
    VELOCITY(p)->x = 0;
  }
}

static void FefnirMini_Die(Player* p) { SET_PLAYER_ROUTINE(p, ENTITY_EXIT); }

static void FefnirMini_NoInput(Player* _) {}

static void FefnirMini_Mode0Input(Player* p) {
  FefnirMinigameState* s = (FefnirMinigameState*)p->owner;
  if (s->input & (DPAD_RIGHT | DPAD_LEFT)) {
    p->mode[1] = FEFNIR_MINI_DASH, p->mode[2] = 0;
  }
  if (s->pressed & B_BUTTON) {
    p->mode[1] = FEFNIR_MINI_ATTACK, p->mode[2] = 0;
  }
}

static void FefnirMini_Mode1Input(Player* p) {
  FefnirMinigameState* s = (FefnirMinigameState*)p->owner;
  if (!(s->input & (DPAD_RIGHT | DPAD_LEFT))) {
    p->mode[1] = FEFNIR_MINI_STAND, p->mode[2] = 0;
  }
  if (s->pressed & B_BUTTON) {
    p->mode[1] = FEFNIR_MINI_ATTACK, p->mode[2] = 0;
  }
}

static void FefnirMini_Mode0(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING_2(p, FALSE);
      GotoSpriteAnimation(p, MOTION(CM161_FEFNIR, 23), 9, 4);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 押している向きへダッシュし, 3 フレームごとに砂煙を出す
static void FefnirMini_Mode1(Player* p) {
  FefnirMinigameState* s = (FefnirMinigameState*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_START, (s->input >> 4) & 1);
      GotoSpriteAnimation(p, MOTION(CM161_FEFNIR, 12), 4, 4);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if (p->work[2] % 3 == 0) {
        CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_DUST, (s->input >> 4) & 1);
      }
      if (s->input & DPAD_LEFT) {
        p->pos.x -= PIXEL(3);
        SET_FACING_2(p, FALSE);
      } else if (s->input & DPAD_RIGHT) {
        p->pos.x += PIXEL(3);
        SET_FACING_2(p, TRUE);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void FefnirMini_Mode2(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_FEFNIR_ATK);
      SET_FACING_2(p, FALSE);
      if (p->work[3] != 0) {
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 25));
        CreateMinigameFireball(p->pos.x + PIXEL(9), p->pos.y - PIXEL(76));
      } else {
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 24));
        CreateMinigameFireball(p->pos.x - PIXEL(9), p->pos.y - PIXEL(76));
      }
      p->work[2] = p->work[3] * 6 + 8;
      p->work[3] ^= 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[1] = FEFNIR_MINI_STAND, p->mode[2] = 0;
      }
      break;
    }
  }
}

static void FefnirMini_Mode3(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_FEFNIR_DAMAGE);
      SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 27));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sFefnirMiniHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x00,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     damage : 2,
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0x01,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
     },
};

static const u8 sFefnirMiniInitModes[4] = {0, 0, 0, 0};
