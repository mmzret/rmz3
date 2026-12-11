#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Volcaire {
  HITBOX_ENTITY_HDR;
  Entity* elfx;   // 0xB4, 属性攻撃を受けたときのエフェクト
  u8 childCount;  // 0xB8, 生きている子 (work[0] == 2) の数
  bool8 inLava;   // 0xB9, 溶岩 (TATTR_SPIKE) に落ちた, 立つと床に乗らず沈んでいく
  u8 unk_ba[2];   // 0xBA
  u8 unk_bc[8];   // 0xBC
} Volcaire;
static_assert(sizeof(Volcaire) == sizeof(Enemy));

typedef void (*VolcaireFunc)(Volcaire*);

void FUN_080b84f4(Entity* e, Coords32* c, Coords32* dc, s32 y, MotionID* motions, u8 frame);

void Volcaire_Init(Volcaire* p);
void Volcaire_Update(Volcaire* p);
void Volcaire_Die(Volcaire* p);

const EnemyRoutine gVolcaireRoutine = {
    [ENTITY_INIT] = (void*)Volcaire_Init,
    [ENTITY_UPDATE] = (void*)Volcaire_Update,
    [ENTITY_DIE] = (void*)Volcaire_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// x を動かして壁から押し戻す, 左の壁に当たったら 1, 右の壁に当たったら 2 を返す
s32 Volcaire_MoveX(Volcaire* p, s32 x) {
  s32 dx;

  if (x != 0) {
    p->pos.x += x;
    if (x < 0) {
      dx = Collision_PushOutRight(p->pos.x - PIXEL(2), p->pos.y - PIXEL(8));
      if (dx > 0) {
        p->pos.x += dx;
        return 1;
      }
    } else {
      dx = Collision_PushOutLeft(p->pos.x + PIXEL(2), p->pos.y - PIXEL(8));
      if (dx < 0) {
        p->pos.x += dx;
        return 2;
      }
    }
  }

  return 0;
}

// 溶岩の中の出し手から跳ね上がる溶岩の玉 (work[0] == 1) を作る
void CreateVolcaireMagma(Entity* e) {
  Volcaire* p = AllocEntityFirst(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_VOLCAIRE);
    p->work[0] = 1;
    p->pos.x = e->pos.x, p->pos.y = e->pos.y;
    p->owner = e;
  }
}

// 溶岩の玉が割れて出てくる Volcaire (work[0] == 2) を作る, n で左右どちらへ飛ぶかが決まる
void CreateVolcaireHalf(Volcaire* e, s32 x, s32 y, u8 n) {
  Volcaire* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_VOLCAIRE);
    p->work[0] = 2;
    p->pos.x = x, p->pos.y = y;
    if (n == 0) {
      p->pos.x = x - PIXEL(2);
      p->pos.y = y + PIXEL(8);
    } else {
      p->pos.x = x + PIXEL(2);
      p->pos.y = y + PIXEL(7);
    }
    p->work[2] = n;
    if (e != NULL) e->childCount++;
    p->owner = (void*)e;
  }
}

static void Volcaire_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) { return; }

// 倒されたら, 子なら親の数を減らし, 倒され方に応じた Die に移る
static bool8 Volcaire_TryKill(Volcaire* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    if (p->work[0] == 1) {
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      if ((p->body).status & BODY_STATUS_SLASHED) {
        p->mode[1] = 1;
      } else if ((p->body).status & BODY_STATUS_RECOILED) {
        p->mode[1] = 2;
      } else {
        p->mode[1] = 0;
      }
    } else {
      Volcaire* parent = (Volcaire*)p->owner;
      if (parent != NULL) parent->childCount--;
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      if ((p->body).status & BODY_STATUS_RECOILED) {
        p->mode[1] = 2;
      } else {
        p->mode[1] = 0;
      }
    }
    Volcaire_Die(p);
    return TRUE;
  }
  return FALSE;
}

void Volcaire_WaitElement(Volcaire* p);
void nop_08077608(Volcaire* p);
void Volcaire_CheckRecoil(Volcaire* p);

static const VolcaireFunc sVolcaireUpdates1[8] = {
    Volcaire_WaitElement,
    nop_08077608,
    Volcaire_CheckRecoil,
    Volcaire_CheckRecoil,
    Volcaire_CheckRecoil,
    Volcaire_CheckRecoil,
    Volcaire_CheckRecoil,
    nop_08077608,
};

void Volcaire_Mode0(Volcaire* p);
void Volcaire_Mode1(Volcaire* p);
void Volcaire_Mode2(Volcaire* p);
void Volcaire_Mode3(Volcaire* p);
void Volcaire_Mode4(Volcaire* p);
void Volcaire_Mode5(Volcaire* p);
void Volcaire_Mode6(Volcaire* p);
void Volcaire_Mode7(Volcaire* p);

static const VolcaireFunc sVolcaireUpdates2[8] = {
    Volcaire_Mode0,
    Volcaire_Mode1,
    Volcaire_Mode2,
    Volcaire_Mode3,
    Volcaire_Mode4,
    Volcaire_Mode5,
    Volcaire_Mode6,
    Volcaire_Mode7,
};

void Volcaire_Death0(Volcaire* p);
void Volcaire_Death1(Volcaire* p);
void Volcaire_Mode7(Volcaire* p);

static const VolcaireFunc sVolcaireDeads[3] = {
    Volcaire_Death0,
    Volcaire_Death1,
    Volcaire_Mode7,
};

static const HitboxDef sVolcaireHitboxDefs[13] = {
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
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(2), -PIXEL(8), PIXEL(11), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     hardness : 8,
     remaining : 0,
     range : {-PIXEL(2), -PIXEL(8), PIXEL(11), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(5), -PIXEL(8), PIXEL(11), PIXEL(18)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(5), -PIXEL(8), PIXEL(11), PIXEL(18)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(5), PIXEL(20), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(5), PIXEL(20), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(11), PIXEL(12), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     hardness : 8,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(5), PIXEL(20), PIXEL(10)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_NEUTRAL,
     damage : 3,
     remaining : 0,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(5), PIXEL(20), PIXEL(10)},
     },
};  // 0x083672B8

static const Coords32 sVolcaireElementCoord = {PIXEL(0), -PIXEL(4)};

static const u8 sVolcaireInitModes[4] = {1, 2, 3, 0};

static const MotionID sVolcaireMotions[4] = {
    MOTION(OM046_VOLCAIRE, 9),
    MOTION(OM046_VOLCAIRE, 10),
    MOTION(OM046_VOLCAIRE, 11),
    MOTION(OM046_VOLCAIRE, 8),
};  // 0x083673FC

// 凍ったら 1 回だけ更新してから止める, 凍っている間にリコイルロッドで突かれたら動きを戻す
bool8 Volcaire_UpdateFrozen(Volcaire* p) {
  if (p->mode[1] != 7 && p->elfx == NULL) {
    switch (p->mode[3]) {
      case 0: {
        if (IsFrozen(p)) {
          (sVolcaireUpdates1[p->mode[1]])(p);
          (sVolcaireUpdates2[p->mode[1]])(p);
          p->mode[3]++;
          UpdateSpriteAnimation(p);
          return TRUE;
        }
        break;
      }
      case 1: {
        if (IsFrozen(p)) {
          if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
            p->mode[3] = 0;
            break;
          }
          return TRUE;
        }
        p->mode[3] = 0;
        break;
      }
    }
  }
  return FALSE;
}

// 属性攻撃を受けたらエフェクトを付けて Mode0 に, リコイルロッドなら Mode7 に移る
void Volcaire_ApplyElementHit(Volcaire* p) {
  if (p->work[0] != 0 && p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    if ((p->body).status & BODY_STATUS_RECOILED) {
      p->mode[1] = 7, p->mode[2] = 0;
    } else {
      p->elfx = Element_ApplyEffect(0, (void*)p, &sVolcaireElementCoord);
      if (p->elfx != NULL) p->mode[1] = 0, p->mode[2] = 0;
    }
  }
}

// work[0] で役を分ける, 0 は溶岩の中に隠れた出し手, 1 と 2 は改造カードで HP を決めて当たり判定を付ける
void Volcaire_Init(Volcaire* p) {
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = sVolcaireInitModes[p->work[0]];
  p->flags |= FLIPABLE;
  switch (p->work[0]) {
    case 0: {
      p->childCount = 0;
      p->flags &= ~DISPLAY;
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) + PIXEL(24);
      break;
    }
    case 1:
    case 2: {
      p->inLava = FALSE;
      p->flags |= DISPLAY;
      EnableSpriteAnimation_Normal(p);
      if (FLAG(gSystemSaveData.flags, MOD_VOLCAIRE) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
        INIT_BODY(p, sVolcaireHitboxDefs, 10, NULL);
      } else {
        INIT_BODY(p, sVolcaireHitboxDefs, 6, NULL);
      }
      HitboxBody_SetOnHit(Volcaire_OnHit, &p->body);
      p->elfx = NULL;
      break;
    }
  }
  Volcaire_Update(p);
}

// キーナイト系のエルフかメットール化で消え, そうでなければ倒されたか, 属性攻撃を受けたか, 凍っているかを見てから mode[1] の処理を呼ぶ
void Volcaire_Update(Volcaire* p) {
  if (FLAG(gRunProgress.progress.flags, ARMOR_ELF_ENABLED)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (p->work[0] != 0) {
    Volcaire* parent = (Volcaire*)p->owner;
    if (parent != NULL && parent->mode[0] > ENTITY_UPDATE) {
      p->owner = NULL;
      parent = NULL;
    }
    if (IS_METTAUR) {
      if (parent != NULL) parent->childCount--;
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
  }
  if (Volcaire_TryKill(p)) return;
  Volcaire_ApplyElementHit(p);
  if (Volcaire_UpdateFrozen(p)) return;
  (sVolcaireUpdates1[p->mode[1]])(p);
  (sVolcaireUpdates2[p->mode[1]])(p);
}

// メットール化が有効なら消え, そうでなければモードに応じた倒れ方を呼ぶ
void Volcaire_Die(Volcaire* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sVolcaireDeads[p->mode[1]])(p);
}

void nop_08077608(Volcaire* _) {}

// リコイルロッドで突かれたら Mode7 に移る
void Volcaire_CheckRecoil(Volcaire* p) {
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// エフェクトが消えたら当たり判定を戻し, 凍っていなければ元のモードに戻る, リコイルロッドで突かれたら Mode7 に移る
void Volcaire_WaitElement(Volcaire* p) {
  if (p->elfx == NULL || Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    if (p->work[0] == 1) {
      Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[1]);
    } else {
      Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[7]);
    }
    if (!IsFrozen(p)) {
      if (p->work[0] == 1) {
        p->mode[1] = 2, p->mode[2] = 2;
      } else {
        p->mode[1] = 3, p->mode[2] = 0;
      }
    }
  }
  if (((p->body).status & (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) == (BODY_STATUS_RECOILED | BODY_STATUS_WHITE)) {
    p->mode[1] = 7, p->mode[2] = 0;
  }
}

// 属性攻撃で固まっている間, 凍っていなければ床まで落ちる, 溶岩に落ちたら沈んでいき, 画面から離れたら消える
void Volcaire_Mode0(Volcaire* p) {
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 1) {
        Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[2]);
        SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 0));
      } else {
        Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[8]);
        GotoSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 5), 4, 1);
      }
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!IsFrozen(p)) {
        s32 n;
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
        p->pos.y += VELOCITY(p)->y;
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0) {
          TileAttr attr = GetTileAttr(p->pos.x, p->pos.y);
          if (!(attr & TATTR_SPIKE) && !p->inLava) {
            p->pos.y += n;
          } else {
            if (Camera_GetDistance(CAM, &p->pos) > PIXEL(64)) {
              if (p->work[0] == 2 && p->owner != NULL) ((Volcaire*)p->owner)->childCount--;
              p->flags &= ~DISPLAY;
              p->flags &= ~FLIPABLE;
              EXIT_BODY(p);
              SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
            }
            p->inLava = TRUE;
          }
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 最初は 40 フレーム, そのあとは 192 フレームごとに, 子が 3 匹以下なら Volcaire を出す
void Volcaire_Mode1(Volcaire* p) {
  switch (p->mode[2]) {
    case 0: {
      p->work[3] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[3] != 0) {
        p->work[2] = 192;
      } else {
        p->work[3] = 1;
        p->work[2] = 40;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 2: {
      if (--p->work[2] == 0) {
        if (p->childCount <= 3) CreateVolcaireMagma((Entity*)p);
        p->mode[2] = 1;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 溶岩の玉が跳ね上がって落ち始めたら割れて, 2 匹の Volcaire になって消える
void Volcaire_Mode2(Volcaire* p) {
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[1]);
      VELOCITY(p)->y = -PIXEL(8);
      SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 0));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        CreateVolcaireHalf((Volcaire*)p->owner, p->pos.x, p->pos.y, 0);
        CreateVolcaireHalf((Volcaire*)p->owner, p->pos.x, p->pos.y, 1);
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

// 割れて出てきた Volcaire が work[2] の向きへ飛び出し, 床に着いたら Mode4 に移る, 溶岩に落ちたら沈んでいき, 画面から離れたら消える
void Volcaire_Mode3(Volcaire* p) {
  Volcaire* parent = (Volcaire*)p->owner;
  s32 n;
  switch (p->mode[2]) {
    case 0: {
      if (p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 2));
        Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[3]);
      } else {
        SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 3));
        Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[5]);
      }
      p->work[3] = 8;
      // IDIOM(plus-minus-n)
      VELOCITY(p)->x = p->work[2] * PIXEL(128) - PIXEL(64);
      VELOCITY(p)->x /= 32;
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (--p->work[3] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      p->work[3] = 8;
      Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[7]);
      SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 4));
      SET_FACING(p, p->work[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[3] == 0) p->mode[2]++;
      UpdateSpriteAnimation(p);
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 5));
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      break;
    }
    case 5: {
      break;
    }
  }
  VELOCITY(p)->y += PIXEL(0.25);
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  p->pos.y += VELOCITY(p)->y;
  n = Collision_PushOutUp(p->pos.x, p->pos.y);
  if (n < 0) {
    TileAttr attr = GetTileAttr(p->pos.x, p->pos.y);
    if (!(attr & TATTR_SPIKE) && !p->inLava) {
      p->pos.y += n;
      p->mode[1] = 4, p->mode[2] = 0;
    } else {
      p->inLava = TRUE;
    }
  }
  if (!p->inLava) Volcaire_MoveX(p, VELOCITY(p)->x);
  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
    if (parent != NULL) parent->childCount--;
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// 着地のアニメを流してから Mode5 で歩き出す
void Volcaire_Mode4(Volcaire* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[1] = 5, p->mode[2] = 0;
      break;
    }
  }
}

// 床の上を向いている方へ歩き, 壁で振り返る, 床がなくなったら Mode6 で落ち, 画面から離れたら消える
void Volcaire_Mode5(Volcaire* p) {
  Volcaire* parent = (Volcaire*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[9]);
      SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 6));
      {
        // FAKEMATCH(plus-minus-n)
        VELOCITY(p)->x = -PIXEL(1.5);
        VELOCITY(p)->x += (p->flags & X_FLIP) ? PIXEL(1.5) * 2 : 0;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 floorY;
      p->pos.x += VELOCITY(p)->x;
      floorY = Collision_FindFloorY(p->pos.x, p->pos.y);
      if (floorY - p->pos.y > PIXEL(8)) {
        p->mode[1] = 6, p->mode[2] = 0;
      } else {
        p->pos.y = floorY;
        if (!(p->flags & X_FLIP)) {
          if (Collision_PushOutRight(p->pos.x - PIXEL(10), floorY - PIXEL(8)) > 0) {
            VELOCITY(p)->x = -VELOCITY(p)->x;
            SET_FACING(p, !(p->flags & X_FLIP));
          }
        } else {
          if (Collision_PushOutLeft(p->pos.x + PIXEL(10), floorY - PIXEL(8)) < 0) {
            VELOCITY(p)->x = -VELOCITY(p)->x;
            SET_FACING(p, !(p->flags & X_FLIP));
          }
        }
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
        if (parent != NULL) parent->childCount--;
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 向いている方へ流されながら落ち, 床に着いたら Mode5 に移る, 溶岩に落ちたら沈んでいき, 画面から離れたら消える
void Volcaire_Mode6(Volcaire* p) {
  Volcaire* parent = (Volcaire*)p->owner;
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      s32 n;
      if (!p->inLava) {
        p->pos.x += VELOCITY(p)->x;
        if (!(p->flags & X_FLIP)) {
          n = Collision_PushOutRight(p->pos.x, p->pos.y - PIXEL(8));
          if (n > 0) p->pos.x += n;
        } else {
          n = Collision_PushOutLeft(p->pos.x, p->pos.y - PIXEL(8));
          if (n < 0) p->pos.x += n;
        }
      }
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      n = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (n < 0) {
        TileAttr attr = GetTileAttr(p->pos.x, p->pos.y);
        if (!(attr & TATTR_SPIKE) && !p->inLava) {
          p->pos.y += n;
          p->mode[1] = 5, p->mode[2] = 1;
        } else {
          p->inLava = TRUE;
        }
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(96)) {
        if (parent != NULL) parent->childCount--;
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// リコイルロッドで突かれて, ゼロと反対の向きへ飛ばされ, 床に落ちたら倒れる, 溶岩に落ちたら沈んでいく
void Volcaire_Mode7(Volcaire* p) {
  s32 dx, y, dy, n;
  switch (p->mode[2]) {
    case 0: {
      if (p->work[0] == 1) {
        Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[11]);
        SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 0));
      } else {
        Hitbox_SetDefs(&p->body, &sVolcaireHitboxDefs[12]);
        GotoSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 5), 4, 1);
      }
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
      if (!p->inLava) p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (VELOCITY(p)->y > 0) {
        n = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (n < 0) {
          TileAttr attr = GetTileAttr(p->pos.x, p->pos.y);
          if (!(attr & TATTR_SPIKE) && !p->inLava) {
            p->pos.y += n;
            Volcaire_Death0(p);
            break;
          }
          p->inLava = TRUE;
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 倒されたら煙と破片を出してアイテム, スコア, ディスクの判定をして消える
void Volcaire_Death0(Volcaire* p) {
  Coords32 c;
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  c.x = p->pos.x;
  c.y = p->pos.y - PIXEL(16);
  CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
  PlaySound(SE_ENEMY_EXPLODE);
  FUN_080b7f70((Entity*)p, &c, (MotionID*)sVolcaireMotions, 3);
  TryDropItem(1, &p->pos);
  if (gScore.enemyCount < 9999) gScore.enemyCount++;
  DropEnemyDisk(p, &p->pos);
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 斬られたとき, ゼロと反対へ斬られた姿で破片を飛ばしながら落ち, 地形に当たるか 24 フレームたつと爆発する (Volcaire_Death0)
void Volcaire_Death1(Volcaire* p) {
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      bool8 isRight = (pZero2->pos.x - p->pos.x > 0);
      SET_FACING(p, isRight);
      p->pos.x -= isRight * PIXEL(1);
      SetSpriteAnimation(p, MOTION(OM046_VOLCAIRE, 7));
      EXIT_BODY(p);
      c.x = p->pos.x;
      c.y = p->pos.y;
      CreateScaledBattleVFX(BATTLE_VFX_OIL, &c, Q8(2), isRight);
      c.x = PIXEL(0.5) - isRight * PIXEL(1);
      c.y = PIXEL(0.375);
      VELOCITY(p)->x = c.x / 3;
      VELOCITY(p)->y = 0;
      FUN_080b84f4((Entity*)p, &p->pos, &c, 32, (MotionID*)&sVolcaireMotions[3], 24);
      p->work[2] = 24;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += VELOCITY(p)->x;
      VELOCITY(p)->y += 21;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0 || Collision_GetAttrAt(p->pos.x, p->pos.y)) Volcaire_Death0(p);
      break;
    }
  }
}
