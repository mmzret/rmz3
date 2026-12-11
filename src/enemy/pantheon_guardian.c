#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct PantheonGuardian {
  HITBOX_ENTITY_HDR;
  // props (16bytes, offset: 0xB4..)
  s32 homeX;          // 0xB4, 置かれた x, ゼロがいないときはここから PIXEL(40) までを歩く
  bool8 hitFromLeft;  // 0xB8, 攻撃を受けたときにゼロが左にいたか, Mode5 でゼロの側を向いて反対へ下がる
  bool8 recoiled;     // 0xB9, リコイルロッドで飛ばされている
  u8 unk_ba;          // 0xBA
  u8 unk_bb;          // 0xBB
  u32 zeroAhead;      // 0xBC, 向いている側にいるゼロまでの x の距離, ゼロが後ろか高さが PIXEL(48) 以上離れていれば大きな値になる
  Entity* elfx;       // 0xC0, Element FX
} PantheonGuardian;
static_assert(sizeof(PantheonGuardian) == sizeof(Enemy));

typedef void (*PantheonGuardianFunc)(PantheonGuardian*);

VFX* CreatePGuardianDebrisUpperBody(Entity* e);
void CreatePGuardianDebrisParts(Entity* e, Coords32* c);

static const HitboxDef sPantheonGuardianHitboxDefs[];
static const Coords32 Coord_08365b70;

void PantheonGuardian_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

static void PantheonGuardian_Init(PantheonGuardian* p);
void PantheonGuardian_Update(PantheonGuardian* p);
void PantheonGuardian_Die(PantheonGuardian* p);

const EnemyRoutine gPantheonGuardianRoutine = {
    [ENTITY_INIT] = (void*)PantheonGuardian_Init,
    [ENTITY_UPDATE] = (void*)PantheonGuardian_Update,
    [ENTITY_DIE] = (void*)PantheonGuardian_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static void PantheonGuardian_Init(PantheonGuardian* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (FLAG(gSystemSaveData.flags, MOD_P_GUARDIAN_HP4) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sPantheonGuardianHitboxDefs, 14, NULL);
  } else {
    INIT_BODY(p, sPantheonGuardianHitboxDefs, 10, NULL);
  }
  HitboxBody_SetOnHit(PantheonGuardian_OnHit, &p->body);
  p->homeX = p->pos.x;
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->elfx = NULL;
  p->hitFromLeft = 0;
  p->recoiled = 0;

  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  if (pZero2->pos.x - p->pos.x < 0) {
    p->mode[1] = 1, p->mode[2] = 0;
  } else {
    p->mode[1] = 2, p->mode[2] = 0;
  }
  PantheonGuardian_Update(p);
}

void PantheonGuardian_CheckWalk(PantheonGuardian* p);
void PantheonGuardian_CheckFall(PantheonGuardian* p);
void PantheonGuardian_CheckAttack(PantheonGuardian* p);
void PantheonGuardian_CheckHurt(PantheonGuardian* p);
void PantheonGuardian_CheckElfx(PantheonGuardian* p);
void PantheonGuardian_CheckSlide(PantheonGuardian* p);
void PantheonGuardian_CheckRecoil(PantheonGuardian* p);

static const PantheonGuardianFunc sPantheonGuardianUpdates1[9] = {
    PantheonGuardian_CheckWalk,
    PantheonGuardian_CheckWalk,
    PantheonGuardian_CheckWalk,
    PantheonGuardian_CheckFall,
    PantheonGuardian_CheckAttack,
    PantheonGuardian_CheckHurt,
    PantheonGuardian_CheckElfx,
    PantheonGuardian_CheckSlide,
    PantheonGuardian_CheckRecoil,
};  // 0x08365A80

void PantheonGuardian_Mode0(PantheonGuardian* p);
void PantheonGuardian_Mode1(PantheonGuardian* p);
void PantheonGuardian_Mode2(PantheonGuardian* p);
void PantheonGuardian_Mode3(PantheonGuardian* p);
void PantheonGuardian_Mode4(PantheonGuardian* p);
void PantheonGuardian_Mode5(PantheonGuardian* p);
void PantheonGuardian_Mode6(PantheonGuardian* p);
void PantheonGuardian_Mode7(PantheonGuardian* p);
void PantheonGuardian_Mode8(PantheonGuardian* p);

static const PantheonGuardianFunc sPantheonGuardianUpdates2[9] = {
    PantheonGuardian_Mode0,
    PantheonGuardian_Mode1,
    PantheonGuardian_Mode2,
    PantheonGuardian_Mode3,
    PantheonGuardian_Mode4,
    PantheonGuardian_Mode5,
    PantheonGuardian_Mode6,
    PantheonGuardian_Mode7,
    PantheonGuardian_Mode8,
};  // 0x08365AA4

static const HitboxDef sPantheonGuardianHitboxDefs[7] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-2), PIXEL(-16), PIXEL(16), PIXEL(16)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-2), PIXEL(-16), PIXEL(16), PIXEL(32)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-16), PIXEL(-16), PIXEL(48), PIXEL(16)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(-2), PIXEL(-16), PIXEL(16), PIXEL(32)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(-16), PIXEL(16), PIXEL(16)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x01,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(0), PIXEL(-16), PIXEL(16), PIXEL(32)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_NEUTRAL,
           damage : 3,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(-2), PIXEL(-16), PIXEL(16), PIXEL(16)},
           },
};  // 0x08365AC8

static const Coords32 Coord_08365b70 = {0, -PIXEL(16)};

// 倒されるか天井に埋まったら倒れ, ベルトコンベアに流され, 属性エフェクトが付いている間か凍っている間は止まり, そうでなければゼロとの距離を測って mode[1] の処理を呼ぶ
void PantheonGuardian_Update(PantheonGuardian* p) {
  s32 n;
  PantheonGuardian_CheckRecoil(p);
  if (p->mode[1] == 8) {
    PantheonGuardian_Mode8(p);
    return;
  }
  if (((p->body).status & BODY_STATUS_DEAD) || Collision_GetAttrAt(p->pos.x, p->pos.y - PIXEL(30))) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    PantheonGuardian_Die(p);
    return;
  }
  n = Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(8));
  if (n != 0) {
    p->pos.x += n;
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  }
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) p->elfx = Element_ApplyEffect(0, (HitboxEntity*)p, &Coord_08365b70);
  if (p->elfx != NULL) {
    SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 4));
    UpdateSpriteAnimation(p);
    Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[1]);
    if (Element_IsEffectDone(p->elfx)) {
      Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[0]);
      p->elfx = NULL;
      p->mode[1] = 0, p->mode[2] = 0;
    }
    return;
  }
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 0));
    UpdateSpriteAnimation(p);
    Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[0]);
    p->mode[1] = 0, p->mode[2] = 0;
    return;
  }
  if (p->elfx != NULL && Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(8)) != 0) {
    p->pos.x += Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(8));
    if (Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(8))) p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y + PIXEL(8));
  }
  if (!(p->pos.y - pZero2->pos.y >= -PIXEL(48) && p->pos.y - pZero2->pos.y < PIXEL(48))) {
    p->zeroAhead = -1;
  } else if (p->flags & X_FLIP) {
    p->zeroAhead = pZero2->pos.x - p->pos.x;
  } else {
    p->zeroAhead = p->pos.x - pZero2->pos.x;
  }
  (sPantheonGuardianUpdates1[p->mode[1]])(p);
  (sPantheonGuardianUpdates2[p->mode[1]])(p);
}

// メットール化で消え, 斬られたら破片を出して倒れ込んでから爆発し, そうでなければ煙を出して消える, どちらもアイテム, スコア, ディスクの判定をする
void PantheonGuardian_Die(PantheonGuardian* p) {
  Coords32 c;
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  switch (p->mode[1]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 4));
      if (p->hitFromLeft) {
        SET_FACING(p, FALSE);
      } else {
        SET_FACING(p, TRUE);
      }
      if (((p->body).status & BODY_STATUS_DEAD) && !p->recoiled && ((p->body).status & BODY_STATUS_SLASHED) && Collision_GetAttrAt(p->pos.x, p->pos.y + 64)) {
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(20);
        if (p->hitFromLeft) {
          CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), FALSE);
        } else {
          CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), TRUE);
        }
        p->mode[1]++;
      } else {
        p->mode[1] = 10;
      }
      EXIT_BODY(p);
      FALLTHROUGH;
    }
    case 1:
    case 10: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1]++;
      break;
    }
    case 2: {
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 6));
      if (p->hitFromLeft) {
        SET_FACING(p, FALSE);
      } else {
        SET_FACING(p, TRUE);
      }
      CreatePGuardianDebrisUpperBody((Entity*)p);
      p->work[2] = 0;
      p->work[3] = 1;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->work[3] += p->work[2] >> 5;
      p->pos.y -= (SIN(p->work[2] + p->work[3]) - SIN(p->work[2])) * 10;
      if (p->hitFromLeft) {
        p->angle = p->work[2];
        p->pos.x -= (COS(p->work[2] + p->work[3]) - COS(p->work[2])) * 10;
        p->work[2] += p->work[3];
        if (p->work[2] >= 64) {
          c.x = p->pos.x + PIXEL(10);
          c.y = p->pos.y;
          CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
          PlaySound(SE_ENEMY_EXPLODE);
          p->mode[1]++;
        }
      } else {
        p->angle = p->work[2];
        p->pos.x += (COS(p->work[2] + p->work[3]) - COS(p->work[2])) * 10;
        p->work[2] += p->work[3];
        if (p->work[2] >= 64) {
          c.x = p->pos.x - PIXEL(10);
          c.y = p->pos.y;
          CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
          PlaySound(SE_ENEMY_EXPLODE);
          p->mode[1]++;
        }
      }
      break;
    }
    case 11: {
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(10);
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      c.y -= PIXEL(12);
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
      PlaySound(SE_ENEMY_EXPLODE);
      CreatePGuardianDebrisParts((Entity*)p, &c);
      FALLTHROUGH;
    }
    case 4: {
      TryDropItem(4, &p->pos);
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

// ゼロが前の近くにいれば Mode4 に, 攻撃を受けるか属性エフェクトが付けば Mode5 に, 足もとに地形がなければ Mode3 で落ち, 凍ったら Mode0 に移る
void PantheonGuardian_CheckWalk(PantheonGuardian* p) {
  if (p->zeroAhead < PIXEL(48)) p->mode[1] = 4, p->mode[2] = 0;
  if ((p->body).status & BODY_STATUS_WHITE) p->mode[1] = 5, p->mode[2] = 0;
  if (p->elfx != NULL) p->mode[1] = 5, p->mode[2] = 0;
  if (!Collision_GetAttrAt(p->pos.x, p->pos.y + 64)) p->mode[1] = 3, p->mode[2] = 0;
  if (IsFrozen(p)) p->mode[1] = 0, p->mode[2] = 0;
}

// 凍ったら Mode0 に移る
void PantheonGuardian_CheckFall(PantheonGuardian* p) {
  if (IsFrozen(p)) p->mode[1] = 0, p->mode[2] = 0;
}

// 攻撃を受けるか属性エフェクトが付けば Mode5 に, 足もとに地形がなければ Mode3 で落ち, 凍ったら Mode0 に移る
void PantheonGuardian_CheckAttack(PantheonGuardian* p) {
  if ((p->body).status & BODY_STATUS_WHITE) p->mode[1] = 5, p->mode[2] = 0;
  if (p->elfx != NULL) p->mode[1] = 5, p->mode[2] = 0;
  if (!Collision_GetAttrAt(p->pos.x, p->pos.y + 64)) p->mode[1] = 3, p->mode[2] = 0;
  if (IsFrozen(p)) p->mode[1] = 0, p->mode[2] = 0;
}

// 攻撃を受けたら Mode5 に, 足もとに地形がなければ Mode3 で落ち, 凍ったら Mode0 に移る
void PantheonGuardian_CheckHurt(PantheonGuardian* p) {
  if ((p->body).status & BODY_STATUS_WHITE) p->mode[1] = 5, p->mode[2] = 0;
  if (!Collision_GetAttrAt(p->pos.x, p->pos.y + 64)) p->mode[1] = 3, p->mode[2] = 0;
  if (IsFrozen(p)) p->mode[1] = 0, p->mode[2] = 0;
}

// 属性エフェクトが付いていれば Mode5 に, 凍ったら Mode0 に移る
void PantheonGuardian_CheckElfx(PantheonGuardian* p) {
  if (p->elfx != NULL) p->mode[1] = 5, p->mode[2] = 0;
  if (IsFrozen(p)) p->mode[1] = 0, p->mode[2] = 0;
}

// 足もとに地形がなければ Mode3 で落ち, 凍ったら Mode0 に移る
void PantheonGuardian_CheckSlide(PantheonGuardian* p) {
  if (!Collision_GetAttrAt(p->pos.x, p->pos.y + 64)) p->mode[1] = 3, p->mode[2] = 0;
  if (IsFrozen(p)) p->mode[1] = 0, p->mode[2] = 0;
}

// リコイルロッドで突かれたら Mode8 に移る
void PantheonGuardian_CheckRecoil(PantheonGuardian* p) {
  if (p->mode[1] != 8 && ((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 8, p->mode[2] = 0;
  }
}

// 32 フレーム止まってから, ゼロが前の近くにいればそのまま, いなければ振り返って歩き出す
// 残差は近いときの向きの比較だけ, 原典は & 1 のマスクの 1 (r3) で xflip と比べる (こちらは cmp #1), 三項演算子の腕を入れ替えて Mode1 の腕が先になったのは解消, 向きを u32 / u8 / s32 / bool8 / % 2 / (flags & X_FLIP) != 0 / 式のまま / if を入れ子にするのは試済
// 意味は「右を向いていることとゼロが前の近くにいることが一致すれば右へ歩く (Mode2)」, ((flags & X_FLIP) != 0) == (zeroAhead < PIXEL(96)) と真偽どうしで比べると値の計算になって 62 命令
NON_MATCH void PantheonGuardian_Mode0(PantheonGuardian* p) {
#ifdef NONMATCHING_C
  u32 xflip;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 0));
      Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[0]);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      p->work[2] = 32;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      UpdateSpriteAnimation(p);
      if (--p->work[2] != 0) break;
      xflip = (p->flags >> 4) & 1;
      if (p->zeroAhead < PIXEL(96) ? xflip != TRUE : xflip != FALSE) {
        p->mode[1] = 1, p->mode[2] = 0;
      } else {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/PantheonGuardian_Mode0.inc");
#endif
}

// 左へ歩き, 壁か段差かベルトコンベアの手前で止まる, ゼロが前にいなければ置かれた所から PIXEL(40) で止まる
void PantheonGuardian_Mode1(PantheonGuardian* p) {
  if (Collision_GetAttrAt(p->pos.x - PIXEL(10.5), p->pos.y - PIXEL(6)) || !Collision_GetAttrAt(p->pos.x - PIXEL(10.5), p->pos.y + PIXEL(10)) || Collision_GetConveyorSpeedAt(p->pos.x - PIXEL(10.5), p->pos.y + PIXEL(10)) != 0) {
    SET_FACING(p, FALSE);
    p->mode[1] = 0, p->mode[2] = 0;
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 1));
      SET_FACING(p, FALSE);
      Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[0]);
      VELOCITY(p)->x = -128;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      if (p->zeroAhead >= PIXEL(96) && p->homeX - p->pos.x > PIXEL(40)) p->mode[1] = 0, p->mode[2] = 0;
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 右へ歩き, 壁か段差かベルトコンベアの手前で止まる, ゼロが前にいなければ置かれた所から PIXEL(40) で止まる
void PantheonGuardian_Mode2(PantheonGuardian* p) {
  if (Collision_GetAttrAt(p->pos.x + PIXEL(10.5), p->pos.y - PIXEL(6)) || !Collision_GetAttrAt(p->pos.x + PIXEL(10.5), p->pos.y + PIXEL(10)) || Collision_GetConveyorSpeedAt(p->pos.x + PIXEL(10.5), p->pos.y + PIXEL(10)) != 0) {
    SET_FACING(p, TRUE);
    p->mode[1] = 0, p->mode[2] = 0;
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 1));
      SET_FACING(p, TRUE);
      Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[0]);
      VELOCITY(p)->x = 128;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      if (p->zeroAhead >= PIXEL(96) && p->pos.x - p->homeX > PIXEL(40)) p->mode[1] = 0, p->mode[2] = 0;
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 落ちていき, トゲに落ちたら倒れ, はしご以外の地形に着いたら Mode0 に移る
void PantheonGuardian_Mode3(PantheonGuardian* p) {
  TileAttr attr;
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 0));
      Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[0]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (VELOCITY(p)->y < PIXEL(7)) VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
      if (attr & TATTR_SPIKE) {
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
        SET_ENEMY_ROUTINE(p, ENTITY_DIE);
        PantheonGuardian_Die(p);
      } else if (attr != 0 && attr != TILE_LADDER && attr != TILE_LADDER_FLOOR) {
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 構えてから電撃を出し, 64 フレームたったら Mode0 に戻る, その間は床に合わせる
void PantheonGuardian_Mode4(PantheonGuardian* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 2));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 3));
        Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[2]);
        PlaySound(SE_ELECTRIC_PANTHEON);
        p->work[2] = 64;
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[0]);
        SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 0));
        p->mode[1] = 0, p->mode[2] = 0;
      }
      break;
    }
  }
  if (Collision_GetAttrAt(p->pos.x, p->pos.y + 64)) p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
}

// 攻撃を受けたらゼロの側を向いて反対へ下がり, 12 フレームで向いている方へ歩き出す
void PantheonGuardian_Mode5(PantheonGuardian* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 4));
      Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[4]);
      if (p->hitFromLeft) {
        VELOCITY(p)->x = 128;
        SET_FACING(p, FALSE);
      } else {
        VELOCITY(p)->x = -128;
        SET_FACING(p, TRUE);
      }
      p->work[2] = 12;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->x = (VELOCITY(p)->x * 3) >> 2;
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        if (!(p->flags & X_FLIP)) {
          p->mode[1] = 1, p->mode[2] = 0;
        } else {
          p->mode[1] = 2, p->mode[2] = 0;
        }
      }
      break;
    }
  }
  if (Collision_GetAttrAt(p->pos.x, p->pos.y + 64)) p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
}

// 当たり判定を戻して立ち姿のアニメを流す
void PantheonGuardian_Mode6(PantheonGuardian* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 4));
    Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[0]);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
}

// 滑る床の上を減速しながら滑り, 止まるか滑る床から外れたら Mode3 に移る
void PantheonGuardian_Mode7(PantheonGuardian* p) {
  if (p->mode[2] == 0) {
    SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 0));
    UNK_COORD(p)->x = VELOCITY(p)->x / 32;
    p->work[2] = 31;
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  VELOCITY(p)->x -= UNK_COORD(p)->x;
  if (p->work[2]-- == 0 || !(Collision_GetAttrAt(p->pos.x, p->pos.y + PIXEL(8)) & TATTR_SLIP)) {
    p->mode[1] = 3, p->mode[2] = 0;
  } else {
    p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
  }
}

// リコイルロッドで突かれて, ゼロと反対の向きへ飛ばされ, 地形に当たったら倒れる
void PantheonGuardian_Mode8(PantheonGuardian* p) {
  if (p->mode[2] == 0) {
    s32 dx, dy, len;
    SetSpriteAnimation(p, MOTION(OM020_PANTHEON_GUARDIAN, 4));
    VELOCITY(p)->x = dx = p->pos.x - pZero2->pos.x;
    VELOCITY(p)->y = dy = p->pos.y - pZero2->pos.y - PIXEL(24);
    len = (dx >> 8) * (dx >> 8);
    len += (dy >> 8) * (dy >> 8);
    len = Sqrt(len);
    if (len != 0) {
      // FAKEMATCH(staged-store)
      VELOCITY(p)->x = VELOCITY(p)->x / len;
      VELOCITY(p)->y = VELOCITY(p)->y / len;
      VELOCITY(p)->x *= 6;
      VELOCITY(p)->y *= 6;
    } else {
      if (pZero2->flags & X_FLIP) {
        VELOCITY(p)->x = PIXEL(6);
      } else {
        VELOCITY(p)->x = -PIXEL(6);
      }
      VELOCITY(p)->y = 0;
    }
    if (VELOCITY(p)->x > 0) {
      SET_FACING(p, FALSE);
    } else {
      SET_FACING(p, TRUE);
    }
    p->recoiled = TRUE;
    Hitbox_SetDefs(&p->body, &sPantheonGuardianHitboxDefs[6]);
    p->mode[2]++;
  }
  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y) || Collision_GetAttrAt(p->pos.x + VELOCITY(p)->x, p->pos.y - PIXEL(24))) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    PantheonGuardian_Die(p);
  }
}

// 攻撃を受けたら, ゼロが左右どちらにいたかを覚える
void PantheonGuardian_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  if (body->hitStatus & BODY_STATUS_WHITE) {
    PantheonGuardian* p = (PantheonGuardian*)body->owner;
    p->hitFromLeft = pZero2->pos.x < p->pos.x;
  }
}
