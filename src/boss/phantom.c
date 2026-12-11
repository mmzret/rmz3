#include "boss/phantom.h"

#include "boss.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "player.h"
#include "random.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/player.h"
#include "vm.h"
#include "world.h"

typedef void (*BossPhantomFunc)(BossPhantom*);
typedef bool8 (*ShurikenMoveFunc)(Entity*, Coords32*, Coords32*, Coords32*);

void CreatePhantomSmoke(s32 x, s32 y);
Entity* CreatePhantomCrossShuriken(Coords32*, s32, u8);
Entity* CreatePhantomProj(Entity*, u8);
Entity* CreatePhantomKunai(Coords32*, s32, u8, u8);
void CreatePhantomDecoy(Entity*, u8);
void CreatePhantomMakibishi(Entity*, u8);

static void BossPhantom_UpdateAnim(BossPhantom* p);
static void BossPhantom_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);
static void BossPhantom_SetAnim(BossPhantom* p, s32 anim);
static bool8 BossPhantom_IsJumpTakeoff(BossPhantom*);
static bool8 BossPhantom_UpdateAirborne(BossPhantom*);
static s8 BossPhantom_UpdateLanding(BossPhantom*);
static void BossPhantom_StartJump(BossPhantom*);
static void BossPhantom_GotoAnim(BossPhantom*, s32, s32, s32);
static bool8 BossPhantom_MoveX(BossPhantom*, s32);
static bool8 BossPhantom_MoveY(BossPhantom*, s32);

static const MotionID sPhantomMotions[];
static const HitboxDef sPhantomHitboxDefs[];
static const ShurikenMoveFunc sPhantomShurikenMoves[2];
static const s32 sPhantomJumpHeights[];

void BossPhantom_PuffSmoke(BossPhantom* p) {
  s32 i;
  for (i = 0; i < 4; i++) {
    // IDIOM(plus-minus-n)
    s32 x = p->pos.x + PIXEL(JITTER(gRng, 12));
    s32 y = p->pos.y - PIXEL(-RANDOM(gRng) & 0x1F);
    CreatePhantomSmoke(x, y);
  }
}

static void BossPhantom_Init(BossPhantom* p);
static void BossPhantom_Update(BossPhantom* p);
static void BossPhantom_Die(BossPhantom* p);

const BossRoutine gPhantomBossRoutine = {
    [ENTITY_INIT] = (void*)BossPhantom_Init,
    [ENTITY_UPDATE] = (void*)BossPhantom_Update,
    [ENTITY_DIE] = (void*)BossPhantom_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void BossPhantom_Init(BossPhantom* p) {
  s32 x, y, left, right, w;
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 5, *((u16*)&p->mode[2]) = 0;
  p->work[0] = 0;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  x = p->pos.x;
  y = p->pos.y;
  y = Collision_FindFloorY(x, y);
  p->pos.y = y;
  x = (x / PIXEL(240)) * PIXEL(240);
  left = x - PIXEL(112);
  right = x + PIXEL(112);
  p->arenaLeft = left;
  p->arenaRight = right;
  w = right - left;
  p->arenaWidth = w;
  p->arenaCenter = left + (w >> 1);
  p->partFlags = 0;
  LOAD_OBJECT_GRAPHIC(OM134_NINJA_STAR);
  LOAD_OBJECT_GRAPHIC(OM135_UNK);
  LOAD_OBJECT_GRAPHIC(OM136_MAKIBISHI);
  ResetBossBody((void*)p, &sPhantomHitboxDefs[0], 96);
  HitboxBody_SetOnHit(BossPhantom_OnHit, &p->body);
  p->unk_d0 = NULL;
  p->work[0] = 0;
  BossPhantom_Update(p);
}

// 0x0805EED4
static void BossPhantom_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  BossPhantom* p = (BossPhantom*)body->owner;
  if (body->hitStatus & BODY_STATUS_WHITE) PlaySound(SE_PHANTOM_DAMAGE);
  p->attackedFromRight = (pZero2->pos.x - p->pos.x) > 0;
}

static const BossPhantomFunc sPhantomUpdates[1];

static void BossPhantom_Update(BossPhantom* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    if (p->unk_d0 != NULL) p->unk_d0 = NULL;
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
    BossPhantom_Die(p);
    return;
  }
  sPhantomUpdates[p->work[0]](p);
  BossPhantom_UpdateAnim(p);
}

static const BossPhantomFunc sPhantomModes[7];

static void BossPhantom_UpdateMode(BossPhantom* p) { sPhantomModes[p->mode[1]](p); }

static const BossPhantomFunc sPhantomNeutralSteps[2];

static void BossPhantom_Neutral(BossPhantom* p) { sPhantomNeutralSteps[p->mode[2]](p); }

static void BossPhantom_ChooseNextMode(BossPhantom* p);

static void BossPhantom_NeutralStart(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  *((u16*)&p->mode[2]) = 1;
  BossPhantom_SetAnim(p, 0);
  RANDOM(gRng);
  p->work[2] = 1;
  BossPhantom_ChooseNextMode(p);
}

static bool8 BossPhantom_ShouldFaceRight(BossPhantom* p);
static void BossPhantom_FaceZero(BossPhantom* p);

static void BossPhantom_ChooseNextMode(BossPhantom* p) {
  s32 i;
  BossPhantom_FaceZero(p);
  i = p->work[2] - 1;
  p->work[2] = i;
  if (i) {
    return;
  }
  if ((p->body).hp < 48) {
    u32 idx = RANDOM(gRng) & 0x1F;
    if (idx < 10) {
      p->mode[1] = 1, *((u16*)&p->mode[2]) = 0;
    } else if (idx < 17) {
      p->mode[1] = 3, *((u16*)&p->mode[2]) = 0;
    } else if (idx < 24) {
      p->mode[1] = 4, *((u16*)&p->mode[2]) = 0;
    } else {
      p->mode[1] = 6, *((u16*)&p->mode[2]) = 0;
    }
  } else {
    u32 idx = RANDOM(gRng) & 0x1F;
    if (idx < 14) {
      p->mode[1] = 1, *((u16*)&p->mode[2]) = 0;
    } else if (idx < 23) {
      p->mode[1] = 3, *((u16*)&p->mode[2]) = 0;
    } else {
      p->mode[1] = 4, *((u16*)&p->mode[2]) = 0;
    }
  }
}

static const BossPhantomFunc sPhantomDashSlashSteps[4];

static void BossPhantom_DashSlash(BossPhantom* p) {
  s32 n;
  if ((p->mode[2] != 3) && ((p->body).status & BODY_STATUS_WHITE)) {
    *((u16*)&p->mode[2]) = 3;
  }
  sPhantomDashSlashSteps[p->mode[2]](p);
  n = p->work[3] - 1;
  p->work[3] = n;
  if (n == 0) {
    CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_DUST, (p->flags & X_FLIP) != 0);
    p->work[3] = 3;
  }
}

static void BossPhantom_Dash(BossPhantom*);

// ゼロの方を向いて, 斬りながら走るダッシュを始める
static void BossPhantom_DashSlashStart(BossPhantom* p) {
  bool32 right;
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  *((u16*)&p->mode[2]) = 1;
  BossPhantom_SetAnim(p, 1);
  right = BossPhantom_ShouldFaceRight(p);
  SET_FACING_2(p, right);
  // IDIOM(plus-minus-n)
  VELOCITY(p)->x = (right * 2 - 1) * PIXEL(3.75);
  CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_START, (p->flags & X_FLIP) != 0);
  p->work[3] = 3;
  BossPhantom_Dash(p);
}

static const BossPhantomFunc sPhantomDashSteps[2];

static void BossPhantom_Dash(BossPhantom* p) { sPhantomDashSteps[p->mode[3]](p); }

// 残差は 2 つの引き算の結果が r0 でなく r1 に入る分のレジスタの入れ替えだけ
// Tier A/C (if/else の向き, dx/dy の一時変数, 入れ子の if, 式の中に置く形) は試済, 未: Tier C の残り
NON_MATCH void BossPhantom_DashToZero(BossPhantom* p) {
#ifdef NONMATCHING_C
  if (!BossPhantom_MoveX(p, VELOCITY(p)->x) && (((p->flags & X_FLIP) != 0) == BossPhantom_ShouldFaceRight(p))) {
    if (((pZero2->pos.x - p->pos.x) >= -PIXEL(64.75)) && ((pZero2->pos.x - p->pos.x) <= PIXEL(64.75)) && (Collision_FindFloorY(p->pos.x, p->pos.y) - pZero2->pos.y < PIXEL(20))) {
      PlaySound(SE_PHANTOM_ZAN);
      p->mode[3] = 1;
      BossPhantom_SetAnim(p, 7);
    }
  } else {
    *((u16*)&p->mode[2]) = 2;
  }
#else
  INCFUNC("asm/func/BossPhantom_DashToZero.inc");
#endif
}

static void BossPhantom_Slash(BossPhantom* p) {
  if ((p->motion).cmdIdx == 2) {
    Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[4]);
  }
  if ((p->motion).cmdIdx == 3) {
    Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  }
  BossPhantom_MoveX(p, VELOCITY(p)->x);
  if (IsSpriteAnimEnd(p)) {
    *((u16*)&p->mode[2]) = 2;
    BossPhantom_SetAnim(p, 1);
  }
}

static const BossPhantomFunc sPhantomDashBrakeSteps[2];

static void BossPhantom_DashBrake(BossPhantom* p) { sPhantomDashBrakeSteps[p->mode[3]](p); }

static void BossPhantom_DashBrakeStart(BossPhantom* p) {
  s32 dist;
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  p->mode[3] = 1;
  VELOCITY(p)->x = VELOCITY(p)->x / PIXEL(3.75);
  dist = VELOCITY(p)->x * 27840;
  if (BossPhantom_MoveX(p, dist / 30)) {
    BossPhantom_GotoAnim(p, 2, 0, 2);
  } else {
    BossPhantom_SetAnim(p, 2);
  }
}

// 残差は duration - 2 を入れるレジスタが r0 のままにならず r1 に移る分の入れ替えだけ
// Tier A/C (一時変数, 式の重複, 掛け算の順, n -= 2, if の入れ子) は試済, 原典は n * 32 を速さの読み込みより先に作り, n は duration を読んだ r0 のまま, 未: Tier C の残り
NON_MATCH void BossPhantom_DashBrakeSlide(BossPhantom* p) {
#ifdef NONMATCHING_C
  if ((p->motion).cmdIdx == 0) {
    s32 n = (p->motion).duration - 2;
    if ((n > 0) && BossPhantom_MoveX(p, VELOCITY(p)->x * n * 32)) {
      BossPhantom_GotoAnim(p, 2, 0, 1);
    }
  } else if ((p->motion).state == MOTION_STATE_2) {
    p->mode[1] = 0, *((u16*)&p->mode[2]) = 0;
  }
#else
  INCFUNC("asm/func/BossPhantom_DashBrakeSlide.inc");
#endif
}

static const BossPhantomFunc sPhantomDashFlinchSteps[2];

static void BossPhantom_DashFlinch(BossPhantom* p) { sPhantomDashFlinchSteps[p->mode[3]](p); }

static void BossPhantom_DashFlinchStart(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  // FAKEMATCH(plus-minus-n)
  VELOCITY(p)->x = PIXEL(3);
  VELOCITY(p)->x -= p->attackedFromRight * PIXEL(6);
  p->flags |= DISPLAY;
  BossPhantom_SetAnim(p, 17);
  p->work[2] = 30;
  p->mode[3] = 1;
}

static void BossPhantom_DashFlinchSlide(BossPhantom* p) {
  BossPhantom_MoveX(p, VELOCITY(p)->x);
  VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.9));
  if (--p->work[2] == 0) {
    BossPhantom_SetAnim(p, 18);
    p->mode[1] = 0, *((u16*)&p->mode[2]) = 0;
  }
}

static const BossPhantomFunc sPhantomCrossShurikenSteps[6];

static void BossPhantom_CrossShuriken(BossPhantom* p) { sPhantomCrossShurikenSteps[p->mode[2]](p); }

void BossPhantom_CrossShurikenStart(BossPhantom* p) {
  *((u16*)&p->mode[2]) = 1;
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  BossPhantom_StartJump(p);
  if (RANDOM(gRng) & 6) {
    VELOCITY(p)->y = -PIXEL(5.75);
  } else {
    VELOCITY(p)->y = -PIXEL(6.75);
  }
}

static void BossPhantom_CrossShurikenRise(BossPhantom*);

static void BossPhantom_CrossShurikenTakeoff(BossPhantom* p) {
  if (BossPhantom_IsJumpTakeoff(p)) {
    *((u16*)&p->mode[2]) = 2;
    BossPhantom_CrossShurikenRise(p);
  }
}

static void BossPhantom_CrossShurikenRise(BossPhantom* p) {
  BossPhantom_UpdateAirborne(p);
  if (VELOCITY(p)->y > 0) {
    *((u16*)&p->mode[2]) = 4;
    BossPhantom_SetAnim(p, 8);
    p->work[2] = 0;
  }
}

static void BossPhantom_CrossShurikenLand(BossPhantom* p) {
  if (BossPhantom_UpdateLanding(p) < 0) {
    p->mode[1] = 0, *((u16*)&p->mode[2]) = 0;
  }
}

// 残差は c.x と c.y を読むレジスタ r2/r3 の入れ替えだけ
// Tier A/C (dx/dy の一時変数, 式の中に置く形, カンマ式, x/y の一時変数) は試済, 未: Tier C の残り
NON_MATCH void BossPhantom_CrossShurikenRelease(BossPhantom* p) {
#ifdef NONMATCHING_C
  if (++p->work[2] == 20) {
    Coords32 c;
    s32 dx, dy;
    u8 angle;
    c.x = p->pos.x;
    c.y = p->pos.y;
    dx = pZero2->pos.x - c.x;
    dy = pZero2->pos.y - c.y - PIXEL(24);
    angle = ArcTan2(dx >> 8, dy >> 8) >> 8;
    if (angle > 0x80) {
      if (angle > 0xC0) {
        angle = 0;
      } else {
        angle = 0x80;
      }
    }
    PlaySound(SE_PHANTOM_SHURIKEN);
    CreatePhantomCrossShuriken(&c, PIXEL(3), angle);
  }
  if (IsSpriteAnimEnd(p)) {
    BossPhantom_GotoAnim(p, 3, 2, 1);
    *((u16*)&p->mode[2]) = 5;
  }
#else
  INCFUNC("asm/func/BossPhantom_CrossShurikenRelease.inc");
#endif
}

static void BossPhantom_CrossShurikenFall(BossPhantom* p) {
  if (BossPhantom_UpdateAirborne(p)) {
    *((u16*)&p->mode[2]) = 3;
    BossPhantom_SetAnim(p, 4);
  }
}

static const BossPhantomFunc sPhantomShurikenRideSteps[6];

static void BossPhantom_ShurikenRide(BossPhantom* p) { sPhantomShurikenRideSteps[p->mode[2]](p); }

static const BossPhantomFunc sPhantomRideJumpAwaySteps[5];

static void BossPhantom_RideJumpAway(BossPhantom* p) { sPhantomRideJumpAwaySteps[p->mode[3]](p); }

static void BossPhantom_RideJumpAwayStart(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  p->mode[3] = 1;
  BossPhantom_StartJump(p);
  p->link = CreatePhantomProj((Entity*)p, 0);
}

static void BossPhantom_RideJumpAwayAir(BossPhantom*);

static void BossPhantom_RideJumpAwayTakeoff(BossPhantom* p) {
  if (BossPhantom_IsJumpTakeoff(p)) {
    s32 zx, x;
    p->mode[3] = 2;
    zx = pZero2->pos.x;
    if (zx == p->arenaCenter) {
      if (p->pos.x > zx) {
        x = p->arenaRight - PIXEL(24);
      } else {
        x = p->arenaLeft + PIXEL(24);
      }
    } else if (zx < p->arenaCenter) {
      x = p->arenaRight - PIXEL(24);
    } else {
      x = p->arenaLeft + PIXEL(24);
    }
    VELOCITY(p)->x = (x - p->pos.x) / 46;
    VELOCITY(p)->y = -PIXEL(5.75);
    BossPhantom_RideJumpAwayAir(p);
  }
}

static void BossPhantom_RideJumpAwayAir(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[12]);
  BossPhantom_MoveX(p, VELOCITY(p)->x);
  if (BossPhantom_UpdateAirborne(p)) p->mode[3] = 3;
}

static void BossPhantom_RideJumpAwayLand(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  if (BossPhantom_UpdateLanding(p) > 0) {
    p->mode[3] = 4;
    BossPhantom_SetAnim(p, 0);
    p->work[2] = 4;
  }
}

static void BossPhantom_RideJumpAwayWait(BossPhantom* p) {
  s32 n = p->work[2] - 1;
  p->work[2] = n;
  if (n == 0) {
    *((u16*)&p->mode[2]) = 1;
    BossPhantom_SetAnim(p, 5);
  }
}

static const BossPhantomFunc sPhantomRideThrowSteps[4];

static void BossPhantom_RideThrow(BossPhantom* p) { sPhantomRideThrowSteps[p->mode[3]](p); }

static void BossPhantom_RideThrowWindup(BossPhantom* p) {
  if ((p->motion).duration <= 1) p->mode[3] = 1;
}

static void BossPhantom_RideThrowWaitShuriken(BossPhantom* p) {
  if (p->link->mode[1] == 1) {
    p->mode[3] = 2;
    BossPhantom_SetAnim(p, 6);
  }
}

static void BossPhantom_RideThrowRelease(BossPhantom* p) {
  if ((p->motion).duration <= 1) {
    PlaySound(SE_PHANTOM_SHURIKEN);
    p->mode[3] = 3;
  }
}

static void BossPhantom_RideThrowEnd(BossPhantom* p) {
  if (IsSpriteAnimEnd(p)) {
    *((u16*)&p->mode[2]) = 2;
    BossPhantom_SetAnim(p, 0);
  }
}

s8 BossPhantom_CalcRideJumpFrames(BossPhantom*);
static void BossPhantom_PredictShurikenPos(BossPhantom*, s8);
static void BossPhantom_RideJumpOn(BossPhantom*);

static void BossPhantom_RideWaitForShuriken(BossPhantom* p) {
  s32 frames = BossPhantom_CalcRideJumpFrames(p);
  if (frames > 0) {
    *((u16*)&p->mode[2]) = 3;
    p->rideJumpTime = frames;
    BossPhantom_PredictShurikenPos(p, frames + 18);
    BossPhantom_RideJumpOn(p);
  }
}

static const BossPhantomFunc sPhantomRideJumpOnSteps[3];

static void BossPhantom_RideJumpOn(BossPhantom* p) { sPhantomRideJumpOnSteps[p->mode[3]](p); }

static void BossPhantom_RideJumpOnStart(BossPhantom* p) {
  p->mode[3] = 1;
  BossPhantom_StartJump(p);
}

static void BossPhantom_RideJumpOnAir(BossPhantom*);

static void BossPhantom_RideJumpOnTakeoff(BossPhantom* p) {
  if (BossPhantom_IsJumpTakeoff(p)) {
    u8 t;
    p->mode[3] = 2;
    t = p->rideJumpTime;
    VELOCITY(p)->y = -((t + 1) * 64);
    p->rideJumpTime = t + 8;
    p->rideJumpStartX = p->pos.x;
    p->work[2] = 0;
    BossPhantom_RideJumpOnAir(p);
  }
}

static void BossPhantom_Riding(BossPhantom*);

static void BossPhantom_RideJumpOnAir(BossPhantom* p) {
  s32 n = p->work[2] + 1;
  s32 d;
  p->work[2] = n;
  d = (p->rideTarget).x - p->rideJumpStartX;
  p->pos.x = p->rideJumpStartX + d * n / p->rideJumpTime;
  BossPhantom_UpdateAirborne(p);
  if ((VELOCITY(p)->y > 0) && (p->pos.y >= p->link->pos.y - PIXEL(0.5))) {
    *((u16*)&p->mode[2]) = 4;
    BossPhantom_Riding(p);
  }
}

static const BossPhantomFunc sPhantomRidingSteps[5];

static void BossPhantom_Riding(BossPhantom* p) { sPhantomRidingSteps[p->mode[3]](p); }

static void BossPhantom_RidingStart(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[12]);
  p->mode[3] = 1;
  BossPhantom_SetAnim(p, 9);
}

static void BossPhantom_RidingLand(BossPhantom* p) {
  if (IsSpriteAnimEnd(p)) p->mode[3] = 2;
}

static void BossPhantom_RidePlunge(BossPhantom*);

void BossPhantom_RidingRise(BossPhantom* p) {
  Camera* cam = CAM;
  s32 y = p->pos.y + PIXEL(80);
  s32 d = cam->pos.y - y;
  if (d < -PIXEL(48)) {
    p->mode[3] = 3;
    BossPhantom_SetAnim(p, 10);
    p->work[2] = 0;
  } else if (d > -PIXEL(32)) {
    *((u16*)&p->mode[2]) = 5;
    p->link = NULL;
    BossPhantom_RidePlunge(p);
  }
}

static void BossPhantom_RidingThrowKunai(BossPhantom* p) {
  if (++p->work[2] == 15) {
    Coords32 c;
    c.x = p->pos.x;
    c.y = p->pos.y;
    PlaySound(SE_PHANTOM_SHURIKEN);
    CreatePhantomKunai(&c, PIXEL(3.75), 0x10, 1);
    CreatePhantomKunai(&c, PIXEL(3.75), 0x30, 1);
    CreatePhantomKunai(&c, PIXEL(3.75), 0x50, 1);
    CreatePhantomKunai(&c, PIXEL(3.75), 0x70, 1);
  }
  if (IsSpriteAnimEnd(p)) p->mode[3] = 2;
}

static void nop_0805f930(BossPhantom* p) {}

static const BossPhantomFunc sPhantomRidePlungeSteps[5];

static void BossPhantom_RidePlunge(BossPhantom* p) { sPhantomRidePlungeSteps[p->mode[3]](p); }

static void BossPhantom_RidePlungeRise(BossPhantom*);

static void BossPhantom_RidePlungeStart(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[2]);
  p->mode[3] = 1;
  BossPhantom_SetAnim(p, 11);
  VELOCITY(p)->y = -PIXEL(5);
  BossPhantom_RidePlungeRise(p);
}

static void BossPhantom_RidePlungeRise(BossPhantom* p) {
  BossPhantom_UpdateAirborne(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[3] = 2;
    BossPhantom_SetAnim(p, 12);
  }
}

static void BossPhantom_RidePlungeFall(BossPhantom* p) {
  if ((p->body).status & BODY_STATUS_HIT) {
    VELOCITY(p)->y = -PIXEL(3);
    BossPhantom_SetAnim(p, 13);
    p->mode[3] = 3;
  } else if (BossPhantom_UpdateAirborne(p)) {
    p->mode[3] = 4;
  }
}

static void BossPhantom_RidePlungeBounce(BossPhantom* p) {
  if (BossPhantom_UpdateAirborne(p)) p->mode[3] = 4;
}

static void BossPhantom_RidePlungeLand(BossPhantom* p) {
  if (BossPhantom_UpdateLanding(p) < 0) {
    p->mode[1] = 0, *((u16*)&p->mode[2]) = 0;
  }
}

static const BossPhantomFunc sPhantomClonesSteps[6];

static void BossPhantom_Clones(BossPhantom* p) { sPhantomClonesSteps[p->mode[2]](p); }

static void BossPhantom_ClonesStart(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  *((u16*)&p->mode[2]) = 1;
}

static const BossPhantomFunc sPhantomClonesSplitSteps[7];

static void BossPhantom_ClonesSplit(BossPhantom* p) { sPhantomClonesSplitSteps[p->mode[3]](p); }

static void BossPhantom_ClonesSplitTakeoff(BossPhantom*);

// 足場の中央へ跳び上がって分身に入る
static void BossPhantom_ClonesSplitStart(BossPhantom* p) {
  p->mode[3] = 1;
  VELOCITY(p)->x = (p->arenaCenter - p->pos.x) / 46;
  VELOCITY(p)->y = -PIXEL(5.75);
  BossPhantom_StartJump(p);
  p->partFlags = 0;
  p->shufflesLeft = 1;
  p->shuffleSide = RANDOM(gRng) & 1;
  BossPhantom_ClonesSplitTakeoff(p);
}

static void BossPhantom_ClonesSplitTakeoff(BossPhantom* p) {
  if (BossPhantom_IsJumpTakeoff(p)) p->mode[3] = 2;
}

static void BossPhantom_ClonesSplitAir(BossPhantom* p) {
  BossPhantom_MoveX(p, VELOCITY(p)->x);
  if (BossPhantom_UpdateAirborne(p)) p->mode[3] = 3;
}

static void BossPhantom_ClonesSplitLand(BossPhantom* p) {
  if (BossPhantom_UpdateLanding(p)) {
    PlaySound(SE_PHANTOM_RETSU);
    p->mode[3] = 4;
    BossPhantom_SetAnim(p, 14);
  }
}

static void BossPhantom_ClonesSplitPose(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[6]);
  if (IsSpriteAnimEnd(p)) {
    p->mode[3] = 5;
    BossPhantom_SetAnim(p, 15);
    p->work[2] = 4;
  } else if (((p->motion).cmdIdx == 0) && ((p->motion).duration <= 1)) {
    SET_FACING_2(p, FALSE);
  }
}

static void BossPhantom_ClonesSplitSpawn(BossPhantom* p) {
  s32 n = p->work[2] - 1;
  p->work[2] = n;
  if (n == 0) {
    u32 slot;
    u8 i;
    s32 x;
    bool8 right;
    p->mode[3] = 6;
    slot = RANDOM(gRng) & 3;
    x = (slot - 2) * PIXEL(48) + PIXEL(24);
    UNK_COORD(p)->x = p->pos.x + x;
    right = (UNK_COORD(p)->x - p->pos.x) > 0;
    // IDIOM(plus-minus-n)
    VELOCITY(p)->x = right * PIXEL(2) - PIXEL(1);
    p->work[2] = 0;
    p->partFlags = 0;
    for (i = 0; i < 4; i++) {
      if (i != slot) CreatePhantomDecoy((Entity*)p, i);
    }
    CreatePhantomDecoy((Entity*)p, 4);
  }
}

static void BossPhantom_ClonesSplitSpread(BossPhantom* p) {
  s32 n;
  p->partFlags = 0;
  n = p->work[2] + 1;
  p->work[2] = n;
  if (n & 3) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  p->pos.x += VELOCITY(p)->x;
  if ((((UNK_COORD(p)->x - p->pos.x) >= 0) ? (UNK_COORD(p)->x - p->pos.x) : (p->pos.x - UNK_COORD(p)->x)) < PIXEL(1)) {
    p->pos.x = UNK_COORD(p)->x;
    *((u16*)&p->mode[2]) = 2;
    p->work[3] = 141 - p->work[2];
    p->work[2] = 0;
  }
}

// 分身の中で待ち, 分身と本体のどちらが斬られたかと時間切れに応じて次の手を選ぶ
static void BossPhantom_ClonesWait(BossPhantom* p) {
  s32 n = p->work[2] + 1;
  p->work[2] = n;
  if (n & 3) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  if (p->partFlags & (1 << 4)) {
    p->partFlags = (1 << 0);
    *((u16*)&p->mode[2]) = 5;
    return;
  }
  if (p->work[2] > p->work[3] - 60) {
    p->partFlags = (1 << 3);
    Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[8]);
    if ((p->body).status & BODY_STATUS_WHITE) {
      if (--p->shufflesLeft == 0) {
        *((u16*)&p->mode[2]) = 4;
      } else {
        *((u16*)&p->mode[2]) = 3;
      }
      return;
    }
  }
  if (p->work[2] > p->work[3]) {
    if ((((pZero2->pos.x - p->pos.x) >= 0) ? (pZero2->pos.x - p->pos.x) : (p->pos.x - pZero2->pos.x)) < PIXEL(64)) {
      p->flags |= DISPLAY;
      p->partFlags = (1 << 0);
      p->mode[1] = 1, *((u16*)&p->mode[2]) = 0;
    } else if (--p->shufflesLeft == 0) {
      *((u16*)&p->mode[2]) = 4;
    } else {
      *((u16*)&p->mode[2]) = 3;
    }
  }
}

static const BossPhantomFunc sPhantomClonesShuffleSteps[3];

static void BossPhantom_ClonesShuffle(BossPhantom* p) { sPhantomClonesShuffleSteps[p->mode[3]](p); }

static void BossPhantom_ClonesShuffleStart(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[6]);
  EnableSpriteAnimation_Affine(p);
  SetSpriteTableChara(p);
  BossPhantom_SetAnim(p, 15);
  p->mode[3] = 1;
  p->work[2] = 0;
  p->partFlags = (1 << 2);
}

// 点滅しながら縦に伸び縮みし, 本物と分身の位置をランダムに入れ替える
static void BossPhantom_ClonesShuffleOut(BossPhantom* p) {
  s32 n, mag;
  n = p->work[2] + 1;
  p->work[2] = n;
  if (p->work[2] < 16) {
    if (!(n & 3)) {
      p->flags &= ~DISPLAY;
    } else {
      p->flags |= DISPLAY;
    }
  } else if (p->work[2] < 48) {
    if (!(n & 2)) {
      p->flags &= ~DISPLAY;
    } else {
      p->flags |= DISPLAY;
    }
  } else {
    if (n & 3) {
      p->flags &= ~DISPLAY;
    } else {
      p->flags |= DISPLAY;
    }
  }
  mag = SIN(p->work[2]) + Q8(1);
  (p->spr).mag.y = mag;
  if (p->work[2] == 64) {
    u32 slot;
    u8 i;
    s32 x, ofs;
    slot = RANDOM(gRng) & 3;
    // FAKEMATCH(plus-minus-n)
    x = p->arenaCenter;
    x += (16 - p->shuffleSide * 32) * PIXEL(1);
    p->shuffleSide ^= 1;
    p->pos.x = x;
    for (i = 0; i < 4; i++) {
      if (i != slot) CreatePhantomDecoy((Entity*)p, i + 5);
    }
    ofs = (slot - 2) * PIXEL(48) + PIXEL(24);
    p->pos.x = x + ofs;
    p->mode[3] = 2;
    p->partFlags = (1 << 0);
  }
}

static void BossPhantom_ClonesShuffleIn(BossPhantom* p) {
  s32 n, mag;
  p->partFlags = 0;
  n = p->work[2] + 1;
  p->work[2] = n;
  if (p->work[2] < 80) {
    if (!(n & 3)) {
      p->flags |= DISPLAY;
    } else {
      p->flags &= ~DISPLAY;
    }
  } else if (p->work[2] < 112) {
    if (n & 2) {
      p->flags |= DISPLAY;
    } else {
      p->flags &= ~DISPLAY;
    }
  } else {
    if (n & 3) {
      p->flags |= DISPLAY;
    } else {
      p->flags &= ~DISPLAY;
    }
  }
  mag = SIN(p->work[2]) + Q8(1);
  (p->spr).mag.y = mag;
  if (p->work[2] == 128) {
    Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[8]);
    EnableSpriteAnimation_Normal(p);
    SetSpriteTableChara(p);
    BossPhantom_SetAnim(p, 15);
    p->partFlags = (1 << 3);
    *((u16*)&p->mode[2]) = 2;
    p->work[2] = 0;
    p->work[3] = 16;
  }
}

static const BossPhantomFunc sPhantomClonesShurikenSteps[6];

static void BossPhantom_ClonesShuriken(BossPhantom* p) { sPhantomClonesShurikenSteps[p->mode[3]](p); }

static void BossPhantom_ClonesShurikenTakeoff(BossPhantom*);

static void BossPhantom_ClonesShurikenStart(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  p->mode[3] = 1;
  VELOCITY(p)->y = -PIXEL(5.75);
  BossPhantom_StartJump(p);
  p->partFlags = (1 << 1);
  BossPhantom_ClonesShurikenTakeoff(p);
}

static void BossPhantom_ClonesShurikenTakeoff(BossPhantom* p) {
  s32 n = p->work[2] + 1;
  p->work[2] = n;
  if (n & 3) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  if (BossPhantom_IsJumpTakeoff(p)) p->mode[3] = 2;
}

static void BossPhantom_ClonesShurikenRise(BossPhantom* p) {
  s32 n = p->work[2] + 1;
  p->work[2] = n;
  if (n & 3) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  BossPhantom_UpdateAirborne(p);
  if (VELOCITY(p)->y > 0) {
    p->partFlags = (1 << 0);
    p->flags |= DISPLAY;
    BossPhantom_SetAnim(p, 8);
    p->work[2] = 0;
    p->mode[3] = 3;
  }
}

// 残差は c.x と c.y のレジスタ r2/r3 の入れ替えだけ, CrossShurikenRelease と同じ形
// Tier A/C (構造体コピー, dy を先に計算, c.y を先に代入, Zero の座標の一時変数) は試済, dy を先にするとレジスタは合うが Zero の座標を読む順が逆になる, 未: Tier C の残り
NON_MATCH void BossPhantom_ClonesShurikenRelease(BossPhantom* p) {
#ifdef NONMATCHING_C
  if (++p->work[2] == 20) {
    Coords32 c;
    s32 dx, dy;
    u8 angle;
    c.x = p->pos.x;
    c.y = p->pos.y;
    dx = pZero2->pos.x - c.x;
    dy = pZero2->pos.y - c.y - PIXEL(24);
    angle = ArcTan2(dx >> 8, dy >> 8) >> 8;
    if (angle > 0x80) {
      if (angle > 0xC0) {
        angle = 0;
      } else {
        angle = 0x80;
      }
    }
    PlaySound(SE_PHANTOM_SHURIKEN);
    CreatePhantomCrossShuriken(&c, PIXEL(3.5), angle);
  }
  if (IsSpriteAnimEnd(p)) {
    BossPhantom_GotoAnim(p, 3, 2, 1);
    p->mode[3] = 4;
  }
#else
  INCFUNC("asm/func/BossPhantom_ClonesShurikenRelease.inc");
#endif
}

static void BossPhantom_ClonesShurikenFall(BossPhantom* p) {
  if (BossPhantom_UpdateAirborne(p)) p->mode[3] = 5;
}

static void BossPhantom_ClonesShurikenLand(BossPhantom* p) {
  if (BossPhantom_UpdateLanding(p) < 0) {
    p->mode[1] = 0, *((u16*)&p->mode[2]) = 0;
  }
}

static const BossPhantomFunc sPhantomClonesPlungeSteps[5];

static void BossPhantom_ClonesPlunge(BossPhantom* p) { sPhantomClonesPlungeSteps[p->mode[3]](p); }

static void BossPhantom_ClonesPlungeAppear(BossPhantom*);

static void BossPhantom_ClonesPlungeStart(BossPhantom* p) {
  p->pos.x = pZero2->pos.x;
  p->pos.y = CAM->pos.y - PIXEL(48);
  BossPhantom_MoveX(p, 0);
  VELOCITY(p)->y = 0;
  BossPhantom_SetAnim(p, 12);
  p->mode[3] = 1;
  PlaySound(SE_PHANTOM_UTSUSEMI);
  BossPhantom_PuffSmoke(p);
  p->work[2] = 12;
  BossPhantom_ClonesPlungeAppear(p);
}

static void BossPhantom_ClonesPlungeAppear(BossPhantom* p) {
  if (--p->work[2] == 0) {
    p->flags |= DISPLAY;
    Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[2]);
    p->mode[3] = 2;
  }
}

static void BossPhantom_ClonesPlungeFall(BossPhantom* p) {
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if ((p->body).status & BODY_STATUS_HIT) {
    VELOCITY(p)->y = -PIXEL(3);
    BossPhantom_SetAnim(p, 13);
    p->mode[3] = 4;
  }
  if (BossPhantom_MoveY(p, VELOCITY(p)->y)) {
    BossPhantom_SetAnim(p, 4);
    p->mode[3] = 3;
  }
}

static void BossPhantom_ClonesPlungeLand(BossPhantom* p) {
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 0, *((u16*)&p->mode[2]) = 0;
  }
}

static void BossPhantom_ClonesPlungeBounce(BossPhantom* p) {
  VELOCITY(p)->y += PIXEL(1) / 4;
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  if (BossPhantom_MoveY(p, VELOCITY(p)->y)) {
    VELOCITY(p)->y = -PIXEL(3);
    BossPhantom_SetAnim(p, 4);
    p->mode[3] = 3;
  }
}

// スクリプトの合図で名乗りを上げ, 分身に使う Pantheon のグラフィックを読み込んでから戦闘に入る
static void BossPhantom_Intro(BossPhantom* p) {
  switch (p->mode[2]) {
    case 0: {
      BossPhantom_SetAnim(p, 0);
      UpdateSpriteAnimation(p);
      p->mode[2] = 20;
      break;
    }
    case 20: {
      BossPhantom_SetAnim(p, 0);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) p->mode[2]++;
      break;
    }
    case 22: {
      PlaySound(SE_PHANTOM_START);
      LOAD_OBJECT_GRAPHIC(OM019_PANTHEON_HUNTER);
      BossPhantom_SetAnim(p, 14);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 24: {
      BossPhantom_SetAnim(p, 15);
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 25: {
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 26: {
      BossPhantom_SetAnim(p, 0);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 27: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 0, *((u16*)&p->mode[2]) = 0;
      }
      break;
    }
  }
}

static const BossPhantomFunc sPhantomMakibishiSteps[4];

static void BossPhantom_Makibishi(BossPhantom* p) { sPhantomMakibishiSteps[p->mode[2]](p); }

static void BossPhantom_MakibishiStart(BossPhantom* p) {
  switch (p->mode[3]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM188_PHANTOM, 22));
      p->mode[3]++;
      break;
    }
    case 1: {
      if (IsSpriteAnimEnd(p)) {
        p->mode[3] = 0;
        p->mode[2]++;
      }
      break;
    }
  }
}

// 姿を消してから上空に現れ, マキビシを 3 個まく
static void BossPhantom_MakibishiThrow(BossPhantom* p) {
  switch (p->mode[3]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[6]);
      p->flags &= ~DISPLAY;
      p->work[2] = 24;
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[3]++;
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
      p->flags |= DISPLAY;
      p->pos.y -= PIXEL(80);
      SetSpriteAnimation(p, MOTION(CM188_PHANTOM, 23));
      p->mode[3]++;
      break;
    }
    case 3: {
      if (((p->motion).cmdIdx == 5) && ((p->motion).duration == 1)) {
        PlaySound(SE_PHANTOM_SHURIKEN);
        CreatePhantomMakibishi((Entity*)p, 0);
        CreatePhantomMakibishi((Entity*)p, 1);
        CreatePhantomMakibishi((Entity*)p, 2);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[3] = 0;
        p->mode[2]++;
      }
      break;
    }
  }
}

static void BossPhantom_MakibishiVanish(BossPhantom* p) {
  switch (p->mode[3]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM188_PHANTOM, 24));
      p->mode[3]++;
      break;
    }
    case 1: {
      if (IsSpriteAnimEnd(p)) p->mode[3] = 2;
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[6]);
      p->flags &= ~DISPLAY;
      p->work[2] = 24;
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->mode[3] = 0;
        p->mode[2]++;
      }
      break;
    }
  }
}

// 床に戻って足場の内側へ 64 ピクセルずれた位置に現れ, Zero を向いて闇駆けに移る
static void BossPhantom_MakibishiReappear(BossPhantom* p) {
  switch (p->mode[3]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
      p->flags |= DISPLAY;
      p->pos.y += PIXEL(80);
      if (p->pos.x < p->arenaCenter) {
        if (p->pos.x - PIXEL(64) < p->arenaLeft) {
          p->pos.x += PIXEL(64);
        } else {
          p->pos.x -= PIXEL(64);
        }
      } else {
        if (p->pos.x + PIXEL(64) > p->arenaRight) {
          p->pos.x -= PIXEL(64);
        } else {
          p->pos.x += PIXEL(64);
        }
      }
      SET_FACING_2(p, p->pos.x < pZero2->pos.x);
      SetSpriteAnimation(p, MOTION(CM188_PHANTOM, 25));
      p->mode[3]++;
      break;
    }
    case 1: {
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 1, *((u16*)&p->mode[2]) = 0;
      }
      break;
    }
  }
}

static const BossPhantomFunc sPhantomDeads[1];

static void BossPhantom_Die(BossPhantom* p) { sPhantomDeads[p->mode[1]](p); }

// 床まで落ちて倒れ, スクリプトの合図を待ってから煙とともに消える
static void BossPhantom_Death(BossPhantom* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      EXIT_BODY(p);
      SetSpriteAnimation(p, MOTION(CM188_PHANTOM, 14));
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(1) / 4;
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM188_PHANTOM, 19));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        gStageRun.vm.active |= VM_FLAG1;
        PlaySound(SE_UNK_110);
        BossPhantom_PuffSmoke(p);
        p->mode[2]++;
      }
      break;
    }
    case 6:
      break;
  }
}

static void BossPhantom_SetAnim(BossPhantom* p, s32 anim) {
  p->anim = anim;
  SetSpriteAnimation(p, sPhantomMotions[anim]);
}

static void BossPhantom_GotoAnim(BossPhantom* p, s32 anim, s32 cmdIdx, s32 duration) {
  p->anim = anim;
  GotoSpriteAnimation(p, sPhantomMotions[anim], cmdIdx, duration);
}

static void BossPhantom_UpdateAnim(BossPhantom* p) { UpdateSpriteAnimation(p); }

static void BossPhantom_FaceZero(BossPhantom* p) { SET_FACING_2(p, BossPhantom_ShouldFaceRight(p)); }

static bool8 BossPhantom_ShouldFaceRight(BossPhantom* p) {
  s32 x = p->pos.x;
  if (x != pZero2->pos.x) {
    return x < pZero2->pos.x;
  }
  return (p->flags & X_FLIP) != 0;
}

// 足場の左右端で止めながら横に動かし, 端に当たったら TRUE を返す
static bool8 BossPhantom_MoveX(BossPhantom* p, s32 dx) {
  s32 x = p->pos.x + dx;
  if (x - p->arenaLeft <= p->arenaWidth) {
    p->pos.x = x;
    return FALSE;
  }
  if (x < p->arenaLeft) {
    p->pos.x = p->arenaLeft;
  } else {
    p->pos.x = p->arenaRight;
  }
  return TRUE;
}

static bool8 BossPhantom_MoveY(BossPhantom* p, s32 dy) {
  s32 y = p->pos.y + dy;
  if (y < Collision_FindFloorY(p->pos.x, p->pos.y)) {
    p->pos.y = y;
    return FALSE;
  }
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  return TRUE;
}

static void BossPhantom_StartJump(BossPhantom* p) {
  BossPhantom_SetAnim(p, 3);
  BossPhantom_FaceZero(p);
}

static bool8 BossPhantom_IsJumpTakeoff(BossPhantom* p) {
  if (((p->motion).cmdIdx == 1) && ((p->motion).duration <= 1)) {
    SET_FACING_2(p, FALSE);
    return TRUE;
  }
  return FALSE;
}

static bool8 BossPhantom_UpdateAirborne(BossPhantom* p) {
  s32 vy;
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[12]);
  vy = VELOCITY(p)->y;
  if (BossPhantom_MoveY(p, vy)) {
    BossPhantom_SetAnim(p, 4);
    BossPhantom_FaceZero(p);
    return TRUE;
  }
  if (p->mode[2] == 5) {
    VELOCITY(p)->y = vy + 168;
  } else {
    VELOCITY(p)->y = vy + 64;
  }
  return FALSE;
}

static s8 BossPhantom_UpdateLanding(BossPhantom* p) {
  Hitbox_SetDefs(&p->body, &sPhantomHitboxDefs[0]);
  if ((p->motion).state == MOTION_STATE_2) {
    return -1;
  }
  if ((p->motion).state == ANIM_END) {
    return 1;
  }
  return 0;
}

s8 BossPhantom_CalcRideJumpFrames(BossPhantom* p) {
  Entity* q = p->link;
  if (VELOCITY(q)->y <= -128) {
    s32 floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
    s32 px = p->pos.x;
    s32 qx = q->pos.x;
    s32 h = q->pos.y - floorY - PIXEL(5);
    s32 i, v;
    if (((qx - px) >= -PIXEL(16)) && ((qx - px) <= PIXEL(16))) {
      i = 0;
      do {
        i++;
        h -= 128;
        v = sPhantomJumpHeights[i] - PIXEL(9);
      } while (-v >= h);
      return i - 1;
    }
    i = 0;
    do {
      i++;
    } while (sPhantomJumpHeights[i] - PIXEL(9) <= PIXEL(32));
    i--;
    h -= (i + 8) * 128;
    if (h <= -PIXEL(32)) {
      return i;
    }
  }
  return -1;
}

// 手裏剣の動きを n フレーム先まで計算して, 飛び乗る位置を決める
static void BossPhantom_PredictShurikenPos(BossPhantom* p, s8 n) {
  Entity* q = p->link;
  Coords32 c, d, a;
  u32 m;
  c = q->pos;
  d = (*VELOCITY(q));
  a = (*UNK_COORD(q));
  m = 0;
  if (q->mode[2] > 1) {
    m = 1;
  }
  do {
    if (sPhantomShurikenMoves[m]((Entity*)p, &c, &d, &a)) {
      m = (m == 0);
    }
  } while (--n);
  (p->rideTarget).x = c.x;
  (p->rideTarget).y = c.y;
}

// clang-format off
static const MotionID sPhantomMotions[21] = {
    MOTION(CM188_PHANTOM, 0),
    MOTION(CM188_PHANTOM, 11),
    MOTION(CM188_PHANTOM, 13),
    MOTION(CM188_PHANTOM, 3),
    MOTION(CM188_PHANTOM, 10),
    MOTION(CM188_PHANTOM, 17),
    MOTION(CM188_PHANTOM, 18),
    MOTION(CM188_PHANTOM, 12),
    MOTION(CM188_PHANTOM, 6),
    MOTION(CM188_PHANTOM, 4),
    MOTION(CM188_PHANTOM, 5),
    MOTION(CM188_PHANTOM, 7),
    MOTION(CM188_PHANTOM, 8),
    MOTION(CM188_PHANTOM, 9),
    MOTION(CM188_PHANTOM, 1),
    MOTION(CM188_PHANTOM, 2),
    MOTION(CM188_PHANTOM, 16),
    MOTION(CM188_PHANTOM, 14),
    MOTION(CM188_PHANTOM, 15),
    MOTION(CM188_PHANTOM, 19),
    MOTION(CM188_PHANTOM, 20),
}; // 0x08365214
// clang-format on

// 0x08365240
// 重力 64 で n フレーム上昇したときの高さ
static const s32 sPhantomJumpHeights[32] = {
    0x00000000, 0x00000040, 0x000000C0, 0x00000180, 0x00000280, 0x000003C0, 0x00000540, 0x00000700, 0x00000900, 0x00000B40, 0x00000DC0, 0x00001080, 0x00001380, 0x000016C0, 0x00001A40, 0x00001E00,
    0x00002200, 0x00002640, 0x00002AC0, 0x00002F80, 0x00003480, 0x000039C0, 0x00003F40, 0x00004500, 0x00004B00, 0x00005140, 0x000057C0, 0x00005E80, 0x00006580, 0x00006CC0, 0x00007440, 0x00007C00,
};

static const HitboxDef sPhantomHitboxDefs[14] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     hitzone : 5,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(14), PIXEL(16), PIXEL(28)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(14), PIXEL(16), PIXEL(28)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     hitzone : 5,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     hitzone : 5,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(16), -PIXEL(9), PIXEL(48), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 4,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {-PIXEL(5), -PIXEL(12), PIXEL(26), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 5,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(19), PIXEL(16), PIXEL(38)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(19), PIXEL(16), PIXEL(38)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     hitzone : 5,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(19), PIXEL(16), PIXEL(38)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(19), PIXEL(16), PIXEL(38)},
     },
};  // 0x083652C0

static void BossPhantom_Death(BossPhantom* p);

static const BossPhantomFunc sPhantomDeads[1] = {
    BossPhantom_Death,
};  // 0x08365410

static void BossPhantom_UpdateMode(BossPhantom* p);

static const BossPhantomFunc sPhantomUpdates[1] = {
    BossPhantom_UpdateMode,
};  // 0x08365414

static void BossPhantom_Neutral(BossPhantom* p);
static void BossPhantom_DashSlash(BossPhantom* p);
static void BossPhantom_CrossShuriken(BossPhantom* p);
static void BossPhantom_ShurikenRide(BossPhantom* p);
static void BossPhantom_Clones(BossPhantom* p);
static void BossPhantom_Intro(BossPhantom* p);
static void BossPhantom_Makibishi(BossPhantom* p);

static const BossPhantomFunc sPhantomModes[7] = {
    BossPhantom_Neutral,
    BossPhantom_DashSlash,
    BossPhantom_CrossShuriken,
    BossPhantom_ShurikenRide,
    BossPhantom_Clones,
    BossPhantom_Intro,
    BossPhantom_Makibishi,
};  // 0x08365418

static void BossPhantom_NeutralStart(BossPhantom* p);
static void BossPhantom_ChooseNextMode(BossPhantom* p);

static const BossPhantomFunc sPhantomNeutralSteps[2] = {
    BossPhantom_NeutralStart,
    BossPhantom_ChooseNextMode,
};  // 0x08365434

static void BossPhantom_DashSlashStart(BossPhantom* p);
static void BossPhantom_Dash(BossPhantom* p);
static void BossPhantom_DashBrake(BossPhantom* p);
static void BossPhantom_DashFlinch(BossPhantom* p);

static const BossPhantomFunc sPhantomDashSlashSteps[4] = {
    BossPhantom_DashSlashStart,
    BossPhantom_Dash,
    BossPhantom_DashBrake,
    BossPhantom_DashFlinch,
};  // 0x0836543C

void BossPhantom_DashToZero(BossPhantom* p);
static void BossPhantom_Slash(BossPhantom* p);

static const BossPhantomFunc sPhantomDashSteps[2] = {
    BossPhantom_DashToZero,
    BossPhantom_Slash,
};  // 0x0836544C

static void BossPhantom_DashBrakeStart(BossPhantom* p);
void BossPhantom_DashBrakeSlide(BossPhantom* p);

static const BossPhantomFunc sPhantomDashBrakeSteps[2] = {
    BossPhantom_DashBrakeStart,
    BossPhantom_DashBrakeSlide,
};  // 0x08365454

static void BossPhantom_DashFlinchStart(BossPhantom* p);
static void BossPhantom_DashFlinchSlide(BossPhantom* p);

static const BossPhantomFunc sPhantomDashFlinchSteps[2] = {
    BossPhantom_DashFlinchStart,
    BossPhantom_DashFlinchSlide,
};  // 0x0836545C

void BossPhantom_CrossShurikenStart(BossPhantom* p);
static void BossPhantom_CrossShurikenTakeoff(BossPhantom* p);
static void BossPhantom_CrossShurikenRise(BossPhantom* p);
static void BossPhantom_CrossShurikenLand(BossPhantom* p);
void BossPhantom_CrossShurikenRelease(BossPhantom* p);
static void BossPhantom_CrossShurikenFall(BossPhantom* p);

static const BossPhantomFunc sPhantomCrossShurikenSteps[6] = {
    BossPhantom_CrossShurikenStart,
    BossPhantom_CrossShurikenTakeoff,
    BossPhantom_CrossShurikenRise,
    BossPhantom_CrossShurikenLand,
    BossPhantom_CrossShurikenRelease,
    BossPhantom_CrossShurikenFall,
};  // 0x08365464

static void BossPhantom_RideJumpAway(BossPhantom* p);
static void BossPhantom_RideThrow(BossPhantom* p);
static void BossPhantom_RideWaitForShuriken(BossPhantom* p);
static void BossPhantom_RideJumpOn(BossPhantom* p);
static void BossPhantom_Riding(BossPhantom* p);
static void BossPhantom_RidePlunge(BossPhantom* p);

static const BossPhantomFunc sPhantomShurikenRideSteps[6] = {
    BossPhantom_RideJumpAway,
    BossPhantom_RideThrow,
    BossPhantom_RideWaitForShuriken,
    BossPhantom_RideJumpOn,
    BossPhantom_Riding,
    BossPhantom_RidePlunge,
};  // 0x0836547C

static void BossPhantom_RideJumpAwayStart(BossPhantom* p);
static void BossPhantom_RideJumpAwayTakeoff(BossPhantom* p);
static void BossPhantom_RideJumpAwayAir(BossPhantom* p);
static void BossPhantom_RideJumpAwayLand(BossPhantom* p);
static void BossPhantom_RideJumpAwayWait(BossPhantom* p);

static const BossPhantomFunc sPhantomRideJumpAwaySteps[5] = {
    BossPhantom_RideJumpAwayStart,
    BossPhantom_RideJumpAwayTakeoff,
    BossPhantom_RideJumpAwayAir,
    BossPhantom_RideJumpAwayLand,
    BossPhantom_RideJumpAwayWait,
};  // 0x08365494

static void BossPhantom_RideThrowWindup(BossPhantom* p);
static void BossPhantom_RideThrowWaitShuriken(BossPhantom* p);
static void BossPhantom_RideThrowRelease(BossPhantom* p);
static void BossPhantom_RideThrowEnd(BossPhantom* p);

static const BossPhantomFunc sPhantomRideThrowSteps[4] = {
    BossPhantom_RideThrowWindup,
    BossPhantom_RideThrowWaitShuriken,
    BossPhantom_RideThrowRelease,
    BossPhantom_RideThrowEnd,
};  // 0x083654A8

static void BossPhantom_RideJumpOnStart(BossPhantom* p);
static void BossPhantom_RideJumpOnTakeoff(BossPhantom* p);
static void BossPhantom_RideJumpOnAir(BossPhantom* p);

static const BossPhantomFunc sPhantomRideJumpOnSteps[3] = {
    BossPhantom_RideJumpOnStart,
    BossPhantom_RideJumpOnTakeoff,
    BossPhantom_RideJumpOnAir,
};  // 0x083654B8

static void BossPhantom_RidingStart(BossPhantom* p);
static void BossPhantom_RidingLand(BossPhantom* p);
void BossPhantom_RidingRise(BossPhantom* p);
static void BossPhantom_RidingThrowKunai(BossPhantom* p);
static void nop_0805f930(BossPhantom* p);

static const BossPhantomFunc sPhantomRidingSteps[5] = {
    BossPhantom_RidingStart,
    BossPhantom_RidingLand,
    BossPhantom_RidingRise,
    BossPhantom_RidingThrowKunai,
    nop_0805f930,
};  // 0x083654C4

static void BossPhantom_RidePlungeStart(BossPhantom* p);
static void BossPhantom_RidePlungeRise(BossPhantom* p);
static void BossPhantom_RidePlungeFall(BossPhantom* p);
static void BossPhantom_RidePlungeBounce(BossPhantom* p);
static void BossPhantom_RidePlungeLand(BossPhantom* p);

static const BossPhantomFunc sPhantomRidePlungeSteps[5] = {
    BossPhantom_RidePlungeStart,
    BossPhantom_RidePlungeRise,
    BossPhantom_RidePlungeFall,
    BossPhantom_RidePlungeBounce,
    BossPhantom_RidePlungeLand,
};  // 0x083654D8

static void BossPhantom_ClonesStart(BossPhantom* p);
static void BossPhantom_ClonesSplit(BossPhantom* p);
static void BossPhantom_ClonesWait(BossPhantom* p);
static void BossPhantom_ClonesShuffle(BossPhantom* p);
static void BossPhantom_ClonesShuriken(BossPhantom* p);
static void BossPhantom_ClonesPlunge(BossPhantom* p);

static const BossPhantomFunc sPhantomClonesSteps[6] = {
    BossPhantom_ClonesStart,
    BossPhantom_ClonesSplit,
    BossPhantom_ClonesWait,
    BossPhantom_ClonesShuffle,
    BossPhantom_ClonesShuriken,
    BossPhantom_ClonesPlunge,
};  // 0x083654EC

static void BossPhantom_ClonesSplitStart(BossPhantom* p);
static void BossPhantom_ClonesSplitTakeoff(BossPhantom* p);
static void BossPhantom_ClonesSplitAir(BossPhantom* p);
static void BossPhantom_ClonesSplitLand(BossPhantom* p);
static void BossPhantom_ClonesSplitPose(BossPhantom* p);
static void BossPhantom_ClonesSplitSpawn(BossPhantom* p);
static void BossPhantom_ClonesSplitSpread(BossPhantom* p);

static const BossPhantomFunc sPhantomClonesSplitSteps[7] = {
    BossPhantom_ClonesSplitStart,
    BossPhantom_ClonesSplitTakeoff,
    BossPhantom_ClonesSplitAir,
    BossPhantom_ClonesSplitLand,
    BossPhantom_ClonesSplitPose,
    BossPhantom_ClonesSplitSpawn,
    BossPhantom_ClonesSplitSpread,
};  // 0x08365504

static void BossPhantom_ClonesShuffleStart(BossPhantom* p);
static void BossPhantom_ClonesShuffleOut(BossPhantom* p);
static void BossPhantom_ClonesShuffleIn(BossPhantom* p);

static const BossPhantomFunc sPhantomClonesShuffleSteps[3] = {
    BossPhantom_ClonesShuffleStart,
    BossPhantom_ClonesShuffleOut,
    BossPhantom_ClonesShuffleIn,
};  // 0x08365520

static void BossPhantom_ClonesShurikenStart(BossPhantom* p);
static void BossPhantom_ClonesShurikenTakeoff(BossPhantom* p);
static void BossPhantom_ClonesShurikenRise(BossPhantom* p);
void BossPhantom_ClonesShurikenRelease(BossPhantom* p);
static void BossPhantom_ClonesShurikenFall(BossPhantom* p);
static void BossPhantom_ClonesShurikenLand(BossPhantom* p);

static const BossPhantomFunc sPhantomClonesShurikenSteps[6] = {
    BossPhantom_ClonesShurikenStart,
    BossPhantom_ClonesShurikenTakeoff,
    BossPhantom_ClonesShurikenRise,
    BossPhantom_ClonesShurikenRelease,
    BossPhantom_ClonesShurikenFall,
    BossPhantom_ClonesShurikenLand,
};  // 0x0836552C

static void BossPhantom_ClonesPlungeStart(BossPhantom* p);
static void BossPhantom_ClonesPlungeAppear(BossPhantom* p);
static void BossPhantom_ClonesPlungeFall(BossPhantom* p);
static void BossPhantom_ClonesPlungeLand(BossPhantom* p);
static void BossPhantom_ClonesPlungeBounce(BossPhantom* p);

static const BossPhantomFunc sPhantomClonesPlungeSteps[5] = {
    BossPhantom_ClonesPlungeStart,
    BossPhantom_ClonesPlungeAppear,
    BossPhantom_ClonesPlungeFall,
    BossPhantom_ClonesPlungeLand,
    BossPhantom_ClonesPlungeBounce,
};  // 0x08365544

static void BossPhantom_MakibishiStart(BossPhantom* p);
static void BossPhantom_MakibishiThrow(BossPhantom* p);
static void BossPhantom_MakibishiVanish(BossPhantom* p);
static void BossPhantom_MakibishiReappear(BossPhantom* p);

static const BossPhantomFunc sPhantomMakibishiSteps[4] = {
    BossPhantom_MakibishiStart,
    BossPhantom_MakibishiThrow,
    BossPhantom_MakibishiVanish,
    BossPhantom_MakibishiReappear,
};  // 0x08365558

bool8 PhantomProj_MoveShurikenStraight(Entity* e, Coords32* c, Coords32* d, Coords32* a);
bool8 PhantomProj_MoveShurikenSwing(Entity* e, Coords32* c, Coords32* d, Coords32* a);

static const ShurikenMoveFunc sPhantomShurikenMoves[2] = {
    PhantomProj_MoveShurikenStraight,
    PhantomProj_MoveShurikenSwing,
};
