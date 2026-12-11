#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "score.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Snakecord {
  HITBOX_ENTITY_HDR;  // 0x00
  Entity* elfx;       // 0xB4, Element FX
  u8 swingCount;      // 0xB8, 揺れて真ん中を戻った回数, 4 回で吊りが切れる
  u8 unk_b9[11];      // 0xB9
} Snakecord;
static_assert(sizeof(Snakecord) == sizeof(Enemy));

typedef void (*SnakecordFunc)(Snakecord*);

Entity* CreateSnakecordShock(Entity*);
void CreateSnakecordDebris(s32, s32);
Entity* CreateSnakecordSpark(Entity*);
Entity* CreateSnakecordSparkBurst(Entity*);

static void Snakecord_Init(Snakecord* p);
static void Snakecord_Update(Snakecord* p);
static void Snakecord_Die(Snakecord* p);

const EnemyRoutine gSnakecordRoutine = {
    [ENTITY_INIT] = (void*)Snakecord_Init,
    [ENTITY_UPDATE] = (void*)Snakecord_Update,
    [ENTITY_DIE] = (void*)Snakecord_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// dx だけ横に動かして地形から押し出し, 右の壁に当たれば 1, 左の壁なら 2 を返す
static u8 Snakecord_MoveX(Entity* p, s32 dx) {
  if (dx != 0) {
    p->pos.x += dx;
    if (dx < 0) {
      s32 val = Collision_PushOutRightTilesOnly(p->pos.x, p->pos.y);
      if (val > 0) {
        p->pos.x += val;
        return 2;
      }
    } else {
      s32 val = Collision_PushOutLeftTilesOnly(p->pos.x, p->pos.y);
      if (val < 0) {
        p->pos.x += val;
        return 1;
      }
    }
  }
  return 0;
}

// dy だけ縦に動かして地形から押し出し, 床に当たれば 1, 天井なら 2 を返す
static u8 Snakecord_MoveY(Entity* p, s32 dy) {
  if (dy != 0) {
    p->pos.y += dy;
    if (dy < 0) {
      s32 val = Collision_PushOutDownTilesOnly(p->pos.x, p->pos.y);
      if (val > 0) {
        p->pos.y += val;
        return 2;
      }
    } else {
      s32 val = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y);
      if (val < 0) {
        p->pos.y += val;
        return 1;
      }
    }
  }
  return 0;
}

// 吊りの節に重力をかけ, 隣どうしを 14 ドットに保つように引き合わせ, 動いた量を減衰させて次の速度にする
static void Snakecord_SimulateCord(Snakecord* p) {
  Entity* cur;
  Entity* next;
  u8 i;
  s32 dx, dy, n;
  for (cur = (Entity*)p; cur != NULL; cur = cur->owner) {
    VELOCITY(cur)->y += 64;
    if (cur->work[2] != 0) {
      if (p->mode[1] == 1) {
        cur->pos.x += VELOCITY(cur)->x;
        cur->pos.y += VELOCITY(cur)->y;
      } else {
        Snakecord_MoveX(cur, VELOCITY(cur)->x);
        Snakecord_MoveY(cur, VELOCITY(cur)->y);
      }
    }
  }
  cur = (Entity*)p;
  next = cur->owner;
  i = 0;
  if (next != NULL) {
    do {
      u8 angle;
      dx = next->pos.x - cur->pos.x;
      dy = next->pos.y - cur->pos.y;
      angle = (ArcTan2(dx, dy) >> 8) + 64;
      if (i == 0) cur->angle = angle + 0xC0;
      next->angle = angle;
      n = Sqrt(dx * dx + dy * dy);
      if (n != 0) {
        s32 f;
        dx = (dx << 8) / n;
        dy = (dy << 8) / n;
        f = Q8_MUL(n - PIXEL(14), Q8(0.625));
        dx = Q8_MUL(dx, f);
        dy = Q8_MUL(dy, f);
        if (p->mode[1] == 1) {
          cur->pos.x += dx;
          cur->pos.y += dy;
          if (next->work[2] != 0) {
            next->pos.x -= dx;
            next->pos.y -= dy;
          }
        } else {
          Snakecord_MoveX(cur, dx);
          Snakecord_MoveY(cur, dy);
          if (next->work[2] != 0) {
            Snakecord_MoveX(next, -dx);
            Snakecord_MoveY(next, -dy);
          }
        }
      }
      cur = next;
      next = cur->owner;
      i++;
    } while (next != NULL);
  }
  for (cur = (Entity*)p; cur != NULL; cur = cur->owner) {
    n = 254;
    dx = cur->pos.x - UNK_COORD(cur)->x;
    dy = cur->pos.y - UNK_COORD(cur)->y;
    VELOCITY(cur)->x = Q8_MUL(dx, n);
    VELOCITY(cur)->y = Q8_MUL(dy, n);
    UNK_COORD(cur)->x = cur->pos.x;
    UNK_COORD(cur)->y = cur->pos.y;
  }
}

// 天井側の 2 つの節を倒して吊りを切り離し, 頭を Mode3 で落とす
static void Snakecord_CutCord(Entity* p) {
  while (p->owner != NULL) {
    p = p->owner;
  }
  while (p != NULL) {
    if (p->work[2] < 2) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      p->mode[1] = 1;
      (p->link)->owner = NULL;
    }
    if (p->work[0] == 0) {
      p->mode[1] = 3, p->mode[2] = 0;
    }
    p = p->link;
  }
}

// 0x08074134
static void SnakeCord_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Entity* p = body->owner;
  if ((body->hitStatus & BODY_STATUS_HIT_NO_DAMAGE) && (p->work[0] == 1) && (body->hitStatus & BODY_STATUS_SLASHED)) {
    Snakecord_CutCord(p);
  }
}

// 頭が倒されたら胴の節をすべて倒し, 倒れ方を決めて Die を呼ぶ
static bool8 Snakecord_TryKill(Snakecord* p) {
  if (p->work[0] == 0 && ((p->body).status & BODY_STATUS_DEAD)) {
    u8 i = 0;
    Entity* q = p->owner;
    while (q != NULL) {
      SET_ENEMY_ROUTINE(q, ENTITY_DIE);
      q->mode[1] = 1;
      q = q->owner;
      i++;
    }

    if ((p->mode[1] < 1 || p->mode[1] > 2) || (i == 2)) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      if ((p->body).status & BODY_STATUS_RECOILED) {
        p->mode[1] = 2;
      } else {
        p->mode[1] = 0;
      }
    } else {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      p->mode[1] = 0;
    }
    Snakecord_Die(p);
    return TRUE;
  }
  return FALSE;
}

static void Snakecord_WaitElement(Snakecord* p);
static void nop_08074618(Snakecord* p);
static void Snakecord_CheckRecoil(Snakecord* p);
static void Snakecord_CheckRecoilAndBind(Snakecord* p);
static void Snakecord_CheckReleased(Snakecord* p);

static const SnakecordFunc sSnakecordUpdates1[12] = {
    Snakecord_WaitElement,
    nop_08074618,
    nop_08074618,
    Snakecord_CheckRecoil,
    Snakecord_CheckRecoil,
    Snakecord_CheckRecoil,
    Snakecord_CheckRecoil,
    Snakecord_CheckRecoilAndBind,
    Snakecord_CheckRecoilAndBind,
    Snakecord_CheckReleased,
    nop_08074618,
    Snakecord_CheckRecoil,
};

static void Snakecord_Mode0(Snakecord* p);
static void Snakecord_Mode1(Snakecord* p);
static void Snakecord_Mode2(Snakecord* p);
static void Snakecord_Mode3(Snakecord* p);
static void Snakecord_Mode4(Snakecord* p);
static void Snakecord_Mode5(Snakecord* p);
static void Snakecord_Mode6(Snakecord* p);
static void Snakecord_Mode7(Snakecord* p);
static void Snakecord_Mode8(Snakecord* p);
static void Snakecord_Mode9(Snakecord* p);
static void Snakecord_Mode10(Snakecord* p);
static void Snakecord_Mode11(Snakecord* p);

const SnakecordFunc sSnakecordUpdates[12] = {
    Snakecord_Mode0,
    Snakecord_Mode1,
    Snakecord_Mode2,
    Snakecord_Mode3,
    Snakecord_Mode4,
    Snakecord_Mode5,
    Snakecord_Mode6,
    Snakecord_Mode7,
    Snakecord_Mode8,
    Snakecord_Mode9,
    Snakecord_Mode10,
    Snakecord_Mode11,
};

static void Snakecord_Death0(Snakecord* p);
static void Snakecord_Death1(Snakecord* p);
static void Snakecord_Mode10(Snakecord* p);

const SnakecordFunc sSnakecordDeads[3] = {
    Snakecord_Death0,
    Snakecord_Death1,
    Snakecord_Mode10,
};

static const HitboxDef sSnakecordHitboxDefs[] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(4), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 2,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {-PIXEL(4), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     hardness : HARDNESS_B3,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(8), PIXEL(8), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(2), -PIXEL(26), PIXEL(11), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 2,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {-PIXEL(2), -PIXEL(26), PIXEL(11), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 1,
     bindFlags : 0x21,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(2), -PIXEL(8), PIXEL(11), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 2,
     hardness : 8,
     remaining : 0,
     range : {-PIXEL(2), -PIXEL(8), PIXEL(11), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 1,
     bindFlags : 0x21,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(5), -PIXEL(16), PIXEL(64), PIXEL(64)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(2), -PIXEL(11), PIXEL(11), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 2,
     hardness : HARDNESS_B3,
     remaining : 0,
     range : {-PIXEL(2), -PIXEL(11), PIXEL(11), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(2), -PIXEL(3), PIXEL(11), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 2,
     hardness : 8,
     remaining : 0,
     range : {-PIXEL(2), -PIXEL(3), PIXEL(11), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(2), -PIXEL(26), PIXEL(11), PIXEL(10)},
     },
};  // 0x08366E9C

// 0x08366FEC
// 這うアニメのコマごとの当たり判定 (sSnakecordHitboxDefs の添字)
static const u8 sSnakecordFrameHitboxes[13] = {
    4,
    4,
    4,
    4,
    4,
    4,
    9,
    9,
    11,
    11,
    11,
    11,
    11,
};

static const Coords32 sSnakecordElementCoords[2] = {
    {PIXEL(0), -PIXEL(24)},
    {PIXEL(0), -PIXEL(16)},
};  // 0x08366FFC

static const u8 sSnakecordInitModes[4] = {1, 2, 0, 0};  // 0x0836700C

// 凍ったら 1 回だけ更新してから止める (ゼロを捕まえていたら放す), 凍っている間に Mode3 以降でリコイルロッドで突かれたら動きを戻す
static bool8 Snakecord_UpdateFrozen(Snakecord* p) {
  if (p->mode[1] != 10 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          if (p->mode[1] == 9) {
            Entity* shock;
            p->renderPrio = 24;
            if (Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y) < 0) {
              p->mode[1] = 11;
            } else {
              p->mode[1] = 4;
            }
            p->mode[2] = 0;
            shock = p->link;
            if (shock != NULL) {
              shock->flags &= ~DISPLAY;
              shock->flags &= ~FLIPABLE;
              SET_VFX_ROUTINE(shock, ENTITY_DISAPPEAR);
            }
          }
          (sSnakecordUpdates1[p->mode[1]])(p);
          (sSnakecordUpdates[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if (IsFrozen(p)) {
          if (p->mode[1] > 2 && ((p->body).status & BODY_STATUS_WHITE) && ((p->body).status & BODY_STATUS_RECOILED)) break;
          return TRUE;
        }
        p->mode[3] = 0;
        break;
      }
    }
  }
  return FALSE;
}

// 頭 (work[0] == 0) が属性攻撃を受けたら, リコイルロッドなら Mode10 に, そうでなければ属性エフェクトを付けて Mode0 に移る
static void Snakecord_ApplyElementHit(Snakecord* p) {
  if (p->work[0] == 0 && p->mode[1] != 1 && p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 10, p->mode[2] = 0;
    } else {
      if ((p->body).hitElement == ELEMENT_FLAME) {
        p->elfx = Element_ApplyEffect(0, (void*)p, &sSnakecordElementCoords[1]);
      } else {
        p->elfx = Element_ApplyEffect(0, (void*)p, &sSnakecordElementCoords[0]);
      }
      if (p->elfx != NULL) p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

// 改造カードで HP を決めて当たり判定を付け, 頭 (work[0] == 0) なら天井から斜めに 4 つの節をつないで吊り下がる
static void Snakecord_Init(Snakecord* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sSnakecordInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  p->flags &= ~DISPLAY;
  EnableSpriteAnimation_Normal(p);
  if (FLAG(gSystemSaveData.flags, MOD_SNAKECORD) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    INIT_BODY(p, sSnakecordHitboxDefs, 12, NULL);
  } else {
    INIT_BODY(p, sSnakecordHitboxDefs, 8, NULL);
  }
  HitboxBody_SetOnHit(SnakeCord_OnHit, &p->body);
  p->elfx = NULL;
  if (p->work[0] == 0) {
    Entity* prev = NULL;
    s32 x = p->pos.x;
    s32 y = Collision_FindCeilingY(x, p->pos.y);
    s32 i;
    for (i = 0; i < 4; i++) {
      Entity* q = AllocEntityFirst(gEnemyHeaderPtr);
      if (q != NULL) {
        INIT_ENEMY_ROUTINE(q, ENEMY_SNAKECORD);
        q->work[0] = 1;
        q->work[2] = i;
        q->pos.x = x;
        q->pos.y = y;
        UNK_COORD(q)->x = x;
        UNK_COORD(q)->y = y;
        q->owner = prev;
        if (prev != NULL) prev->link = q;
        prev = q;
        x += COS(50) * 14;
        y += SIN(50) * 14;
      }
    }
    p->work[2] = i;
    p->owner = prev;
    p->link = NULL;
    if (prev != NULL) prev->link = (Entity*)p;
    p->pos.x = x;
    p->pos.y = y;
  } else {
    Snakecord_Update(p);
  }
}

// 胴の節は頭が消えたら消え, 頭が倒れたら倒れる, 頭は倒れていなければ属性攻撃を受け, mode[1] の判定と処理を呼ぶ
static void Snakecord_Update(Snakecord* p) {
  if (p->work[0] == 1 && p->link != NULL) {
    if ((p->link)->mode[0] > ENTITY_DIE) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    if ((p->link)->mode[0] > ENTITY_UPDATE) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      p->mode[1] = 1;
      return;
    }
  }
  if (Snakecord_TryKill(p)) return;
  Snakecord_ApplyElementHit(p);
  if (Snakecord_UpdateFrozen(p)) return;
  (sSnakecordUpdates1[p->mode[1]])(p);
  (sSnakecordUpdates[p->mode[1]])(p);
}

// メットール化が有効なら消え, そうでなければモードに応じた倒れ方を呼ぶ
static void Snakecord_Die(Snakecord* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sSnakecordDeads[p->mode[1]])(p);
}

static void nop_08074618(Snakecord* _) {}

// リコイルロッドで突かれたら Mode10 に, ゼロを捕まえたら Mode9 に移る
static void Snakecord_CheckRecoilAndBind(Snakecord* p) {
  if ((p->body).status & BODY_STATUS_WHITE) {
    if ((p->body).status & BODY_STATUS_RECOILED) p->mode[1] = 10, p->mode[2] = 0;
  }
  if ((p->body).status & BODY_STATUS_BINDING) p->mode[1] = 9, p->mode[2] = 0;
}

// ゼロを放したら電撃を消し, 地形に埋まっていれば Mode11 で這い出し, そうでなければ Mode4 に戻る
static void Snakecord_CheckReleased(Snakecord* p) {
  if (!((p->body).status & BODY_STATUS_BINDING)) {
    Entity* shock;
    p->renderPrio = 24;
    shock = p->link;
    if (shock != NULL) {
      shock->flags &= ~DISPLAY;
      shock->flags &= ~FLIPABLE;
      SET_VFX_ROUTINE(shock, ENTITY_DISAPPEAR);
    }
    if (Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y) < 0) {
      p->mode[1] = 11;
    } else {
      p->mode[1] = 4;
    }
    p->mode[2] = 0;
  }
}

// エフェクトが消えたら当たり判定を戻し, 凍っていなければ埋まり具合で Mode11 か Mode4 に移る, リコイルロッドで突かれたら Mode10 に移る
static void Snakecord_WaitElement(Snakecord* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    Hitbox_SetDefs(&p->body, &sSnakecordHitboxDefs[4]);
    if (!IsFrozen(p)) {
      if (Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y) < 0) {
        p->mode[1] = 11;
      } else {
        p->mode[1] = 4;
      }
      p->mode[2] = 0;
    }
  }
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) p->mode[1] = 10, p->mode[2] = 0;
}

// リコイルロッドで突かれたら Mode10 に移る
static void Snakecord_CheckRecoil(Snakecord* p) {
  if ((p->body).status & BODY_STATUS_WHITE) {
    if ((p->body).status & BODY_STATUS_RECOILED) p->mode[1] = 10, p->mode[2] = 0;
  }
}

// 属性エフェクト中は残りの節を消して止まり, 凍っていなければ足もとに地形が来るまで落ちる
static void Snakecord_Mode0(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      Entity* q = p->owner;
      if (q != NULL) {
        q->flags &= ~DISPLAY;
        q->flags &= ~FLIPABLE;
        EXIT_BODY(q);
        SET_ENEMY_ROUTINE(q, ENTITY_DISAPPEAR);
        q = q->owner;
        q->flags &= ~DISPLAY;
        q->flags &= ~FLIPABLE;
        EXIT_BODY(q);
        SET_ENEMY_ROUTINE(q, ENTITY_DISAPPEAR);
        p->owner = NULL;
      }
      VELOCITY(p)->y = 0;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 12));
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sSnakecordHitboxDefs[5]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!IsFrozen(p) && !Collision_GetAttrAtTilesOnly(p->pos.x, p->pos.y)) {
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
      }
      break;
    }
  }
}

// 胴の節 (work[0] == 1) として回転するスプライトにし, 今の位置を覚えてアニメを回す
static void Snakecord_Mode2(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      Hitbox_SetDefs(&p->body, &sSnakecordHitboxDefs[3]);
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 0));
      p->angle = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 天井から吊られて振り子のように揺れながら電撃を出し, 4 回揺れたら吊りが切れて落ちる
static void Snakecord_Mode1(Snakecord* p) {
  s32 a;
  if (p->mode[2] != 0 && (p->motion).state == ANIM_NEXT_GOTO) {
    if (--p->work[3] == 0) {
      PlaySound(SE_ELECTRIC_SNAKECORD);
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 3));
      CreateSnakecordSparkBurst((Entity*)p);
      p->work[3] = (RANDOM(gRng) & 15) + 1;
    } else {
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 1));
      CreateSnakecordSpark((Entity*)p);
    }
  }
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      Hitbox_SetDefs(&p->body, &sSnakecordHitboxDefs[1]);
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 1));
      CreateSnakecordSpark((Entity*)p);
      p->work[3] = 6;
      p->swingCount = 0;
      p->angle = 0xC0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      a = p->angle - 0xC0;
      VELOCITY(p)->x += Q8_MUL(COS(a - 0x80), a / 3 + 80);
      VELOCITY(p)->y += Q8_MUL(SIN(a - 0x80), a / 3 + 80);
      if (a > 40) p->mode[2]++;
      Snakecord_SimulateCord(p);
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      a = p->angle - 0xC0;
      if (a < 0) p->mode[2]++;
      Snakecord_SimulateCord(p);
      UpdateSpriteAnimation(p);
      break;
    }
    case 3: {
      a = p->angle - 0xC0;
      VELOCITY(p)->x += Q8_MUL(COS(a), 80 - a / 3);
      VELOCITY(p)->y += Q8_MUL(SIN(a), 80 - a / 3);
      if (a < -40) p->mode[2]++;
      Snakecord_SimulateCord(p);
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      a = p->angle - 0xC0;
      if (a > 0) {
        if (++p->swingCount > 3) Snakecord_CutCord((Entity*)p);
        p->mode[2] = 1;
      }
      Snakecord_SimulateCord(p);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// コードを斬られたあと残った節と一緒に落ち, 床に 7 フレーム着いていたら残りの節を消して Mode4 に移る
static void Snakecord_Mode3(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Snakecord_SimulateCord(p);
      if (Collision_GetAttrAtTilesOnly(p->pos.x, p->pos.y + PIXEL(4)) && ++p->work[3] > 6) {
        Entity* q = p->owner;
        if (q != NULL) {
          q->flags &= ~DISPLAY;
          q->flags &= ~FLIPABLE;
          EXIT_BODY(q);
          SET_ENEMY_ROUTINE(q, ENTITY_DISAPPEAR);
          q = q->owner;
          q->flags &= ~DISPLAY;
          q->flags &= ~FLIPABLE;
          EXIT_BODY(q);
          SET_ENEMY_ROUTINE(q, ENTITY_DISAPPEAR);
          p->owner = NULL;
        }
        EnableSpriteAnimation_Normal(p);
        SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 12));
        UpdateSpriteAnimation(p);
        p->mode[1] = 4, p->mode[2] = 0;
      }
      break;
    }
  }
}

// ゼロの方を向いて這い寄り, 近くに来たら Mode6 で跳ぶ構えに入り, 段差から落ちそうなら Mode5 で落ちる
static void Snakecord_Mode4(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 12));
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      bool8 isRight;
      s32 n;
      if (p->work[2] != 0) p->work[2]--;
      n = p->pos.x - pZero2->pos.x;
      if ((n >= -PIXEL(48) && n < PIXEL(48)) && p->work[2] == 0) p->mode[1] = 6, p->mode[2] = 0;
      isRight = n < 0;
      SET_FACING(p, isRight);
      if (!(n >= -PIXEL(16) && n <= PIXEL(16))) {
        // IDIOM(plus-minus-n)
        Snakecord_MoveX((Entity*)p, isRight * PIXEL(1.5) - PIXEL(0.75));
        n = Collision_FindFloorYTilesOnly(p->pos.x, p->pos.y);
        if (n - p->pos.y > PIXEL(4)) {
          p->mode[1] = 5, p->mode[2] = 0;
        } else {
          p->pos.y = n;
        }
      }
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sSnakecordHitboxDefs[sSnakecordFrameHitboxes[(p->motion).cmdIdx]]);
      break;
    }
  }
}

// 落ちて床に着いたら Mode4 に移る
static void Snakecord_Mode5(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y);
      if (n < 0) {
        p->pos.y += n;
        p->mode[1] = 4, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 2 つのアニメをそれぞれ一周させたら Mode7 に移る
static void Snakecord_Mode6(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->motion).state == ANIM_NEXT_GOTO) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 6));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if ((p->motion).state == ANIM_NEXT_GOTO) p->mode[1] = 7, p->mode[2] = 0;
      break;
    }
  }
}

// 向いている方へ跳び, 上がりきったら Mode8 に移る
static void Snakecord_Mode7(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      // FAKEMATCH(plus-minus-n)
      VELOCITY(p)->x = -PIXEL(2);
      VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(2) * 2 : 0;
      VELOCITY(p)->y = -Sqrt(256) * 64;
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 7));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Snakecord_MoveX((Entity*)p, VELOCITY(p)->x);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      Snakecord_MoveY((Entity*)p, VELOCITY(p)->y);
      UpdateSpriteAnimation(p);
      if ((p->motion).state == ANIM_NEXT_GOTO) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[3] = 0;
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 8));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (++p->work[3] == 8) Hitbox_SetDefs(&p->body, &sSnakecordHitboxDefs[6]);
      Snakecord_MoveX((Entity*)p, VELOCITY(p)->x);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      Snakecord_MoveY((Entity*)p, VELOCITY(p)->y);
      if (VELOCITY(p)->y > 0) p->mode[1] = 8, p->mode[2] = 0;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 横に飛びながら落ち, 床に着いたら着地のアニメを流して Mode4 に戻る
static void Snakecord_Mode8(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sSnakecordHitboxDefs[6]);
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 9));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      Snakecord_MoveX((Entity*)p, VELOCITY(p)->x);
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Snakecord_MoveY((Entity*)p, VELOCITY(p)->y) == 1) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 10));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 4, p->mode[2] = 0;
      break;
    }
  }
}

// 捕まえたゼロに張り付いて電撃を出し, 24 フレームごとにびりびり音を鳴らす
static void Snakecord_Mode9(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      p->renderPrio = 15;
      Hitbox_SetDefs(&p->body, &sSnakecordHitboxDefs[8]);
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 11));
      p->link = CreateSnakecordShock((Entity*)p);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 zx, x;
      u32 flip;
      if (p->work[2] == 0) {
        p->work[2] = 24;
        PlaySound(SE_ELECTRIC_SNAKECORD);
      }
      p->work[2]--;
      zx = pZero2->pos.x;
      p->pos.x = zx + PIXEL(8);
      flip = p->flags & X_FLIP;
      x = zx + PIXEL(7.94);
      if (flip) x = zx - PIXEL(8);
      p->pos.x = x;
      p->pos.y = pZero2->pos.y - PIXEL(8);
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 地形に埋まっている間は上へ押し出されながら這い出し, 出きったら Mode4 に移る
static void Snakecord_Mode11(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[2] = 0;
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 12));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        if (n < -PIXEL(4)) {
          n = -PIXEL(4);
          n = Q8_MUL(n, p->work[2]);
        }
        p->pos.y += n;
        p->work[2] = (p->work[2] + 4) & 63;
      } else {
        p->mode[1] = 4, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, &sSnakecordHitboxDefs[sSnakecordFrameHitboxes[(p->motion).cmdIdx]]);
      break;
    }
  }
}

// 頭が倒れたら判定を消して煙と破片を出し, アイテム, スコア, ディスクの判定をして消える
static void Snakecord_Death0(Snakecord* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  CreateSnakecordDebris(p->pos.x, p->pos.y);
  TryDropItem(3, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 胴の節が倒れたら判定を消して煙を出し, 爆発音を鳴らして消える
static void Snakecord_Death1(Snakecord* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y + PIXEL(8);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// リコイルロッドで突かれたら残りの節を消し, ゼロから離れる向きに吹き飛んで, 地形か何かに当たったら倒れる
static void Snakecord_Mode10(Snakecord* p) {
  switch (p->mode[2]) {
    case 0: {
      s32 len;
      Entity* q = p->owner;
      if (q != NULL) {
        q->flags &= ~DISPLAY;
        q->flags &= ~FLIPABLE;
        EXIT_BODY(q);
        SET_ENEMY_ROUTINE(q, ENTITY_DISAPPEAR);
        q = q->owner;
        q->flags &= ~DISPLAY;
        q->flags &= ~FLIPABLE;
        EXIT_BODY(q);
        SET_ENEMY_ROUTINE(q, ENTITY_DISAPPEAR);
        p->owner = NULL;
      }
      Hitbox_SetDefs(&p->body, &sSnakecordHitboxDefs[13]);
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM040_SNAKECORD, 12));
      UpdateSpriteAnimation(p);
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
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (Collision_GetAttrAtTilesOnly(p->pos.x, p->pos.y) || ((p->body).status & BODY_STATUS_HIT)) Snakecord_Death0(p);
      break;
    }
  }
}
