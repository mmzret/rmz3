#include "angle.h"
#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "pickup.h"
#include "player.h"
#include "player/zero.h"
#include "stagerun.h"
#include "vfx.h"

// ライフエネルギー(小)をばら撒くサイバーエルフ (ELF_CLOPPE, ELF_SLOPPE), サテライトエルフとして装備する
typedef struct CyberElfNurseE {
  HITBOX_ENTITY_HDR;  // 0x00
  Player* player;     // 0xB4
  u8 moveAngle;       // 0xB8, base を動かす向き
  u8 orbitTimer;      // 0xB9, base の周りを回る位相
  u16 dropTimer;      // 0xBA, ライフエネルギーを落とすまでのフレーム数 (強化済みなら 600, それ以外は 900)
  Coords32 base;      // 0xBC, 本体はこの周りを回る
} CyberElfNurseE;
static_assert(sizeof(CyberElfNurseE) == sizeof(CyberElf));

bool8 CyberElf_CheckPlayerStandStill(Player* z);
void NurseE_MoveToward(Coords32* pos, Coords32* target, s32* speed, u8* angle, s32 wantSpeed, s32 minSpeed, s32 maxSpeed, s32 brakeAbove, s32 accel, s32 brake, s32 turnSpeed);

// メニューでサテライトから外されたら消える
void NurseE_MenuExit(CyberElfNurseE* p) {
  Player* player = p->player;
  if (p->work[2] == 0) {
    if (p->work[3] == (ZERO_B4(player)->status).satelites[0]) {
      return;
    }
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
  } else {
    if (p->work[3] == (ZERO_B4(player)->status).satelites[1]) {
      return;
    }
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
  }
  SET_ELF_ROUTINE(p, ENTITY_DISAPPEAR);
}

void NurseE_Init(CyberElfNurseE* p);
void NurseE_Update(CyberElfNurseE* p);
void NurseE_Die(CyberElfNurseE* p);

const ElfRoutine gNurseERoutine = {
    [ENTITY_INIT] = (void*)NurseE_Init,
    [ENTITY_UPDATE] = (void*)NurseE_Update,
    [ENTITY_DIE] = (void*)NurseE_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

CyberElf* CreateNurseEElf(Player* z, u8 variant, bool8 upgraded, u8 isSatelite2) {
  CyberElfNurseE* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_NURSE_E);
    p->player = z;
    p->work[0] = variant, p->work[1] = upgraded;
    p->work[2] = isSatelite2;
    if (isSatelite2 == 0) {
      p->work[3] = (ZERO_B4(z)->status).satelites[0];
    } else {
      p->work[3] = (ZERO_B4(z)->status).satelites[1];
    }
  }
  return (CyberElf*)p;
}

// 初期化, 強化済みならライフエネルギーを落とす間隔を短くし, ゼロの向きとサテライトの番号から最初に動く向きを決める
void NurseE_Init(CyberElfNurseE* p) {
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  CyberElfID id;
  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, CyberElf_GetMotion(0));
  UpdateSpriteAnimation(p);
  SET_FACING_2(p, FALSE);
  p->spr.oam.priority = 1;
  p->pos.x = z->pos.x + r.x;
  p->pos.y = z->pos.y + r.y;
  UNK_COORD(p)->x = 0;
  UNK_COORD(p)->y = 0;
  p->base = p->pos;
  VELOCITY(p)->x = 0;
  p->orbitTimer = 0;
  VELOCITY(p)->y = 32;
  if (p->work[2] == 0) {
    id = (ZERO_B4(z)->status).satelites[0];
  } else {
    id = (ZERO_B4(z)->status).satelites[1];
  }
  if (gElfFlags[id] & ELF_FLAG_UPGRADED) {
    p->dropTimer = 600;
  } else {
    p->dropTimer = 900;
  }
  if (p->work[2]) {
    p->mode[1] = (z->flags & X_FLIP) == 0;
  } else {
    p->mode[1] = (z->flags & X_FLIP) != 0;
  }
  NurseE_Update(p);
}

// 普段は画面の上を左右に行き来し, スクリプト中はゼロについて飛ぶ, ゼロが止まっている間にライフエネルギーを落とす
// 残差は 80 か所ほどでほとんどがレジスタ割り当て (目標は z を r8, &base を r7 に置く), 命令数は 3 少ない
// 構造の差: 到着判定は目標だと差が負のとき target - pos を計算し直す形 (abs の rsbs ではない), サテライト 2 の y の添字は目標だと 0xFF - idx を subs で作る (mvns ではない)
// 試済: 引数の値, 画面外判定を左端からの差で書く, abs を使う, Camera* cam / Coords32* pos を先頭や最初の判定の直前に置く (どれも 82 か所から 92 か所に増える)
NON_MATCH void NurseE_Update(CyberElfNurseE* p) {
#ifdef NONMATCHING_C
  Player* z = p->player;
  Rect r = gZeroTerrainBoxes[ZERO_B4(z)->bodyShape];
  Coords32 target;
  s32 dx, dy, idx;
  u8 angle;
  UpdateSpriteAnimation(p);
  if (gPause) return;
  if (ZERO_B4(z)->elfMotion) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ELF_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if ((z->body.status & BODY_STATUS_DEAD) || (z->body.hp == 0)) {
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    return;
  }
  if ((&CAM->pos)->x - PIXEL(120) > z->pos.x + PIXEL(280)) return;

  if ((ZERO_B4(z)->input).raw & KEY_EVENT) {
    // スクリプトでゼロが動いている間は, ゼロの斜め上の決まった位置に向かい, 着いたら Follower と同じくゼロについて飛ぶ
    if (z->flags & X_FLIP) {
      if (p->work[2]) {
        target.x = z->pos.x - PIXEL(27);
        target.y = z->pos.y - PIXEL(19);
      } else {
        target.x = z->pos.x - PIXEL(13);
        target.y = z->pos.y - PIXEL(41);
      }
    } else {
      if (p->work[2]) {
        target.x = z->pos.x + PIXEL(27);
        target.y = z->pos.y - PIXEL(19);
      } else {
        target.x = z->pos.x + PIXEL(13);
        target.y = z->pos.y - PIXEL(41);
      }
    }
    if ((abs(p->pos.x - target.x) < PIXEL(2)) && (abs(p->pos.y - target.y) < PIXEL(2))) p->mode[2] = 1;
    if (p->mode[2] == 0) {
      if ((ZERO_B4(z)->input).raw & 0x4000) {
        NurseE_MoveToward(&p->base, &target, &VELOCITY(p)->x, &p->moveAngle, PIXEL(4), PIXEL(4), PIXEL(5), PIXEL(4), PIXEL(0.4375), PIXEL(0.875), 4);
      } else {
        NurseE_MoveToward(&p->base, &target, &VELOCITY(p)->x, &p->moveAngle, PIXEL(2), PIXEL(2), PIXEL(3), PIXEL(2), PIXEL(0.4375), PIXEL(0.875), 4);
      }
    }
  } else {
    // 普段は画面の上のほうを左右に行き来する, 画面から大きく外れたらゼロの所に戻る
    p->mode[2] = 0;
    if ((abs(p->pos.x - ((&CAM->pos)->x - PIXEL(120)) + PIXEL(120)) > PIXEL(480)) || (abs(p->pos.y - ((&CAM->pos)->y - PIXEL(80)) + PIXEL(80)) > PIXEL(320))) {
      p->pos.x = z->pos.x + r.x;
      p->pos.y = z->pos.y + r.y;
      p->base = p->pos;
    }
    target.x = (&CAM->pos)->x - PIXEL(120);
    target.y = (&CAM->pos)->y - PIXEL(80);
    UNK_COORD(p)->x = (&CAM->pos)->x - PIXEL(120);
    UNK_COORD(p)->y = (&CAM->pos)->y - PIXEL(80);
    if (p->mode[1]) {
      if (p->work[2]) {
        target.x = (&CAM->pos)->x + PIXEL(80);
      } else {
        target.x = (&CAM->pos)->x + PIXEL(96);
      }
    } else {
      if (p->work[2]) {
        target.x = (&CAM->pos)->x - PIXEL(80);
      } else {
        target.x = (&CAM->pos)->x - PIXEL(96);
      }
    }
    target.y += PIXEL(24);
    NurseE_MoveToward(&p->base, &target, &VELOCITY(p)->x, &p->moveAngle, PIXEL(4), PIXEL(4), PIXEL(5), PIXEL(4), PIXEL(0.4375), PIXEL(0.875), 4);
  }

  if (p->mode[2] == 0) {
    p->pos = p->base;
    if (!((ZERO_B4(z)->input).raw & KEY_EVENT)) {
      u32 t = p->orbitTimer + 1;
      t %= 24;
      p->orbitTimer = t;
      p->pos.y -= SIN((t << 8) / 24) * 4;
      // 行き先に着いたら反対側へ向かう
      target.x = (target.x - (p->base).x) >> 8;
      target.y = (target.y - (p->base).y) >> 8;
      if (Sqrt(target.x * target.x + target.y * target.y) <= 8) {
        if (p->mode[1]) {
          p->mode[1] = 0;
        } else {
          p->mode[1] = 1;
        }
      }
    }
  } else {
    // base をずらした位置 (tx, ty) とゼロの差を取る, この差が 0 になる所に base を寄せる
    if (z->flags & X_FLIP) {
      if (p->work[2]) {
        s32 tx = (p->base).x + PIXEL(27);
        s32 ty;
        dx = z->pos.x - tx;
        ty = (p->base).y + PIXEL(19);
        dy = z->pos.y - ty;
      } else {
        s32 tx = (p->base).x + PIXEL(13);
        s32 ty;
        dx = z->pos.x - tx;
        ty = (p->base).y + PIXEL(41);
        dy = z->pos.y - ty;
      }
    } else {
      if (p->work[2]) {
        s32 tx = (p->base).x - PIXEL(27);
        s32 ty;
        dx = z->pos.x - tx;
        ty = (p->base).y + PIXEL(19);
        dy = z->pos.y - ty;
      } else {
        s32 tx = (p->base).x - PIXEL(13);
        s32 ty;
        dx = z->pos.x - tx;
        ty = (p->base).y + PIXEL(41);
        dy = z->pos.y - ty;
      }
    }
    angle = CalcAngle(dx, dy);
    if (abs(dx) > abs(dy)) {
      if (abs(dx) > PIXEL(8)) {
        if (VELOCITY(p)->x < PIXEL(6)) VELOCITY(p)->x += PIXEL(0.0625);
      } else {
        if (VELOCITY(p)->x > PIXEL(2)) VELOCITY(p)->x = PIXEL(2);
        VELOCITY(p)->x -= PIXEL(0.125);
      }
    } else {
      if (abs(dy) > PIXEL(8)) {
        if (VELOCITY(p)->x < PIXEL(6)) VELOCITY(p)->x += PIXEL(0.0625);
      } else {
        if (VELOCITY(p)->x > PIXEL(2)) VELOCITY(p)->x = PIXEL(2);
        VELOCITY(p)->x -= PIXEL(0.125);
      }
    }
    if (VELOCITY(p)->x < PIXEL(0.5)) VELOCITY(p)->x = PIXEL(0.5);
    (p->base).x += Q8_MUL_FLOOR(VELOCITY(p)->x, COS(angle));
    (p->base).y += Q8_MUL_FLOOR(VELOCITY(p)->x, SIN(angle));
    p->orbitTimer = (p->orbitTimer + 1) % 32;
    idx = p->orbitTimer << 3;
    if (p->work[2]) {
      p->pos.x = (p->base).x - COS(0xFF - idx) * 4;
      p->pos.y = (p->base).y - SIN(0xFF - idx) * 4;
    } else {
      p->pos.x = (p->base).x + COS(idx) * 4;
      p->pos.y = (p->base).y + SIN(idx) * 4;
    }
  }

  // ゼロが止まっている間にライフエネルギーを落とす
  if (p->dropTimer != 0) {
    if (CyberElf_CheckPlayerStandStill(z) && !((ZERO_B4(z)->input).raw & KEY_EVENT)) p->dropTimer--;
  } else {
    CyberElfID id;
    if (p->work[2] == 0) {
      id = (ZERO_B4(z)->status).satelites[0];
    } else {
      id = (ZERO_B4(z)->status).satelites[1];
    }
    if (gElfFlags[id] & ELF_FLAG_UPGRADED) {
      p->dropTimer = 600;
    } else {
      p->dropTimer = 900;
    }
    CreatePickupItem(0, &p->pos, 0);
  }
  if (VELOCITY(p)->y-- == 0) {
    CreateElfParticle(&p->pos, 1);
    VELOCITY(p)->y = 32;
  }
#else
  INCFUNC("asm/func/NurseE_Update.inc");
#endif
}

void NurseE_Die(CyberElfNurseE* p) {
  CreateElfParticleRing(&p->pos, 0);
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}

// pos を target へ動かす, 向きを turnSpeed ずつ変えながら, 向きが合っているときだけ速さを wantSpeed へ近づける
void NurseE_MoveToward(Coords32* pos, Coords32* target, s32* speed, u8* angle, s32 wantSpeed, s32 minSpeed, s32 maxSpeed, s32 brakeAbove, s32 accel, s32 brake, s32 turnSpeed) {
  s32 spd, cur;
  s32 a = CalcAngle(target->x - pos->x, target->y - pos->y);
  spd = *speed;
  cur = a;
  if (spd > 0) {
    cur = *angle;
    if (((a - cur + 0x3F) & 0xFF) <= 0x7E) cur = ApproachAngle(a, cur, turnSpeed);
  }
  *angle = cur;

  // 向きの差が ±63 以内なら目標の速さへ, そうでなければ止まる
  if (((a - cur + 0x3F) & 0xFF) <= 0x7E) {
    if (wantSpeed <= 0) {
      wantSpeed = minSpeed;
    } else if (wantSpeed > maxSpeed) {
      wantSpeed = maxSpeed;
    }
  } else {
    wantSpeed = 0;
  }
  if (spd != wantSpeed) {
    if (spd < wantSpeed) {
      spd += accel;
      if (spd > wantSpeed) spd = wantSpeed;
    } else {
      if ((brakeAbove > 0) && (spd > brakeAbove)) {
        spd -= brake;
      } else {
        spd -= accel;
      }
      if (spd < wantSpeed) spd = wantSpeed;
    }
    *speed = spd;
  }
  if (spd > 0) {
    pos->x += Q8_MUL_FLOOR(spd, COS(cur));
    pos->y += Q8_MUL_FLOOR(spd, SIN(cur));
  }
}
