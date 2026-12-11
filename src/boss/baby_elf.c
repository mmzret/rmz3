#include "boss/baby_elf.h"

#include "boss.h"
#include "entity.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "palette_animation.h"
#include "player.h"
#include "random.h"
#include "sound.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vm.h"

typedef void (*BabyElfFunc)(BabyElf*);

u16 Actor_TeleportOutBoss(Boss*, MotionID);
void CreateBabyElfDropShot(Entity*, s32, s32, u8);
void CreateBabyElfShard(s32, s32, s32, s32, bool8);
void CreateBabyElfSparkle(s32, s32, s32, s32);
void CreateBabyElfOrbs(Entity*, u8);
void CreateBabyElfLightBall(s32, s32);
void CreateBabyElfSparkShot(s32, s32, u8);
void CreateBabyElfStickyShot(s32, s32, u8);
void CreateBabyElfFlyingShard(s32, s32, s32, u8, bool8);
void CreateBabyElfSparkleOrbs(Entity*);
void CreateBabyElfVeilDust(Entity*, s32, s32, u8);
void CreateBabyElfBurst(Entity*, s32, s32, s32, u8);

static const BabyElfFunc sBabyElfDeinitializers[2];
static const BabyElfFunc sBabyElfUpdates1[19];
static const BabyElfFunc sBabyElfUpdates2[19];
static const u8 sBabyElfModes[4][16];
static const HitboxDef sBabyElfHitboxDefs[5];
static const u8 sBabyElfInitModes[4];

static void BabyElf_Init(BabyElf* p);
static void BabyElf_Update(BabyElf* p);
static void BabyElf_Die(BabyElf* p);

const BossRoutine gBabyElfRoutine = {
    [ENTITY_INIT] = (void*)BabyElf_Init,
    [ENTITY_UPDATE] = (void*)BabyElf_Update,
    [ENTITY_DIE] = (void*)BabyElf_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// エルブズスパークの爆発が出ている間, 画面のパレットアニメーションを動かす
static void BabyElf_UpdateBurstFlash(BabyElf* p) {
  if (p->work[0] == 0) {
    switch (p->burstFlash) {
      case 0: {
        if (p->burstCount) {
          StartPaletteAnimation(PANIM_25, 0x320);
          StepPaletteAnimation(PANIM_25);
          p->burstFlash++;
        }
        break;
      }
      case 1: {
        StepPaletteAnimation(PANIM_25);
        if (!p->burstCount) {
          RemovePaletteAnimation(PANIM_25);
          p->burstFlash = 0;
        }
        break;
      }
    }
  }
}

// 残り体力と戦闘の段階で次の技を乱数で選び, プリエにも同じ技をさせる (5 ならプリエは 6), 同じ技は続けて 3 回まで
// 残差 (87 対 87 命令): mode[1] に書いたあと == 5 の比較のために表を読み直すかどうかだけ, sBabyElfModes[row][idx] で引くとループの中の adds の左右も含めてほかは一致する
//   原典は書き込みのあとで表を読み直すので, 表を const なしで読んでいる, ただし sBabyElfModes は baby_elf.o の .rodata の中ほどにあって前後は const の表なので, const を外すにはそこから後ろの表ごと .data に移してリンカの並びを変える必要があり, 採っていない
// 表を const のまま引くと読み直しが合わない (const-table-reread, docs/memo/const-table-reread.md)
NON_MATCH static void BabyElf_ChooseNextMode(BabyElf* p) {
#ifdef NONMATCHING_C
  BabyElf* q = (BabyElf*)p->link;
  u32 row, idx;
  row = (p->body).hp < 48;
  row += p->work[1] * 2;
  do {
    idx = RANDOM(gRng) & 0xF;
  } while (p->prevMode == sBabyElfModes[row][idx] && p->repeatCount > 1);
  if (p->prevMode == sBabyElfModes[row][idx]) {
    p->repeatCount++;
  } else {
    p->prevMode = sBabyElfModes[row][idx];
    p->repeatCount = 0;
  }
  if (sBabyElfModes[row][idx] != 1) {
    p->mode[1] = sBabyElfModes[row][idx];
    if (sBabyElfModes[row][idx] == 5) {
      q->mode[1] = 6;
    } else {
      q->mode[1] = sBabyElfModes[row][idx];
    }
    p->mode[2] = 0;
    q->mode[2] = 0;
  }
#else
  INCFUNC("asm/func/BabyElf_ChooseNextMode.inc");
#endif
}

// home を中心に phase に合わせて 8 の字を描く位置へ動かす
// 残差: 64 対 71 命令, レジスタ割り当てだけ違う (原典は p を ip に置き, 毎回 r0 に写して番地を作る, こちらは p を r3 に置いて r6 を使う)
// Tier A-C の一部は試済 (x/y を局所変数に, pos を直接足す, home を構造体ごと写す, 宣言順), 未: Tier D
NON_MATCH static void BabyElf_FlyFigureEight(BabyElf* p) {
#ifdef NONMATCHING_C
  s32 x, y, n;
  x = (p->home).x;
  p->pos.x = x;
  y = (p->home).y;
  p->pos.y = y;
  n = p->phase & 0x1FF;
  if (n < 0x100) {
    p->pos.x = x + SIN(n) * 16;
    // FAKEMATCH(staged-store)
    p->pos.y = y - PIXEL(16);
    p->pos.y += COS(n) * 16;
  } else {
    n -= 0x100;
    p->pos.x = x + SIN(n) * 16;
    // FAKEMATCH(staged-store)
    p->pos.y = y + PIXEL(16);
    p->pos.y -= COS(n) * 16;
  }
#else
  INCFUNC("asm/func/BabyElf_FlyFigureEight.inc");
#endif
}

// プリエが受けたダメージをクリエの体力に移す (2 体で体力ゲージを共有する)
static void BabyElf_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  BabyElf* p = (BabyElf*)body->owner;
  if ((body->hitStatus & BODY_STATUS_WHITE) && (p->work[0] == 1)) {
    ((BabyElf*)p->owner)->body.hp += (p->body).hp - 96;
    (p->body).hp = 96;
  }
}

// 体力が尽きたら 2 体とも撃破演出へ移る, 合体中なら Death0, 離れていれば Death1
static bool8 BabyElf_CheckDeath(BabyElf* p) {
  if ((p->work[0] == 0) && ((p->body).hp <= 0)) {
    BabyElf* q;
    bool8 merged;
    PlaySound(SE_BABY_ELF_DEATH);
    if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
      gStageRun.missionStatus &= ~MISSION_STAY;
      gStageRun.missionStatus |= MISSION_SUCCESS;
    }
    q = (BabyElf*)p->link;
    merged = FALSE;
    if (p->mode[1] == 8 || p->mode[1] == 9 || p->mode[1] == 10 || p->mode[1] == 16) {
      merged = TRUE;
    }
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    SET_BOSS_ROUTINE(q, ENTITY_DIE);
    if (merged) {
      p->mode[1] = 0;
      q->mode[1] = 0;
    } else {
      p->mode[1] = 1;
      q->mode[1] = 1;
    }
    BabyElf_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void BabyElf_Init(BabyElf* p) {
  if (p->work[0] != 1) {
    p->sparseSparkle = 0;
  }
  if (p->work[0] == 2) {
    p->work[0] = 0;
    p->work[1] = 1;
  } else if (p->work[0] == 3) {
    p->work[0] = 0;
    p->work[1] = 2;
    p->sparseSparkle = 0;
  } else if (p->work[0] == 4) {
    p->work[0] = 0;
    p->work[1] = 2;
    p->sparseSparkle = 1;
  } else {
    p->work[1] = 0;
  }
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sBabyElfInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  ResetBossBody((void*)p, &sBabyElfHitboxDefs[0], 96);
  HitboxBody_SetOnHit(BabyElf_OnHit, &p->body);
  p->centerX = ((p->pos.x >> 8) / 240) * PIXEL(240) - PIXEL(8);
  p->pos.y = (((p->pos.y >> 8) / 160) + 1) * PIXEL(160);
  p->roomBottom = p->pos.y;
  p->pos.y = p->roomBottom - PIXEL(80);
  (p->home).x = p->pos.x;
  (p->home).y = p->pos.y;
  p->phase = 0;
  p->prevMode = 0xFF;
  p->repeatCount = 0;
  p->burstCount = 0;
  p->burstFlash = 0;
  p->palAnim = 0;
  p->side = p->work[0];
  if (p->work[0] == 0) {
    BabyElf* q;
    if (p->work[1] != 2) {
      LOAD_OBJECT_GRAPHIC(OM052_CREA_PREA);
    }
    LOAD_OBJECT_GRAPHIC(OM048_BABY_ELF);
    if (p->work[1] != 2) {
      LOAD_OBJECT_GRAPHIC(OM049_CREA_PREA);
      LOAD_OBJECT_GRAPHIC(OM050_CREA_PREA);
      LOAD_OBJECT_GRAPHIC(OM051_CREA_PREA);
    }
    q = AllocEntityFirst(gBossHeaderPtr);
    if (q != NULL) {
      INIT_BOSS_ROUTINE(q, BOSS_BABY_ELF);
      q->work[0] = 1;
      q->pos.x = p->pos.x;
      q->pos.y = p->pos.y;
      q->sparseSparkle = p->sparseSparkle;
      q->owner = (Entity*)p;
    }
    p->link = (Entity*)q;
  }
  BabyElf_Update(p);
}

static void BabyElf_Update(BabyElf* p) {
  BabyElf_UpdateBurstFlash(p);
  if (!BabyElf_CheckDeath(p)) {
    (sBabyElfUpdates1[p->mode[1]])(p);
    (sBabyElfUpdates2[p->mode[1]])(p);
  }
}

static void BabyElf_Die(BabyElf* p) {
  BabyElf_UpdateBurstFlash(p);
  (sBabyElfDeinitializers[p->mode[1]])(p);
}

static void nop_08046150(BabyElf* p) {}

// イベントで 8 の字に飛び, 合図で定位置へ寄って元の姿に戻り, イベントが終わったら戦闘を始める
static void BabyElf_Appear(BabyElf* p) {
  BabyElf* crea = (BabyElf*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM048_BABY_ELF, 0));
      p->phase = 0;
      BabyElf_FlyFigureEight(p);
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // IDIOM(plus-minus-n)
      p->phase -= p->work[0] * 4 - 2;
      p->phase %= 512;
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      BabyElf_FlyFigureEight(p);
      if (((p->work[0] == 0) && ((p->actor)->signals & (1 << 7))) || ((p->work[0] == 1) && ((crea->actor)->signals & (1 << 6)))) {
        p->pos.x += SIN(VELOCITY(p)->x) * 2;
        p->pos.y += SIN(VELOCITY(p)->x * 2) * 2;
        VELOCITY(p)->x += 32;
      } else {
        VELOCITY(p)->x = 0;
      }
      UpdateSpriteAnimation(p);
      if ((p->phase % (p->sparseSparkle * 10 + 7)) == 0) {
        s32 y = p->pos.y;
        s32 vy = (y - UNK_COORD(p)->y) * 2;
        if (vy < 0) vy = 0;
        // IDIOM(plus-minus-n)
        CreateBabyElfSparkle(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), y + (RANDOM(gRng) & 0x3FF), 0, vy);
      }
      if (p->work[0] == 1) {
        if (crea->work[1] == 2) {
          if ((crea->actor)->signals & (1 << 1)) {
            p->mode[1] = 17, p->mode[2] = 0;
          } else if ((crea->actor)->signals & (1 << 2)) {
            p->mode[1] = 18, p->mode[2] = 0;
          }
        } else if ((crea->actor)->signals & (1 << 0)) {
          p->mode[2] = 4;
        }
      } else {
        if (p->work[1] == 2) {
          if ((p->actor)->signals & (1 << 1)) {
            p->mode[1] = 17, p->mode[2] = 0;
          } else if ((p->actor)->signals & (1 << 2)) {
            p->mode[1] = 18, p->mode[2] = 0;
          }
        } else if ((p->actor)->signals & (1 << 0)) {
          p->mode[2] = 4;
        }
      }
      break;
    }
    case 4: {
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      StartPaletteAnimation(PANIM_12, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnim = PANIM_12;
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      s32 dx, dy;
      dx = p->centerX - p->pos.x;
      dx -= PIXEL(88);
      dx += p->work[0] * PIXEL(176);
      // FAKEMATCH(staged-store)
      dy = p->roomBottom - PIXEL(80) - p->pos.y;
      dx /= 32;
      dy /= 32;
      VELOCITY(p)->x += (dx - VELOCITY(p)->x) / 16;
      VELOCITY(p)->y += (dy - VELOCITY(p)->y) / 16;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      StepPaletteAnimation(p->palAnim);
      if (--p->work[2] == 0) {
        if (p->palAnim != 0) {
          RemovePaletteAnimation(p->palAnim);
          p->palAnim = 0;
        }
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      p->palID = p->work[0];
      SetSpriteAnimation(p, MOTION(OM049_CREA_PREA, 0));
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_19, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_19;
      } else {
        StartPaletteAnimation(PANIM_14, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_14;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if ((u8)StepPaletteAnimation(p->palAnim) == ANIM_END) {
        if (p->palAnim != 0) {
          RemovePaletteAnimation(p->palAnim);
          p->palAnim = 0;
        }
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 8: {
      s32 i;
      for (i = 0; i < 8; i++) {
        CreateBabyElfFlyingShard(p->pos.x, p->pos.y, PIXEL(1), (i & 7) << 5, p->work[0]);
      }
      SetSpriteAnimation(p, MOTION(OM049_CREA_PREA, 0));
      (p->home).x = p->pos.x;
      (p->home).y = p->pos.y;
      p->work[2] = 0;
      p->phase = 0;
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_20, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_20;
      } else {
        StartPaletteAnimation(PANIM_15, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_15;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      // IDIOM(plus-minus-n)
      p->phase += p->work[0] * 6 - 3;
      BabyElf_FlyFigureEight(p);
      p->work[2]++;
      if ((p->work[2] % 7) == 0) {
        // IDIOM(plus-minus-n)
        CreateBabyElfShard(p->pos.x + JITTER(gRng, PIXEL(4)), (p->pos.y + PIXEL(10)) + JITTER(gRng, PIXEL(2)), 0, 0, p->work[0]);
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      if (p->work[0] == 1) {
        if (!(gStageRun.vm.active & VM_ACTIVE)) {
          p->phase = (s16)p->phase % 512;
          p->mode[1] = 1, p->mode[2] = 1;
        }
      } else {
        if (!(gStageRun.vm.active & VM_ACTIVE)) {
          p->phase = (s16)p->phase % 512;
          p->mode[1] = 1, p->mode[2] = 1;
        }
      }
      break;
    }
  }
}

// 8 の字を描いて飛び, 1 周したらクリエが次の技を選ぶ
static void BabyElf_Idle(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM049_CREA_PREA, 0));
      (p->home).x = p->pos.x;
      (p->home).y = p->pos.y;
      p->work[2] = 0;
      p->phase = 0;
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_20, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_20;
      } else {
        StartPaletteAnimation(PANIM_15, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_15;
      }
      p->side = p->pos.x > p->centerX;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Hitbox_SetDefs(&p->body, &sBabyElfHitboxDefs[1]);
      // IDIOM(plus-minus-n)
      p->phase += p->side * 6 - 3;
      if ((p->work[0] == 0) && !((pZero2->body).status & BODY_STATUS_DEAD) && ((pZero2->body).hp != 0) && (((p->phase < 0xFE00) && (p->side == 0)) || ((p->phase > 0x200) && (p->side == 1)))) {
        BabyElf_ChooseNextMode(p);
      }
      BabyElf_FlyFigureEight(p);
      p->work[2]++;
      if ((p->work[2] % 7) == 0) {
        // IDIOM(plus-minus-n)
        CreateBabyElfShard(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + PIXEL(8) + (RANDOM(gRng) & 0x3FF), 0, 0, p->work[0]);
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 8 の字を半周してから上下に揺れながら部屋の反対側へ飛び, 左右を入れ替えて 8 の字に戻る
static void BabyElf_SwapSides(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      p->phase = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // IDIOM(plus-minus-n)
      p->phase += p->side * 6 - 3;
      if (((p->phase < 0xFF80) && (p->side == 0)) || ((p->phase > 0x80) && (p->side == 1))) {
        p->mode[2]++;
      }
      BabyElf_FlyFigureEight(p);
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (RANDOM(gRng) & 1) {
        PlaySound(SE_BABY_ELF_LAUGH);
      } else {
        PlaySound(SE_BABY_ELF_LAUGH_2);
      }
      p->phase = 0;
      (p->home).y = p->pos.y;
      VELOCITY(p)->x = PIXEL(176);
      if (p->side == 0) {
        (p->home).y -= PIXEL(24);
      } else {
        VELOCITY(p)->x = -VELOCITY(p)->x;
        (p->home).y += PIXEL(24);
      }
      VELOCITY(p)->x /= 128;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y = (p->home).y;
      p->phase += 4;
      if (p->phase > 511) {
        p->mode[2]++;
      }
      if (p->side == 0) {
        p->pos.y += COS(p->phase) * 24;
      } else {
        p->pos.y -= COS(p->phase) * 24;
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      (p->home).x = p->pos.x;
      (p->home).y = p->pos.y;
      p->side ^= 1;
      if (p->side == 0) {
        (p->home).y += PIXEL(32);
        p->phase = 0x80;
      } else {
        (p->home).y -= PIXEL(32);
        p->phase = 0xFF80;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      // IDIOM(plus-minus-n)
      p->phase -= p->side * 6 - 3;
      if (((p->phase > 0x100) && (p->side == 0)) || ((p->phase < 0xFF00) && (p->side == 1))) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      BabyElf_FlyFigureEight(p);
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
  }
  p->work[2]++;
  if ((p->work[2] % 7) == 0) {
    // IDIOM(plus-minus-n)
    CreateBabyElfShard(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + PIXEL(8) + (RANDOM(gRng) & 0x3FF), 0, 0, p->work[0]);
  }
}

// エルブズスパーク, 8 の字を半周してから互いにすれ違うように飛び, クリエが中央に光の玉と 8 方向の弾を出す
static void BabyElf_ElvesSpark(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_21, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_21;
      } else {
        StartPaletteAnimation(PANIM_16, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_16;
      }
      p->phase = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // IDIOM(plus-minus-n)
      p->phase += p->side * 6 - 3;
      if (((p->phase < 0xFF80) && (p->side == 0)) || ((p->phase > 0x80) && (p->side == 1))) {
        p->mode[2]++;
      }
      BabyElf_FlyFigureEight(p);
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      PlaySound(SE_BABY_ELF_116);
      p->orbsDone = FALSE;
      CreateBabyElfOrbs((Entity*)p, 0);
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      p->palID = 0;
      SetSpriteAnimation(p, MOTION(OM051_CREA_PREA, 1));
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_24, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_24;
        StepPaletteAnimation(PANIM_24);
        if (p->palAnim != 0) {
          RemovePaletteAnimation(p->palAnim);
          p->palAnim = 0;
        }
      }
      if (p->side == 0) {
        VELOCITY(p)->x = Q8_MUL(COS(16), PIXEL(7) / 2);
        VELOCITY(p)->y = -Q8_MUL(SIN(16), PIXEL(7) / 2);
      } else {
        VELOCITY(p)->x = Q8_MUL(COS(152), PIXEL(7) / 2);
        VELOCITY(p)->y = -Q8_MUL(SIN(152), PIXEL(7) / 2);
      }
      p->work[2] = 10;
      p->work[3] = 26;
      UNK_COORD(p)->x = 90;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--UNK_COORD(p)->x == 0) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      if (p->work[0] == 0) {
        if ((p->work[2] != 0) && (--p->work[2] == 0)) {
          CreateBabyElfLightBall(p->centerX, p->roomBottom - PIXEL(80));
        }
        if ((p->work[3] != 0) && (--p->work[3] == 0)) {
          s32 i;
          for (i = 0; i < 8; i++) {
            CreateBabyElfSparkShot(p->centerX, p->roomBottom - PIXEL(80), (i & 7) << 5);
          }
        }
      }
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// エルブズスパークで画面の外へ出たあと, 部屋の隅から元の位置へ戻ってきて光の玉を消す
static void BabyElf_SparkReturn(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      p->side = p->pos.x > p->centerX;
      // FAKEMATCH(plus-minus-n)
      p->pos.x = p->centerX - PIXEL(176);
      p->pos.x += p->side * PIXEL(352);
      p->pos.y = p->roomBottom + PIXEL(48);
      p->pos.y -= p->side * PIXEL(256);
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx, dy;
      p->flags |= DISPLAY;
      // FAKEMATCH(plus-minus-n)
      dx = p->centerX - p->pos.x - PIXEL(88);
      dx += p->side * PIXEL(176);
      // FAKEMATCH(staged-store)
      dy = p->roomBottom - PIXEL(80) - p->pos.y;
      dx /= 12;
      dy /= 12;
      p->pos.x += dx;
      p->pos.y += dy;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->orbsDone = TRUE;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->palID = p->work[0];
      SetSpriteAnimation(p, MOTION(OM049_CREA_PREA, 0));
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_22, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_22;
      } else {
        StartPaletteAnimation(PANIM_17, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_17;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((u8)StepPaletteAnimation(p->palAnim) == ANIM_END) {
        if (p->palAnim != 0) {
          RemovePaletteAnimation(p->palAnim);
          p->palAnim = 0;
        }
        p->mode[1] = 1, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// クリエのループショット, 8 の字から弧を描いて飛びながら弾を落とし, プリエに合図してシャイニングヴェールが終わるのを待つ
static void BabyElf_LoopShot(BabyElf* p) {
  BabyElf* prea = (BabyElf*)p->link;
  switch (p->mode[2]) {
    case 0: {
      p->syncFlag = FALSE;
      p->phase = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // IDIOM(plus-minus-n)
      p->phase += p->side * 6 - 3;
      if (((p->phase < 0xFE80) && (p->side == 0)) || ((p->phase > 0x80) && (p->side == 1))) {
        p->mode[2]++;
      }
      BabyElf_FlyFigureEight(p);
      break;
    }
    case 2: {
      p->phase = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[3] == 0) {
        if (RANDOM(gRng) & 1) {
          PlaySound(SE_BABY_ELF_LAUGH_2);
        }
        CreateBabyElfStickyShot(p->pos.x, p->pos.y, 0);
      }
      p->work[3]++;
      p->work[3] %= 32;
      p->phase++;
      if (p->phase > 256) {
        p->mode[2]++;
      }
      if (p->side == 0) {
        p->pos.x += Q8_MUL(SIN(p->phase), PIXEL(1.75));
      } else {
        p->pos.x -= Q8_MUL(SIN(p->phase), PIXEL(1.75));
      }
      p->pos.y += Q8_MUL(COS(p->phase), PIXEL(0.172));
      break;
    }
    case 4: {
      p->work[3] = 2;
      p->syncFlag = TRUE;
      p->phase = 0xFE80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if ((p->work[3] != 0) && (--p->work[3] == 0)) {
        p->syncFlag = FALSE;
      }
      if (prea->syncFlag) {
        p->mode[2]++;
      }
      // IDIOM(plus-minus-n)
      p->phase += p->side * 6 - 3;
      BabyElf_FlyFigureEight(p);
      break;
    }
    case 6: {
      p->syncFlag = FALSE;
      p->phase = (s16)p->phase % 512;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      bool8 passed = FALSE;
      if (((p->phase < 0xFF80) && (p->side == 0)) || ((p->phase > 0x180) && (p->side == 1))) {
        passed = TRUE;
      }
      // IDIOM(plus-minus-n)
      p->phase += p->side * 6 - 3;
      p->phase = (s16)p->phase % 512;
      if ((((p->phase < 0xFF80) && (p->side == 0)) || ((p->phase > 0x180) && (p->side == 1))) && !passed) {
        p->mode[1] = 1, p->mode[2] = 1;
      }
      BabyElf_FlyFigureEight(p);
      break;
    }
  }
  p->work[2]++;
  if ((p->work[2] % 7) == 0) {
    // IDIOM(plus-minus-n)
    CreateBabyElfShard(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + PIXEL(8) + (RANDOM(gRng) & 0x3FF), 0, 0, p->work[0]);
  }
  StepPaletteAnimation(p->palAnim);
  UpdateSpriteAnimation(p);
}

// プリエのシャイニングヴェール, クリエの合図を待って光の粉を 4 回まき, 終わったらクリエに合図する
static void BabyElf_ShiningVeil(BabyElf* p) {
  BabyElf* crea = (BabyElf*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->syncFlag = FALSE;
      // IDIOM(plus-minus-n)
      p->phase += p->side * 6 - 3;
      if (crea->syncFlag) {
        p->mode[2]++;
      }
      BabyElf_FlyFigureEight(p);
      break;
    }
    case 1: {
      p->phase = (s16)p->phase % 512;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      // IDIOM(plus-minus-n)
      p->phase += p->side * 6 - 3;
      if (((p->phase < 0xFE80) && (p->side == 0)) || ((p->phase > 0x80) && (p->side == 1))) {
        p->mode[2]++;
      }
      BabyElf_FlyFigureEight(p);
      break;
    }
    case 3: {
      PlaySound(SE_BABY_ELF_LAUGH);
      UNK_COORD(p)->x = 0;
      p->work[3] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      if (--p->work[3] == 0) {
        CreateBabyElfVeilDust((Entity*)crea, p->pos.x, p->pos.y, p->side);
        p->work[3] = 8;
        if (++UNK_COORD(p)->x > 3) {
          p->syncFlag = TRUE;
          p->mode[2]++;
        }
      }
      break;
    }
    case 5: {
      if (crea->mode[1] != 5) {
        p->mode[1] = 1, p->mode[2] = 1;
      }
      break;
    }
  }
  p->work[2]++;
  if ((p->work[2] % 7) == 0) {
    // IDIOM(plus-minus-n)
    CreateBabyElfShard(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + PIXEL(8) + (RANDOM(gRng) & 0x3FF), 0, 0, p->work[0]);
  }
  StepPaletteAnimation(p->palAnim);
  UpdateSpriteAnimation(p);
}

// 8 の字を半周してから部屋の中央へ渦を巻いて寄り, 中央でクリエが合体した姿 (BabyElf_Transform) になり, プリエは消える
// 残差: 命令数は一致, 回転の 4 つの掛け算のレジスタ割り当てと順だけ違う
// 試済 (8 回): work[3] は %= 32, 角度は (u8) にした u32, pos.y は roomBottom - 80px + ny で一致, 未: Tier C (宣言順)
NON_MATCH static void BabyElf_Merge(BabyElf* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      p->phase = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      // IDIOM(plus-minus-n)
      p->phase += p->side * 6 - 3;
      if (((p->phase < 0xFF80) && (p->side == 0)) || ((p->phase > 0x80) && (p->side == 1))) {
        p->mode[2]++;
      }
      BabyElf_FlyFigureEight(p);
      break;
    }
    case 2: {
      p->work[3] = 0;
      VELOCITY(p)->x = 0;
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->x = UNK_COORD(p)->x - p->centerX;
      UNK_COORD(p)->y = p->pos.y;
      {
        s32 t = UNK_COORD(p)->y + PIXEL(80);
        UNK_COORD(p)->y = t - p->roomBottom;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 c, s, ox, oy, nx, ny;
      u32 a;
      if (p->work[0] == 0) {
        p->work[3]++;
        p->work[3] %= 32;
        if (p->work[3] < 16) {
          p->renderPrio = 25;
        } else {
          p->renderPrio = 24;
        }
      }
      a = (u8)(VELOCITY(p)->x >> 8);
      c = COS(a);
      ox = UNK_COORD(p)->x;
      nx = Q8_MUL(c, ox);
      s = SIN(a);
      oy = UNK_COORD(p)->y;
      nx += Q8_MUL(s, oy);
      ny = -Q8_MUL(s, ox);
      ny += Q8_MUL(c, oy);
      VELOCITY(p)->x += 20;
      UNK_COORD(p)->x = nx;
      UNK_COORD(p)->y = ny;
      p->pos.x = p->centerX + nx;
      p->pos.y = p->roomBottom - PIXEL(80) + ny;
      UNK_COORD(p)->x = nx = Q8_MUL(nx, Q8(0.97));
      UNK_COORD(p)->y = ny = Q8_MUL(ny, Q8(0.97));
      if (((nx >= -PIXEL(2)) && (nx < PIXEL(2))) && ((ny >= -PIXEL(2)) && (ny < PIXEL(2)))) {
        if (p->work[0] == 0) {
          PlaySound(SE_BABY_ELF_117);
          p->mode[1] = 8, p->mode[2] = 0;
        } else {
          p->mode[2]++;
        }
      }
      break;
    }
    case 4: {
      p->flags &= ~DISPLAY;
      Hitbox_SetDefs(&p->body, &sBabyElfHitboxDefs[0]);
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      break;
    }
  }
  if (p->mode[2] != 4) {
    p->work[2]++;
    if ((p->work[2] % 7) == 0) {
      // IDIOM(plus-minus-n)
      CreateBabyElfShard(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + PIXEL(8) + (RANDOM(gRng) & 0x3FF), 0, 0, p->work[0]);
    }
    StepPaletteAnimation(p->palAnim);
    UpdateSpriteAnimation(p);
  }
#else
  INCFUNC("asm/func/BabyElf_Merge.inc");
#endif
}

// 部屋の中央で合体した姿に変わって 8 方向に光を放ち, 上下に弾んでから合体中の動き (BabyElf_MergedHover) に移る
static void BabyElf_Transform(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sBabyElfHitboxDefs[3]);
      p->renderPrio = 24;
      p->pos.x = p->centerX;
      p->pos.y = p->roomBottom - PIXEL(80);
      SetSpriteAnimation(p, MOTION(OM051_CREA_PREA, 9));
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      StartPaletteAnimation(PANIM_27, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnim = PANIM_27;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM052_CREA_PREA, 0));
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      StartPaletteAnimation(PANIM_29, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnim = PANIM_29;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((u8)StepPaletteAnimation(p->palAnim) == ANIM_END) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      s32 i;
      p->work[3] = 16;
      for (i = 0; i < 8; i++) {
        CreateBabyElfBurst((Entity*)p, p->pos.x, p->pos.y, PIXEL(1.75), (i & 7) << 5);
      }
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      StartPaletteAnimation(PANIM_30, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnim = PANIM_30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (--p->work[3] == 0) {
        if (p->work[1] == 1) {
          p->mode[1] = 16, p->mode[2] = 0;
        } else {
          p->mode[2]++;
        }
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      p->work[3] = 52;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      if (p->work[3] > 26) {
        VELOCITY(p)->y -= 13;
      } else {
        VELOCITY(p)->y += 13;
      }
      if (--p->work[3] == 0) {
        p->mode[1] = 9, p->mode[2] = 0;
      }
      p->pos.y += VELOCITY(p)->y;
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 合体して左右に揺れながら 96 フレームごとに弾を撃ち, 16 以上ダメージを受けたら分かれる
static void BabyElf_MergedHover(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      p->savedHp = (p->body).hp;
      (p->home).x = p->pos.x;
      (p->home).y = p->pos.y;
      p->phase = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 x, y;
      p->phase++;
      x = (p->home).x;
      p->pos.x = x;
      y = (p->home).y;
      p->pos.y = y;
      p->pos.x = x + SIN(p->phase) * 80;
      p->pos.y = y - SIN(p->phase * 2) * 16;
      p->work[2]++;
      p->work[2] %= 96;
      if ((p->savedHp - (p->body).hp > 15) || ((pZero2->body).status & BODY_STATUS_DEAD) || ((pZero2->body).hp == 0)) {
        p->mode[1] = 10, p->mode[2] = 0;
      }
      if (p->work[2] == 0) {
        PlaySound(SE_BABY_ELF_118);
        CreateBabyElfDropShot((Entity*)p, p->pos.x, p->pos.y, 0);
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 合体を解いてクリエとプリエに分かれる
static void BabyElf_Separate(BabyElf* p) {
  BabyElf* q = (BabyElf*)p->link;
  switch (p->mode[2]) {
    case 0: {
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      StartPaletteAnimation(PANIM_31, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnim = PANIM_31;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((u8)StepPaletteAnimation(p->palAnim) == ANIM_END) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sBabyElfHitboxDefs[1]);
      q->palID = 0;
      SetSpriteAnimation(q, MOTION(OM051_CREA_PREA, 10));
      SetSpriteAnimation(p, MOTION(OM051_CREA_PREA, 10));
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      StartPaletteAnimation(PANIM_28, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnim = PANIM_28;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((u8)StepPaletteAnimation(p->palAnim) == ANIM_END) {
        if (p->palAnim != 0) {
          RemovePaletteAnimation(p->palAnim);
          p->palAnim = 0;
        }
        q->mode[1] = 11, q->mode[2] = 0;
        q->pos.x = p->pos.x;
        q->pos.y = p->pos.y;
        p->mode[1] = 11, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      UpdateSpriteAnimation(q);
      break;
    }
  }
}

// 合体を解いたあと, それぞれ左右の定位置へ戻って待機に移る
// 残差: 276 対 295 命令, レジスタ割り当てが違う (原典は p を r8 に置き x, y, dx, dy を r4-r7 に持つ)
// 試済 (8 回): 計算順は SparkReturn と同じ形 (dy = roomBottom - 80px - y) で一致, x/y の局所変数, 宣言順, 未: Tier C の残り
NON_MATCH static void BabyElf_ReturnHome(BabyElf* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_BABY_ELF_117);
      Hitbox_SetDefs(&p->body, &sBabyElfHitboxDefs[1]);
      p->palID = p->work[0];
      SetSpriteAnimation(p, MOTION(OM049_CREA_PREA, 0));
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_22, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_22;
      } else {
        StartPaletteAnimation(PANIM_17, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_17;
      }
      p->flags |= DISPLAY;
      p->side = p->work[0];
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dx, dy;
      // IDIOM(plus-minus-n)
      dx = p->centerX - p->pos.x - PIXEL(88) + p->side * PIXEL(176);
      dy = p->roomBottom - PIXEL(80) - p->pos.y;
      dx /= 12;
      dy /= 12;
      p->pos.x += dx;
      p->pos.y += dy;
      UpdateSpriteAnimation(p);
      if ((u8)StepPaletteAnimation(p->palAnim) == ANIM_END) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->work[3] = 40;
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_20, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_20;
      } else {
        StartPaletteAnimation(PANIM_15, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_15;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 dx, dy;
      // IDIOM(plus-minus-n)
      dx = p->centerX - p->pos.x - PIXEL(88) + p->side * PIXEL(176);
      dy = p->roomBottom - PIXEL(80) - p->pos.y;
      dx /= 12;
      dy /= 12;
      p->pos.x += dx;
      p->pos.y += dy;
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      if (--p->work[3] == 0) {
        (p->home).x = p->pos.x;
        (p->home).y = p->pos.y;
        p->phase = 0;
        p->mode[1] = 1, p->mode[2] = 1;
      }
      break;
    }
  }
  p->work[2]++;
  if ((p->work[2] % 7) == 0) {
    // IDIOM(plus-minus-n)
    CreateBabyElfShard(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + PIXEL(8) + (RANDOM(gRng) & 0x3FF), 0, 0, p->work[0]);
  }
#else
  INCFUNC("asm/func/BabyElf_ReturnHome.inc");
#endif
}

// ダブルタイフーン, 部屋の中央を回りながら加速して 1 周半ほど飛び, 終わったら待機に戻る
// 残差: 195 対 196 命令, 角度の UNK_COORD(p)->x >> 8 をこちらは 1 度だけ計算して __divsi3 をまたいで持つ (原典は unk_coord.x を r5 に持ち, 割り算の前と後で 2 回シフトする)
// 原典は unk_coord.x を 1 度だけ読み (__divsi3 は libcall なので読み直さない), >> 8 を 2 回する, UNK_COORD(p)->x >> 8 をその場で 2 回書くとシフトの結果ごと使い回される (193 命令)
// 速さは PIXEL(88) を入れてから揺れを +=, 座標は home を入れてから回転のずれを += する 2 段の形にしても残差は同じ
// 試済 (7 回): 角度を局所変数に (s32/u8/シフト前の値), 引き算の順, a >>= 8, 未: Tier B-C
NON_MATCH static void BabyElf_DoubleTyphoon(BabyElf* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      if (RANDOM(gRng) & 1) {
        PlaySound(SE_BABY_ELF_LAUGH);
      } else {
        PlaySound(SE_BABY_ELF_LAUGH_2);
      }
      (p->home).x = p->centerX;
      (p->home).y = p->roomBottom - PIXEL(80);
      UNK_COORD(p)->x = (1 - p->side) << 15;
      UNK_COORD(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 a;
      UNK_COORD(p)->y += 8;
      if (UNK_COORD(p)->y > 640) UNK_COORD(p)->y = 640;
      UNK_COORD(p)->x -= UNK_COORD(p)->y;
      if (UNK_COORD(p)->x < -((768 - ((1 - p->side) << 7)) << 8)) {
        UNK_COORD(p)->x = -((768 - ((1 - p->side) << 7)) << 8);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      VELOCITY(p)->x = PIXEL(88);
      a = UNK_COORD(p)->x >> 8;
      VELOCITY(p)->x += SIN((((1 - p->side) << 7) - a) / 6) * 24;
      // FAKEMATCH(staged-store)
      p->pos.x = (p->home).x;
      p->pos.x += Q8_MUL(VELOCITY(p)->x, COS(UNK_COORD(p)->x >> 8));
      p->pos.y = (p->home).y;
      p->pos.y += Q8_MUL(SIN(UNK_COORD(p)->x >> 8), VELOCITY(p)->x >> 1);
      UpdateSpriteAnimation(p);
      p->work[2]++;
      if ((p->work[2] % 7) == 0) {
        // IDIOM(plus-minus-n)
        CreateBabyElfShard(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + PIXEL(8) + (RANDOM(gRng) & 0x3FF), 0, 0, p->work[0]);
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/BabyElf_DoubleTyphoon.inc");
#endif
}

// W ダンスで笑いながら部屋の外へ加速して飛び去り, 下の方へ移って待つ
static void BabyElf_DanceLeave(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      if (RANDOM(gRng) & 1) {
        PlaySound(SE_BABY_ELF_LAUGH);
      } else {
        PlaySound(SE_BABY_ELF_LAUGH_2);
      }
      p->work[3] = 48;
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->x -= PIXEL(0.063);
      VELOCITY(p)->x += p->side * (PIXEL(0.063) * 2);
      p->pos.x += VELOCITY(p)->x;
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      p->work[2]++;
      if ((p->work[2] % 7) == 0) {
        // IDIOM(plus-minus-n)
        CreateBabyElfShard(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + PIXEL(8) + (RANDOM(gRng) & 0x3FF), 0, 0, p->work[0]);
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sBabyElfHitboxDefs[0]);
      p->pos.y = p->roomBottom - PIXEL(32);
      p->work[3] = 48;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[3] == 0) {
        p->mode[1] = 14, p->mode[2] = 0;
      }
      break;
    }
  }
}

// W ダンスで部屋の外から飛び込み, 途中で小さく 1 回転してから中央の手前まで進む
static void BabyElf_DanceEnter(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(3);
      VELOCITY(p)->x -= p->side * PIXEL(6);
      Hitbox_SetDefs(&p->body, &sBabyElfHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      if ((p->side == 0) && (p->pos.x > p->centerX - PIXEL(80))) {
        p->pos.x = p->centerX - PIXEL(80);
        p->mode[2]++;
      }
      if ((p->side == 1) && (p->pos.x < p->centerX + PIXEL(80))) {
        p->pos.x = p->centerX + PIXEL(80);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->work[3] = 64;
      UNK_COORD(p)->x = 42;
      (p->home).x = p->pos.x;
      (p->home).y = p->pos.y - PIXEL(16);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 x, y;
      if (--UNK_COORD(p)->x == 0) {
        p->mode[2]++;
      }
      if (p->side == 0) {
        p->work[3] -= 6;
      } else {
        p->work[3] += 6;
      }
      x = (p->home).x;
      p->pos.x = x;
      p->pos.x = x + COS(p->work[3]) * 16;
      y = (p->home).y;
      p->pos.y = y;
      p->pos.y = y + SIN(p->work[3]) * 16;
      break;
    }
    case 4: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->pos.x += VELOCITY(p)->x;
      if ((p->side == 0) && (p->pos.x > p->centerX - PIXEL(16))) {
        p->pos.x = p->centerX - PIXEL(16);
        p->mode[1] = 15, p->mode[2] = 0;
      }
      if ((p->side == 1) && (p->pos.x < p->centerX + PIXEL(16))) {
        p->pos.x = p->centerX + PIXEL(16);
        p->mode[1] = 15, p->mode[2] = 0;
      }
      break;
    }
  }
  p->work[2]++;
  if ((p->work[2] % 7) == 0) {
    // IDIOM(plus-minus-n)
    CreateBabyElfShard(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + PIXEL(8) + (RANDOM(gRng) & 0x3FF), 0, 0, p->work[0]);
  }
  StepPaletteAnimation(p->palAnim);
  UpdateSpriteAnimation(p);
}

// W ダンスで中央を通り抜けたあと小さく 1 回転して上がり, 弧を描いて元の位置へ戻る
static void BabyElf_DanceReturn(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[3] = 64;
      UNK_COORD(p)->x = 10;
      (p->home).x = p->pos.x;
      (p->home).y = p->pos.y - PIXEL(16);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 x, y;
      if (--UNK_COORD(p)->x == 0) {
        p->mode[2]++;
      }
      if (p->side == 0) {
        p->work[3] -= 6;
      } else {
        p->work[3] += 6;
      }
      x = (p->home).x;
      p->pos.x = x;
      p->pos.x = x + COS(p->work[3]) * 16;
      y = (p->home).y;
      p->pos.y = y;
      p->pos.y = y + SIN(p->work[3]) * 16;
      break;
    }
    case 2: {
      p->pos.y -= PIXEL(3);
      if (p->pos.y < p->roomBottom - PIXEL(80)) {
        p->mode[2]++;
      }
      break;
    }
    case 3: {
      p->work[3] = p->side << 7;
      UNK_COORD(p)->x = 42;
      // FAKEMATCH(plus-minus-n)
      (p->home).x = p->pos.x - PIXEL(44);
      (p->home).x += p->side * PIXEL(88);
      (p->home).y = p->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      s32 x, y;
      if (--UNK_COORD(p)->x == 0) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      if (p->side == 0) {
        p->work[3] -= 3;
      } else {
        p->work[3] += 3;
      }
      x = (p->home).x;
      p->pos.x = x;
      p->pos.x = x + COS(p->work[3]) * 44;
      y = (p->home).y;
      p->pos.y = y;
      p->pos.y = y + Q8_MUL(SIN(p->work[3]), PIXEL(44) * 2 / 3);
      break;
    }
  }
  p->work[2]++;
  if ((p->work[2] % 7) == 0) {
    // IDIOM(plus-minus-n)
    CreateBabyElfShard(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + PIXEL(8) + (RANDOM(gRng) & 0x3FF), 0, 0, p->work[0]);
  }
  StepPaletteAnimation(p->palAnim);
  UpdateSpriteAnimation(p);
}

// 合体したまま光の玉を 4 つ回して部屋を四角く 1 周し, 中央で 300 フレーム待ってから分かれる
static void BabyElf_SwingingSparkle(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[3] = 30;
      p->loopDone = FALSE;
      CreateBabyElfSparkleOrbs((Entity*)p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[3] == 0) {
        p->mode[2]++;
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->pos.x -= PIXEL(3) / 2;
      if (p->pos.x < p->centerX - PIXEL(80)) {
        p->pos.x = p->centerX - PIXEL(80);
        p->mode[2]++;
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 3: {
      p->pos.y -= PIXEL(3) / 2;
      if (p->pos.y < p->roomBottom - PIXEL(120)) {
        p->pos.y = p->roomBottom - PIXEL(120);
        p->mode[2]++;
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->pos.x += PIXEL(3) / 2;
      if (p->pos.x > p->centerX + PIXEL(80)) {
        p->pos.x = p->centerX + PIXEL(80);
        p->mode[2]++;
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 5: {
      p->pos.y += PIXEL(3) / 2;
      if (p->pos.y > p->roomBottom - PIXEL(55)) {
        p->pos.y = p->roomBottom - PIXEL(55);
        p->mode[2]++;
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      p->pos.x -= PIXEL(3) / 2;
      if (p->pos.x < p->centerX - PIXEL(80)) {
        p->pos.x = p->centerX - PIXEL(80);
        p->mode[2]++;
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 7: {
      p->pos.y -= PIXEL(3) / 2;
      if (p->pos.y < p->roomBottom - PIXEL(120)) {
        p->pos.y = p->roomBottom - PIXEL(120);
        p->mode[2]++;
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 8: {
      p->pos.x += PIXEL(3) / 2;
      if (p->pos.x > p->centerX) {
        p->loopDone = TRUE;
        p->pos.x = p->centerX;
        p->mode[2]++;
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
    case 9: {
      UNK_COORD(p)->x = 300;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 10: {
      if (--UNK_COORD(p)->x == 0) {
        p->mode[1] = 10, p->mode[2] = 0;
      }
      StepPaletteAnimation(p->palAnim);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// イベントで 120 フレームかけて右上へ飛び去り, プリエはクリエの後ろを追う, 合図があれば揺れる
static void BabyElf_FlyAway(BabyElf* p) {
  BabyElf* crea = (BabyElf*)p->owner;
  if ((p->work[0] == 1) && (crea->mode[0] >= ENTITY_DIE)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_BOSS_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      s32 target;
      p->work[2] = 120;
      p->work[3] = 0;
      target = (p->home).x + PIXEL(96);
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = target - p->pos.x;
      VELOCITY(p)->x /= 60;
      target = (p->home).y - PIXEL(40);
      // FAKEMATCH(staged-store)
      VELOCITY(p)->y = target - p->pos.y;
      VELOCITY(p)->y /= 50;
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      if (p->work[0] == 1) {
        s32 target = UNK_COORD(p->owner)->x - PIXEL(16);
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = target - UNK_COORD(p)->x;
        VELOCITY(p)->x /= 16;
        VELOCITY(p)->y = UNK_COORD(p->owner)->y - UNK_COORD(p)->y;
        VELOCITY(p)->y /= 30;
      }
      UNK_COORD(p)->x += VELOCITY(p)->x;
      VELOCITY(p)->y++;
      UNK_COORD(p)->y += VELOCITY(p)->y;
      p->pos.x = UNK_COORD(p)->x;
      p->pos.y = UNK_COORD(p)->y;
      if (((p->work[0] == 0) && ((p->actor)->signals & (1 << 7))) || ((p->work[0] == 1) && ((crea->actor)->signals & (1 << 6)))) {
        p->pos.x += SIN(p->work[3]) * 2;
        p->pos.y += SIN(p->work[3] * 2) * 2;
        p->work[3] += 32;
      } else {
        p->work[3] = 0;
      }
      // IDIOM(plus-minus-n)
      p->phase -= p->work[0] * 4 - 2;
      p->phase %= 512;
      UpdateSpriteAnimation(p);
      if ((p->phase % (p->sparseSparkle * 10 + 7)) == 0) {
        // IDIOM(plus-minus-n)
        CreateBabyElfSparkle(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + (RANDOM(gRng) & 0x3FF), 0, 0);
      }
      break;
    }
    case 2: {
      p->flags &= ~DISPLAY;
      break;
    }
  }
}

// スクリプトの合図で光って消える
static void BabyElf_WarpOut(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      FALLTHROUGH;
    }
    case 1: {
      if (Actor_TeleportOutBoss((Boss*)p, MOTION(OM048_BABY_ELF, 0))) {
        p->flags &= ~DISPLAY;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      break;
    }
  }
}

// 合体中に倒されたら合体を解き, それぞれの姿に戻ってから Death1 へ進む
static void BabyElf_Death0(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      p->flags |= DISPLAY;
      if (p->work[0] == 1) {
        Entity* crea = p->owner;
        p->pos.x = crea->pos.x;
        p->pos.y = crea->pos.y;
      }
      p->palID = 0;
      SetSpriteAnimation(p, MOTION(OM051_CREA_PREA, 10));
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      StartPaletteAnimation(PANIM_28, (GetEntityPaletteID(p) << 5) | 0x200);
      p->palAnim = PANIM_28;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if ((u8)StepPaletteAnimation(p->palAnim) == ANIM_END) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->palID = p->work[0];
      SetSpriteAnimation(p, MOTION(OM049_CREA_PREA, 0));
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_22, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_22;
      } else {
        StartPaletteAnimation(PANIM_17, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_17;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((u8)StepPaletteAnimation(p->palAnim) == ANIM_END) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 倒されたら元の姿に戻って部屋の右上へ寄り, 揺れながらスクリプトの合図を待ってから光を散らして消える
static void BabyElf_Death1(BabyElf* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      SetSpriteAnimation(p, MOTION(OM049_CREA_PREA, 0));
      p->palID = p->work[0];
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_23, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_23;
      } else {
        StartPaletteAnimation(PANIM_18, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_18;
      }
      EXIT_BODY(p);
      p->flags |= DISPLAY;
      p->mode[2]++;
      break;
    }
    case 1: {
      if ((u8)StepPaletteAnimation(p->palAnim) == ANIM_END) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      p->palID = 0;
      SetSpriteAnimation(p, MOTION(OM048_BABY_ELF, 0));
      if (p->work[0] == 0) {
        StartPaletteAnimation(PANIM_13, (GetEntityPaletteID(p) << 5) | 0x200);
        p->palAnim = PANIM_13;
      }
      p->work[2] = 160;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 dx, dy;
      dx = p->centerX;
      dx += PIXEL(78);
      dx += p->work[0] * PIXEL(20);
      dx -= p->pos.x;
      dy = p->roomBottom;
      dy -= PIXEL(100);
      dy += 40 << (p->work[0] * 8);
      dy -= p->pos.y;
      dx /= 64;
      dy /= 64;
      p->pos.x += dx;
      p->pos.y += dy;
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      if ((p->work[2] % 7) == 0) {
        // IDIOM(plus-minus-n)
        CreateBabyElfSparkle(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + (RANDOM(gRng) & 0x3FF), 0, 0);
      }
      if (p->work[0] == 0) {
        StepPaletteAnimation(p->palAnim);
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      p->work[3] = 0;
      (p->home).x = p->pos.x;
      (p->home).y = p->pos.y;
      VELOCITY(p)->x = 0;
      if (p->palAnim != 0) {
        RemovePaletteAnimation(p->palAnim);
        p->palAnim = 0;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      s32 x, y;
      p->work[3]++;
      VELOCITY(p)->x += PIXEL(3) / 8;
      x = (p->home).x;
      p->pos.x = x;
      y = (p->home).y;
      p->pos.y = y;
      if (p->work[0] == 0) {
        p->pos.x = x + SIN(VELOCITY(p)->x >> 8) * 10;
        p->pos.y = y + SIN((VELOCITY(p)->x >> 8) * 2) * 5;
      } else {
        p->pos.x = x + SIN(VELOCITY(p)->x >> 8) * -10;
        p->pos.y = y + SIN((VELOCITY(p)->x >> 8) * 2) * -5;
      }
      if (p->work[0] == 1) {
        if ((p->owner->work[1] != 0) && ((p->owner->actor)->signals & BOSS_SIGNAL_DEATH)) {
          p->mode[2]++;
        }
      } else if ((p->work[1] != 0) && ((p->actor)->signals & BOSS_SIGNAL_DEATH)) {
        p->mode[2]++;
      }
      p->work[2]--;
      if ((p->work[2] % 7) == 0) {
        // IDIOM(plus-minus-n)
        CreateBabyElfSparkle(p->pos.x - PIXEL(4) + (RANDOM(gRng) & 0x7FF), p->pos.y + (RANDOM(gRng) & 0x3FF), 0, 0x40);
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      u8 i;
      p->work[2]++;
      if (((p->work[2] % 3) == 0) && (p->work[2] < 80)) {
        u32 a = RANDOM(gRng) % 255;
        s32 r = (RANDOM(gRng) & 0x7F) + 128;
        CreateBabyElfSparkle(p->pos.x, p->pos.y, Q8_MUL(COS(a), r), Q8_MUL(SIN(a), r));
      }
      if (p->work[2] == 90) {
        PlaySound(SE_COPYX_MODE_CHANGE);
        p->flags &= ~DISPLAY;
        for (i = 0; i < 8; i += 2) {
          CreateBabyElfSparkle(p->pos.x, p->pos.y, COS(i * 32) * 2, SIN(i * 32) * 2);
        }
      }
      if (p->work[2] == 91) {
        for (i = 1; i < 8; i += 2) {
          CreateBabyElfSparkle(p->pos.x, p->pos.y, COS(i * 32) * 2, SIN(i * 32) * 2);
        }
      }
      if ((s8)p->work[2] < 0) {
        gStageRun.vm.active |= VM_FLAG1;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 8: {
      break;
    }
  }
}

static void nop_08046150(BabyElf* p);

// clang-format off
static const BabyElfFunc sBabyElfUpdates1[19] = {
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
    nop_08046150,
}; // 0x083625BC
// clang-format on

static void BabyElf_Appear(BabyElf* p);
static void BabyElf_Idle(BabyElf* p);
static void BabyElf_SwapSides(BabyElf* p);
static void BabyElf_ElvesSpark(BabyElf* p);
static void BabyElf_SparkReturn(BabyElf* p);
static void BabyElf_LoopShot(BabyElf* p);
static void BabyElf_ShiningVeil(BabyElf* p);
static void BabyElf_Merge(BabyElf* p);
static void BabyElf_Transform(BabyElf* p);
static void BabyElf_MergedHover(BabyElf* p);
static void BabyElf_Separate(BabyElf* p);
static void BabyElf_ReturnHome(BabyElf* p);
static void BabyElf_DoubleTyphoon(BabyElf* p);
static void BabyElf_DanceLeave(BabyElf* p);
static void BabyElf_DanceEnter(BabyElf* p);
static void BabyElf_DanceReturn(BabyElf* p);
static void BabyElf_SwingingSparkle(BabyElf* p);
static void BabyElf_FlyAway(BabyElf* p);
static void BabyElf_WarpOut(BabyElf* p);

// clang-format off
static const BabyElfFunc sBabyElfUpdates2[19] = {
    BabyElf_Appear,
    BabyElf_Idle,
    BabyElf_SwapSides,
    BabyElf_ElvesSpark,
    BabyElf_SparkReturn,
    BabyElf_LoopShot,
    BabyElf_ShiningVeil,
    BabyElf_Merge,
    BabyElf_Transform,
    BabyElf_MergedHover,
    BabyElf_Separate,
    BabyElf_ReturnHome,
    BabyElf_DoubleTyphoon,
    BabyElf_DanceLeave,
    BabyElf_DanceEnter,
    BabyElf_DanceReturn,
    BabyElf_SwingingSparkle,
    BabyElf_FlyAway,
    BabyElf_WarpOut,
}; // 0x08362608
// clang-format on

static void BabyElf_Death0(BabyElf* p);
static void BabyElf_Death1(BabyElf* p);

static const BabyElfFunc sBabyElfDeinitializers[2] = {
    BabyElf_Death0,
    BabyElf_Death1,
};  // 0x08362654

static const HitboxDef sBabyElfHitboxDefs[5] = {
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
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(30), PIXEL(30)},
           },
    [4] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(30), PIXEL(30)},
           },
};  // 0x0836265C

// [work[1] * 2 + (体力が 48 未満)][乱数]
static const u8 sBabyElfModes[4][16] = {
    {1, 1, 1,  1,  2, 2, 2,  2,  3,  3, 3, 3, 5,  5,  5,  5 },
    {1, 1, 2,  2,  3, 3, 5,  5,  7,  7, 7, 7, 7,  7,  7,  7 },
    {1, 1, 1,  2,  2, 2, 12, 12, 12, 3, 3, 3, 13, 13, 13, 13},
    {1, 2, 12, 12, 3, 3, 13, 13, 7,  7, 7, 7, 7,  7,  7,  7 },
};  // 0x083626D4

static const u8 sBabyElfInitModes[4] = {0, 0, 0, 0};  // 0x08362714
