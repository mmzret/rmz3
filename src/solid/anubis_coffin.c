#include "boss/anubis.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "palette_animation.h"
#include "player.h"
#include "solid.h"
#include "world.h"

// アヌビステップ・ネクロマンセス3世 の 棺 (2つ1組)
typedef struct AnubisCoffin {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 groundY;        // 0xB4, 棺が出てくる砂の地面の高さ
  s32 closeX;         // 0xB8, 2つの棺が閉じて合わさる x 座標
  bool8 caught;       // 0xBC, 閉じる途中でゼロを挟んだか
  u8 unk_bd[7];       // 0xBD
} AnubisCoffin;
static_assert(sizeof(AnubisCoffin) == sizeof(Solid));

typedef void (*AnubisCoffinFunc)(AnubisCoffin*);

void CreateAnubisSand(s32 x, s32 y, u8 kind);
void CreateAnubisCoffinMagnet(Entity* e);

static void AnubisCoffin_PreUpdateNop(AnubisCoffin* _);
static void AnubisCoffin_Mode0(AnubisCoffin* p);
static void AnubisCoffin_Mode1(AnubisCoffin* p);
static void AnubisCoffin_Mode2(AnubisCoffin* p);

static const AnubisCoffinFunc sAnubisCoffinPreUpdates[3];
static const AnubisCoffinFunc sAnubisCoffinModes[3];
static const HitboxDef sAnubisCoffinHitboxDefs[2];
static const Rect sAnubisCoffinRect;
static const u8 sAnubisCoffinInitModes[4];

static void AnubisCoffin_Init(AnubisCoffin* p);
static void AnubisCoffin_Update(AnubisCoffin* p);
static void AnubisCoffin_Die(AnubisCoffin* p);

const SolidRoutine gAnubisCoffinRoutine = {
    [ENTITY_INIT] = (void*)AnubisCoffin_Init,
    [ENTITY_UPDATE] = (void*)AnubisCoffin_Update,
    [ENTITY_DIE] = (void*)AnubisCoffin_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (SolidFunc)DeleteEntity,
};

void CreateAnubisCoffins(Entity* anubis, bool8 aroundArena) {
  s32 i;
  AnubisCoffin* another = NULL;
  for (i = 0; i < 2; i++) {
    AnubisCoffin* p = AllocEntityLast(gSolidHeaderPtr);
    if (p != NULL) {
      INIT_SOLID_ROUTINE(p, SOLID_ANUBIS_COFFIN);
      p->work[0] = 0;
      p->work[2] = i;
      p->work[3] = aroundArena;
      p->owner = anubis;
      p->link = (Entity*)another;
      another = p;
    }
  }
}

// ゼロを挟みかけたら棺を攻撃判定にしてゼロを合わせ目へ寄せ, そうでなければ乗れる足場にする
static void AnubisCoffin_UpdateCollision(AnubisCoffin* p) {
  AnubisCoffin* q = (AnubisCoffin*)p->link;
  s32 gap;
  if (((p->body).status & (BODY_STATUS_HIT | BODY_STATUS_DEALT_NO_DAMAGE)) || ((q->body).status & (BODY_STATUS_HIT | BODY_STATUS_DEALT_NO_DAMAGE))) {
    p->caught = TRUE;
  }
  gap = p->pos.x;
  gap -= q->pos.x;
  gap -= PIXEL(24);
  if (p->caught || ((gap < PIXEL(30)) && (pZero2->pos.x >= q->pos.x + PIXEL(12)) && (pZero2->pos.x <= p->pos.x - PIXEL(12)) && (pZero2->pos.y > p->pos.y - PIXEL(30)))) {
    pZero2->pos.x = p->closeX;
    Hitbox_SetDefs(&p->body, &sAnubisCoffinHitboxDefs[1]);
    p->flags2 &= ~ENTI_PHYSICS;
    Hitbox_SetDefs(&q->body, &sAnubisCoffinHitboxDefs[1]);
    q->flags2 &= ~ENTI_PHYSICS;
  } else {
    Hitbox_SetDefs(&p->body, &sAnubisCoffinHitboxDefs[0]);
    p->flags2 |= ENTI_PHYSICS;
    p->size = &sAnubisCoffinRect;
    p->physicsAttr = SHAPE_BLOCK;
    Hitbox_SetDefs(&q->body, &sAnubisCoffinHitboxDefs[0]);
    q->flags2 |= ENTI_PHYSICS;
    q->size = &sAnubisCoffinRect;
    q->physicsAttr = SHAPE_BLOCK;
  }
}

static void AnubisCoffin_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static void AnubisCoffin_Init(AnubisCoffin* p) {
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sAnubisCoffinInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sAnubisCoffinHitboxDefs[0], 1, AnubisCoffin_OnHit);
  p->caught = FALSE;
  AnubisCoffin_Update(p);
}

static void AnubisCoffin_Update(AnubisCoffin* p) {
  (sAnubisCoffinPreUpdates[p->mode[1]])(p);
  (sAnubisCoffinModes[p->mode[1]])(p);
}

static void AnubisCoffin_Die(AnubisCoffin* p) { SET_SOLID_ROUTINE(p, ENTITY_EXIT); }

static void AnubisCoffin_PreUpdateNop(AnubisCoffin* _) {}

// 砂の中で構えてから, ボス部屋の中央かゼロの位置を挟むようにせり上がる
static void AnubisCoffin_Mode0(AnubisCoffin* p) {
  Anubis* anubis = (Anubis*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= ENTI_PHYSICS;
      p->size = &sAnubisCoffinRect;
      p->physicsAttr = SHAPE_BLOCK;
      if (p->work[3] != 0) {
        if (p->work[2] == 0) {
          SetSpriteAnimation(p, MOTION(OM075_ANUBIS_COFFIN, 0));
          p->pos.x = anubis->arena.x - PIXEL(136);
        } else {
          SetSpriteAnimation(p, MOTION(OM075_ANUBIS_COFFIN, 1));
          p->pos.x = anubis->arena.x + PIXEL(136);
        }
        p->closeX = anubis->arena.x;
      } else {
        s32 x;
        p->pos.x = pZero2->pos.x;
        if (p->work[2] == 0) {
          SetSpriteAnimation(p, MOTION(OM075_ANUBIS_COFFIN, 0));
          x = p->pos.x;
          p->pos.x = x - PIXEL(48);
        } else {
          SetSpriteAnimation(p, MOTION(OM075_ANUBIS_COFFIN, 1));
          x = p->pos.x;
          p->pos.x = x + PIXEL(48);
        }
        p->closeX = x;
      }
      p->work[3] = 12;
      p->pos.y = Collision_FindFloorY(anubis->arena.x, anubis->arena.y);
      p->groundY = p->pos.y;
      CreateAnubisSand(p->pos.x, p->pos.y, 0);
      p->pos.y += PIXEL(32);
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      StartPaletteAnimation(PANIM_70, (GetEntityPaletteID(p) << 5) | 0x200);
      p->renderPrio = p->work[2] * 4 + 22;
      p->flags |= DISPLAY;
      VELOCITY(p)->y = -PIXEL(3);
      p->spr.oam.priority = 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y < p->groundY - PIXEL(28)) {
        p->pos.y = p->groundY - PIXEL(28);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      StepPaletteAnimation(PANIM_70);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 2つの棺が合わせ目へ向かって閉じていく
static void AnubisCoffin_Mode1(AnubisCoffin* p) {
  AnubisCoffin* q = (AnubisCoffin*)p->link;
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_80);
      RemovePaletteAnimation(PANIM_70);
      StartPaletteAnimation(PANIM_71, (GetEntityPaletteID(p) << 5) | 0x200);
      p->work[3] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] == 1) && ((p->work[3] % 3) == 0)) {
        CreateAnubisCoffinMagnet((Entity*)p);
      }
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      StepPaletteAnimation(PANIM_71);
      break;
    }
    case 2: {
      s32 speed;
      p->work[3] = 0;
      // FAKEMATCH(plus-minus-n)
      speed = PIXEL(3.75);
      speed -= p->work[2] * PIXEL(7.5);
      VELOCITY(p)->x = speed;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[3]++;
      if ((p->work[2] == 1) && ((p->work[3] % 3) == 0) && (p->pos.x - q->pos.x > PIXEL(32))) {
        CreateAnubisCoffinMagnet((Entity*)p);
      }
      p->pos.x += VELOCITY(p)->x;
      if (p->work[2] == 0) {
        if (p->pos.x > p->closeX - PIXEL(3)) {
          p->pos.x = p->closeX - PIXEL(3);
          p->mode[1] = 2, p->mode[2] = 0;
        }
      } else if (p->pos.x < p->closeX + PIXEL(3)) {
        p->pos.x = p->closeX + PIXEL(3);
        p->mode[1] = 2, p->mode[2] = 0;
      }
      StepPaletteAnimation(PANIM_71);
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (p->work[2] == 1) {
    AnubisCoffin_UpdateCollision(p);
  }
}

// 砂に沈んでいき, 沈みきったら消える
static void AnubisCoffin_Mode2(AnubisCoffin* p) {
  switch (p->mode[2]) {
    case 0: {
      RemovePaletteAnimation(PANIM_71);
      StartPaletteAnimation(PANIM_70, (GetEntityPaletteID(p) << 5) | 0x200);
      p->work[3] = 0;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (++p->work[3] == 4) {
        CreateAnubisSand(p->pos.x, p->groundY, 0);
      }
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) {
        VELOCITY(p)->y = PIXEL(7);
      }
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > p->groundY + PIXEL(32)) {
        p->flags2 &= ~ENTI_PHYSICS;
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
        RemovePaletteAnimation(PANIM_70);
        return;
      }
      StepPaletteAnimation(PANIM_70);
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (p->work[3] == 0) {
    AnubisCoffin_UpdateCollision(p);
  }
}

static const AnubisCoffinFunc sAnubisCoffinPreUpdates[3] = {
    AnubisCoffin_PreUpdateNop,
    AnubisCoffin_PreUpdateNop,
    AnubisCoffin_PreUpdateNop,
};

static const AnubisCoffinFunc sAnubisCoffinModes[3] = {
    AnubisCoffin_Mode0,
    AnubisCoffin_Mode1,
    AnubisCoffin_Mode2,
};

static const HitboxDef sAnubisCoffinHitboxDefs[2] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 4,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(24), PIXEL(60)},
           },
};

static const Rect sAnubisCoffinRect = {0, 0, 0x1800, 0x3C00};

static const u8 sAnubisCoffinInitModes[4] = {0, 0, 0, 0};
