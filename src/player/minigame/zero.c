#include "entity.h"
#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "player/minigame.h"
#include "vfx/minigame.h"
#include "weapon.h"
#include "world.h"

// ミニゲームで操作するゼロ
// see src/game/minigame/zero.c

// ゼロの動き (mode[1]), ZeroMini_Update の 2 つの関数表の添字
enum ZeroMiniMode {
  ZERO_MINI_READY,     // 始まる前の待ち
  ZERO_MINI_STAND,     // 立っている, B ボタンで攻撃に移る (十字キーの上下で向きを選ぶ), 押し続けるとチャージを溜める
  ZERO_MINI_MODE2,     // このファイルからは移る所が無い
  ZERO_MINI_ATTACK,    // ロッドを振る
  ZERO_MINI_DEFEATED,  // 残機が尽きて倒れる
};

Weapon* CreateWeaponMinigameRod(Entity* z, u8 kind, bool8 xflip);

static const HitboxDef sZeroMiniHitboxDefs[];
static const MotionID sZeroMiniMotions[9];

static void ZeroMini_Init(Player*);
static void ZeroMini_Update(Player*);
static void ZeroMini_Die(Player*);

const PlayerRoutine gZeroMiniRoutine = {
    [ENTITY_INIT] = (void*)ZeroMini_Init,
    [ENTITY_UPDATE] = (void*)ZeroMini_Update,
    [ENTITY_DIE] = (void*)ZeroMini_Die,
    [ENTITY_DISAPPEAR] = (void*)RemovePlayer,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateZeroMini(void* q, Coords32* c, u8 n) {
  Entity* p = Player_Alloc();
  if (p != NULL) {
    p->renderPrio = 16;
    INIT_PLAYER_ROUTINE(p, PLAYER_MINIGAME_ZERO);
    p->pos = *c;
    p->work[0] = n;
    p->owner = q;
  }
  return p;
}

static void ZeroMini_Init(Player* p) {
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  INIT_BODY(p, &sZeroMiniHitboxDefs[0], 32, NULL);
  p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
  SET_PLAYER_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  (p->mg).zero.unk_286 = 0;
  Player_LoadZeroPalette((Entity*)p, BODY_CHIP_NONE);
  SetWeaponElement(WEAPON_BUSTER, 0);
  SetWeaponElement(WEAPON_SABER, 0);
  (p->mg).zero.chargeTime = 0, (p->mg).zero.charged = FALSE;
  p->work[3] = 0;
  (p->mg).zero.unk_284 = 0, (p->mg).zero.unk_285 = 0;

  {
    Coords32* c;
    c = VELOCITY(p);
    c->x = c->y = 0;
    c = UNK_COORD(p);
    c->x = c->y = 0;
  }

  ZeroMini_Update(p);
}

static bool32 ZeroMini_Mode0Input(Player*);
static bool32 ZeroMini_Mode1Input(Player*);
static bool32 ZeroMini_Mode2Input(Player*);
static bool32 ZeroMini_Mode3Input(Player*);
static bool32 ZeroMini_Mode4Input(Player*);

static void ZeroMini_Mode0(Player*);
static void ZeroMini_Mode1(Player*);
static void ZeroMini_Mode2(Player*);
static void ZeroMini_Mode3(Player*);
static void ZeroMini_Mode4(Player*);

#define STATE ((ZeroMinigameState*)p->owner)

static void ZeroMini_Update(Player* p) {
  static const PlayerBoolFunc sZeroMiniUpdates1[5] = {
      ZeroMini_Mode0Input,
      ZeroMini_Mode1Input,
      ZeroMini_Mode2Input,
      ZeroMini_Mode3Input,
      ZeroMini_Mode4Input,
  };
  static const PlayerFunc sZeroMiniUpdates2[5] = {
      ZeroMini_Mode0,
      ZeroMini_Mode1,
      ZeroMini_Mode2,
      ZeroMini_Mode3,
      ZeroMini_Mode4,
  };

  ZeroMinigameState* s = (ZeroMinigameState*)p->owner;
  if (s->phase != 2) {
    (sZeroMiniUpdates1[p->mode[1]])(p);
    (sZeroMiniUpdates2[p->mode[1]])(p);
  } else if (s->life == 0) {
    (sZeroMiniUpdates1[p->mode[1]])(p);
    (sZeroMiniUpdates2[p->mode[1]])(p);
  }

  if ((p->body).status & BODY_STATUS_WHITE) {
    PlaySound(SE_ZERO_STUN);
    if (STATE->life != 0) {
      PlaySound(SE_NOT_ALLOWED);
      STATE->life--;
      if (STATE->life == 0) {
        EXIT_BODY(p);
        p->mode[1] = ZERO_MINI_DEFEATED, p->mode[2] = 0;
      }
    }
  }
  if ((p->body).invincibleTime != 0) {
    if (((p->mg).zero.unk_286 == 0) || (--(p->mg).zero.unk_286 == 0)) {
      (p->body).invincibleTime &= ~INVINCIBLE_LOCKED;
    }
  }
}

#undef STATE

static void ZeroMini_Die(Player* p) {
  p->flags &= ~DISPLAY;
  p->flags &= ~FLIPABLE;
  EXIT_BODY(p);
  SET_PLAYER_ROUTINE(p, ENTITY_DISAPPEAR);
}

static bool32 ZeroMini_Mode0Input(Player* _) { return TRUE; }

static void ZeroMini_Mode0(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] == 0) || (--p->work[2] == 0)) {
        p->mode[1] = ZERO_MINI_STAND, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 ZeroMini_Mode1Input(Player* p) {
  if (((ZeroMinigameState*)p->owner)->phase == 1) {
    if (gInput[0].pressed & B_BUTTON) {
      if (gInput[0].held & DPAD_UP) {
        (p->mg).zero.attackMotion = 2;
      } else if (gInput[0].held & DPAD_DOWN) {
        (p->mg).zero.attackMotion = 4;
      } else {
        (p->mg).zero.attackMotion = 0;
      }
      p->mode[1] = ZERO_MINI_ATTACK, p->mode[2] = 0;
    }
    if ((p->mg).zero.charged == TRUE) {
      if (!(gInput[0].held & B_BUTTON)) {
        (p->mg).zero.chargeTime = 0;
        (p->mg).zero.charged = 0;
        if (gInput[0].held & DPAD_UP) {
          (p->mg).zero.attackMotion = 7;
        } else if (gInput[0].held & DPAD_DOWN) {
          (p->mg).zero.attackMotion = 8;
        } else {
          (p->mg).zero.attackMotion = 6;
        }
        p->mode[1] = ZERO_MINI_ATTACK, p->mode[2] = 0;
      }
    } else if ((p->mg).zero.chargeTime > 10) {
      if (!(gInput[0].held & B_BUTTON)) {
        (p->mg).zero.chargeTime = 0;
        (p->mg).zero.charged = 0;
        if (gInput[0].held & DPAD_UP) {
          (p->mg).zero.attackMotion = 2;
        } else if (gInput[0].held & DPAD_DOWN) {
          (p->mg).zero.attackMotion = 4;
        } else {
          (p->mg).zero.attackMotion = 0;
        }
        p->mode[1] = ZERO_MINI_ATTACK, p->mode[2] = 0;
      }
    }
  }
  return TRUE;
}

// 十字キーの左右で向きを変え, B ボタンを押し続けるとチャージを溜める
static void ZeroMini_Mode1(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      (p->mg).zero.chargeTime = 0;
      (p->mg).zero.charged = FALSE;
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      Hitbox_SetDefs(&p->body, &sZeroMiniHitboxDefs[0]);
      (p->mg).zero.chargeSoundTimer = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      (p->mg).zero.chargeSoundTimer++;
      if (((ZeroMinigameState*)p->owner)->phase == 1) {
        if (gInput[0].held & DPAD_LEFT) {
          SET_FACING_2(p, FALSE);
        }
        if (gInput[0].held & DPAD_RIGHT) {
          SET_FACING_2(p, TRUE);
        }
        if (gInput[0].held & B_BUTTON) {
          if ((p->mg).zero.chargeTime < 40) {
            if ((p->mg).zero.chargeSoundTimer % 20 == 0) {
              PlaySound(SE_CHARGE_1);
            }
          } else {
            if ((p->mg).zero.chargeSoundTimer % 20 == 0) {
              PlaySound(SE_CHARGE_2);
            }
          }
          if ((p->mg).zero.chargeTime == 10) {
            CreateMinigameVFXCharge((Entity*)p, &p->pos, FALSE);
            CreateMinigameVFXCharge((Entity*)p, &p->pos, TRUE);
          }
          if ((p->mg).zero.chargeTime < 200) {
            (p->mg).zero.chargeTime++;
          }
        } else {
          (p->mg).zero.chargeTime = 0;
          (p->mg).zero.charged = FALSE;
        }
      }
      if ((p->mg).zero.chargeTime > 40) {
        (p->mg).zero.charged = TRUE;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static bool32 ZeroMini_Mode2Input(Player* p) {
  if ((p->mode[2] >= 2) && (gInput[0].pressed & B_BUTTON)) {
    p->mode[1] = ZERO_MINI_ATTACK, p->mode[2] = 0;
  }
  return TRUE;
}

static void ZeroMini_Mode2(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 10;
        p->mode[2]++;
      } else if (p->work[2] == 0 || (--p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 10;
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || (--p->work[2] == 0)) {
        p->mode[1] = ZERO_MINI_STAND, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 ZeroMini_Mode3Input(Player* p) {
  if ((p->mode[2] == 1) && ((p->motion).cmdIdx > 2) && (gInput[0].pressed & B_BUTTON) && (p->mode[3] == 0)) {
    p->mode[3] = 1;  // 続けてもう 1 回振る
  }
  return TRUE;
}

// 向いている方向へロッドを振る, 途中で B ボタンを押せばもう 1 回振り, 下向きのチャージ攻撃では跳び上がる
static void ZeroMini_Mode3(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      CreateWeaponMinigameRod((Entity*)p, (p->mg).zero.attackMotion, (p->flags >> 4) & 1);
      SetSpriteAnimation(p, sZeroMiniMotions[(p->mg).zero.attackMotion]);
      if ((p->mg).zero.attackMotion <= 5) {
        PlaySound(SE_RECOIL_ROD);
        p->mode[3] = 0;
      } else {
        PlaySound(SE_CHARGE_RECOIL);
        p->mode[3] = 2;
      }
      VELOCITY(p)->y = 0;
      if ((p->mg).zero.attackMotion == 8) {
        VELOCITY(p)->y = -PIXEL(5.5);
        UpdateSpriteAnimation(p);
        p->mode[2] = 10;
        break;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->mode[3] == 1) && ((p->motion).cmdIdx > 4)) {
        p->mode[2]++;
      }
      if (IsSpriteAnimEnd(p)) {
        if (p->mode[3] == 1) {
          p->mode[2]++;
        } else {
          VELOCITY(p)->y = 0;
          p->mode[1] = ZERO_MINI_STAND, p->mode[2] = 0;
        }
      }
      break;
    }
    case 2: {
      if (gInput[0].held & DPAD_LEFT) {
        SET_FACING_2(p, FALSE);
      }
      if (gInput[0].held & DPAD_RIGHT) {
        SET_FACING_2(p, TRUE);
      }
      CreateWeaponMinigameRod((Entity*)p, (p->mg).zero.attackMotion + 1, (p->flags >> 4) & 1);
      SetSpriteAnimation(p, sZeroMiniMotions[(p->mg).zero.attackMotion + 1]);
      PlaySound(SE_RECOIL_ROD);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        VELOCITY(p)->y = 0;
        p->mode[1] = ZERO_MINI_STAND, p->mode[2] = 0;
      }
      break;
    }
    case 10: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      if (IsSpriteAnimEnd(p)) {
        if (VELOCITY(p)->y < 0) {
          SetSpriteAnimation(p, MOTION(CM004_ZERO_AIR, 3));
        } else {
          SetSpriteAnimation(p, MOTION(CM004_ZERO_AIR, 4));
        }
      }
      if (VELOCITY(p)->y > 0) {
        if (gInput[0].held & DPAD_LEFT) {
          SET_FACING_2(p, FALSE);
        }
        if (gInput[0].held & DPAD_RIGHT) {
          SET_FACING_2(p, TRUE);
        }
      }
      UpdateSpriteAnimation(p);
      dy = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y);
      if (dy != 0) {
        p->pos.y += dy;
        VELOCITY(p)->y = 0;
        p->mode[1] = ZERO_MINI_STAND, p->mode[2] = 0;
      }
      break;
    }
    case 11: {
      break;
    }
  }
}

static bool32 ZeroMini_Mode4Input(Player* _) { return TRUE; }

static void ZeroMini_Mode4(Player* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM001_ZERO_DYING, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }

      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y);
      if (dy != 0) {
        VELOCITY(p)->y = 0;
        p->pos.y += dy;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sZeroMiniHitboxDefs[7] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(16), PIXEL(20), PIXEL(26)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 32,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(23), -PIXEL(56), PIXEL(26), PIXEL(56)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 32,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(7), -PIXEL(76), PIXEL(36), PIXEL(23)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(36), PIXEL(28), PIXEL(50)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 32,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(23), -PIXEL(56), PIXEL(26), PIXEL(56)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 32,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(7), -PIXEL(76), PIXEL(36), PIXEL(23)},
           },
    [6] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(36), PIXEL(28), PIXEL(50)},
           },
};  // 0x0835ECA0

static const MotionID sZeroMiniMotions[9] = {
    MOTION(CM030_ZERO_ROD, 0),
    MOTION(CM030_ZERO_ROD, 1),
    MOTION(CM031_ZERO_ROD_UP, 0),
    MOTION(CM031_ZERO_ROD_UP, 1),
    MOTION(CM032_ZERO_ROD_DOWN, 0),
    MOTION(CM032_ZERO_ROD_DOWN, 1),
    MOTION(CM055_ZERO_ROD_CHARGE, 0),
    MOTION(CM056_ZERO_ROD_CHARGE_UP, 0),
    MOTION(CM057_ZERO_ROD_CHARGE_DOWN, 1),
};  // 0x0835ED48
