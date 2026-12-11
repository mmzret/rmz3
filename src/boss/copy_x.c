#include "boss/copy_x.h"

#include <string.h>

#include "boss.h"
#include "camera.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "palette_animation.h"
#include "player.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/circle_window.h"
#include "vm.h"
#include "world.h"

typedef void (*BossCopyXFunc)(BossCopyX*);

// BossCopyX.element
enum {
  COPYX_NORMAL = 0,
  COPYX_FIRE = 1,
  COPYX_ELEC = 2,
  COPYX_ICE = 3,
};

// x から ofs を引いた値, 部屋の左壁からの距離を出すのに使う
// 文式で包んでいるので, 外側の式と組み替えられずに x - ofs が先に計算される
// 例: p->leftWallX - OFFSET_X(p->pos.x, PIXEL(168))
//   マクロ無し: (左壁 + 168px) - x      マクロ有り (原典と同じ): 左壁 - (x - 168px)
// 原典にあったと思われるマクロの推測, 名前と形は不明
#define OFFSET_X(x, ofs)  \
  ({                      \
    s32 _x = (x) - (ofs); \
    _x;                   \
  })

Entity* CreateCopyXGlow(Boss* e, u8 kind, u8 r2);
void CreateCopyXNormalShot(Entity*, u8, u8);
void CreateCopyXCharge(Entity*, u8, u8);
void CreateCopyXTackle(Entity*, u8, u8);
void CreateCopyXFireShot(Entity*, u8, u8);
void CreateCopyXElecIceShot(Entity*, u8, u8);
void CreateCopyXLaserPtcl(Entity*, u8, u8);
void CreateCopyXReflectLaser(Entity*, u8, u8);
VFX* CreateCopyXAura(Entity*);

// コピーXのショット, 属性ごと (ノーマル, ファイア, エレキ, アイス)
static u8 sCopyXShotCounts[4] = {3, 1, 1, 1};
static u8 sCopyXShotAimFrames[4] = {4, 1, 1, 1};

static void CopyX_KeepInsideRoom(BossCopyX* p);
static void CopyX_ChooseShot(BossCopyX* p);
static void CopyX_ChooseNextElement(BossCopyX* p);

static void CopyX_Init(BossCopyX* p);
static void CopyX_Update(BossCopyX* p);
static void CopyX_Die(BossCopyX* p);

const BossRoutine gCopyXRoutine = {
    [ENTITY_INIT] = (void*)CopyX_Init,
    [ENTITY_UPDATE] = (void*)CopyX_Update,
    [ENTITY_DIE] = (void*)CopyX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void Unused_CreateCopyX(Coords32* c) {
  BossCopyX* p = AllocEntityLast(gBossHeaderPtr);
  if (p != NULL) {
    INIT_BOSS_ROUTINE(p, BOSS_COPY_X);
    p->pos.x = c->x, p->pos.y = c->y;
    p->work[0] = 0, p->work[1] = 0;
  }
}

static const HitboxDef sCopyXHitboxDefs[];
static void CopyX_OnHit(HitboxBody*, Coords32*, Coords32*);

static void CopyX_Init(BossCopyX* p) {
  LOAD_OBJECT_GRAPHIC(OM094_COPYX_SLIDING_SPARK);
  LOAD_OBJECT_GRAPHIC(OM093_COPYX_NORMAL_SHOT);
  LOAD_OBJECT_GRAPHIC(OM091_COPYX_FIRE_SHOT);
  LOAD_OBJECT_GRAPHIC(OM092_COPYX_ELEC_ICE_SHOT);
  LOAD_OBJECT_GRAPHIC(OM095_COPYX_CHARGE);
  LOAD_OBJECT_GRAPHIC(OM096_COPYX_REFLECT_LASER);
  LOAD_OBJECT_GRAPHIC(OM097_COPYX_GLOW);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM179_COPY_X, 25));
  UpdateSpriteAnimation(p);
  SET_FACING_2(p, FALSE);
  ResetBossBody((void*)p, &sCopyXHitboxDefs[0], 64);
  HitboxBody_SetOnHit(CopyX_OnHit, &p->body);
  p->ceilingY = Collision_FindCeilingY(p->pos.x, p->pos.y);
  p->leftWallX = Collision_FindLeftWallX(p->pos.x, p->pos.y);
  p->pos.y = p->floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
  (p->prevCoord).x = p->pos.x, (p->prevCoord).y = p->pos.y;
  p->element = COPYX_NORMAL;
  p->charged = FALSE;
  p->unk_c7 = 0;
  p->unk_ca = 256;
  p->unk_cc = 0;
  p->shotRepeats = 0;
  p->modeChangeHp = 60;
  p->counterHp = 48;
  p->fireShotCount = 0;
  p->elementPool = 0xE;
  p->counterStrike = FALSE;
  p->unk_d0 = 16;
  p->unk_d2 = 512;
  p->link = NULL;
  p->exChargeHp = 24;
  CreateCopyXCharge((Entity*)p, 1, 0);
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 1;
  CopyX_Update(p);
}

static void CopyX_WaitForScript(BossCopyX* p);
static void CopyX_Appear(BossCopyX* p);
static void CopyX_ChooseNextMode(BossCopyX* p);
static void CopyX_NextMode(BossCopyX* p);
static void CopyX_Charge(BossCopyX* p);
static void CopyX_ModeChange(BossCopyX* p);
static void CopyX_HopBack(BossCopyX* p);
static void CopyX_Slide(BossCopyX* p);
static void CopyX_SlideEnd(BossCopyX* p);
static void CopyX_PrepareJump(BossCopyX* p);
static void CopyX_Jump(BossCopyX* p);
static void CopyX_Fall(BossCopyX* p);
static void CopyX_Land(BossCopyX* p);
static void CopyX_NovaStrikeCharge(BossCopyX* p);
static void CopyX_NovaStrikeWindup(BossCopyX* p);
static void CopyX_NovaStrike(BossCopyX* p);
static void CopyX_BackJump(BossCopyX* p);
static void CopyX_ShotStart(BossCopyX* p);
static void CopyX_ShotAim(BossCopyX* p);
static void CopyX_Shot(BossCopyX* p);
static void CopyX_ShotEnd(BossCopyX* p);
static void CopyX_JumpShotRise(BossCopyX* p);
static void CopyX_JumpShotStart(BossCopyX* p);
static void CopyX_JumpShotAim(BossCopyX* p);
static void CopyX_JumpShot(BossCopyX* p);
static void CopyX_JumpShotEnd(BossCopyX* p);
static void CopyX_ElecChargeShot(BossCopyX* p);
static void CopyX_ElecChargeShotEnd(BossCopyX* p);
static void CopyX_FireChargeShot(BossCopyX* p);
static void CopyX_FireChargeShotEnd(BossCopyX* p);
static void CopyX_IceChargeShotStart(BossCopyX* p);
static void CopyX_IceChargeShot(BossCopyX* p);
static void CopyX_IceChargeShotEnd(BossCopyX* p);
static void CopyX_KnockBackDamage(BossCopyX* p);
static void CopyX_Recover(BossCopyX* p);
static void CopyX_RagingEXCharge(BossCopyX* p);
static void CopyX_Counter(BossCopyX* p);
static void CopyX_ReflectLaser(BossCopyX* p);
static void CopyX_JumpReflectLaser(BossCopyX* p);

static void CopyX_Update(BossCopyX* p) {
  // clang-format off
  static const BossCopyXFunc sCopyXUpdates[39] = {
      [0] =  CopyX_WaitForScript,
      [1] =  CopyX_Appear,
      [2] =  CopyX_ChooseNextMode,
      [3] =  CopyX_NextMode,
      [4] =  CopyX_Charge,
      [5] =  CopyX_ModeChange,
      [6] =  CopyX_HopBack,
      [7] =  CopyX_Slide,
      [8] =  CopyX_SlideEnd,
      [9] =  CopyX_PrepareJump,
      [10] = CopyX_Jump,
      [11] = CopyX_Fall,
      [12] = CopyX_Land,
      [13] = CopyX_NovaStrikeCharge,
      [14] = CopyX_NovaStrikeWindup,
      [15] = CopyX_NovaStrike,
      [16] = CopyX_BackJump,
      [17] = CopyX_ShotStart,
      [18] = CopyX_ShotAim,
      [19] = CopyX_Shot,
      [20] = CopyX_ShotEnd,
      [21] = CopyX_JumpShotRise,
      [22] = CopyX_JumpShotStart,
      [23] = CopyX_JumpShotAim,
      [24] = CopyX_JumpShot,
      [25] = CopyX_JumpShotEnd,
      [26] = CopyX_ElecChargeShot,
      [27] = CopyX_ElecChargeShotEnd,
      [28] = CopyX_FireChargeShot,
      [29] = CopyX_FireChargeShotEnd,
      [30] = CopyX_IceChargeShotStart,
      [31] = CopyX_IceChargeShot,
      [32] = CopyX_IceChargeShotEnd,
      [33] = CopyX_KnockBackDamage,
      [34] = CopyX_Recover,
      [35] = CopyX_RagingEXCharge,
      [36] = CopyX_Counter,
      [37] = CopyX_ReflectLaser,
      [38] = CopyX_JumpReflectLaser,
  };
  // clang-format on

  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    StartPaletteAnimation(PANIM_92, 640);
    StepPaletteAnimation(PANIM_92);
    RemovePaletteAnimation(PANIM_92);
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    p->mode[2] = 1;
    EXIT_BODY(p);
    CopyX_Die(p);
    return;
  }

  CopyX_KeepInsideRoom(p);
  if (p->mode[1] != 33) {
    p->counterHp = (p->body).hp - 16;
    if (p->counterHp < 0) {
      p->counterHp = 0;
    }
  }

  // Check if Copy X is flinching
  if (((p->body).status & BODY_STATUS_WHITE) && (((p->body).hitAtkType != 0) || ((p->body).status & (BODY_STATUS_B14 | BODY_STATUS_HIT_BY_ENCHANTABLE)))) {
    if (!((p->mode[1] == 5) || (p->mode[1] == 6))) {
      if (p->mode[1] != 9) {
        if (p->mode[1] != 10) {
          if (p->mode[1] != 11) {
            p->mode[1] = 33;  // flinch(0x08056c14)
            p->mode[2] = 1;
            p->mode[3] = 33;
          }
        }
      }
    }
  }

  (sCopyXUpdates[p->mode[1]])(p);
  StartPaletteAnimation(PANIM_92 + p->element, 640);
  StepPaletteAnimation(PANIM_92 + p->element);
  RemovePaletteAnimation(PANIM_92 + p->element);
  UpdateSpriteAnimation(p);
}

static void CopyX_Death0(BossCopyX* p);
static void CopyX_Death1(BossCopyX* p);
static void CopyX_Death2(BossCopyX* p);
static void CopyX_Death3(BossCopyX* p);
static void CopyX_Death4(BossCopyX* p);

static void CopyX_Die(BossCopyX* p) {
  static const BossCopyXFunc sCopyXDeads[5] = {
      [0] = CopyX_Death0,
      [1] = CopyX_Death1,
      [2] = CopyX_Death2,
      [3] = CopyX_Death3,
      [4] = CopyX_Death4,
  };
  CopyX_KeepInsideRoom(p);
  (sCopyXDeads[p->mode[1]])(p);
}

static void CopyX_WaitForScript(BossCopyX* p) {
  if (p->actor->signals & BOSS_SIGNAL_INTRO) {
    p->mode[1] = 1, p->mode[2] = 1;
  }
}

static void CopyX_Appear(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 26));
    CreateCopyXGlow((Boss*)p, 0, 0);
    p->mode[2] = 0, p->mode[3] = 0;
    p->work[2] = 0;
  }
  if ((p->work[2] == 0) && (p->motion.cmdIdx == 6)) {
    PlaySound(SE_COPYX_MODE_CHANGE);
    p->work[2]++;
  }
  if (p->mode[3] == 0) {
    if (IsSpriteAnimEnd(p)) p->mode[3]++;
  } else if (!(gStageRun.vm.active & VM_ACTIVE)) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 0));
    p->mode[1] = 2, p->mode[2] = 1;
  }
}

// 体力, ゼロとの距離と高さの差, 乱数で次の行動を選ぶ
static void CopyX_ChooseNextMode(BossCopyX* p) {
  u32 r = RANDOM(gRng) & 0x1F;
  s32 zx = pZero2->pos.x;
  s32 x = p->pos.x;
  s32 dist;
  if (zx > x) {
    x += PIXEL(64);
  } else {
    x -= PIXEL(64);
  }
  dist = zx - x;
  UpdateSpriteAnimation(p);
  SET_FACING_2(p, pZero2->pos.x > p->pos.x);
  if ((Camera_GetDistance(CAM, &p->pos) == 0) && (p->exChargeHp > (p->body).hp)) {
    p->mode[1] = 35, p->mode[2] = 1;
    p->exChargeHp = 0;
    return;
  }
  if (p->modeChangeHp > (p->body).hp) {
    CopyX_ChooseNextElement(p);
    p->mode[2] = 1;
    p->modeChangeHp = (p->body).hp - 8;
    return;
  }
  if ((p->shotRepeats != 0) && !p->charged) {
    p->mode[1] = 17;
  } else if (Camera_GetDistance(CAM, &p->pos) != 0) {
    if (r < 16) {
      p->mode[1] = 9, p->mode[3] = 13;
      VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 128;
      VELOCITY(p)->y = -PIXEL(6);
    } else {
      p->mode[1] = 9, p->mode[3] = 11;
      VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 46;
      VELOCITY(p)->y = -PIXEL(5);
    }
  } else if (p->pos.y - pZero2->pos.y > PIXEL(72)) {
    // 体力で分けているが中身は同じ
    if ((p->body).hp < 32) {
      if (r < 2) {
        p->mode[1] = 9, p->mode[3] = 11;
        VELOCITY(p)->x = dist / 40;
        VELOCITY(p)->y = -PIXEL(5);
      } else if (r < 20) {
        CopyX_ChooseShot(p);
      } else if (r < 26) {
        p->mode[1] = 9, p->mode[3] = 13;
        VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 128;
        VELOCITY(p)->y = -PIXEL(6);
      } else {
        p->mode[1] = 6;
      }
    } else {
      if (r < 2) {
        p->mode[1] = 9, p->mode[3] = 11;
        VELOCITY(p)->x = dist / 40;
        VELOCITY(p)->y = -PIXEL(5);
      } else if (r < 20) {
        CopyX_ChooseShot(p);
      } else if (r < 26) {
        p->mode[1] = 9, p->mode[3] = 13;
        VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 128;
        VELOCITY(p)->y = -PIXEL(6);
      } else {
        p->mode[1] = 6;
      }
    }
  } else {
    s16 hp;
    if (((pZero2->pos.x - p->pos.x < 0) ? p->pos.x - pZero2->pos.x : pZero2->pos.x - p->pos.x) > PIXEL(100)) {
      hp = (p->body).hp;
      if (hp < 32) {
        if (r < 2) {
          p->mode[1] = 9, p->mode[3] = 11;
          VELOCITY(p)->x = dist / 40;
          VELOCITY(p)->y = -PIXEL(5);
        } else if (r < 20) {
          CopyX_ChooseShot(p);
        } else if (r < 26) {
          p->mode[1] = 9, p->mode[3] = 13;
          VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 64;
          VELOCITY(p)->y = -PIXEL(2);
        } else {
          p->mode[1] = 6;
        }
      } else if (hp < 48) {
        if (r == 0) {
          p->mode[1] = 3, p->mode[3] = 2;
          p->work[2] = 16;
        } else if (r < 3) {
          p->mode[1] = 9, p->mode[3] = 11;
          VELOCITY(p)->x = dist / 40;
          VELOCITY(p)->y = -PIXEL(5);
        } else if (r < 20) {
          CopyX_ChooseShot(p);
        } else if (r < 26) {
          p->mode[1] = 9, p->mode[3] = 13;
          VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 64;
          VELOCITY(p)->y = -PIXEL(2);
        } else {
          p->mode[1] = 6;
        }
      } else {
        if (r < 2) {
          p->mode[1] = 3, p->mode[3] = 2;
          p->work[2] = 16;
        } else if (r < 6) {
          p->mode[1] = 9, p->mode[3] = 11;
          VELOCITY(p)->x = dist / 40;
          VELOCITY(p)->y = -PIXEL(5);
        } else if (r < 20) {
          CopyX_ChooseShot(p);
        } else if (r < 26) {
          p->mode[1] = 9, p->mode[3] = 13;
          VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 64;
          VELOCITY(p)->y = -PIXEL(2);
        } else {
          p->mode[1] = 6;
        }
      }
    } else {
      hp = (p->body).hp;
      if (hp < 32) {
        if (r < 2) {
          p->mode[1] = 9, p->mode[3] = 11;
          VELOCITY(p)->x = dist / 40;
          VELOCITY(p)->y = -PIXEL(5);
        } else if (r < 20) {
          CopyX_ChooseShot(p);
        } else if (r < 26) {
          p->mode[1] = 9, p->mode[3] = 13;
          VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 64;
          VELOCITY(p)->y = -PIXEL(2);
        } else {
          p->mode[1] = 6;
        }
      } else if (hp < 48) {
        if (r == 0) {
          p->mode[1] = 3, p->mode[3] = 2;
          p->work[2] = 16;
        } else if (r < 3) {
          p->mode[1] = 9, p->mode[3] = 11;
          VELOCITY(p)->x = dist / 40;
          VELOCITY(p)->y = -PIXEL(5);
        } else if (r < 20) {
          CopyX_ChooseShot(p);
        } else if (r < 26) {
          p->mode[1] = 9, p->mode[3] = 13;
          VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 64;
          VELOCITY(p)->y = -PIXEL(2);
        } else {
          p->mode[1] = 6;
        }
      } else {
        if (r < 2) {
          p->mode[1] = 3, p->mode[3] = 2;
          p->work[2] = 16;
        } else if (r < 4) {
          p->mode[1] = 9, p->mode[3] = 11;
          VELOCITY(p)->x = dist / 40;
          VELOCITY(p)->y = -PIXEL(5);
        } else if (r < 17) {
          CopyX_ChooseShot(p);
        } else if (r < 26) {
          p->mode[1] = 9, p->mode[3] = 13;
          VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 64;
          VELOCITY(p)->y = -PIXEL(2);
        } else {
          p->mode[1] = 6;
        }
      }
    }
  }
  p->mode[2] = 1;
}

static void CopyX_NextMode(BossCopyX* p) {
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = p->mode[3];
    p->mode[2] = 1;
  }
}

// チャージを済ませる, 体力が減っているほど次の行動までの間が長い
static void CopyX_Charge(BossCopyX* p) {
  UpdateSpriteAnimation(p);
  p->charged = TRUE;
  p->mode[1] = 3, p->mode[2] = 1, p->mode[3] = 2;
  {
    s16 hp = (p->body).hp;
    if (hp < 32) {
      p->work[2] = 8;
    } else if (hp < 48) {
      p->work[2] = 4;
    } else {
      p->work[2] = 2;
    }
  }
}

// オーラをまとって属性を切り替える, 体力が減っているほど次の行動までの間が長い
static void CopyX_ModeChange(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 0));
    p->mode[2] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    p->work[2] = 32;
    p->link = (Entity*)CreateCopyXAura((Entity*)p);
    Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[4]);
    PlaySound(SE_COPYX_MODE_CHANGE);
  }
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->link->work[1] = 1;
    p->link = NULL;
    p->element = p->mode[3];
    p->mode[1] = 3, p->mode[2] = 1, p->mode[3] = 2;
    {
      s16 hp = (p->body).hp;
      if (hp < 32) {
        p->work[2] = 8;
      } else if (hp < 48) {
        p->work[2] = 4;
      } else {
        p->work[2] = 2;
      }
    }
    Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[0]);
  }
}

// スライディングの前にゼロから離れるように小さく跳ぶ
static void CopyX_HopBack(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 6));
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    p->mode[2] = 0;
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = -PIXEL(0.75);
    } else {
      VELOCITY(p)->x = PIXEL(0.75);
    }
    VELOCITY(p)->y = -PIXEL(4);
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_FindFloorY(p->pos.x, p->pos.y) < p->pos.y) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 7, p->mode[2] = 1;
  }
}

// ゼロに向かってスライディングし, 減速しても一定の速さは保つ
static void CopyX_Slide(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 15));
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    p->mode[2] = 0;
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(4);
      p->accelX = -16;
    } else {
      VELOCITY(p)->x = -PIXEL(4);
      p->accelX = 16;
    }
    p->work[2] = 40;
    CreateCopyXTackle((Entity*)p, 0, 0);
    Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[8]);
    PlaySound(SE_COPYX_SLIDING);
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  VELOCITY(p)->x += p->accelX;
  if (abs(VELOCITY(p)->x) < PIXEL(2.75)) {
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(2.75);
    } else {
      VELOCITY(p)->x = -PIXEL(2.75);
    }
  }
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 8, p->mode[2] = 1;
  }
}

// スライディングの勢いを残したまま起き上がる
static void CopyX_SlideEnd(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 16));
    p->mode[2] = 0;
    p->accelX = VELOCITY(p)->x >> 3;
  }
  VELOCITY(p)->x += p->accelX;
  p->pos.x += VELOCITY(p)->x;
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 3, p->mode[2] = 1, p->mode[3] = 2;
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 0));
    p->work[2] = 8;
    Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[0]);
  }
  UpdateSpriteAnimation(p);
}

static void CopyX_PrepareJump(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 5));
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 10, p->mode[2] = 1;
  }
}

// 跳び上がり, 頂点で予約しておいた行動に移る
static void CopyX_Jump(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 6));
    p->mode[2] = 0;
    Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[0]);
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (VELOCITY(p)->y > 0) {
    p->mode[1] = p->mode[3], p->mode[2] = 1;
  }
}

static void CopyX_Fall(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 8));
    p->mode[2] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[0]);
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_FindFloorY(p->pos.x, p->pos.y) < p->pos.y) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 12, p->mode[2] = 1;
  }
}

// 着地の構えを取って少し待ち, 行動選択に戻る
static void CopyX_Land(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 5));
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  p->mode[1] = 3, p->mode[2] = 1, p->mode[3] = 2;
  p->work[2] = 6;
}

// ゼロの方を向き, 空中でゆっくり昇りながら力を溜める
static void CopyX_NovaStrikeCharge(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 7));
    p->mode[2] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    VELOCITY(p)->y = -PIXEL(1);
    p->work[2] = 12;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 14, p->mode[2] = 1;
  }
}

// 空中で構えてからノヴァストライクに移る
static void CopyX_NovaStrikeWindup(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 9));
    p->mode[2] = 0;
    VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += 16;
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 15, p->mode[2] = 1;
  }
}

// 光をまとって突進する, 空中ならゼロの高さに寄せながら追い越すまで飛ぶ
static void CopyX_NovaStrike(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 10));
    p->mode[2] = 0;
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(3.5);
      p->accelX = -8;
    } else {
      VELOCITY(p)->x = -PIXEL(3.5);
      p->accelX = 8;
    }
    VELOCITY(p)->y = 0;
    p->work[2] = 0;
    if (p->counterStrike) {
      Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[6]);
      PlaySound(SE_COPYX_YA);
    } else {
      Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[2]);
      PlaySound(SE_COPYX_YA);
    }
    CreateCopyXTackle((Entity*)p, 1, 0);
    p->counterStrike = FALSE;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->work[2]++;
  if (p->pos.y < p->ceilingY + PIXEL(240)) {
    p->work[2]++;
    if (p->pos.y > pZero2->pos.y) {
      p->pos.y -= PIXEL(2);
    }
    if ((p->pos.x < p->leftWallX + PIXEL(16)) || (p->pos.x > p->leftWallX + PIXEL(320))) {
      p->mode[1] = 11, p->mode[2] = 1;
    }
    if ((!(p->flags & X_FLIP) != (pZero2->pos.x < p->pos.x)) && (((pZero2->pos.x - p->pos.x < 0) ? p->pos.x - pZero2->pos.x : pZero2->pos.x - p->pos.x) > PIXEL(64)) && (p->work[2] > 40)) {
      if (!p->charged) {
        p->mode[1] = 10, p->mode[3] = 21;
        VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;
        p->mode[2] = 1;
      } else {
        p->mode[1] = 11, p->mode[2] = 1;
      }
    }
  } else {
    VELOCITY(p)->x += p->accelX;
    if (abs(VELOCITY(p)->x) < PIXEL(4)) {
      if (p->flags & X_FLIP) {
        VELOCITY(p)->x = PIXEL(4);
      } else {
        VELOCITY(p)->x = -PIXEL(4);
      }
    }
    if (p->work[2] > 40) {
      p->mode[1] = 11, p->mode[2] = 1;
    }
  }
}

// ゼロから離れるように後ろへ跳ぶ
static void CopyX_BackJump(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 16));
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    p->mode[2] = 0;
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = -PIXEL(3);
    } else {
      VELOCITY(p)->x = PIXEL(3);
    }
    VELOCITY(p)->y = -PIXEL(3);
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_FindFloorY(p->pos.x, p->pos.y) < p->pos.y) {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    p->mode[1] = 12, p->mode[2] = 1;
  }
}

// ショットの構えに入る, ランクA以上ならチャージ済みのノーマルショットはリフレクトレーザーになる
static void CopyX_ShotStart(BossCopyX* p) {
  u8 counts[4];
  memcpy(counts, sCopyXShotCounts, 4);
  if (p->mode[2] != 0) {
    if ((p->element == COPYX_NORMAL) && (gScore.total->rank > RANK_B) && p->charged) {
      p->mode[1] = 37;
      CopyX_ReflectLaser(p);
      return;
    }
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 1));
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 18, p->mode[2] = 1;
    if (p->charged) {
      p->work[3] = 1;
    } else {
      p->work[3] = counts[p->element];
    }
  }
}

// ショットを撃つ前に構えて, 属性ごとの時間だけ待つ
static void CopyX_ShotAim(BossCopyX* p) {
  u8 frames[4];
  memcpy(frames, sCopyXShotAimFrames, 4);
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 2));
    p->mode[2] = 0;
    if (p->charged) {
      p->work[2] = 4;
    } else {
      p->work[2] = frames[p->element];
    }
  }
  UpdateSpriteAnimation(p);
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 19, p->mode[2] = 1;
  }
}

// 属性に応じたショットを1発撃ち, 残りがあれば構えに戻る
static void CopyX_Shot(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 3));
    p->mode[2] = 0;
    if (p->charged) {
      CreateCopyXNormalShot((Entity*)p, 1, 0);
      p->charged = FALSE;
      PlaySound(SE_COPYX_YA);
      p->unk_c7 = 1;
    } else {
      switch (p->element) {
        case COPYX_NORMAL:
          CreateCopyXNormalShot((Entity*)p, 0, 0);
          PlaySound(SE_COPYX_YA);
          break;
        case COPYX_FIRE:
          CreateCopyXFireShot((Entity*)p, 0, 6);
          break;
        case COPYX_ELEC:
          CreateCopyXElecIceShot((Entity*)p, 0, 0);
          PlaySound(SE_COPYX_ELECSHOT);
          break;
        case COPYX_ICE:
          CreateCopyXElecIceShot((Entity*)p, 3, 0);
          PlaySound(SE_COPYX_YA);
          break;
      }
      p->unk_c7 = 0;
    }
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    if (--p->work[3] == 0) {
      p->mode[1] = 20;
    } else {
      p->mode[1] = 18;
    }
    p->mode[2] = 1;
  }
}

// 撃ち終わりの構えを解き, ファイアとエレキなら続けて撃つ回数をランダムに決める
static void CopyX_ShotEnd(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 4));
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    if (p->shotRepeats != 0) {
      p->shotRepeats--;
    } else if (p->unk_c7 == 0) {
      if (p->element == COPYX_FIRE) {
        p->shotRepeats = RANDOM(gRng) & 1;
      } else if (p->element == COPYX_ELEC) {
        p->shotRepeats = RANDOM(gRng) % 3;
      }
    }
    p->mode[1] = 3, p->mode[2] = 1, p->mode[3] = 2;
    p->work[2] = 4;
  }
}

// ジャンプの頂点から少し昇ってショットに移る, ランクA以上ならチャージ済みのノーマルショットはリフレクトレーザーになる
static void CopyX_JumpShotRise(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 7));
    p->mode[2] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    VELOCITY(p)->y = -PIXEL(1);
    p->work[2] = (RANDOM(gRng) & 3) + 6;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  if (--p->work[2] == 0xFF) {
    if ((p->element == COPYX_NORMAL) && (gScore.total->rank > RANK_B) && p->charged) {
      p->mode[1] = 38;
    } else {
      p->mode[1] = 22;
    }
    p->mode[2] = 1;
  }
}

static void CopyX_JumpShotStart(BossCopyX* p) {
  u8 counts[4];
  memcpy(counts, sCopyXShotCounts, 4);
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 21));
    p->mode[2] = 0;
    VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += 16;
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 23, p->mode[2] = 1;
    if (p->charged) {
      p->work[3] = 1;
    } else {
      p->work[3] = counts[p->element];
    }
  }
}

static void CopyX_JumpShotAim(BossCopyX* p) {
  u8 frames[4];
  memcpy(frames, sCopyXShotAimFrames, 4);
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 22));
    p->mode[2] = 0;
    if (p->charged) {
      p->work[2] = 4;
    } else {
      p->work[2] = frames[p->element];
    }
  }
  UpdateSpriteAnimation(p);
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 24, p->mode[2] = 1;
  }
}

// 空中で属性に応じたショットを撃ち, 反動で後ろへ流される
static void CopyX_JumpShot(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 23));
    p->mode[2] = 0;
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = -PIXEL(2);
    } else {
      VELOCITY(p)->x = PIXEL(2);
    }
    VELOCITY(p)->y = -PIXEL(2);
    if (p->charged) {
      CreateCopyXNormalShot((Entity*)p, 3, 0);
      p->charged = FALSE;
      p->work[2] = 12;
      p->unk_c7 = 0;
      PlaySound(SE_COPYX_YA);
    } else {
      switch (p->element) {
        case COPYX_NORMAL:
          CreateCopyXNormalShot((Entity*)p, 2, 0);
          PlaySound(SE_COPYX_YA);
          p->work[2] = 6;
          p->unk_c7 = 0;
          break;
        case COPYX_FIRE:
          CreateCopyXFireShot((Entity*)p, 1, 6);
          p->work[2] = 12;
          p->unk_c7 = 6;
          break;
        case COPYX_ELEC:
          CreateCopyXElecIceShot((Entity*)p, 1, 0);
          PlaySound(SE_COPYX_ELECSHOT);
          p->work[2] = 6;
          p->unk_c7 = 0;
          break;
        case COPYX_ICE:
          CreateCopyXElecIceShot((Entity*)p, 4, 0);
          PlaySound(SE_COPYX_YA);
          p->work[2] = 6;
          p->unk_c7 = 0;
          break;
      }
    }
  }
  UpdateSpriteAnimation(p);
  if (p->unk_c7 != 0) {
    p->unk_c7--;
  } else {
    p->pos.x += VELOCITY(p)->x;
    p->pos.y += VELOCITY(p)->y;
    VELOCITY(p)->y += PIXEL(0.25);
    if (--p->work[2] == 0xFF) {
      if (--p->work[3] == 0) {
        p->mode[1] = 25;
      } else {
        p->mode[1] = 23;
      }
      p->mode[2] = 1;
    }
  }
}

static void CopyX_JumpShotEnd(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 24));
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 11, p->mode[2] = 1;
  }
}

// 地面を這う電撃を3回に分けて左右に3発ずつ放つ
static void CopyX_ElecChargeShot(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 11));
    p->mode[2] = 0;
    p->work[2] = 0;
  }
  UpdateSpriteAnimation(p);
  switch (p->work[2]) {
    case 44:
    case 112:
    case 180: {
      PlaySound(SE_ELECTRIC);
      FALLTHROUGH;
    }
    case 53:
    case 62:
    case 121:
    case 130:
    case 189:
    case 198: {
      CreateCopyXElecIceShot((Entity*)p, 2, 0);
      CreateCopyXElecIceShot((Entity*)p, 2, 1);
      break;
    }
  }
  if (++p->work[2] == 217) {
    p->mode[1] = 27, p->mode[2] = 1;
    p->charged = FALSE;
  }
}

static void CopyX_ElecChargeShotEnd(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 12));
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 3, p->mode[2] = 1, p->mode[3] = 2;
    p->work[2] = 4;
  }
}

// バスターを上に向けて火の玉を8つ打ち上げる
static void CopyX_FireChargeShot(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 13));
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 3, p->mode[2] = 1, p->mode[3] = 29;
    CreateCopyXFireShot((Entity*)p, 4, 0);
    CreateCopyXFireShot((Entity*)p, 4, 1);
    CreateCopyXFireShot((Entity*)p, 4, 2);
    CreateCopyXFireShot((Entity*)p, 4, 3);
    CreateCopyXFireShot((Entity*)p, 4, 4);
    CreateCopyXFireShot((Entity*)p, 4, 5);
    CreateCopyXFireShot((Entity*)p, 4, 6);
    CreateCopyXFireShot((Entity*)p, 4, 7);
    p->charged = FALSE;
    p->work[2] = 40;
    PlaySound(SE_COPYX_YA);
  }
}

static void CopyX_FireChargeShotEnd(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 14));
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 3, p->mode[2] = 1, p->mode[3] = 2;
    p->work[2] = 4;
  }
}

static void CopyX_IceChargeShotStart(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 1));
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    p->mode[2] = 0, p->mode[3] = 0;
  }
  if (p->mode[3] != 0) {
    if (IsSpriteAnimEnd(p)) {
      SetSpriteAnimation(p, MOTION(CM179_COPY_X, 2));
    }
  } else if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 31, p->mode[2] = 1;
  }
  UpdateSpriteAnimation(p);
}

// 8フレームごとに氷の渦を撃ち出す
static void CopyX_IceChargeShot(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 3));
    p->mode[2] = 0;
    p->work[2] = 64;
    PlaySound(SE_COPYX_YA);
  }
  UpdateSpriteAnimation(p);
  if ((p->work[2] & 7) == 0) {
    CreateCopyXCharge((Entity*)p, 0, 0);
  }
  if (--p->work[2] == 0xFF) {
    p->mode[1] = 32, p->mode[2] = 1;
    p->charged = FALSE;
  }
}

static void CopyX_IceChargeShotEnd(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 3));
    p->mode[2] = 0;
    p->work[2] = 64;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 3, p->mode[2] = 1, p->mode[3] = 2;
    p->work[2] = 4;
  }
}

// ひるんで後ろへ跳ね, ひるみ中に削られすぎたら反撃に移る
static void CopyX_KnockBackDamage(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 17));
    p->mode[2] = 0, p->mode[3] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = -PIXEL(2);
    } else {
      VELOCITY(p)->x = PIXEL(2);
    }
    VELOCITY(p)->y = -PIXEL(2);
    p->charged = FALSE;
    p->work[2] = 8;
    PlaySound(SE_COPYX_STUN);
    Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[0]);
    if (p->link != NULL) {
      p->link->work[1] = 1;
      p->link = NULL;
    }
  }
  UpdateSpriteAnimation(p);
  if (p->counterHp > (p->body).hp) {
    p->mode[1] = 36, p->mode[2] = 1;
  } else {
    p->pos.x += VELOCITY(p)->x;
    p->pos.y += VELOCITY(p)->y;
    VELOCITY(p)->y += PIXEL(0.25);
    if (p->mode[3] == 0) {
      if (--p->work[2] == 0xFF) {
        SetSpriteAnimation(p, MOTION(CM179_COPY_X, 8));
        UpdateSpriteAnimation(p);
        p->mode[3]++;
      }
    } else if (Collision_FindFloorY(p->pos.x, p->pos.y) < p->pos.y) {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->mode[1] = 34, p->mode[2] = 1;
    }
  }
}

// ひるみから立ち直って次の行動を決める, 部屋の中央から遠ければ中央へ跳ぶ
static void CopyX_Recover(BossCopyX* p) {
  s32 toCenter = p->leftWallX - OFFSET_X(p->pos.x, PIXEL(168));
  u32 r = RANDOM(gRng) & 0xF;
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 5));
    p->mode[2] = 0;
  }
  UpdateSpriteAnimation(p);
  if (p->exChargeHp > (p->body).hp) {
    p->mode[1] = 35, p->mode[2] = 1;
    p->exChargeHp = 0;
    return;
  }
  if (((p->leftWallX - OFFSET_X(p->pos.x, PIXEL(168)) >= 0) ? p->leftWallX - OFFSET_X(p->pos.x, PIXEL(168)) : OFFSET_X(p->pos.x, PIXEL(168)) - p->leftWallX) > PIXEL(200)) {
    if (RANDOM(gRng) & 1) {
      p->mode[1] = 6;
    } else {
      p->mode[1] = 9, p->mode[3] = 11;
      VELOCITY(p)->x = toCenter / 40;
      VELOCITY(p)->y = -PIXEL(5);
    }
  } else if (r < 5) {
    p->mode[1] = 6;
  } else if (r < 10) {
    CopyX_ChooseShot(p);
  } else if (((p->leftWallX - OFFSET_X(p->pos.x, PIXEL(168)) >= 0) ? p->leftWallX - OFFSET_X(p->pos.x, PIXEL(168)) : OFFSET_X(p->pos.x, PIXEL(168)) - p->leftWallX) > PIXEL(160)) {
    p->mode[1] = 9, p->mode[3] = 11;
    VELOCITY(p)->x = toCenter / 40;
    VELOCITY(p)->y = -PIXEL(5);
  } else {
    p->mode[1] = 16;
  }
  p->mode[2] = 1;
}

// 「もう許さん!」と叫んで光をまとい, 体力を少しずつ回復する
static void CopyX_RagingEXCharge(BossCopyX* p) {
  if (p->mode[2] != 0) {
    GotoSpriteAnimation(p, MOTION(CM179_COPY_X, 26), 10, 0);
    p->mode[2] = 0, p->mode[3] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    p->work[2] = 12;
    PlaySound(SE_COPYX_RECOVER_VOICE);
  }
  UpdateSpriteAnimation(p);
  if (p->mode[3] == 0) {
    if (--p->work[2] == 0xFF) {
      Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[4]);
      p->link = (Entity*)CreateCopyXAura((Entity*)p);
      p->work[2] = 32;
      p->mode[3]++;
    }
  } else if (p->mode[3] == 1) {
    if (--p->work[2] == 0xFF) {
      p->link->work[1] = 1;
      p->link = NULL;
      p->work[2] = 0;
      CreateCopyXCharge((Entity*)p, 2, 0);
      p->mode[3]++;
    }
  } else {
    if ((p->work[2] & 3) == 0) {
      (p->body).hp++;
      p->modeChangeHp++;
      PlaySound(SE_COPYX_RECOVER);
    }
    if ((p->work[2] == 127) || (gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
      p->mode[1] = 3, p->mode[2] = 1, p->mode[3] = 2;
      Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[0]);
      p->work[2] = 4;
    } else {
      p->work[2]++;
    }
  }
}

// オーラをまとって身構え, 弾かれないノヴァストライクで反撃する
static void CopyX_Counter(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 20));
    UpdateSpriteAnimation(p);
    p->mode[2] = 0, p->mode[3] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    Hitbox_SetDefs(&p->body, &sCopyXHitboxDefs[4]);
    p->link = (Entity*)CreateCopyXAura((Entity*)p);
    p->work[2] = 32;
    PlaySound(SE_COPYX_MODE_CHANGE);
  }
  if (--p->work[2] == 0xFF) {
    p->link->work[1] = 1;
    p->link = NULL;
    p->mode[1] = 15, p->mode[2] = 1;
    p->counterStrike = TRUE;
  }
}

// 反射するレーザーを撃つ (EX技)
static void CopyX_ReflectLaser(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 27));
    p->mode[2] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    CreateCopyXGlow((Boss*)p, 1, 0);
    CreateCopyXReflectLaser((Entity*)p, 0, 0);
    p->charged = FALSE;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    p->mode[1] = 20, p->mode[2] = 1;
  }
}

// 空中で反射するレーザーを撃ち, 後ろに跳ね返る
static void CopyX_JumpReflectLaser(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 28));
    p->mode[2] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    CreateCopyXGlow((Boss*)p, 2, 0);
    CreateCopyXReflectLaser((Entity*)p, 1, 0);
    p->charged = FALSE;
  }
  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) {
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = -PIXEL(2);
    } else {
      VELOCITY(p)->x = PIXEL(2);
    }
    VELOCITY(p)->y = -PIXEL(2);
    p->mode[1] = 25, p->mode[2] = 1;
  }
}

// 倒されてのけぞり, 着地してから部屋の右寄りへ跳んでひざをつき, イベントの合図を待つ
static void CopyX_Death0(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 17));
    p->mode[2] = 0, p->mode[3] = 0;
    SET_FACING_2(p, pZero2->pos.x > p->pos.x);
    if (p->flags & X_FLIP) {
      VELOCITY(p)->x = -PIXEL(2);
    } else {
      VELOCITY(p)->x = PIXEL(2);
    }
    VELOCITY(p)->y = -PIXEL(2);
    p->work[2] = 8;
    if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
      gStageRun.missionStatus &= ~MISSION_STAY;
      gStageRun.missionStatus |= MISSION_SUCCESS;
    }
  }
  switch (p->mode[3]) {
    case 0:
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (--p->work[2] == 0xFF) {
        SetSpriteAnimation(p, MOTION(CM179_COPY_X, 8));
        p->mode[3]++;
      }
      break;
    case 1:
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (p->floorY < p->pos.y) {
        p->pos.y = p->floorY;
        SetSpriteAnimation(p, MOTION(CM179_COPY_X, 5));
        p->mode[3]++;
      }
      break;
    case 2:
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM179_COPY_X, 6));
        VELOCITY(p)->x = (p->leftWallX - OFFSET_X(p->pos.x, PIXEL(240))) / 40;
        VELOCITY(p)->y = -PIXEL(5);
        p->mode[3]++;
      }
      break;
    case 3:
      if (VELOCITY(p)->y > 0) {
        SET_FACING_2(p, FALSE);
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (p->floorY < p->pos.y) {
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
        SetSpriteAnimation(p, MOTION(CM179_COPY_X, 19));
        p->mode[3]++;
      }
      break;
    case 4:
      if ((p->actor->signals & BOSS_SIGNAL_DEATH) && IsSpriteAnimEnd(p)) {
        p->mode[3]++;
      }
      break;
    case 5:
      p->mode[1] = 1, p->mode[2] = 1;
      break;
  }
  UpdateSpriteAnimation(p);
}

// 倒されたあと部屋の中央へ跳び, 身を丸めてから立ち上がる
static void CopyX_Death1(BossCopyX* p) {
  if (p->mode[2] != 0) {
    SetSpriteAnimation(p, MOTION(CM179_COPY_X, 6));
    p->mode[2] = 0, p->mode[3] = 0;
    VELOCITY(p)->x = (p->leftWallX - OFFSET_X(p->pos.x, PIXEL(168))) / 20;
    VELOCITY(p)->y = -PIXEL(5);
    p->work[2] = 20;
  }
  SET_FACING_2(p, FALSE);
  switch (p->mode[3]) {
    case 0:
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (--p->work[2] == 0xFF) {
        SetSpriteAnimation(p, MOTION(CM179_COPY_X, 20));
        p->mode[3]++;
        p->work[2] = 20;
      }
      UpdateSpriteAnimation(p);
      break;
    case 1:
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0xFF) {
        p->mode[3]++;
        p->work[2] = 48;
      }
      break;
    case 2:
      if (--p->work[2] == 0xFF) {
        p->mode[3]++;
      }
      break;
    case 3:
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 2, p->mode[2] = 1;
      }
      break;
  }
}

// 変身しようとして全身を白く光らせる
static void CopyX_Death2(BossCopyX* p) {
  if (p->mode[2] != 0) {
    p->mode[2] = 0;
    PlaySound(SE_UNK_11a);
    StartPaletteAnimation(PANIM_98, 640);
    p->work[2] = 36;
  }
  UpdateSpriteAnimation(p);
  StepPaletteAnimation(PANIM_98);
  SET_FACING_2(p, FALSE);
  if (--p->work[2] == 0xFF) {
    RemovePaletteAnimation(PANIM_98);
    p->mode[1] = 3, p->mode[2] = 1;
  }
}

// イベントの合図で体内の爆弾が作動し, 光の粒を散らしながら点滅する
static void CopyX_Death3(BossCopyX* p) {
  if (p->actor->signals & (1 << 1)) {
    if (p->mode[2] != 0) {
      p->mode[2] = 0;
      StartPaletteAnimation(PANIM_99, 640);
      PlaySound(SE_COPYX_EXPLODE);
      p->work[2] = 0xFF;
      p->work[3] = 0;
    }
    UpdateSpriteAnimation(p);
    StepPaletteAnimation(PANIM_99);
    if ((p->work[2] & 7) == 3) {
      CreateCopyXLaserPtcl((Entity*)p, 2, p->work[3]);
      p->work[3] += 12;
    } else if ((p->work[2] & 7) == 7) {
      CreateCopyXLaserPtcl((Entity*)p, 2, RANDOM(gRng));
    }
    if (p->actor->signals & (1 << 2)) {
      RemovePaletteAnimation(PANIM_99);
      p->mode[1] = 4, p->mode[2] = 0;
    }
  }
}

// 白い円を広げて画面を塗りつぶす
static void CopyX_Death4(BossCopyX* p) {
  if (p->mode[2] == 0) {
    Coords32 c;
    c.x = p->pos.x;
    c.y = p->pos.y - PIXEL(16);
    p->whiteout = (CircleWindow*)CreateCircleWindow(&c, CIRCLE_NORMAL, 0);
    if (p->whiteout == NULL) {
      return;
    }
    p->whiteout->u.circle.color[0] = 31;
    p->whiteout->u.circle.color[1] = 31;
    p->whiteout->u.circle.color[2] = 31;
    p->whiteout->u.circle.radius = 0;
    p->whiteout->u.circle.winin1 = 0x21;
    p->whiteout->u.circle.winout = 0x1E;
    StartPaletteAnimation(PANIM_100, 640);
    gStageRun.vm.active |= VM_FLAG1;
    p->work[2] = 0xFF;
    p->work[3] = 0;
    StopSound(SE_COPYX_EXPLODE);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  if (p->mode[2] < 2) {
    StepPaletteAnimation(PANIM_100);
    if (p->work[3] + 4 > 255) {
      p->work[3] = 255;
    } else {
      p->work[3] += 4;
    }
    if (p->work[2] & 1) {
      p->whiteout->u.circle.radius = p->work[3] << 8;
    } else {
      s32 r = (p->work[3] << 8) - PIXEL(15);
      if (r > 0) {
        p->whiteout->u.circle.radius = r;
      } else {
        p->whiteout->u.circle.radius = 0;
      }
    }
    if (--p->work[2] == 0xFF) {
      RemovePaletteAnimation(PANIM_100);
      p->whiteout->u.circle.erase = TRUE;
      p->mode[2]++;
    }
  }
}

// 左右の壁と天井からはみ出したら前のフレームの座標に戻す
static void CopyX_KeepInsideRoom(BossCopyX* p) {
  if ((p->pos.x < p->leftWallX + PIXEL(16)) || (p->pos.x > p->leftWallX + PIXEL(320))) {
    p->pos.x = (p->prevCoord).x;
  }
  (p->prevCoord).x = p->pos.x;
  if (p->pos.y < p->ceilingY + PIXEL(48)) {
    p->pos.y = (p->prevCoord).y;
  }
  (p->prevCoord).y = p->pos.y;
}

// ひるんだときにゼロが左右どちらにいたかを記録する
static void CopyX_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  if (body->hitStatus & BODY_STATUS_WHITE) {
    BossCopyX* p = (BossCopyX*)body->owner;
    p->attackedFromRight = p->pos.x < pZero2->pos.x;
  }
}

// チャージ済みなら属性ごとのチャージショット, まだならチャージするか地上か空中でショットを撃つ
static void CopyX_ChooseShot(BossCopyX* p) {
  if (p->charged) {
    switch (p->element) {
      case COPYX_NORMAL:
        if ((pZero2->pos.x >> 8) & 1) {
          p->mode[1] = 17;
        } else {
          p->mode[1] = 9, p->mode[3] = 21;
          VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 88;
          VELOCITY(p)->y = -PIXEL(5.5);
        }
        break;
      case COPYX_FIRE:
        p->mode[1] = 28;
        break;
      case COPYX_ELEC:
        p->mode[1] = 26;
        break;
      case COPYX_ICE:
        p->mode[1] = 30;
        break;
    }
  } else {
    if (p->element == COPYX_NORMAL) {
      if ((RANDOM(gRng) & 0xF) < 10) {
        p->mode[1] = 4, p->mode[2] = 1;
        return;
      }
    } else if ((RANDOM(gRng) & 0xF) < 6) {
      p->mode[1] = 4, p->mode[2] = 1;
      return;
    }
    if ((pZero2->pos.x >> 9) & 1) {
      p->mode[1] = 17;
    } else {
      p->mode[1] = 9, p->mode[3] = 21;
      VELOCITY(p)->x = (pZero2->pos.x - p->pos.x) / 80;
      VELOCITY(p)->y = -PIXEL(5);
    }
  }
}

// まだ使っていない属性から1つ選んでモードチェンジに移る
static void CopyX_ChooseNextElement(BossCopyX* p) {
  u8 candidates[4];
  u32 n = 0;
  s32 i;
  u32 r;
  for (i = 0; i < 4; i++) {
    if ((p->elementPool >> i) & 1) {
      candidates[n] = i;
      n++;
    }
  }
  r = RANDOM(gRng) % n;
  p->mode[1] = 5;
  p->mode[3] = candidates[r];
  p->elementPool &= (1 << candidates[r]) ^ 0xF;
  if (p->elementPool == 0) {
    p->elementPool = (1 << candidates[r]) ^ 0xF;
  }
}

static const HitboxDef sCopyXHitboxDefs[10] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     hitzone : 5,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(18), PIXEL(16), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(18), PIXEL(16), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     hitzone : 5,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(12), -PIXEL(24), PIXEL(8), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(12), -PIXEL(24), PIXEL(8), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 5,
     hardness : METAL,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(18), PIXEL(16), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(18), PIXEL(16), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 5,
     hardness : METAL,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(12), -PIXEL(24), PIXEL(8), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(12), -PIXEL(24), PIXEL(8), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     hitzone : 5,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(8), -PIXEL(8), PIXEL(8), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     remaining : 0,
     range : {PIXEL(8), -PIXEL(8), PIXEL(8), PIXEL(16)},
     },
};  // 0x08363C18
