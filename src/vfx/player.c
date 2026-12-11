#include "vfx/player.h"

#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "vfx.h"
#include "world.h"

// プレイヤーの動作と武器に付くエフェクト, オメガゼロやミニゲームのプレイヤーキャラ, イベントの役者もダッシュの土埃に使う

static void PlayerVFX_Init(VFX*);
static void PlayerVFX_Update(VFX*);
static void PlayerVFX_Die(VFX*);

const VFXRoutine gPlayerVFXRoutine = {
    [ENTITY_INIT] = (VFXFunc)PlayerVFX_Init,
    [ENTITY_UPDATE] = (VFXFunc)PlayerVFX_Update,
    [ENTITY_DIE] = (VFXFunc)PlayerVFX_Die,
    [ENTITY_DISAPPEAR] = (VFXFunc)DeleteVFX,
    [ENTITY_EXIT] = (VFXFunc)DeleteEntity,
};

void CreatePlayerVFX(Coords32* c, u8 kind, bool8 isRight) {
  VFX* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_PLAYER);
    p->work[0] = kind, p->work[1] = 0;
    p->pos = *c;
    SET_FACING(p, isRight);
  }
}

// 0x080B3820
// チャージセイバーで発生するエフェクトをまとめて生成
void CreateChargeSaberImpact(Coords32* base, bool8 isRight) {
  Coords32 c;
  if (isRight) {
    c.x = base->x + PIXEL(34);
  } else {
    c.x = base->x - PIXEL(34);
  }
  c.y = base->y;
  CreatePlayerVFX(&c, PLAYER_VFX_CHARGE_SABER_SMOKE, 0);  // 煙1
  CreatePlayerVFX(&c, PLAYER_VFX_CHARGE_SABER_SMOKE, 1);  // 煙2
  CreatePlayerVFX(&c, PLAYER_VFX_ROCK, isRight);          // 石ころ大1
  CreatePlayerVFX(&c, PLAYER_VFX_ROCK, isRight);          // 石ころ大2
  CreatePlayerVFX(&c, PLAYER_VFX_ROCK_S, isRight);        // 石ころ小1
  CreatePlayerVFX(&c, PLAYER_VFX_ROCK_S, isRight);        // 石ころ小2
}

// 壁を蹴ったとき, 蹴った側に壁があればそこに土埃を出す
void CreateWallKickDust(Coords32* base, bool8 isRight) {
  Coords32 c;
  if (isRight) {
    c.x = base->x + PIXEL(16);
  } else {
    c.x = base->x - PIXEL(16);
  }
  c.y = base->y + PIXEL(3);
  if (Collision_GetAttrAt(c.x, c.y) != 0) {
    CreatePlayerVFX(&c, PLAYER_VFX_WALL_HIT, isRight);
  }
}

void CreateDashDust(Coords32* c, bool8 isRight) {
  if (c->y > gWorld.sea) {
    CreatePlayerVFX(c, PLAYER_VFX_DASH_BUBBLE, isRight);
  } else {
    CreatePlayerVFX(c, PLAYER_VFX_DASH_DUST, isRight);
  }
}

// 壁ずりの土煙
void CreateWallSlideDust(Coords32* c, bool8 isRight) {
  if (c->y > gWorld.sea) {
    CreatePlayerVFX(c, PLAYER_VFX_WALL_SLIDE_BUBBLE, isRight);
  } else {
    CreatePlayerVFX(c, PLAYER_VFX_WALL_SLIDE_DUST, isRight);
  }
}

static void PlayerVFX_InitDashStart(VFX*);
static void PlayerVFX_InitDashDust(VFX*);
static void PlayerVFX_InitWallSlideDust(VFX*);
static void PlayerVFX_InitChargeSaberSmoke(VFX*);
static void PlayerVFX_InitRock(VFX*);
static void PlayerVFX_InitRockS(VFX*);
static void PlayerVFX_InitRicochet(VFX*);
static void PlayerVFX_InitWallHit(VFX*);
static void PlayerVFX_InitKind8(VFX*);
static void PlayerVFX_InitDashBubble(VFX*);
static void PlayerVFX_InitWallSlideBubble(VFX*);

static void PlayerVFX_Init(VFX* p) {
  static const VFXFunc sPlayerVFXInits[] = {
      [PLAYER_VFX_DASH_START] = PlayerVFX_InitDashStart,
      [PLAYER_VFX_DASH_DUST] = PlayerVFX_InitDashDust,
      [PLAYER_VFX_WALL_SLIDE_DUST] = PlayerVFX_InitWallSlideDust,
      [PLAYER_VFX_CHARGE_SABER_SMOKE] = PlayerVFX_InitChargeSaberSmoke,
      [PLAYER_VFX_ROCK] = PlayerVFX_InitRock,
      [PLAYER_VFX_ROCK_S] = PlayerVFX_InitRockS,
      [PLAYER_VFX_RICOCHET] = PlayerVFX_InitRicochet,
      [PLAYER_VFX_WALL_HIT] = PlayerVFX_InitWallHit,
      [PLAYER_VFX_8] = PlayerVFX_InitKind8,
      [PLAYER_VFX_DASH_BUBBLE] = PlayerVFX_InitDashBubble,
      [PLAYER_VFX_WALL_SLIDE_BUBBLE] = PlayerVFX_InitWallSlideBubble,
  };

  (sPlayerVFXInits[p->work[0]])(p);
}

static void PlayerVFX_PlayOnce(VFX*);
static void PlayerVFX_UpdateDashDust(VFX*);
static void PlayerVFX_UpdateWallSlideDust(VFX*);
static void PlayerVFX_UpdateRock(VFX*);
static void PlayerVFX_UpdateWallHit(VFX*);
static void PlayerVFX_UpdateBubble(VFX*);

static void PlayerVFX_Update(VFX* p) {
  static const VFXFunc sPlayerVFXUpdates[] = {
      [PLAYER_VFX_DASH_START] = PlayerVFX_PlayOnce,
      [PLAYER_VFX_DASH_DUST] = PlayerVFX_UpdateDashDust,
      [PLAYER_VFX_WALL_SLIDE_DUST] = PlayerVFX_UpdateWallSlideDust,
      [PLAYER_VFX_CHARGE_SABER_SMOKE] = PlayerVFX_PlayOnce,
      [PLAYER_VFX_ROCK] = PlayerVFX_UpdateRock,
      [PLAYER_VFX_ROCK_S] = PlayerVFX_UpdateRock,
      [PLAYER_VFX_RICOCHET] = PlayerVFX_PlayOnce,
      [PLAYER_VFX_WALL_HIT] = PlayerVFX_UpdateWallHit,
      [PLAYER_VFX_8] = PlayerVFX_PlayOnce,
      [PLAYER_VFX_DASH_BUBBLE] = PlayerVFX_UpdateBubble,
      [PLAYER_VFX_WALL_SLIDE_BUBBLE] = PlayerVFX_UpdateBubble,
  };

  (sPlayerVFXUpdates[p->work[0]])(p);
}

static void PlayerVFX_Die(VFX* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

static void PlayerVFX_InitDashStart(VFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 11));
  p->spr.mag.x = Q8(2), p->spr.mag.y = Q8(2);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

static void PlayerVFX_InitDashDust(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 17));
  if (p->flags & X_FLIP) {
    p->pos.x -= PIXEL(20);
  } else {
    p->pos.x += PIXEL(20);
  }
  p->work[2] = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

static void PlayerVFX_InitWallSlideDust(VFX* p) {
  TileAttr attr;
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(15);
  } else {
    p->pos.x -= PIXEL(15);
  }

  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if ((attr & 0xF) == 0) {
    p->pos.y -= PIXEL(18);
    attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
    if ((attr & 0xF) == 0) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
  }

  p->pos.x += PIXEL((RANDOM(gRng) & 4) - 2);
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 17));
  p->work[2] = 0;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

static void PlayerVFX_InitChargeSaberSmoke(VFX* p) {
  EnableSpriteAnimation_Affine(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 11));
  p->spr.mag.x = Q8(1.063), p->spr.mag.y = Q8(1.063);
  if (p->flags & X_FLIP) {
    p->pos.x -= PIXEL(7);
  } else {
    p->pos.x += PIXEL(7);
  }
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

static void PlayerVFX_InitRock(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 15));

  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = RANDOM(gRng) & 0x1FF;
  } else {
    VELOCITY(p)->x = -(RANDOM(gRng) & 0x1FF);
  }
  VELOCITY(p)->y = ((RANDOM(gRng) & 0xF) + 0xD) * PIXEL(-0.25);

  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

static void PlayerVFX_InitRockS(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 16));

  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = RANDOM(gRng) & 0x1FF;
  } else {
    VELOCITY(p)->x = -(RANDOM(gRng) & 0x1FF);
  }
  VELOCITY(p)->y = ((RANDOM(gRng) & 0xF) + 0xA) * PIXEL(-0.25);

  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

static void PlayerVFX_InitRicochet(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 9));
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

static void PlayerVFX_InitWallHit(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;

  RANDOM(gRng);  // roll
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 27));
  RANDOM(gRng);  // roll
  SET_YFLIP(p, FALSE);
  // IDIOM(plus-minus-n)
  p->pos.x += PIXEL((RANDOM(gRng) & 3) - 2);
  // IDIOM(plus-minus-n)
  p->pos.y += PIXEL((RANDOM(gRng) & 7) - 4);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

static void PlayerVFX_InitKind8(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 5));
  p->work[2] = 4;
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

static void PlayerVFX_InitDashBubble(VFX* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 13));

  p->work[2] = 60 + (RANDOM(gRng) & 7);
  // IDIOM(plus-minus-n)
  p->pos.x += PIXEL((RANDOM(gRng) & 3) - 2);
  VELOCITY(p)->y = PIXEL(0.75) + (RANDOM(gRng) & 0x3F);

  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

static void PlayerVFX_InitWallSlideBubble(VFX* p) {
  TileAttr attr;

  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(15);
  } else {
    p->pos.x -= PIXEL(15);
  }

  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if ((attr & 0xF) == 0) {
    p->pos.y -= PIXEL(18);
    attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
    if ((attr & 0xF) == 0) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      SET_VFX_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
  }

  p->work[2] = 60 + (RANDOM(gRng) & 7);
  // IDIOM(plus-minus-n)
  p->pos.x += PIXEL((RANDOM(gRng) & 3) - 2);
  VELOCITY(p)->y = PIXEL(0.75) + (RANDOM(gRng) & 0x3F);

  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(OM000_COMMON_FX, 13));
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  PlayerVFX_Update(p);
}

// 0x080B3FE8
static void PlayerVFX_UpdateDashDust(VFX* p) {
  UpdateSpriteAnimation(p);
  if ((p->work[2]++) & 1) {
    p->flags &= ~DISPLAY;
  } else {
    p->flags |= DISPLAY;
  }
  p->pos.y -= PIXEL(0.75);
  if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
}

// 0x080B403C
static void PlayerVFX_UpdateWallSlideDust(VFX* p) {
  UpdateSpriteAnimation(p);
  if ((p->work[2]++) & 1) {
    p->flags &= ~DISPLAY;
  } else {
    p->flags |= DISPLAY;
  }
  p->pos.y -= PIXEL(0.75);
  if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
}

// 0x080B4090
static void PlayerVFX_UpdateRock(VFX* p) {
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

// 0x080B40D4
static void PlayerVFX_PlayOnce(VFX* p) {
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) SET_VFX_ROUTINE(p, ENTITY_DIE);
}

static void PlayerVFX_UpdateBubble(VFX* p) {
  u32 idx;
  s32 y;
  UpdateSpriteAnimation(p);
  if (p->work[2] < 30) {
    if (p->work[2] & 1) {
      p->flags &= ~DISPLAY;
    } else {
      p->flags |= DISPLAY;
    }
  }

  p->pos.x += COS((idx = p->work[2]) * 16) >> 2;
  p->pos.y -= VELOCITY(p)->y;

  y = p->pos.y - PIXEL(8);

  p->work[2] = idx - 1;

  if ((p->work[2] == 0xFF) || (gWorld.sea > y)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}

static void PlayerVFX_UpdateWallHit(VFX* p) {
  UpdateSpriteAnimation(p);
  if ((--p->work[2]) == 0xFF) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
  }
}
