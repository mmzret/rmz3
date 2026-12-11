#include "enemy/glacierle_arm.h"

#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "random.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef void (*GlacierleAtkArmFunc)(GlacierleAtkArm*);

void GlacierleAtkArm_Init(GlacierleAtkArm* p);
void GlacierleAtkArm_Update(GlacierleAtkArm* p);
void GlacierleAtkArm_Die(GlacierleAtkArm* p);
static void GlacierleAtkArm_OnHit(HitboxBody*, Coords32*, Coords32*);

const EnemyRoutine gGlacierleAtkArmRoutine = {
    [ENTITY_INIT] = (void*)GlacierleAtkArm_Init,
    [ENTITY_UPDATE] = (void*)GlacierleAtkArm_Update,
    [ENTITY_DIE] = (void*)GlacierleAtkArm_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

void nop_08082a1c(GlacierleAtkArm* p);

static const GlacierleAtkArmFunc sGlacierleAtkArmUpdates1[3] = {
    nop_08082a1c,
    nop_08082a1c,
    nop_08082a1c,
};

void GlacierleAtkArm_Mode0(GlacierleAtkArm* p);
void GlacierleAtkArm_Mode1(GlacierleAtkArm* p);
void GlacierleAtkArm_Mode2(GlacierleAtkArm* p);

static const GlacierleAtkArmFunc sGlacierleAtkArmUpdates2[3] = {
    GlacierleAtkArm_Mode0,
    GlacierleAtkArm_Mode1,
    GlacierleAtkArm_Mode2,
};

static const HitboxDef sGlacierleAtkArmHitboxDefs[2] = {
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
     damage : 5,
     attr : {atk : {flags : ATKFLAG_BLOCK}},
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(12), PIXEL(0), PIXEL(26), PIXEL(26)},
     },
};

static const u8 sGlacierleAtkArmInitModes[3] = {0, 1, 2};

// 腕の手を作る, 関節はまだない
GlacierleAtkArm* createGlacierleAtkHand(Entity* glacierle) {
  GlacierleAtkArm* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_GLACIERLE_ARM);
    p->work[0] = 0;
    EnableSpriteAnimation_Rotatable(p);
    p->link = NULL;
    p->owner = glacierle;
    VELOCITY(p)->x = 0;
    VELOCITY(p)->y = 0;
    p->unk_b5 = TRUE;
    p->jointCount = 0;
    p->flags2 |= WHITE_PAINTABLE;
    p->invincibleID = glacierle->uniqueID;
  }
  return p;
}

// 手のすぐ先に関節を 1 つ足す, 先に関節があればその位置と速さを引き継ぐ
GlacierleAtkArm* GlacierleArm_AddJoint(GlacierleAtkArm* hand, Entity* glacierle) {
  GlacierleAtkArm* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    Entity* next;
    INIT_ENEMY_ROUTINE(p, ENEMY_GLACIERLE_ARM);
    p->work[0] = 1;
    p->link = hand->link;
    p->owner = (Entity*)hand;
    next = hand->link;
    if (next != NULL) {
      next->owner = (Entity*)p;
      VELOCITY(p)->x = VELOCITY(next)->x;
      VELOCITY(p)->y = VELOCITY(next)->y;
      p->pos.x = next->pos.x;
      p->pos.y = next->pos.y;
      if (next->link != NULL) {
        p->pos.x += next->pos.x - (next->link->pos).x;
        p->pos.y += next->pos.y - (next->link->pos).y;
      }
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
    } else {
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
    }
    p->flags2 |= WHITE_PAINTABLE;
    p->invincibleID = glacierle->uniqueID;
    p->glacierle = glacierle;
    hand->link = (Entity*)p;
    p->jointIdx = hand->jointCount;
    hand->jointCount++;
  }
  return p;
}

// 関節の先に付く吸盤を作る
GlacierleAtkArm* createGlacierleSucker(GlacierleAtkArm* joint, Entity* glacierle) {
  GlacierleAtkArm* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_GLACIERLE_ARM);
    p->work[0] = 2;
    p->link = (Entity*)joint;
    p->flags2 |= WHITE_PAINTABLE;
    p->invincibleID = glacierle->uniqueID;
    p->glacierle = glacierle;
  }
  return p;
}

// 手に一番近い関節を外して消す
void GlacierleArm_RemoveJoint(GlacierleAtkArm* p) {
  Entity* j = p->link;
  if (j != NULL) {
    if (j->link != NULL) (j->link)->owner = (Entity*)p;
    p->link = j->link;
    p->jointCount--;
    j->flags &= ~DISPLAY;
    j->flags &= ~FLIPABLE;
    EXIT_BODY(j);
    SET_ENEMY_ROUTINE(j, ENTITY_DISAPPEAR);
  }
}

// 関節の数が 10 になるまで足すか減らす
void GlacierleArm_SetJointCount(GlacierleAtkArm* hand, Entity* glacierle, s32 x, s32 y) {
  s32 i;
  s32 target = 10;
  if (target != hand->jointCount) {
    s32 count = hand->jointCount;
    if (target > count) {
      for (i = 0; i < target - count; i++) GlacierleArm_AddJoint(hand, glacierle);
    } else {
      for (i = 0; i < count - target; i++) GlacierleArm_RemoveJoint(hand);
    }
  }
}

// 手に近い 2 つの関節の間の長さを返す, 関節が 2 つなければ 0
u32 GlacierleArm_GetJointLength(GlacierleAtkArm* p) {
  Entity* j = p->link;
  if (j != NULL && j->link != NULL) {
    Entity* next = j->link;
    s32 dx = next->pos.x - j->pos.x;
    s32 dy = next->pos.y - j->pos.y;
    u32 len = (dx >> 8) * (dx >> 8);
    len += (dy >> 8) * (dy >> 8);
    len = Sqrt(len) << 8;
    return len;
  }
  return 0;
}

// 手に近い関節ほど大きく, 関節の速さに (x, y) を割り振って足す
void GlacierleArm_AddJointSpeed(GlacierleAtkArm* p, s32 x, s32 y) {
  s32 i = p->jointCount;
  Entity* j;
  for (j = p->link; j != NULL; j = j->link) {
    VELOCITY(j)->x += (x * i) / p->jointCount;
    VELOCITY(j)->y += (y * i) / p->jointCount;
    i--;
  }
}

// 手から (x, y) へ向けて関節を等間隔に並べ, 手をその向きに回す
// 保留: 命令数は一致, ArcTan2 に渡す x >> 8, y >> 8 と &p->angle を退避するスタックの順だけが違う (原典は sp, sp+4, sp+8 の順)
// len は和を 2 文で積み Sqrt(len) << 8 にすると合う (PIXEL() では合わない), ループは for (...; i++, j = j->link), 引数を変数に受ける / 角度のポインタを変数にするのは試済
NON_MATCH void GlacierleArm_Stretch(GlacierleAtkArm* p, s32 x, s32 y) {
#ifdef NONMATCHING_C
  s32 len, sx, sy, i;
  Entity* j;
  x -= p->pos.x;
  y -= p->pos.y;
  len = (x >> 8) * (x >> 8);
  len += (y >> 8) * (y >> 8);
  len = Sqrt(len) << 8;
  sx = p->pos.x;
  sy = p->pos.y;
  if (len != 0) {
    s32 ux, uy;
    ux = (x * PIXEL(1)) / len;
    sx = ux * 4;
    sx += p->pos.x;
    uy = (y * PIXEL(1)) / len;
    sy = uy * 4;
    sy += p->pos.y;
    x -= ux * 8;
    y -= uy * 8;
  }
  j = p->link;
  if (p->jointCount == 1) {
    if (j != NULL) {
      j->pos.x = sx;
      j->pos.y = sy;
    }
  } else {
    for (i = 0; j != NULL; i++, j = j->link) {
      // FAKEMATCH(staged-store)
      j->pos.x = sx;
      j->pos.x += (x * i) / (p->jointCount - 1);
      UNK_COORD(j)->x = j->pos.x;
      // FAKEMATCH(staged-store)
      j->pos.y = sy;
      j->pos.y += (y * i) / (p->jointCount - 1);
      UNK_COORD(j)->y = j->pos.y;
    }
  }
  p->angle = ArcTan2(x >> 8, y >> 8) >> 8;
#else
  INCFUNC("asm/func/GlacierleArm_Stretch.inc");
#endif
}

// 腕の関節を紐のように動かす, 重力で落として長さを保つよう引き寄せ, 速さを位置の差から作る, swing なら手を先の関節に付けて床に当たったら向きを変える
// 保留: 348 vs 349 命令, 関節どうしを引き寄せるところで dx / dy のレジスタ (原典は dx が r7, dy が r6) と next の置き場所 (原典は r3) が入れ替わる
// -(SIN * PIXEL(16)) / 256 のように掛け算全体に - を付けると割り算が畳まれずに合う, 最初の関節を first に取っておく, 押し戻しは p の座標で呼ぶと合う, 変数の宣言順 / ブロックごとの変数 / 押し戻しの結果を別の変数にする / 引き寄せの dx, dy を Coords32 で受ける (14 命令増える) のは試済
NON_MATCH bool8 GlacierleArm_UpdateRope(GlacierleAtkArm* p, bool8 swing) {
#ifdef NONMATCHING_C
  Entity* j;
  Entity* next;
  Entity* first;
  s32 dx, dy, len;
  j = p->link;
  if (swing) {
    while (j != NULL && j->link != NULL) {
      VELOCITY(j)->y += 64;
      j->pos.x += VELOCITY(j)->x;
      j->pos.y += VELOCITY(j)->y;
      if (VELOCITY(j)->y > 0) {
        dy = Collision_PushOutUp(j->pos.x, j->pos.y);
        if (dy < 0) j->pos.y += dy;
      }
      j = j->link;
    }
  } else {
    while (j != NULL && j->link != NULL) {
      VELOCITY(j)->y += 32;
      j->pos.x += VELOCITY(j)->x;
      j->pos.y += VELOCITY(j)->y;
      j = j->link;
    }
  }
  j = p->link;
  next = NULL;
  if (j != NULL) next = j->link;
  while (next != NULL) {
    dx = next->pos.x - j->pos.x;
    dy = next->pos.y - j->pos.y;
    len = Sqrt(dx * dx + dy * dy);
    if (len != 0) {
      dx = (dx * PIXEL(1)) / len;
      dy = (dy * PIXEL(1)) / len;
      len = (len - UNK_COORD(p)->x) / 2;
      dx = Q8_MUL(dx, len);
      dy = Q8_MUL(dy, len);
      j->pos.x += dx;
      j->pos.y += dy;
      next->pos.x -= dx;
      next->pos.y -= dy;
    }
    j = next;
    next = next->link;
  }
  first = p->link;
  for (j = first; j != NULL; j = j->link) {
    s32 k;
    dx = j->pos.x - UNK_COORD(j)->x;
    dy = j->pos.y - UNK_COORD(j)->y;
    k = 250;
    if (swing) k = 225;
    VELOCITY(j)->x = Q8_MUL(dx, k);
    VELOCITY(j)->y = Q8_MUL(dy, k);
    UNK_COORD(j)->x = j->pos.x;
    UNK_COORD(j)->y = j->pos.y;
  }
  j = first;
  if (swing) {
    if (j != NULL) {
      s32 ofs;
      u8 angle;
      p->pos.x = j->pos.x;
      p->pos.y = j->pos.y;
      angle = p->angle;
      if ((s8)(angle + 64) >= 0) {
        ofs = -(SIN(angle) * PIXEL(16)) / 256 + Q8_MUL(COS(angle), PIXEL(14));
        dy = Collision_PushOutUp(p->pos.x, p->pos.y + ofs);
        if (dy < 0) {
          angle += RANDOM(gRng) % 6;
          p->angle = angle - dy / 256;
          return TRUE;
        }
        p->angle = angle - 2;
      } else {
        ofs = -(SIN(angle) * PIXEL(16)) / 256 + -(COS(angle) * PIXEL(14)) / 256;
        dy = Collision_PushOutUp(p->pos.x, p->pos.y + ofs);
        if (dy < 0) {
          angle -= RANDOM(gRng) % 6;
          p->angle = angle + dy / 256;
          return TRUE;
        }
        p->angle = angle + 2;
      }
    }
  } else if (j != NULL && j->link != NULL) {
    u8 angle;
    next = j->link;
    dx = next->pos.x - j->pos.x;
    dy = next->pos.y - j->pos.y;
    angle = ArcTan2(dx >> 8, dy >> 8) >> 8;
    p->angle = angle;
    // FAKEMATCH(staged-store)
    p->pos.x = j->pos.x;
    p->pos.x -= COS(angle) * 4;
    p->pos.y = j->pos.y;
    p->pos.y -= SIN(angle) * 4;
  }
  return FALSE;
#else
  INCFUNC("asm/func/GlacierleArm_UpdateRope.inc");
#endif
}

// 先の隣 (link) を angle の向きへ 17 ドット離して置き, 自分はその向きに回す
void GlacierleArm_PlaceNext(GlacierleAtkArm* p, u8 angle) {
  Entity* next = p->link;
  if (next != NULL) {
    p->angle = angle - 64;
    // FAKEMATCH(staged-store)
    next->pos.x = p->pos.x;
    next->pos.x += COS(angle) * 17;
    next->pos.y = p->pos.y;
    next->pos.y += SIN(angle) * 17;
  }
}

static void GlacierleAtkArm_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}

// 種類ごとのモードにし, 手だけ当たり判定を付けて最初の更新をする
void GlacierleAtkArm_Init(GlacierleAtkArm* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sGlacierleAtkArmInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  if (p->work[0] == 0) INIT_BODY(p, sGlacierleAtkArmHitboxDefs, 1, GlacierleAtkArm_OnHit);
  GlacierleAtkArm_Update(p);
}

// 今のモードの処理をする
void GlacierleAtkArm_Update(GlacierleAtkArm* p) {
  (sGlacierleAtkArmUpdates1[p->mode[1]])(p);
  (sGlacierleAtkArmUpdates2[p->mode[1]])(p);
}

// 手と関節は落ちて地形に当たったら煙を出して消え, 吸盤はそのまま消える
void GlacierleAtkArm_Die(GlacierleAtkArm* p) {
  switch (p->work[0]) {
    case 0:
    case 1: {
      switch (p->mode[1]) {
        case 0: {
          VELOCITY(p)->y = 0;
          p->mode[1]++;
          FALLTHROUGH;
        }
        case 1: {
          VELOCITY(p)->y += PIXEL(0.25);
          if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
          p->pos.y += VELOCITY(p)->y;
          if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
            if (p->work[0] == 0) {
              CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
              PlaySound(SE_ENEMY_EXPLODE);
            } else if (p->jointIdx & 1) {
              CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
            }
            SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
          }
          break;
        }
      }
      break;
    }
    case 2: {
      SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      break;
    }
  }
}

void nop_08082a1c(GlacierleAtkArm* p) {}

// 手, 向きを保ったまま回転できる姿にし, グラチャーが倒されたら Die へ
void GlacierleAtkArm_Mode0(GlacierleAtkArm* p) {
  switch (p->mode[2]) {
    case 0: {
      u8 angle = p->angle;
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM089_GLACIERLE_HAND, 0));
      p->angle = angle;
      if (!p->unk_b5) UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sGlacierleAtkArmHitboxDefs[1]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->unk_b5) UpdateSpriteAnimation(p);
      break;
    }
  }
  if ((p->owner)->mode[0] > ENTITY_UPDATE) SET_ENEMY_ROUTINE(p, ENTITY_DIE);
}

// 関節, グラチャーが倒されたら Die へ
void GlacierleAtkArm_Mode1(GlacierleAtkArm* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM089_GLACIERLE_HAND, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if ((p->glacierle)->mode[0] > ENTITY_UPDATE) SET_ENEMY_ROUTINE(p, ENTITY_DIE);
}

// 吸盤, 向きを保ったまま回転できる姿にし, グラチャーが倒されたら Die へ
void GlacierleAtkArm_Mode2(GlacierleAtkArm* p) {
  switch (p->mode[2]) {
    case 0: {
      u8 angle = p->angle;
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM089_GLACIERLE_HAND, 2));
      p->angle = angle;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
  if ((p->glacierle)->mode[0] > ENTITY_UPDATE) SET_ENEMY_ROUTINE(p, ENTITY_DIE);
}
