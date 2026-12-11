#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "score.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct CannonHopper {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 hitDx;          // 0xB4, 攻撃を受けたときのゼロとの x の差
  Entity* elfx;       // 0xB8, 属性攻撃を受けたときのエフェクト
  u8 unk_bc;          // 0xBC
  u8 savedXflip;      // 0xBD, Mode4 で撃つ前の向き (X_FLIP が立っていたか), 撃ち終わったら戻す
  u8 form;            // 0xBE, 跳んでいる間の伸び方 (1..4), 0 なら縮んでいる, リコイルロッドで突かれたときに縮める量が変わる
  bool8 frozenFall;   // 0xBF, 属性攻撃で固まってから床に着くまで
  s32 jumpFrames;     // 0xC0, CannonHopper_SimulateJump で数えた着くまでのフレーム数, Mode1 で減らす
} CannonHopper;
static_assert(sizeof(CannonHopper) == sizeof(Enemy));

typedef void (*CannonHopperFunc)(CannonHopper*);

void CannonHopper_Init(CannonHopper* p);
void CannonHopper_Update(CannonHopper* p);
void CannonHopper_Die(CannonHopper* p);
static void CannonHopper_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);
void CreateCannonHopperDebrisParts(Entity* e, Coords32* c);
VFX* CreateCannonHopperDebrisBody(Entity* e);

const EnemyRoutine gCannonHopperRoutine = {
    [ENTITY_INIT] = (void*)CannonHopper_Init,
    [ENTITY_UPDATE] = (void*)CannonHopper_Update,
    [ENTITY_DIE] = (void*)CannonHopper_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

static const HitboxDef sCannonHopperHitboxDefs[14] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(6), PIXEL(24), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(9), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(14), PIXEL(14), PIXEL(28)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(14), PIXEL(14), PIXEL(28)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(24), PIXEL(32), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(24), PIXEL(32), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(34), PIXEL(32), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(34), PIXEL(32), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     hitzone : 1,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(40), PIXEL(24), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(40), PIXEL(24), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(9), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(9), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 2,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(6), PIXEL(24), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_NEUTRAL,
     damage : 2,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(9), PIXEL(16), PIXEL(16)},
     },
};  // 0x0836A288

void CannonHopper_CheckRecoil(CannonHopper* p);
void CannonHopper_CheckRecoilInAir(CannonHopper* p);
void nop_080978e0(CannonHopper* p);

static const CannonHopperFunc sCannonHopperUpdates1[6] = {
    CannonHopper_CheckRecoil,
    CannonHopper_CheckRecoilInAir,
    CannonHopper_CheckRecoilInAir,
    CannonHopper_CheckRecoil,
    CannonHopper_CheckRecoil,
    nop_080978e0,
};

void CannonHopper_Mode0(CannonHopper* p);
void CannonHopper_Mode1(CannonHopper* p);
void CannonHopper_Mode2(CannonHopper* p);
void CannonHopper_Mode3(CannonHopper* p);
void CannonHopper_Mode4(CannonHopper* p);
void CannonHopper_Mode5(CannonHopper* p);

static const CannonHopperFunc sCannonHopperUpdates2[6] = {
    CannonHopper_Mode0,
    CannonHopper_Mode1,
    CannonHopper_Mode2,
    CannonHopper_Mode3,
    CannonHopper_Mode4,
    CannonHopper_Mode5,
};

void CannonHopper_Death0(CannonHopper* p);
void CannonHopper_Death1(CannonHopper* p);
void CannonHopper_Death2(CannonHopper* p);
void CannonHopper_Mode5(CannonHopper* p);

static const CannonHopperFunc sCannonHopperDeads[4] = {
    CannonHopper_Death0,
    CannonHopper_Death1,
    CannonHopper_Death2,
    CannonHopper_Mode5,
};

static const u8 sCannonHopperInitModes[4] = {0, 0, 0, 0};  // 0x0836A418
static const Coords32 sCannonHopperElementCoord = {PIXEL(0), -PIXEL(19)};

// 0x0836A424
// Mode2 で跳んでからのフレームごとの当たり判定 (sCannonHopperHitboxDefs[n * 2]), form にも入る
static const u8 sCannonHopperJumpForms[9] = {1, 1, 1, 2, 2, 2, 3, 3, 3};

// Mode4 で撃つ弾の角度, 撃った回数 (work[3]) - 1 で引く
static const u8 sCannonHopperShotAngles[5] = {0x16, 0x2B, 0x40, 0x55, 0x6A};

// 0x0836A434
// Mode4 で撃つ弾の出る位置 (X_FLIP / Y_FLIP で反転する)
static const s32 sCannonHopperShotXs[5] = {-PIXEL(8), -PIXEL(6), PIXEL(0), PIXEL(6), PIXEL(8)};
static const s32 sCannonHopperShotYs[5] = {-PIXEL(18), -PIXEL(18), -PIXEL(20), -PIXEL(18), -PIXEL(18)};

// 今の位置を覚え, 向き (X_FLIP / Y_FLIP) に合わせて跳ぶ速さを決める
u32 CannonHopper_StartJump(CannonHopper* p) {
  UNK_COORD(p)->x = p->pos.x;
  UNK_COORD(p)->y = p->pos.y;
  p->jumpFrames = 0;
  {
    // FAKEMATCH(plus-minus-n)
    VELOCITY(p)->x = -PIXEL(2);
    VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(2) * 2 : 0;
  }
  {
    // FAKEMATCH(plus-minus-n)
    VELOCITY(p)->y = -PIXEL(4);
    VELOCITY(p)->y += (p->flags & Y_FLIP) ? PIXEL(4) * 2 : 0;
  }
}

// 跳ぶ先を確かめるため, unk_coord を d で 1 フレーム分動かして地形から押し戻す, 縦で当たるか止まったら d を 0 にし, そうでなければ jumpFrames を数える, 横で当たったら d.x を反転する
// 保留: CannonHopper_Move と同じく, 向きの真偽を一度別のレジスタに作ってから写す形と, 頭の位置の符号と向きの掛け算の腕の順が合わない, 最後の d の片付けは一致, 同じ書き方の試し (向きの型 / 掛け算の置き方 / !dir と dir ^ 1) は CannonHopper_Move で済
NON_MATCH void CannonHopper_SimulateJump(CannonHopper* p, s32 dx, s32 dy) {
#ifdef NONMATCHING_C
  u8 ret = 0;
  s32 x, y, n;
  bool32 dir;
  if (dy != 0) {
    u8 yflip;
    UNK_COORD(p)->y += dy;
    dir = VELOCITY(p)->y > 0;
    x = UNK_COORD(p)->x - PIXEL(7);
    yflip = p->flags & Y_FLIP;
    y = UNK_COORD(p)->y + (yflip ? PIXEL(47) : -PIXEL(47)) * (yflip ? dir : dir ^ 1);
    if (dir) {
      n = Collision_PushOutUp(x, y - PIXEL(1));
      if (n < 0) {
        y = UNK_COORD(p)->y + PIXEL(1);
        UNK_COORD(p)->y = y + n;
        ret |= 1;
      }
    } else {
      n = Collision_PushOutDown(x, y + PIXEL(1));
      if (n > 0) {
        y = UNK_COORD(p)->y - PIXEL(1);
        UNK_COORD(p)->y = y + n;
        ret |= 1;
      }
    }
    dir = VELOCITY(p)->y > 0;
    x = UNK_COORD(p)->x + PIXEL(7);
    yflip = p->flags & Y_FLIP;
    y = UNK_COORD(p)->y + (yflip ? PIXEL(47) : -PIXEL(47)) * (yflip ? dir : dir ^ 1);
    if (dir) {
      n = Collision_PushOutUp(x, y - PIXEL(1));
      if (n < 0) {
        y = UNK_COORD(p)->y + PIXEL(1);
        UNK_COORD(p)->y = y + n;
        ret |= 1;
      }
    } else {
      n = Collision_PushOutDown(x, y + PIXEL(1));
      if (n > 0) {
        y = UNK_COORD(p)->y - PIXEL(1);
        UNK_COORD(p)->y = y + n;
        ret |= 1;
      }
    }
  }
  if (dx != 0) {
    UNK_COORD(p)->x += dx;
    dir = VELOCITY(p)->x > 0;
    // IDIOM(plus-minus-n)
    x = UNK_COORD(p)->x - PIXEL(7) + dir * PIXEL(14);
    y = UNK_COORD(p)->y - PIXEL(2);
    if (dir) {
      n = Collision_PushOutLeft(x, y);
      if (n < 0) {
        UNK_COORD(p)->x += n;
        ret |= 2;
      }
    } else {
      n = Collision_PushOutRight(x, y);
      if (n > 0) {
        UNK_COORD(p)->x += n;
        ret |= 2;
      }
    }
    dir = VELOCITY(p)->x > 0;
    // IDIOM(plus-minus-n)
    x = UNK_COORD(p)->x - PIXEL(7) + dir * PIXEL(14);
    if (p->flags & Y_FLIP) {
      y = UNK_COORD(p)->y + PIXEL(45);
    } else {
      y = UNK_COORD(p)->y - PIXEL(45);
    }
    if (dir) {
      n = Collision_PushOutLeft(x, y);
      if (n < 0) {
        UNK_COORD(p)->x += n;
        ret |= 2;
      }
    } else {
      n = Collision_PushOutRight(x, y);
      if (n > 0) {
        UNK_COORD(p)->x += n;
        ret |= 2;
      }
    }
  }
  if (!(ret & 1) && VELOCITY(p)->x != 0 && VELOCITY(p)->y != 0) {
    p->jumpFrames++;
  } else {
    VELOCITY(p)->y = VELOCITY(p)->x = 0;
  }
  if (ret & 2) VELOCITY(p)->x = -VELOCITY(p)->x;
#else
  INCFUNC("asm/func/CannonHopper_SimulateJump.inc");
#endif
}

// dy, dx だけ動かして頭と足もとの左右 2 か所ずつで天井, 床, 壁から押し戻す, 縦で当たったら bit0, 横で当たったら bit1 を返す
// 保留: 向きの真偽を一度別のレジスタに作ってから写す (こちらは直接作る), 頭の位置の符号と向きの掛け算で Y_FLIP が立っている腕を先に置く, 向きを u8 / bool8 / bool32 / s32 / キャスト / 三項演算子, 掛け算を腕の中に入れる, !dir と dir ^ 1, 足ごとの処理を static inline にする, y の書き戻しを 1 式にするのは試済
NON_MATCH u32 CannonHopper_Move(CannonHopper* p, s32 dx, s32 dy) {
#ifdef NONMATCHING_C
  u8 ret = 0;
  s32 x, y, n;
  bool32 dir;
  if (dy != 0) {
    u8 yflip;
    p->pos.y += dy;
    dir = VELOCITY(p)->y > 0;
    x = p->pos.x - PIXEL(7);
    yflip = p->flags & Y_FLIP;
    y = p->pos.y + (yflip ? PIXEL(47) : -PIXEL(47)) * (yflip ? dir : dir ^ 1);
    if (dir) {
      n = Collision_PushOutUp(x, y - PIXEL(1));
      if (n < 0) {
        y = p->pos.y + PIXEL(1);
        p->pos.y = y + n;
        ret |= 1;
      }
    } else {
      n = Collision_PushOutDown(x, y + PIXEL(1));
      if (n > 0) {
        y = p->pos.y - PIXEL(1);
        p->pos.y = y + n;
        ret |= 1;
      }
    }
    dir = VELOCITY(p)->y > 0;
    x = p->pos.x + PIXEL(7);
    yflip = p->flags & Y_FLIP;
    y = p->pos.y + (yflip ? PIXEL(47) : -PIXEL(47)) * (yflip ? dir : dir ^ 1);
    if (dir) {
      n = Collision_PushOutUp(x, y - PIXEL(1));
      if (n < 0) {
        y = p->pos.y + PIXEL(1);
        p->pos.y = y + n;
        ret |= 1;
      }
    } else {
      n = Collision_PushOutDown(x, y + PIXEL(1));
      if (n > 0) {
        y = p->pos.y - PIXEL(1);
        p->pos.y = y + n;
        ret |= 1;
      }
    }
  }
  if (dx != 0) {
    p->pos.x += dx;
    dir = VELOCITY(p)->x > 0;
    // IDIOM(plus-minus-n)
    x = p->pos.x - PIXEL(7) + dir * PIXEL(14);
    y = p->pos.y - PIXEL(2);
    if (p->flags & Y_FLIP) y = p->pos.y + PIXEL(2);
    if (dir) {
      n = Collision_PushOutLeft(x, y);
      if (n < 0) {
        p->pos.x += n;
        ret |= 2;
      }
    } else {
      n = Collision_PushOutRight(x, y);
      if (n > 0) {
        p->pos.x += n;
        ret |= 2;
      }
    }
    dir = VELOCITY(p)->x > 0;
    // IDIOM(plus-minus-n)
    x = p->pos.x - PIXEL(7) + dir * PIXEL(14);
    if (p->flags & Y_FLIP) {
      y = p->pos.y + PIXEL(45);
    } else {
      y = p->pos.y - PIXEL(45);
    }
    if (dir) {
      n = Collision_PushOutLeft(x, y);
      if (n < 0) {
        p->pos.x += n;
        ret |= 2;
      }
    } else {
      n = Collision_PushOutRight(x, y);
      if (n > 0) {
        p->pos.x += n;
        ret |= 2;
      }
    }
  }
  return ret;
#else
  INCFUNC("asm/func/CannonHopper_Move.inc");
#endif
}

// 頭の上 (PIXEL(46)) と足もとの 3 か所ずつを見て, 天井と床の両方に挟まっているかを返す
bool8 CannonHopper_IsWedged(CannonHopper* p) {
  u8 hit[2];
  s32 x, y;
  hit[0] = hit[1] = 0;
  x = p->pos.x - PIXEL(7);
  y = p->pos.y;
  if (p->flags & Y_FLIP) {
    y += PIXEL(46);
  } else {
    y -= PIXEL(46);
  }
  if (Collision_PushOutDown(x, y) > 0) hit[0] = 1;
  x = p->pos.x;
  if (Collision_PushOutDown(x, y) > 0) hit[0] = 1;
  x = p->pos.x + PIXEL(7);
  if (Collision_PushOutDown(x, y) > 0) hit[0] = 1;
  x = p->pos.x - PIXEL(7);
  y = p->pos.y;
  if (p->flags & Y_FLIP) {
    y += PIXEL(1);
  } else {
    y -= PIXEL(1);
  }
  if (Collision_PushOutUp(x, y) < 0) hit[1] = 1;
  x = p->pos.x;
  if (Collision_PushOutUp(x, y) < 0) hit[1] = 1;
  x = p->pos.x + PIXEL(7);
  if (Collision_PushOutUp(x, y) < 0) hit[1] = 1;
  return hit[0] & hit[1];
}

// 当たり判定を付けて床に置き, ゼロの方を向いて, 置かれた x を owner に覚える
void CannonHopper_Init(CannonHopper* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sCannonHopperInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  INIT_BODY(p, sCannonHopperHitboxDefs, 8, CannonHopper_OnHit);
  SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 0));
  p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) + PIXEL(1);
  SET_FACING(p, pZero2->pos.x - p->pos.x > 0);
  p->elfx = NULL;
  p->owner = (Entity*)p->pos.x;
  p->frozenFall = 0;
  CannonHopper_Update(p);
}

// 倒されるか天井と床に挟まったら倒れ, 属性攻撃を受けたら固まって床まで落ち, 凍っている間は止まり, そうでなければ mode[1] の処理を呼ぶ
void CannonHopper_Update(CannonHopper* p) {
  if (((p->body).status & BODY_STATUS_DEAD) || CannonHopper_IsWedged(p)) {
    u8 m = p->mode[1];
    if (p->flags & Y_FLIP) {
      if (!(m == 1 || m == 2)) {
        VELOCITY(p)->x = 0;
        VELOCITY(p)->y = 0;
      }
      m = 1;
    }
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->mode[3] = m;
    if ((p->body).status & BODY_STATUS_SLASHED) {
      p->mode[1] = 1;
    } else if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 3;
    } else {
      p->mode[1] = 0;
    }
    CannonHopper_Die(p);
    return;
  }
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE) && p->mode[1] != 5) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sCannonHopperElementCoord);
    if (p->elfx != NULL) {
      p->frozenFall = 1;
      Hitbox_SetDefs(&p->body, &sCannonHopperHitboxDefs[10]);
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 0));
      UpdateSpriteAnimation(p);
      if (p->flags & Y_FLIP) p->pos.y += PIXEL(24);
      SET_YFLIP(p, FALSE);
      p->mode[1] = 0, p->mode[2] = 0;
    }
  }
  if (p->mode[1] != 5 && p->elfx == NULL && p->frozenFall == 0) {
    if (p->mode[3] == 0 && IsFrozen(p)) p->mode[3] = 1;
    if (p->mode[3] != 0) {
      if (p->mode[3] == 1) {
        UpdateSpriteAnimation(p);
        p->mode[3] = 2;
      }
      if (!IsFrozen(p)) p->mode[3] = 0;
      if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) != (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) return;
    }
  }
  if ((p->elfx == NULL && p->frozenFall == 0) || p->mode[1] == 5) {
    (sCannonHopperUpdates1[p->mode[1]])(p);
    (sCannonHopperUpdates2[p->mode[1]])(p);
  } else {
    if (p->elfx != NULL && Element_IsEffectDone(p->elfx)) {
      Hitbox_SetDefs(&p->body, &sCannonHopperHitboxDefs[0]);
      p->elfx = NULL;
    }
    if (!IsFrozen(p) && p->frozenFall != 0) {
      s32 n;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x - PIXEL(7), p->pos.y - PIXEL(1));
      if (n < 0) {
        VELOCITY(p)->y = 0;
        p->frozenFall = 0;
        p->pos.y += n;
      }
      n = Collision_PushOutUp(p->pos.x + PIXEL(7), p->pos.y - PIXEL(1));
      if (n < 0) {
        VELOCITY(p)->y = 0;
        p->frozenFall = 0;
        p->pos.y += n;
      }
    }
    if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 5, p->mode[2] = 0;
  }
}

// メットール化が有効なら消え, そうでなければモードに応じた倒れ方を呼ぶ
void CannonHopper_Die(CannonHopper* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sCannonHopperDeads[p->mode[1]])(p);
}

// 攻撃を受けたら, ゼロとの x の差を覚える
static void CannonHopper_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  CannonHopper* p = (CannonHopper*)body->owner;
  p->hitDx = pZero2->pos.x - p->pos.x;
}

void nop_080978e0(CannonHopper* _) {}

// リコイルロッドで突かれたら Mode5 に移る
void CannonHopper_CheckRecoil(CannonHopper* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 5, p->mode[2] = 0;
  }
}

// リコイルロッドで突かれたら Mode5 に移る
void CannonHopper_CheckRecoilInAir(CannonHopper* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 5, p->mode[2] = 0;
  }
}

// 跳ぶ先を確かめながら 24 フレーム構え, 置かれた所から離れすぎていれば振り返ってから Mode4 で跳ぶ
void CannonHopper_Mode0(CannonHopper* p) {
  switch (p->mode[2]) {
    case 0: {
      p->form = 0;
      CannonHopper_StartJump(p);
      SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 0));
      Hitbox_SetDefs(&p->body, &sCannonHopperHitboxDefs[0]);
      p->work[2] = 24;
      if (p->work[0] == 1) {
        if (((s32)p->owner - p->pos.x < 0 ? p->pos.x - (s32)p->owner : (s32)p->owner - p->pos.x) > PIXEL(256)) SET_FACING(p, !(p->flags & X_FLIP));
      } else {
        if (((s32)p->owner - p->pos.x < 0 ? p->pos.x - (s32)p->owner : (s32)p->owner - p->pos.x) > PIXEL(64)) SET_FACING(p, !(p->flags & X_FLIP));
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      CannonHopper_SimulateJump(p, VELOCITY(p)->x, VELOCITY(p)->y);
      if (--p->work[2] == 0) p->mode[1] = 4, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 跳んで, 21 フレームで当たり判定を変え, 壁に当たったら振り返りながら, 確かめた分のフレームだけ進んだら Mode2 に移る
void CannonHopper_Mode1(CannonHopper* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 1));
      p->work[2] = 21;
      {
        // FAKEMATCH(plus-minus-n)
        VELOCITY(p)->x = -PIXEL(2);
        VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(2) * 2 : 0;
      }
      {
        // FAKEMATCH(plus-minus-n)
        VELOCITY(p)->y = -PIXEL(4);
        VELOCITY(p)->y += (p->flags & Y_FLIP) ? PIXEL(4) * 2 : 0;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] != 0) {
        if (--p->work[2] == 0) Hitbox_SetDefs(&p->body, &sCannonHopperHitboxDefs[2]);
      } else {
        if (CannonHopper_Move(p, VELOCITY(p)->x, VELOCITY(p)->y) & 2) {
          SET_FACING(p, !(p->flags & X_FLIP));
          VELOCITY(p)->x = -VELOCITY(p)->x;
        }
        if (--p->jumpFrames <= 9) p->mode[1] = 2, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 跳んだ勢いで飛び, 当たり判定の形を時間で変えながら, 天井 (Y_FLIP なら床) に着いたら上下を返して Mode0 に戻る, 着く前に壁に当たったら振り返る
void CannonHopper_Mode2(CannonHopper* p) {
  u8 ret;
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      p->form = 0;
      SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 2));
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] > 8) {
        Hitbox_SetDefs(&p->body, &sCannonHopperHitboxDefs[8]);
        p->form = 4;
      } else {
        Hitbox_SetDefs(&p->body, &sCannonHopperHitboxDefs[sCannonHopperJumpForms[p->work[3]] * 2]);
        p->form = sCannonHopperJumpForms[p->work[3]];
      }
      p->work[3]++;
      ret = CannonHopper_Move(p, VELOCITY(p)->x, VELOCITY(p)->y);
      if (ret & 1) {
        VELOCITY(p)->x = 0;
        VELOCITY(p)->y = 0;
        p->work[2] = 1;
      }
      if (ret & 2) {
        SET_FACING(p, !(p->flags & X_FLIP));
        VELOCITY(p)->x = -VELOCITY(p)->x;
      }
      if (p->work[2] != 0 && IsSpriteAnimEnd(p)) {
        p->mode[1] = 0, p->mode[2] = 0;
        if (p->flags & Y_FLIP) {
          p->pos.y += PIXEL(47);
        } else {
          p->pos.y -= PIXEL(47);
        }
        SET_YFLIP(p, !(p->flags & Y_FLIP));
        Hitbox_SetDefs(&p->body, &sCannonHopperHitboxDefs[0]);
        SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 0));
        p->form = 0;
        UpdateSpriteAnimation(p);
      } else {
        if (p->flags & Y_FLIP) {
          n = Collision_FindFloorY(p->pos.x, p->pos.y);
          n = n - p->pos.y;
        } else {
          n = Collision_FindCeilingY(p->pos.x, p->pos.y);
          n = p->pos.y - n;
        }
        if (n < PIXEL(32)) {
          VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.94));
          VELOCITY(p)->y = Q8_MUL(VELOCITY(p)->y, Q8(0.94));
        }
        UpdateSpriteAnimation(p);
      }
      break;
    }
  }
}

// 12 フレーム着地のアニメを流してから Mode1 に戻る
void CannonHopper_Mode3(CannonHopper* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 3));
      p->work[2] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[2] == 0) p->mode[1] = 1, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 跳ぶ先を確かめながらゼロと反対を向いて 5 発の弾を角度を変えて撃ち, 向きを戻して, 跳ぶ先が近ければ Mode3, 遠ければ振り返って Mode0 に移る
// 保留: 弾の出る位置の表を c.x / c.y に書いたあと原典は表を読み直す (こちらは const の表として読み直さない), 角度の 0xFF と向きの変数のレジスタも違う, 表の添字を変数にする / 表をポインタで引く / 向きを != 0 / -angle - 1 は試済
// 追加で試済: 表から const を外すと読み直しが出て, 向きの変数のレジスタも合い, 残りは 0xFF の置き場所と最後の三項演算子の腕の順だけになる (ただ表は ROM の .rodata の範囲にあるので採っていない), const s32* で引く, 2 次元の表, 宣言の順
// 表を const のまま引くと読み直しが合わない (const-table-reread, docs/memo/const-table-reread.md)
NON_MATCH void CannonHopper_Mode4(CannonHopper* p) {
#ifdef NONMATCHING_C
  switch (p->mode[2]) {
    case 0: {
      p->savedXflip = (p->flags >> 4) & 1;
      SET_FACING(p, pZero2->pos.x - p->pos.x < 0);
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 20) + p->work[3]);
      p->work[2] = 12;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      CannonHopper_SimulateJump(p, VELOCITY(p)->x, VELOCITY(p)->y);
      if (--p->work[2] == 11 && p->work[3] != 0) {
        Coords32 c;
        u8 angle, xflip, yflip;
        angle = sCannonHopperShotAngles[p->work[3] - 1];
        xflip = p->flags & X_FLIP;
        if (xflip) angle = 0x80 - angle;
        yflip = p->flags & Y_FLIP;
        if (yflip) angle = 0xFF - angle;
        // FAKEMATCH(plus-minus-n)
        c.x = p->pos.x;
        c.x += sCannonHopperShotXs[p->work[3] - 1];
        c.x -= (xflip) ? sCannonHopperShotXs[p->work[3] - 1] * 2 : 0;
        // FAKEMATCH(plus-minus-n)
        c.y = p->pos.y;
        c.y += sCannonHopperShotYs[p->work[3] - 1];
        c.y -= (yflip) ? sCannonHopperShotYs[p->work[3] - 1] * 2 : 0;
        PlaySound(SE_ENEMY_SHOT);
        CreateLemon(&c, PIXEL(2.5), angle);
      }
      if (p->work[2] == 0) p->mode[2] = (++p->work[3] == 6) ? 3 : 1;
      UpdateSpriteAnimation(p);
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 0));
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 4: {
      CannonHopper_SimulateJump(p, VELOCITY(p)->x, VELOCITY(p)->y);
      if (--p->work[2] == 0) {
        SET_FACING(p, p->savedXflip);
        if (p->jumpFrames < 80) {
          p->mode[1] = 3, p->mode[2] = 0;
        } else {
          SET_FACING(p, !(p->flags & X_FLIP));
          p->mode[1] = 0, p->mode[2] = 0;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/CannonHopper_Mode4.inc");
#endif
}

// 倒されたら伸びた分だけ縮めて消え, 煙と破片を出して地形から押し出し, アイテム, スコア, ディスクの判定をして消える
void CannonHopper_Death0(CannonHopper* p) {
  Coords32 c;
  switch (p->mode[2]) {
    case 0: {
      switch (p->form) {
        case 1: {
          s32 y = p->pos.y;
          // FAKEMATCH(plus-minus-n)
          p->pos.y = y - PIXEL(18);
          p->pos.y += (p->flags & Y_FLIP) ? PIXEL(18) * 2 : 0;
          break;
        }
        case 2: {
          s32 y = p->pos.y;
          // FAKEMATCH(plus-minus-n)
          p->pos.y = y - PIXEL(24);
          p->pos.y += (p->flags & Y_FLIP) ? PIXEL(24) * 2 : 0;
          break;
        }
        case 3: {
          s32 y = p->pos.y;
          // FAKEMATCH(plus-minus-n)
          p->pos.y = y - PIXEL(35);
          p->pos.y += (p->flags & Y_FLIP) ? PIXEL(35) * 2 : 0;
          SET_YFLIP(p, !(p->flags & Y_FLIP));
          break;
        }
        case 4: {
          s32 y = p->pos.y;
          // FAKEMATCH(plus-minus-n)
          p->pos.y = y - PIXEL(43);
          p->pos.y += (p->flags & Y_FLIP) ? PIXEL(43) * 2 : 0;
          SET_YFLIP(p, !(p->flags & Y_FLIP));
          break;
        }
      }
      p->flags &= ~DISPLAY;
      EXIT_BODY(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(8);
      CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
      CreateCannonHopperDebrisParts((Entity*)p, &c);
      PlaySound(SE_ENEMY_EXPLODE);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        s32 up = Collision_PushOutUp(p->pos.x, p->pos.y);
        s32 down = Collision_PushOutDown(p->pos.x, p->pos.y);
        if (up > 0) {
          p->pos.y += down;
        } else if (down < 0) {
          p->pos.y += up;
        } else if (-up < down) {
          p->pos.y += up;
        } else {
          p->pos.y += down;
        }
      }
      TryDropItem(1, &p->pos);
      if (gScore.enemyCount < 9999) gScore.enemyCount++;
      DropEnemyDisk(p, &p->pos);
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

// 斬られたとき, 伸びた分だけ縮めてゼロと反対へ斬られた姿で破片を飛ばし, 滑りながら 20 フレームで爆発して消える
void CannonHopper_Death1(CannonHopper* p) {
  Coords32 c;
  s32 n;
  u32 isRight;
  switch (p->mode[2]) {
    case 0: {
      n = 0;
      switch (p->form) {
        case 1: {
          n = -PIXEL(18);
          if (p->flags & Y_FLIP) n = PIXEL(18);
          break;
        }
        case 2: {
          n = -PIXEL(24);
          if (p->flags & Y_FLIP) n = PIXEL(24);
          break;
        }
        case 3: {
          n = -PIXEL(35);
          if (p->flags & Y_FLIP) n = PIXEL(35);
          SET_YFLIP(p, !(p->flags & Y_FLIP));
          break;
        }
        case 4: {
          n = -PIXEL(43);
          if (p->flags & Y_FLIP) n = PIXEL(43);
          SET_YFLIP(p, !(p->flags & Y_FLIP));
          break;
        }
      }
      p->pos.y += n;
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        s32 up = Collision_PushOutUp(p->pos.x, p->pos.y);
        s32 down = Collision_PushOutDown(p->pos.x, p->pos.y);
        if (up > 0) {
          p->pos.y += down;
        } else if (down < 0) {
          p->pos.y += up;
        } else if (-up < down) {
          p->pos.y += up;
        } else {
          p->pos.y += down;
        }
      }
      SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 7));
      c.x = p->pos.x;
      c.y = p->pos.y - PIXEL(16);
      isRight = p->hitDx > 0;
      SET_FACING(p, isRight ^ 1);
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = PIXEL(1);
      VELOCITY(p)->x -= isRight * PIXEL(2);
      VELOCITY(p)->y >>= 1;
      CreateCannonHopperDebrisBody((Entity*)p);
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.704));
      VELOCITY(p)->y = Q8_MUL(VELOCITY(p)->y, Q8(0.704));
      EXIT_BODY(p);
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) p->pos.y += n;
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x, p->pos.y);
        if (n < 0) p->pos.x += n;
      } else {
        n = Collision_PushOutRight(p->pos.x, p->pos.y);
        if (n > 0) p->pos.x += n;
      }
      VELOCITY(p)->x = Q8_MUL(VELOCITY(p)->x, Q8(0.88));
      if (VELOCITY(p)->y != 0 || (p->flags & Y_FLIP)) {
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      }
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(16);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        TryDropItem(1, &p->pos);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->mode[2]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->flags &= ~DISPLAY;
      if (p->work[2] != 0) {
        p->work[2]--;
        break;
      }
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

// リコイルロッドで倒されたら, 伸びた分だけ縮めてからゼロと反対へ跳ね, 地形に当たるか 20 フレームで爆発して消える
void CannonHopper_Death2(CannonHopper* p) {
  Coords32 c;
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      n = 0;
      switch (p->form) {
        case 1: {
          n = -PIXEL(18);
          if (p->flags & Y_FLIP) n = PIXEL(18);
          break;
        }
        case 2: {
          n = -PIXEL(24);
          if (p->flags & Y_FLIP) n = PIXEL(24);
          break;
        }
        case 3: {
          n = -PIXEL(35);
          if (p->flags & Y_FLIP) n = PIXEL(35);
          SET_YFLIP(p, !(p->flags & Y_FLIP));
          break;
        }
        case 4: {
          n = -PIXEL(43);
          if (p->flags & Y_FLIP) n = PIXEL(43);
          SET_YFLIP(p, !(p->flags & Y_FLIP));
          break;
        }
      }
      CannonHopper_Move(p, 0, n);
      EXIT_BODY(p);
      {
        bool8 isRight = p->hitDx > 0;
        VELOCITY(p)->x = PIXEL(2.5) - isRight * PIXEL(5);
      }
      VELOCITY(p)->y = -PIXEL(4.5);
      p->work[2] = 20;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        p->flags &= ~DISPLAY;
        c.x = p->pos.x;
        c.y = p->pos.y + PIXEL(1);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        CreateCannonHopperDebrisParts((Entity*)p, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        TryDropItem(1, &p->pos);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->flags &= ~DISPLAY;
      if (p->work[2] != 0) {
        p->work[2]--;
        break;
      }
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

// リコイルロッドで突かれて, 伸びた分だけ縮めてからゼロと反対の向きへ飛ばされ, 地形か何かに当たったら倒れる
void CannonHopper_Mode5(CannonHopper* p) {
  s32 dx, y, dy, n;
  bool8 hit;
  switch (p->mode[2]) {
    case 0: {
      n = 0;
      switch (p->form) {
        case 1: {
          n = -PIXEL(18);
          if (p->flags & Y_FLIP) n = PIXEL(18);
          break;
        }
        case 2: {
          n = -PIXEL(24);
          if (p->flags & Y_FLIP) n = PIXEL(24);
          break;
        }
        case 3: {
          n = -PIXEL(35);
          if (p->flags & Y_FLIP) n = PIXEL(35);
          SET_YFLIP(p, !(p->flags & Y_FLIP));
          break;
        }
        case 4: {
          n = -PIXEL(43);
          if (p->flags & Y_FLIP) n = PIXEL(43);
          SET_YFLIP(p, !(p->flags & Y_FLIP));
          break;
        }
      }
      CannonHopper_Move(p, 0, n);
      Hitbox_SetDefs(&p->body, &sCannonHopperHitboxDefs[12]);
      SetSpriteAnimation(p, MOTION(OM220_CANNON_HOPPER, 0));
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = dx = p->pos.x - pZero2->pos.x;
      y = p->pos.y - PIXEL(24);
      VELOCITY(p)->y = dy = y - pZero2->pos.y;
      n = (dx >> 8) * (dx >> 8);
      n += (dy >> 8) * (dy >> 8);
      n = Sqrt(n) << 8;
      if (n != 0) {
        // FAKEMATCH(staged-store)
        VELOCITY(p)->x = (VELOCITY(p)->x * PIXEL(1)) / n;
        VELOCITY(p)->y = (VELOCITY(p)->y * PIXEL(1)) / n;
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
      hit = FALSE;
      p->pos.x += VELOCITY(p)->x;
      if (VELOCITY(p)->x > 0) {
        n = Collision_PushOutLeft(p->pos.x, p->pos.y);
        if (n < 0 && n > -PIXEL(8)) {
          hit = TRUE;
          p->pos.x += n;
        }
      } else {
        n = Collision_PushOutRight(p->pos.x, p->pos.y);
        if (n > 0 && n < PIXEL(8)) {
          hit = TRUE;
          p->pos.x += n;
        }
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) {
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0 && n > -PIXEL(8)) {
          hit = TRUE;
          p->pos.y += n;
        }
      } else {
        n = Collision_PushOutDown(p->pos.x, p->pos.y);
        if (n > 0 && n < PIXEL(8)) {
          hit = TRUE;
          p->pos.y += n;
        }
      }
      if (hit || Collision_GetAttrAt(p->pos.x, p->pos.y) || ((p->body).status & BODY_STATUS_HIT)) CannonHopper_Death0(p);
      break;
    }
  }
}
