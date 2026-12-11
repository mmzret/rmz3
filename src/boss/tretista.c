#include "boss/tretista.h"

#include "boss.h"
#include "enemy/hell_bouncer.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "palette_animation.h"
#include "player.h"
#include "projectile.h"
#include "projectile/tretista.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

typedef bool32 (*TretistaBoolFunc)(Tretista*);
typedef void (*TretistaFunc)(Tretista*);

static const HitboxDef sTretistaHitboxDefs[13];
static const Coords32 sTretista_ExplosionOffsets[2];

static u8 sTretistaModes[2][17] = {
    {0x10, 0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x06, 0x06, 0x05, 0x07, 0x07, 0x07, 0x08, 0x08, 0x08, 0x08},
    {0x0B, 0x04, 0x04, 0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x05, 0x07, 0x07, 0x03, 0x03, 0x03, 0x03, 0x03},
};

static u8 sTretistaEXModes[2][17] = {
    {0x10, 0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x06, 0x06, 0x05, 0x07, 0x07, 0x07, 0x08, 0x08, 0x08, 0x08},
    {0x10, 0x04, 0x04, 0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x07, 0x07, 0x07, 0x09, 0x09, 0x09, 0x09, 0x09},
};

// トレテスタの攻撃の順番, Tretista_NextMode が今の行動の次を引く, 末尾の 9 (EX 技 レーザークロウ) は A ランク以上のときだけ入る
static u16 sTretistaAttackCycle[6] = {0x4, 0x5, 0x6, 0x7, 0x8, 0x9};

static bool32 Tretista_PlayIntro(Tretista*);
Projectile* CreateTretistaBreathGas(Entity*, Coords32*, u8);
Projectile* CreateTretistaPipe(Entity*, Coords32*, u8);
Projectile* CreateTretistaContainer(Entity*, Coords32*, u8);
Projectile* CreateTretistaLaserClaw(Entity*, Coords32*, u8);
static u16 Tretista_NextMode(Tretista*, u32, bool32);
static bool32 Tretista_IsFarAway(Tretista*);
void Tretista_TurnToZero(Tretista*);
Entity* CreateTretistaArmorDebris(Coords32*, u8, MotionID, u32);
Entity* CreateBossSlashedHalf(Entity*, Coords32*, MotionID, u8);

static void Tretista_Init(Tretista* p);
static void Tretista_Update(Tretista* p);
static void Tretista_Die(Tretista* p);
static void Tretista_OnHit(HitboxBody*, Coords32*, Coords32*);

const BossRoutine gTretistaRoutine = {
    [ENTITY_INIT] = (void*)Tretista_Init,
    [ENTITY_UPDATE] = (void*)Tretista_Update,
    [ENTITY_DIE] = (void*)Tretista_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static Tretista* Unused_CreateTretista(Coords32* c, u8 n) {
  Tretista* p = AllocEntityLast(gBossHeaderPtr);
  if (p != NULL) {
    INIT_BOSS_ROUTINE(p, BOSS_TRETISTA);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static void Tretista_Init(Tretista* p) {
  s32 y;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags &= ~DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING_2(p, FALSE);
  ResetBossBody((void*)p, &sTretistaHitboxDefs[0], 96);
  HitboxBody_SetOnHit(Tretista_OnHit, &p->body);
  p->unk_b4 = 0;
  p->lastAttack = -1;
  p->prevAttack = p->lastAttack;
  p->laserClaw = NULL;
  p->hitByPipe = FALSE;
  p->unk_d8 = 1;
  p->heldObject = NULL;
  p->hellBouncers[0] = NULL;
  p->hellBouncers[1] = NULL;
  p->unk_d9 = 0;
  p->hellBouncersPhase = 0;
  p->pos.y = p->floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
  y = Collision_FindCeilingY(p->pos.x, p->pos.y);
  p->leftWallX = Collision_FindLeftWallX(p->pos.x, y);
  p->rightWallX = Collision_FindRightWallX(p->pos.x, y);
  p->bouncerBaseX = p->pos.x - PIXEL(112);
  if (p->work[0] == 0) {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0;
    p->mode[2] = 0;
    p->mode[3] = 0;
  } else {
    SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2;
    p->mode[2] = 0;
    p->mode[3] = 0;
  }
  p->work[1] = 0;
  p->interruptedMode = 0;
  Tretista_Update(p);
}

static bool32 true_0804dc8c(Tretista* p);
static bool32 true_0804df70(Tretista* p);
static bool32 true_0804e01c(Tretista* p);
static bool32 true_0804e08c(Tretista* p);
static bool32 true_0804e3f0(Tretista* p);
static bool32 true_0804e544(Tretista* p);
static bool32 true_0804eb38(Tretista* p);
static bool32 true_0804f2b4(Tretista* p);
static bool32 true_0804f5c0(Tretista* p);
static bool32 true_0804f7d8(Tretista* p);
static bool32 true_0804fc6c(Tretista* p);
static bool32 true_0804e8f4(Tretista* p);

static void Tretista_Appear(Tretista* p);
static void Tretista_EndAppear(Tretista* p);
static void Tretista_WaitForScript(Tretista* p);
static void Tretista_ChooseNextMode(Tretista* p);
static void Tretista_Walk(Tretista* p);
static void Tretista_MegaStomping(Tretista* p);
static void Tretista_ThrowObject(Tretista* p);
static void Tretista_HellBouncers(Tretista* p);
static void Tretista_BreathGas(Tretista* p);
static void Tretista_LaserClaw(Tretista* p);
static void Tretista_KnockBackDamage(Tretista* p);
static void Tretista_UnusedStomp(Tretista* p);

static void Tretista_Update(Tretista* p) {
  static const TretistaBoolFunc sTretistaUpdates1[12] = {
      true_0804dc8c,
      true_0804df70,
      true_0804e01c,
      true_0804e08c,
      true_0804e3f0,
      true_0804e544,
      true_0804eb38,
      true_0804f2b4,
      true_0804f5c0,
      true_0804f7d8,
      true_0804fc6c,
      true_0804e8f4,
  };

  static const TretistaFunc sTretistaUpdates2[12] = {
      Tretista_Appear,
      Tretista_EndAppear,
      Tretista_WaitForScript,
      Tretista_ChooseNextMode,
      Tretista_Walk,
      Tretista_MegaStomping,
      Tretista_ThrowObject,
      Tretista_HellBouncers,
      Tretista_BreathGas,
      Tretista_LaserClaw,
      Tretista_KnockBackDamage,
      Tretista_UnusedStomp,
  };

  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    PlaySound(SE_TRETISTA_DEATH);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[3] = 1;
    } else {
      p->mode[3] = 0;
    }
    Tretista_Die(p);
    return;
  }

  (sTretistaUpdates1[p->mode[1]])(p);
  (sTretistaUpdates2[p->mode[1]])(p);
}

static void Tretista_Death0(Tretista* p);
static void Tretista_Death1(Tretista* p);

static void Tretista_Die(Tretista* p) {
  static const TretistaFunc sTretistaDeads[2] = {
      Tretista_Death0,
      Tretista_Death1,
  };
  (sTretistaDeads[p->mode[1]])(p);
}

static void Tretista_Death0(Tretista* p) {
  StepPaletteAnimation(PANIM_73);
  StepPaletteAnimation(PANIM_74);
  StepPaletteAnimation(PANIM_75);
  StepPaletteAnimation(PANIM_76);

  switch (p->mode[2]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 37));
      p->flags |= DISPLAY;
      SET_SPRITE_YFLIP(p->spr, FALSE);
      p->flags &= ~Y_FLIP;
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2] > 0 && --(p->work[2]) == 0) p->mode[2]++;
      break;
    }
    case 2: {
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

// 倒されたら肩の犬の装甲を飛ばし, 斬られていたら体を分けて煙を出し, スクリプトの合図で爆発する
static void Tretista_Death1(Tretista* p) {
  Coords32 c;
  StepPaletteAnimation(PANIM_73);
  StepPaletteAnimation(PANIM_74);
  StepPaletteAnimation(PANIM_75);
  StepPaletteAnimation(PANIM_76);

  switch (p->mode[2]) {
    case 0: {
      u32* status;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 37));
      status = &(p->body).status;
      if (((*status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD) && p->mode[3] == 1) {
        p->mode[2] = 1;
      } else {
        p->mode[2] = 10;
      }
      EXIT_BODY(p);
      if (p->hellBouncers[0] == NULL) {
        Coords32 d;
        u32 n;
        c.x = p->pos.x + PIXEL(18);
        c.y = p->pos.y - PIXEL(84);
        n = RANDOM(gRng) & 3;
        d.x = c.x;
        d.y = c.y;
        CreateTretistaArmorDebris(&d, (p->flags & X_FLIP) != 0, MOTION(CM171_TRETISTA, 40), n);
        CreateTretistaArmorDebris(&d, (p->flags & X_FLIP) != 0, MOTION(CM171_TRETISTA, 41), n);
        CreateTretistaArmorDebris(&d, (p->flags & X_FLIP) != 0, MOTION(CM171_TRETISTA, 42), n);
        CreateTretistaArmorDebris(&d, (p->flags & X_FLIP) != 0, MOTION(CM171_TRETISTA, 43), n);
      }
      if (p->hellBouncers[1] == NULL) {
        Coords32 d;
        u32 n;
        c.x = p->pos.x - PIXEL(16);
        c.y = p->pos.y - PIXEL(84);
        n = RANDOM(gRng) & 3;
        d.x = c.x;
        d.y = c.y;
        CreateTretistaArmorDebris(&d, (p->flags & X_FLIP) != 0, MOTION(CM171_TRETISTA, 40), n);
        CreateTretistaArmorDebris(&d, (p->flags & X_FLIP) != 0, MOTION(CM171_TRETISTA, 41), n);
        CreateTretistaArmorDebris(&d, (p->flags & X_FLIP) != 0, MOTION(CM171_TRETISTA, 42), n);
        CreateTretistaArmorDebris(&d, (p->flags & X_FLIP) != 0, MOTION(CM171_TRETISTA, 43), n);
      }
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      FALLTHROUGH;
    }
    case 1:
    case 10: {
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      break;
    }
    case 2: {
      VELOCITY(p)->y = 0;
      // FAKEMATCH(plus-minus-n)
      c.x = p->pos.x;
      c.y = p->pos.y;
      if (!(p->flags & X_FLIP)) {
        c.x -= PIXEL(0);
        c.y -= PIXEL(48);
      } else {
        c.x += PIXEL(0);
        c.y -= PIXEL(48);
      }
      if (p->work[1] == 0xFF) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else if (p->work[1] == 0xFE) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      } else if (pZero2->pos.x > p->pos.x) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      }
      PlaySound(SE_LIGHT);
      p->mode[2]++;
      break;
    }
    case 3: {
      CreateBossSlashedHalf((Entity*)p, &p->pos, MOTION(CM171_TRETISTA, 39), (p->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 38));
      UpdateSpriteAnimation(p);
      p->work[2] = 68;
      p->mode[2]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0 && --p->work[2] != 0) break;
      FALLTHROUGH;
    }
    case 11: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2] = 20;
      }
      break;
    }
    case 20: {
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2]++;
      }
      break;
    }
    case 22: {
      if (!(p->flags & X_FLIP)) {
        p->laserClaw = CreateBossExplosion((Entity*)p, (Coords32*)&sTretista_ExplosionOffsets[0]);
      } else {
        p->laserClaw = CreateBossExplosion((Entity*)p, (Coords32*)&sTretista_ExplosionOffsets[1]);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      if ((p->laserClaw)->mode[0] >= 2) {
        p->mode[2]++;
      }
      break;
    }
    case 24: {
      p->work[2] = 72;
      RemovePaletteAnimation(PANIM_73);
      RemovePaletteAnimation(PANIM_74);
      RemovePaletteAnimation(PANIM_75);
      RemovePaletteAnimation(PANIM_76);
      gStageRun.vm.active |= VM_FLAG1;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 25: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->flags &= ~DISPLAY;
      }
      break;
    }
  }
}

static bool32 true_0804dc8c(Tretista* p) { return TRUE; }

static const HitboxDef sTretistaHitboxDefs[13] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), -PIXEL(18), PIXEL(36), PIXEL(38)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(4), -PIXEL(34), PIXEL(84), PIXEL(68)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           remaining : 1,
           range : {-PIXEL(26), -PIXEL(49), PIXEL(20), PIXEL(24)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {-PIXEL(4), -PIXEL(18), PIXEL(84), PIXEL(37)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(56), PIXEL(72), PIXEL(103)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           remaining : 1,
           range : {-PIXEL(15), -PIXEL(96), PIXEL(22), PIXEL(23)},
           },
    [6] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), -PIXEL(41), PIXEL(72), PIXEL(83)},
           },
    [7] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), -PIXEL(37), PIXEL(80), PIXEL(77)},
           },
    [8] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           remaining : 1,
           range : {PIXEL(0), -PIXEL(50), PIXEL(20), PIXEL(26)},
           },
    [9] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {PIXEL(0), -PIXEL(12), PIXEL(80), PIXEL(25)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(12), -PIXEL(37), PIXEL(97), PIXEL(78)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           remaining : 1,
           range : {-PIXEL(26), -PIXEL(49), PIXEL(20), PIXEL(24)},
           },
    [12] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 5,
           hardness : METAL,
           remaining : 0,
           layer : {noDamage : 0xFFFFFFFF},
           range : {-PIXEL(12), -PIXEL(12), PIXEL(97), PIXEL(24)},
           },
};  // 0x083633B0

static const Coords32 sTretista_ExplosionOffsets[2] = {
    {PIXEL(0), -PIXEL(48)},
    {PIXEL(0), -PIXEL(48)},
};  // 0x083634E8

// 登場演出, スクリプトの合図を待ち, 肩の犬が飛びかかってから本体が降ってくる演出を流す
static void Tretista_Appear(Tretista* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
        p->mode[3] = 0;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->work[0] == 0) {
        if (Tretista_PlayIntro(p) == TRUE) {
          p->mode[1] = 1;
          p->mode[2] = 7;
        }
      } else {
        p->mode[1] = 1;
        p->mode[2] = 7;
      }
      break;
    }
  }
}

// 登場演出, 肩の犬を飛びかからせ, 本体が降ってきて吠えたあと, 戻ってきた犬を肩に付ける
static bool32 Tretista_PlayIntro(Tretista* p) {
  Coords32 c;
  switch (p->mode[3]) {
    case 0: {
      p->flags &= ~DISPLAY;
      c.y = p->pos.y;
      c.x = pZero2->pos.x + PIXEL(240);
      p->hellBouncers[0] = (Entity*)CreateHellBouncer((Entity*)p, &c, 0, 0);
      ((HellBouncer*)p->hellBouncers[0])->sync = 0;
      UNK_COORD(p->hellBouncers[0])->x = p->bouncerBaseX;
      c.y = p->pos.y - PIXEL(160);
      c.x = pZero2->pos.x - PIXEL(120);
      p->hellBouncers[1] = (Entity*)CreateHellBouncer((Entity*)p, &c, 0, 1);
      ((HellBouncer*)p->hellBouncers[1])->sync = 0;
      UNK_COORD(p->hellBouncers[1])->x = p->bouncerBaseX;
      p->hellBouncers[1]->link = p->hellBouncers[0];
      p->hellBouncers[0]->link = p->hellBouncers[1];
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((HellBouncer*)p->hellBouncers[0])->sync == 1 && ((HellBouncer*)p->hellBouncers[1])->sync == 1) {
        p->mode[3]++;
      }
      break;
    }
    case 2: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 1));
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = PIXEL(1);
      p->pos.y -= PIXEL(80);
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (p->pos.y > pZero2->pos.y) {
        p->pos.y = pZero2->pos.y;
        p->mode[3]++;
      }
      break;
    }
    case 4: {
      PlaySound(SE_TRETISTA_GRAWL);
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 2));
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[3]++;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 3));
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      p->mode[3]++;
      break;
    }
    case 8: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 4));
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[3]++;
      }
      break;
    }
    case 10: {
      ((HellBouncer*)p->hellBouncers[0])->sync = 2;
      ((HellBouncer*)p->hellBouncers[1])->sync = 2;
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 11: {
      if (((HellBouncer*)p->hellBouncers[1])->sync == 3) {
        PlaySound(SE_TRETISTA_ASSEMBLE_PUPPY);
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 6));
        p->mode[3]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 12: {
      if (((HellBouncer*)p->hellBouncers[0])->sync == 3) {
        PlaySound(SE_TRETISTA_ASSEMBLE_PUPPY);
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 8));
        p->mode[3]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[3]++;
      }
      break;
    }
    case 14: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 31));
      p->mode[3]++;
      FALLTHROUGH;
    }
    case 15: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[3]++;
        return TRUE;
      }
      break;
    }
  }
  return FALSE;
}

static bool32 true_0804df70(Tretista* _) { return TRUE; }

// 登場演出の後始末, ヘルバウンサーの参照を消してイベントの終わりを待つ, case 0-6 の別のモーションの流れはどこからも使われない
static void Tretista_EndAppear(Tretista* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 33));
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
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 34));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 5: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 35));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 7: {
      p->hellBouncers[0] = NULL;
      p->hellBouncers[1] = NULL;
      UpdateSpriteAnimation(p);
      p->mode[1] = 2;
      p->mode[2] = 0;
      break;
    }
  }
}

static bool32 true_0804e01c(Tretista* _) { return TRUE; }

// スクリプトの合図で吠え, イベントが終わったら戦闘を始める
static void Tretista_WaitForScript(Tretista* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 9));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (((p->actor)->signals & BOSS_SIGNAL_INTRO) && (p->work[2] == 0)) {
        p->work[2] = 1;
        PlaySound(SE_TRETISTA_GRAWL);
      }
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->work[2] = 0;
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static bool32 true_0804e08c(Tretista* _) { return TRUE; }

// 床に下りて浮いた体を落としながら待ち, ゼロとの距離とランクで次の攻撃を選ぶ, 壁際でゼロが壁との間にいるならヘルバウンサーズとブレスガスの代わりに飛びかかる
static void Tretista_ChooseNextMode(Tretista* p) {
  switch (p->mode[2]) {
    case 0: {
      p->interruptedMode = p->mode[1];
      if (p->pos.y == Collision_FindFloorY(p->pos.x, p->pos.y)) {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 9));
      } else {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 13));
      }
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      UNK_COORD(p)->x = UNK_COORD(p)->y = 0;
      if (p->mode[3] == 0xFF) {
        p->work[3] = 1;
        p->mode[3] = 0;
      } else {
        p->work[3] = 20;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 y = Collision_FindFloorY(p->pos.x, p->pos.y);
      UNK_COORD(p)->y += PIXEL(1) / 4;
      if (UNK_COORD(p)->y > PIXEL(7)) UNK_COORD(p)->y = PIXEL(7);
      p->pos.y += UNK_COORD(p)->y;
      if (p->pos.y > y) {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 9));
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      s32 y = Collision_FindFloorY(p->pos.x, p->pos.y);
      UpdateSpriteAnimation(p);
      Tretista_TurnToZero(p);
      if (p->motion.cmdIdx == 2 && p->motion.duration == 8) {
        PlaySound(SE_TRETISTA_GRAWL);
      }
      UNK_COORD(p)->y += PIXEL(1) / 4;
      if (UNK_COORD(p)->y > PIXEL(7)) UNK_COORD(p)->y = PIXEL(7);
      p->pos.y += UNK_COORD(p)->y;
      if (p->pos.y > y) p->pos.y = y;
      if (p->pos.y != Collision_FindFloorY(p->pos.x, p->pos.y)) break;
      if ((p->work[3] != 0) && (--p->work[3] == 0)) {
        u16 mode;
        bool32 far;
        u32 r;
        if (p->lastAttack == p->prevAttack) {
          if ((gScore.total)->rank >= RANK_A) {
            far = Tretista_IsFarAway(p);
            r = RANDOM(gRng) % sTretistaEXModes[far][0];
            mode = sTretistaEXModes[far][1 + r];
            if (mode == p->lastAttack) mode = Tretista_NextMode(p, mode, TRUE);
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            far = Tretista_IsFarAway(p);
            r = RANDOM(gRng) % sTretistaModes[far][0];
            mode = sTretistaModes[far][1 + r];
            if (mode == p->lastAttack) mode = Tretista_NextMode(p, mode, FALSE);
            p->mode[1] = mode, p->mode[2] = 0;
          }
        } else {
          if ((gScore.total)->rank >= RANK_A) {
            far = Tretista_IsFarAway(p);
            r = RANDOM(gRng) % sTretistaEXModes[far][0];
            mode = sTretistaEXModes[far][1 + r];
            p->mode[1] = mode, p->mode[2] = 0;
          } else {
            far = Tretista_IsFarAway(p);
            r = RANDOM(gRng) % sTretistaModes[far][0];
            mode = sTretistaModes[far][1 + r];
            p->mode[1] = mode, p->mode[2] = 0;
          }
        }
        if (mode == 7 || mode == 8) {
          s32 wall = Collision_FindLeftWallX(p->pos.x, p->pos.y);
          if (((wall - p->pos.x > 0) ? wall - p->pos.x : p->pos.x - wall) < PIXEL(120)) {
            if (pZero2->pos.x < p->pos.x) {
              mode = 5;
              p->mode[1] = mode;
              p->mode[2] = 0;
            }
          } else {
            wall = Collision_FindRightWallX(p->pos.x, p->pos.y);
            if (((wall - p->pos.x > 0) ? wall - p->pos.x : p->pos.x - wall) < PIXEL(120)) {
              if (pZero2->pos.x > p->pos.x) {
                mode = 5;
                p->mode[1] = mode;
                p->mode[2] = 0;
              }
            }
          }
        }
        if (mode == 5) {
          far = Tretista_IsFarAway(p);
          if (far == FALSE) {
            p->mode[3] = 0;
          } else {
            p->mode[3] = 1;
          }
        }
        p->hellBouncersPhase = 0;
        p->prevAttack = p->lastAttack;
        p->lastAttack = mode;
      }
      break;
    }
  }
}

static bool32 true_0804e3f0(Tretista* _) { return TRUE; }

// ゼロの方を向いて足音を立てながら歩き, 壁に当たるか時間が来たら止まる
static void Tretista_Walk(Tretista* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 10));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      if (!(p->flags & X_FLIP)) {
        if (pZero2->pos.x > p->pos.x) {
          SET_FACING_2(p, TRUE);
        }
      } else {
        if (pZero2->pos.x < p->pos.x) {
          SET_FACING_2(p, FALSE);
        }
      }
      if (pZero2->pos.x < p->pos.x) {
        VELOCITY(p)->x = -PIXEL(1.375);
      } else {
        VELOCITY(p)->x = PIXEL(1.375);
      }
      p->work[2] = 96;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      UpdateSpriteAnimation(p);
      if ((p->motion.cmdIdx == 2 && p->motion.duration == 1) || (p->motion.cmdIdx == 9 && p->motion.duration == 1)) {
        PlaySound(SE_TRETISTA_LANDING);
      }
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(108), p->pos.y);
      } else {
        n = Collision_PushOutRight(p->pos.x - PIXEL(108), p->pos.y);
      }
      if (n != 0) {
        p->pos.x += n;
        p->work[2] = 1;
      }
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->mode[2] = 3;
      FALLTHROUGH;
    }
    case 3: {
      p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 true_0804e544(Tretista* _) { return TRUE; }

// ゼロに飛びかかって踏みつける, ゼロが遠ければ先に 135px 手前まで跳んで近づいてからもう 1 回跳ぶ
static void Tretista_MegaStomping(Tretista* p) {
  s32 tx;
  s32 n;
  if (p->mode[3] == 0 || p->mode[3] == 2) {
    switch (p->mode[2]) {
      case 0: {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 12));
        Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
        tx = pZero2->pos.x;
        if (p->mode[3] != 2) {
          if (!(p->flags & X_FLIP)) {
            if (tx > p->pos.x) {
              SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 11));
              p->work[3] = 1;
            }
          } else {
            if (tx < p->pos.x) {
              SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 11));
              p->work[3] = 1;
            }
          }
        } else {
          p->work[3] = 0;
        }
        p->work[2] = 56;
        VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
        VELOCITY(p)->y = -(PIXEL(196) / p->work[2]);
        p->work[2] = 55;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        if (p->work[3] == 1) {
          p->mode[2]++;
        } else {
          p->mode[2] = 4;
        }
        break;
      }
      case 2: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) {
          SET_FACING_2(p, !(p->flags & X_FLIP));
          p->mode[2]++;
        }
        break;
      }
      case 3: {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 12));
        Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 4: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) {
          p->mode[2]++;
        }
        break;
      }
      case 5: {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 13));
        p->work[3] = 0;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 6: {
        VELOCITY(p)->y += PIXEL(0.125);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        if (VELOCITY(p)->x > 0) {
          n = Collision_PushOutLeft(p->pos.x + PIXEL(40), p->pos.y);
        } else {
          n = Collision_PushOutRight(p->pos.x - PIXEL(40), p->pos.y);
        }
        if (n != 0) p->pos.x += n;
        if (VELOCITY(p)->y > 0 && p->work[3] == 0) {
          p->work[3] = 1;
          Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[4]);
        }
        UpdateSpriteAnimation(p);
        if (p->work[2] == 0 || --p->work[2] == 0) {
          p->mode[2]++;
        }
        break;
      }
      case 7: {
        Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 15));
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(16));
        PlaySound(SE_TRETISTA_LANDING);
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 8: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) {
          p->mode[1] = 3;
          p->mode[2] = 0;
        }
        break;
      }
    }
  } else {
    switch (p->mode[2]) {
      case 0: {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 12));
        Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
        tx = pZero2->pos.x;
        if (tx > p->pos.x) {
          tx -= PIXEL(135);
        } else {
          tx += PIXEL(135);
        }
        if (!(p->flags & X_FLIP)) {
          if (tx > p->pos.x) {
            SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 11));
            p->work[3] = 1;
          }
        } else {
          if (tx < p->pos.x) {
            SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 11));
            p->work[3] = 1;
          }
        }
        p->work[2] = 56;
        VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
        VELOCITY(p)->y = -(PIXEL(196) / p->work[2]);
        p->work[2] = 55;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        if (p->work[3] == 1) {
          p->mode[2]++;
        } else {
          p->mode[2] = 4;
        }
        break;
      }
      case 2: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) {
          SET_FACING_2(p, !(p->flags & X_FLIP));
          p->mode[2]++;
        }
        break;
      }
      case 3: {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 12));
        Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 4: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) {
          p->mode[2]++;
        }
        break;
      }
      case 5: {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 13));
        p->work[3] = 0;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 6: {
        VELOCITY(p)->y += PIXEL(0.125);
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        if (VELOCITY(p)->x > 0) {
          n = Collision_PushOutLeft(p->pos.x + PIXEL(40), p->pos.y);
        } else {
          n = Collision_PushOutRight(p->pos.x - PIXEL(40), p->pos.y);
        }
        if (n != 0) p->pos.x += n;
        if (VELOCITY(p)->y > 0 && p->work[3] == 0) {
          p->work[3] = 1;
          Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[4]);
        }
        UpdateSpriteAnimation(p);
        if (p->work[2] == 0 || --p->work[2] == 0) {
          p->mode[2]++;
        }
        break;
      }
      case 7: {
        Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 15));
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(16));
        PlaySound(SE_TRETISTA_LANDING);
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 8: {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) {
          p->mode[2] = 0;
          p->mode[3] = 2;
        }
        break;
      }
    }
  }
}

static bool32 true_0804e8f4(Tretista* _) { return TRUE; }

// ゼロの方へ振り向いて 1 回だけ飛びかかる, mode[1] を 11 にするところが無く使われない
static void Tretista_UnusedStomp(Tretista* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 zx;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 12));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      zx = pZero2->pos.x;
      if (!(p->flags & X_FLIP)) {
        if (zx > p->pos.x) {
          SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 11));
          p->work[3] = 1;
        }
      } else {
        if (zx < p->pos.x) {
          SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 11));
          p->work[3] = 1;
        }
      }
      p->work[2] = 56;
      VELOCITY(p)->x = (zx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -(PIXEL(196) / p->work[2]);
      p->work[2] = 55;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] == 1) {
        p->mode[2]++;
      } else {
        p->mode[2] = 4;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SET_FACING_2(p, !(p->flags & X_FLIP));
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 12));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 5: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 13));
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      s32 n;
      VELOCITY(p)->y += PIXEL(0.125);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0 && p->work[3] == 0) {
        p->work[3] = 1;
        Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[4]);
      }
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(40), p->pos.y);
      } else {
        n = Collision_PushOutRight(p->pos.x - PIXEL(40), p->pos.y);
      }
      if (n != 0) p->pos.x += n;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 7: {
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 15));
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(16));
      PlaySound(SE_TRETISTA_LANDING);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 true_0804eb38(Tretista* _) { return TRUE; }

// 跳んでコンテナかパイプを持ち上げ, コンテナは投げてから体当たりで壊し, パイプは曲げて投げ, 跳ね返されて当たったらのけぞる
static void Tretista_ThrowObject(Tretista* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 17));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[2] = 52;
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = -(PIXEL(422.5) / p->work[2]);
      p->work[2] = 51;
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
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 13));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[4]);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += PIXEL(5) / 16;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0 && p->work[3] == 0) {
        p->work[3] = 1;
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 18));
        if (RANDOM(gRng) & 1) {
          p->heldObject = (TretistaProj*)CreateTretistaContainer((Entity*)p, &p->pos, (p->flags & X_FLIP) != 0);
          p->mode[3] = 0;
        } else {
          p->heldObject = (TretistaProj*)CreateTretistaPipe((Entity*)p, &p->pos, (p->flags & X_FLIP) != 0);
          p->mode[3] = 1;
        }
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 18));
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(16));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->heldObject->signals |= TRETISTA_PROJ_LANDED;
      PlaySound(SE_TRETISTA_LANDING);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (!IsSpriteAnimEnd(p)) break;
      if (p->work[2] != 0 && --p->work[2] != 0) break;
      if (p->mode[3] == 0) {
        p->mode[2] = 10;
      } else {
        p->mode[2] = 40;
      }
      break;
    }
    case 10: {
      p->heldObject->signals |= TRETISTA_PROJ_THROW;
      PlaySound(SE_TRETISTA_THROW);
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 19));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[2] = 90;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      if (p->heldObject->mode[0] >= 2) {
        p->work[3] = 1;
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 12: {
      if (p->heldObject->mode[0] >= 2) {
        p->work[3] = 1;
      }
      if (p->work[3] == 1) {
        p->mode[1] = 3;
        p->mode[2] = 0;
      } else {
        if (RANDOM(gRng) & 1) {
          p->mode[2] = 20;
        } else {
          p->mode[2] = 30;
        }
        // 踏みつけて壊す (20) か体当たりで壊す (30) かを選んだのに, 常に体当たりで上書きしている
        p->mode[2] = 30;
      }
      break;
    }
    case 20: {
      s32 tx;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 12));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      if (!(p->flags & X_FLIP)) {
        tx = p->pos.x - PIXEL(152);
        if (p->pos.x - PIXEL(216) < p->leftWallX) tx = p->leftWallX + PIXEL(64);
      } else {
        tx = p->pos.x + PIXEL(152);
        if (p->pos.x + PIXEL(216) > p->rightWallX) tx = p->rightWallX - PIXEL(64);
      }
      p->work[2] = 56;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -(PIXEL(490) / p->work[2]);
      p->work[2] = 55;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 22: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 13));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      VELOCITY(p)->y += PIXEL(5) / 16;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0 && p->work[3] == 0) {
        p->work[3] = 1;
        Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[4]);
      }
      if (p->pos.y > Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(45) && VELOCITY(p)->y > 0) {
        p->heldObject->signals |= TRETISTA_PROJ_BREAK;
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 24: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 15));
      PlaySound(SE_TRETISTA_LANDING);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(16));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 25: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      break;
    }
    case 30: {
      s32 tx, dist;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 20));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[10]);
      if (!(p->flags & X_FLIP)) {
        if (p->pos.x - PIXEL(216) < p->leftWallX) {
          tx = p->leftWallX + PIXEL(64);
        } else {
          tx = p->pos.x - PIXEL(88);
        }
        VELOCITY(p)->x = -PIXEL(3);
      } else {
        if (p->pos.x + PIXEL(216) > p->rightWallX) {
          tx = p->rightWallX - PIXEL(64);
        } else {
          tx = p->pos.x + PIXEL(88);
        }
        VELOCITY(p)->x = PIXEL(3);
      }
      dist = tx - p->pos.x;
      if (dist <= 0) dist = p->pos.x - tx;
      VELOCITY(p)->y = dist;
      UNK_COORD(p)->y = dist - PIXEL(32);
      UNK_COORD(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 31: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 32: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 21));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 33: {
      p->pos.x += VELOCITY(p)->x;
      UNK_COORD(p)->x += abs(VELOCITY(p)->x);
      if (UNK_COORD(p)->x > UNK_COORD(p)->y) {
        p->heldObject->signals |= TRETISTA_PROJ_BREAK;
      }
      UpdateSpriteAnimation(p);
      if (UNK_COORD(p)->x > VELOCITY(p)->y) {
        p->mode[2]++;
      }
      break;
    }
    case 34: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 22));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 35: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      break;
    }
    case 40: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 23));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[7]);
      p->heldObject->signals |= TRETISTA_PROJ_BEND_PIPE;
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 41: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 2 && p->motion.duration == 1) {
        PlaySound(SE_TRETISTA_FOLD_PIPE);
      }
      if (!IsSpriteAnimEnd(p)) break;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 42: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 24));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[2] = 0;
      p->hitByPipe = FALSE;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 43: {
      if (p->work[2] == 0 && p->motion.cmdIdx == 1) {
        p->work[2] = 1;
        p->heldObject->signals |= TRETISTA_PROJ_THROW_PIPE;
        PlaySound(SE_TRETISTA_THROW);
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      } else if (p->hitByPipe == TRUE) {
        p->mode[2] = 50;
      }
      break;
    }
    case 44: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 9));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 45: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->hitByPipe = FALSE;
        p->mode[1] = 3;
        p->mode[2] = 0;
      } else if (p->hitByPipe == TRUE) {
        p->mode[2] = 50;
      }
      break;
    }
    case 50: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 36));
      p->work[2] = 40;
      if (!(p->flags & X_FLIP)) {
        VELOCITY(p)->x = p->pos.x + PIXEL(16);
      } else {
        VELOCITY(p)->x = p->pos.x - PIXEL(16);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 51: {
      s32 n;
      p->pos.x += Q8_MUL_FLOOR(VELOCITY(p)->x - p->pos.x, Q8(0.063));
      if (!(p->flags & X_FLIP)) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(46), p->pos.y);
      } else {
        n = Collision_PushOutRight(p->pos.x - PIXEL(46), p->pos.y);
      }
      if (n != 0) p->pos.x += n;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 52: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 9));
      p->work[2] = 50;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 53: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->hitByPipe = FALSE;
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 true_0804f2b4(Tretista* _) { return TRUE; }

// 肩の犬 2 匹を飛ばして戦わせ, 戻ってきたら肩に付け直す
static void Tretista_HellBouncers(Tretista* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 28));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      if (p->pos.x < p->leftWallX + PIXEL(50)) {
        SET_FACING_2(p, TRUE);
      } else if (p->pos.x > p->rightWallX - PIXEL(50)) {
        SET_FACING_2(p, FALSE);
      }
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && (p->work[2] == 0 || --p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 29));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[7]);
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      c.y = p->pos.y - PIXEL(43);
      c.x = p->pos.x - PIXEL(17);
      p->hellBouncers[0] = (Entity*)CreateHellBouncer((Entity*)p, &c, 1, 1);
      c.x = p->pos.x + PIXEL(17);
      p->hellBouncers[1] = (Entity*)CreateHellBouncer((Entity*)p, &c, 1, 0);
      p->hellBouncers[1]->link = p->hellBouncers[0];
      p->hellBouncers[0]->link = p->hellBouncers[1];
      PlaySound(SE_TRETISTA_HELL_BOUNCERS);
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 26));
      UpdateSpriteAnimation(p);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        UpdateSpriteAnimation(p);
        if (IsSpriteAnimEnd(p)) {
          p->mode[2]++;
        }
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 3));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[2] = 0xFF;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (((HellBouncer*)p->hellBouncers[0])->sync == 1 && ((HellBouncer*)p->hellBouncers[1])->sync == 1) {
        p->mode[2]++;
      }
      break;
    }
    case 8: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 4));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[7]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        ((HellBouncer*)p->hellBouncers[0])->sync = 2;
        ((HellBouncer*)p->hellBouncers[1])->sync = 2;
        p->mode[2]++;
      }
      break;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (((HellBouncer*)p->hellBouncers[0])->sync == 3 && ((HellBouncer*)p->hellBouncers[1])->sync == 3) {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 8));
        UpdateSpriteAnimation(p);
        p->mode[2]++;
      }
      break;
    }
    case 11: {
      PlaySound(SE_TRETISTA_ASSEMBLE_PUPPY);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 12: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 13: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 31));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 14: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->hellBouncers[0] = NULL;
        p->hellBouncers[1] = NULL;
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      break;
    }
  }
  p->hellBouncersPhase = p->mode[2];
}

static bool32 true_0804f5c0(Tretista* _) { return TRUE; }

// 本体と肩の犬からガス弾を吐き, 床を転がらせる
static void Tretista_BreathGas(Tretista* p) {
  Coords32 c1;
  Coords32 c2;
  switch (p->mode[2]) {
    case 0: {
      StartPaletteAnimation(PANIM_76, 736);
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 28));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && (p->work[2] == 0 || --p->work[2] == 0)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 30));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[7]);
      PlaySound(SE_TRETISTA_GAS_VOICE);
      p->work[2] = 2;
      p->work[3] = 3;
      p->mode[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      StepPaletteAnimation(PANIM_76);
      UpdateSpriteAnimation(p);
      p->mode[3]++;
      if (p->work[2] != 0 && (p->mode[3] - 1) % 80 == 0) {
        c1.x = p->pos.x - PIXEL(48);
        c1.y = p->pos.y - PIXEL(64);
        CreateTretistaBreathGas((Entity*)p, &c1, 0);
        c1.x = p->pos.x + PIXEL(48);
        CreateTretistaBreathGas((Entity*)p, &c1, 1);
        PlaySound(SE_TRETISTA_GAS);
        p->work[2]--;
      }
      if (p->work[3] != 0 && (p->mode[3] - 1) % 60 == 0) {
        c2.x = p->pos.x;
        c2.y = p->pos.y - PIXEL(42);
        CreateTretistaBreathGas((Entity*)p, &c2, 2);
        CreateTretistaBreathGas((Entity*)p, &c2, 3);
        PlaySound(SE_TRETISTA_GAS);
        p->work[3]--;
      }
      if ((p->work[2] == 0) && (p->work[3] == 0)) {
        p->work[2] = 20;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      StepPaletteAnimation(PANIM_76);
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 5: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 31));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      StepPaletteAnimation(PANIM_76);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 50;
        p->mode[2]++;
      }
      break;
    }
    case 7: {
      StepPaletteAnimation(PANIM_76);
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        RemovePaletteAnimation(PANIM_76);
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 true_0804f7d8(Tretista* _) { return TRUE; }

// EX 技, コンテナを持って跳んで投げ, 光の爪を出して突進しながらコンテナを貫く
static void Tretista_LaserClaw(Tretista* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 17));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[2] = 52;
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = -(PIXEL(422.5) / p->work[2]);
      p->work[2] = 51;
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
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 13));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[4]);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      VELOCITY(p)->y += PIXEL(5) / 16;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0 && p->work[3] == 0) {
        p->work[3] = 1;
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 18));
        p->heldObject = (TretistaProj*)CreateTretistaContainer((Entity*)p, &p->pos, (p->flags & X_FLIP) != 0);
        p->mode[3] = 0;
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 18));
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y - PIXEL(16));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->heldObject->signals |= TRETISTA_PROJ_LANDED;
      PlaySound(SE_TRETISTA_LANDING);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (!IsSpriteAnimEnd(p)) break;
      if (p->work[2] != 0 && --p->work[2] != 0) break;
      if (p->mode[3] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 10: {
      p->heldObject->signals |= TRETISTA_PROJ_THROW;
      PlaySound(SE_TRETISTA_THROW);
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 19));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[2] = 90;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 12: {
      p->mode[2] = 30;
      break;
    }
    case 30: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 32));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 31: {
      UpdateSpriteAnimation(p);
      if (!IsSpriteAnimEnd(p)) break;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 32: {
      p->laserClaw = (Entity*)CreateTretistaLaserClaw((Entity*)p, &p->pos, (p->flags & X_FLIP) != 0);
      StartPaletteAnimation(PANIM_73, 736);
      PlaySound(SE_TRETISTA_LASER_CROW);
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 33: {
      if (p->work[3] == 0 && p->work[2] > 20) {
        p->work[3] = 1;
        RemovePaletteAnimation(PANIM_73);
        StartPaletteAnimation(PANIM_74, 736);
      }
      if (p->work[3] == 1) {
        StepPaletteAnimation(PANIM_74);
      } else {
        StepPaletteAnimation(PANIM_73);
      }
      if (p->work[2] > 30 || ++p->work[2] > 30) {
        p->mode[2]++;
      }
      break;
    }
    case 34: {
      ((TretistaProj*)p->laserClaw)->signals |= TRETISTA_PROJ_DASH;
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 34));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      if (!(p->flags & X_FLIP)) {
        VELOCITY(p)->x = -PIXEL(3);
      } else {
        VELOCITY(p)->x = PIXEL(3);
      }
      VELOCITY(p)->y = PIXEL(120);
      UNK_COORD(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 35: {
      s32 n;
      p->pos.x += VELOCITY(p)->x;
      UNK_COORD(p)->x += abs(VELOCITY(p)->x);
      StepPaletteAnimation(PANIM_74);
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(46), p->pos.y);
      } else {
        n = Collision_PushOutRight(p->pos.x - PIXEL(46), p->pos.y);
      }
      if (n != 0) p->pos.x += n;
      UpdateSpriteAnimation(p);
      if (UNK_COORD(p)->x > VELOCITY(p)->y >> 1 && p->heldObject != NULL) {
        p->heldObject->signals |= TRETISTA_PROJ_BREAK;
        p->heldObject = NULL;
      }
      if (UNK_COORD(p)->x > VELOCITY(p)->y) {
        RemovePaletteAnimation(PANIM_74);
        p->mode[2]++;
      }
      break;
    }
    case 36: {
      ((TretistaProj*)p->laserClaw)->signals |= TRETISTA_PROJ_DASH_END;
      StartPaletteAnimation(PANIM_75, 736);
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 35));
      Hitbox_SetDefs(&p->body, &sTretistaHitboxDefs[1]);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 37: {
      StepPaletteAnimation(PANIM_75);
      UpdateSpriteAnimation(p);
      if (!IsSpriteAnimEnd(p)) break;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        RemovePaletteAnimation(PANIM_75);
        p->mode[1] = 3;
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 true_0804fc6c(Tretista* _) { return TRUE; }

// リコイルロッドで叩かれてゼロと反対へ吹き飛び, 立ち直ったら待機かヘルバウンサーズの続きに戻る
static void Tretista_KnockBackDamage(Tretista* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_TRETISTA_DAMAGE);
      if (p->interruptedMode != 7) {
        SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 36));
      }
      if (pZero2->pos.x > p->pos.x) {
        VELOCITY(p)->x = -PIXEL(2);
        SET_FACING_2(p, TRUE);
      } else {
        VELOCITY(p)->x = PIXEL(2);
        SET_FACING_2(p, FALSE);
      }
      p->flags |= DISPLAY;
      RemovePaletteAnimation(PANIM_73);
      RemovePaletteAnimation(PANIM_74);
      RemovePaletteAnimation(PANIM_75);
      RemovePaletteAnimation(PANIM_76);
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x += Q8_MUL_FLOOR(-VELOCITY(p)->x, Q8(0.032));
      VELOCITY(p)->y += PIXEL(1) / 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x + PIXEL(46), p->pos.y - PIXEL(8));
        if (n != 0) p->pos.x += n;
      }
      if (VELOCITY(p)->x < 0) {
        n = Collision_PushOutRight(p->pos.x - PIXEL(46), p->pos.y - PIXEL(8));
        if (n != 0) p->pos.x += n;
      }
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n != 0) p->pos.y += n;
      if (p->work[2] == 0 || --p->work[2] == 0) {
        if (p->interruptedMode == 7 && p->hellBouncersPhase > 4) {
          if (p->hellBouncersPhase <= 7) {
            p->mode[1] = 7, p->mode[2] = 6;
            break;
          }
          if (p->hellBouncersPhase <= 9) {
            p->mode[1] = 7, p->mode[2] = 8;
            break;
          }
        }
        p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0xFF;
      }
      break;
    }
  }
}

// シールドブーメランなどで倒されたら吹き飛ぶ向きを決め, 跳ね返されたパイプが当たったら覚え, リコイルロッドで叩かれたらのけぞらせる
static void Tretista_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  const HitboxDef* def = (body->opponent)->hitDef;
  if ((def->attr.atk.type == ATK_SHIELD_BOOMERANG) || (def->attr.atk.type == ATK_UNK14) || (def->attr.atk.type == ATK_UNK15)) {
    Tretista* p = (Tretista*)body->owner;
    Entity* q = (body->opponent)->owner;
    if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
      if (VELOCITY(q)->x < 0) {
        p->work[1] = 0xFF;
      } else {
        p->work[1] = 0xFE;
      }
    }
  }
  {
    Tretista* p = (Tretista*)body->owner;
    if ((body->opponent)->hitDef->faction == FACTION_NEUTRAL && (body->hitDef)->kind != HITBOX_GUARD && (body->hitDef)->layer.noDamage != 0xFFFFFFFF) {
      p->hitByPipe = TRUE;
    }
  }
  def = (body->opponent)->hitDef;
  if ((body->hitDef)->kind != HITBOX_GUARD && (body->hitDef)->layer.noDamage != 0xFFFFFFFF && (def->attr.hurtMask & (0xFF | (ATKFLAG_ENCHANTABLE << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16))) {
    Tretista* p = (Tretista*)body->owner;
    if (!(p->mode[1] == 10 || p->mode[1] == 6 || p->mode[1] == 9 || (p->mode[1] == 7 && p->mode[2] >= 10))) {
      p->interruptedMode = p->mode[1];
      p->mode[1] = 10, p->mode[2] = 0;
    }
  }
}

// 今の行動の次に出す攻撃を順番表から引く, A/S ランクなら EX 技も順番に入る
static u16 Tretista_NextMode(Tretista* p, u32 mode, bool32 rankAS) {
  s32 i;
  if (rankAS == 1) {
    for (i = 0; i < 6; i++) {
      if (sTretistaAttackCycle[i] == mode) {
        return sTretistaAttackCycle[(i + 1) % 6];
      }
    }
  } else {
    for (i = 0; i < 5; i++) {
      if (sTretistaAttackCycle[i] == mode) {
        return sTretistaAttackCycle[(i + 1) % 5];
      }
    }
  }
}

// ゼロが横に 135px 以上離れているか
static bool32 Tretista_IsFarAway(Tretista* p) {
  s32 zx = pZero2->pos.x;
  s32 x = p->pos.x;
  if ((zx - x) > 0) {
    if ((zx - x) < PIXEL(135)) {
      return FALSE;
    }
    return TRUE;
  } else {
    if ((x - zx) >= PIXEL(135)) {
      return TRUE;
    }
    return FALSE;
  }
}

// 待機中にゼロの方へ振り向くモーションを流し, 途中のコマで左右の向きを反転する
// 122 vs 131 命令, 原典は 2 つの振り向きモーションの「向きを立てる」処理を別々に持ち, 向きを消す処理と flags の書き込みだけを共有する, こちらは立てる処理まで 1 つにまとまる
// 原典はアニメ終了の判定が「どちらのモーションでもない」場合の処理より前に並ぶ, 試済: 終了判定を両方の case に書く (悪化), SET_FACING_2 で反転 (悪化), 三項演算子の SetSpriteAnimation (if/else の方が近い), 反転の if を肯定で書く (変わらず)
NON_MATCH void Tretista_TurnToZero(Tretista* p) {
#ifdef NONMATCHING_C
  MotionID m = MOTION_VALUE(p);
  if (m == MOTION(CM171_TRETISTA, 11)) {
    if (p->motion.cmdIdx == 3 && p->motion.duration == 1) {
      if (!(p->flags & X_FLIP)) {
        SET_FACING_2(p, TRUE);
      } else {
        SET_FACING_2(p, FALSE);
      }
    }
  } else if (m == MOTION(CM171_TRETISTA, 5)) {
    if (p->motion.cmdIdx == 2 && p->motion.duration == 1) {
      if (!(p->flags & X_FLIP)) {
        SET_FACING_2(p, TRUE);
      } else {
        SET_FACING_2(p, FALSE);
      }
    }
  } else {
    if (pZero2->pos.x > p->pos.x) {
      if (!(p->flags & X_FLIP)) {
        if (p->unk_d8 == 0) {
          SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 5));
        } else {
          SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 11));
        }
      }
    } else {
      if (p->flags & X_FLIP) {
        if (p->unk_d8 == 0) {
          SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 5));
        } else {
          SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 11));
        }
      }
    }
    return;
  }
  if (IsSpriteAnimEnd(p)) {
    if (p->unk_d8) {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 9));
    } else {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 3));
    }
  }
#else
  INCFUNC("asm/func/Tretista_TurnToZero.inc");
#endif
}
