#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "motion.h"
#include "player.h"
#include "progress.h"
#include "projectile/lamplort_flame.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Lamplort {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 x_b4;           // 0xB4
  u8 unk_b8;          // 0xB8
  u8 unk_b9;          // 0xB9
  u8 unk_ba;          // 0xBA
  u8 hitSide;         // 0xBB, シールドブーメランなどで倒されたときの攻撃の来た側, 0xFF: 右, 0xFE: 左
  u8 xflip;           // 0xBC, 向き (X_FLIP を立てるか), 振り向くと入れ替わる
  Entity* elfx;       // 0xC0, Element FX
} Lamplort;
static_assert(sizeof(Lamplort) == sizeof(Enemy));

static MotionID sLamplortTurnMotions[4] = {
    MOTION(OM025_LAMPLORT, 2),
    MOTION(OM025_LAMPLORT, 2),
    MOTION(OM025_LAMPLORT, 3),
};

LamplortFlame* CreateLamplortFlame(Entity*, Coords32*, u8, u8);
Entity* CreateLamplortDebrisBody(Coords32*, u8);
Entity* CreateLamplortDebrisParts(Coords32*, u8, MotionID, u32);

typedef void (*LamplortFunc)(Lamplort*);
typedef bool32 (*LamplortBoolFunc)(Lamplort*);

static const HitboxDef sLamplortHitboxDefs[];

static void Lamplort_Init(Lamplort* p);
static void Lamplort_Update(Lamplort* p);
void Lamplort_Die(Lamplort* p);
void Lamplort_Disappear(Lamplort* p);

const EnemyRoutine gLamplortRoutine = {
    [ENTITY_INIT] = (void*)Lamplort_Init,
    [ENTITY_UPDATE] = (void*)Lamplort_Update,
    [ENTITY_DIE] = (void*)Lamplort_Die,
    [ENTITY_DISAPPEAR] = (void*)Lamplort_Disappear,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static Lamplort* CreateLamplort(Coords32* c, u8 n) {
  Lamplort* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_LAMPLORT);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static void Lamplort_OnHit(HitboxBody* body, Coords32* c, Coords32* _);

// 改造カードで HP を増やして当たり判定を付け, 向きを決めて床に置き, 炎を作って最初の更新をする
static void Lamplort_Init(Lamplort* p) {
  Coords32 c;
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (FLAG(gSystemSaveData.flags, MOD_LAMPLORT) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sLamplortHitboxDefs, 12, NULL);
  } else {
    INIT_BODY(p, sLamplortHitboxDefs, 8, NULL);
  }
  HitboxBody_SetOnHit(Lamplort_OnHit, &p->body);
  p->x_b4 = p->pos.x;
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  if (p->work[0] == 0) {
    p->xflip = 0;
  } else {
    p->xflip = 1;
  }
  SET_FACING(p, p->xflip);
  p->elfx = NULL;
  p->work[2] = 0;
  p->pos.y = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
  p->link = (Entity*)CreateLamplortFlame((Entity*)p, &c, p->xflip, 0);
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 0));
    UpdateSpriteAnimation(p);
  }
  p->hitSide = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  Lamplort_Update(p);
}

bool32 FUN_0806c81c(Lamplort* p);
bool32 FUN_0806c824(Lamplort* p);
bool32 FUN_0806c8c8(Lamplort* p);
bool32 FUN_0806c9c0(Lamplort* p);
bool32 true_0806cac4(Lamplort* p);
bool32 FUN_0806cb58(Lamplort* p);
bool32 FUN_0806cc00(Lamplort* p);
static bool32 true_0806cd48(Lamplort* _);
static bool32 FUN_0806cda4(Lamplort* _);
static bool32 FUN_0806cdac(Lamplort* _);

static const LamplortBoolFunc sLamplortUpdates1[10] = {
    FUN_0806c81c,
    FUN_0806c824,
    FUN_0806c8c8,
    FUN_0806c9c0,
    true_0806cac4,
    FUN_0806cb58,
    FUN_0806cc00,
    true_0806cd48,
    FUN_0806cda4,
    FUN_0806cdac,
};  // 0x08366540

void Lamplort_Mode0(Lamplort* p);
static void Lamplort_Mode1(Lamplort* p);
void Lamplort_Mode2(Lamplort* p);
void Lamplort_Mode3(Lamplort* p);
static void Lamplort_Mode4(Lamplort* p);
static void Lamplort_Mode5(Lamplort* p);
void Lamplort_Mode6(Lamplort* p);
static void Lamplort_Mode7(Lamplort* p);
static void Lamplort_Mode8(Lamplort* _);
static void Lamplort_Mode9(Lamplort* p);

static const LamplortFunc sLamplortUpdates2[10] = {
    Lamplort_Mode0,
    Lamplort_Mode1,
    Lamplort_Mode2,
    Lamplort_Mode3,
    Lamplort_Mode4,
    Lamplort_Mode5,
    Lamplort_Mode6,
    Lamplort_Mode7,
    Lamplort_Mode8,
    Lamplort_Mode9,
};  // 0x08366568

static bool32 FUN_0806ce5c(Lamplort* _);

static bool32 FUN_0806ce5c(Lamplort* _);
static bool32 Lamplort_ApplyElementHit(Lamplort* p);

static void Lamplort_Update(Lamplort* p) {
  if (((p->body).status & BODY_STATUS_DEAD) || !FUN_0806ce5c(p)) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Lamplort_Die(p);
    return;
  }
  if (IsFrozen(p)) {
    ((LamplortFlame*)(p->link))->signals |= 2;
    if (p->elfx == NULL) {
      p->mode[1] = 1, p->mode[2] = 0;
    }
  }
  (sLamplortUpdates1[p->mode[1]])(p);
  Lamplort_ApplyElementHit(p);
  if (p->mode[1] != 7 && p->mode[1] != 9 && IsFrozen(p)) {
    p->unk_ba = p->mode[1];
    return;
  }
  (sLamplortUpdates2[p->mode[1]])(p);
}

// 倒されたとき, 斬られていれば破片を飛ばしてから, そうでなければその場で, 煙と破片を出して消える
void Lamplort_Die(Lamplort* p) {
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
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 10));
      if ((p->body).status & BODY_STATUS_DEAD) {
        if ((p->body).status & BODY_STATUS_SLASHED) {
          p->mode[2] = 1;
        } else {
          p->mode[2] = 10;
        }
      } else {
        p->mode[2] = 10;
      }
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      FALLTHROUGH;
    }
    case 1:
    case 10: {
      p->mode[2]++;
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 10));
      UpdateSpriteAnimation(p);
      p->work[3] = 0;
      VELOCITY(p)->y = 0;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateLamplortDebrisBody(&c, p->xflip);
      if (p->hitSide == 0xFF) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else if (p->hitSide == 0xFE) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      } else if (pZero2->pos.x > p->pos.x) {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
      } else {
        CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
      }
      TryDropItem(3, &p->pos);
      p->work[2] = 36;
      p->mode[2]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(8);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        {
          u32 n = RANDOM(gRng) & 3;
          Coords32 c2;
          c2.x = p->pos.x;
          c2.y = p->pos.y;
          CreateLamplortDebrisParts(&c2, p->xflip, MOTION(OM025_LAMPLORT, 12), n);
          CreateLamplortDebrisParts(&c2, p->xflip, MOTION(OM025_LAMPLORT, 13), n);
          CreateLamplortDebrisParts(&c2, p->xflip, MOTION(OM025_LAMPLORT, 14), n);
        }
        PlaySound(SE_ENEMY_EXPLODE);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        return;
      }
      if (p->work[2] == 0 || --p->work[2] != 0) return;
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreateLamplortDebrisParts(&c2, p->xflip, MOTION(OM025_LAMPLORT, 12), n);
        CreateLamplortDebrisParts(&c2, p->xflip, MOTION(OM025_LAMPLORT, 13), n);
        CreateLamplortDebrisParts(&c2, p->xflip, MOTION(OM025_LAMPLORT, 14), n);
      }
      PlaySound(SE_ENEMY_EXPLODE);
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
    case 11: {
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(8);
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      PlaySound(SE_ENEMY_EXPLODE);
      TryDropItem(3, &p->pos);
      {
        u32 n = RANDOM(gRng) & 3;
        Coords32 c2;
        c2.x = p->pos.x;
        c2.y = p->pos.y;
        CreateLamplortDebrisParts(&c2, p->xflip, MOTION(OM025_LAMPLORT, 12), n);
        CreateLamplortDebrisParts(&c2, p->xflip, MOTION(OM025_LAMPLORT, 13), n);
        CreateLamplortDebrisParts(&c2, p->xflip, MOTION(OM025_LAMPLORT, 14), n);
      }
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      return;
    }
  }
}

void Lamplort_Disappear(Lamplort* p) { DeleteEnemy((Entity*)p); }

bool32 FUN_0806c81c(Lamplort* p) { return TRUE; }

void Lamplort_Mode0(Lamplort* p) {}

bool32 FUN_0806c824(Lamplort* p) { return TRUE; }

static void Lamplort_Mode1(Lamplort* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 40;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[0]);
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 0));
      SET_FACING(p, p->xflip);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_0806c8c8(Lamplort* p) { return TRUE; }

// 炎を出す構えのアニメを流し, 画面に入っているかを見ながら, 終わったら火を吹くモードへ
void Lamplort_Mode2(Lamplort* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 4));
      Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[0]);
      ((LamplortFlame*)(p->link))->signals |= 1;
      p->work[2] = 0;
      PlaySound(SE_UNK_11f);
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
        p->work[3] = FALSE;
      } else {
        p->work[3] = TRUE;
      }
      SET_FACING(p, p->xflip);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!p->work[3]) {
        if (Camera_GetDistance(CAM, &p->pos) <= PIXEL(64)) p->work[3] = TRUE;
      } else {
        if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) p->work[3] = FALSE;
      }
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_0806c9c0(Lamplort* p) { return TRUE; }

// 255 フレームの間火を吹き続け, 16 フレームごとに音を鳴らし, 終わったら炎をしまうモードへ
void Lamplort_Mode3(Lamplort* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 6));
      Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[0]);
      SET_FACING(p, p->xflip);
      p->work[2] = 255;
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
        p->work[3] = FALSE;
      } else {
        p->work[3] = TRUE;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] % 16 == 0) PlaySound(SE_UNK_11f);
      if (!p->work[3]) {
        if (Camera_GetDistance(CAM, &p->pos) <= PIXEL(64)) p->work[3] = TRUE;
      } else {
        if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) p->work[3] = FALSE;
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 true_0806cac4(Lamplort* p) { return TRUE; }

static void Lamplort_Mode4(Lamplort* p) {
  switch (p->mode[2]) {
    case 0: {
      LamplortFlame* flame;
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 8));
      Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[0]);
      flame = (LamplortFlame*)(p->link);
      flame->signals |= 2;
      SET_FACING(p, p->xflip);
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

bool32 FUN_0806cb58(Lamplort* p) { return TRUE; }

static void Lamplort_Mode5(Lamplort* p) {
  switch (p->mode[2]) {
    case 0: {
      LamplortFlame* flame;
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 1));
      Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[0]);
      SET_FACING(p, p->xflip);
      flame = (LamplortFlame*)(p->link);
      flame->signals |= 2;
      p->work[2] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (p->work[2] == 0 || --p->work[2] == 0) {
          p->mode[1] = 6, p->mode[2] = 0;
        }
      }
      break;
    }
  }
}

bool32 FUN_0806cc00(Lamplort* p) { return TRUE; }

// その場で振り向き, 振り向いたコマで向きを入れ替えてから, 構え直すモードへ
void Lamplort_Mode6(Lamplort* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM025_LAMPLORT, 2));
      Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[5]);
      SET_FACING(p, p->xflip);
      p->work[3] = 0;
      p->work[2] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        u8 n = ++p->work[3];
        if (n > 2) {
          p->mode[2]++;
        } else {
          p->work[2] = 8;
          if (n == 2) SetSpriteAnimation(p, sLamplortTurnMotions[p->work[3]]);
          if (p->work[3] == 1) {
            Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[5]);
          } else {
            Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[0]);
          }
        }
        if (p->work[3] == 1) {
          p->xflip ^= 1;
          SET_FACING(p, p->xflip);
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

static bool32 true_0806cd48(Lamplort* _) { return TRUE; }

static void Lamplort_Mode7(Lamplort* p) {
  if (p->mode[2] == 0) {
    LamplortFlame* flame;
    Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[7]);
    flame = (LamplortFlame*)(p->link);
    flame->signals |= 2;
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->elfx)) {
    Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[0]);
    p->elfx = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

static bool32 FUN_0806cda4(Lamplort* _) { return TRUE; }

static void Lamplort_Mode8(Lamplort* _) {}

static bool32 FUN_0806cdac(Lamplort* _) { return TRUE; }

static void Lamplort_Mode9(Lamplort* p) {
  if (p->mode[2] == 0) {
    LamplortFlame* flame;
    Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[7]);
    flame = (LamplortFlame*)(p->link);
    flame->signals |= 2;
    VELOCITY(p)->y = 0;
    p->mode[2]++;
  }
  if (Element_IsEffectDone(p->elfx)) {
    Hitbox_SetDefs(&p->body, &sLamplortHitboxDefs[0]);
    p->elfx = NULL;
    p->mode[1] = 1, p->mode[2] = 0;
  }
}

static const Coords32 sLamplortElementCoord;

static bool32 Lamplort_ApplyElementHit(Lamplort* p) {
  if ((p->elfx == NULL) && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = (void*)Element_ApplyEffect(0, (HitboxEntity*)p, &sLamplortElementCoord);
    if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        p->mode[1] = 7, p->mode[2] = 0;
      } else if ((p->body).hitElement == ELEMENT_ICE) {
        p->mode[1] = 9, p->mode[2] = 0;
      }
    }
  }
  return TRUE;
}

static bool32 FUN_0806ce5c(Lamplort* _) { return TRUE; }

// シールドブーメランなどで倒されたら攻撃の来た側を覚え, 盾をリコイルロッドで正面から突かれたら倒れるモードへ (倒されていても HP を 1 残す)
static void Lamplort_OnHit(HitboxBody* body, Coords32* c, Coords32* _) {
  const HitboxDef* def = (body->opponent)->hitDef;
  Lamplort* p;
  if ((def->attr.atk.type == ATK_SHIELD_BOOMERANG) || (def->attr.atk.type == ATK_UNK14) || (def->attr.atk.type == ATK_UNK15)) {
    p = (Lamplort*)body->owner;
    if ((p->body).status & BODY_STATUS_DEAD) {
      if (p->pos.x < c->x) {
        p->hitSide = 0xFF;
      } else {
        p->hitSide = 0xFE;
      }
    }
  }
  if (body->hitDef->kind == HITBOX_GUARD && (((body->opponent)->hitDef->attr.hurtMask & (0xFF | (ATKFLAG_ENCHANTABLE << 16))) == (ATK_ROD | (ATKFLAG_ENCHANTABLE << 16)))) {
    p = (Lamplort*)body->owner;
    if (!(p->mode[1] == 5 || p->mode[1] == 6)) {
      if (!(p->flags & X_FLIP)) {
        if (pZero2->pos.x < p->pos.x) {
          p->mode[1] = 5, p->mode[2] = 0;
        }
      } else {
        if (pZero2->pos.x > p->pos.x) {
          p->mode[1] = 5, p->mode[2] = 0;
        }
      }
      if ((p->body).status & BODY_STATUS_DEAD) (p->body).hp = 1;
    }
  }
}

static const HitboxDef sLamplortHitboxDefs[8] = {
    {
     kind : HITBOX_GUARD,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     hardness : METAL,
     remaining : 4,
     range : {-PIXEL(9), -PIXEL(14), PIXEL(26), PIXEL(28)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 3,
     layer : {noDamage : 0xFFFFFFFF},
     range : {-PIXEL(8), -PIXEL(14), PIXEL(24), PIXEL(28)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     remaining : 2,
     range : {PIXEL(10), -PIXEL(14), PIXEL(14), PIXEL(28)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(6), -PIXEL(14), PIXEL(31), PIXEL(28)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(23), -PIXEL(14), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     hardness : METAL,
     remaining : 1,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(2), -PIXEL(12), PIXEL(22), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(11), PIXEL(20), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     remaining : 0,
     range : {PIXEL(2), -PIXEL(12), PIXEL(22), PIXEL(20)},
     },
};  // 0x08366590

static const Coords32 sLamplortElementCoord = {PIXEL(0), -PIXEL(10)};
