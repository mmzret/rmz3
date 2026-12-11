#include "entity_pool.h"
#include "global.h"
#include "vfx.h"

// オメガゼロの演出 (滅閃光, 裂光覇, チャージなど)

// Entity.work[0]
enum {
  OZ_COPY = 0,           // 自分の絵を持たず, 親 (オメガゼロ) のスプライトを拡大縮小・回転させて出す (OmegaZero_Intro)
  OZ_MESSENKOU_SPARKLE,  // 滅閃光のときにまたたく光 (OM128 anim 0) (OmegaZero_Messenkou)
  OZ_MESSENKOU_RING,     // 滅閃光のときに広がる輪 (OM128 anim 4) (OmegaZero_Messenkou)
  OZ_REKKOHA_RING,       // 裂光覇のときに縮む輪 (OM128 anim 10) (OmegaZero_Rekkoha)
  OZ_CHARGE_RAYS,        // ゼロ (プレイヤー) と同じチャージエフェクトの放射状の光 (OM000 anim 8) (OmegaZero_DoubleChargeWave1, OmegaZero_ChargeSaber)
  OZ_CHARGE_PARTICLES,   // ゼロ (プレイヤー) と同じチャージエフェクトの光の粒 (OM000 anim 18) (OmegaZero_DoubleChargeWave1, OmegaZero_ChargeSaber)
  OZ_WAVE_TRAIL,         // ダブルチャージウェーブの弾から出る光 (OM128 anim 6) (OmegaZeroProj_UpdateDoubleChargeWave2)
};

static void OmegaZeroVFX_Init(VFX*);
static void OmegaZeroVFX_Update(VFX*);
static void OmegaZeroVFX_Die(VFX*);

const VFXRoutine gOmegaZeroVFXRoutine = {
    [ENTITY_INIT] = (void*)OmegaZeroVFX_Init,
    [ENTITY_UPDATE] = (void*)OmegaZeroVFX_Update,
    [ENTITY_DIE] = (void*)OmegaZeroVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreateOmegaZeroCopy(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZERO);
    p->owner = (void*)e;
    p->work[0] = OZ_COPY;
  }
}

void CreateOmegaZeroMessenkouSparkle(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZERO);
    p->owner = (void*)e;
    p->work[0] = OZ_MESSENKOU_SPARKLE;

    // p->pos.x = e->pos.x + ((e->flags & X_FLIP) ? -PIXEL(12) : PIXEL(12));
    {
      s32 ex = e->pos.x;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = ex + PIXEL(12);
      p->pos.x -= ((e->flags & X_FLIP) != 0) ? PIXEL(12) * 2 : 0;
    }
    p->pos.y = e->pos.y - PIXEL(32);
  }
}

void CreateOmegaZeroRekkohaRing(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZERO);
    p->owner = (void*)e;
    p->work[0] = OZ_REKKOHA_RING;

    // p->pos.x = e->pos.x + ((e->flags & X_FLIP) ? -PIXEL(12) : PIXEL(12));
    {
      s32 ex = e->pos.x;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = ex + PIXEL(12);
      p->pos.x -= ((e->flags & X_FLIP) != 0) ? PIXEL(12) * 2 : 0;
    }
    p->pos.y = e->pos.y - PIXEL(32);
  }
}

// 0x080C3AD4
void CreateOmegaZeroMessenkouRing(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZERO);
    p->work[0] = OZ_MESSENKOU_RING;

    // p->pos.x = e->pos.x + ((e->flags & X_FLIP) ? PIXEL(5) : -PIXEL(5));
    {
      s32 ex = e->pos.x;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = ex - PIXEL(5);
      p->pos.x += ((e->flags & X_FLIP) != 0) ? PIXEL(5) * 2 : 0;
    }
    p->pos.y = e->pos.y + PIXEL(1);
  }
}

void CreateOmegaZeroChargeRays(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZERO);
    p->work[0] = OZ_CHARGE_RAYS;
    p->pos.x = e->pos.x;
    p->pos.y = e->pos.y - PIXEL(22);
  }
}

void CreateOmegaZeroChargeParticles(Entity* e) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZERO);
    p->work[0] = OZ_CHARGE_PARTICLES;
    p->pos.x = e->pos.x;
    p->pos.y = e->pos.y - PIXEL(22);
  }
}

void CreateOmegaZeroWaveTrail(s32 x, s32 y) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_OMEGA_ZERO);
    p->work[0] = OZ_WAVE_TRAIL;
    p->pos.x = x, p->pos.y = y;
  }
}

static const u8 sOmegaZeroVFXInitModes[];

static void OmegaZeroVFX_Init(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sOmegaZeroVFXInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  OmegaZeroVFX_Update(p);
}

static void OmegaZeroVFX_UpdateCopyPulse(VFX*);
static void OmegaZeroVFX_UpdateCopyShrink(VFX*);
static void OmegaZeroVFX_UpdateMessenkouSparkle(VFX*);
static void OmegaZeroVFX_UpdateMessenkouRing(VFX*);
static void OmegaZeroVFX_UpdateRekkohaRing(VFX*);
static void OmegaZeroVFX_UpdateChargeRays(VFX*);
static void OmegaZeroVFX_UpdateChargeParticles(VFX*);
static void OmegaZeroVFX_UpdateWaveTrail(VFX*);
static void OmegaZeroVFX_UpdateCopyAppear(VFX*);

static void OmegaZeroVFX_Update(VFX* p) {
  static const VFXFunc sOmegaZeroVFXModes[9] = {
      OmegaZeroVFX_UpdateCopyPulse,
      OmegaZeroVFX_UpdateCopyShrink,
      OmegaZeroVFX_UpdateMessenkouSparkle,
      OmegaZeroVFX_UpdateMessenkouRing,
      OmegaZeroVFX_UpdateRekkohaRing,
      OmegaZeroVFX_UpdateChargeRays,
      OmegaZeroVFX_UpdateChargeParticles,
      OmegaZeroVFX_UpdateWaveTrail,
      OmegaZeroVFX_UpdateCopyAppear,
  };
  (sOmegaZeroVFXModes[(p->mode)[1]])(p);
}

static void OmegaZeroVFX_Die(VFX* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

// オメガゼロの絵を写して拡大率を揺らし, オメガゼロが更新中でなくなったら縮んで消える mode へ移る
static void OmegaZeroVFX_UpdateCopyPulse(VFX* p) {
  Sprite* spr = &p->spr;
  Entity* omega = p->owner;
  Sprite* src = &omega->spr;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 scale;
      p->work[2]++;
      p->work[3]++;
      p->work[3] %= 3;
      scale = 312;
      scale += gSineTable[p->work[2]] / 16;
      (p->spr).mag.x = Q8_MUL(scale, 272 - p->work[3] * 16);
      (p->spr).mag.y = Q8_MUL(scale, 256 - p->work[3] * 16);
      spr->sprites = src->sprites;
      spr->spriteIdx = src->spriteIdx;
      SET_SPRITE_XFLIP(*spr, (omega->flags & X_FLIP) != 0);
      if (omega->mode[0] > ENTITY_UPDATE) {
        p->mode[1] = 1;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

// d.x を拡大率にして等倍へ寄せながら縮め, 60 フレーム経つか拡大率が 272 を切ったら消える
static void OmegaZeroVFX_UpdateCopyShrink(VFX* p) {
  Sprite* spr = &p->spr;
  Entity* omega = p->owner;
  Sprite* src = &omega->spr;
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      VELOCITY(p)->x = gSineTable[p->work[2]] / 32 + 312;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x += (256 - VELOCITY(p)->x) / 16;
      p->work[3]++;
      p->work[3] %= 3;
      (p->spr).mag.x = Q8_MUL(VELOCITY(p)->x, 272 - p->work[3] * 16);
      (p->spr).mag.y = Q8_MUL(VELOCITY(p)->x, 256 - p->work[3] * 16);
      spr->sprites = src->sprites;
      spr->spriteIdx = src->spriteIdx;
      SET_SPRITE_XFLIP(*spr, (omega->flags & X_FLIP) != 0);
      if (--p->work[2] == 0 || VELOCITY(p)->x < 272) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 14 フレームで消える, オメガゼロが更新中でなくなったときもそこで消える
static void OmegaZeroVFX_UpdateMessenkouSparkle(VFX* p) {
  Entity* omega = p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM128_UNK, 0));
      p->work[2] = 14;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
  if (omega->mode[0] > ENTITY_UPDATE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

static void OmegaZeroVFX_UpdateMessenkouRing(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM128_UNK, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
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

// 14 フレームで消える, オメガゼロが更新中でなくなったときもそこで消える
static void OmegaZeroVFX_UpdateRekkohaRing(VFX* p) {
  Entity* omega = p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM128_UNK, 10));
      p->work[2] = 14;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
  if (omega->mode[0] > ENTITY_UPDATE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// アニメの後半はパレットを毎フレーム 1 つずつ進めて色を変えていく
static void OmegaZeroVFX_UpdateChargeRays(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->motion.cmdIdx > 3) {
        ForceEntityPalette(p, _GetEntityPaletteID((Entity*)p) + 1);
      }
      UpdateSpriteAnimation(p);
      if (p->motion.state == ANIM_NEXT_GOTO) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// アニメの後半はパレットを毎フレーム 1 つずつ進めて色を変えていく
static void OmegaZeroVFX_UpdateChargeParticles(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 18));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->motion.cmdIdx > 3) {
        ForceEntityPalette(p, _GetEntityPaletteID((Entity*)p) + 1);
      }
      UpdateSpriteAnimation(p);
      if (p->motion.state == ANIM_NEXT_GOTO) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static void OmegaZeroVFX_UpdateWaveTrail(VFX* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM128_UNK, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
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

// オメガゼロの絵を単色で写して重ね, 144 フレーム拡大率を揺らしてから脈打つ mode へ移る
static void OmegaZeroVFX_UpdateCopyAppear(VFX* p) {
  Sprite* spr = &p->spr;
  Entity* omega = p->owner;
  Sprite* src = &omega->spr;
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Affine(p);
      p->renderPrio = 25;
      (p->spr).mag.x = Q8(1), (p->spr).mag.y = Q8(1);
      (spr->oam).paletteNum = 13;
      spr->c = &omega->pos;
      (spr->oam).tileNum = (src->oam).tileNum;
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 scale;
      p->work[2]++;
      p->work[3]++;
      p->work[3] %= 3;
      scale = Q8_MUL(gSineTable[p->work[2] / 2], Q8(0.16)) + 240;
      (p->spr).mag.x = Q8_MUL(scale, 272 - p->work[3] * 16);
      (p->spr).mag.y = Q8_MUL(scale, 256 - p->work[3] * 16);
      spr->sprites = src->sprites;
      spr->spriteIdx = src->spriteIdx;
      SET_SPRITE_XFLIP(*spr, (omega->flags & X_FLIP) != 0);
      if (p->work[2] >= 144) {
        p->mode[1] = 0;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static const u8 sOmegaZeroVFXInitModes[7] = {
    [OZ_COPY] = 8,
    [OZ_MESSENKOU_SPARKLE] = 2,
    [OZ_MESSENKOU_RING] = 3,
    [OZ_REKKOHA_RING] = 4,
    [OZ_CHARGE_RAYS] = 5,
    [OZ_CHARGE_PARTICLES] = 6,
    [OZ_WAVE_TRAIL] = 7,
};
