#include "boss/omega1.h"
#include "enemy.h"
#include "enemy/omega1g_sword.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "quake.h"
#include "random.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vm.h"
#include "world.h"

typedef struct Omega1gHand {
  HITBOX_ENTITY_HDR;  // 0x00
  Coords32 ofs;       // 0xB4, オメガ本体からの位置
  s32 sweepX;         // 0xBC, 横 (縦) に振るときの決まった位置からのずれ
  u8 unk_c0;          // 0xC0
  u8 unk_c1;          // 0xC1
  u8 unk_c2[2];       // 0xC2
} Omega1gHand;
static_assert(sizeof(Omega1gHand) == sizeof(Enemy));

typedef void (*Omega1gHandFunc)(Omega1gHand*);
typedef bool32 (*Omega1gHandBoolFunc)(Omega1gHand*);

Entity* CreateOmega1gHoopShot(Coords32* c, s32 r1, s32 lifetime, Entity* q);
Entity* CreateOmega1gHoopShotIntangible(Coords32* c, s32 val1, s32 val2, Entity* e);
Entity* CreateOmega1gHoopShotSideways(Coords32* c, s32 val1, s32 val2, Entity* e);
Entity* CreateOmega1gHoopShotSidewaysIntangible(Coords32* c, s32 val1, s32 val2, Entity* e);

void Omega1gHand_Init(Omega1gHand* p);
void Omega1gHand_Update(Omega1gHand* p);
void Omega1gHand_Die(Omega1gHand* p);
static void Omega1gHand_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

const EnemyRoutine gOmegaGoldHandRoutine = {
    [ENTITY_INIT] = (void*)Omega1gHand_Init,
    [ENTITY_UPDATE] = (void*)Omega1gHand_Update,
    [ENTITY_DIE] = (void*)Omega1gHand_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateOmega1gHand(Coords32* c, bool8 isLeftHand, Omega1* omega) {
  Omega1gHand* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_OMEGA1G_HAND);
    p->pos = *c;
    p->work[0] = isLeftHand, p->work[1] = 0;
    p->owner = (void*)omega;
  }
  return (Entity*)p;
}

Omega1gHand* CreateOmega1gSubHand(Entity* q, u8 kind) {
  Omega1gHand* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_OMEGA1G_HAND);
    p->work[0] = kind, p->work[1] = 1;
    p->owner = q;
  }
  return p;
}

bool32 true_08083284(Omega1gHand* p);
bool32 true_080833c8(Omega1gHand* p);
bool32 Omega1gHand_WaitSweep(Omega1gHand* p);
bool32 true_080835b4(Omega1gHand* p);
bool32 true_08083640(Omega1gHand* p);
bool32 true_08083e14(Omega1gHand* p);

static const Omega1gHandBoolFunc sOmegaGoldHandUpdates1[6] = {
    true_08083284,
    true_080833c8,
    Omega1gHand_WaitSweep,
    true_080835b4,
    true_08083640,
    true_08083e14,
};

bool32 Omega1gHand_SubStartSweep(Omega1gHand* p);
bool32 true_08083ff0(Omega1gHand* p);
bool32 true_080846fc(Omega1gHand* p);

static const Omega1gHandBoolFunc sOmegaGoldHandSubUpdates1[6] = {
    true_080846fc,
    true_080846fc,
    Omega1gHand_SubStartSweep,
    true_080846fc,
    true_08083ff0,
    true_080846fc,
};

void Omega1gHand_Mode0Right(Omega1gHand* p);
void Omega1gHand_Mode1Right(Omega1gHand* p);
void Omega1gHand_Mode2Right(Omega1gHand* p);
void Omega1gHand_Mode3Right(Omega1gHand* p);
void Omega1gHand_Mode4Right(Omega1gHand* p);
void Omega1gHand_Mode5Right(Omega1gHand* p);

static const Omega1gHandFunc sOmegaGoldHandUpdateRights[6] = {
    Omega1gHand_Mode0Right,
    Omega1gHand_Mode1Right,
    Omega1gHand_Mode2Right,
    Omega1gHand_Mode3Right,
    Omega1gHand_Mode4Right,
    Omega1gHand_Mode5Right,
};

void Omega1gHand_Mode0Left(Omega1gHand* p);
void Omega1gHand_Mode1Left(Omega1gHand* p);
void Omega1gHand_Mode2Left(Omega1gHand* p);
void Omega1gHand_Mode3Left(Omega1gHand* p);
void Omega1gHand_Mode4Left(Omega1gHand* p);
void Omega1gHand_Mode5Left(Omega1gHand* p);

static const Omega1gHandFunc sOmegaGoldHandUpdateLefts[6] = {
    Omega1gHand_Mode0Left,
    Omega1gHand_Mode1Left,
    Omega1gHand_Mode2Left,
    Omega1gHand_Mode3Left,
    Omega1gHand_Mode4Left,
    Omega1gHand_Mode5Left,
};

void Omega1gHand_SubMode2Right(Omega1gHand* p);
void Omega1gHand_SubMode4Right(Omega1gHand* p);
void nop_08084700(Omega1gHand* p);

static const Omega1gHandFunc sOmegaGoldHandSubRights[6] = {
    nop_08084700,
    nop_08084700,
    Omega1gHand_SubMode2Right,
    nop_08084700,
    Omega1gHand_SubMode4Right,
    nop_08084700,
};

void Omega1gHand_SubMode2Left(Omega1gHand* p);
void Omega1gHand_SubMode4Left(Omega1gHand* p);

static const Omega1gHandFunc sOmegaGoldHandSubLefts[6] = {
    nop_08084700,
    nop_08084700,
    Omega1gHand_SubMode2Left,
    nop_08084700,
    Omega1gHand_SubMode4Left,
    nop_08084700,
};

void Omega1gHand_Death0(Omega1gHand* p);
void Omega1gHand_Death1(Omega1gHand* p);

static const Omega1gHandFunc sOmegaGoldHandDeads[2] = {
    Omega1gHand_Death0,
    Omega1gHand_Death1,
};

static const HitboxDef sOmegaGoldHandHitboxDefs[7] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(1), PIXEL(24), PIXEL(43)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(1), PIXEL(22), PIXEL(41)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(1), PIXEL(24), PIXEL(43)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(1), PIXEL(22), PIXEL(41)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(1), PIXEL(24), PIXEL(43)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(4), PIXEL(2), PIXEL(30), PIXEL(40)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(4), PIXEL(2), PIXEL(32), PIXEL(42)},
     },
};

// 当たり判定を付けて手の種類で始めるモードを決め, 左右で本体からの位置を決める, 本体が白くなったら手も白くする
void Omega1gHand_Init(Omega1gHand* p) {
  EnableSpriteAnimation_Affine(p);
  p->angle = 0;
  SET_FACING(p, FALSE);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, sOmegaGoldHandHitboxDefs, 1, Omega1gHand_OnHit);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  if (p->work[1] == 0) {
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else {
    EXIT_BODY(p);
    p->unk_c1 = 0;
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  }
  if (p->work[0] == 0) {
    p->spr.oam.priority = 3;
    (p->ofs).x = -PIXEL(19);
    (p->ofs).y = -PIXEL(58);
    p->unk_c0 = 1;
  } else {
    p->renderPrio = 23;
    (p->ofs).x = PIXEL(21);
    (p->ofs).y = -PIXEL(56);
    SET_YFLIP(p, FALSE);
  }
  p->flags2 |= WHITE_PAINTABLE;
  p->invincibleID = (p->owner)->uniqueID;
  Omega1gHand_Update(p);
}

// 本体が倒れたら倒れ, そうでなければ種類と左右に応じた mode[1] の処理を呼ぶ
void Omega1gHand_Update(Omega1gHand* p) {
  if (p->owner->mode[0] > ENTITY_UPDATE) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Omega1gHand_Die(p);
    return;
  }
  if (p->work[1] == 0) {
    (sOmegaGoldHandUpdates1[p->mode[1]])(p);
  } else {
    (sOmegaGoldHandSubUpdates1[p->mode[1]])(p);
  }
  if (p->work[0] == 0) {
    if (p->work[1] == 0) {
      (sOmegaGoldHandUpdateRights[p->mode[1]])(p);
    } else {
      (sOmegaGoldHandSubRights[p->mode[1]])(p);
    }
  } else {
    if (p->work[1] == 0) {
      (sOmegaGoldHandUpdateLefts[p->mode[1]])(p);
    } else {
      (sOmegaGoldHandSubLefts[p->mode[1]])(p);
    }
  }
}

void Omega1gHand_Die(Omega1gHand* p) { (sOmegaGoldHandDeads[p->mode[1]])(p); }

// 本体がやられたら, 左手は落ちて弾んで転がって画面から消え, 右手は剣の位置からいったん持ち上がってから落ちて弾み, 画面から消えると Mode1 で出直す
// 保留: 落ちる処理と work[2] を減らす処理を原典はいくつかの case で共有している (こちらは case ごとに書いていて 41 命令多い), Camera_GetDistance 後の 0 のレジスタも違う, case の並びを変える / 共有を if で書くのは試済
NON_MATCH void Omega1gHand_Death0(Omega1gHand* p) {
#ifdef NONMATCHING_C
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 1) {
        p->flags |= DISPLAY;
        SET_FACING(p, FALSE);
        SET_YFLIP(p, FALSE);
        p->angle = 0;
        SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
        VELOCITY(p)->y = 0;
        p->mode[3] = 1;
        p->mode[2] = 1;
      } else {
        Omega1gSword* sword;
        p->flags |= DISPLAY;
        SET_FACING(p, FALSE);
        SET_YFLIP(p, FALSE);
        p->angle = 0;
        sword = ((Omega1*)p->owner)->sword;
        if (sword->isVertical == TRUE) {
          p->pos = sword->pos;
          p->pos.y -= PIXEL(50);
        } else if (p->unk_c0 == 0) {
          p->pos = sword->pos;
          p->pos.y -= PIXEL(34);
          p->pos.x -= PIXEL(30);
        }
        SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
        p->mode[2] = 20;
      }
      UpdateSpriteAnimation(p);
      EXIT_BODY(p);
      VELOCITY(p)->y = VELOCITY(p)->x = 0;
      p->work[2] = 20;
      break;
    }
    case 1: {
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2:
    case 11: {
      VELOCITY(p)->y += 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 3: {
      if (p->work[0] == 1) {
        VELOCITY(p)->y += 32;
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
        n = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(24));
        if (n != 0) {
          p->pos.y += n;
          VELOCITY(p)->y = -PIXEL(1.125);
          AppendQuake(4, &p->pos);
          PlaySound(SE_UNK_91);
          p->work[3] = 10;
          p->angle = 10;
          p->mode[2] = 30;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 10: {
      p->work[2] = 12;
      p->mode[2]++;
      VELOCITY(p)->y += 4;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 12: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (--p->work[2] == 0) p->mode[2]++;
      }
      break;
    }
    case 13: {
      Omega1gSword* sword = ((Omega1*)p->owner)->sword;
      p->pos = sword->pos;
      p->pos.x -= PIXEL(46);
      p->pos.y -= PIXEL(16);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      UpdateSpriteAnimation(p);
      p->mode[2] = 20;
      break;
    }
    case 15: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && (p->work[2] == 0 || --p->work[2] == 0)) {
        if (p->work[3] < 0xFC) {
          p->work[3] += 3;
        } else {
          p->work[3] = 0xFF;
          p->mode[2]++;
        }
        p->angle = p->work[3];
      }
      break;
    }
    case 16: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      SET_FACING(p, FALSE);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 17: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2] = 20;
      break;
    }
    case 20: {
      p->work[2] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 22: {
      UpdateSpriteAnimation(p);
      if (p->work[0] == 0) {
        VELOCITY(p)->y += 16;
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
        n = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(24));
        if (n != 0) {
          p->pos.y += n;
          VELOCITY(p)->y = -PIXEL(1.75);
          AppendQuake(4, &p->pos);
          PlaySound(SE_UNK_91);
          p->work[3] = 0xF3;
          p->angle = 0xF3;
          p->mode[2] = 30;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 30: {
      p->work[2]++;
      VELOCITY(p)->y += 12;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->work[0] == 0) {
        if (p->work[2] % 3 == 0) p->work[3]--;
      } else {
        if (p->work[2] % 3 == 0) p->work[3]++;
      }
      p->angle = p->work[3];
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
#else
  INCFUNC("asm/func/Omega1gHand_Death0.inc");
#endif
}

// 見えなくして消える
void Omega1gHand_Death1(Omega1gHand* p) {
  if (p->mode[2] == 0) {
    p->flags &= ~DISPLAY;
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  }
}

bool32 true_08083284(Omega1gHand* _) { return TRUE; }

// 本体の横で待ち, 本体のスクリプトの bit0 が立ったら Mode1 に移る
void Omega1gHand_Mode0Right(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = p->owner->uniqueID;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      p->pos.y = (p->ofs).y + (p->owner->pos).y;
      p->pos.x = (p->ofs).x + (p->owner->pos).x;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->owner->actor)->signals & (1 << 0)) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

// 本体の横で待ち, 本体のスクリプトの bit0 が立ったら Mode1 に移る
void Omega1gHand_Mode0Left(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = p->owner->uniqueID;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      p->pos.y = (p->ofs).y + (p->owner->pos).y;
      p->pos.x = (p->ofs).x + (p->owner->pos).x;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->owner->actor)->signals & (1 << 0)) p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_080833c8(Omega1gHand* _) { return TRUE; }

// すぐに Mode2 に移る
void Omega1gHand_Mode1Right(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      FALLTHROUGH;
    }
    case 1: {
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// すぐに Mode2 に移る
void Omega1gHand_Mode1Left(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      FALLTHROUGH;
    }
    case 1: {
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// オメガ本体が mode[1] 5 に入ったら Mode4 に移る
bool32 Omega1gHand_WaitSweep(Omega1gHand* p) {
  if (p->owner->mode[1] == 5) p->mode[1] = 4, p->mode[2] = 0;
  return TRUE;
}

// 本体の横に付いて上下にゆらゆら揺れ, 本体が mode[1] 6 の間は見えなくする
void Omega1gHand_Mode2Right(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = p->owner->uniqueID;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      SET_FACING(p, FALSE);
      Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[0]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      p->work[2] += 2;
      dy = SIN(p->work[2]);
      p->pos.y = (p->ofs).y + (p->owner->pos).y + dy;
      p->pos.x = (p->ofs).x + (p->owner->pos).x;
      if (p->owner->mode[1] == 6) {
        if (p->unk_c0) Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[0]);
        p->unk_c0 = 0;
        p->flags &= ~DISPLAY;
      } else {
        p->unk_c0 = 1;
        p->flags |= DISPLAY;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 本体の横に付いて上下にゆらゆら揺れる
void Omega1gHand_Mode2Left(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = p->owner->uniqueID;
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[3]);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      p->work[2] += 2;
      dy = SIN(p->work[2]) * 2;
      p->pos.y = (p->ofs).y + (p->owner->pos).y + dy;
      p->pos.x = (p->ofs).x + (p->owner->pos).x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 true_080835b4(Omega1gHand* _) { return TRUE; }

// 向きを戻して止まり, アニメだけ流す
void Omega1gHand_Mode3Right(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 向きを戻して止まり, アニメだけ流す
void Omega1gHand_Mode3Left(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 true_08083640(Omega1gHand* _) { return TRUE; }

// 上に浮いてから左右に 4 回振り, 振るたびにフープショットを撃ち, 終わったら本体の横へ降りて本体の mode[1] 5 が終わるのを待つ
void Omega1gHand_Mode4Right(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      UNK_COORD(p)->y = UNK_COORD(p->owner)->y;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y -= 64;
      if (VELOCITY(p)->y < -PIXEL(3)) VELOCITY(p)->y = -PIXEL(3);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y < UNK_COORD(p)->y - PIXEL(122)) {
        p->pos.y = UNK_COORD(p)->y - PIXEL(122);
        p->work[2] = 20;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 3: {
      Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[1]);
      p->mode[3] = 4;
      p->work[2] = 64;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      SET_FACING(p, TRUE);
      p->angle = 0;
      Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[5]);
      p->sweepX = 0;
      VELOCITY(p)->x = -PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->sweepX < -PIXEL(120)) {
        VELOCITY(p)->x -= 64;
        if (VELOCITY(p)->x < -PIXEL(0.5)) VELOCITY(p)->x = -PIXEL(0.5);
      }
      p->sweepX += VELOCITY(p)->x;
      p->pos.x = p->sweepX + (p->owner->pos).x - PIXEL(19);
      UpdateSpriteAnimation(p);
      if (p->sweepX < -PIXEL(128)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 6;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[5]);
      p->sweepX = -PIXEL(128);
      VELOCITY(p)->x = PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (p->sweepX > -PIXEL(8)) {
        VELOCITY(p)->x += 64;
        if (VELOCITY(p)->x > PIXEL(0.5)) VELOCITY(p)->x = PIXEL(0.5);
      }
      p->sweepX += VELOCITY(p)->x;
      p->pos.x = p->sweepX + (p->owner->pos).x - PIXEL(19);
      UpdateSpriteAnimation(p);
      if (p->pos.x > (p->owner->pos).x - PIXEL(19)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 4;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 10: {
      Coords32 c;
      p->work[2] = 30;
      if (p->mode[3] & 1) {
        c.x = p->pos.x + PIXEL(6);
      } else {
        c.x = p->pos.x - PIXEL(6);
      }
      c.y = p->pos.y + PIXEL(14);
      PlaySound(SE_OMEGA1_HOOP);
      CreateOmega1gHoopShot(&c, 500, 7, (Entity*)p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 12: {
      p->work[2] = 64;
      if (p->mode[3] & 1) {
        p->mode[2] = 7;
      } else {
        p->mode[2] = 5;
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      p->angle = 0;
      Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[1]);
      p->pos.x = (p->owner->pos).x - PIXEL(19);
      VELOCITY(p)->y = 0;
      p->work[2] = 40;
      p->mode[2]++;
      break;
    }
    case 21: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[0]);
        SET_FACING(p, FALSE);
        p->mode[2]++;
      }
      break;
    }
    case 22: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 128;
      if (VELOCITY(p)->y > PIXEL(3)) VELOCITY(p)->y = PIXEL(3);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > (p->owner->pos).y - PIXEL(58)) {
        p->pos.y = (p->owner->pos).y - PIXEL(58);
        p->mode[2]++;
      }
      break;
    }
    case 23: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 24: {
      p->pos.y = (p->owner->pos).y - PIXEL(58);
      UpdateSpriteAnimation(p);
      if (p->owner->mode[1] != 5) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 下に降りてから上下に 4 回振り, 振るたびにフープショットを撃ち, 終わったら本体の横へ上がって本体の mode[1] 5 が終わるのを待つ
void Omega1gHand_Mode4Left(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      SET_FACING(p, TRUE);
      SET_YFLIP(p, TRUE);
      Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[5]);
      p->work[3] = 0;
      p->angle = 0;
      VELOCITY(p)->y = 0;
      UNK_COORD(p)->y = UNK_COORD(p->owner)->y;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] < 64) p->work[3] += 4;
      p->angle = ~p->work[3];
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(3)) VELOCITY(p)->y = PIXEL(3);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y > UNK_COORD(p)->y - PIXEL(2)) {
        p->pos.y = UNK_COORD(p)->y - PIXEL(2);
        p->work[2] = 20;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 3: {
      p->mode[3] = 4;
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      SET_FACING(p, TRUE);
      Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[5]);
      p->sweepX = 0;
      VELOCITY(p)->y = -PIXEL(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->sweepX < -PIXEL(46.5)) {
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > -PIXEL(0.25)) VELOCITY(p)->y = -PIXEL(0.25);
      }
      p->sweepX += VELOCITY(p)->y;
      p->pos.y = p->sweepX + UNK_COORD(p)->y - PIXEL(2);
      UpdateSpriteAnimation(p);
      if (p->sweepX < -PIXEL(48)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 6;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[5]);
      p->sweepX = -PIXEL(48);
      VELOCITY(p)->y = PIXEL(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (p->sweepX > -PIXEL(1.5)) {
        VELOCITY(p)->y -= 64;
        if (VELOCITY(p)->y < PIXEL(0.25)) VELOCITY(p)->y = PIXEL(0.25);
      }
      p->sweepX += VELOCITY(p)->y;
      p->pos.y = p->sweepX + UNK_COORD(p)->y - PIXEL(2);
      UpdateSpriteAnimation(p);
      if (p->pos.y > UNK_COORD(p)->y - PIXEL(2)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 4;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 10: {
      Coords32 c;
      p->work[2] = 60;
      c.x = p->pos.x - PIXEL(18);
      c.y = p->pos.y;
      PlaySound(SE_OMEGA1_HOOP);
      CreateOmega1gHoopShotSideways(&c, 800, 7, (Entity*)p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 12: {
      p->work[2] = 64;
      if (p->mode[3] & 1) {
        p->mode[2] = 7;
      } else {
        p->mode[2] = 5;
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      p->angle = 0;
      Hitbox_SetDefs(&p->body, &sOmegaGoldHandHitboxDefs[3]);
      p->pos.x = (p->owner->pos).x + PIXEL(21);
      VELOCITY(p)->y = 0;
      p->work[2] = 50;
      p->mode[2]++;
      break;
    }
    case 21: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 22: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y -= 4;
      if (VELOCITY(p)->y < -PIXEL(0.625)) VELOCITY(p)->y = -PIXEL(0.625);
      p->pos.y += VELOCITY(p)->y;
      if (p->pos.y < (p->owner->pos).y - PIXEL(56)) {
        p->pos.y = (p->owner->pos).y - PIXEL(56);
        p->mode[2]++;
      }
      break;
    }
    case 23: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 24: {
      p->pos.y = (p->owner->pos).y - PIXEL(56);
      UpdateSpriteAnimation(p);
      if (p->owner->mode[1] != 5) p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_08083e14(Omega1gHand* _) { return TRUE; }

// 当たり判定を消し, ゆっくり落ちていく
void Omega1gHand_Mode5Right(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      VELOCITY(p)->y = VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > 64) VELOCITY(p)->y = 64;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 向きを戻して止まり, アニメだけ流す
void Omega1gHand_Mode5Left(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Omega1gHand_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

bool32 Omega1gHand_SubStartSweep(Omega1gHand* p) {
  p->unk_c1 = 1;
  p->mode[1] = 4, p->mode[2] = 0;
  return TRUE;
}

// 本体の横に付いて上下にゆらゆら揺れる
void Omega1gHand_SubMode2Right(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      SET_FACING(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 0;
      p->unk_c1 = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      p->work[2] += 2;
      dy = SIN(p->work[2]);
      p->pos.y = (p->ofs).y + (p->owner->pos).y + dy;
      p->pos.x = (p->ofs).x + (p->owner->pos).x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 本体の横に付いて上下にゆらゆら揺れる
void Omega1gHand_SubMode2Left(Omega1gHand* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 0;
      p->unk_c1 = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      p->work[2] += 2;
      dy = SIN(p->work[2]) * 2;
      p->pos.y = (p->ofs).y + (p->owner->pos).y + dy;
      p->pos.x = (p->ofs).x + (p->owner->pos).x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 true_08083ff0(Omega1gHand* _) { return TRUE; }

// 当たり判定なしで上に浮いてから左右に 4 回振り, 振るたびに弾を撃ち, 終わったら本体の横へ降りて Mode2 に戻る
void Omega1gHand_SubMode4Right(Omega1gHand* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y -= 64;
      if (VELOCITY(p)->y < -PIXEL(3)) VELOCITY(p)->y = -PIXEL(3);
      p->pos.y += VELOCITY(p)->y;
      n = (p->owner->pos).y - PIXEL(122);
      if (p->pos.y < n) {
        p->pos.y = n;
        p->work[2] = 20;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 3: {
      p->mode[3] = 4;
      p->work[2] = 64;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      SET_FACING(p, TRUE);
      p->angle = 0;
      p->sweepX = 0;
      VELOCITY(p)->x = -PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->sweepX < -PIXEL(120)) {
        VELOCITY(p)->x -= 64;
        if (VELOCITY(p)->x < -PIXEL(0.5)) VELOCITY(p)->x = -PIXEL(0.5);
      }
      p->sweepX += VELOCITY(p)->x;
      p->pos.x = p->sweepX + (p->owner->pos).x - PIXEL(19);
      UpdateSpriteAnimation(p);
      if (p->sweepX < -PIXEL(128)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 6;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      p->sweepX = -PIXEL(128);
      VELOCITY(p)->x = PIXEL(2);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (p->sweepX > -PIXEL(8)) {
        VELOCITY(p)->x += 64;
        if (VELOCITY(p)->x > PIXEL(0.5)) VELOCITY(p)->x = PIXEL(0.5);
      }
      p->sweepX += VELOCITY(p)->x;
      p->pos.x = p->sweepX + (p->owner->pos).x - PIXEL(19);
      UpdateSpriteAnimation(p);
      if (p->pos.x > (p->owner->pos).x - PIXEL(19)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 4;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 10: {
      Coords32 c;
      p->work[2] = 30;
      if (p->mode[3] & 1) {
        c.x = p->pos.x + PIXEL(6);
      } else {
        c.x = p->pos.x - PIXEL(6);
      }
      c.y = p->pos.y + PIXEL(14);
      CreateOmega1gHoopShotIntangible(&c, 0x140, 7, (Entity*)p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 12: {
      p->work[2] = 64;
      if (p->mode[3] & 1) {
        p->mode[2] = 7;
      } else {
        p->mode[2] = 5;
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      p->angle = 0;
      p->pos.x = (p->owner->pos).x - PIXEL(19);
      VELOCITY(p)->y = 0;
      p->work[2] = 40;
      p->mode[2]++;
      break;
    }
    case 21: {
      if (p->work[2] != 0 && --p->work[2] == 0) {
        SET_FACING(p, FALSE);
        p->mode[2]++;
      }
      break;
    }
    case 22: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 128;
      if (VELOCITY(p)->y > PIXEL(3)) VELOCITY(p)->y = PIXEL(3);
      p->pos.y += VELOCITY(p)->y;
      n = (p->owner->pos).y - PIXEL(58);
      if (p->pos.y > n) {
        p->pos.y = n;
        p->mode[2]++;
      }
      break;
    }
    case 23: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 24: {
      UpdateSpriteAnimation(p);
      p->unk_c1 = 0;
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// 当たり判定なしで下に降りてから上下に 4 回振り, 振るたびに弾を撃ち, 終わったら本体の横へ上がって Mode2 に戻る
void Omega1gHand_SubMode4Left(Omega1gHand* p) {
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      SET_FACING(p, TRUE);
      SET_YFLIP(p, TRUE);
      p->work[3] = 0;
      p->angle = 0;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] < 64) p->work[3] += 4;
      p->angle = ~p->work[3];
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(3)) VELOCITY(p)->y = PIXEL(3);
      p->pos.y += VELOCITY(p)->y;
      n = (p->owner->pos).y - PIXEL(2);
      if (p->pos.y > n) {
        p->pos.y = n;
        p->work[2] = 20;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 3: {
      p->mode[3] = 4;
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      SET_FACING(p, TRUE);
      p->sweepX = 0;
      VELOCITY(p)->y = -PIXEL(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->sweepX < -PIXEL(46.5)) {
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > -PIXEL(0.25)) VELOCITY(p)->y = -PIXEL(0.25);
      }
      p->sweepX += VELOCITY(p)->y;
      p->pos.y = p->sweepX + (p->owner->pos).y - PIXEL(2);
      UpdateSpriteAnimation(p);
      if (p->sweepX < -PIXEL(48)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 6;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      p->sweepX = -PIXEL(48);
      VELOCITY(p)->y = PIXEL(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      if (p->sweepX > -PIXEL(1.5)) {
        VELOCITY(p)->y -= 64;
        if (VELOCITY(p)->y < PIXEL(0.25)) VELOCITY(p)->y = PIXEL(0.25);
      }
      p->sweepX += VELOCITY(p)->y;
      p->pos.y = p->sweepX + (p->owner->pos).y - PIXEL(2);
      UpdateSpriteAnimation(p);
      if (p->pos.y > (p->owner->pos).y - PIXEL(2)) {
        if (--p->mode[3] != 0) {
          p->mode[2] = 4;
        } else {
          p->mode[2] = 20;
        }
      } else if (p->work[2] != 0 && --p->work[2] == 0) {
        p->mode[2] = 10;
      }
      break;
    }
    case 10: {
      Coords32 c;
      p->work[2] = 60;
      c.x = p->pos.x - PIXEL(18);
      c.y = p->pos.y;
      CreateOmega1gHoopShotSidewaysIntangible(&c, 0x200, 7, (Entity*)p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 12: {
      p->work[2] = 64;
      if (p->mode[3] & 1) {
        p->mode[2] = 7;
      } else {
        p->mode[2] = 5;
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      SET_FACING(p, FALSE);
      SET_YFLIP(p, FALSE);
      p->angle = 0;
      p->pos.x = (p->owner->pos).x + PIXEL(21);
      VELOCITY(p)->y = 0;
      p->work[2] = 50;
      p->mode[2]++;
      break;
    }
    case 21: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 22: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y -= 4;
      if (VELOCITY(p)->y < -PIXEL(0.625)) VELOCITY(p)->y = -PIXEL(0.625);
      p->pos.y += VELOCITY(p)->y;
      n = (p->owner->pos).y - PIXEL(56);
      if (p->pos.y < n) {
        p->pos.y = n;
        p->mode[2]++;
      }
      break;
    }
    case 23: {
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 24: {
      UpdateSpriteAnimation(p);
      p->unk_c1 = 0;
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_080846fc(Omega1gHand* _) { return TRUE; }

void nop_08084700(Omega1gHand* _) {}
