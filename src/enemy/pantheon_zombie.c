#include "boss/anubis.h"
#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct PantheonZombie {
  HITBOX_ENTITY_HDR;  // 0x00
  void* elfx;         // 0xB4, Element FX
  bool8 inAntTrap;    // 0xB8, 砂地獄 (TATTR_ANTTRAP) に乗って沈んでいるか
  u8 unk_b9[11];      // 0xB9
} PantheonZombie;
static_assert(sizeof(PantheonZombie) == sizeof(Enemy));

typedef void (*PantheonZombieFunc)(PantheonZombie*);

void CreateAnubisSand(s32, s32, u8);
void CreateAnubisZombieParts(s32, s32, bool8);
// 定義は引数が 3 つだが, ここでは 2 つで呼んでいる
void CreateAnubisZombieSpinParts(s32, s32);

static const PantheonZombieFunc sPantheonZombieUpdates1[8];
static const PantheonZombieFunc sPantheonZombieUpdates2[8];
static const PantheonZombieFunc sPantheonZombieDeads[3];
static const HitboxDef sPantheonZombieHitboxDefs[8];
static const u8 sPantheonZombieInitModes[4];
static const Coords32 sPantheonZombieElementCoord;

void PantheonZombie_Init(PantheonZombie* p);
void PantheonZombie_Update(PantheonZombie* p);
void PantheonZombie_Die(PantheonZombie* p);

const EnemyRoutine gPantheonZombieRoutine = {
    [ENTITY_INIT] = (void*)PantheonZombie_Init,
    [ENTITY_UPDATE] = (void*)PantheonZombie_Update,
    [ENTITY_DIE] = (void*)PantheonZombie_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void CreatePantheonZombie(Anubis* anubis, s32 x, s32 y) {
  PantheonZombie* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    anubis->pzombieCount++;
    INIT_ENEMY_ROUTINE(p, ENEMY_P_ZOMBIE);
    p->work[0] = 0;
    p->owner = (void*)anubis;
    p->pos.x = x, p->pos.y = y;
  }
}

void PantheonZombie_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  PantheonZombie* p = (PantheonZombie*)body->owner;
  if ((body->hitStatus & BODY_STATUS_BINDING) && p->mode[1] != 4) {
    p->mode[1] = 4, p->mode[2] = 0;
  }
}

bool8 PantheonZombie_CheckDeath(PantheonZombie* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 2;
    } else {
      p->mode[1] = 0;
    }
    PantheonZombie_Die(p);
    return TRUE;
  }
  return FALSE;
}

void PantheonZombie_ApplyElementHit(PantheonZombie* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sPantheonZombieElementCoord);
    if (p->elfx != NULL) {
      p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

void PantheonZombie_Init(PantheonZombie* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sPantheonZombieInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  INIT_BODY(p, sPantheonZombieHitboxDefs, 20, PantheonZombie_OnHit);
  p->elfx = NULL;
  p->inAntTrap = FALSE;
  PantheonZombie_Update(p);
}

void PantheonZombie_Update(PantheonZombie* p) {
  Anubis* anubis = (Anubis*)p->owner;
  if (anubis->signals & ANUBIS_CRUMBLE_ZOMBIES) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 1;
    PantheonZombie_Die(p);
  } else {
    if (PantheonZombie_CheckDeath(p)) return;
    PantheonZombie_ApplyElementHit(p);
    (sPantheonZombieUpdates1[p->mode[1]])(p);
    (sPantheonZombieUpdates2[p->mode[1]])(p);
  }
}

void PantheonZombie_Die(PantheonZombie* p) { (sPantheonZombieDeads[p->mode[1]])(p); }

void nop_0807ff3c(PantheonZombie* p) {}

void FUN_0807ff40(PantheonZombie* p) {
  u32 status = (p->body).status;
  if (status & BODY_STATUS_WHITE) {
    if (status & BODY_STATUS_RECOILED) {
      p->mode[1] = 7;
    } else {
      p->mode[1] = 6;
    }
    p->mode[2] = 0;
  }
}

void FUN_0807ff6c(PantheonZombie* p) {
  u32 status = (p->body).status;
  if (status & BODY_STATUS_WHITE) {
    if (status & BODY_STATUS_RECOILED) {
      p->mode[1] = 7;
      p->mode[2] = 0;
    }
  }
}

void PantheonZombie_CheckReleased(PantheonZombie* p) {
  if (!((p->body).status & BODY_STATUS_BINDING)) {
    p->mode[1] = 5;
    p->mode[2] = 0;
  }
}

void FUN_0807ffb0(PantheonZombie* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

// 床まで落ちて止まる, 砂地獄に乗っていれば沈む
void PantheonZombie_Mode0(PantheonZombie* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM076_PANTHEON_ZOMBIE, 2));
      VELOCITY(p)->y = 0;
      Hitbox_SetDefs(&p->body, &sPantheonZombieHitboxDefs[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->inAntTrap) {
        p->pos.y += 32;
      } else {
        s32 dy;
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
        dy = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (dy < 0) p->pos.y += dy;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ゼロの方へ歩き, 砂地獄に乗ったら沈んで消え, 床が離れたら落ちるモードへ
void PantheonZombie_Mode1(PantheonZombie* p) {
  Anubis* anubis = (Anubis*)p->owner;
  s32 tmp;  // case 1, 2 ではゼロとの X の差, 最後は床の Y
  if (anubis->zeroHurtTimer) {
    Hitbox_SetDefs(&p->body, &sPantheonZombieHitboxDefs[1]);
  } else {
    Hitbox_SetDefs(&p->body, &sPantheonZombieHitboxDefs[3]);
  }
  if (!p->inAntTrap) p->inAntTrap = (GetTileAttr(p->pos.x, p->pos.y + PIXEL(8)) & 0xFFF0) == TATTR_ANTTRAP;
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 24;
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(OM076_PANTHEON_ZOMBIE, 0));
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->inAntTrap) p->work[3] = 1;
      tmp = pZero2->pos.x - p->pos.x;
      if (tmp < 0) {
        SET_FACING(p, FALSE);
        if (!Collision_GetAttrAt(p->pos.x - PIXEL(8), p->pos.y - PIXEL(16)) || p->inAntTrap) {
          p->pos.x -= 64;
          p->work[2] = 0;
        } else {
          p->work[2]++;
        }
      } else {
        SET_FACING(p, TRUE);
        if (!Collision_GetAttrAt(p->pos.x + PIXEL(8), p->pos.y - PIXEL(16)) || p->inAntTrap) {
          p->pos.x += 64;
          p->work[2] = 0;
        } else {
          p->work[2]++;
        }
      }
      if ((tmp >= -PIXEL(10)) && (tmp < PIXEL(10))) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      tmp = pZero2->pos.x - p->pos.x;
      if (!((tmp >= -PIXEL(10)) && (tmp <= PIXEL(10)))) p->mode[2] = 0;
      break;
    }
  }
  tmp = Collision_FindFloorY(p->pos.x, p->pos.y);
  if (tmp - p->pos.y >= PIXEL(14)) {
    p->mode[1] = 3, p->mode[2] = 0;
  } else if (p->inAntTrap) {
    p->pos.y += 32;
    if (tmp - p->pos.y < -PIXEL(96)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      anubis->pzombieCount--;
    }
  } else {
    p->pos.y = tmp;
  }
}

// 隠れたまま砂と部品を出し, ゼロの方を向いて 16 フレーム後に起き上がるモードへ
void PantheonZombie_Mode2(PantheonZombie* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags &= ~DISPLAY;
      CreateAnubisZombieParts(p->pos.x, p->pos.y + PIXEL(16), 0);
      CreateAnubisSand(p->pos.x, p->pos.y, 0);
      SET_FACING(p, p->pos.x < pZero2->pos.x);
      p->pos.y -= PIXEL(16);
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 姿を出して床まで落ち, 着地して 16 フレームしたら歩くモードへ
void PantheonZombie_Mode3(PantheonZombie* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      Hitbox_SetDefs(&p->body, &sPantheonZombieHitboxDefs[1]);
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM076_PANTHEON_ZOMBIE, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy < 0) {
        p->pos.y += dy;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM076_PANTHEON_ZOMBIE, 4));
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ゼロにつかみかかって横に張り付き, ゼロがゾンビより下へ行かないようにする
void PantheonZombie_Mode4(PantheonZombie* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonZombieHitboxDefs[5]);
      p->renderPrio = 15;
      if (p->pos.x > pZero2->pos.x) {
        SET_FACING(p, FALSE);
        UNK_COORD(p)->x = PIXEL(8);
      } else {
        SET_FACING(p, TRUE);
        UNK_COORD(p)->x = -PIXEL(8);
      }
      SetSpriteAnimation(p, MOTION(OM076_PANTHEON_ZOMBIE, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->inAntTrap) p->pos.y += 32;
      p->pos.x = pZero2->pos.x + UNK_COORD(p)->x;
      if (pZero2->pos.y > p->pos.y) pZero2->pos.y = p->pos.y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ゼロから離れて後ろへ跳ね, 画面の外へ出ないようにして着地し, 16 フレームしたら歩くモードへ
void PantheonZombie_Mode5(PantheonZombie* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonZombieHitboxDefs[1]);
      p->renderPrio = 24;
      p->work[3] = 0;
      if (p->inAntTrap) {
        p->work[3] = 1;
        p->mode[2] = 2;
        break;
      }
      VELOCITY(p)->y = -PIXEL(1.5);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(2.5);
      VELOCITY(p)->x -= (p->flags & X_FLIP) ? PIXEL(2.5) * 2 : 0;
      SetSpriteAnimation(p, MOTION(OM076_PANTHEON_ZOMBIE, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 x, dy;
      Camera* cam;
      x = p->pos.x + PIXEL(8);
      if (p->flags & X_FLIP) x = p->pos.x - PIXEL(8);
      if (!Collision_GetAttrAt(x, p->pos.y - PIXEL(16))) p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      cam = CAM;
      if (p->pos.x > cam->pos.x + PIXEL(120) - 1) p->pos.x = cam->pos.x + PIXEL(120) - 1;
      if (p->pos.x < cam->pos.x - PIXEL(120)) p->pos.x = cam->pos.x - PIXEL(120);
      p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy < 0) {
        p->pos.y += dy;
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM076_PANTHEON_ZOMBIE, 4));
      p->work[2] = 16;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] == 0) {
        p->mode[1] = 1;
        if (p->inAntTrap) {
          p->work[2] = 0;
          p->mode[2] = 1;
        } else {
          p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

void PantheonZombie_Mode6(PantheonZombie* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sPantheonZombieHitboxDefs[1]);
      p->work[2] = 16;
      SetSpriteAnimation(p, MOTION(OM076_PANTHEON_ZOMBIE, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      if (p->inAntTrap) p->pos.y += PIXEL(0.125);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

void FUN_0807ffb0(PantheonZombie* p);
void FUN_0807ff40(PantheonZombie* p);
void nop_0807ff3c(PantheonZombie* p);
void FUN_0807ff6c(PantheonZombie* p);
void PantheonZombie_CheckReleased(PantheonZombie* p);
void FUN_0807ff6c(PantheonZombie* p);

static const PantheonZombieFunc sPantheonZombieUpdates1[8] = {
    FUN_0807ffb0,
    FUN_0807ff40,
    nop_0807ff3c,
    FUN_0807ff6c,
    PantheonZombie_CheckReleased,
    FUN_0807ff6c,
    nop_0807ff3c,
    nop_0807ff3c,
};

void PantheonZombie_Mode0(PantheonZombie* p);
void PantheonZombie_Mode1(PantheonZombie* p);
void PantheonZombie_Mode2(PantheonZombie* p);
void PantheonZombie_Mode3(PantheonZombie* p);
void PantheonZombie_Mode4(PantheonZombie* p);
void PantheonZombie_Mode5(PantheonZombie* p);
void PantheonZombie_Mode6(PantheonZombie* p);
void PantheonZombie_Mode7(PantheonZombie* p);

static const PantheonZombieFunc sPantheonZombieUpdates2[8] = {
    PantheonZombie_Mode0,
    PantheonZombie_Mode1,
    PantheonZombie_Mode2,
    PantheonZombie_Mode3,
    PantheonZombie_Mode4,
    PantheonZombie_Mode5,
    PantheonZombie_Mode6,
    PantheonZombie_Mode7,
};

void PantheonZombie_Death0(PantheonZombie* p);
void PantheonZombie_Death1(PantheonZombie* p);
void PantheonZombie_Mode7(PantheonZombie* p);

static const PantheonZombieFunc sPantheonZombieDeads[3] = {
    PantheonZombie_Death0,
    PantheonZombie_Death1,
    PantheonZombie_Mode7,
};

static const HitboxDef sPantheonZombieHitboxDefs[8] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(4), -PIXEL(16), PIXEL(14), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(4), -PIXEL(16), PIXEL(14), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 4,
     bindFlags : 0x21,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(2), -PIXEL(16), PIXEL(22), PIXEL(32)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(2), -PIXEL(16), PIXEL(22), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 1,
     bindFlags : 0x21,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(2), -PIXEL(16), PIXEL(64), PIXEL(64)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(2), -PIXEL(16), PIXEL(22), PIXEL(32)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 4,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(4), -PIXEL(16), PIXEL(14), PIXEL(32)},
     },
};

static const Coords32 sPantheonZombieElementCoord = {PIXEL(0), -PIXEL(16)};
static const u8 sPantheonZombieInitModes[4] = {2, 0, 0, 0};

// 当たり判定を消して煙と回る部品を出し, アヌビスの数を減らして消える
void PantheonZombie_Death0(PantheonZombie* p) {
  Coords32 c;
  EXIT_BODY(p);
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_UNK_56);
  CreateAnubisZombieSpinParts(c.x, c.y);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  ((Anubis*)p->owner)->pzombieCount--;
}

// 当たり判定を消して部品を散らし, アヌビスの数を減らして消える
void PantheonZombie_Death1(PantheonZombie* p) {
  EXIT_BODY(p);
  CreateAnubisZombieParts(p->pos.x, p->pos.y - PIXEL(16), 1);
  ((Anubis*)p->owner)->pzombieCount--;
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// ゼロと反対の向きへ飛ばされ, 地形に当たったら壊れる
void PantheonZombie_Mode7(PantheonZombie* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 dx, y, dy, len;
      Hitbox_SetDefs(&p->body, &sPantheonZombieHitboxDefs[7]);
      SetSpriteAnimation(p, MOTION(OM076_PANTHEON_ZOMBIE, 2));
      VELOCITY(p)->x = dx = p->pos.x - pZero2->pos.x;
      y = p->pos.y - PIXEL(24);
      VELOCITY(p)->y = dy = y - pZero2->pos.y;
      len = (dx >> 8) * (dx >> 8);
      len += (dy >> 8) * (dy >> 8);
      len = Sqrt(len) << 8;
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = (VELOCITY(p)->x * PIXEL(1)) / len;
      VELOCITY(p)->y = (VELOCITY(p)->y * PIXEL(1)) / len;
      VELOCITY(p)->x *= 6;
      VELOCITY(p)->y *= 6;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) PantheonZombie_Death0(p);
      break;
    }
  }
}
