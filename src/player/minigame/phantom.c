#include "entity.h"
#include "entity_pool.h"
#include "game/minigame.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "player/minigame.h"
#include "world.h"

// ミニゲームで操作するファントム
// see src/game/minigame/phantom.c

// ファントムの動き (mode[1]), PhantomMini_Update の 2 つの関数表の添字
enum PhantomMiniMode {
  PHANTOM_MINI_STAND,     // 地面か足場の上に立ち, 十字キーの左右で動く, A ボタンでジャンプする
  PHANTOM_MINI_FALL,      // 落ちていく, 着地すると立つ
  PHANTOM_MINI_JUMP,      // ジャンプする, A ボタンを離すか上がり切ると落ちていく
  PHANTOM_MINI_DEFEATED,  // 落ちたか残機が尽きて倒れる
};

static const HitboxDef sPhantomMiniHitboxDefs[2];
static const u8 sPhantomMiniInitModes[4];

static void PhantomMini_Init(Player*);
static void PhantomMini_Update(Player*);
static void PhantomMini_Die(Player*);

const PlayerRoutine gPhantomMiniRoutine = {
    [ENTITY_INIT] = (void*)PhantomMini_Init,
    [ENTITY_UPDATE] = (void*)PhantomMini_Update,
    [ENTITY_DIE] = (void*)PhantomMini_Die,
    [ENTITY_DISAPPEAR] = (void*)RemovePlayer,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 足元の床の y, x が PIXEL(2400) から PIXEL(2880) の外なら PIXEL(1760) とみなす
s32 PhantomMini_FindFloorY(Player* p) {
  if (p->pos.x < PIXEL(2400) || p->pos.x > PIXEL(2880)) {
    return PIXEL(1760);
  }
  return Collision_FindFloorY(p->pos.x, p->pos.y);
}

Entity* CreatePlayerPhantom(void* q, s32 x, s32 y) {
  Entity* p = Player_Alloc();
  if (p != NULL) {
    p->renderPrio = 16;
    INIT_PLAYER_ROUTINE(p, PLAYER_MINIGAME_PHANTOM);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    p->owner = q;
  }
  return p;
}

static void PhantomMini_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  PhantomMinigameState* s;
  Player* p = (Player*)body->owner;
  if (body->hitStatus & BODY_STATUS_WHITE) {
    PlaySound(SE_NOT_ALLOWED);
    PlaySound(SE_PHANTOM_DAMAGE);

    s = (PhantomMinigameState*)p->owner;
    if (s->life != 0) {
      s->life--;
    }
    PlaySound(SE_ZERO_STUN);
  }
}

static void PhantomMini_Init(Player* p) {
  SET_PLAYER_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sPhantomMiniInitModes[p->work[0]];

  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  INIT_BODY(p, &sPhantomMiniHitboxDefs[0], 6, PhantomMini_OnHit);
  UNK_COORD(p)->y = p->pos.y;
  p->work[3] = 0;

  PhantomMini_Update(p);
}

static void PhantomMini_CheckGameOver(Player*);
static void PhantomMini_NoCheck(Player*);

static void PhantomMini_Mode0(Player*);
static void PhantomMini_Mode1(Player*);
static void PhantomMini_Mode2(Player*);
static void PhantomMini_Mode3(Player*);

static void PhantomMini_Update(Player* p) {
  s32 max_y;
  static const PlayerFunc sPhantomMiniUpdates1[4] = {
      PhantomMini_CheckGameOver,
      PhantomMini_NoCheck,
      PhantomMini_NoCheck,
      PhantomMini_NoCheck,
  };
  static const PlayerFunc sPhantomMiniUpdates2[4] = {
      PhantomMini_Mode0,
      PhantomMini_Mode1,
      PhantomMini_Mode2,
      PhantomMini_Mode3,
  };

  PhantomMinigameState* s = (PhantomMinigameState*)p->owner;
  p->pos.x += s->scrollDx;
  (sPhantomMiniUpdates1[p->mode[1]])(p);
  (sPhantomMiniUpdates2[p->mode[1]])(p);

  max_y = UNK_COORD(p)->y + PIXEL(240);
  if (p->pos.y > max_y) {
    p->pos.y = max_y;
  }
}

static void PhantomMini_Die(Player* p) { SET_PLAYER_ROUTINE(p, ENTITY_EXIT); }

static void PhantomMini_NoCheck(Player* _) {}

static void PhantomMini_CheckGameOver(Player* p) {
  PhantomMinigameState* s = (PhantomMinigameState*)p->owner;
  if ((s->gameOver != 0) && (s->step != 3)) {
    p->mode[1] = PHANTOM_MINI_DEFEATED, p->mode[2] = 0;
  }
}

// 地面か足場 (Collider, id を d.x に持つ) の上に立ち, 足場が動けば一緒に動く, 足元に何も無くなると落ちていく
static void PhantomMini_Mode0(Player* p) {
  PhantomMinigameState* s = (PhantomMinigameState*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      SET_FACING_2(p, TRUE);
      SetSpriteAnimation(p, MOTION(CM188_PHANTOM, 4));
      VELOCITY(p)->x = -1;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 i, floor;
      if (s->input & DPAD_LEFT) {
        p->pos.x -= PIXEL(2);
        floor = PhantomMini_FindFloorY(p);
        if (floor - p->pos.y >= PIXEL(8)) {
          VELOCITY(p)->x = -1;
        }
      } else if (s->input & DPAD_RIGHT) {
        p->pos.x += PIXEL(2);
        floor = PhantomMini_FindFloorY(p);
        if (floor - p->pos.y >= PIXEL(8)) {
          VELOCITY(p)->x = -1;
        }
      }
      if (s->pressed & A_BUTTON) {
        p->mode[1] = PHANTOM_MINI_JUMP, p->mode[2] = 0;
      }
      if (VELOCITY(p)->x != -1) {
        for (i = 0; i < gWorld.map.colliderLen; i++) {
          if (COLLIDER(i).id == VELOCITY(p)->x) {
            break;
          }
        }
        if (i != gWorld.map.colliderLen) {
          p->pos.x += COLLIDER(i).center.x;
          p->pos.x -= COLLIDER(i).prevCenter.x;
          p->pos.x -= s->scrollDx;
          p->pos.y += COLLIDER(i).center.y;
          p->pos.y -= COLLIDER(i).prevCenter.y;
        } else {
          VELOCITY(p)->x = -1;
        }
      }
      if (VELOCITY(p)->x == -1) {
        floor = PhantomMini_FindFloorY(p);
        if (floor - p->pos.y < PIXEL(8)) {
          p->pos.y = floor;
        }
        i = Collider_FindIndexAt(-1, p->pos.x, p->pos.y + PIXEL(1));
        if (i != -1) {
          VELOCITY(p)->x = COLLIDER(i).id;
        }
      }
      if (p->work[2] == 0) {
        p->work[2] = 1;
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, MOTION(CM188_PHANTOM, 2));
        }
      }
      if (VELOCITY(p)->x == -1) {
        GotoSpriteAnimation(p, MOTION(CM188_PHANTOM, 3), 3, 4);
        UpdateSpriteAnimation(p);
        p->mode[1] = PHANTOM_MINI_FALL, p->mode[2] = 0;
      } else {
        UpdateSpriteAnimation(p);
      }
      break;
    }
  }
}

// 落ちていく間も十字キーの左右で横へ動ける, 床に着くと立つ
static void PhantomMini_Mode1(Player* p) {
  PhantomMinigameState* s = (PhantomMinigameState*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 floor;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      floor = PhantomMini_FindFloorY(p);
      if (p->pos.y > floor) {
        p->pos.y = floor;
        p->mode[1] = PHANTOM_MINI_STAND, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      if (s->input & DPAD_LEFT) {
        p->pos.x -= PIXEL(2);
      }
      if (s->input & DPAD_RIGHT) {
        p->pos.x += PIXEL(2);
      }
      break;
    }
  }
}

// A ボタンを押している間だけ上がり, 離すか上がり切ると落ちていく
static void PhantomMini_Mode2(Player* p) {
  PhantomMinigameState* s = (PhantomMinigameState*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_PHANTOM_SHURIKEN);
      GotoSpriteAnimation(p, MOTION(CM188_PHANTOM, 3), 2, 4);
      VELOCITY(p)->y = -PIXEL(7);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      if (!(s->input & A_BUTTON) || (VELOCITY(p)->y > 0)) {
        p->mode[1] = PHANTOM_MINI_FALL, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      if (s->input & DPAD_LEFT) {
        p->pos.x -= PIXEL(2);
      }
      if (s->input & DPAD_RIGHT) {
        p->pos.x += PIXEL(2);
      }
      break;
    }
  }
}

// 倒れて, 乗っている足場 (Collider, id を d.x に持つ) があれば一緒に動き, 無ければ落ちていく
static void PhantomMini_Mode3(Player* p) {
  PhantomMinigameState* s = (PhantomMinigameState*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPhantomMiniHitboxDefs[1]);
      p->work[2] = 0;
      SET_FACING_2(p, TRUE);
      SetSpriteAnimation(p, MOTION(CM188_PHANTOM, 19));
      VELOCITY(p)->x = -1;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 i;
      if (VELOCITY(p)->x != -1) {
        for (i = 0; i < gWorld.map.colliderLen; i++) {
          if (COLLIDER(i).id == VELOCITY(p)->x) {
            break;
          }
        }
        if (i != gWorld.map.colliderLen) {
          p->pos.x += COLLIDER(i).center.x;
          p->pos.x -= COLLIDER(i).prevCenter.x;
          p->pos.x -= s->scrollDx;
          p->pos.y += COLLIDER(i).center.y;
          p->pos.y -= COLLIDER(i).prevCenter.y;
        } else {
          VELOCITY(p)->x = -1;
        }
      }
      if (VELOCITY(p)->x == -1) {
        s32 floor = PhantomMini_FindFloorY(p);
        if (floor - p->pos.y < PIXEL(8)) {
          p->pos.y = floor;
        }
        i = Collider_FindIndexAt(-1, p->pos.x, p->pos.y + PIXEL(1));
        if (i != -1) {
          VELOCITY(p)->x = COLLIDER(i).id;
        }
      }
      if (p->work[2] == 0) {
        p->work[2] = 1;
        if (IsSpriteAnimEnd(p)) {
          SetSpriteAnimation(p, MOTION(CM188_PHANTOM, 2));
        }
      }
      if (VELOCITY(p)->x == -1) {
        GotoSpriteAnimation(p, MOTION(CM188_PHANTOM, 3), 3, 4);
        UpdateSpriteAnimation(p);
        p->mode[1] = PHANTOM_MINI_FALL, p->mode[2] = 0;
      } else {
        UpdateSpriteAnimation(p);
      }
      break;
    }
  }
}

static const HitboxDef sPhantomMiniHitboxDefs[2] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(36)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(36)},
           },
};  // 0x0835EA88

static const u8 sPhantomMiniInitModes[4] = {0, 0, 0, 0};  // 0x0835EAB8
