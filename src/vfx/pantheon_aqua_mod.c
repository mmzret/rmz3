#include "boss/pantheon_aqua_mod.h"

#include "entity_pool.h"
#include "global.h"
#include "palette_animation.h"
#include "vfx.h"

// 改造パンテオンアクア戦の VFX (ダークエルフのきらめき, レーザーの予兆, 岩の欠片など)

// Entity.work[0]
enum {
  PAQUA_MOD_SPARKLE = 0,  // ダークエルフのきらめき (OM081 anim 2..5 から乱数で選ぶ) (PantheonAquaModObj_Mode1)
  PAQUA_MOD_LASER_SIGN,   // 緑の十字 (OM078 anim 0 → 1) (PantheonAquaMod_OpeningLaser)
  PAQUA_MOD_ROCK_SHARD,   // 岩の欠片 (OM079 anim 3, 4 から乱数で選ぶ) (PantheonAquaMod_Death, PantheonAquaModObj_Mode8)
  PAQUA_MOD_FLAME,        // 未使用, 緑の炎 (OM078 anim 2 → 3)
};

static void PAquaModVFX_Init(VFX*);
static void PAquaModVFX_Update(VFX*);
static void PAquaModVFX_Die(VFX*);

const VFXRoutine gPAquaModVFXRoutine = {
    [ENTITY_INIT] = (void*)PAquaModVFX_Init,
    [ENTITY_UPDATE] = (void*)PAquaModVFX_Update,
    [ENTITY_DIE] = (void*)PAquaModVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreatePAquaModSparkle(s32 x, s32 y) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_PAQUA_MOD);
    p->work[0] = PAQUA_MOD_SPARKLE;
    p->pos.x = x, p->pos.y = y;
  }
}

void CreatePAquaModLaserSign(Entity* e, s32 x, s32 y) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_PAQUA_MOD);
    p->work[0] = PAQUA_MOD_LASER_SIGN;
    p->pos.x = x, p->pos.y = y;
    p->owner = (void*)e;
  }
}

void CreatePAquaModRockShard(s32 x, s32 y) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_PAQUA_MOD);
    p->work[0] = PAQUA_MOD_ROCK_SHARD;
    p->pos.x = x, p->pos.y = y;
  }
}

void Unused_CreatePAquaModFlame(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_PAQUA_MOD);
    p->work[0] = PAQUA_MOD_FLAME;
    p->owner = (void*)e;
  }
}

static const u8 sPAquaModVFXInitModes[];

static void PAquaModVFX_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sPAquaModVFXInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  PAquaModVFX_Update(p);
}

static void PAquaModVFX_UpdateSparkle(VFX*);
static void PAquaModVFX_UpdateLaserSign(VFX*);
static void PAquaModVFX_UpdateRockShard(VFX*);
static void PAquaModVFX_UpdateFlame(VFX*);

static void PAquaModVFX_Update(VFX* p) {
  static const VFXFunc sPAquaModVFXModes[4] = {
      PAquaModVFX_UpdateSparkle,
      PAquaModVFX_UpdateLaserSign,
      PAquaModVFX_UpdateRockShard,
      PAquaModVFX_UpdateFlame,
  };
  (sPAquaModVFXModes[p->mode[1]])(p);
}

static void PAquaModVFX_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

// 落ちながら 70 フレームで消える, 終わりの 20 フレームは点滅する
static void PAquaModVFX_UpdateSparkle(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 25;
      SetSpriteAnimation(p, MOTION(OM081_DARK_ELF, 2) + (RANDOM(gRng) & 3));
      VELOCITY(p)->y = 0;
      p->work[2] = 70;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 4;
      p->pos.y += VELOCITY(p)->y;
      p->work[2]--;
      if (p->work[2] < 10) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      } else if (p->work[2] < 20) {
        if (p->work[2] & 2) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 30 フレーム光ってから次のアニメに移り, その始まりと終わりをボスの partFlags の bit 2, 3 で知らせる
static void PAquaModVFX_UpdateLaserSign(VFX* p) {
  PAquaMod* boss = (PAquaMod*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 0));
      StartPaletteAnimation(PANIM_87, (GetEntityPaletteID(p) << 5) | 0x200);
      StepPaletteAnimation(PANIM_87);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      RemovePaletteAnimation(PANIM_87);
      boss->partFlags |= (1 << 2);
      SetSpriteAnimation(p, MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        boss->partFlags |= (1 << 3);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 上がりながら 26 フレームで消える, 終わりの 13 フレームは点滅する
static void PAquaModVFX_UpdateRockShard(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM079_PANTHEON_AQUA_MOD_ROCK, 3) + (RANDOM(gRng) & 1));
      p->work[2] = 26;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y -= PIXEL(1);
      if (p->work[2] < 14) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// ボスの位置で燃え, ボスの partFlags の bit 11 が落ちたら消えるアニメに移る, ボスが倒れたらすぐ消える
static void PAquaModVFX_UpdateFlame(VFX* p) {
  PAquaMod* boss = (PAquaMod*)p->owner;
  if (boss->mode[0] == ENTITY_EXIT) {
    RemovePaletteAnimation(PANIM_87);
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 2));
      StartPaletteAnimation(PANIM_87, (GetEntityPaletteID(p) << 5) | 0x200);
      StepPaletteAnimation(PANIM_87);
      p->work[2] = 2;
      p->pos.x = boss->pos.x;
      p->pos.y = boss->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0) {
        if (p->work[2] == 1) {
          RemovePaletteAnimation(PANIM_87);
        }
        p->work[2]--;
      }
      UpdateSpriteAnimation(p);
      if (boss->mode[0] > ENTITY_UPDATE) {
        RemovePaletteAnimation(PANIM_87);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      } else if (!(boss->partFlags & (1 << 11))) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM078_PANTHEON_AQUA_MOD_PROJECTILE, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static const u8 sPAquaModVFXInitModes[4] = {
    [PAQUA_MOD_SPARKLE] = 0,
    [PAQUA_MOD_LASER_SIGN] = 1,
    [PAQUA_MOD_ROCK_SHARD] = 2,
    [PAQUA_MOD_FLAME] = 3,
};
