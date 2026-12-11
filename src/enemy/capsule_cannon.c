#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "progress.h"
#include "projectile.h"
#include "random.h"
#include "score.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct CapsuleCannon {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 initX;          // 0xB4
  u8 xflip;           // 0xB8, 向き (X_FLIP を立てるか)
  bool8 opened;       // 0xB9, 開いて弾を撃てる状態か (当たり判定が金属でなくなる)
  u8 hitSide;         // 0xBA, シールドブーメランなどで倒されたときの攻撃の来た側, 0xFF: 右, 0xFE: 左
  u8 unk_bb;          // 0xBB
  Entity* elfx;       // 0xBC, 属性攻撃を受けたときのエフェクト
  u8 unk_c0[4];       // 0xC0
} CapsuleCannon;
static_assert(sizeof(CapsuleCannon) == sizeof(Enemy));

typedef bool32 (*CapsuleCannonBoolFunc)(CapsuleCannon*);
typedef void (*CapsuleCannonFunc)(CapsuleCannon*);

void CapsuleCannon_Init(CapsuleCannon* p);
void CapsuleCannon_Update(CapsuleCannon* p);
void CapsuleCannon_Die(CapsuleCannon* p);
static bool32 CapsuleCannon_ApplyElementHit(CapsuleCannon*);
static void CapsuleCannon_OnHit(HitboxBody*, Coords32*, Coords32*);

Entity* CreateCapsuleCannonDebris(Coords32*, u8, MotionID, u32);

const EnemyRoutine gCapsuleCannonRoutine = {
    [ENTITY_INIT] = (void*)CapsuleCannon_Init,
    [ENTITY_UPDATE] = (void*)CapsuleCannon_Update,
    [ENTITY_DIE] = (void*)CapsuleCannon_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

CapsuleCannon* CreateCapsuleCannon(Coords32* c, u8 n) {
  CapsuleCannon* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CAPSULE_CANNON);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static bool32 nop_08085a08(CapsuleCannon*);
static bool32 nop_08085a10(CapsuleCannon*);
static bool32 nop_08085a9c(CapsuleCannon*);
static bool32 nop_08085c14(CapsuleCannon*);
static bool32 nop_08085c2c(CapsuleCannon*);
static bool32 nop_08085c34(CapsuleCannon*);

static const CapsuleCannonBoolFunc sCapsuleCannonUpdates1[6] = {
    nop_08085a08,
    nop_08085a10,
    nop_08085a9c,
    nop_08085c14,
    nop_08085c2c,
    nop_08085c34,
};

void CapsuleCannon_Mode0(CapsuleCannon* p);
void CapsuleCannon_Mode1(CapsuleCannon* p);
void CapsuleCannon_Mode2(CapsuleCannon* p);
void CapsuleCannon_Mode3(CapsuleCannon* p);
void CapsuleCannon_Mode4(CapsuleCannon* p);
void CapsuleCannon_Mode5(CapsuleCannon* p);

static const CapsuleCannonFunc sCapsuleCannonUpdates2[6] = {
    CapsuleCannon_Mode0,
    CapsuleCannon_Mode1,
    CapsuleCannon_Mode2,
    CapsuleCannon_Mode3,
    CapsuleCannon_Mode4,
    CapsuleCannon_Mode5,
};

static const HitboxDef sCapsuleCannonHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(7), PIXEL(0), PIXEL(17), PIXEL(29)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {-PIXEL(7), PIXEL(0), PIXEL(17), PIXEL(29)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(7), PIXEL(0), PIXEL(17), PIXEL(29)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {-PIXEL(7), PIXEL(0), PIXEL(17), PIXEL(29)},
     },
};

static const Coords32 sCapsuleCannonElementCoord = {-PIXEL(8), PIXEL(0)};

// 壁に張り付けて向きを決め, 凍っていればその姿にして, 改造カードで HP を増やして最初の更新をする
// OnHit は先に付けるが INIT_BODY が NULL に戻すので, hitSide は使われない
void CapsuleCannon_Init(CapsuleCannon* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  HitboxBody_SetOnHit(CapsuleCannon_OnHit, &p->body);
  p->initX = p->pos.x;
  (*VELOCITY(p)) = p->pos;
  p->xflip = 0;
  p->elfx = NULL;
  p->opened = FALSE;
  if (p->work[0] == 0) {
    p->pos.x = Collision_FindRightWallX(p->pos.x - PIXEL(10), p->pos.y);
    SET_FACING(p, FALSE);
    p->xflip = 0;
  } else {
    p->pos.x = Collision_FindLeftWallX(p->pos.x + PIXEL(10), p->pos.y);
    SET_FACING(p, TRUE);
    p->xflip = 1;
  }
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  if (IsFrozen(p)) {
    if (FLAG(gSystemSaveData.flags, MOD_CAPSULE_CANNON) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, &sCapsuleCannonHitboxDefs[2], 10, NULL);
    } else {
      INIT_BODY(p, &sCapsuleCannonHitboxDefs[2], 6, NULL);
    }
    SetSpriteAnimation(p, MOTION(OM104_CAPSULE_CANNON, 1));
    UpdateSpriteAnimation(p);
  } else {
    if (FLAG(gSystemSaveData.flags, MOD_CAPSULE_CANNON) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, &sCapsuleCannonHitboxDefs[0], 10, NULL);
    } else {
      INIT_BODY(p, &sCapsuleCannonHitboxDefs[0], 6, NULL);
    }
  }
  p->hitSide = 0;
  CapsuleCannon_Update(p);
}

// 倒されていれば Die へ, 属性攻撃のエフェクトが出ている間や凍っている間は止まり, エフェクトが消えたら当たり判定を戻す
void CapsuleCannon_Update(CapsuleCannon* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    CapsuleCannon_Die(p);
    return;
  }
  (sCapsuleCannonUpdates1[p->mode[1]])(p);
  CapsuleCannon_ApplyElementHit(p);
  if (p->elfx == NULL && IsFrozen(p)) return;
  if (p->elfx != NULL) {
    if (Element_IsEffectDone(p->elfx)) {
      if (p->mode[1] == 2) {
        Hitbox_SetDefs(&p->body, &sCapsuleCannonHitboxDefs[2]);
      } else {
        Hitbox_SetDefs(&p->body, &sCapsuleCannonHitboxDefs[0]);
      }
      p->elfx = NULL;
    }
  } else {
    (sCapsuleCannonUpdates2[p->mode[1]])(p);
  }
}

// 倒されたとき, 当たり判定を消してから次のフレームで煙と破片を出し, スコアとディスクの判定をして消える
void CapsuleCannon_Die(CapsuleCannon* p) {
  Coords32 c;
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->mode[2] = 1;
      EXIT_BODY(p);
      FALLTHROUGH;
    }
    case 1: {
      c.x = p->pos.x;
      c.y = p->pos.y;
      p->mode[2]++;
      break;
    }
    case 2: {
      if (!(p->flags & X_FLIP)) {
        c.x = VELOCITY(p)->x - PIXEL(8);
      } else {
        c.x = VELOCITY(p)->x + PIXEL(8);
      }
      c.y = VELOCITY(p)->y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreateCapsuleCannonDebris(&c2, p->xflip, MOTION(OM104_CAPSULE_CANNON, 3), n);
        CreateCapsuleCannonDebris(&c2, p->xflip, MOTION(OM104_CAPSULE_CANNON, 4), n);
        CreateCapsuleCannonDebris(&c2, p->xflip, MOTION(OM104_CAPSULE_CANNON, 5), n);
      }
      PlaySound(SE_ENEMY_EXPLODE);
      if (!(p->flags & X_FLIP)) {
        p->pos.x -= PIXEL(12);
      } else {
        p->pos.x += PIXEL(12);
      }
      TryDropItem(3, &p->pos);
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

static bool32 nop_08085a08(CapsuleCannon* p) { return TRUE; }

void CapsuleCannon_Mode0(CapsuleCannon* p) {}

static bool32 nop_08085a10(CapsuleCannon* p) { return TRUE; }

// 閉じて金属の当たり判定に戻し, 80 フレーム待ってから撃つモードへ
void CapsuleCannon_Mode1(CapsuleCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM104_CAPSULE_CANNON, 1));
      p->work[2] = 80;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      p->opened = FALSE;
      Hitbox_SetDefs(&p->body, &sCapsuleCannonHitboxDefs[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 nop_08085a9c(CapsuleCannon* p) { return TRUE; }

// 開いて当たり判定を金属でなくし, 上下に 2 つレモンを撃ってから閉じるモードへ
void CapsuleCannon_Mode2(CapsuleCannon* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM104_CAPSULE_CANNON, 0));
      PlaySound(SE_UNK_103);
      p->opened = FALSE;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      p->opened = TRUE;
      Hitbox_SetDefs(&p->body, &sCapsuleCannonHitboxDefs[2]);
      p->work[2] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      Coords32 c;
      u8 angle;
      s32 x, y;
      c.x = x = p->pos.x;
      c.y = y = p->pos.y;
      if (!(p->flags & X_FLIP)) {
        angle = 21;
        c.x = x - PIXEL(18);
      } else {
        angle = 107;
        c.x = x + PIXEL(18);
      }
      c.y = y - PIXEL(10);
      CreateLemon(&c, PIXEL(2), angle);
      CreateBattleVFX(BATTLE_VFX_PUFF, &c);
      c.x = x = p->pos.x;
      c.y = y = p->pos.y;
      if (!(p->flags & X_FLIP)) {
        angle = 235;
        c.x = x - PIXEL(18);
      } else {
        angle = 149;
        c.x = x + PIXEL(18);
      }
      c.y = y + PIXEL(10);
      CreateLemon(&c, PIXEL(2), angle);
      CreateBattleVFX(BATTLE_VFX_PUFF, &c);
      PlaySound(SE_ENEMY_SHOT);
      SetSpriteAnimation(p, MOTION(OM104_CAPSULE_CANNON, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        PlaySound(SE_UNK_103);
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

static bool32 nop_08085c14(CapsuleCannon* p) { return TRUE; }

// 何もしないモード, ApplyElementHit はここへ移さないので使われていないかもしれない
void CapsuleCannon_Mode3(CapsuleCannon* p) {
  if (p->mode[2] == 0) p->mode[2] = 1;
}

static bool32 nop_08085c2c(CapsuleCannon* p) { return TRUE; }

void CapsuleCannon_Mode4(CapsuleCannon* p) {}

static bool32 nop_08085c34(CapsuleCannon* p) { return TRUE; }

// 何もしないモード, ApplyElementHit はここへ移さないので使われていないかもしれない
void CapsuleCannon_Mode5(CapsuleCannon* p) {
  if (p->mode[2] == 0) p->mode[2] = 1;
}

// 属性攻撃を受けたらエフェクトを付け, 電撃か氷なら金属でない当たり判定にする
static bool32 CapsuleCannon_ApplyElementHit(CapsuleCannon* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    // 向きで分けているが, どちらも同じ座標を渡している
    if (!(p->flags & X_FLIP)) {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sCapsuleCannonElementCoord);
    } else {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sCapsuleCannonElementCoord);
    }
    if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        Hitbox_SetDefs(&p->body, &sCapsuleCannonHitboxDefs[3]);
      } else if ((p->body).hitElement == ELEMENT_ICE) {
        Hitbox_SetDefs(&p->body, &sCapsuleCannonHitboxDefs[3]);
      }
    }
  }
  return TRUE;
}

// シールドブーメランなどで倒されたら, 攻撃の来た側を覚えておく
static void CapsuleCannon_OnHit(HitboxBody* body, Coords32* c, Coords32* _) {
  const u8 atktype = (body->opponent)->hitDef->attr.atk.type;
  if ((atktype == ATK_SHIELD_BOOMERANG) || (atktype == ATK_UNK14) || (atktype == ATK_UNK15)) {
    CapsuleCannon* p = (CapsuleCannon*)body->owner;
    if ((p->body).status & BODY_STATUS_DEAD) {
      if (p->pos.x < c->x) {
        p->hitSide = 0xFF;
      } else {
        p->hitSide = 0xFE;
      }
    }
  }
}
