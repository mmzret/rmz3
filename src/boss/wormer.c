#include "boss/wormer.h"

#include "boss.h"
#include "element.h"
#include "entity.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "mod.h"
#include "random.h"
#include "stagerun.h"
#include "system_data.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

typedef void (*WormerFunc)(Wormer*);

static const HitboxDef sWormerHitboxDefs[15];
static const u8 sWormerInitModes[4];
static const Coords32 sWormerElementCoord;
static const u8 sWormerEmergeHitboxes[10];
static const Coords32 sWormerNerpleShellSpeeds[3];
static const u8 sWormerSinkHitboxes[10];
static const Coords16 ALIGNED(2) sWormerSnowBallSpeeds[4];

void CreateWormerDustCloud(s32 x, s32 y, u8 pal);
void CreateWormerRockDrone(s32 x, s32 y, u8 angle, u8 pal);
void CreateWormerSnowChunk(s32 x, s32 y);
void CreateWormerSnowBall(s32 x, s32 y, s32 dx, s32 dy);
void CreateWormerSnowflake(s32 x, s32 y);
void CreatePurpleNerpleShellFromWormer(s32 x, s32 y, s32 dx, s32 dy);
void CreatePurpleNerpleFromWormer(Wormer* wormer, s32 x);

static void Wormer_Init(Wormer* p);
static void Wormer_Update(Wormer* p);
static void Wormer_Die(Wormer* p);

const BossRoutine gWormerRoutine = {
    [ENTITY_INIT] = (void*)Wormer_Init,
    [ENTITY_UPDATE] = (void*)Wormer_Update,
    [ENTITY_DIE] = (void*)Wormer_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Wormer_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) { return; }

bool8 Wormer_CheckDeath(Wormer* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    Wormer_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void Wormer_Init(Wormer* p) {
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sWormerInitModes[p->work[0]];
  p->palID = p->work[0];
  if (p->work[0] == 0) {
    LOAD_OBJECT_GRAPHIC(OM042_PURPLE_NERPLE);
  } else {
    LOAD_OBJECT_GRAPHIC(OM064_ICE_BALL);
  }
  LOAD_OBJECT_GRAPHIC(OM043_WORMER);
  LOAD_OBJECT_GRAPHIC(OM044_WORMER_ROCK_DRONE);
  p->flags |= FLIPABLE;
  p->flags &= ~DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if ((FLAG(gSystemSaveData.flags, MOD_OR_WORMER) && (p->work[0] == 0)) || (FLAG(gSystemSaveData.flags, MOD_BLANC_WORMER) && (p->work[0] == 1))) {
    ResetBossBody((void*)p, &sWormerHitboxDefs[0], 80);
  } else {
    ResetBossBody((void*)p, &sWormerHitboxDefs[0], 64);
  }
  HitboxBody_SetOnHit(Wormer_OnHit, &p->body);
  p->floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
  p->nerpleTimer = 192;
  p->swallowedNerple = FALSE;
  p->elfx = NULL;
  // FAKEMATCH(staged-store)
  p->centerX = p->pos.x >> 8;
  p->centerX = (p->centerX / 240) * PIXEL(240) + PIXEL(120);
  p->side = 0;
  Wormer_Update(p);
}

static const WormerFunc sWormerUpdates1[11];
static const WormerFunc sWormerUpdates2[11];

// 属性の演出を付け外しし, Or Wormer は一定間隔で PurpleNerple を呼んでから行動を進める
static void Wormer_Update(Wormer* p) {
  if (p->elfx != NULL) {
    if (Element_IsEffectDone(p->elfx)) p->elfx = NULL;
  } else if (((p->body).status & BODY_STATUS_WHITE) && (p->work[0] == 1)) {
    p->elfx = Element_ApplyEffect(12, (HitboxEntity*)p, &sWormerElementCoord);
  }
  if ((p->work[0] == 0) && (p->mode[1] != 1)) {
    if (--p->nerpleTimer == 0) {
      Camera* camera;
      s32 x;
      p->nerpleTimer = 192;
      camera = CAM;
      x = RANDOM(gRng) % 3 * PIXEL(48) - PIXEL(8);
      CreatePurpleNerpleFromWormer(p, camera->pos.x + x);
    }
  }
  if (!Wormer_CheckDeath(p)) {
    (sWormerUpdates1[p->mode[1]])(p);
    (sWormerUpdates2[p->mode[1]])(p);
  }
}

// 煙を出しながら点滅して消え, アイテムを落としてスクリプトに知らせる
static void Wormer_Die(Wormer* p) {
  switch (p->mode[1]) {
    case 0: {
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 8));
      p->work[2] = 255;
      EXIT_BODY(p);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] % 8 == 0) {
        Coords32 c;
        s32 y;
        // FAKEMATCH(staged-store)
        c.x = p->pos.x - PIXEL(20);
        c.x += RANDOM(gRng) % PIXEL(48);
        y = p->pos.y;
        c.y = y - RANDOM(gRng) % PIXEL(64);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      }
      if (p->work[2] % 12 == 0) {
        PlaySound(SE_ENEMY_EXPLODE);
      }
      if (p->work[2] < 128) {
        if (p->work[2] & 2) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      if (p->work[2] == 0) {
        if (p->work[0] == 0) {
          TryDropItem(10, &p->pos);
        } else {
          TryDropItem(11, &p->pos);
        }
        gStageRun.vm.active |= VM_FLAG1;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      break;
    }
  }
}

static void nop_08042890(Wormer* p) {}

// Blanc Wormer が炎で斬られたら怯ませる
static void Wormer_CheckFlameHit(Wormer* p) {
  if ((p->work[0] == 1) && ((p->body).status & BODY_STATUS_WHITE) && ((p->body).hitElement == ELEMENT_FLAME)) {
    p->mode[1] = 8, p->mode[2] = 0;
  }
}

// 流砂の中に隠れて待つ
static void Wormer_WaitUnderground(Wormer* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sWormerHitboxDefs[0]);
      p->flags &= ~DISPLAY;
      p->work[2] = 128;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[1] = 2, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Wormer_WaitForScript(Wormer* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 1) (p->spr).oam.priority = 3;
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) p->mode[2]++;
      break;
    }
    case 2: {
      p->mode[2] = 3;
      FALLTHROUGH;
    }
    case 3: {
      if (!(gStageRun.vm.active & VM_ACTIVE)) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 土煙を上げながら砂の中から現れる, Blanc Wormer は中央の左右に交互に出る
static void Wormer_Emerge(Wormer* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 1) {
        PlaySound(SE_UNK_55);
        p->pos.x = p->centerX;
        if (p->side) {
          SET_FACING_2(p, TRUE);
          p->pos.x -= PIXEL(96);
        } else {
          SET_FACING_2(p, FALSE);
          p->pos.x += PIXEL(96);
        }
        p->floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
      } else {
        PlaySound(SE_UNK_55);
      }
      p->carriesNerple = p->swallowedNerple;
      Hitbox_SetDefs(&p->body, &sWormerHitboxDefs[p->work[0] * 7 + 1]);
      p->flags |= DISPLAY;
      p->pos.y = p->floorY + PIXEL(84);
      VELOCITY(p)->y = -PIXEL(1.3125);
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 0));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      if ((p->work[2] % 2) == 0) {
        // IDIOM(plus-minus-n)
        CreateWormerDustCloud(p->pos.x + JITTER(gRng, PIXEL(12)), p->floorY, p->palID);
      }
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y < p->floorY) {
        p->pos.y = p->floorY;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      Hitbox_SetDefs(&p->body, &sWormerHitboxDefs[sWormerEmergeHitboxes[(p->motion).cmdIdx] + p->work[0] * 7]);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 3, p->mode[2] = 0;
      break;
    }
  }
}

// 地上で体を揺らしてから口を開け, 種類と状態に応じて次の攻撃を選ぶ
static void Wormer_Neutral(Wormer* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sWormerHitboxDefs[p->work[0] * 7 + 5]);
      p->work[2] = 2;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((RANDOM(gRng) & 3) == 0) {
        SetSpriteAnimation(p, MOTION(OM043_WORMER, 4));
      } else {
        SetSpriteAnimation(p, MOTION(OM043_WORMER, 3));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (((p->motion).state == ANIM_END) || ((p->motion).state == ANIM_NEXT_GOTO)) {
        if (--p->work[2] == 0) {
          p->mode[2]++;
        } else {
          p->mode[2] = 1;
        }
      }
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->work[0] == 0) {
          if (p->carriesNerple) {
            p->mode[1] = 6;
          } else {
            p->mode[1] = 4;
          }
        } else {
          if (p->side) {
            p->mode[1] = 10;
          } else {
            p->mode[1] = 9;
          }
          p->side ^= 1;
        }
        p->mode[2] = 0;
      }
      break;
    }
  }
}

// Or Wormer が岩の殻をかぶったドローンを 4 回吐き出す
static void Wormer_SpitRockDrones(Wormer* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sWormerHitboxDefs[p->work[0] * 7 + 5]);
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 6));
      p->work[2] = 4;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3] = 24;
      PlaySound(SE_ENEMY_BOMB);
      CreateWormerRockDrone(p->pos.x - PIXEL(38), p->pos.y - PIXEL(72), RANDOM(gRng) % 40 + 108, p->palID);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      if (--p->work[3] == 0) {
        p->work[2]--;
        if (p->work[2] == 0) {
          p->mode[1] = 5, p->mode[2] = 0;
        } else {
          p->mode[2] = 1;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Wormer_CloseMouth(Wormer* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sWormerHitboxDefs[p->work[0] * 7 + 5]);
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 7, p->mode[2] = 0;
      break;
    }
  }
}

// 飲み込んだ PurpleNerple の殻を 3 回吐き出す
static void Wormer_SpitNerpleShells(Wormer* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sWormerHitboxDefs[p->work[0] * 7 + 5]);
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 6));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      CreatePurpleNerpleShellFromWormer(p->pos.x - PIXEL(38), p->pos.y - PIXEL(64), sWormerNerpleShellSpeeds[p->work[2]].x, sWormerNerpleShellSpeeds[p->work[2]].y);
      p->work[3] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      if (--p->work[3] == 0) {
        p->work[2]++;
        if (p->work[2] >= 3) {
          p->mode[1] = 5, p->mode[2] = 0;
        } else {
          p->mode[2] = 1;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 体をくねらせてから土煙を上げて砂の中へ沈む
static void Wormer_Sink(Wormer* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Hitbox_SetDefs(&p->body, &sWormerHitboxDefs[sWormerSinkHitboxes[(p->motion).cmdIdx] + p->work[0] * 7]);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      if (p->work[0] == 1) {
        PlaySound(SE_UNK_55);
      } else {
        PlaySound(SE_UNK_55);
      }
      Hitbox_SetDefs(&p->body, &sWormerHitboxDefs[p->work[0] * 7 + 1]);
      VELOCITY(p)->y = PIXEL(2.625);
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 0));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]++;
      if ((p->work[2] % 2) == 0) {
        // IDIOM(plus-minus-n)
        CreateWormerDustCloud(p->pos.x + JITTER(gRng, PIXEL(12)), p->floorY, p->palID);
      }
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > p->floorY + PIXEL(84)) {
        p->swallowedNerple = FALSE;
        p->pos.y = p->floorY + PIXEL(84);
        p->mode[1] = 0, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// Blanc Wormer が炎を受けてひるみ, しばらくして潜る
static void Wormer_Flinch(Wormer* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 3));
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sWormerHitboxDefs[p->work[0] * 7 + 7]);
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[1] = 7, p->mode[2] = 0;
      break;
    }
  }
}

// 残差は雪の x に足す PIXEL(16) を原典が r8 に置いて 2 回目の雪でも使い回す点と, それに伴う RANDOM の定数のレジスタ番号のずれ (4 命令)
// Tier A/B (式の中に置く形, ofs と dy の一時変数, 項の順, u32 の ofs) は試済, 未: Tier C
NON_MATCH void Wormer_Snowfall(Wormer* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_UNK_129);
      p->work[2] = 20;
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[2]++;
      if ((p->work[2] < 16) && (p->work[2] % 3 == 0)) {
        s32 ofs, x, y;
        ofs = RANDOM(gRng) % 5 * PIXEL(48) - RANDOM(gRng) % PIXEL(24) + PIXEL(16);
        x = p->pos.x - ofs;
        ofs = RANDOM(gRng) % PIXEL(48) + PIXEL(128);
        y = CAM->pos.y - ofs;
        CreateWormerSnowflake(x, y);
        ofs = RANDOM(gRng) % 5 * PIXEL(48) - RANDOM(gRng) % PIXEL(24) + PIXEL(16);
        x = p->pos.x - ofs;
        ofs = RANDOM(gRng) % PIXEL(48) + PIXEL(128);
        y = CAM->pos.y - ofs;
        CreateWormerSnowflake(x, y);
      }
      if ((p->work[2] % 4) == 0) {
        CreateWormerSnowChunk(p->pos.x + (RANDOM(gRng) % PIXEL(20) - PIXEL(49)), p->pos.y - PIXEL(66));
        CreateWormerSnowChunk(p->pos.x + (RANDOM(gRng) % PIXEL(20) - PIXEL(49)), p->pos.y - PIXEL(66));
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
      if (--p->work[2] == 0) p->mode[1] = 5, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/Wormer_Snowfall.inc");
#endif
}

// Blanc Wormer が雪玉を 4 つ吐き出す
static void Wormer_SpitSnowBalls(Wormer* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 40;
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM043_WORMER, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0) {
        p->mode[2]++;
        break;
      }
      if (p->work[2] % 10 == 0) {
        PlaySound(SE_BLIZZACK_BOMB);
        CreateWormerSnowBall(p->pos.x + PIXEL(44), p->pos.y - PIXEL(70), sWormerSnowBallSpeeds[p->work[3]].x, sWormerSnowBallSpeeds[p->work[3]].y);
        p->work[3]++;
      }
      p->work[2]--;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) p->mode[1] = 5, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void nop_08042890(Wormer* p);
static void Wormer_CheckFlameHit(Wormer* p);

static const WormerFunc sWormerUpdates1[11] = {
    nop_08042890,
    nop_08042890,
    nop_08042890,
    Wormer_CheckFlameHit,
    Wormer_CheckFlameHit,
    Wormer_CheckFlameHit,
    Wormer_CheckFlameHit,
    nop_08042890,
    nop_08042890,
    Wormer_CheckFlameHit,
    Wormer_CheckFlameHit,
};

static void Wormer_WaitUnderground(Wormer* p);
static void Wormer_WaitForScript(Wormer* p);
static void Wormer_Emerge(Wormer* p);
static void Wormer_Neutral(Wormer* p);
static void Wormer_SpitRockDrones(Wormer* p);
static void Wormer_CloseMouth(Wormer* p);
static void Wormer_SpitNerpleShells(Wormer* p);
static void Wormer_Sink(Wormer* p);
static void Wormer_Flinch(Wormer* p);
void Wormer_Snowfall(Wormer* p);
static void Wormer_SpitSnowBalls(Wormer* p);

static const WormerFunc sWormerUpdates2[11] = {
    Wormer_WaitUnderground,
    Wormer_WaitForScript,
    Wormer_Emerge,
    Wormer_Neutral,
    Wormer_SpitRockDrones,
    Wormer_CloseMouth,
    Wormer_SpitNerpleShells,
    Wormer_Sink,
    Wormer_Flinch,
    Wormer_Snowfall,
    Wormer_SpitSnowBalls,
};

static const HitboxDef sWormerHitboxDefs[15] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-27), PIXEL(27), PIXEL(88)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-64), PIXEL(40), PIXEL(19)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-28), PIXEL(27), PIXEL(58)},
           },
    [4] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-6), PIXEL(-53), PIXEL(40), PIXEL(19)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-2), PIXEL(-19), PIXEL(27), PIXEL(46)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-22), PIXEL(-52), PIXEL(19), PIXEL(35)},
           },
    [7] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-22), PIXEL(-52), PIXEL(19), PIXEL(35)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-27), PIXEL(27), PIXEL(88)},
           },
    [9] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x08,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-64), PIXEL(40), PIXEL(19)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-28), PIXEL(27), PIXEL(58)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x08,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-6), PIXEL(-53), PIXEL(40), PIXEL(19)},
           },
    [12] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-2), PIXEL(-19), PIXEL(27), PIXEL(46)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-22), PIXEL(-52), PIXEL(19), PIXEL(35)},
           },
    [14] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x08,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-22), PIXEL(-52), PIXEL(19), PIXEL(35)},
           },
};  // 0x083620F8

static const u8 sWormerInitModes[4] = {1, 1, 0, 0};

static const Coords32 sWormerElementCoord = {-0xA00, -0x2000};

static const u8 sWormerEmergeHitboxes[10] = {1, 1, 1, 1, 3, 3, 5, 5, 5, 5};

static const Coords32 sWormerNerpleShellSpeeds[3] = {
    {-0x180, -0x400},
    {-0x280, -0x480},
    {-0x380, -0x500},
};

static const u8 sWormerSinkHitboxes[10] = {5, 5, 5, 5, 3, 3, 1, 1, 1, 1};

static const Coords16 ALIGNED(2) sWormerSnowBallSpeeds[4] = {
    {0x080, -0x200},
    {0x140, -0x280},
    {0x200, -0x300},
    {0x2C0, -0x380},
};
