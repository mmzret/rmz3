#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "random.h"
#include "solid.h"
#include "world.h"

void CreateLavaGeyserPlatform(Solid* s);
void CreateFrozenGeyserShards(s32 x, s32 y);

static const HitboxDef sLavaGeyserHitboxDefs[];
static const Rect sLavaGeyserSize;

typedef struct LavaGeyser {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[4];       // 0xB4
  s32 baseY;          // 0xB8, 噴き出す前の高さ
  s32 freezeY;        // 0xBC, 凍らせた攻撃が当たった高さ
  s32 baseX;          // 0xC0
} LavaGeyser;
static_assert(sizeof(LavaGeyser) == sizeof(Solid));

typedef void (*LavaGeyserFunc)(LavaGeyser*);

static void LavaGeyser_Init(LavaGeyser*);
static void LavaGeyser_Update(LavaGeyser*);
static void LavaGeyser_Die(LavaGeyser*);

const SolidRoutine gLavaGeyserRoutine = {
    [ENTITY_INIT] = (void*)LavaGeyser_Init,
    [ENTITY_UPDATE] = (void*)LavaGeyser_Update,
    [ENTITY_DIE] = (void*)LavaGeyser_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 凍った間欠泉の氷塊を 16px ごとに 6 つ積み上げる, 凍らせた高さから 8px 離れるごとに 1 フレーム遅れて現れる
static void CreateFrozenGeyserBlocks(Entity* geyser, s32 x, s32 y, s32 freezeY, s32 baseY) {
  s32 i;
  for (i = 0; i < 6; i++) {
    LavaGeyser* p = AllocEntityLast(gSolidHeaderPtr);
    if (p != NULL) {
      s32 delay;
      INIT_SOLID_ROUTINE(p, SOLID_LAVA_GEYSER);
      p->work[0] = 12, p->work[1] = i;
      // FAKEMATCH(staged-store)
      delay = abs(freezeY - y);
      delay /= PIXEL(8);
      p->work[3] = delay;
      p->pos.x = x, p->pos.y = y;
      y += PIXEL(16);
      p->owner = geyser;
    }
  }
}

static void Unused_CreateLavaGeyser(s32 x, u8 n) {
  LavaGeyser* p = AllocEntityFirst(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_LAVA_GEYSER);
    (p->work)[0] = n;
    p->pos.x = x;
  }
}

bool8 LavaGeyser_IsFrozen(LavaGeyser* p) { return (p->mode)[1] == ENTITY_EXIT; }

// 0x080CC828
static void LavaGeyser_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  Entity* q = (Entity*)(body->opponent)->owner;
  LavaGeyser* p = (LavaGeyser*)body->owner;

  if (body->hitStatus & BODY_STATUS_HIT_NO_DAMAGE) {
    p->freezeY = q->pos.y;
  }
}

static void LavaGeyser_Init(LavaGeyser* p) {
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  if (p->work[0] == 12) {
    p->mode[1] = 5;
  } else {
    p->mode[1] = 0;
    INIT_BODY(p, &sLavaGeyserHitboxDefs[0], 1, LavaGeyser_OnHit);
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(14);
    p->baseY = p->pos.y;
    p->baseX = p->pos.x;
    p->flags2 |= ENTI_PHYSICS;
    p->size = &sLavaGeyserSize;
    p->physicsAttr = TATTR_B11 | TATTR_SPIKE | SHAPE_BLOCK;
    CreateLavaGeyserPlatform((void*)p);
  }
  LavaGeyser_Update(p);
}

void LavaGeyser_PreUpdateNop(LavaGeyser*);
void LavaGeyser_CheckFreeze(LavaGeyser*);

static void LavaGeyser_Mode0(LavaGeyser*);
static void LavaGeyser_Mode1(LavaGeyser*);
static void LavaGeyser_Mode2(LavaGeyser*);
static void LavaGeyser_Mode3(LavaGeyser*);
static void LavaGeyser_Mode4(LavaGeyser*);
static void LavaGeyser_Mode5(LavaGeyser*);

static void LavaGeyser_Update(LavaGeyser* p) {
  static const LavaGeyserFunc sLavaGeyserPreUpdates[6] = {
      LavaGeyser_CheckFreeze,
      LavaGeyser_CheckFreeze,
      LavaGeyser_CheckFreeze,
      LavaGeyser_CheckFreeze,
      LavaGeyser_PreUpdateNop,
      LavaGeyser_PreUpdateNop,
  };  // 0x0836FF7C
  static const LavaGeyserFunc sLavaGeyserModes[6] = {
      LavaGeyser_Mode0,
      LavaGeyser_Mode1,
      LavaGeyser_Mode2,
      LavaGeyser_Mode3,
      LavaGeyser_Mode4,
      LavaGeyser_Mode5,
  };  // 0x0836FF94
  sLavaGeyserPreUpdates[p->mode[1]](p);
  sLavaGeyserModes[p->mode[1]](p);
}

static void LavaGeyser_Die(LavaGeyser* _) {}

void LavaGeyser_PreUpdateNop(LavaGeyser* _) {}

void LavaGeyser_CheckFreeze(LavaGeyser* p) {
  if (((p->body).status & BODY_STATUS_HIT_NO_DAMAGE) && ((p->body).hitElement == ELEMENT_ICE)) {
    PlaySound(SE_ICE_40);
    p->mode[1] = 4, p->mode[2] = 0;
  }
}

static void LavaGeyser_Mode0(LavaGeyser* p) {
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->x = p->pos.x;
      Hitbox_SetDefs(&p->body, sLavaGeyserHitboxDefs);
      SetSpriteAnimation(p, MOTION(OM057_GEYSER, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 val = (gWorld.work.volcano.unk_004 - (67 * (p->work[0] % 4)) + 1) % 268;
      if (val > 236) {
        // FAKEMATCH(plus-minus-n)
        p->pos.x = (p->baseX - PIXEL(2));
        p->pos.x += (RANDOM(gRng) & 0x3FF);
      }
      if (val == 0) p->mode[1] = 1, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 溶岩が噴き上がる, 高さは work[0] / 4 が大きいほど低い
static void LavaGeyser_Mode1(LavaGeyser* p) {
  u8 n;
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_77);
      UNK_COORD(p)->x = p->pos.x;
      VELOCITY(p)->y = 0;
      n = p->work[0] / 4;
      // FAKEMATCH(staged-store)
      UNK_COORD(p)->y = n * PIXEL(24) - PIXEL(192);
      UNK_COORD(p)->y /= (24 - n * 4) * (24 - n * 4);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      n = p->work[0] / 4;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = p->baseX - PIXEL(2);
      p->pos.x += RANDOM(gRng) & 0x3FF;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += UNK_COORD(p)->y;
      if (p->baseY - p->pos.y > PIXEL(96) - n * PIXEL(24)) {
        p->pos.x = UNK_COORD(p)->x;
        p->pos.y = p->baseY - (PIXEL(96) - n * PIXEL(24));
        p->mode[1] = 2, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 噴き上がりきった高さで, 揺れながらしばらく留まる
static void LavaGeyser_Mode2(LavaGeyser* p) {
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->x = p->pos.x;
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // FAKEMATCH(staged-store)
      p->pos.x = UNK_COORD(p)->x - PIXEL(2);
      p->pos.x += RANDOM(gRng) & 0x1FF;
      if (--p->work[2] == 0) {
        p->pos.x = UNK_COORD(p)->x;
        p->mode[1] = 3, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 噴き上がった高さから元の高さまで落ちてくる
static void LavaGeyser_Mode3(LavaGeyser* p) {
  switch (p->mode[2]) {
    case 0: {
      u8 n;
      p->flags2 |= ENTI_PHYSICS;
      p->size = &sLavaGeyserSize;
      p->physicsAttr = TATTR_B11 | TATTR_SPIKE | SHAPE_BLOCK;
      Hitbox_SetDefs(&p->body, sLavaGeyserHitboxDefs);
      UNK_COORD(p)->x = p->pos.x;
      VELOCITY(p)->y = 0;
      n = p->work[0] / 4;
      UNK_COORD(p)->y = PIXEL(192);
      UNK_COORD(p)->y -= n * 24 << 8;
      UNK_COORD(p)->y /= (100 - n * 24) * (100 - n * 24);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // FAKEMATCH(staged-store)
      p->pos.x = p->baseX - PIXEL(2);
      p->pos.x += RANDOM(gRng) & 0x1FF;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += UNK_COORD(p)->y;
      if (p->pos.y > p->baseY) {
        p->pos.x = UNK_COORD(p)->x;
        p->pos.y = p->baseY;
        p->mode[1] = 0, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 凍って足場になり, しばらくしたら下がり始める
static void LavaGeyser_Mode4(LavaGeyser* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= ENTI_PHYSICS;
      p->size = &sLavaGeyserSize;
      p->physicsAttr = TATTR_B11 | SHAPE_BLOCK;
      p->pos.x = UNK_COORD(p)->x;
      Hitbox_SetDefs(&p->body, &sLavaGeyserHitboxDefs[1]);
      CreateFrozenGeyserBlocks((Entity*)p, p->pos.x, p->pos.y, p->freezeY, p->baseY);
      SetSpriteAnimation(p, MOTION(OM057_GEYSER, 0));
      UpdateSpriteAnimation(p);
      p->work[2] = 216;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 凍った間欠泉の氷塊, 凍らせた高さに近いものから順に現れ, 時間が来ると点滅して割れる
static void LavaGeyser_Mode5(LavaGeyser* p) {
  if (((Entity*)p->owner)->mode[0] >= ENTITY_DIE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  switch (p->mode[2]) {
    case 0: {
      s32 time;
      p->renderPrio = 29;
      p->flags &= ~DISPLAY;
      time = 216;
      time -= p->work[1] * 16;
      p->work[2] = time;
      if (p->work[1] == 0) {
        SetSpriteAnimation(p, MOTION(OM057_GEYSER, 1));
      } else if (p->work[1] & 1) {
        SetSpriteAnimation(p, MOTION(OM057_GEYSER, 2));
      } else {
        SetSpriteAnimation(p, MOTION(OM057_GEYSER, 3));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] == 0 || --p->work[3] == 0) {
        p->flags |= DISPLAY;
      }
      if (p->work[2] < 16) {
        if (p->work[2] & 2) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (--p->work[2] == 0) {
        PlaySound(SE_ICE_BREAK);
        CreateFrozenGeyserShards(p->pos.x, p->pos.y + PIXEL(8));
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const HitboxDef sLavaGeyserHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 254,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(57), PIXEL(32), PIXEL(111)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     hardness : 8,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(57), PIXEL(32), PIXEL(111)},
     },
};  // 0x0836FFAC

static const Rect sLavaGeyserSize = {PIXEL(0), PIXEL(57), PIXEL(32), PIXEL(120)};  // 0x0836FFDC
