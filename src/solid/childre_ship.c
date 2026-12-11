#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "quake.h"
#include "random.h"
#include "solid.h"
#include "stage/ocean.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/bubble.h"
#include "world.h"

static const HitboxDef sChildreShipHitboxDefs[2];
static const s32 sSonicWaveXCoords[4];

Projectile* CreateChildreShipSonicBoom(Coords32* c, u8 updown);
static void ChildreShip_CreateBubbles(s32 x, s32 y);

static void ChildreShip_Init(Solid* p);
static void ChildreShip_Update(Solid* p);
static void ChildreShip_Die(Solid* _);

const SolidRoutine gChildreShipRoutine = {
    [ENTITY_INIT] = (void*)ChildreShip_Init,
    [ENTITY_UPDATE] = (void*)ChildreShip_Update,
    [ENTITY_DIE] = (void*)ChildreShip_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// ミッション中だけ出す, work[0] が 0 以外ならゼロより右にいる場合だけ出す
static void ChildreShip_Init(Solid* p) {
  if (FLAG(gRunProgress.progress.flags, IS_FREERUN)) {
    return;
  }
  if ((p->work[0] != 0) && (p->pos.x > pZero2->pos.x)) {
    return;
  }
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteAnimation(p, MOTION(OM180_CHILDRE_SHIP, 0));
  p->renderPrio = 0;
  INIT_BODY(p, sChildreShipHitboxDefs, 0, NULL);
  p->flags2 &= ~WHITE_PAINTABLE;
  p->invincibleID = p->uniqueID;
  LOAD_OBJECT_GRAPHIC(OM180_CHILDRE_SHIP);
  if (p->work[0] == 0) {
    VELOCITY(p)->x = 0;
    UNK_COORD(p)->y = PIXEL(32);
    UNK_COORD(p)->x = 0;
  } else {
    VELOCITY(p)->x = 128;
    UNK_COORD(p)->y = PIXEL(64);
    UNK_COORD(p)->x = 3;
  }
  p->work[2] = 0;
  p->work[3] = 1;
  VELOCITY(p)->y = 600;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
}

// 海面の下を進みながらソニックブームを撃ち, 当たったブロックを壊していく
static void ChildreShip_Update(Solid* p) {
  s16 hit = FALSE;
  Coords32 c;
  s16 i;

  switch (p->mode[1]) {
    case 0: {
      UpdateSpriteAnimation(p);
      if ((p->actor)->signals & (1 << 0)) {
        PlaySound(SE_UNK_103);
        SetSpriteAnimation(p, MOTION(OM180_CHILDRE_SHIP, 1));
        p->mode[1]++;
      } else if ((p->actor)->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(OM180_CHILDRE_SHIP, 4));
        p->renderPrio = 28;
        p->mode[1] = 2;
      }
      break;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (!((p->actor)->signals & (1 << 0))) {
        PlaySound(SE_UNK_147);
        SetSpriteAnimation(p, MOTION(OM180_CHILDRE_SHIP, 3));
        p->mode[1] = 0;
      }
      break;
    }
    case 2: {
      if (UNK_COORD(p)->y < PIXEL(64)) {
        UNK_COORD(p)->y += PIXEL(1) / 4;
      }
      if (VELOCITY(p)->x < 480) {
        VELOCITY(p)->x++;
      }
      p->pos.x += VELOCITY(p)->x;
      p->work[2]++;
      if ((p->work[2] & 7) == 0) {
        c.x = p->pos.x - PIXEL(40) + (RANDOM(gRng) & 0xFFF);
        c.y = p->pos.y - PIXEL(16) + (RANDOM(gRng) & 0xFFF);
        CreateBubble(c.x, c.y, RANDOM(gRng) & 3);
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(36)) {
        p->work[3] = 0;
      } else if (p->work[3] == 0) {
        p->work[3] = 1;
        LOAD_OBJECT_GRAPHIC(OM180_CHILDRE_SHIP);
      }
      if (p->work[0] == 0) {
        if (p->pos.x > PIXEL(6336)) {
          p->spr.oam.priority = 3;
        } else {
          p->spr.oam.priority = 2;
        }
        if (p->pos.x > PIXEL(6576)) {
          p->flags &= ~DISPLAY;
          EXIT_BODY(p);
          p->mode[1]++;
        }
      } else {
        if (p->pos.x > PIXEL(10608)) {
          p->spr.oam.priority = 3;
        } else if (p->pos.x > PIXEL(7776)) {
          p->spr.oam.priority = 2;
        } else {
          p->spr.oam.priority = 3;
        }
        if (p->pos.x > PIXEL(10720)) {
          p->flags &= ~DISPLAY;
          EXIT_BODY(p);
          p->mode[1]++;
        }
      }
      break;
    }
  }

  if (VELOCITY(p)->y != 0) {
    VELOCITY(p)->y--;
  }

  for (i = 0; i < 4; i++) {
    if (!(UNK_COORD(p)->x & (1 << i)) && (p->pos.x >= sSonicWaveXCoords[i]) && (gProjectileHeaderPtr->remaining > 1)) {
      c.x = p->pos.x;
      c.y = p->pos.y + PIXEL(24);
      CreateChildreShipSonicBoom(&c, 0);
      c.y = p->pos.y - PIXEL(24);
      CreateChildreShipSonicBoom(&c, 1);
      hit = TRUE;
      UNK_COORD(p)->x |= 1 << i;
      PlaySound(SE_UNK_13e);
    }
  }
  if (hit && (VELOCITY(p)->y == 0)) {
    PlaySound(SE_CHILDRE_YAHHH);
    VELOCITY(p)->y = 600;
  }

  hit = FALSE;
  for (i = 0; i < 4; i++) {
    s32 ofs = PIXEL(16) * i - PIXEL(24);
    c.x = p->pos.x + ofs;
    c.y = p->pos.y - PIXEL(24);
    if (Ocean_BreakBlock(c.x, c.y)) {
      ChildreShip_CreateBubbles(c.x, c.y);
      VELOCITY(p)->x = 192;
      AppendQuake(2, &p->pos);
      hit = TRUE;
    }
  }
  for (i = 0; i < 4; i++) {
    s32 ofs = PIXEL(16) * i - PIXEL(24);
    c.x = p->pos.x + ofs;
    c.y = p->pos.y + PIXEL(24);
    if (Ocean_BreakBlock(c.x, c.y)) {
      ChildreShip_CreateBubbles(c.x, c.y);
      VELOCITY(p)->x = 192;
      AppendQuake(2, &p->pos);
      hit = TRUE;
    }
  }
  for (i = 1; i < 3; i++) {
    c.x = p->pos.x + PIXEL(24);
    c.y = p->pos.y + PIXEL(16 * i - 24);
    if (Ocean_BreakBlock(c.x, c.y)) {
      ChildreShip_CreateBubbles(c.x, c.y);
      VELOCITY(p)->x = 192;
      AppendQuake(2, &p->pos);
      hit = TRUE;
    }
  }
  if (hit) {
    if (Camera_GetDistance(CAM, &p->pos) > PIXEL(36)) {
      PlaySound(SE_RUMBLE);
    } else {
      PlaySound(SE_ROCK_FALL);
    }
  }

  p->pos.y = gWorld.sea + UNK_COORD(p)->y;
  if (p->mode[1] == 2) {
    if (hit) {
      if (VELOCITY(p)->y == 0) {
        PlaySound(SE_CHILDRE_ORAORA);
        VELOCITY(p)->y = 600;
      }
    } else if ((VELOCITY(p)->y == 0) && (p->pos.x > pZero2->pos.x)) {
      PlaySound(SE_CHILDRE_NOROMA);
      VELOCITY(p)->y = 600;
    }
  }
}

static void ChildreShip_Die(Solid* _) {}

// 画面の近くにいるときだけ, VFX の空きに応じた数の泡を周りに出す
static void ChildreShip_CreateBubbles(s32 x, s32 y) {
  Coords32 c;
  s32 n;
  s32 i;
  c.x = x, c.y = y;
  n = 6;
  if (Camera_GetDistance(CAM, &c) > PIXEL(128)) {
    return;
  }
  if (gVFXHeaderPtr->remaining <= 23) {
    return;
  }
  if (gVFXHeaderPtr->remaining <= 47) {
    n = 2;
  }
  for (i = 0; i < n; i++) {
    // IDIOM(plus-minus-n)
    s32 bx = x - PIXEL(16) + (RANDOM(gRng) & 0x1FFF);
    // IDIOM(plus-minus-n)
    s32 by = y - PIXEL(16) + (RANDOM(gRng) & 0x1FFF);
    CreateBubble(bx, by, RANDOM(gRng) & 3);
  }
}

static const HitboxDef sChildreShipHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(56), PIXEL(56)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(0), PIXEL(64), PIXEL(64)},
     },
};  // 0x083719D0

static const s32 sSonicWaveXCoords[4] = {PIXEL(2984), PIXEL(4696), PIXEL(8600), PIXEL(9736)};  // 0x08371A00
