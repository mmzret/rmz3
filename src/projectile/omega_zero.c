#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "random.h"
#include "stagerun.h"
#include "trig.h"

typedef struct OmegaZeroProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[16];      // 0xB4
} OmegaZeroProjectile;
static_assert(sizeof(OmegaZeroProjectile) == sizeof(Projectile));

typedef void (*OmegaZeroProjectileFunc)(OmegaZeroProjectile*);
void CreateOmegaZeroWaveTrail(s32, s32);

static void OmegaZeroProj_Init(OmegaZeroProjectile* p);
static void OmegaZeroProj_Update(OmegaZeroProjectile* p);
static void OmegaZeroProj_Die(OmegaZeroProjectile* p);

const ProjectileRoutine gOmegaZeroProjectileRoutine = {
    [ENTITY_INIT] = (void*)OmegaZeroProj_Init,
    [ENTITY_UPDATE] = (void*)OmegaZeroProj_Update,
    [ENTITY_DIE] = (void*)OmegaZeroProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateOzArcBlade(Entity* e, u8 n) {
  OmegaZeroProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_OMEGA_ZERO);
    p->work[0] = 2;
    p->pos.x = e->pos.x, p->pos.y = e->pos.y;
    p->work[2] = n;
    p->work[3] = (e->flags >> 4) & 1;
  }
}

void CreateMessenkou(Entity* e) {
  s32 i;
  for (i = 0; i < 5; i++) {
    OmegaZeroProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
    if (p != NULL) {
      INIT_PROJECTILE_ROUTINE(p, PROJ_OMEGA_ZERO);
      p->work[0] = 1;
      p->pos.x = e->pos.x, p->pos.y = e->pos.y;
      p->work[2] = i;
    }
  }
}

Projectile* CreateOmegaZeroSaber(Entity* e, u8 kind) {
  OmegaZeroProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_OMEGA_ZERO);
    p->work[0] = 0, p->work[1] = kind;
    p->owner = e;
  }
  return (Projectile*)p;
}

// 0x080AE300
void CreateRekkoha(Entity* e, u8 n) {
  OmegaZeroProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_OMEGA_ZERO);
    p->work[0] = 3;
    p->work[2] = n * 51;
    p->owner = e;
    p->pos.y = e->pos.y - PIXEL(48);
  }
}

void CreateDoubleChargeWave1(Entity* q) {
  OmegaZeroProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_OMEGA_ZERO);
    p->work[0] = 4;
    p->work[2] = (q->flags & X_FLIP) != 0;

    {
      // p->pos.x = (q->flags & X_FLIP) ? q->pos.x - PIXEL(26) : q->pos.x + PIXEL(26);
      s32 qx = q->pos.x;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = qx - PIXEL(26);
      p->pos.x += (q->flags & X_FLIP) ? PIXEL(26) * 2 : 0;
    }
    p->pos.y = q->pos.y - PIXEL(23);
  }
}

void CreateDoubleChargeWave2(Entity* q) {
  OmegaZeroProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_OMEGA_ZERO);
    p->work[0] = 5;
    p->work[2] = (q->flags & X_FLIP) != 0;

    {
      // p->pos.x = (q->flags & X_FLIP) ? q->pos.x - PIXEL(26) : q->pos.x + PIXEL(26);
      s32 qx = q->pos.x;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = qx - PIXEL(26);
      p->pos.x += (q->flags & X_FLIP) ? PIXEL(26) * 2 : 0;
    }
    p->pos.y = q->pos.y - PIXEL(23);
  }
}

void CreateDoubleChargeWave3(Entity* q) {
  OmegaZeroProjectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_OMEGA_ZERO);
    p->work[0] = 6;
    p->work[2] = (q->flags & X_FLIP) != 0;
    {
      // p->pos.x = (q->flags & X_FLIP) ? q->pos.x - PIXEL(40) : q->pos.x + PIXEL(40);
      s32 qx = q->pos.x;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = qx - PIXEL(40);
      p->pos.x += (q->flags & X_FLIP) ? PIXEL(40) * 2 : 0;
    }
    p->pos.y = q->pos.y - PIXEL(15);
  }
}

static const u8 sOmegaZeroProjInitModes[8];
static const HitboxDef sOmegaZeroProjHitboxDefs_0836c9c0[41];

// 0x080AE4D8
static void OmegaZeroProj_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static void OmegaZeroProj_Init(OmegaZeroProjectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sOmegaZeroProjInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, &sOmegaZeroProjHitboxDefs_0836c9c0[0], 1, OmegaZeroProj_OnHit);
  OmegaZeroProj_Update(p);
}

static void OmegaZeroProj_PreUpdateNop(OmegaZeroProjectile* _);
static void OmegaZeroProj_UpdateSaber(OmegaZeroProjectile* p);
static void OmegaZeroProj_UpdateMessenkou(OmegaZeroProjectile* p);
static void OmegaZeroProj_UpdateArcBlade(OmegaZeroProjectile* p);
static void OmegaZeroProj_UpdateRekkoha(OmegaZeroProjectile* p);
static void OmegaZeroProj_UpdateDoubleChargeWave1(OmegaZeroProjectile* p);
static void OmegaZeroProj_UpdateDoubleChargeWave2(OmegaZeroProjectile* p);
static void OmegaZeroProj_UpdateDoubleChargeWave3(OmegaZeroProjectile* p);

static void OmegaZeroProj_Update(OmegaZeroProjectile* p) {
  static const OmegaZeroProjectileFunc sOmegaZeroProjPreUpdates[7] = {
      OmegaZeroProj_PreUpdateNop,
      OmegaZeroProj_PreUpdateNop,
      OmegaZeroProj_PreUpdateNop,
      OmegaZeroProj_PreUpdateNop,
      OmegaZeroProj_PreUpdateNop,
      OmegaZeroProj_PreUpdateNop,
      OmegaZeroProj_PreUpdateNop,
  };
  static const OmegaZeroProjectileFunc sOmegaZeroProjUpdates[7] = {
      OmegaZeroProj_UpdateSaber,  // All Saber Attack
      OmegaZeroProj_UpdateMessenkou,
      OmegaZeroProj_UpdateArcBlade,
      OmegaZeroProj_UpdateRekkoha,
      OmegaZeroProj_UpdateDoubleChargeWave1,  // 1st shot
      OmegaZeroProj_UpdateDoubleChargeWave2,  // 2nd shot
      OmegaZeroProj_UpdateDoubleChargeWave3,  // O-Saber wave
  };
  (sOmegaZeroProjPreUpdates[p->mode[1]])(p);
  (sOmegaZeroProjUpdates[p->mode[1]])(p);
}

static void OmegaZeroProj_Die(OmegaZeroProjectile* p) {
  EXIT_BODY(p);
  p->flags &= ~(DISPLAY);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void OmegaZeroProj_PreUpdateNop(OmegaZeroProjectile* _) {}

// 01 00 xx --
extern const MotionID gOmegaZeroSaberMotions[16];
extern const HitboxDef* const* const PTR_ARRAY_0836d28c[16];

static void OmegaZeroProj_UpdateSaber(OmegaZeroProjectile* p) {
  Entity* parent = p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteTableChara(p);
      p->tileNum = 512, p->palID = 5;
      SetSpriteAnimation(p, gOmegaZeroSaberMotions[p->work[1]]);
      SET_FACING(p, (parent->flags & X_FLIP) != 0);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = parent->pos.x;
      p->pos.y = parent->pos.y;
      if (p->work[1] > 9) {
        _FUN_0801779c(p);
        UpdateSpriteAnimation(p);
      } else {
        UpdateSpriteAnimation(p);
      }
      Hitbox_SetDefs(&p->body, PTR_ARRAY_0836d28c[p->work[1]][(p->motion).cmdIdx]);
      if (IsSpriteAnimEnd(p)) {
        SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
  if (parent->mode[0] > 1) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// 01 01 xx --
// 滅閃光の弾, 5 方向へ扇状に飛び, 時間が過ぎて画面外に出たら消える
static void OmegaZeroProj_UpdateMessenkou(OmegaZeroProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Rotatable(p);
      p->angle = 0x80 - p->work[2] * 0x20;
      Hitbox_SetDefs(&p->body, &sOmegaZeroProjHitboxDefs_0836c9c0[3]);
      VELOCITY(p)->x = Q8_MUL(COS(p->work[2] * 0x20), PIXEL(2.5));
      VELOCITY(p)->y = -Q8_MUL(SIN(p->work[2] * 0x20), PIXEL(2.5));
      SetSpriteAnimation(p, MOTION(OM128_UNK, 1));
      p->work[2] = 128;  // lifetime
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || (--p->work[2] == 0)) {
        if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      }
      break;
    }
  }
}

// 01 02 xx --
// 円月輪のような刃, n 番目の角度へ飛び, 時間が過ぎて画面外に出たら消える
static void OmegaZeroProj_UpdateArcBlade(OmegaZeroProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      u8 a;
      Hitbox_SetDefs(&p->body, &sOmegaZeroProjHitboxDefs_0836c9c0[0]);
      EnableSpriteAnimation_Rotatable(p);
      a = 0x80;
      a -= p->work[2] * 0x80 / 6;
      if (p->work[3]) {
        a = 0x80 - a;
      }
      p->angle = a + 0x80;
      VELOCITY(p)->x = Q8_MUL(COS(a), PIXEL(2.5));
      VELOCITY(p)->y = Q8_MUL(SIN(a), PIXEL(2.5));
      SetSpriteAnimation(p, MOTION(OM128_UNK, 9));
      p->work[3] = 128;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || (--p->work[2] == 0)) {
        if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      }
      break;
    }
  }
}

// 01 03 xx --
// 裂光覇の光の柱, Omega Zero を中心に左右へ回り込みながら奥と手前を行き来し, 時間が過ぎたら消える
static void OmegaZeroProj_UpdateRekkoha(OmegaZeroProjectile* p) {
  Entity* parent = p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sOmegaZeroProjHitboxDefs_0836c9c0[8]);
      p->work[3] = 76;
      SetSpriteAnimation(p, MOTION(OM128_UNK, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // FAKEMATCH(staged-store)
      p->pos.x = parent->pos.x;
      p->pos.x += COS(p->work[2]) * 24;
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx > 2) {
        Hitbox_SetDefs(&p->body, &sOmegaZeroProjHitboxDefs_0836c9c0[4]);
        if (parent->flags & X_FLIP) {
          p->work[2] += 4;
        } else {
          p->work[2] -= 4;
        }
      }
      if ((--p->work[3] == 0) || (parent->mode[0] >= ENTITY_DIE)) {
        p->mode[2]++;
      }
      if (p->work[2] > 0x80) {
        p->renderPrio = 23;
      } else {
        p->renderPrio = 25;
      }
      break;
    }
    case 2: {
      EXIT_BODY(p);
      SetSpriteAnimation(p, MOTION(OM128_UNK, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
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

// 01 04 xx --
static void OmegaZeroProj_UpdateDoubleChargeWave1(OmegaZeroProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sOmegaZeroProjHitboxDefs_0836c9c0[5]);
      SET_FACING(p, p->work[2]);
      VELOCITY(p)->x = p->work[2] * PIXEL(9) - PIXEL(9) / 2;
      p->work[2] = 128;  // lifetime
      SetSpriteAnimation(p, MOTION(OM128_UNK, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx > 2) p->pos.x += VELOCITY(p)->x;
      // 128フレーム経過 or 画面外に出たら消える
      if (p->work[2] == 0 || (--p->work[2] == 0)) {
        if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      }
      break;
    }
  }
}

// 01 05 xx --
// ダブルチャージの 2 発目, 4 フレームごとに後ろへ尾を残しながら進み, 時間が過ぎて画面外に出たら消える
static void OmegaZeroProj_UpdateDoubleChargeWave2(OmegaZeroProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sOmegaZeroProjHitboxDefs_0836c9c0[6]);
      SET_FACING(p, p->work[2]);
      VELOCITY(p)->x = p->work[2] * PIXEL(9) - PIXEL(9) / 2;
      UNK_COORD(p)->x = 128;  // lifetime
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM128_UNK, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      if (p->work[3] % 4 == 0) {
        // IDIOM(plus-minus-n)
        s32 x = p->pos.x - (p->work[2] * 2 - 1) * PIXEL(16);
        // IDIOM(plus-minus-n)
        s32 dy = (RANDOM(gRng) & 0xFFF) - PIXEL(8);
        CreateOmegaZeroWaveTrail(x, p->pos.y + dy);
      }
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx > 3) p->pos.x += VELOCITY(p)->x;
      if (UNK_COORD(p)->x == 0 || (--UNK_COORD(p)->x == 0)) {
        if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      }
      break;
    }
  }
}

// 01 06 xx --
static void OmegaZeroProj_UpdateDoubleChargeWave3(OmegaZeroProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sOmegaZeroProjHitboxDefs_0836c9c0[7]);
      SET_FACING(p, p->work[2]);
      VELOCITY(p)->x = p->work[2] * PIXEL(9) - PIXEL(9) / 2;
      UNK_COORD(p)->x = 128;  // lifetime
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM128_UNK, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      // 128フレーム経過 or 画面外に出たら消える
      if (UNK_COORD(p)->x == 0 || (--UNK_COORD(p)->x == 0)) {
        if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      }
      break;
    }
  }
}

static const HitboxDef sOmegaZeroProjHitboxDefs_0836c9c0[41] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(4), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(2), -PIXEL(6), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(2), PIXEL(6), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(15), PIXEL(15)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(14), -PIXEL(76)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(6), PIXEL(0), PIXEL(25), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(6), PIXEL(0), PIXEL(25), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(3), -PIXEL(1), PIXEL(10), PIXEL(31)},
     },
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
     role : ROLE_PLAYER,
     damage : 2,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(32), -PIXEL(18), PIXEL(38), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 2,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 1}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(8), -PIXEL(34), PIXEL(58), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 2,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 1}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(13), -PIXEL(33), PIXEL(16), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(32), -PIXEL(18), PIXEL(38), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 1}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(8), -PIXEL(34), PIXEL(58), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 1}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(13), -PIXEL(33), PIXEL(16), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 2}},
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(15), -PIXEL(34), PIXEL(56), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 2}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(39), -PIXEL(18), PIXEL(26), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 2}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(22), PIXEL(0), PIXEL(47), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 2}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(14), PIXEL(1), PIXEL(30), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 2}},
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(15), -PIXEL(34), PIXEL(56), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 2}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(39), -PIXEL(18), PIXEL(26), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 2}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(22), PIXEL(0), PIXEL(47), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 2}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(14), PIXEL(1), PIXEL(30), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 4}},
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(15), -PIXEL(34), PIXEL(56), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 4}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(39), -PIXEL(18), PIXEL(26), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 4}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(22), PIXEL(0), PIXEL(47), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 4}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(14), PIXEL(1), PIXEL(30), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 3}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(6), -PIXEL(2), PIXEL(8), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 3}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(19), -PIXEL(17), PIXEL(9), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 3}},
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(20), -PIXEL(28), PIXEL(14), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 3}},
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(49), PIXEL(34), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 3}},
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(30), -PIXEL(49), PIXEL(28), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 3}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(42), -PIXEL(25), PIXEL(23), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 3}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(33), -PIXEL(3), PIXEL(29), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 5}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(6), -PIXEL(2), PIXEL(8), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 5}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(19), -PIXEL(17), PIXEL(9), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 5}},
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(20), -PIXEL(28), PIXEL(14), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 5}},
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(49), PIXEL(34), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 5}},
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(30), -PIXEL(49), PIXEL(28), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 5}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(42), -PIXEL(25), PIXEL(23), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 5}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(33), -PIXEL(3), PIXEL(29), PIXEL(10)},
     },
};  // 0x0836C9C0

// clang-format off
static const HitboxDef *const PTR_ARRAY_0836cd98[8] = {
  [0] = &(sOmegaZeroProjHitboxDefs_0836c9c0[9]),
  [1] = &(sOmegaZeroProjHitboxDefs_0836c9c0[9]),
  [2] = &(sOmegaZeroProjHitboxDefs_0836c9c0[10]),
  [3] = &(sOmegaZeroProjHitboxDefs_0836c9c0[11]),
  [4] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [5] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [6] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [7] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

static const HitboxDef *const PTR_ARRAY_0836cdb8[8] = {
  [0] = &(sOmegaZeroProjHitboxDefs_0836c9c0[12]),
  [1] = &(sOmegaZeroProjHitboxDefs_0836c9c0[12]),
  [2] = &(sOmegaZeroProjHitboxDefs_0836c9c0[13]),
  [3] = &(sOmegaZeroProjHitboxDefs_0836c9c0[14]),
  [4] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [5] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [6] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [7] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

const HitboxDef *const PTR_ARRAY_0836cdd8[7] = {
  [0] = &(sOmegaZeroProjHitboxDefs_0836c9c0[15]),
  [1] = &(sOmegaZeroProjHitboxDefs_0836c9c0[15]),
  [2] = &(sOmegaZeroProjHitboxDefs_0836c9c0[17]),
  [3] = &(sOmegaZeroProjHitboxDefs_0836c9c0[18]),
  [4] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [5] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [6] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

const HitboxDef *const PTR_ARRAY_0836cdf4[7] = {
  [0] = &(sOmegaZeroProjHitboxDefs_0836c9c0[19]),
  [1] = &(sOmegaZeroProjHitboxDefs_0836c9c0[19]),
  [2] = &(sOmegaZeroProjHitboxDefs_0836c9c0[21]),
  [3] = &(sOmegaZeroProjHitboxDefs_0836c9c0[22]),
  [4] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [5] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [6] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

const HitboxDef *const PTR_ARRAY_0836ce10[7] = {
  [0] = &(sOmegaZeroProjHitboxDefs_0836c9c0[23]),
  [1] = &(sOmegaZeroProjHitboxDefs_0836c9c0[23]),
  [2] = &(sOmegaZeroProjHitboxDefs_0836c9c0[25]),
  [3] = &(sOmegaZeroProjHitboxDefs_0836c9c0[26]),
  [4] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [5] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [6] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

const HitboxDef *const PTR_ARRAY_0836ce2c[11] = {
  [0] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[27]),
  [1] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[28]),
  [2] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[28]),
  [3] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[28]),
  [4] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[29]),
  [5] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[29]),
  [6] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[31]),
  [7] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[33]),
  [8] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [9] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [10] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

const HitboxDef *const PTR_ARRAY_0836ce58[11] = {
  [0] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[34]),
  [1] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[35]),
  [2] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[35]),
  [3] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[35]),
  [4] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[36]),
  [5] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[36]),
  [6] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[38]),
  [7] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[40]),
  [8] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [9] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
  [10] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};
// clang-format on

const HitboxDef gOmegaZeroProjHitboxDefs_0836ce84[5] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 7}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-27), PIXEL(-6), PIXEL(28), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 7}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(1), PIXEL(-14), PIXEL(28), PIXEL(13)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 4}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-24), PIXEL(-16), PIXEL(29), PIXEL(57)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 4}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-17), PIXEL(-41), PIXEL(32), PIXEL(21)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 4}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-13), PIXEL(-43), PIXEL(26), PIXEL(17)},
     },
};

const HitboxDef* const PTR_ARRAY_0836cefc[2] = {
    [0] = &(gOmegaZeroProjHitboxDefs_0836ce84[1]),
    [1] = &(gOmegaZeroProjHitboxDefs_0836ce84[0]),
};

const HitboxDef* const PTR_ARRAY_0836cf04[4] = {
    [0] = &(gOmegaZeroProjHitboxDefs_0836ce84[2]),
    [1] = &(gOmegaZeroProjHitboxDefs_0836ce84[2]),
    [2] = &(gOmegaZeroProjHitboxDefs_0836ce84[3]),
    [3] = &(gOmegaZeroProjHitboxDefs_0836ce84[4]),
};

const HitboxDef* const PTR_ARRAY_0836cf14[2] = {
    [0] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
    [1] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

const HitboxDef gOmegaZeroProjHitboxDefs_0836cf1c[12] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 3}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(15), PIXEL(-12), PIXEL(14), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x03}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-15), PIXEL(-13), PIXEL(58), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x03}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-26), PIXEL(-48), PIXEL(33), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x03}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-16), PIXEL(-50), PIXEL(13), PIXEL(28)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x03}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(15), PIXEL(-12), PIXEL(14), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x03}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-15), PIXEL(-13), PIXEL(58), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x03}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-26), PIXEL(-48), PIXEL(33), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x03}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-16), PIXEL(-50), PIXEL(13), PIXEL(28)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x06}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(15), PIXEL(-12), PIXEL(14), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x06}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-15), PIXEL(-13), PIXEL(58), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x06}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(-26), PIXEL(-48), PIXEL(33), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x06}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-16), PIXEL(-50), PIXEL(13), PIXEL(28)},
     },
};

// clang-format off

static const HitboxDef *const PTR_ARRAY_0836d03c[8] = {
    [0] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[0]),
    [1] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[1]),
    [2] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[1]),
    [3] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[2]),
    [4] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[3]),
    [5] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[3]),
    [6] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
    [7] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

static const HitboxDef *const PTR_ARRAY_0836d05c[8] = {
    [0] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[4]),
    [1] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[5]),
    [2] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[5]),
    [3] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[6]),
    [4] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[7]),
    [5] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[7]),
    [6] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
    [7] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

static const HitboxDef *const PTR_ARRAY_0836d07c[8] = {
    [0] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[8]),
    [1] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[9]),
    [2] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[9]),
    [3] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[10]),
    [4] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[11]),
    [5] =  &(gOmegaZeroProjHitboxDefs_0836cf1c[11]),
    [6] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
    [7] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

// clang-format on

static const HitboxDef sOmegaZeroProjHitboxDefs_0836d09c[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 5,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x04}},
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(18), PIXEL(-24), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 5,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x04}},
     hitzone : 0x00,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-9), PIXEL(-25), PIXEL(50), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 5,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x04}},
     hitzone : 0x00,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-30), PIXEL(-14), PIXEL(22), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 5,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD, comboLv : 0x04}},
     hitzone : 0x00,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(-55), PIXEL(-30), PIXEL(30), PIXEL(60)},
     },
};

// clang-format off
static const HitboxDef *const PTR_ARRAY_0836d0fc[10] = {
    [0] =  &(sOmegaZeroProjHitboxDefs_0836d09c[0]),
    [1] =  &(sOmegaZeroProjHitboxDefs_0836d09c[0]),
    [2] =  &(sOmegaZeroProjHitboxDefs_0836d09c[1]),
    [3] =  &(sOmegaZeroProjHitboxDefs_0836d09c[2]),
    [4] =  &(sOmegaZeroProjHitboxDefs_0836d09c[2]),
    [5] =  &(sOmegaZeroProjHitboxDefs_0836d09c[2]),
    [6] =  &(sOmegaZeroProjHitboxDefs_0836d09c[2]),
    [7] =  &(sOmegaZeroProjHitboxDefs_0836d09c[2]),
    [8] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
    [9] =  &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};
// clang-format on

static const HitboxDef sOmegaZeroProjHitboxDefs_0836d124[11] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(3), -PIXEL(26), PIXEL(36), PIXEL(44)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(5), -PIXEL(38), PIXEL(42), PIXEL(29)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(26), -PIXEL(31), PIXEL(31), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(28), -PIXEL(13), PIXEL(30), PIXEL(44)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(20), PIXEL(10), PIXEL(40), PIXEL(31)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(12), PIXEL(42), PIXEL(29)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(19), PIXEL(3), PIXEL(31), PIXEL(40)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(22), -PIXEL(14), PIXEL(30), PIXEL(44)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(13), -PIXEL(35), PIXEL(40), PIXEL(31)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(25), -PIXEL(19), PIXEL(32), PIXEL(50)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_PLAYER,
     damage : 3,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(23), -PIXEL(7), PIXEL(28), PIXEL(24)},
     },
};

// clang-format off
static const HitboxDef *const PTR_ARRAY_0836d22c[12] = {
    [0] =  &(sOmegaZeroProjHitboxDefs_0836d124[0]),
    [1] =  &(sOmegaZeroProjHitboxDefs_0836d124[1]),
    [2] =  &(sOmegaZeroProjHitboxDefs_0836d124[2]),
    [3] =  &(sOmegaZeroProjHitboxDefs_0836d124[3]),
    [4] =  &(sOmegaZeroProjHitboxDefs_0836d124[4]),
    [5] =  &(sOmegaZeroProjHitboxDefs_0836d124[5]),
    [6] =  &(sOmegaZeroProjHitboxDefs_0836d124[6]),
    [7] =  &(sOmegaZeroProjHitboxDefs_0836d124[7]),
    [8] =  &(sOmegaZeroProjHitboxDefs_0836d124[8]),
    [9] =  &(sOmegaZeroProjHitboxDefs_0836d124[1]),
    [10] = &(sOmegaZeroProjHitboxDefs_0836d124[9]),
    [11] = &(sOmegaZeroProjHitboxDefs_0836d124[10]),
};
// clang-format on

static const HitboxDef* const PTR_ARRAY_0836d25c[2] = {
    [0] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
    [1] = &(sOmegaZeroProjHitboxDefs_0836c9c0[8]),
};

// p->work[0] -> p->mode[1]
static const u8 sOmegaZeroProjInitModes[8] = {
    0,
    1,
    2,
    3,
    4,
    5,
    6,
    0,
};

const MotionID gOmegaZeroSaberMotions[16] = {
    MOTION(CM088_TRIPLE_SLASH_1, 0),
    MOTION(CM089_TRIPLE_SLASH_2, 0),
    MOTION(CM090_TRIPLE_SLASH_3, 0),
    MOTION(CM091_SLUSH_UP, 0),
    MOTION(CM092_TENRETSUJIN, 0),
    MOTION(CM092_TENRETSUJIN, 1),
    MOTION(CM092_TENRETSUJIN, 2),
    MOTION(CM064_SABER_CHARGE, 0),
    MOTION(CM099_SABER, 0),
    MOTION(CM098_SABER_CHARGE, 1),
    MOTION(CM088_TRIPLE_SLASH_1, 0),
    MOTION(CM089_TRIPLE_SLASH_2, 0),
    MOTION(CM091_SLUSH_UP, 0),
    MOTION(CM089_TRIPLE_SLASH_2, 0),
    MOTION(CM090_TRIPLE_SLASH_3, 0),
    MOTION(CM091_SLUSH_UP, 0),
};

const HitboxDef* const* const PTR_ARRAY_0836d28c[16] = {
    PTR_ARRAY_0836cd98,
    PTR_ARRAY_0836cdd8,
    PTR_ARRAY_0836ce2c,
    PTR_ARRAY_0836d03c,
    PTR_ARRAY_0836cefc,
    PTR_ARRAY_0836cf04,
    PTR_ARRAY_0836cf14,
    PTR_ARRAY_0836d0fc,
    PTR_ARRAY_0836d22c,
    PTR_ARRAY_0836d25c,
    PTR_ARRAY_0836cdb8,
    PTR_ARRAY_0836cdf4,
    PTR_ARRAY_0836d05c,
    PTR_ARRAY_0836ce10,
    PTR_ARRAY_0836ce58,
    PTR_ARRAY_0836d07c,
};
