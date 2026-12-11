#include "boss/baby_elf.h"

#include "entity_pool.h"
#include "global.h"
#include "palette_animation.h"
#include "stagerun.h"
#include "vfx.h"

// ベビーエルフ (クリエ・プリエ) の演出 (きらめき, 破片, 色付きの玉, 光の球など)

// Entity.work[0]
enum {
  BABY_ELF_SPARKLE = 0,   // キラキラ (CreateBabyElfSparkle)
  BABY_ELF_SHARD,         // 破片 (CreateBabyElfShard)
  BABY_ELF_ORBS,          // エルブズスパークで回る光の玉, 6 つ 1 組 (CreateBabyElfOrbs)
  BABY_ELF_LIGHT_BALL,    // 光の球 (CreateBabyElfLightBall)
  BABY_ELF_BURST,         // 爆発の光, 向きと速さを指定して飛ばす (CreateBabyElfBurst)
  BABY_ELF_DOME,          // 弾が地面に落ちたところに出る半円の閃光 (CreateBabyElfDome)
  BABY_ELF_FLYING_SHARD,  // 向きと速さを指定して飛ばす破片 (CreateBabyElfFlyingShard)
};

static void BabyElfVFX_Init(VFX*);
static void BabyElfVFX_Update(VFX*);
static void BabyElfVFX_Die(VFX*);

static const VFXFunc sBabyElfVFXModes[7];
static const u8 sBabyElfVFXInitModes[7];
static const MotionID sBabyElfVFXShardMotions[3];
static const MotionID sBabyElfVFXFlyingShardMotions[3];
static const s16 sBabyElfVFXOrbScales[6];

const VFXRoutine gBabyElfVFXRoutine = {
    [ENTITY_INIT] = (void*)BabyElfVFX_Init,
    [ENTITY_UPDATE] = (void*)BabyElfVFX_Update,
    [ENTITY_DIE] = (void*)BabyElfVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateBabyElfSparkle(s32 x1, s32 y1, s32 x2, s32 y2) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BABY_ELF);
    p->work[0] = BABY_ELF_SPARKLE;
    p->pos.x = x1, p->pos.y = y1;
    VELOCITY(p)->x = x2, VELOCITY(p)->y = y2;
  }
}

void CreateBabyElfShard(s32 x1, s32 y1, s32 x2, s32 y2, bool8 isPrea) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BABY_ELF);
    p->work[0] = BABY_ELF_SHARD;
    p->pos.x = x1, p->pos.y = y1;
    VELOCITY(p)->x = x2, VELOCITY(p)->y = y2;
    p->work[2] = isPrea;
  }
}

void CreateBabyElfOrbs(Entity* e, u8 n) {
  s32 i;
  for (i = 0; i < 6; i++) {
    VFX* p = AllocEntityFirst(gVFXHeaderPtr);
    if (p != NULL) {
      INIT_VFX_ROUTINE(p, VFX_BABY_ELF);
      p->work[0] = BABY_ELF_ORBS;
      p->owner = e;
      p->work[2] = i;
      p->work[3] = n + i;
    }
  }
}

void CreateBabyElfLightBall(s32 x, s32 y) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BABY_ELF);
    p->work[0] = BABY_ELF_LIGHT_BALL;
    p->pos.x = x, p->pos.y = y;
  }
}

void CreateBabyElfBurst(Entity* e, s32 x, s32 y, s32 speed, u8 angle) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BABY_ELF);
    p->work[0] = BABY_ELF_BURST;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = Q8_MUL(COS(angle), speed);
    VELOCITY(p)->y = -Q8_MUL(SIN(angle), speed);
    p->owner = e;
    ((BabyElf*)e)->burstCount++;
  }
}

void CreateBabyElfDome(s32 x, s32 y) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BABY_ELF);
    p->work[0] = BABY_ELF_DOME;
    p->pos.x = x, p->pos.y = y;
  }
}

void CreateBabyElfFlyingShard(s32 x, s32 y, s32 speed, u8 angle, bool8 isPrea) {
  VFX* p = AllocEntityFirst(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_BABY_ELF);
    p->work[0] = BABY_ELF_FLYING_SHARD;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = Q8_MUL(COS(angle), speed);
    VELOCITY(p)->y = -Q8_MUL(SIN(angle), speed);
    p->work[2] = isPrea;
  }
}

static void BabyElfVFX_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sBabyElfVFXInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  BabyElfVFX_Update(p);
}

static void BabyElfVFX_Update(VFX* p) { (sBabyElfVFXModes[p->mode[1]])(p); }

static void BabyElfVFX_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

// ゆっくり落ちながら 32 フレームで消える, 終わりの 16 フレームは点滅する
static void BabyElfVFX_UpdateSparkle(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 25;
      SetSpriteAnimation(p, MOTION(OM048_BABY_ELF, 1));
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += Q8(0.012);
      p->pos.y += VELOCITY(p)->y;
      p->work[2]--;
      if (p->work[2] < 8) {
        if (!(p->work[2] & 2)) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      } else if (p->work[2] < 16) {
        if (!(p->work[2] & 1)) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 出したエルフ (クリエかプリエ) の色にして, 落ちながら 40 フレームで消える, 終わりの 16 フレームは点滅する
static void BabyElfVFX_UpdateShard(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 25;
      p->palID = p->work[2];
      SetSpriteAnimation(p, sBabyElfVFXShardMotions[RANDOM(gRng) % 3]);
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += Q8(0.05);
      p->pos.y += VELOCITY(p)->y;
      p->work[2]--;
      if (p->work[2] < 8) {
        if (!(p->work[2] & 2)) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      } else if (p->work[2] < 16) {
        if (!(p->work[2] & 1)) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 画面中央からエルフへの向きを玉ごとの倍率で伸ばした所に置き, エルフが光の玉を消すか倒れると消える
// 残差は命令数 112 対 124, 原典は画面中央の y を 2 つのレジスタに持ち elf を r8 に置く (レジスタの割り当て)
// Tier A-C は試済 (中心の式を画面端の中点で書く, 表引きを式内に, Coords32 の中心, pos に入れてから足す, 中心の式を 2 回書く, inline の補間), 未: 中心を別の変数に写す書き方
NON_MATCH static void BabyElfVFX_UpdateOrbs(VFX* p) {
#ifdef NONMATCHING_C
  BabyElf* elf = (BabyElf*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM051_CREA_PREA, 2) + p->work[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Camera* cam = CAM;
      s32 cx = ((cam->pos.x - PIXEL(120)) + (cam->pos.x + PIXEL(120) - 1)) / 2;
      s32 cy = ((cam->pos.y - PIXEL(80)) + (cam->pos.y + PIXEL(80) - 1)) / 2;
      s32 dx = Q8_MUL(elf->pos.x - cx, sBabyElfVFXOrbScales[p->work[2]]);
      s32 dy = Q8_MUL(elf->pos.y - cy, sBabyElfVFXOrbScales[p->work[2]]);
      p->pos.x = cx + dx;
      p->pos.y = cy + dy;
      p->work[3]++;
      if (Camera_GetDistance(cam, &elf->pos) != 0 || (p->work[3] & 1)) {
        p->flags &= ~DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
        p->flags |= DISPLAY;
      }
      if (elf->orbsDone || elf->mode[0] > ENTITY_UPDATE || elf->mode[0] == ENTITY_EXIT) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/BabyElfVFX_UpdateOrbs.inc");
#endif
}

// 点滅しながら現れ, パレットアニメーションを 1 回流してから点滅して消える
static void BabyElfVFX_UpdateLightBall(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 17;
      p->work[2] = 6;
      SetSpriteAnimation(p, MOTION(OM051_CREA_PREA, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->flags |= DISPLAY;
      StartPaletteAnimation(PANIM_24, (GetEntityPaletteID(p) << 5) | 0x200);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((u8)StepPaletteAnimation(PANIM_24) == ANIM_END) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      RemovePaletteAnimation(PANIM_24);
      p->work[2] = 6;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 18 フレーム飛んでから点滅しながら 16 フレームで消え, 消えるときにエルフの burstCount を減らす
static void BabyElfVFX_UpdateBurst(VFX* p) {
  BabyElf* elf = (BabyElf*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 26;
      p->work[2] = 18;
      SetSpriteAnimation(p, MOTION(OM051_CREA_PREA, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] != 0) {
        StepPaletteAnimation(PANIM_25);
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[2] > 8) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      } else {
        if (p->work[2] % 3 == 0) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (--p->work[2] == 0) {
        elf->burstCount--;
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// パレットアニメーションで色を変えながら点滅し, 12 フレームで消える
static void BabyElfVFX_UpdateDome(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM051_CREA_PREA, 12));
      p->renderPrio = 25;
      StartPaletteAnimation(PANIM_26, (GetEntityPaletteID(p) << 5) | 0x200);
      p->work[2] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      StepPaletteAnimation(PANIM_26);
      UpdateSpriteAnimation(p);
      if (p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (--p->work[2] == 0) {
        RemovePaletteAnimation(PANIM_26);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 出したエルフ (クリエかプリエ) の色にして 18 フレーム飛び, 点滅しながら 16 フレームで消える
static void BabyElfVFX_UpdateFlyingShard(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 25;
      p->palID = p->work[2];
      SetSpriteAnimation(p, sBabyElfVFXFlyingShardMotions[RANDOM(gRng) % 3]);
      p->work[2] = 18;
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
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[2] > 8) {
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      } else {
        if (p->work[2] % 3 == 0) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const VFXFunc sBabyElfVFXModes[7] = {
    BabyElfVFX_UpdateSparkle,
    BabyElfVFX_UpdateShard,
    BabyElfVFX_UpdateOrbs,
    BabyElfVFX_UpdateLightBall,
    BabyElfVFX_UpdateBurst,
    BabyElfVFX_UpdateDome,
    BabyElfVFX_UpdateFlyingShard,
};  // 0x0836EDD4

static const u8 sBabyElfVFXInitModes[7] = {
    [BABY_ELF_SPARKLE] = 0,
    [BABY_ELF_SHARD] = 1,
    [BABY_ELF_ORBS] = 2,
    [BABY_ELF_LIGHT_BALL] = 3,
    [BABY_ELF_BURST] = 4,
    [BABY_ELF_DOME] = 5,
    [BABY_ELF_FLYING_SHARD] = 6,
};  // 0x0836EDF0

static const MotionID sBabyElfVFXShardMotions[3] = {
    MOTION(OM050_CREA_PREA, 0),
    MOTION(OM050_CREA_PREA, 1),
    MOTION(OM050_CREA_PREA, 2),
};  // 0x0836EDF8

static const s16 sBabyElfVFXOrbScales[6] = {Q8(0.75), Q8(0.5), Q8(0.063), Q8(-0.5), Q8(-0.75), Q8(-1)};  // 0x0836EDFE

static const MotionID sBabyElfVFXFlyingShardMotions[3] = {
    MOTION(OM050_CREA_PREA, 0),
    MOTION(OM050_CREA_PREA, 1),
    MOTION(OM050_CREA_PREA, 2),
};  // 0x0836EE0A
