#include "vfx/actor.h"

#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "random.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

static void ActorVFX_Init(VFX*);
static void ActorVFX_Update(VFX*);
static void ActorVFX_Die(VFX*);

const VFXRoutine gActorVFXRoutine = {
    [ENTITY_INIT] = (void*)ActorVFX_Init,
    [ENTITY_UPDATE] = (void*)ActorVFX_Update,
    [ENTITY_DIE] = (void*)ActorVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

VFX* CreateActorVFX(u8 kind, u8 param, s32 x, s32 y) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_ACTOR);
    p->work[0] = kind, p->work[1] = param;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;
  }
  return p;
}

VFX* CreateActorVFXWithSpeed(u8 kind, u8 param, s32 x, s32 y, s32 dx, s32 dy) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_ACTOR);
    p->work[0] = kind, p->work[1] = param;
    p->pos.x = x, p->pos.y = y;
    VELOCITY(p)->x = dx, VELOCITY(p)->y = dy;
  }
  return p;
}

static void ActorVFX_InitCommon(VFX*);

static void ActorVFX_Init(VFX* p) {
  static const VFXFunc sActorVFXInitializers[] = {
      [ACTOR_VFX_NONE] = ActorVFX_InitCommon,
      [ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD] = ActorVFX_InitCommon,
      [ACTOR_VFX_BOSS_HUMAN_PARTICLE] = ActorVFX_InitCommon,
      [ACTOR_VFX_DARK_ELF_SPARKLE] = ActorVFX_InitCommon,
      [ACTOR_VFX_FLOATING_ROCK] = ActorVFX_InitCommon,
      [ACTOR_VFX_DARK_ELF_HEAL] = ActorVFX_InitCommon,
  };
  (sActorVFXInitializers[p->work[0]])(p);
}

static void ActorVFX_None(VFX*);
static void ActorVFX_DebrisShard(VFX*);
static void ActorVFX_BossHumanParticle(VFX*);
static void ActorVFX_DarkElfSparkle(VFX*);
static void ActorVFX_FloatingRock(VFX*);
static void ActorVFX_DarkElfHeal(VFX*);

static void ActorVFX_Update(VFX* p) {
  static const VFXFunc sActorVFXUpdates[6] = {
      [ACTOR_VFX_NONE] = ActorVFX_None,
      [ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD] = ActorVFX_DebrisShard,
      [ACTOR_VFX_BOSS_HUMAN_PARTICLE] = ActorVFX_BossHumanParticle,
      [ACTOR_VFX_DARK_ELF_SPARKLE] = ActorVFX_DarkElfSparkle,
      [ACTOR_VFX_FLOATING_ROCK] = ActorVFX_FloatingRock,
      [ACTOR_VFX_DARK_ELF_HEAL] = ActorVFX_DarkElfHeal,
  };  // 0x0836F73C
  (sActorVFXUpdates[p->work[0]])(p);
}

static void ActorVFX_DieCommon(VFX*);

static void ActorVFX_Die(VFX* p) {
  static const VFXFunc sActorVFXDeinitializers[] = {
      [ACTOR_VFX_NONE] = ActorVFX_DieCommon,
      [ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD] = ActorVFX_DieCommon,
      [ACTOR_VFX_BOSS_HUMAN_PARTICLE] = ActorVFX_DieCommon,
      [ACTOR_VFX_DARK_ELF_SPARKLE] = ActorVFX_DieCommon,
      [ACTOR_VFX_FLOATING_ROCK] = ActorVFX_DieCommon,
      [ACTOR_VFX_DARK_ELF_HEAL] = ActorVFX_DieCommon,
  };
  (sActorVFXDeinitializers[p->work[0]])(p);
}

// 0x080C572C
static void ActorVFX_InitCommon(VFX* p) {
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  ActorVFX_Update(p);
}

// 0x080C5764
static void ActorVFX_None(VFX* p) {
  SET_VFX_ROUTINE(p, ENTITY_DIE);
  ActorVFX_Die(p);
}

// 0x080C5784
static void ActorVFX_DieCommon(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// 重力で落ち, 出てから 60 フレーム経った後に地面へ着いたら消える, OM186 の破片は煙も出す
static void ActorVFX_DebrisShard(VFX* p) {
  switch (p->mode[1]) {
    case 0: {
      if (p->work[1] == 0) {
        SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 16));
      } else {
        SetSpriteAnimation(p, MOTION(OM186_UNK, p->work[1]));
      }
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y < PIXEL(7)) VELOCITY(p)->y += PIXEL(0.165);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      if (++p->work[2] > 60 && Collision_PushOutUp(p->pos.x, p->pos.y)) {
        if (p->work[1] != 0) {
          Coords32 c = {p->pos.x, p->pos.y};
          CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        }
        p->flags &= ~DISPLAY;
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// work[1] の向きへ d.x の速さで飛び出して減速し, 縮みながら点滅して消える
static void ActorVFX_BossHumanParticle(VFX* p) {
  switch (p->mode[1]) {
    case 0: {
      s32 speed;
      EnableSpriteAnimation_Affine2(p);
      SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 6));
      speed = VELOCITY(p)->x;
      p->pos.y -= speed * 128;
      UNK_COORD(p)->x = COS(p->work[1]) * speed / 6;
      UNK_COORD(p)->y = (SIN(p->work[1]) * speed >> 7) + (RANDOM(gRng) & 0x3FF) - 0x1FF;
      if ((s8)p->work[1] >= 0) {
        p->renderPrio = 16;
      } else {
        p->renderPrio = 32;
      }
      p->work[2] = 45;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += UNK_COORD(p)->x;
      p->pos.y += UNK_COORD(p)->y;
      UNK_COORD(p)->x = UNK_COORD(p)->x * 7 >> 3;
      UNK_COORD(p)->y = UNK_COORD(p)->y * 7 >> 3;
      if (p->work[2] < 32) {
        (p->spr).mag.x = p->work[2] * 8;
        (p->spr).mag.y = p->work[2] * 8;
      }
      p->work[2]--;
      if (p->work[2] < 15) {
        if (p->work[2] & 2) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (p->work[2] == 0) SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

// 向きと位置を毎フレーム乱数で揺らしてちらつかせながらゆっくり沈み, 最後は点滅して消える
static void ActorVFX_DarkElfSparkle(VFX* p) {
  switch (p->mode[1]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM081_DARK_ELF, 3));
      p->renderPrio = 31;
      // IDIOM(plus-minus-n)
      UNK_COORD(p)->x = p->pos.x + (RANDOM(gRng) & 0xFFF) - PIXEL(8);
      UNK_COORD(p)->y = p->pos.y + (RANDOM(gRng) & 0xFFF);
      p->work[2] = 90;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      UNK_COORD(p)->y += PIXEL(0.5);
      // IDIOM(plus-minus-n)
      p->pos.x = UNK_COORD(p)->x - PIXEL(8) + (RANDOM(gRng) & 0xFFF);
      // IDIOM(plus-minus-n)
      p->pos.y = UNK_COORD(p)->y - PIXEL(8) + (RANDOM(gRng) & 0xFFF);
      p->work[2]--;
      SET_FACING(p, RANDOM(gRng) & 1);
      SET_YFLIP(p, RANDOM(gRng) & 2);
      if (p->work[2] < 30) {
        if (p->work[2] & 2) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (p->work[2] == 0) SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

// 画面の下から横位置ばらばらに浮かび上がり, 画面の上へ抜けたら消える
static void ActorVFX_FloatingRock(VFX* p) {
  switch (p->mode[1]) {
    case 0: {
      Camera* cam;
      SetSpriteAnimation(p, MOTION(OM185_OMEGA_ZX_FLOATING_ROCK, RANDOM(gRng) % 5));
      p->spr.oam.priority = 3;
      SET_FACING(p, RANDOM(gRng) & 1);
      cam = CAM;
      p->pos.x = cam->pos.x - PIXEL(120) + PIXEL(RANDOM(gRng) & 0xFF);
      p->pos.y = cam->pos.y + PIXEL(80) - 1;
      VELOCITY(p)->y = PIXEL((RANDOM(gRng) & 3) + 5);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      Camera* cam;
      UpdateSpriteAnimation(p);
      p->pos.y -= VELOCITY(p)->y;
      cam = CAM;
      if (p->pos.y < cam->pos.y - PIXEL(96)) SET_VFX_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

// 横にばらけた位置からゆっくり落ちていき, 最後は点滅しながら消えるきらめき
static void ActorVFX_DarkElfHeal(VFX* p) {
  switch (p->mode[1]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM081_DARK_ELF, 2) | (RANDOM(gRng) & 3));
      p->renderPrio = 19;
      // 左に 10 ピクセルずらした所から, 幅 20 ピクセルの中のどこかに置く
      // IDIOM(plus-minus-n)
      p->pos.x = p->pos.x + JITTER(gRng, PIXEL(10));
      VELOCITY(p)->y = 0;
      p->work[2] = 80;
      p->mode[1]++;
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
