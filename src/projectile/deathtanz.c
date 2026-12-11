#include "boss/deathtanz.h"

#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"
#include "random.h"
#include "sound.h"
#include "vfx/battle.h"

typedef struct DeathtanzProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 home;      // 0xB4, .x は部屋の中央 (Deathtanz から写す), .y は今いる画面の上端
  bool8 isSecond;     // 0xBC, 2 本目の鎌
  u32 unk_c0;         // 0xC0
} DeathtanzProjectile;
static_assert(sizeof(DeathtanzProjectile) == sizeof(Projectile));

void CreateDeathtanzRock(Entity*, s32, s32, u8);

typedef void (*DeathtanzProjectileFunc)(DeathtanzProjectile*);
static const DeathtanzProjectileFunc sDeathtanzProjPreUpdates[5];
static const DeathtanzProjectileFunc sDeathtanzProjUpdates[5];
static const HitboxDef sDeathtanzProjHitboxDefs[10];
static const u8 sDeathtanzProjInitModes[5];
static const u8 sDeathtanzSlashArcHitboxes[2];

static void DeathtanzProj_Init(DeathtanzProjectile* p);
static void DeathtanzProj_Update(DeathtanzProjectile* p);
static void DeathtanzProj_Die(DeathtanzProjectile* p);

const ProjectileRoutine gDeathtanzProjectileRoutine = {
    [ENTITY_INIT] = (void*)DeathtanzProj_Init,
    [ENTITY_UPDATE] = (void*)DeathtanzProj_Update,
    [ENTITY_DIE] = (void*)DeathtanzProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateDeathtanzSlashArc(s32 x, s32 y, u8 kind, bool8 xflip) {
  DeathtanzProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_14);
    p->work[0] = 4;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = kind, p->work[3] = xflip;
  }
}

void CreateDeathtanzDancingScythe(Entity* q, s32 x, s32 y, bool8 xflip) {
  DeathtanzProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_14);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = xflip;
    p->owner = q;
  }
}

void CreateDeathtanzScythe(Entity* q, s32 x, s32 y, bool8 xflip, bool8 isSecond) {
  DeathtanzProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_14);
    p->work[0] = 1;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = xflip;
    p->owner = q, p->isSecond = isSecond;
  }
}

void CreateDeathtanzRazorArm(Entity* q, s32 x, s32 y, bool8 xflip) {
  DeathtanzProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_14);
    p->work[0] = 2;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = xflip;
    p->owner = q;
  }
}

void CreateDeathtanzRockBreakerShot(Entity* q, s32 x, s32 y, u8 kind, bool8 xflip) {
  DeathtanzProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_14);
    p->work[0] = 3;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = kind, p->work[3] = xflip;
    p->owner = q;
  }
}

// 0x080A0A5C
static void DeathtanzProj_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static void DeathtanzProj_Init(DeathtanzProjectile* p) {
  Deathtanz* q;
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sDeathtanzProjInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sDeathtanzProjHitboxDefs, 1, DeathtanzProj_OnHit);
  q = (Deathtanz*)p->owner;
  (p->home).x = (q->home).x;
  // FAKEMATCH(staged-store)
  (p->home).y = p->pos.y >> 8;
  (p->home).y = ((p->home).y / 160) * PIXEL(160);
  DeathtanzProj_Update(p);
}

static void DeathtanzProj_Update(DeathtanzProjectile* p) {
  (sDeathtanzProjPreUpdates[p->mode[1]])(p);
  (sDeathtanzProjUpdates[p->mode[1]])(p);
}

static void DeathtanzProj_Die(DeathtanzProjectile* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
  PlaySound(SE_ENEMY_EXPLODE);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void DeathtanzProj_PreUpdateNop(DeathtanzProjectile* p) {}

// 踊る鎌, 部屋の中を横, 縦, 横と跳ね回り, 投げた高さへ戻ってくる
static void DeathtanzProj_DancingScythe(DeathtanzProjectile* p) {
  Deathtanz* q = (Deathtanz*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->y = p->pos.y;
      Hitbox_SetDefs(&p->body, &sDeathtanzProjHitboxDefs[0]);
      VELOCITY(p)->x = 128;
      SetSpriteAnimation(p, MOTION(OM055_DEATHTANZ_PROJECTILE, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0) {
        p->pos.x += VELOCITY(p)->x;
        if (p->pos.x > (p->home).x + PIXEL(104)) {
          p->pos.x = (p->home).x + PIXEL(104);
          p->mode[2]++;
        }
      } else {
        p->pos.x -= VELOCITY(p)->x;
        if (p->pos.x < (p->home).x - PIXEL(104)) {
          p->pos.x = (p->home).x - PIXEL(104);
          p->mode[2]++;
        }
      }
      break;
    }
    case 2: {
      p->work[3] = pZero2->pos.y > p->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[3] != 0) {
        p->pos.y += VELOCITY(p)->x;
        if (p->pos.y > (p->home).y + PIXEL(144)) {
          p->pos.y = (p->home).y + PIXEL(144);
          p->mode[2]++;
        }
      } else {
        p->pos.y -= VELOCITY(p)->x;
        if (p->pos.y < (p->home).y - PIXEL(144)) {
          p->pos.y = (p->home).y - PIXEL(144);
          p->mode[2]++;
        }
      }
      break;
    }
    case 4: {
      VELOCITY(p)->x *= RANDOM(gRng) & 1;
      p->work[2] ^= 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->work[2] != 0) {
        p->pos.x += VELOCITY(p)->x;
        if (p->pos.x > (p->home).x + PIXEL(88)) {
          p->pos.x = (p->home).x + PIXEL(88);
          p->mode[2]++;
        }
      } else {
        p->pos.x -= VELOCITY(p)->x;
        if (p->pos.x < (p->home).x - PIXEL(88)) {
          p->pos.x = (p->home).x - PIXEL(88);
          p->mode[2]++;
        }
      }
      break;
    }
    case 6: {
      p->work[3] ^= 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (p->work[3] != 0) {
        p->pos.y += VELOCITY(p)->x;
        if (p->pos.y > UNK_COORD(p)->y) {
          p->mode[2]++;
          q->scytheBack = TRUE;
        }
      } else {
        p->pos.y -= VELOCITY(p)->x;
        if (p->pos.y < UNK_COORD(p)->y) {
          p->mode[2]++;
          q->scytheBack = TRUE;
        }
      }
      break;
    }
    case 8: {
      p->work[2] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
  }
  UpdateSpriteAnimation(p);
  VELOCITY(p)->x += 48;
  if (VELOCITY(p)->x > PIXEL(8)) {
    VELOCITY(p)->x = PIXEL(8);
  }
  if (q->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

// 投げた鎌, 横へ飛んで部屋の端で上がり, 折り返して Deathtanz の手元へ戻ってくる
static void DeathtanzProj_Scythe(DeathtanzProjectile* p) {
  Deathtanz* q = (Deathtanz*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->y = p->pos.y;
      Hitbox_SetDefs(&p->body, &sDeathtanzProjHitboxDefs[0]);
      VELOCITY(p)->x = 128;
      SetSpriteAnimation(p, MOTION(OM055_DEATHTANZ_PROJECTILE, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0) {
        p->pos.x += VELOCITY(p)->x;
        if (p->pos.x > (p->home).x + PIXEL(104)) {
          p->mode[2]++;
        }
      } else {
        p->pos.x -= VELOCITY(p)->x;
        if (p->pos.x < (p->home).x - PIXEL(104)) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 2: {
      p->pos.y -= VELOCITY(p)->x;
      if (p->pos.y < (p->home).y - PIXEL(144)) {
        p->pos.y = (p->home).y - PIXEL(144);
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      p->work[2] ^= 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      s32 x;
      if (p->work[2] != 0) {
        s32 ofs;
        p->pos.x += VELOCITY(p)->x;
        ofs = p->isSecond * PIXEL(8) - PIXEL(8);
        x = q->pos.x - ofs;
        if (p->pos.x > x) {
          p->pos.x = x;
          p->mode[2]++;
        }
      } else {
        s32 ofs;
        p->pos.x -= VELOCITY(p)->x;
        ofs = p->isSecond * PIXEL(8) - PIXEL(8);
        x = q->pos.x + ofs;
        if (p->pos.x < x) {
          p->pos.x = x;
          p->mode[2]++;
        }
      }
      break;
    }
    case 5: {
      s32 ofs;
      p->pos.y += VELOCITY(p)->x;
      ofs = p->isSecond * PIXEL(24) + PIXEL(16);
      if (p->pos.y > UNK_COORD(p)->y - ofs) {
        p->mode[2]++;
        q->scytheBack = TRUE;
      }
      break;
    }
    case 6: {
      p->work[2] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      break;
    }
  }
  UpdateSpriteAnimation(p);
  VELOCITY(p)->x += 48;
  if (VELOCITY(p)->x > PIXEL(10)) {
    VELOCITY(p)->x = PIXEL(10);
  }
  if (q->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

// レイザーアーム, 横へ飛んで部屋の端で止まり, 少し待って振り抜いてから元の位置へ戻る
static void DeathtanzProj_RazorArm(DeathtanzProjectile* p) {
  Deathtanz* q = (Deathtanz*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      s32 speed;
      Hitbox_SetDefs(&p->body, &sDeathtanzProjHitboxDefs[3]);
      UNK_COORD(p)->x = p->pos.x;
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 28));
      SET_FACING(p, p->work[2]);
      // FAKEMATCH(staged-store)
      speed = -PIXEL(2.5);
      speed -= (RANDOM(gRng) & 1) * PIXEL(1.5);
      VELOCITY(p)->x = speed + -speed * 2 * p->work[2];
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      if (p->work[2] != 0) {
        if (p->pos.x > (p->home).x + PIXEL(80)) {
          p->pos.x = (p->home).x + PIXEL(80);
          p->mode[2]++;
        }
      } else {
        if (p->pos.x < (p->home).x - PIXEL(80)) {
          p->pos.x = (p->home).x - PIXEL(80);
          p->mode[2]++;
        }
      }
      _FUN_0801779c(p);
      break;
    }
    case 2: {
      p->work[2] = (RANDOM(gRng) & 1) * 12 + 8;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 29));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      _FUN_0801779c(p);
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      Hitbox_SetDefs(&p->body, &sDeathtanzProjHitboxDefs[4]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 30));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      _FUN_0801779c(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 31));
      VELOCITY(p)->x = (RANDOM(gRng) & 1) * PIXEL(0.5);
      VELOCITY(p)->x = (p->flags & X_FLIP) ? -VELOCITY(p)->x * 2 : 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      p->pos.x += VELOCITY(p)->x;
      if (p->flags & X_FLIP) {
        VELOCITY(p)->x -= 48;
        if (VELOCITY(p)->x < -PIXEL(6)) {
          VELOCITY(p)->x = -PIXEL(6);
        }
        if (p->pos.x < UNK_COORD(p)->x) {
          p->pos.x = UNK_COORD(p)->x;
          q->scytheBack = TRUE;
          p->mode[2]++;
        }
      } else {
        VELOCITY(p)->x += 48;
        if (VELOCITY(p)->x > PIXEL(6)) {
          VELOCITY(p)->x = PIXEL(6);
        }
        if (p->pos.x > UNK_COORD(p)->x) {
          p->pos.x = UNK_COORD(p)->x;
          q->scytheBack = TRUE;
          p->mode[2]++;
        }
      }
      _FUN_0801779c(p);
      break;
    }
    case 8: {
      p->work[2] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
        return;
      }
      _FUN_0801779c(p);
      break;
    }
  }
  if (q->mode[0] >= ENTITY_DIE) {
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  }
}

// ロックブレイカーの弾, 真上へ昇って画面の上から出たら消え, 種類 2 なら向いている側に岩を降らせる
static void DeathtanzProj_RockBreakerShot(DeathtanzProjectile* p) {
  Entity* q = p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sDeathtanzProjHitboxDefs[5]);
      SetSpriteAnimation(p, MOTION(OM055_DEATHTANZ_PROJECTILE, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.y -= PIXEL(7);
      if (p->pos.y < (p->home).y - PIXEL(192)) {
        if (p->work[2] == 2) {
          // IDIOM(plus-minus-n)
          s32 dx = p->work[3] * PIXEL(118) - PIXEL(59);
          CreateDeathtanzRock(q, p->pos.x + dx, p->pos.y, p->work[3]);
        }
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// ロックブレイカーで岩を斬る斬撃, アニメのコマに合わせて当たり判定を替え, 終わったら消える
static void DeathtanzProj_SlashArc(DeathtanzProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 24;
      SetSpriteAnimation(p, MOTION(OM055_DEATHTANZ_PROJECTILE, 2) + p->work[2]);
      SET_FACING(p, p->work[3]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sDeathtanzProjHitboxDefs[sDeathtanzSlashArcHitboxes[(p->motion).cmdIdx ^ p->work[2]]]);
      if (IsSpriteAnimEnd(p)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static void DeathtanzProj_PreUpdateNop(DeathtanzProjectile* p);

static const DeathtanzProjectileFunc sDeathtanzProjPreUpdates[5] = {
    DeathtanzProj_PreUpdateNop,
    DeathtanzProj_PreUpdateNop,
    DeathtanzProj_PreUpdateNop,
    DeathtanzProj_PreUpdateNop,
    DeathtanzProj_PreUpdateNop,
};  // 0x0836B0F4

static void DeathtanzProj_DancingScythe(DeathtanzProjectile* p);
static void DeathtanzProj_Scythe(DeathtanzProjectile* p);
static void DeathtanzProj_RazorArm(DeathtanzProjectile* p);
static void DeathtanzProj_RockBreakerShot(DeathtanzProjectile* p);
static void DeathtanzProj_SlashArc(DeathtanzProjectile* p);

static const DeathtanzProjectileFunc sDeathtanzProjUpdates[5] = {
    DeathtanzProj_DancingScythe,
    DeathtanzProj_Scythe,
    DeathtanzProj_RazorArm,
    DeathtanzProj_RockBreakerShot,
    DeathtanzProj_SlashArc,
};  // 0x0836B108

static const HitboxDef sDeathtanzProjHitboxDefs[10] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(40), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(50), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(26), PIXEL(50)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(4), PIXEL(2), PIXEL(40), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 0,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(20), PIXEL(19), PIXEL(8), PIXEL(51)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(60)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(57), -PIXEL(24), PIXEL(36), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(35), -PIXEL(11), PIXEL(37), PIXEL(13)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(57), -PIXEL(39), PIXEL(36), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(35), -PIXEL(53), PIXEL(37), PIXEL(13)},
     },
};  // 0x0836B11C

static const u8 sDeathtanzProjInitModes[5] = {0, 1, 2, 3, 4};  // 0x0836B20C

static const u8 sDeathtanzSlashArcHitboxes[2] = {6, 8};  // 0x0836B211
