#include "boss/baby_elf.h"

#include "camera.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"
#include "random.h"
#include "sound.h"
#include "stagerun.h"
#include "tile.h"
#include "trig.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct BabyElfProjectile {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 unk_b4[16];      // 0xB4
} BabyElfProjectile;
static_assert(sizeof(BabyElfProjectile) == sizeof(Projectile));

typedef void (*BabyElfProjectileFunc)(BabyElfProjectile*);

static const BabyElfProjectileFunc sBabyElfProjPreUpdates[7];
static const BabyElfProjectileFunc sBabyElfProjUpdates[7];
static const HitboxDef sBabyElfProjHitboxDefs[5];
static const u8 sBabyElfProjInitialModes[6];
static const s16 sBabyElfSparkleOrbShootDelays[4];
static const s16 sBabyElfSparkleOrbRadii[4];

void CreateBabyElfBurst(Entity*, s32, s32, s32, u8);
void CreateBabyElfDome(s32, s32);

// Baby Elf's projectile

static void BabyElfProj_Init(BabyElfProjectile* p);
static void BabyElfProj_Update(BabyElfProjectile* p);
static void BabyElfProj_Die(BabyElfProjectile* p);

const ProjectileRoutine gBabyElfProjectileRoutine = {
    [ENTITY_INIT] = (void*)BabyElfProj_Init,
    [ENTITY_UPDATE] = (void*)BabyElfProj_Update,
    [ENTITY_DIE] = (void*)BabyElfProj_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateBabyElfSparkleOrbs(Entity* q) {
  s32 i;
  for (i = 0; i < 4; i++) {
    BabyElfProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
    if (p != NULL) {
      INIT_PROJECTILE_ROUTINE(p, PROJ_13);
      p->work[0] = 5, p->work[2] = i;
      p->owner = q;
    }
  }
}

void CreateBabyElfSparkShot(s32 x, s32 y, u8 sineidx) {
  BabyElfProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_13);
    p->work[0] = 0;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = COS(sineidx) << 1;
    VELOCITY(p)->y = -(SIN(sineidx) << 1);
  }
}

void CreateBabyElfStickyShot(s32 x, s32 y, u8 work2) {
  BabyElfProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_13);
    p->work[0] = 1, p->work[2] = work2;
    UNK_COORD(p)->x = x, UNK_COORD(p)->y = y;
    // IDIOM(plus-minus-n)
    p->pos.x = x - PIXEL(4) + (RANDOM(gRng) & 0x7FF);
    p->pos.y = y;
  }
}

void CreateBabyElfVeilDust(Entity* q, s32 x, s32 y, u8 work2) {
  BabyElfProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_13);
    p->work[0] = 2;
    p->pos.x = x, p->pos.y = y;
    p->work[2] = work2;
    p->owner = q;
  }
}

void CreateBabyElfDropShot(Entity* q, s32 x, s32 y, u8 work2) {
  BabyElfProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_13);
    p->work[0] = 3, p->work[2] = work2;
    UNK_COORD(p)->x = x, UNK_COORD(p)->y = y;
    p->pos.x = x, p->pos.y = y;
    p->owner = q;
  }
}

static void CreateBabyElfGroundWave(Entity* q, s32 x, s32 y, u8 work2) {
  BabyElfProjectile* p = AllocEntityFirst(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_13);
    p->work[0] = 4, p->work[2] = work2;
    p->pos.x = x, p->pos.y = y;
    p->owner = q;
  }
}

static void BabyElfProj_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {}

static void BabyElfProj_Init(BabyElfProjectile* p) {
  SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sBabyElfProjInitialModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sBabyElfProjHitboxDefs, 1, BabyElfProj_OnHit);
  BabyElfProj_Update(p);
}

static void BabyElfProj_Update(BabyElfProjectile* p) {
  (sBabyElfProjPreUpdates[p->mode[1]])(p);
  (sBabyElfProjUpdates[p->mode[1]])(p);
}

static void BabyElfProj_Die(BabyElfProjectile* p) {
  EXIT_BODY(p);
  CreateBattleVFX(BATTLE_VFX_PUFF, &p->pos);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

static void BabyElfProj_PreUpdateNop(BabyElfProjectile* p) {}

// エルブズスパークの弾, 40 フレーム飛んでから点滅して消える
static void BabyElfProj_SparkShot(BabyElfProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sBabyElfProjHitboxDefs[0]);
      p->work[2] = 40;
      SetSpriteAnimation(p, MOTION(OM051_CREA_PREA, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      EXIT_BODY(p);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[2] > 4) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      } else {
        if (p->work[2] & 2) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ループショットで落とす弾, 4 発続けて落ち, ゼロに当たるとくっついて動きを遅くし, 128 フレーム経つか連打で外れる
static void BabyElfProj_StickyShot(BabyElfProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[3] = 8;
      Hitbox_SetDefs(&p->body, &sBabyElfProjHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(OM050_CREA_PREA, 3) + (RANDOM(gRng) & 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->work[2] < 3) && (p->work[3] != 0) && (--p->work[3] == 0)) {
        CreateBabyElfStickyShot(UNK_COORD(p)->x, UNK_COORD(p)->y, p->work[2] + 1);
      }
      if (((p->body).status & BODY_STATUS_HIT) && (Player_AddSlowdown(pZero2, 0) < 96)) {
        UNK_COORD(p)->x = p->pos.x - pZero2->pos.x;
        UNK_COORD(p)->y = p->pos.y - pZero2->pos.y;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      p->pos.y += PIXEL(1);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
    case 2: {
      EXIT_BODY(p);
      Player_AddSlowdown(pZero2, 12);
      p->work[2] = 128;
      VELOCITY(p)->x = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x = pZero2->pos.x + UNK_COORD(p)->x;
      p->pos.y = pZero2->pos.y + UNK_COORD(p)->y;
      VELOCITY(p)->x -= Player_CountButtonMashing(pZero2);
      if ((--p->work[2] == 0) || (VELOCITY(p)->x < 0) || ((pZero2->body).status & BODY_STATUS_DEAD) || ((pZero2->body).hp == 0)) {
        Player_RemoveSlowdown(pZero2, 12);
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->work[2] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->pos.x = pZero2->pos.x + UNK_COORD(p)->x;
      p->pos.y = pZero2->pos.y + UNK_COORD(p)->y;
      UNK_COORD(p)->y += PIXEL(1);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// シャイニングヴェールの光の粉, 弧を描いて回ってから横へ飛んでいく
static void BabyElfProj_VeilDust(BabyElfProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sBabyElfProjHitboxDefs[2]);
      SET_FACING(p, p->work[2] ^ 1);
      p->palID = 1;
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM049_CREA_PREA, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM049_CREA_PREA, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (++p->work[3] > 42) {
        p->mode[2]++;
      }
      if (p->work[2]) {
        p->pos.x -= SIN(p->work[3] * 15 / 10) * 3;
      } else {
        p->pos.x += SIN(p->work[3] * 15 / 10) * 3;
      }
      p->pos.y += COS(p->work[3] * 15 / 10) * 3;
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      UNK_COORD(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UNK_COORD(p)->x += 3;
      if (UNK_COORD(p)->x > 170) {
        p->mode[2]++;
      }
      if (p->work[2]) {
        p->pos.x -= COS(UNK_COORD(p)->x * 15 / 10) * 3;
      } else {
        p->pos.x += COS(UNK_COORD(p)->x * 15 / 10) * 3;
      }
      p->pos.y -= SIN(UNK_COORD(p)->x * 15 / 10) * 3;
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      // FAKEMATCH(plus-minus-n)
      s32 dx = PIXEL(3);
      dx -= p->work[2] * PIXEL(6);
      VELOCITY(p)->x = dx;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      p->pos.x += VELOCITY(p)->x;
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (((Entity*)p->owner)->mode[0] >= ENTITY_DIE) {
    if ((++((s32*)p->data)[1] > 15) ? (((s32*)p->data)[1] & 2) : (((s32*)p->data)[1] & 1)) {
      p->flags |= DISPLAY;
    } else {
      p->flags &= ~DISPLAY;
    }
    if (((s32*)p->data)[1] > 30) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    }
  }
}

// 合体時の弾, 3 発続けて落ち, 床に着くと左右に波を走らせる (1 発目は爆発とドームも出す)
static void BabyElfProj_DropShot(BabyElfProjectile* p) {
  Entity* q = (Entity*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 24;
      Hitbox_SetDefs(&p->body, &sBabyElfProjHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM052_CREA_PREA, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->work[3] = 1;
      SetSpriteAnimation(p, MOTION(OM052_CREA_PREA, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 dy;
      if ((p->work[2] < 2) && (p->work[3] != 0) && (--p->work[3] == 0)) {
        CreateBabyElfDropShot(q, UNK_COORD(p)->x, UNK_COORD(p)->y, p->work[2] + 1);
      }
      p->pos.y += PIXEL(2.5);
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy < 0) {
        p->pos.y += dy;
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
        if (p->work[2] == 0) {
          s32 i;
          for (i = 0; i < 3; i++) {
            CreateBabyElfBurst(q, p->pos.x, p->pos.y, PIXEL(1), i * 0x20 + 0x20);
          }
          CreateBabyElfDome(p->pos.x, p->pos.y);
        }
        CreateBabyElfGroundWave(q, p->pos.x, p->pos.y, 0);
        CreateBabyElfGroundWave(q, p->pos.x, p->pos.y, 1);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 着弾した所から左右に床を走る波, 画面外に出るか Baby Elf が倒れたら消える
static void BabyElfProj_GroundWave(BabyElfProjectile* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 24;
      Hitbox_SetDefs(&p->body, &sBabyElfProjHitboxDefs[3]);
      SetSpriteAnimation(p, MOTION(OM052_CREA_PREA, 3));
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[2] * PIXEL(7) - PIXEL(3.5);
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (((Entity*)p->owner)->mode[0] >= ENTITY_DIE) {
    if ((++((s32*)p->data)[1] > 15) ? (((s32*)p->data)[1] & 2) : (((s32*)p->data)[1] & 1)) {
      p->flags |= DISPLAY;
    } else {
      p->flags &= ~DISPLAY;
    }
    if (((s32*)p->data)[1] > 30) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
    }
  }
}

// スインギングスパークルの光の玉, Baby Elf の周りを回り, 部屋を 1 周したら決まった角度で止まって撃ちに移る
static void BabyElfProj_SparkleOrb(BabyElfProjectile* p) {
  BabyElf* q = (BabyElf*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sBabyElfProjHitboxDefs[3]);
      UNK_COORD(p)->y = 0;
      VELOCITY(p)->x = sBabyElfSparkleOrbRadii[p->work[2]];
      SetSpriteAnimation(p, MOTION(OM052_CREA_PREA, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UNK_COORD(p)->x = 0;
      SetSpriteAnimation(p, MOTION(OM052_CREA_PREA, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UNK_COORD(p)->x += 4;
      if (UNK_COORD(p)->x > 0x200) {
        UNK_COORD(p)->x = 0x200;
      }
      UNK_COORD(p)->y += UNK_COORD(p)->x;
      UpdateSpriteAnimation(p);
      if (q->loopDone) {
        if (((UNK_COORD(p)->y % 0x10000) >= 0x5F00) && ((UNK_COORD(p)->y % 0x10000) < 0x6100)) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 4: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UNK_COORD(p)->x -= 16;
      if (UNK_COORD(p)->x == 0) {
        UNK_COORD(p)->y = 0;
        p->mode[1] = 6;
        p->mode[2] = 0;
      }
      UNK_COORD(p)->y += UNK_COORD(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
  // FAKEMATCH(staged-store)
  p->pos.x = q->pos.x;
  p->pos.x += Q8_MUL(COS(UNK_COORD(p)->y >> 8), VELOCITY(p)->x);
  p->pos.y = q->pos.y;
  p->pos.y += Q8_MUL(SIN(UNK_COORD(p)->y >> 8), VELOCITY(p)->x);
  if (q->mode[0] >= ENTITY_DIE) {
    s32 i;
    for (i = 0; i < 4; i++) {
      CreateBabyElfBurst((Entity*)q, p->pos.x, p->pos.y, PIXEL(1), i * 0x40 + 0x20);
    }
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// スインギングスパークルの光の玉, 玉ごとに決まった時間待ってからゼロへ飛び, 壁に当たると爆発する
static void BabyElfProj_SparkleOrbShoot(BabyElfProjectile* p) {
  Entity* q = (Entity*)p->owner;
  s32 i;
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->x = sBabyElfSparkleOrbShootDelays[p->work[2]];
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--UNK_COORD(p)->x == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      s32 dx, dy, y, len;
      PlaySound(SE_BABY_ELF_118);
      dx = pZero2->pos.x - p->pos.x;
      y = p->pos.y + PIXEL(24);
      dy = pZero2->pos.y - y;
      len = Sqrt((dx >> 8) * (dx >> 8) + (dy >> 8) * (dy >> 8)) << 8;
      VELOCITY(p)->x = (dx * PIXEL(1)) / len * 5;
      VELOCITY(p)->y = (dy * PIXEL(1)) / len * 5;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        for (i = 0; i < 3; i++) {
          CreateBabyElfBurst(q, p->pos.x, p->pos.y, PIXEL(1), i * 0x20 + 0x20);
        }
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if (q->mode[0] >= ENTITY_DIE) {
    for (i = 0; i < 4; i++) {
      CreateBabyElfBurst(q, p->pos.x, p->pos.y, PIXEL(1), i * 0x40 + 0x20);
    }
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

static void BabyElfProj_PreUpdateNop(BabyElfProjectile* p);

static const BabyElfProjectileFunc sBabyElfProjPreUpdates[7] = {
    BabyElfProj_PreUpdateNop,
    BabyElfProj_PreUpdateNop,
    BabyElfProj_PreUpdateNop,
    BabyElfProj_PreUpdateNop,
    BabyElfProj_PreUpdateNop,
    BabyElfProj_PreUpdateNop,
    BabyElfProj_PreUpdateNop,
};

static void BabyElfProj_SparkShot(BabyElfProjectile* p);
static void BabyElfProj_StickyShot(BabyElfProjectile* p);
static void BabyElfProj_VeilDust(BabyElfProjectile* p);
static void BabyElfProj_DropShot(BabyElfProjectile* p);
static void BabyElfProj_GroundWave(BabyElfProjectile* p);
static void BabyElfProj_SparkleOrb(BabyElfProjectile* p);
static void BabyElfProj_SparkleOrbShoot(BabyElfProjectile* p);

static const BabyElfProjectileFunc sBabyElfProjUpdates[7] = {
    BabyElfProj_SparkShot,
    BabyElfProj_StickyShot,
    BabyElfProj_VeilDust,
    BabyElfProj_DropShot,
    BabyElfProj_GroundWave,
    BabyElfProj_SparkleOrb,
    BabyElfProj_SparkleOrbShoot,
};

static const HitboxDef sBabyElfProjHitboxDefs[5] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 255,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(10)},
     },
};  // 0x0836B050

static const u8 sBabyElfProjInitialModes[6] = {0, 1, 2, 3, 4, 5};

static const s16 sBabyElfSparkleOrbRadii[4] = {PIXEL(48), PIXEL(32), -PIXEL(32), -PIXEL(48)};  // 0x0836B0CE

static const s16 sBabyElfSparkleOrbShootDelays[4] = {
    0x30,
    0x90,
    0xC0,
    0x60,
};
