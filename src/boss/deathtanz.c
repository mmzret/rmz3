#include "boss/deathtanz.h"

#include "boss.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "palette_animation.h"
#include "player.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/circle_window.h"
#include "vm.h"
#include "world.h"

typedef void (*DeathtanzFunc)(Deathtanz*);

static const u8 sDeathtanzModes[2][16];
static const HitboxDef sDeathtanzHitboxDefs[];
static const u8 sDeathtanzInitModes[2];
static const u8 sDeathtanzJumpLengths[16];
static const u8 sBodyShapes[14];

void CreateDeathtanzDancingScythe(Entity*, s32, s32, bool8);
void CreateDeathtanzRazorArm(Entity*, s32, s32, bool8);
void CreateDeathtanzRockBreakerShot(Entity*, s32, s32, u8, bool8);
void CreateDeathtanzSlashArc(s32, s32, u8, bool8);
void CreateDeathtanzTransformSparkle(s32, s32);
void CreateDeathtanzScytheShards(s32, s32);
static const Coords32 sDeathtanzExplosionCoords[2];
void CreateDeathtanzScythe(Entity*, s32, s32, bool8, bool8);

static void Deathtanz_Init(Deathtanz* p);
static void Deathtanz_Update(Deathtanz* p);
static void Deathtanz_Die(Deathtanz* p);

const BossRoutine gDeathtanzRoutine = {
    [ENTITY_INIT] = (void*)Deathtanz_Init,
    [ENTITY_UPDATE] = (void*)Deathtanz_Update,
    [ENTITY_DIE] = (void*)Deathtanz_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// *flags8 にビットを立てる, prevMode へのアクセスが不自然なのでそれを誤魔化すもの、 自然な形がわかったら削除したい
static inline void SetBits8(u8* flags8, u32 bits) {
  u32 v = *flags8 | bits;
  *flags8 = v;
}

// ゼロと自分が部屋の同じ側にいるかで表を選び, 乱数で次の技を決める, 同じ技は 2 回まで, EX 技は A ランク以上のときだけ
static void Deathtanz_ChooseNextMode(Deathtanz* p) {
  u32 side;
  u32 idx;
  side = p->pos.x < (p->home).x;
  if (pZero2->pos.x < (p->home).x) side ^= 1;
  do {
    idx = RANDOM(gRng) & 0xF;
  } while ((p->prevMode == sDeathtanzModes[side][idx] && p->repeatCount != 0) || (sDeathtanzModes[side][idx] == 17 && (gScore.total)->rank <= RANK_B));
  if (p->prevMode == sDeathtanzModes[side][idx]) {
    p->repeatCount++;
  } else {
    p->prevMode = sDeathtanzModes[side][idx];
    p->repeatCount = 0;
  }
  p->mode[1] = sDeathtanzModes[side][idx], p->mode[2] = 0;
}

static void Deathtanz_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Player* z = (Player*)body->opponent->owner;
  Deathtanz* p = (Deathtanz*)body->owner;

  if (body->hitStatus & BODY_STATUS_WHITE) {
    (p->hitFrom).x = z->pos.x;
    (p->hitFrom).y = z->pos.y;
    p->attackedFromRight = p->pos.x < z->pos.x;
  }
}

static bool8 Deathtanz_CheckDeath(Deathtanz* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    PlaySound(SE_DEATHTANZ_DEATH);
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    Deathtanz_Die(p);
    return TRUE;
  }

  return FALSE;
}

static void Deathtanz_Init(Deathtanz* p) {
  u32 mask = 0xFF;

  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sDeathtanzInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);

  ResetBossBody((void*)p, &sDeathtanzHitboxDefs[0], 64);
  HitboxBody_SetOnHit(Deathtanz_OnHit, &p->body);

  if (p->work[0] == 0) {
    LOAD_OBJECT_GRAPHIC(OM054_DEATHTANZ_ROCK);
    LOAD_OBJECT_GRAPHIC(OM055_DEATHTANZ_PROJECTILE);

    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
    // FAKEMATCH(staged-store)
    p->home.x = p->pos.x >> 8;
    p->home.x = ((p->home.x / 240) * PIXEL(240)) + PIXEL(120);
    p->home.y = p->pos.y;
    p->pendingFlip = FALSE;
    p->scythes = 3;
    SetBits8(&p->prevMode, mask);
    p->repeatCount = 0;
  }
  Deathtanz_Update(p);
}

static void nop_0804908c(Deathtanz* _);
static void Deathtanz_TryMakeFlinch(Deathtanz* p);

void Deathtanz_Transform(Deathtanz* p);
static void Deathtanz_Neutral(Deathtanz* p);
void Deathtanz_PrepareJump(Deathtanz* p);
static void Deathtanz_JumpAcross(Deathtanz* p);
static void Deathtanz_BackStab(Deathtanz* p);
void Deathtanz_FaceZero(Deathtanz* p);
static void Deathtanz_DancingScytheJump(Deathtanz* p);
static void Deathtanz_DancingScythe(Deathtanz* p);
static void Deathtanz_DancingScytheLand(Deathtanz* p);
static void Deathtanz_GuillotineJump(Deathtanz* p);
static void Deathtanz_GuillotineDrop(Deathtanz* p);
static void Deathtanz_GuillotineJumpAgain(Deathtanz* p);
static void Deathtanz_ThrowScythe1(Deathtanz* p);
static void Deathtanz_ThrowScythe2(Deathtanz* p);
static void Deathtanz_CatchScythes(Deathtanz* p);
static void Deathtanz_RazorArmStart(Deathtanz* p);
static void Deathtanz_RazorArm(Deathtanz* p);
void Deathtanz_RockBreaker(Deathtanz* p);
static void Deathtanz_RockBreakerSlash(Deathtanz* p);
static void Deathtanz_SlashedHalf(Deathtanz* p);
static void Deathtanz_KnockBackDamage(Deathtanz* p);

static void Deathtanz_Update(Deathtanz* p) {
  // clang-format off
  static const DeathtanzFunc sDeathtanzUpdates1[21] = {
      nop_0804908c,
      Deathtanz_TryMakeFlinch,
      Deathtanz_TryMakeFlinch,
      Deathtanz_TryMakeFlinch,
      Deathtanz_TryMakeFlinch,
      Deathtanz_TryMakeFlinch,
      Deathtanz_TryMakeFlinch,
      nop_0804908c,
      Deathtanz_TryMakeFlinch,
      Deathtanz_TryMakeFlinch,
      Deathtanz_TryMakeFlinch,
      Deathtanz_TryMakeFlinch,
      nop_0804908c,
      nop_0804908c,
      nop_0804908c,
      nop_0804908c,
      nop_0804908c,
      nop_0804908c,
      nop_0804908c,
      nop_0804908c,
      nop_0804908c,
  };
  // clang-format on

  // clang-format off
  static const DeathtanzFunc sDeathtanzUpdates2[21] = {
      Deathtanz_Transform,
      Deathtanz_Neutral,
      Deathtanz_PrepareJump,
      Deathtanz_JumpAcross,
      Deathtanz_BackStab,
      Deathtanz_FaceZero,
      Deathtanz_DancingScytheJump,
      Deathtanz_DancingScythe,
      Deathtanz_DancingScytheLand,
      Deathtanz_GuillotineJump,
      Deathtanz_GuillotineDrop,
      Deathtanz_GuillotineJumpAgain,
      Deathtanz_ThrowScythe1,
      Deathtanz_ThrowScythe2,
      Deathtanz_CatchScythes,
      Deathtanz_RazorArmStart,
      Deathtanz_RazorArm,
      Deathtanz_RockBreaker,
      Deathtanz_RockBreakerSlash,
      Deathtanz_SlashedHalf,
      Deathtanz_KnockBackDamage,
  };
  // clang-format on

  if (!Deathtanz_CheckDeath(p)) {
    (sDeathtanzUpdates1[p->mode[1]])(p);
    (sDeathtanzUpdates2[p->mode[1]])(p);
  }
}

static void Deathtanz_Death0(Deathtanz* p);
void Deathtanz_Death1(Deathtanz* p);

static void Deathtanz_Die(Deathtanz* p) {
  static const DeathtanzFunc sDeathtanzDeads[2] = {
      Deathtanz_Death0,
      Deathtanz_Death1,
  };
  (sDeathtanzDeads[p->mode[1]])(p);
}

static void nop_0804908c(Deathtanz* p) {}

static void Deathtanz_TryMakeFlinch(Deathtanz* p) {
  if ((p->body).status & BODY_STATUS_WHITE) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 20, p->mode[2] = 0;
    }
  }
}

// 戦闘開始時の変身演出, 円形ウィンドウを広げながら色を変えて変身し, スクリプトが終わったら待機に移る
// 残差は case 5/7/9 で円の半径に使う値 (r5) と CircleWindow のポインタ (r3) のレジスタ入れ替えのみ (+1 命令)
// Tier C (変数のスコープ, 宣言順, ポインタをフィールド経由にする) は試済
NON_MATCH void Deathtanz_Transform(Deathtanz* p) {
#ifdef NONMATCHING_C
  s32 r;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 6 && p->motion.duration == 1) {
        PlaySound(SE_DEATHTANZ_KIZANDEYARU);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      Coords32 c;
      CircleWindow* w;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 3));
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(32);
      w = (CircleWindow*)CreateCircleWindow(&c, CIRCLE_NORMAL, 0);
      p->link = (Entity*)w;
      if (w != NULL) {
        w->u.circle.color[0] = 16;
        w->u.circle.color[1] = 6;
        w->u.circle.color[2] = 24;
        w->u.circle.radius = 0;
      }
      p->work[2] = 30;
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      CircleWindow* w;
      r = VELOCITY(p)->x + (PIXEL(64) - VELOCITY(p)->x) / 16;
      VELOCITY(p)->x = r;
      w = (CircleWindow*)p->link;
      if (w != NULL) {
        w->u.circle.radius = r + (r / 8) * (p->work[2] & 1);
      }
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 4));
      StartPaletteAnimation(PANIM_41, (GetEntityPaletteID(p) << 5) | 0x200);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      CircleWindow* w;
      w = (CircleWindow*)p->link;
      r = VELOCITY(p)->x;
      if (w != NULL) {
        w->u.circle.radius = r + (r / 8) * (p->work[2] & 1);
      }
      p->work[2]--;
      StepPaletteAnimation(PANIM_41);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 8: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 5));
      RemovePaletteAnimation(PANIM_41);
      StartPaletteAnimation(PANIM_42, (GetEntityPaletteID(p) << 5) | 0x200);
      PlaySound(SE_COPYX_MODE_CHANGE);
      CreateDeathtanzTransformSparkle(p->pos.x, p->pos.y);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      CircleWindow* w;
      r = VELOCITY(p)->x + (-VELOCITY(p)->x) / 16;
      VELOCITY(p)->x = r;
      w = (CircleWindow*)p->link;
      if (w != NULL) {
        w->u.circle.radius = r + (r / 8) * (p->work[2] & 1);
      }
      p->work[2]--;
      StepPaletteAnimation(PANIM_42);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 10: {
      CircleWindow* w;
      w = (CircleWindow*)p->link;
      if (w != NULL) {
        w->u.circle.erase = TRUE;
      }
      RemovePaletteAnimation(PANIM_42);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Deathtanz_Transform.inc");
#endif
}

static void Deathtanz_Neutral(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[1]);
      if (p->pendingFlip) SET_FACING_2(p, !(p->flags & X_FLIP));
      p->pendingFlip = FALSE;
      p->work[2] = 8;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] == 0 && !((pZero2->body).status & BODY_STATUS_DEAD) && ((pZero2->body).hp != 0)) {
        Deathtanz_ChooseNextMode(p);
      }
      break;
    }
  }
}

// 部屋の中央を向いてしゃがみ, 乱数で跳び方を決める (壁へ跳ぶならダンシングサイズかギロチンドロップ, それ以外は JumpAcross)
// 残差は引いた jumpLength を 0 と比べる前の lsls #24 だけ (原典は QImode のまま比べている)
// 表を const なしで読む ((u8*)sDeathtanzJumpLengths) と比較は一致するが, 表の番地を読む位置が乱数の後へずれる (CielMinigame_Update, BabyElf_ChooseNextMode と同じ型), jumpLength を s8 にしても比較は残る
// Tier A (代入式の値で比べる, ローカル u8/s8/s32, 表を s8) は試済
// 追加で試済: 代入式を == 0 / ! で比べる, u8 / s8 / s32 のローカルに受けて書いてから比べる, 表を s8 (宣言と定義), if / else を逆に, どれも値は上位ビット 0 と扱われ lsls が付かない, case 0 の IS_BEHIND の所はもう一致している
// 表を const のまま引くと読み直しが合わない (const-table-reread, docs/memo/const-table-reread.md)
NON_MATCH void Deathtanz_PrepareJump(Deathtanz* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      s8 homeIsLeft;
      p->work[2] = 0;
      // FAKEMATCH(is-behind-temp): home が前にあるか
      homeIsLeft = p->pos.x > (p->home).x;
      if (IS_BEHIND(p, homeIsLeft)) {
        p->mode[2] = 2;
        break;
      }
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[4]);
      p->work[2] = 1;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 7));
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
      if (p->work[2] != 0) SET_FACING_2(p, !(p->flags & X_FLIP));
      p->jumpLength = sDeathtanzJumpLengths[RANDOM(gRng) & 0xF];
      if (p->jumpLength == 0) {
        Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[7]);
        SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 8));
      } else {
        Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[9]);
        SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 9));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        PlaySound(SE_DEATHTANZ_JUMP);
        if (p->jumpLength == 0) {
          if (RANDOM(gRng) & 1) {
            p->mode[1] = 6;
          } else {
            p->mode[1] = 9;
          }
        } else {
          p->mode[1] = 3;
        }
        p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Deathtanz_PrepareJump.inc");
#endif
}

// 部屋の反対側へ跳んで向こうの壁から jumpLength で決まる距離に着地し, 背後の近くにゼロがいればバックスタブに移る
static void Deathtanz_JumpAcross(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 tx, ofs;
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[12]);
      tx = PIXEL(p->jumpLength * 32 + 16);
      if (p->pos.x < (p->home).x) {
        ofs = tx - PIXEL(120);
        tx = (p->home).x - ofs;
      } else {
        ofs = tx - PIXEL(120);
        tx = (p->home).x + ofs;
      }
      VELOCITY(p)->x = (tx - p->pos.x) / (Sqrt(1560) * 2);
      VELOCITY(p)->y = -((Sqrt(1560) * 21) << 2) / 2;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 10));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.165);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[15]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.165);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > (p->home).y) {
        p->pos.y = (p->home).y;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[9]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (!(p->flags & X_FLIP) ? ((pZero2->pos.x - p->pos.x >= 0) && (pZero2->pos.x - p->pos.x < PIXEL(70))) : ((p->pos.x - pZero2->pos.x >= 0) && (p->pos.x - pZero2->pos.x < PIXEL(70)))) {
          p->mode[1] = 4;
        } else {
          p->mode[1] = 5;
        }
        p->mode[2] = 0;
      }
      break;
    }
  }
}

static void Deathtanz_BackStab(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 50));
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
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 51));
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
      s32 dx;
      PlaySound(SE_DEATHTANZ_BACK_STAB);
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[18]);
      dx = -(Sqrt(448) * 64);
      VELOCITY(p)->x = -dx;
      if (p->flags & X_FLIP) VELOCITY(p)->x = dx;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 52));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->pos.x += VELOCITY(p)->x;
      if (p->flags & X_FLIP) {
        VELOCITY(p)->x += PIXEL(0.25);
        if (VELOCITY(p)->x > 0) p->mode[2]++;
      } else {
        VELOCITY(p)->x -= PIXEL(0.25);
        if (VELOCITY(p)->x < 0) p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 53));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 5, p->mode[2] = 0;
      }
      break;
    }
  }
}

// ゼロに背を向けていたら振り向きアニメを再生してから待機に戻る
void Deathtanz_FaceZero(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      s8 zeroIsLeft;
      p->pendingFlip = FALSE;
      // FAKEMATCH(is-behind-temp): ゼロが前にいるか
      zeroIsLeft = p->pos.x > pZero2->pos.x;
      if (IS_BEHIND(p, zeroIsLeft)) {
        p->mode[1] = 1, p->mode[2] = 0;
        break;
      }
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[4]);
      p->pendingFlip = TRUE;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// ダンシングサイズの前半, 部屋の反対側の壁へ跳んで張り付く
static void Deathtanz_DancingScytheJump(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 tx;
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[15]);
      if (p->pos.x < (p->home).x) {
        SET_FACING_2(p, TRUE);
        tx = (p->home).x + PIXEL(84);
      } else {
        SET_FACING_2(p, FALSE);
        tx = (p->home).x - PIXEL(84);
      }
      UNK_COORD(p)->x = tx;
      p->work[2] = Sqrt(1638) + 16;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -(Sqrt(1638) * 25);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 10));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.1);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] <= 20) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[21]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 32));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.1);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      if (p->pos.x < (p->home).x) {
        p->pos.x = (p->home).x - PIXEL(84);
      } else {
        p->pos.x = (p->home).x + PIXEL(84);
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[24]);
      SET_FACING_2(p, !(p->flags & X_FLIP));
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 33));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 7, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 壁に張り付いたまま鎌を投げ, 戻ってきたら壁から飛び降りる
static void Deathtanz_DancingScythe(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[28]);
      p->scytheBack = FALSE;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 35));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 3 && p->work[2] == 0) {
        p->work[2] = 1;
        p->scythes &= ~(1 << 0);
        PlaySound(SE_DEATHTANZ_WALL_ATK);
        CreateDeathtanzDancingScythe((Entity*)p, p->pos.x + ((p->flags & X_FLIP) ? PIXEL(36) : -PIXEL(36)), p->pos.y - PIXEL(55), (p->flags & X_FLIP) != 0);
        Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[32]);
      }
      if (p->scytheBack) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->scythes |= (1 << 0);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 37));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 8, p->mode[2] = 0;
      }
      break;
    }
  }
}

// ダンシングサイズの後, 壁から部屋の反対側へ斜めに飛び降り, 床に着いたら待機に戻る
static void Deathtanz_DancingScytheLand(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[15]);
      VELOCITY(p)->x = -PIXEL(48);
      VELOCITY(p)->x /= Sqrt(1638);
      if (p->flags & X_FLIP) VELOCITY(p)->x = -VELOCITY(p)->x;
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.1);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > (p->home).y) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[9]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// ギロチンドロップの前半, 部屋の反対側の壁へ跳んで張り付く
static void Deathtanz_GuillotineJump(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 tx;
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[12]);
      p->guillotineAgain = FALSE;
      if (p->pos.x < (p->home).x) {
        SET_FACING_2(p, TRUE);
        tx = (p->home).x + PIXEL(84);
      } else {
        SET_FACING_2(p, FALSE);
        tx = (p->home).x - PIXEL(84);
      }
      UNK_COORD(p)->x = tx;
      p->work[2] = Sqrt(2129) + 16;
      VELOCITY(p)->x = (tx - p->pos.x) / p->work[2];
      VELOCITY(p)->y = -(Sqrt(2129) * 25);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 10));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.1);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[35]);
      SET_FACING_2(p, !(p->flags & X_FLIP));
      if (p->pos.x < (p->home).x) {
        p->pos.x = (p->home).x - PIXEL(84);
      } else {
        p->pos.x = (p->home).x + PIXEL(84);
      }
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 12));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 10, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 壁から部屋の中央付近の床へ鎌を振り下ろしながら飛び降りる, 1 回目なら反対の壁へ跳び直す
static void Deathtanz_GuillotineDrop(Deathtanz* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      s32 hx;
      PlaySound(SE_DEATHTANZ_WALL_ATK);
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[15]);
      hx = (p->home).x;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = hx - PIXEL(20);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(20) * 2 : 0;
      VELOCITY(p)->x -= p->pos.x;
      VELOCITY(p)->y = (p->home).y - p->pos.y;
      n = POW2(VELOCITY(p)->x >> 8);
      n += POW2(VELOCITY(p)->y >> 8);
      n = Sqrt(n) << 8;
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = (VELOCITY(p)->x << 8) / n;
      VELOCITY(p)->y = (VELOCITY(p)->y << 8) / n;
      VELOCITY(p)->x *= 8;
      VELOCITY(p)->y *= 8;
      p->work[2] = n / PIXEL(8);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      p->work[2]--;
      if (p->work[2] <= 23) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 38));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[2] == 0) {
        p->pos.x += VELOCITY(p)->x;
        p->pos.y += VELOCITY(p)->y;
        if (p->pos.y > (p->home).y) {
          p->pos.y = (p->home).y;
          p->work[2] = 1;
        }
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[sBodyShapes[p->motion.cmdIdx]]);
      break;
    }
    case 4: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[7]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->guillotineAgain) {
          p->mode[1] = 5, p->mode[2] = 0;
        } else {
          p->mode[1] = 11, p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

// ギロチンドロップの 1 回目の後, 床から反対の壁へ跳び直して 2 回目に移る
static void Deathtanz_GuillotineJumpAgain(Deathtanz* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      s32 hx, ty;
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[12]);
      hx = (p->home).x;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = hx - PIXEL(84);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(84) * 2 : 0;
      VELOCITY(p)->x -= p->pos.x;
      ty = (p->home).y - PIXEL(104);
      VELOCITY(p)->y = ty - p->pos.y;
      n = POW2(VELOCITY(p)->x >> 8);
      n += POW2(VELOCITY(p)->y >> 8);
      n = Sqrt(n) << 8;
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = (VELOCITY(p)->x << 8) / n;
      VELOCITY(p)->y = (VELOCITY(p)->y << 8) / n;
      VELOCITY(p)->x *= 8;
      VELOCITY(p)->y *= 8;
      p->work[2] = n / PIXEL(8);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 10));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[35]);
      SET_FACING_2(p, !(p->flags & X_FLIP));
      if (p->pos.x < (p->home).x) {
        p->pos.x = (p->home).x - PIXEL(84);
      } else {
        p->pos.x = (p->home).x + PIXEL(84);
      }
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 12));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->guillotineAgain = TRUE;
        p->mode[1] = 10, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 部屋の中央付近にいれば 1 本目の鎌を投げ, 少し待ってから 2 本目に移る
static void Deathtanz_ThrowScythe1(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx = p->pos.x - (p->home).x;
      if (!((dx >= -PIXEL(50)) && (dx <= PIXEL(50)))) {
        p->mode[1] = 2, p->mode[2] = 0;
        UpdateSpriteAnimation(p);
        break;
      }
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[60]);
      p->scytheBack = FALSE;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 13));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 6 && p->work[2] == 0) {
        s32 x;
        p->work[2] = 1;
        PlaySound(SE_DEATHTANZ_WALL_ATK);
        x = p->pos.x - PIXEL(55);
        if (p->flags & X_FLIP) x = p->pos.x + PIXEL(55);
        CreateDeathtanzScythe((Entity*)p, x, p->pos.y - PIXEL(50), (p->flags & X_FLIP) != 0, FALSE);
        p->scythes &= ~(1 << 1);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->work[2] = (RANDOM(gRng) & 1) * 18 + 60;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 14));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[1] = 13, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 2 本目の鎌を投げ, 鎌が戻ってくるまで待つ
static void Deathtanz_ThrowScythe2(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 15));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 5 && p->work[2] == 0) {
        s32 x;
        p->work[2] = 1;
        PlaySound(SE_DEATHTANZ_WALL_ATK);
        x = p->pos.x - PIXEL(55);
        if (p->flags & X_FLIP) x = p->pos.x + PIXEL(55);
        CreateDeathtanzScythe((Entity*)p, x, p->pos.y - PIXEL(50), (p->flags & X_FLIP) != 0, TRUE);
        p->scythes &= ~(1 << 0);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 16));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->scytheBack) {
        p->mode[1] = 14, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 戻ってきた 1 本目の鎌を受け取り, 2 本目も戻るのを待って受け取る
static void Deathtanz_CatchScythes(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      p->scythes |= (1 << 1);
      p->scytheBack = FALSE;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 17));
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
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[62]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 19));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->scytheBack) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      p->scythes |= (1 << 0);
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[60]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 21));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 5, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 鎌を伸ばす構えをとってからレイザーアームに移る
static void Deathtanz_RazorArmStart(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_DEATHTANZ_JUMP);
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[1]);
      p->scytheBack = FALSE;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 22));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 16, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 鎌を横に伸ばして壁まで飛ばし, 引き戻したら振り向きに移る
static void Deathtanz_RazorArm(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 x;
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[65]);
      x = p->pos.x - PIXEL(8);
      if (p->flags & X_FLIP) x = p->pos.x + PIXEL(8);
      CreateDeathtanzRazorArm((Entity*)p, x, p->pos.y - PIXEL(38), (p->flags & X_FLIP) != 0);
      p->scythes &= ~(1 << 0);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 24));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->scytheBack) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->scythes |= (1 << 0);
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 26));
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
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 27));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 5, p->mode[2] = 0;
      }
      break;
    }
  }
}

// EX 技ロックブレイカーの前半, ゼロの方を向いて天井へ 3 発撃って岩を落とし, 岩を斬る後半に移る
// 残差は 1 命令: ゼロが右かの比較を r1 で作って r4 に写す adds r4, r1 が無い (zeroIsRight を s32 にすると r4 には載るが写しが消える, bool8 だと写しは出るが home.x とレジスタが入れ替わる)
// 解消済み: 向きの判定は (X_FLIP) ? zeroIsRight : !zeroIsRight で両側 cmp #0 になる, case 6 を > 2 なら ++ の順にすると case 1 / 3 がまとめられなくなる, 試済: home.x を局所変数に, 宣言の順, 未: s8 / u8 の zeroIsRight
NON_MATCH void Deathtanz_RockBreaker(Deathtanz* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      s32 zeroIsRight;
      s32 dx;
      p->rockHp = 3;
      p->work[2] = 0;
      zeroIsRight = p->pos.x < pZero2->pos.x;
      dx = p->pos.x - (p->home).x;
      if (!((dx >= -PIXEL(40)) && (dx <= PIXEL(40))) && zeroIsRight != (p->pos.x < (p->home).x)) {
        p->mode[1] = 1, p->mode[2] = 1, p->work[2] = 1;
        UpdateSpriteAnimation(p);
        break;
      }
      if ((p->flags & X_FLIP) ? zeroIsRight : !zeroIsRight) {
        p->mode[2] = 2;
        break;
      }
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[4]);
      p->work[2] = 1;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 7));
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
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[68]);
      if (p->work[2] != 0) SET_FACING_2(p, !(p->flags & X_FLIP));
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 39));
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
      PlaySound(SE_DEATHTANZ_EX);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      CreateDeathtanzRockBreakerShot((Entity*)p, p->pos.x, p->pos.y - PIXEL(73), p->work[2], (p->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 41));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2]++;
        if (p->work[2] > 2) {
          p->mode[2]++;
        } else {
          p->mode[2] = 5;
        }
      }
      break;
    }
    case 7: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 42));
      p->work[2] = 90;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->work[2] == 0) {
        p->mode[1] = 18, p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Deathtanz_RockBreaker.inc");
#endif
}

// EX 技ロックブレイカーの後半, 落とした岩を 3 回斬って砕く
static void Deathtanz_RockBreakerSlash(Deathtanz* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sDeathtanzHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 43));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 4 && p->work[2] == 0) {
        PlaySound(SE_DEATHTANZ_WALL_ATK);
        p->rockHp = 2;
        CreateDeathtanzSlashArc(p->pos.x, p->pos.y, 0, (p->flags & X_FLIP) != 0);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 45));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 4 && p->work[2] == 0) {
        p->rockHp = 1;
        PlaySound(SE_DEATHTANZ_WALL_ATK);
        CreateDeathtanzSlashArc(p->pos.x, p->pos.y, 1, (p->flags & X_FLIP) != 0);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 47));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->motion.cmdIdx == 4 && p->work[2] == 0) {
        p->rockHp = 0;
        PlaySound(SE_DEATHTANZ_WALL_ATK);
        CreateDeathtanzSlashArc(p->pos.x, p->pos.y, 0, (p->flags & X_FLIP) != 0);
      }
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 49));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 5, p->mode[2] = 0;
      }
      break;
    }
  }
}

// リコイルロッドで叩かれて, 叩いたゼロと反対の向きへ吹き飛ぶ, 着地したら振り向きに移る
static void Deathtanz_KnockBackDamage(Deathtanz* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      s32 y;
      PlaySound(SE_DEATHTANZ_STUN);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 54));
      VELOCITY(p)->x = p->pos.x - (p->hitFrom).x;
      y = p->pos.y - PIXEL(48);
      VELOCITY(p)->y = y - (p->hitFrom).y;
      n = POW2(VELOCITY(p)->x >> 8);
      n += POW2(VELOCITY(p)->y >> 8);
      n = Sqrt(n) << 8;
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = (VELOCITY(p)->x << 8) / n;
      VELOCITY(p)->y = (VELOCITY(p)->y << 8) / n;
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(4.5));
      VELOCITY(p)->y = Q8_MUL(VELOCITY(p)->y, Q8(4.5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      if (p->pos.x > (p->home).x + PIXEL(80)) {
        p->pos.x = (p->home).x + PIXEL(80);
      } else if (p->pos.x < (p->home).x - PIXEL(80)) {
        p->pos.x = (p->home).x - PIXEL(80);
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) {
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0) {
          p->pos.y += n;
          p->mode[1] = 5, p->mode[2] = 0;
        }
      } else {
        n = Collision_PushOutDown(p->pos.x, p->pos.y - PIXEL(32));
        if (n < 0) {
          p->pos.y += n;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 斬撃で倒されたときに分かれた体の片割れ (work[0] == 1), 滑って止まり, 本体が消えると一緒に消える
static void Deathtanz_SlashedHalf(Deathtanz* p) {
  Deathtanz* q = (Deathtanz*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = q->uniqueID;
      EXIT_BODY(p);
      SET_FACING_2(p, (q->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 57));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, p->work[3] ? Q8(0.961) : Q8(0.98));
      _FUN_0801779c(p);
      if (q->mode[0] == ENTITY_EXIT) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_BOSS_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 倒されたときの演出, 手に持っていた鎌を壊し, スクリプトの合図で爆発する
static void Deathtanz_Death0(Deathtanz* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      bool32 broke = FALSE;
      if (p->scythes & (1 << 0)) {
        broke = TRUE;
        // FAKEMATCH(plus-minus-n)
        c.x = p->pos.x + PIXEL(1) - PIXEL(43);
        c.x += (p->flags & X_FLIP) ? PIXEL(43) * 2 : 0;
        c.y = p->pos.y - PIXEL(25);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        CreateDeathtanzScytheShards(c.x, c.y);
      }
      if (p->scythes & (1 << 1)) {
        broke = TRUE;
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(76);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        CreateDeathtanzScytheShards(c.x, c.y);
      }
      if (broke) PlaySound(SE_ENEMY_EXPLODE);
      EXIT_BODY(p);
      EnableSpriteAnimation_Normal(p);
      SetSpriteTableChara(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->work[2] = 80;
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 55));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->link = CreateBossExplosion((Entity*)p, (Coords32*)&sDeathtanzExplosionCoords[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((p->link)->mode[0] >= 2) {
        gStageRun.vm.active |= VM_FLAG1;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      break;
    }
  }
}

// 斬撃で倒されたときの演出, 体を上下に分けて片割れ (SlashedHalf) を作り, 自分は逆向きに滑ってからスクリプトの合図で爆発する
void Deathtanz_Death1(Deathtanz* p) {
  Coords32 c;
  bool16 n;
  switch (p->mode[2]) {
    case 0: {
      Deathtanz* q;
      n = FALSE;
      if (p->scythes & (1 << 0)) {
        n = TRUE;
        // FAKEMATCH(plus-minus-n)
        c.x = p->pos.x + PIXEL(1) - PIXEL(43);
        c.x += (p->flags & X_FLIP) ? PIXEL(43) * 2 : 0;
        c.y = p->pos.y - PIXEL(25);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        CreateDeathtanzScytheShards(c.x, c.y);
      }
      if (p->scythes & (1 << 1)) {
        n = TRUE;
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(76);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        CreateDeathtanzScytheShards(c.x, c.y);
      }
      if (n) PlaySound(SE_ENEMY_EXPLODE);
      PlaySound(SE_LIGHT);
      n = p->attackedFromRight;
      q = AllocEntityLast(gBossHeaderPtr);
      if (q != NULL) {
        INIT_BOSS_ROUTINE(q, BOSS_DEATHTANZ);
        q->pos.x = p->pos.x;
        q->pos.y = p->pos.y;
        // FAKEMATCH(plus-minus-n)
        VELOCITY(q)->x = PIXEL(1);
        VELOCITY(q)->x -= n * PIXEL(2);
        q->owner = (Entity*)p;
        q->work[0] = 1;
        q->work[3] = ((p->flags & X_FLIP) != 0) ^ n;
      }
      SetSpriteAnimation(p, MOTION(CM167_DEATHTANZ, 56));
      EXIT_BODY(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(1);
      VELOCITY(p)->x -= n * PIXEL(2);
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(32);
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), n);
      p->work[2] = 50;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      u8 right;
      p->pos.x += VELOCITY(p)->x;
      // FAKEMATCH(is-behind-temp): 後ろから被弾したか
      right = p->attackedFromRight;
      if (IS_BEHIND(p, right)) {
        VELOCITY(p)->x = Q8_MUL(Q8(0.98), VELOCITY(p)->x);
      } else {
        VELOCITY(p)->x = Q8_MUL(Q8(0.961), VELOCITY(p)->x);
      }
      p->work[2]--;
      if ((p->actor)->signals & BOSS_SIGNAL_DEATH) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->link = CreateBossExplosion((Entity*)p, (Coords32*)&sDeathtanzExplosionCoords[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if ((p->link)->mode[0] >= 2) {
        gStageRun.vm.active |= VM_FLAG1;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      break;
    }
  }
}

static const HitboxDef sDeathtanzHitboxDefs[71] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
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
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-1), PIXEL(-43), PIXEL(36), PIXEL(31)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-6), PIXEL(-21), PIXEL(52), PIXEL(36)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-3), PIXEL(-29), PIXEL(19), PIXEL(59)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-32), PIXEL(23), PIXEL(62)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-42), PIXEL(73), PIXEL(25)},
           },
    [6] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-32), PIXEL(23), PIXEL(62)},
           },
    [7] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-9), PIXEL(-26), PIXEL(47), PIXEL(55)},
           },
    [8] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-8), PIXEL(-21), PIXEL(40), PIXEL(36)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-5), PIXEL(-52), PIXEL(44), PIXEL(26)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-11), PIXEL(-19), PIXEL(47), PIXEL(39)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-2), PIXEL(-28), PIXEL(28), PIXEL(58)},
           },
    [12] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-12), PIXEL(-51), PIXEL(26), PIXEL(20)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(2), PIXEL(-42), PIXEL(19), PIXEL(81)},
           },
    [14] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(2), PIXEL(-43), PIXEL(19), PIXEL(81)},
           },
    [15] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-4), PIXEL(-42), PIXEL(27), PIXEL(81)},
           },
    [16] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-18), PIXEL(-46), PIXEL(26), PIXEL(20)},
           },
    [17] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-4), PIXEL(-42), PIXEL(27), PIXEL(81)},
           },
    [18] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 4,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-3), PIXEL(-28), PIXEL(36), PIXEL(51)},
           },
    [19] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 4,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(31), PIXEL(-27), PIXEL(52), PIXEL(15)},
           },
    [20] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-27), PIXEL(21), PIXEL(53)},
           },
    [21] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-6), PIXEL(-43), PIXEL(27), PIXEL(68)},
           },
    [22] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(10), PIXEL(-64), PIXEL(36), PIXEL(27)},
           },
    [23] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-3), PIXEL(-42), PIXEL(20), PIXEL(76)},
           },
    [24] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(7), PIXEL(-43), PIXEL(27), PIXEL(68)},
           },
    [25] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-12), PIXEL(-28), PIXEL(36), PIXEL(16)},
           },
    [26] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 1,
           range : {PIXEL(9), PIXEL(-21), PIXEL(18), PIXEL(41)},
           },
    [27] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-6), PIXEL(-47), PIXEL(20), PIXEL(49)},
           },
    [28] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(7), PIXEL(-43), PIXEL(27), PIXEL(68)},
           },
    [29] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-12), PIXEL(-44), PIXEL(36), PIXEL(16)},
           },
    [30] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 1,
           range : {PIXEL(9), PIXEL(-21), PIXEL(18), PIXEL(41)},
           },
    [31] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-6), PIXEL(-47), PIXEL(20), PIXEL(49)},
           },
    [32] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(7), PIXEL(-43), PIXEL(27), PIXEL(68)},
           },
    [33] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 1,
           range : {PIXEL(9), PIXEL(-21), PIXEL(18), PIXEL(41)},
           },
    [34] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-6), PIXEL(-47), PIXEL(20), PIXEL(49)},
           },
    [35] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(10), PIXEL(-38), PIXEL(16), PIXEL(72)},
           },
    [36] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-5), PIXEL(-27), PIXEL(44), PIXEL(16)},
           },
    [37] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 1,
           range : {PIXEL(-2), PIXEL(-54), PIXEL(21), PIXEL(31)},
           },
    [38] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(10), PIXEL(-25), PIXEL(17), PIXEL(46)},
           },
    [39] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-44), PIXEL(16), PIXEL(86)},
           },
    [40] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-11), PIXEL(-54), PIXEL(44), PIXEL(16)},
           },
    [41] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(1), PIXEL(-44), PIXEL(17), PIXEL(86)},
           },
    [42] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-44), PIXEL(16), PIXEL(86)},
           },
    [43] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-7), PIXEL(-48), PIXEL(44), PIXEL(16)},
           },
    [44] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(1), PIXEL(-44), PIXEL(17), PIXEL(86)},
           },
    [45] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-44), PIXEL(16), PIXEL(86)},
           },
    [46] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(33), PIXEL(-83), PIXEL(11), PIXEL(51)},
           },
    [47] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(1), PIXEL(-44), PIXEL(17), PIXEL(86)},
           },
    [48] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-4), PIXEL(-38), PIXEL(16), PIXEL(86)},
           },
    [49] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(3), PIXEL(-90), PIXEL(54), PIXEL(52)},
           },
    [50] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-4), PIXEL(-38), PIXEL(16), PIXEL(86)},
           },
    [51] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-4), PIXEL(-38), PIXEL(16), PIXEL(86)},
           },
    [52] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-51), PIXEL(-90), PIXEL(54), PIXEL(52)},
           },
    [53] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-4), PIXEL(-38), PIXEL(16), PIXEL(86)},
           },
    [54] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-4), PIXEL(-38), PIXEL(16), PIXEL(86)},
           },
    [55] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-51), PIXEL(-38), PIXEL(54), PIXEL(52)},
           },
    [56] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-4), PIXEL(-38), PIXEL(16), PIXEL(86)},
           },
    [57] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-4), PIXEL(-38), PIXEL(16), PIXEL(86)},
           },
    [58] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-28), PIXEL(-23), PIXEL(8), PIXEL(52)},
           },
    [59] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-4), PIXEL(-38), PIXEL(16), PIXEL(86)},
           },
    [60] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-11), PIXEL(-31), PIXEL(36), PIXEL(64)},
           },
    [61] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-12), PIXEL(-28), PIXEL(19), PIXEL(59)},
           },
    [62] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(5), PIXEL(-49), PIXEL(30), PIXEL(27)},
           },
    [63] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-3), PIXEL(-18), PIXEL(58), PIXEL(38)},
           },
    [64] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-12), PIXEL(-28), PIXEL(19), PIXEL(59)},
           },
    [65] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-10), PIXEL(46), PIXEL(24)},
           },
    [66] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-33), PIXEL(15), PIXEL(69)},
           },
    [67] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-3), PIXEL(-29), PIXEL(19), PIXEL(59)},
           },
    [68] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 2,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-16), PIXEL(50), PIXEL(35)},
           },
    [69] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-35), PIXEL(17), PIXEL(72)},
           },
    [70] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x05,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-26), PIXEL(25), PIXEL(55)},
           },
};  // 0x083627DC

// 次に出す技を乱数で引く表, [0]: ゼロと同じ側の半分にいる, [1]: 反対側にいる
static const u8 sDeathtanzModes[2][16] = {
    {2, 2, 2, 2, 2, 2, 2,  2,  12, 12, 12, 12, 17, 17, 17, 17},
    {2, 2, 2, 2, 2, 2, 12, 12, 15, 15, 15, 15, 17, 17, 17, 17},
};

static const u8 sDeathtanzInitModes[2] = {0, 19};

static const u8 sDeathtanzJumpLengths[16] = {
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    1,
    1,
    1,
    1,
    2,
    2,
    3,
    3,
};  // 0x08362EA6

static const u8 sBodyShapes[14] = {
    39,
    39,
    42,
    42,
    45,
    45,
    48,
    51,
    54,
    57,
    57,
    57,
    57,
    0,
};  // 0x08362EB6

static const Coords32 sDeathtanzExplosionCoords[2] = {
    {PIXEL(0), -PIXEL(35)},
    {PIXEL(0), -PIXEL(35)},
};  // 0x08362EC4
