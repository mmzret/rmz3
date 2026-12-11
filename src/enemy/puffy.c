#include "element.h"
#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

typedef struct Puffy {
  HITBOX_ENTITY_HDR;    // 0x00
  s32 baseY;            // 0xB4, 上下に揺れる中心の高さ
  u8 unk_b8;            // 0xB8
  u8 unk_b9;            // 0xB9
  u8 frozenMode;        // 0xBA, 凍ったときの mode[1]
  u8 unk_bb;            // 0xBB
  Entity* elfx;         // 0xBC, 属性攻撃を受けたときのエフェクト
  bool8 deleteAsVirus;  // 0xC0, 倒されたときにウイルスとして消える演出をするか (敵の一掃で倒されたときは FALSE になり, 普通に爆発する)
  u8 unk_c1[3];         // 0xC1
} Puffy;
static_assert(sizeof(Puffy) == sizeof(Enemy));

Projectile* CreatePuffyBubble(Entity*, Coords32*, Coords32*, bool8);
VFX* CreateVirusDeletion(Coords32*, bool8);

typedef bool32 (*PuffyBoolFunc)(Puffy*);
typedef void (*PuffyFunc)(Puffy*);

static void Puffy_Init(Puffy*);
static void Puffy_Update(Puffy*);
static void Puffy_Die(Puffy*);
static bool32 Puffy_ApplyElementHit(Puffy*);
static u32 Puffy_DragInSea(Puffy*);
static void Puffy_OnHit(HitboxBody*, Coords32*, Coords32*);

const EnemyRoutine gPuffyRoutine = {
    [ENTITY_INIT] = (void*)Puffy_Init,
    [ENTITY_UPDATE] = (void*)Puffy_Update,
    [ENTITY_DIE] = (void*)Puffy_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Puffy* CreatePuffy(Coords32* c, u8 kind) {
  Puffy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_PUFFY);
    p->pos = *c;
    p->work[0] = kind;
  }
  return p;
}

static const HitboxDef sPuffyHitboxDefs[];

static bool32 nop_0807c968(Puffy*);
static bool32 nop_0807ca98(Puffy*);
static bool32 nop_0807cac8(Puffy*);
static bool32 nop_0807cad0(Puffy*);

static const PuffyBoolFunc sPuffyUpdates1[4] = {
    nop_0807c968,
    nop_0807ca98,
    nop_0807cac8,
    nop_0807cad0,
};

static void Puffy_Mode0(Puffy*);
static void Puffy_Mode1(Puffy*);
static void Puffy_Mode2(Puffy*);
static void Puffy_Mode3(Puffy*);

static const PuffyFunc sPuffyUpdates2[4] = {
    Puffy_Mode0,
    Puffy_Mode1,
    Puffy_Mode2,
    Puffy_Mode3,
};

static const HitboxDef sPuffyHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(6), PIXEL(28), PIXEL(28)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(6), PIXEL(28), PIXEL(28)},
     },
};  // 0x08367B0C

static const Coords32 sPuffyElementCoord = {PIXEL(0), PIXEL(0)};  // 0x08367B3C

static void Puffy_Init(Puffy* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING(p, FALSE);
  INIT_BODY(p, sPuffyHitboxDefs, 6, Puffy_OnHit);
  if (gWorld.sea > p->pos.y) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->baseY = UNK_COORD(p)->y = p->pos.y;
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->elfx = NULL;
  p->unk_b8 = 0;
  p->deleteAsVirus = TRUE;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM065_PUFFY, 0));
    UpdateSpriteAnimation(p);
  }
  Puffy_Update(p);
}

static void Puffy_Update(Puffy* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Puffy_Die(p);
    return;
  }
  (sPuffyUpdates1[p->mode[1]])(p);
  Puffy_ApplyElementHit(p);
  if (IsFrozen(p)) {
    p->frozenMode = p->mode[1];
    return;
  }
  (sPuffyUpdates2[p->mode[1]])(p);
}

// 倒されたとき, ウイルスとして消える演出 (点滅して白くなる) をしてから消える, 一掃で倒されたときはその場で爆発する
static void Puffy_Die(Puffy* p) {
  if (gStageRun.vm.actors[1].entity != NULL) {
    TryDropItem(5, &p->pos);
    PlaySound(MUS_DUMMY);
    if (gScore.enemyCount < 9999) gScore.enemyCount++;
    DropEnemyDisk(p, &p->pos);
    p->flags &= ~DISPLAY;
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      Coords32 c;
      SetSpriteAnimation(p, MOTION(OM065_PUFFY, 1));
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      if (p->deleteAsVirus) {
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(6);
        CreateVirusDeletion(&c, (p->flags >> 4) & 1);
        TryDropItem(5, &p->pos);
        p->work[2] = 10;
        p->mode[2]++;
      } else {
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(6);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        TryDropItem(5, &p->pos);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        return;
      }
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      PaintEntityWhite((Entity*)p);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[2] & 2) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      if (p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        p->work[2] = 60;
        p->mode[2]++;
      }
      break;
    }
    case 4: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        PlaySound(MUS_DUMMY);
        if (gScore.enemyCount < 9999) gScore.enemyCount++;
        DropEnemyDisk(p, &p->pos);
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
      }
      break;
    }
  }
}

static bool32 nop_0807c968(Puffy* p) { return TRUE; }

// 基準の高さを中心に上下に揺れながらゼロの方を向き, 196 フレームごとに泡を吐く
static void Puffy_Mode0(Puffy* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM065_PUFFY, 0));
      p->work[2] = 196;
      VELOCITY(p)->x = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UNK_COORD(p)->y += Q8_MUL_FLOOR(p->baseY - UNK_COORD(p)->y, Q8(0.063));
      VELOCITY(p)->x++;
      p->pos.y = UNK_COORD(p)->y + SIN(VELOCITY(p)->x) * 24;
      Puffy_DragInSea(p);
      if (pZero2->pos.x > p->pos.x) {
        if (!(p->flags & X_FLIP)) SET_FACING(p, !(p->flags & X_FLIP));
      } else {
        if (p->flags & X_FLIP) SET_FACING(p, !(p->flags & X_FLIP));
      }
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) {
        Coords32 c;
        if (!(p->flags & X_FLIP)) {
          c.x = p->pos.x - PIXEL(22);
        } else {
          c.x = p->pos.x + PIXEL(22);
        }
        c.y = p->pos.y - PIXEL(4);
        CreatePuffyBubble((Entity*)p, &c, &c, (p->flags >> 4) & 1);
        PlaySound(MUS_DUMMY);
        p->work[2] = 196;
      }
      break;
    }
  }
}

static bool32 nop_0807ca98(Puffy* p) { return TRUE; }

// 電撃でしびれている間, エフェクトが消えたらモード 0 に戻る
static void Puffy_Mode1(Puffy* p) {
  if (p->mode[2] == 0) p->mode[2] = 1;
  if (Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

static bool32 nop_0807cac8(Puffy* p) { return TRUE; }

static void Puffy_Mode2(Puffy* p) {}

static bool32 nop_0807cad0(Puffy* p) { return TRUE; }

// 凍っている間は床まで落ちて止まり, エフェクトが消えたらその高さを新しい基準にしてモード 0 に戻る
static void Puffy_Mode3(Puffy* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += 16;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (Collision_GetAttrAt(p->pos.x, p->pos.y + VELOCITY(p)->y + PIXEL(16))) {
        VELOCITY(p)->y = 0;
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(16);
      } else {
        p->pos.y += VELOCITY(p)->y;
      }
      break;
    }
  }
  if (Element_IsEffectDone(p->elfx)) {
    UNK_COORD(p)->y = p->pos.y;
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

static bool32 Puffy_ApplyElementHit(Puffy* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sPuffyElementCoord);
    if (p->elfx != NULL) {
      if ((p->body).hitElement == ELEMENT_THUNDER) {
        p->mode[1] = 1, p->mode[2] = 0;
      } else if ((p->body).hitElement == ELEMENT_ICE) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
    }
  }
  return TRUE;
}

static void Puffy_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {
  Puffy* p = (Puffy*)body->owner;
  if (((p->body).status & BODY_STATUS_DEAD) && (gHitboxManager.sweep & (1 << FACTION_ENEMY))) p->deleteAsVirus = FALSE;
}

// 海面より上に出ないようにする
static u32 Puffy_DragInSea(Puffy* p) {
  s32 sea = gWorld.sea;
  if (sea > p->pos.y) p->pos.y = sea;
}
