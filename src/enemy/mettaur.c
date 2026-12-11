#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "projectile.h"
#include "random.h"
#include "score.h"
#include "solid_id.h"
#include "stagerun.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct MettaurSwim {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 hitDx;          // 0xB4, 攻撃を受けたときのゼロとの x の差
  Coords32 home;      // 0xB8, 置かれた位置
  u16 shotWait;       // 0xC0, ヘリメットールが次に撃つまでのフレーム数
  bool8 inTerrain;    // 0xC2, 置かれた位置が地形の中
  u8 unk_c3;          // 0xC3
} MettaurSwim;
static_assert(sizeof(MettaurSwim) == sizeof(Enemy));

typedef void (*MettaurSwimFunc)(MettaurSwim*);

void CreateMettaurPropellerDebris(Entity* e, Coords32* c);

// メットールRW (work[0] = 0, 3), ヘリメットールRW (1, プロペラは 4), スイムメットールRW (2) をまとめて扱う

static void MettaurSwim_Init(MettaurSwim* p);
static void MettaurSwim_Update(MettaurSwim* p);
static void MettaurSwim_Die(MettaurSwim* p);

const EnemyRoutine gMettaurRoutine = {
    [ENTITY_INIT] = (void*)MettaurSwim_Init,
    [ENTITY_UPDATE] = (void*)MettaurSwim_Update,
    [ENTITY_DIE] = (void*)MettaurSwim_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static MettaurSwim* CreateMettaur(s32 x, s32 y, u8 kind) {
  MettaurSwim* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_METTAUR);
    p->pos.x = x, p->pos.y = y;
    p->work[0] = kind;
  }
  return p;
}

// 足もとに床があるか
static bool8 MettaurSwim_IsOnFloor(MettaurSwim* p) {
  s32 val = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(8));
  if (val < 0) return TRUE;
  return FALSE;
}

static const HitboxDef sMettaurSwimHitboxDefs[8] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(6), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(6), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(8), PIXEL(16), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(8), PIXEL(16), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(24), PIXEL(16), PIXEL(6)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(24), PIXEL(16), PIXEL(6)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 2,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(6), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(6), PIXEL(16), PIXEL(16)},
     },
};  // 0x08368814

static void MettaurSwim_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);
static const u8 sMettaurSwimInitModes[6];
static const MotionID sMettaurSwimMotions[4];

static void MettaurSwim_CheckFall(MettaurSwim* p);
static void MettaurSwim_CheckRecoil(MettaurSwim* p);
static void nop_08089268(MettaurSwim* p);

static const MettaurSwimFunc sMettaurSwimInitializers[13] = {
    MettaurSwim_CheckFall,
    MettaurSwim_CheckFall,
    MettaurSwim_CheckFall,
    MettaurSwim_CheckFall,
    MettaurSwim_CheckFall,
    MettaurSwim_CheckRecoil,
    MettaurSwim_CheckRecoil,
    nop_08089268,
    MettaurSwim_CheckRecoil,
    nop_08089268,
    nop_08089268,
    nop_08089268,
    nop_08089268,
};

static void MettaurSwim_Mode0(MettaurSwim* p);
static void MettaurSwim_Mode1(MettaurSwim* p);
static void MettaurSwim_Mode2(MettaurSwim* p);
static void MettaurSwim_Mode3(MettaurSwim* p);
static void MettaurSwim_Mode4(MettaurSwim* p);
static void MettaurSwim_Mode5(MettaurSwim* p);
void MettaurSwim_Mode6(MettaurSwim* p);
static void MettaurSwim_Mode7(MettaurSwim* p);
static void MettaurSwim_Mode8(MettaurSwim* p);
void MettaurSwim_Mode9(MettaurSwim* p);
static void MettaurSwim_Mode10(MettaurSwim* p);
static void MettaurSwim_Mode11(MettaurSwim* p);
static void MettaurSwim_Mode12(MettaurSwim* p);

static const MettaurSwimFunc sMettaurSwimUpdates[13] = {
    MettaurSwim_Mode0,
    MettaurSwim_Mode1,
    MettaurSwim_Mode2,
    MettaurSwim_Mode3,
    MettaurSwim_Mode4,
    MettaurSwim_Mode5,
    MettaurSwim_Mode6,
    MettaurSwim_Mode7,
    MettaurSwim_Mode8,
    MettaurSwim_Mode9,
    MettaurSwim_Mode10,
    MettaurSwim_Mode11,
    MettaurSwim_Mode12,
};

static void MettaurSwim_Death0(MettaurSwim* p);
static void MettaurSwim_Mode12(MettaurSwim* p);
static void MettaurSwim_Death2(MettaurSwim* p);

static const MettaurSwimFunc sMettaurSwimDeads[3] = {
    MettaurSwim_Death0,
    MettaurSwim_Mode12,
    MettaurSwim_Death2,
};

// 縦横に動かして地形から押し出す (戻り値は返していない)
static u8 MettaurSwim_Move(MettaurSwim* p, s32 dx, s32 dy) {
  s32 n;
  if (dy != 0) {
    p->pos.y += dy;
    if (dy < 0) {
      n = Collision_PushOutDown(p->pos.x, p->pos.y - PIXEL(16));
      if (n > 0) p->pos.y += n;
    } else {
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) p->pos.y += n;
    }
  }
  if (dx != 0) {
    p->pos.x += dx;
    if (dx < 0) {
      n = Collision_PushOutRight(p->pos.x, p->pos.y - PIXEL(8));
      if (n > 0) p->pos.x += n;
    } else {
      n = Collision_PushOutLeft(p->pos.x, p->pos.y - PIXEL(8));
      if (n < 0) p->pos.x += n;
    }
  }
}

// 水中を縦横に動いて地形から押し出す (置かれた位置が地形の中なら抜けるまですり抜ける), 水面より上には出ず, 水面で止められたかを返す
static bool8 MettaurSwim_Swim(MettaurSwim* p, s32 dx, s32 dy) {
  bool8 ret = FALSE;
  if (!p->inTerrain) {
    s32 n;
    if (dx != 0) {
      p->pos.x += dx;
      if (dx > 0) {
        n = Collision_PushOutLeft(p->pos.x, p->pos.y);
        if (n < 0) p->pos.x += n;
      } else {
        n = Collision_PushOutRight(p->pos.x, p->pos.y);
        if (n > 0) p->pos.x += n;
      }
    }
    if (dy != 0) {
      p->pos.y += dy;
      if (dy > 0) {
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0) p->pos.y += n;
      } else {
        n = Collision_PushOutDown(p->pos.x, p->pos.y);
        if (n > 0) p->pos.y += n;
      }
    }
  } else {
    p->pos.x += dx;
    p->pos.y += dy;
    if (!Collision_GetAttrAt(p->pos.x, p->pos.y)) p->inTerrain = FALSE;
  }
  if (p->pos.y < gWorld.sea + PIXEL(16)) {
    p->pos.y = gWorld.sea + PIXEL(16);
    ret = TRUE;
  }
  return ret;
}

// 頭の上と足もとを見て, 天井と床の両方に挟まっているかを返す
static bool8 MettaurSwim_IsWedged(MettaurSwim* p) {
  u8 hit[2];
  s32 x, y;
  hit[0] = hit[1] = 0;
  x = p->pos.x;
  y = p->pos.y - PIXEL(16);
  if (Collision_PushOutDown(x, y) > 0) hit[0] = 1;
  x = p->pos.x;
  y = p->pos.y + PIXEL(1);
  if (Collision_PushOutUp(x, y) < 0) hit[1] = 1;
  return hit[0] & hit[1];
}

// プロペラが壊れたとき, 頭の上に煙を出してプロペラの破片を飛ばす
static void MettaurSwim_BreakPropeller(MettaurSwim* p) {
  Coords32 c;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(20);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
  CreateMettaurPropellerDebris((Entity*)p, &c);
}

// スイムメットールが水面より上に置かれていたら消える, そうでなければ種類ごとのモードと見た目を決め, ヘリメットールにはプロペラ (work[0] == 4) を付け, 床に置いて最初の更新をする
static void MettaurSwim_Init(MettaurSwim* p) {
  if (p->work[0] == 2 && p->pos.y < gWorld.sea + PIXEL(16)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sMettaurSwimInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  INIT_BODY(p, sMettaurSwimHitboxDefs, 2, NULL);
  HitboxBody_SetOnHit(MettaurSwim_OnHit, &p->body);
  (p->home).x = p->pos.x;
  (p->home).y = p->pos.y;
  if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
    p->inTerrain = TRUE;
  } else {
    p->inTerrain = FALSE;
  }
  if (p->work[0] != 4) {
    EnableSpriteAnimation_Normal(p);
    SET_FACING(p, pZero2->pos.x - p->pos.x > 0);
    p->flags |= DISPLAY;
    SetSpriteAnimation(p, sMettaurSwimMotions[p->work[0]]);
  }
  if (p->work[0] == 1) {
    MettaurSwim* q = AllocEntityLast(gEnemyHeaderPtr);
    if (q != NULL) {
      INIT_ENEMY_ROUTINE(q, ENEMY_METTAUR);
      q->work[0] = 4;
      q->owner = (Entity*)p;
    }
  }
  if (p->work[0] == 0 || p->work[0] == 3) {
    p->pos.y += PIXEL(8) - 1;
    if (Collision_GetAttrAt(p->pos.x, p->pos.y)) p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  }
  if (IsFrozen(p)) {
    (sMettaurSwimInitializers[p->mode[1]])(p);
    (sMettaurSwimUpdates[p->mode[1]])(p);
  }
  MettaurSwim_Update(p);
}

// 画面から離れたら消え, 挟まれたら倒れる, プロペラは親が倒れるか自分が壊されたら消えて親をふつうのメットールとして落とす, 凍っている間は 1 回だけ更新して止まり, そうでなければ mode[1] の判定と処理を呼ぶ
static void MettaurSwim_Update(MettaurSwim* p) {
  MettaurSwim* parent = (MettaurSwim*)p->owner;
  if (p->work[0] == 0 || p->work[0] == 3) {
    if (Camera_GetDistance(CAM, &p->pos) > PIXEL(128)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if (MettaurSwim_IsWedged(p)) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      p->mode[1] = 2;
      MettaurSwim_Die(p);
      return;
    }
  }
  if (p->work[0] == 4) {
    if (parent->mode[0] > ENTITY_DIE) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if (parent->mode[0] > ENTITY_UPDATE) {
      MettaurSwim_BreakPropeller(parent);
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if ((p->body).status & BODY_STATUS_DEAD) {
      s32 x, y;
      u8 hit;
      MettaurSwim_BreakPropeller(parent);
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      x = parent->pos.x;
      y = parent->pos.y;
      hit = MettaurSwim_Move(parent, 0, 1);
      hit |= MettaurSwim_Move(parent, 0, -1);
      parent->pos.x = x;
      parent->pos.y = y;
      if (hit & 1) {
        SET_ENEMY_ROUTINE(parent, ENTITY_DIE);
        MettaurSwim_Die(parent);
        return;
      }
      SetSpriteAnimation(parent, MOTION(OM221_METTAUR, 7));
      UpdateSpriteAnimation(parent);
      parent->mode[1] = 8, parent->mode[2] = 0;
      return;
    }
  } else if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    if (((p->body).status & BODY_STATUS_RECOILED) && p->work[0] != 2) {
      p->mode[1] = 1;
    } else {
      p->mode[1] = 0;
    }
    MettaurSwim_Die(p);
    return;
  }
  if (p->mode[1] != 12) {
    if (p->mode[3] == 0 && IsFrozen(p)) p->mode[3] = 1;
    if (p->mode[3] != 0) {
      if (p->work[0] == 0 || p->work[0] == 3) {
        s32 n = Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(4));
        if (n != 0) MettaurSwim_Move(p, n, 0);
        if (Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(4))) p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      } else {
        MettaurSwim_Swim(p, 0, 0);
      }
      if (p->mode[3] == 1) {
        UpdateSpriteAnimation(p);
        p->mode[3] = 2;
      }
      if (!IsFrozen(p)) p->mode[3] = 0;
      if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) != (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) return;
      if (p->work[0] == 2) return;
    }
  }
  (sMettaurSwimInitializers[p->mode[1]])(p);
  (sMettaurSwimUpdates[p->mode[1]])(p);
}

static void MettaurSwim_Die(MettaurSwim* p) { (sMettaurSwimDeads[p->mode[1]])(p); }

// 攻撃を受けたらゼロとの x の差を覚える, スノーボードにぶつけられたら倒れる
static void MettaurSwim_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  MettaurSwim* p = (MettaurSwim*)body->owner;
  Entity* q = (body->opponent)->owner;
  if ((body->hitStatus & BODY_STATUS_HIT_NO_DAMAGE) && q->kind == ENTITY_SOLID && q->id == SOLID_SNOWBOARD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[1] = 0;
  }
  p->hitDx = pZero2->pos.x - p->pos.x;
}

static void nop_08089268(MettaurSwim* _) {}

// 足もとに床がなければ Mode5 で落ち, リコイルロッドで突かれたら Mode12 に移る
static void MettaurSwim_CheckFall(MettaurSwim* p) {
  if (!MettaurSwim_IsOnFloor(p)) p->mode[1] = 5, p->mode[2] = 0;
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 12, p->mode[2] = 0;
}

// リコイルロッドで突かれたら Mode12 に移る
static void MettaurSwim_CheckRecoil(MettaurSwim* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 12, p->mode[2] = 0;
}

// ヘルメットに隠れて 60 フレーム待ち, ゼロが横 PIXEL(96) 以内に来たら Mode1 に移る, ベルトコンベアには流される
static void MettaurSwim_Mode0(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->x = 0;
      p->work[2] = 60;
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[0]);
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0) {
        p->work[2]--;
      } else if (((pZero2->pos.x - p->pos.x >= 0) ? pZero2->pos.x - p->pos.x : p->pos.x - pZero2->pos.x) < PIXEL(96)) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      MettaurSwim_Move(p, Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(4)), PIXEL(8));
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// ゼロの方を向いて, 前が壁なら Mode0 に戻る, 顔を出したあと, 置かれた位置から PIXEL(112) より離れてさらに離れる向きなら Mode4 (撃つ) に, そうでなければ乱数で Mode3 (歩く) か Mode4 に移る
static void MettaurSwim_Mode1(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      bool8 isRight = pZero2->pos.x - p->pos.x > 0;
      SET_FACING(p, isRight);
      if (Collision_GetAttrAt(p->pos.x - PIXEL(10) + isRight * PIXEL(20), p->pos.y - PIXEL(8))) {
        p->mode[1] = 0, p->mode[2] = 0;
        MettaurSwim_Mode0(p);
        return;
      }
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        s32 d = p->pos.x - (p->home).x;
        // FAKEMATCH(is-behind-temp): home が後ろにあるか (home から離れる向きに進んでいるか)
        s8 leftOfHome = d < 0;
        if (IS_BEHIND(p, leftOfHome)) {
          if (abs(d) > PIXEL(112)) {
            p->mode[1] = 4, p->mode[2] = 0;
            return;
          }
        }
        if ((RANDOM(gRng) & 15) < 10) {
          p->mode[1] = 3, p->mode[2] = 0;
        } else {
          p->mode[1] = 4, p->mode[2] = 0;
        }
      }
      MettaurSwim_Move(p, Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(4)), PIXEL(8));
      break;
    }
  }
}

// ヘルメットから顔を出してはまた隠れるアニメを順に流して Mode0 に戻る, ベルトコンベアには流される
static void MettaurSwim_Mode2(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 13));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
  MettaurSwim_Move(p, Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(4)), PIXEL(8));
}

// 向いている方へ最大 90 フレーム歩き, 前が壁か, 置かれた位置から PIXEL(160) より離れたら Mode2 に移る, ベルトコンベアには流される
static void MettaurSwim_Mode3(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(1.5);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(1.5) * 2 : 0;
      // FAKEMATCH(plus-minus-n)
      UNK_COORD(p)->x = -PIXEL(10);
      UNK_COORD(p)->x += (p->flags & X_FLIP) ? PIXEL(10) * 2 : 0;
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[2]);
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 5));
      p->work[2] = 90;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 d;
      s8 leftOfHome;
      UpdateSpriteAnimation(p);
      d = p->pos.x - (p->home).x;
      // FAKEMATCH(is-behind-temp): home が後ろにあるか (home から離れる向きに進んでいるか)
      leftOfHome = d < 0;
      if (IS_BEHIND(p, leftOfHome)) {
        if (abs(d) > PIXEL(160)) {
          p->mode[1] = 2, p->mode[2] = 0;
          return;
        }
      }
      if (--p->work[2] == 0 || Collision_GetAttrAt(p->pos.x + UNK_COORD(p)->x, p->pos.y - PIXEL(8))) p->mode[1] = 2, p->mode[2] = 0;
      MettaurSwim_Move(p, VELOCITY(p)->x + Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(4)), PIXEL(8));
      break;
    }
  }
}

// ゼロの方を向き, 30 フレーム目に前へ弾を 1 発撃って, 60 フレームで Mode2 に移る, ベルトコンベアには流される
static void MettaurSwim_Mode4(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      bool8 isRight;
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[2]);
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 4));
      isRight = pZero2->pos.x - p->pos.x > 0;
      SET_FACING(p, isRight);
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 30) {
        Coords32 c;
        bool32 isRight = (p->flags & X_FLIP) != 0;
        // FAKEMATCH(plus-minus-n)
        c.x = p->pos.x - PIXEL(6);
        c.x += isRight * PIXEL(12);
        c.y = p->pos.y - PIXEL(2);
        PlaySound(SE_ENEMY_SHOT);
        CreateLemon(&c, PIXEL(2), isRight * 128);
      }
      if (p->work[2] == 0) p->mode[1] = 2, p->mode[2] = 0;
      MettaurSwim_Move(p, Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(4)), PIXEL(8));
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 横の勢いを弱めながら落ち, 床に着いたら顔を出すアニメを流して Mode0 に戻る, ベルトコンベアには流される
static void MettaurSwim_Mode5(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[0]);
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 1));
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      MettaurSwim_Move(p, VELOCITY(p)->x, VELOCITY(p)->y);
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.94));
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (MettaurSwim_IsOnFloor(p)) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      MettaurSwim_Move(p, Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(4)), PIXEL(1));
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 13));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      MettaurSwim_Move(p, Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(4)), PIXEL(1));
      break;
    }
  }
}

// ヘリメットールとして置かれた位置の左右に 8 の字を描いて飛び, 120 フレームごとに左下と右下へ弾を撃つ
// 命令数は一致 (142), 残差は中心の x と work[2] の写しのレジスタだけ (原典は x を r4, 写しを r3), 128 - a を別の変数にして畳まれるのは解消, u8 の角度 / x を両方の分岐で共通にするのは試済
NON_MATCH void MettaurSwim_Mode6(MettaurSwim* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[2]);
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 6));
      p->work[2] = 0;
      p->work[3] = 0;
      p->shotWait = 120;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      u8 a;
      p->work[2]++;
      a = p->work[2];
      if (a == 0) p->work[3] ^= 1;
      if (p->work[3]) {
        s32 x = (p->home).x + PIXEL(24);
        s32 t = 128 - a;
        p->pos.x = x + COS(t) * 24;
        p->pos.y = (p->home).y + SIN(t) * 32;
      } else {
        p->pos.x = (p->home).x - PIXEL(24) + COS(a) * 24;
        p->pos.y = (p->home).y + SIN(a) * 32;
      }
      if (--p->shotWait == 0) {
        Coords32 c;
        p->shotWait = 120;
        PlaySound(SE_ENEMY_SHOT);
        c.x = p->pos.x - PIXEL(8);
        c.y = p->pos.y + PIXEL(4);
        CreateLemon(&c, PIXEL(2), 0xE0);
        c.x = p->pos.x + PIXEL(8);
        c.y = p->pos.y + PIXEL(4);
        CreateLemon(&c, PIXEL(2), 0xA0);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/MettaurSwim_Mode6.inc");
#endif
}

// 親 (owner) に重なってついて回る
static void MettaurSwim_Mode7(MettaurSwim* p) {
  Entity* parent = p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[4]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = parent->pos.x;
      p->pos.y = parent->pos.y;
      break;
    }
  }
}

// ふつうのメットール (work[0] = 0) になって落ち, 床に着いたら起き上がって Mode0 に移る
static void MettaurSwim_Mode8(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[0] = 0;
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[0]);
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 7));
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      MettaurSwim_Move(p, 0, VELOCITY(p)->y);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      MettaurSwim_Move(p, 0, VELOCITY(p)->y);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (MettaurSwim_IsOnFloor(p)) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 14));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      MettaurSwim_Move(p, 0, VELOCITY(p)->y);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 0, p->mode[2] = 0;
      break;
    }
  }
}

// スイムメットールとして, ゼロの方へ 8 方向に丸めた向きで泳いで勢いよく進み, 置かれた位置から PIXEL(160) より先へは行かず, 60 フレームで Mode10 に移る
// 残差は角度を 8 方向に丸めるところのレジスタだけ (原典は ArcTan2 の結果を r5 に置いて +16 を r0 で作り, 0xE0 を r5 に置いて and する), 1 つの変数で += / &= する, dir = (dir + 16) & 0xE0, 0xE0 & (...), 1 式で書く, u8 / s32 にする, 宣言順を変える, & ~31, COS / SIN の中に直接書く, childre_obj と同じく (u8)(angle + 16) >> 5 で方向の番号にして * 32 で戻す, angle を u8 にするのは試済
NON_MATCH void MettaurSwim_Mode9(MettaurSwim* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      u32 dir, angle;
      s32 dx, dy;
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[2]);
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 9));
      dx = pZero2->pos.x - p->pos.x;
      dy = pZero2->pos.y - p->pos.y - PIXEL(16);
      angle = ArcTan2(dx >> 8, dy >> 8) >> 8;
      dir = (angle + 16) & 0xE0;
      VELOCITY(p)->x = COS(dir) * 2;
      SET_FACING(p, VELOCITY(p)->x > 0);
      VELOCITY(p)->y = SIN(dir) * 2;
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      if (MettaurSwim_Swim(p, VELOCITY(p)->x, VELOCITY(p)->y) && p->work[2] > 1) p->work[2]--;
      n = p->pos.x - (p->home).x;
      if (n > PIXEL(160)) p->pos.x = (p->home).x + PIXEL(160);
      if (n < -PIXEL(160)) p->pos.x = (p->home).x - PIXEL(160);
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.98));
      VELOCITY(p)->y = Q8_MUL(VELOCITY(p)->y, Q8(0.98));
      if (--p->work[2] == 0) p->mode[1] = 10, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/MettaurSwim_Mode9.inc");
#endif
}

// スイムメットールとして, ゼロの方を向いてゆっくり沈みながら 30 フレーム待ち, Mode9 でまた泳ぐ (mode[2] が 2 以降は着地や向き直りのアニメ)
static void MettaurSwim_Mode10(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[2]);
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool8 isRight = pZero2->pos.x - p->pos.x > 0;
      SET_FACING(p, isRight);
      MettaurSwim_Swim(p, 0, VELOCITY(p)->y);
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(1.75)) VELOCITY(p)->y = PIXEL(1.75);
      if (--p->work[2] == 0) p->mode[1] = 9, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 10));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      MettaurSwim_Swim(p, 0, VELOCITY(p)->y);
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(1.75)) VELOCITY(p)->y = PIXEL(1.75);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 11));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      MettaurSwim_Move(p, 0, VELOCITY(p)->y);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (MettaurSwim_IsOnFloor(p)) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 6: {
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[0]);
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 15));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      MettaurSwim_Swim(p, 0, VELOCITY(p)->y);
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(1.75)) VELOCITY(p)->y = PIXEL(1.75);
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 8: {
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 11));
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      MettaurSwim_Swim(p, 0, VELOCITY(p)->y);
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(1.75)) VELOCITY(p)->y = PIXEL(1.75);
      if (--p->work[2] == 0) p->mode[1] = 11, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 泳ぐ姿勢に変わるアニメ (モーション 12) を流して Mode9 に移る
static void MettaurSwim_Mode11(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[0]);
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 12));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 9, p->mode[2] = 0;
      break;
    }
  }
}

// 倒されたら判定を消して煙を出し, スコア, ディスク, アイテムの判定をして次のフレームで消える
static void MettaurSwim_Death0(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      p->flags &= ~DISPLAY;
      EXIT_BODY(p);
      c.x = p->pos.x, c.y = p->pos.y - PIXEL(8);
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      if (p->work[0] == 2) {
        PlaySound(SE_UNK_31);
      } else {
        PlaySound(SE_ENEMY_EXPLODE);
      }
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      TryDropItem(4, &p->pos);
      p->mode[2]++;
      break;
    }
    case 1: {
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

// リコイルロッドで突かれたらゼロから離れる向きに吹き飛び, 地形か何かに当たったら倒れて消える
static void MettaurSwim_Mode12(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 len;
      Hitbox_SetDefs(&p->body, &sMettaurSwimHitboxDefs[6]);
      SetSpriteAnimation(p, MOTION(OM221_METTAUR, 2));
      VELOCITY(p)->x = p->pos.x - pZero2->pos.x;
      VELOCITY(p)->y = p->pos.y - (pZero2->pos.y + PIXEL(24));
      len = (VELOCITY(p)->x >> 8) * (VELOCITY(p)->x >> 8);
      len += (VELOCITY(p)->y >> 8) * (VELOCITY(p)->y >> 8);
      len = Sqrt(len) << 8;
      if (len != 0) {
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
        VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
        VELOCITY(p)->x *= 6;
        VELOCITY(p)->y *= 6;
      } else {
        VELOCITY(p)->x = PIXEL(6);
        VELOCITY(p)->y = 0;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y) || ((p->body).status & BODY_STATUS_HIT)) {
        p->mode[2] = 0;
        MettaurSwim_Death0(p);
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}

static void MettaurSwim_Death2(MettaurSwim* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      p->flags &= ~DISPLAY;
      EXIT_BODY(p);
      c.x = p->pos.x, c.y = p->pos.y - PIXEL(8);
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      if (p->work[0] == 2) {
        PlaySound(SE_UNK_31);
      } else {
        PlaySound(SE_ENEMY_EXPLODE);
      }
      p->mode[2]++;
      break;
    }
    case 1: {
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

static const u8 sMettaurSwimInitModes[6] = {0, 6, 9, 0, 7, 0};  // 0x08368948

static const MotionID sMettaurSwimMotions[4] = {
    MOTION(OM221_METTAUR, 0),
    MOTION(OM000_COMMON_FX, 6),
    MOTION(OM000_COMMON_FX, 9),
    MOTION(OM221_METTAUR, 0),
};  // 0x0836894E
