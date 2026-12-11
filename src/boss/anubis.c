#include "boss/anubis.h"

#include "boss.h"
#include "element.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "random.h"
#include "score.h"
#include "sound.h"
#include "stage/twilight_desert.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world_collision.h"

typedef void (*AnubisFunc)(Anubis*);

static const AnubisFunc sAnubisUpdates1[11];
static const AnubisFunc sAnubisUpdates2[11];
static const AnubisFunc sAnubisDeads[2];
static const HitboxDef sAnubisHitboxDefs[3];
static const Coords32 sAnubisElementCoord;
static const Coords32 sAnubisExplosionCoords[2];
static const u8 sAnubisCoffinCounts[2][8];
static const u8 sAnubisInitModes[4];
static const u8 sAnubisAttacksNoSummon[4];
static const u8 sAnubisAttacks[5];

static void Anubis_Update(Anubis*);
static void Anubis_Die(Anubis*);

void CreateAnubisCoffins(Entity*, bool8);
void CreateAnubisCoffinHalves(Entity*);
void CreateAnubisRod(Entity*);
void CreatePantheonZombie(Anubis*, s32, s32);

// 浮いたままゆっくり上下に揺れる
static void Anubis_Hover(Anubis* p) {
  p->hoverPhase += 512;
  p->pos.y = p->hoverY;
  p->pos.y += gSineTable[p->hoverPhase >> 8] << 2;
}

// 攻撃を受けたときに相手が左右どちらにいたかを記録する
static void Anubis_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Entity* q = (Entity*)body->opponent->owner;
  Anubis* p = (Anubis*)body->owner;
  if (body->hitStatus & BODY_STATUS_WHITE) {
    p->attackedFromRight = p->pos.x < q->pos.x;
  }
}

// 倒されたら杖の音を止め, 砂の地形を平らに戻す
static bool8 Anubis_CheckDeath(Anubis* p) {
  if ((((p->body).status & BODY_STATUS_DEAD) || ((p->body).hp == 0)) && !(gStageRun.missionStatus & MISSION_PLAYER_DEAD)) {
    if (p->se != -1) {
      StopSound(p->se);
      p->se = -1;
    }
    if (p->sandShape) {
      p->sandShape = 0;
      TwilightDesert_ShiftSand(0);
    }
    SET_BOSS_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    Anubis_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void Anubis_Init(Anubis* p) {
  SET_BOSS_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sAnubisInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  ResetBossBody((void*)p, &sAnubisHitboxDefs[0], 64);
  HitboxBody_SetOnHit(Anubis_OnHit, &p->body);
  p->elfx = NULL;
  if (p->work[0] != 1) {
    // FAKEMATCH(staged-store)
    (p->arena).x = p->pos.x >> 8;
    (p->arena).x = ((p->arena).x / 240) * PIXEL(240) + PIXEL(120);
    (p->arena).y = p->pos.y >> 8;
    (p->arena).y = ((p->arena).y / 160 + 1) * PIXEL(160);
    p->signals = 0;
    p->hoverPhase = 0;
    p->zeroHurtTimer = 0;
    p->pzombieCount = 0;
    p->sinkCheckHp = 64;
    p->sandShape = 0;
    p->sandShiftCooldown = 0;
    LOAD_OBJECT_GRAPHIC(OM073_ANUBIS_ROD);
    LOAD_OBJECT_GRAPHIC(OM074_ANUBIS_SAND);
    p->se = -1;
    p->isFirstAttack = TRUE;
  }
  Anubis_Update(p);
}

// ひるんだら属性の演出を付け, ゼロがダメージを受けてからの時間を数える
static void Anubis_Update(Anubis* p) {
  if (p->elfx != NULL) {
    if (Element_IsEffectDone(p->elfx)) {
      p->elfx = NULL;
    }
  } else if ((p->body).status & BODY_STATUS_WHITE) {
    p->elfx = Element_ApplyEffect(20, (HitboxEntity*)p, &sAnubisElementCoord);
  }
  if (p->zeroHurtTimer) {
    p->zeroHurtTimer--;
  } else if ((pZero2->body).status & BODY_STATUS_WHITE) {
    p->zeroHurtTimer = 96;
  }
  if (!Anubis_CheckDeath(p)) {
    (sAnubisUpdates1[p->mode[1]])(p);
    (sAnubisUpdates2[p->mode[1]])(p);
  }
}

static void Anubis_Die(Anubis* p) { (sAnubisDeads[p->mode[1]])(p); }

static void nop_080503c8(Anubis* _) {}

// 登場演出, 棺に入って降りてきて棺を開け, 杖を出してスクリプトの合図で構え, イベントが終わったら戦闘を始める
static void Anubis_Appear(Anubis* p) {
  s32 dy;
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      if (p->work[0] == 0) {
        LOAD_OBJECT_GRAPHIC(OM075_ANUBIS_COFFIN);
        p->pos.y = (p->arena).y - PIXEL(192);
        SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 12));
        dy = (p->arena).y - PIXEL(118);
        dy -= p->pos.y;
        VELOCITY(p)->y = Sqrt(dy / 4) << 3;
        CreateAnubisCoffinHalves((Entity*)p);
        p->work[2] = 16;
        p->mode[2]++;
      } else {
        p->pos.y = (p->arena).y - PIXEL(118);
        p->hoverY = p->pos.y;
        p->mode[2] = 6;
        break;
      }
      FALLTHROUGH;
    }
    case 1: {
      dy = VELOCITY(p)->y;
      if (dy < 0) {
        if (--p->work[2] == 0) {
          p->flags |= DISPLAY;
          p->signals |= ANUBIS_OPEN_COFFIN;
          p->mode[2]++;
        }
      } else {
        p->pos.y += dy;
        VELOCITY(p)->y = dy - PIXEL(0.032);
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->hoverY = p->pos.y;
      p->work[2] = 100;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 13));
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
      p->flags |= DISPLAY;
      CreateAnubisRod((Entity*)p);
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      Anubis_Hover(p);
      if ((p->actor)->signals & BOSS_SIGNAL_INTRO) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 8: {
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[2]++;
      }
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      Anubis_Hover(p);
      if (!(gStageRun.vm.active & VM_ACTIVE)) {
        Hitbox_SetDefs(&p->body, &sAnubisHitboxDefs[1]);
        p->mode[1] = 1, p->mode[2] = 1;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 浮いて待ち, HP が 16 減ったら砂に潜るか地形を変え, 時間が来たら次の攻撃を選ぶ
static void Anubis_ChooseNextMode(Anubis* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sAnubisHitboxDefs[1]);
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2] = 48;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      p->work[2]--;
      if (p->sinkCheckHp - (p->body).hp >= 16) {
        if (p->sandShape) {
          p->mode[1] = 10, p->mode[2] = 0;
        } else {
          p->mode[1] = 5, p->mode[2] = 0;
        }
      }
      if ((p->work[2] == 0) && !((pZero2->body).status & BODY_STATUS_DEAD) && ((pZero2->body).hp != 0)) {
        if (p->isFirstAttack) {
          p->isFirstAttack = FALSE;
          p->mode[1] = 2, p->mode[2] = 0;
        } else {
          u8 i;
          if (p->pzombieCount >= 3) {
            do {
              if ((gScore.total)->rank >= RANK_A) {
                i = RANDOM(gRng) & 3;
              } else {
                i = RANDOM(gRng) % 3;
              }
            } while (p->sandShiftCooldown != 0 && sAnubisAttacksNoSummon[i] == 10);
            if (p->sandShiftCooldown != 0) {
              p->sandShiftCooldown--;
            }
            p->mode[1] = sAnubisAttacksNoSummon[i], p->mode[2] = 0;
          } else {
            do {
              if ((gScore.total)->rank >= RANK_A) {
                i = RANDOM(gRng) % 5;
              } else {
                i = RANDOM(gRng) & 3;
              }
            } while (p->sandShiftCooldown != 0 && sAnubisAttacks[i] == 10);
            if (p->sandShiftCooldown != 0) {
              p->sandShiftCooldown--;
            }
            p->mode[1] = sAnubisAttacks[i], p->mode[2] = 0;
          }
        }
      }
      Anubis_Hover(p);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 杖を投げて宙で回させ, 自分は向いている方へ画面の外まで飛んでいく
static void Anubis_SpinningCane(Anubis* p) {
  switch (p->mode[2]) {
    case 0: {
      p->se = PlaySound(SE_ANUBIS_BOOMERANG);
      p->signals |= ANUBIS_THROW_ROD;
      p->signals &= ~ANUBIS_CALL_ROD;
      p->signals &= ~ANUBIS_WAIT_ROD;
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->motion).cmdIdx == 3) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->signals &= ~ANUBIS_THROW_ROD;
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(2);
      VELOCITY(p)->x -= (p->flags & X_FLIP) ? PIXEL(2) * 2 : 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 画面の外で待ってから反対側から減速しながら戻り, 宙で回していた杖を呼び戻す
static void Anubis_RecallCane(Anubis* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 60;
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      s32 n;
      p->signals |= ANUBIS_CALL_ROD;
      n = Sqrt(1664);
      p->work[2] = n;
      VELOCITY(p)->x = n << 4;
      SET_FACING_2(p, !(p->flags & X_FLIP));
      if (p->flags & X_FLIP) {
        p->pos.x = (p->arena).x - PIXEL(152);
        UNK_COORD(p)->x = -PIXEL(0.063);
      } else {
        p->pos.x = (p->arena).x + PIXEL(152);
        VELOCITY(p)->x = -VELOCITY(p)->x;
        UNK_COORD(p)->x = PIXEL(0.063);
      }
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x += UNK_COORD(p)->x;
      Anubis_Hover(p);
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      Anubis_Hover(p);
      UpdateSpriteAnimation(p);
      if (!(p->signals & ANUBIS_CALL_ROD)) {
        if (p->se != -1) {
          StopSound(p->se);
          p->se = -1;
        }
        p->mode[1] = 1, p->mode[2] = 1;
      }
      break;
    }
  }
}

// EX 技, 杖を投げて地面を這わせ, 戻ってくるまで浮いて待つ
static void Anubis_SpinCrawler(Anubis* p) {
  switch (p->mode[2]) {
    case 0: {
      p->se = PlaySound(SE_ANUBIS_BOOMERANG);
      p->signals |= ANUBIS_SPIN_ROD;
      p->signals |= ANUBIS_WAIT_ROD;
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 2));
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
      p->signals &= ~ANUBIS_SPIN_ROD;
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      Anubis_Hover(p);
      UpdateSpriteAnimation(p);
      if (!(p->signals & ANUBIS_WAIT_ROD)) {
        if (p->se != -1) {
          StopSound(p->se);
          p->se = -1;
        }
        p->mode[1] = 1, p->mode[2] = 1;
      }
      break;
    }
  }
}

// 砂が平らなら砂に潜って Pantheon Zombie を崩す, 地形を変えた後なら潜らずにすぐ次の行動を選び直す
static void Anubis_SinkIntoSand(Anubis* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->sandShape) {
        UpdateSpriteAnimation(p);
        p->mode[1] = 1, p->mode[2] = 2;
        p->work[2] = 2;
        break;
      }
      Hitbox_SetDefs(&p->body, &sAnubisHitboxDefs[0]);
      p->signals |= ANUBIS_CRUMBLE_ZOMBIES;
      p->signals |= ANUBIS_IN_SAND;
      p->signals &= ~ANUBIS_EMERGE;
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->signals &= ~ANUBIS_CRUMBLE_ZOMBIES;
        p->mode[1] = 6, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 砂に潜ったまま, 棺を何組か続けて出してゼロを挟もうとする
static void Anubis_SummonCoffins(Anubis* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      LOAD_OBJECT_GRAPHIC(OM075_ANUBIS_COFFIN);
      p->work[2] = sAnubisCoffinCounts[(p->body).hp < 32][RANDOM(gRng) & 7];
      p->work[3] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[3] == 0) {
        p->work[3] = 96;
        p->work[2]--;
        if (p->work[2] == 0) {
          p->mode[1] = 7, p->mode[2] = 0;
        } else {
          p->mode[2] = 1;
        }
        PlaySound(SE_UNK_55);
        CreateAnubisCoffins((Entity*)p, p->work[2] == 0);
      }
      break;
    }
  }
}

// 棺の攻撃が終わったらしばらく待って杖と一緒に砂から出てくる
static void Anubis_Emerge(Anubis* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 96;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->signals &= ~ANUBIS_IN_SAND;
      p->signals |= ANUBIS_EMERGE;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 14));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->sinkCheckHp = (p->body).hp;
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 杖を掲げ, ゼロの近くの床に Pantheon Zombie を 1, 2 体呼び出す
void Anubis_SummonZombies(Anubis* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_ANUBIS_MAGIC);
      p->work[2] = 60;
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 3));
      p->signals |= ANUBIS_RAISE_ROD;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        s32 i, n;
        LOAD_OBJECT_GRAPHIC(OM076_PANTHEON_ZOMBIE);
        n = (RANDOM(gRng) & 1) + 1;
        for (i = 0; i < n; i++) {
          // ゼロの 50 ドット左から, 1 体ごとに 100 ドットずつ右へずらす
          s32 x = pZero2->pos.x;
          x -= PIXEL(50);
          x += i * PIXEL(100);
          if (x < (p->arena).x - PIXEL(112)) x = (p->arena).x - PIXEL(112);
          if (x > (p->arena).x + PIXEL(112)) x = (p->arena).x + PIXEL(112);
          CreatePantheonZombie(p, x, Collision_FindFloorY(x, p->pos.y));
        }
        PlaySound(SE_UNK_55);
      }
      UpdateSpriteAnimation(p);
      if (!(p->signals & ANUBIS_RAISE_ROD)) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 斬られて分かれた体の片割れ, 減速しながら滑り, 本体が消えたら一緒に消える
static void Anubis_SlashedHalf(Anubis* p) {
  Anubis* q = (Anubis*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = q->uniqueID;
      EXIT_BODY(p);
      SET_FACING_2(p, (q->flags & X_FLIP) != 0);
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 7));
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

// Pantheon Zombie を崩し, 砂が平らなら 3 種類の地形のどれかに, そうでなければ平らに戻す
static void Anubis_ShiftSand(Anubis* p) {
  switch (p->mode[2]) {
    case 0: {
      PlaySound(SE_ANUBIS_MAGIC);
      p->sandShiftCooldown = 2;
      p->signals |= ANUBIS_CRUMBLE_ZOMBIES;
      p->work[2] = 30;
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (p->sandShape) {
        p->sandShape = 0;
      } else {
        p->sandShape = (RANDOM(gRng) % 3) + 1;
      }
      TwilightDesert_ShiftSand(p->sandShape);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (!TwilightDesert_IsSandShifting()) {
        p->signals &= ~ANUBIS_CRUMBLE_ZOMBIES;
        p->mode[1] = 1, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 倒れてスクリプトの合図を待ち, 爆発する
static void Anubis_Death0(Anubis* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      p->work[2] = 80;
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 4));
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
      p->link = CreateBossExplosion((Entity*)p, (Coords32*)&sAnubisExplosionCoords[0]);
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

// 斬られて倒されたとき, 体を 2 つに分けて滑らせてから爆発する
static void Anubis_Death1(Anubis* p) {
  Coords32 c;
  bool16 n;
  switch (p->mode[2]) {
    case 0: {
      Anubis* q;
      PlaySound(SE_LIGHT);
      n = p->attackedFromRight;
      q = AllocEntityLast(gBossHeaderPtr);
      if (q != NULL) {
        INIT_BOSS_ROUTINE(q, BOSS_ANUBIS);
        q->pos.x = p->pos.x;
        q->pos.y = p->pos.y;
        // FAKEMATCH(plus-minus-n)
        VELOCITY(q)->x = PIXEL(1);
        VELOCITY(q)->x -= n * PIXEL(2);
        q->owner = (Entity*)p;
        q->work[0] = 1;
        q->work[3] = ((p->flags & X_FLIP) != 0) ^ n;
      }
      SetSpriteAnimation(p, MOTION(CM175_ANUBIS, 6));
      EXIT_BODY(p);
      if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
        gStageRun.missionStatus &= ~MISSION_STAY;
        gStageRun.missionStatus |= MISSION_SUCCESS;
      }
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(1);
      VELOCITY(p)->x -= n * PIXEL(2);
      c.x = p->pos.x;
      c.y = p->pos.y;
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
      p->link = CreateBossExplosion((Entity*)p, (Coords32*)&sAnubisExplosionCoords[1]);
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

static void Anubis_Init(Anubis* p);
static void Anubis_Update(Anubis* p);
static void Anubis_Die(Anubis*);

const BossRoutine gAnubisRoutine = {
    [ENTITY_INIT] = (void*)Anubis_Init,
    [ENTITY_UPDATE] = (void*)Anubis_Update,
    [ENTITY_DIE] = (void*)Anubis_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteBoss,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void nop_080503c8(Anubis* p);

static const AnubisFunc sAnubisUpdates1[11] = {
    nop_080503c8,
    nop_080503c8,
    nop_080503c8,
    nop_080503c8,
    nop_080503c8,
    nop_080503c8,
    nop_080503c8,
    nop_080503c8,
    nop_080503c8,
    nop_080503c8,
    nop_080503c8,
};

static void Anubis_Appear(Anubis* p);
static void Anubis_ChooseNextMode(Anubis* p);
static void Anubis_SpinningCane(Anubis* p);
static void Anubis_RecallCane(Anubis* p);
static void Anubis_SpinCrawler(Anubis* p);
static void Anubis_SinkIntoSand(Anubis* p);
static void Anubis_SummonCoffins(Anubis* p);
static void Anubis_Emerge(Anubis* p);
void Anubis_SummonZombies(Anubis* p);
static void Anubis_SlashedHalf(Anubis* p);
static void Anubis_ShiftSand(Anubis* p);

static const AnubisFunc sAnubisUpdates2[11] = {
    Anubis_Appear,
    Anubis_ChooseNextMode,
    Anubis_SpinningCane,
    Anubis_RecallCane,
    Anubis_SpinCrawler,
    Anubis_SinkIntoSand,
    Anubis_SummonCoffins,
    Anubis_Emerge,
    Anubis_SummonZombies,
    Anubis_SlashedHalf,
    Anubis_ShiftSand,
};

static void Anubis_Death0(Anubis* p);
static void Anubis_Death1(Anubis* p);

static const AnubisFunc sAnubisDeads[2] = {
    Anubis_Death0,
    Anubis_Death1,
};

static const HitboxDef sAnubisHitboxDefs[3] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(52)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 6,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(14), PIXEL(52)},
     },
};  // 0x0836356C

static const u8 sAnubisInitModes[4] = {0, 9, 0, 0};  // 0x083635B4

static const Coords32 sAnubisElementCoord = {PIXEL(0), PIXEL(0)};  // 0x083635B8

// Pantheon Zombie が 3 体出ているときに Anubis_ChooseNextMode が選ぶ次の行動 (mode[1]), 末尾の 4 (EX 技 Spin Crawler) は A ランク以上でしか選ばない
static const u8 sAnubisAttacksNoSummon[4] = {5, 2, 10, 4};  // 0x083635C0

// そうでないときに選ぶ次の行動, 末尾の 4 は A ランク以上でしか選ばない
static const u8 sAnubisAttacks[5] = {5, 8, 2, 10, 4};  // 0x083635C4
// 棺を何組出すか, 2 行目は HP が 32 未満のとき
static const u8 sAnubisCoffinCounts[2][8] = {
    {2, 2, 2, 2, 3, 3, 3, 3},
    {2, 2, 3, 3, 3, 4, 4, 4},
};  // 0x083635C9

static const Coords32 sAnubisExplosionCoords[2] = {
    {PIXEL(2), -PIXEL(8)},
    {PIXEL(4), -PIXEL(6)},
};  // 0x083635DC
