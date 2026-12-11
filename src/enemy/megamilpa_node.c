#include "enemy/megamilpa_node.h"

#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "projectile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef void (*MegamilpaNodeFunc)(MegamilpaNode*);

void CreateMegamilpaShards(Entity*, Coords32*);

void MegamilpaNode_Init(MegamilpaNode* p);
void MegamilpaNode_Update(MegamilpaNode* p);
void MegamilpaNode_Die(MegamilpaNode* p);

const EnemyRoutine gMegamilpaNodeRoutine = {
    [ENTITY_INIT] = (EnemyFunc)MegamilpaNode_Init,
    [ENTITY_UPDATE] = (EnemyFunc)MegamilpaNode_Update,
    [ENTITY_DIE] = (EnemyFunc)MegamilpaNode_Die,
    [ENTITY_DISAPPEAR] = (EnemyFunc)DeleteEnemy,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

MegamilpaNode* CreateMegamilpaNode(u8 idx) {
  MegamilpaNode* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_MEGAMILPA_NODE);
    p->work[0] = 0;
    p->nodeIdx = idx;
  }
  return p;
}

void nop_08065928(MegamilpaNode* p);

static const MegamilpaNodeFunc sMegamilpaNodeUpdates1[3] = {
    nop_08065928,
    nop_08065928,
    nop_08065928,
};

void MegamilpaNode_Mode0(MegamilpaNode* p);
void MegamilpaNode_Mode1(MegamilpaNode* p);
void MegamilpaNode_Mode2(MegamilpaNode* p);

static const MegamilpaNodeFunc sMegamilpaNodeUpdates2[3] = {
    MegamilpaNode_Mode0,
    MegamilpaNode_Mode1,
    MegamilpaNode_Mode2,
};

const HitboxDef gMegamilpaNodeHitbox[2] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 4,
           attr : {atk : {flags : ATKFLAG_BLOCK}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(20), PIXEL(20)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0x00,
           hardness : HARDNESS_B3,
           remaining : 0,
           range : {PIXEL(4), PIXEL(0), PIXEL(8), PIXEL(16)},
           },
};

static const u8 sMegamilpaNodeInitModes[2] = {0, 0};

const MotionID sMegamilpaNodeMotions[10] = {
    MOTION(CM160_MEGAMILPA, 0),
    MOTION(CM160_MEGAMILPA, 1),
    MOTION(CM160_MEGAMILPA, 2),
    MOTION(CM160_MEGAMILPA, 3),
    MOTION(CM160_MEGAMILPA, 4),
    MOTION(CM160_MEGAMILPA, 6),
    MOTION(CM160_MEGAMILPA, 7),
    MOTION(CM160_MEGAMILPA, 8),
    MOTION(CM160_MEGAMILPA, 9),
    MOTION(CM160_MEGAMILPA, 10),
};

// 当たり判定を付け, 先頭の節なら姿を出し, 本体と同じ白塗りの ID にして最初の更新をする
void MegamilpaNode_Init(MegamilpaNode* p) {
  Megamilpa* parent = p->parent;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sMegamilpaNodeInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  INIT_BODY(p, &gMegamilpaNodeHitbox[1], 1, NULL);
  if (p->nodeIdx == 0) {
    SetSpriteAnimation(p, MOTION(CM160_MEGAMILPA, 0));
    UpdateSpriteAnimation(p);
  }
  p->flags2 |= WHITE_PAINTABLE;
  p->invincibleID = parent->uniqueID;
  MegamilpaNode_Update(p);
}

// 本体が倒されたら Die へ, そうでなければ今のモードの処理をする
void MegamilpaNode_Update(MegamilpaNode* p) {
  if ((p->parent)->mode[0] > ENTITY_UPDATE) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    MegamilpaNode_Die(p);
    return;
  }
  (sMegamilpaNodeUpdates1[p->mode[1]])(p);
  (sMegamilpaNodeUpdates2[p->mode[1]])(p);
}

// 見えていれば落ちて地形に当たったところで爆発し, 見えていなければそのまま消える
void MegamilpaNode_Die(MegamilpaNode* p) {
  switch (p->mode[1]) {
    case 0: {
      EXIT_BODY(p);
      if (!(p->flags & DISPLAY)) {
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        break;
      }
      VELOCITY(p)->y = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y)) {
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        PlaySound(SE_ENEMY_EXPLODE);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
        CreateMegamilpaShards((Entity*)p, &p->pos);
      }
      break;
    }
  }
}

void nop_08065928(MegamilpaNode* p) {}

// 隠れたまま, 本体の合図 (nodeSignals) を待ってモード 1 か 2 へ
void MegamilpaNode_Mode0(MegamilpaNode* p) {
  Megamilpa* parent = p->parent;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &gMegamilpaNodeHitbox[1]);
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (parent->nodeSignals & 1) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      if (parent->nodeSignals & 2) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

// 本体の周りを半円を描いて回り, 節ごとに決まった角度でレモン弾を撃ち, 回りきったらモード 0 に戻る
// 保留: 386 vs 389 命令, 構造は一致, &parent->unk_be[0] が r7 でなく r8 に入り, しきい値と弾を撃つ部分のレジスタ割当と be0 の読み直しが違う
// 向きの判定は d.y > しきい値 ? be0 != 1 : be0 != 0 の三項演算子で分岐の形が合った, (d.y > しきい値) != be0 は setcc になる, 角度は VELOCITY(p)->y >> 8 を式に直接書くと前半が合う, n を d.y >> 8 から順に代入すると parent が r6 になる
NON_MATCH void MegamilpaNode_Mode1(MegamilpaNode* p) {
#ifdef NONMATCHING_C
  Megamilpa* parent = p->parent;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &gMegamilpaNodeHitbox[1]);
      p->flags &= ~DISPLAY;
      p->delay = p->nodeIdx * 17;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->delay != 0) {
        p->delay--;
        break;
      }
      p->mode[2]++;
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &gMegamilpaNodeHitbox[0]);
      p->work[2] = 0;
      p->flags |= DISPLAY;
      if (p->nodeIdx == 0) {
        SET_FACING(p, parent->unk_be[0]);
        SET_YFLIP(p, parent->unk_be[1]);
      } else {
        SET_FACING(p, parent->unk_be[0] ^ parent->unk_be[1]);
        SET_YFLIP(p, parent->unk_be[1]);
      }
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = 192;
      VELOCITY(p)->x *= 1 - parent->unk_be[0] * 2;
      VELOCITY(p)->y = parent->unk_be[0] * Q8(128);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      s32 a, limit;
      p->pos.x = COS(VELOCITY(p)->y >> 8) * 72;
      p->pos.x += (parent->home).x;
      p->pos.y = -SIN(VELOCITY(p)->y >> 8) * 72;
      p->pos.y += (parent->home).y;
      if (p->work[2] == 0) {
        s32 threshold = 0xBA3 * p->nodeIdx + 0x666;
        if (parent->unk_be[0]) threshold = Q8(128) - threshold;
        if ((VELOCITY(p)->y > threshold ? parent->unk_be[0] != 1 : parent->unk_be[0] != 0) || VELOCITY(p)->y == threshold) {
          Coords32 c;
          s32 n, angle;
          p->work[2] = 1;
          n = VELOCITY(p)->y >> 8;
          n = 128 - n;
          n = (n * 5) / 128 * 32;
          angle = 128 - n;
          if (parent->unk_be[1]) angle += 128;
          // FAKEMATCH(staged-store)
          c.x = p->pos.x;
          c.x += COS(angle) * 12;
          c.y = p->pos.y;
          c.y += -SIN(angle) * 12;
          PlaySound(SE_ENEMY_SHOT);
          CreateLemon(&c, parent->unk_be[1] ? PIXEL(2) : -PIXEL(2), n - 128);
        }
      }
      VELOCITY(p)->y += VELOCITY(p)->x;
      limit = Q8(127);
      if (parent->unk_be[0]) limit = Q8(1);
      if ((VELOCITY(p)->y > limit ? parent->unk_be[0] != 1 : parent->unk_be[0] != 0) || VELOCITY(p)->y == limit) {
        VELOCITY(p)->y = limit;
        p->mode[1] = 0, p->mode[2] = 0;
      }
      a = VELOCITY(p)->y >> 8;
      if (parent->unk_be[0] != (p->nodeIdx == 0 && parent->unk_be[1])) a = 128 - a;
      a = (a * 5) / 128;
      if (a > 4) a = 4;
      if (p->nodeIdx != 0) a += 5;
      SetSpriteAnimation(p, sMegamilpaNodeMotions[a]);
      _FUN_0801779c(p);
      break;
    }
  }
#else
  INCFUNC("asm/func/MegamilpaNode_Mode1.inc");
#endif
}

// 節ごとにずらして本体の脇を縦に往復し, 決まったコマで横へレモン弾を撃つ
void MegamilpaNode_Mode2(MegamilpaNode* p) {
  Megamilpa* parent = p->parent;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &gMegamilpaNodeHitbox[1]);
      p->shotCount = 0;
      if (p->nodeIdx == 0) {
        GotoSpriteAnimation(p, MOTION(CM160_MEGAMILPA, 11), (p->nodeIdx * 4) % 10, 4);
      } else {
        GotoSpriteAnimation(p, MOTION(CM160_MEGAMILPA, 5), (p->nodeIdx * 4) % 10, 4);
      }
      UpdateSpriteAnimation(p);
      p->flags &= ~DISPLAY;
      p->delay = p->nodeIdx * 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->delay != 0) {
        p->delay--;
        break;
      }
      p->work[3] = 0;
      p->mode[2]++;
      break;
    }
    case 2: {
      Hitbox_SetDefs(&p->body, &gMegamilpaNodeHitbox[0]);
      UpdateSpriteAnimation(p);
      p->flags |= DISPLAY;
      SET_FACING(p, parent->unk_be[0]);
      SET_YFLIP(p, 1 ^ p->work[3]);
      // FAKEMATCH(plus-minus-n)
      p->pos.x = (parent->home).x + PIXEL(48);
      p->pos.x -= (parent->unk_be[0] ^ p->work[3]) * PIXEL(96);
      p->pos.y = (parent->home).y;
      p->pos.y -= p->work[3] * PIXEL(160);
      // IDIOM(plus-minus-n)
      VELOCITY(p)->y = p->work[3] * PIXEL(2) - PIXEL(1);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (((p->motion).cmdIdx == 0 && (p->nodeIdx & 1)) || ((p->motion).cmdIdx == 5 && !(p->nodeIdx & 1))) {
        if ((p->motion).duration == 3) {
          p->shotCount++;
          if (((p->shotCount + p->nodeIdx) & 3) == 0) {
            Coords32 c;
            s8 half = (p->motion).cmdIdx / 5;
            s32 dir = half ^ parent->unk_be[0];
            // FAKEMATCH(plus-minus-n)
            c.x = p->pos.x - PIXEL(12);
            c.x += dir * PIXEL(24);
            c.y = p->pos.y;
            PlaySound(SE_ENEMY_SHOT);
            CreateLemon(&c, PIXEL(2), dir << 7);
          }
        }
      }
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3]) {
        if (p->pos.y > (parent->home).y) p->mode[2]++;
      } else {
        if (p->pos.y < (parent->home).y - PIXEL(160)) p->mode[2]++;
      }
      break;
    }
    case 4: {
      Hitbox_SetDefs(&p->body, &gMegamilpaNodeHitbox[1]);
      if (p->work[3]) {
        p->mode[1] = 0, p->mode[2] = 0;
        break;
      }
      p->flags &= ~DISPLAY;
      p->work[2] = 8;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      if (p->work[2] != 0) {
        p->work[2]--;
        break;
      }
      p->work[3]++;
      p->mode[2] = 2;
      break;
    }
  }
}
