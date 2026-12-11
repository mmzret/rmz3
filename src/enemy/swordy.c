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

typedef struct Swordy {
  HITBOX_ENTITY_HDR;    // 0x00
  u8 unk_b4[4];         // 0xB4
  u8 unk_b8;            // 0xB8
  u8 unk_b9;            // 0xB9
  u8 frozenMode;        // 0xBA, 凍ったときの mode[1]
  u8 unk_bb;            // 0xBB
  Entity* elfx;         // 0xBC, 属性攻撃を受けたときのエフェクト
  bool8 deleteAsVirus;  // 0xC0
  u8 unk_c1[3];         // 0xC1
} Swordy;
static_assert(sizeof(Swordy) == sizeof(Enemy));

VFX* CreateVirusDeletion(Coords32*, bool8);

typedef bool32 (*SwordyBoolFunc)(Swordy*);
typedef void (*SwordyFunc)(Swordy*);

static void Swordy_Init(Swordy*);
static void Swordy_Update(Swordy*);
static void Swordy_Die(Swordy*);
static bool32 Swordy_ApplyElementHit(Swordy*);

const EnemyRoutine gSwordyRoutine = {
    [ENTITY_INIT] = (void*)Swordy_Init,
    [ENTITY_UPDATE] = (void*)Swordy_Update,
    [ENTITY_DIE] = (void*)Swordy_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Swordy* CreateSwordy(Coords32* c, u8 n) {
  Swordy* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_SWORDY);
    p->pos = *c;
    p->work[0] = n;
  }
  return p;
}

static bool32 nop_0807c230(Swordy*);
static bool32 nop_0807c47c(Swordy*);
static bool32 nop_0807c4ac(Swordy*);
static bool32 nop_0807c4b4(Swordy*);

static const SwordyBoolFunc sSwordyUpdates1[4] = {
    nop_0807c230,
    nop_0807c47c,
    nop_0807c4ac,
    nop_0807c4b4,
};

static void Swordy_Mode0(Swordy*);
static void Swordy_Mode1(Swordy*);
static void Swordy_Mode2(Swordy*);
static void Swordy_Mode3(Swordy*);

static const SwordyFunc sSwordyUpdates2[4] = {
    Swordy_Mode0,
    Swordy_Mode1,
    Swordy_Mode2,
    Swordy_Mode3,
};

static const HitboxDef sSwordyHitboxDefs[5] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(13), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(13), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), -PIXEL(13), PIXEL(20), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(24), -PIXEL(14), PIXEL(28), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 3,
     remaining : 0,
     range : {PIXEL(0), -PIXEL(13), PIXEL(20), PIXEL(20)},
     },
};  // 0x08367A58

static const Coords32 sSwordyElementCoord = {PIXEL(0), -PIXEL(12)};  // 0x08367AD0

// 当たり判定と状態を初期化して, 凍っていればその姿にしてから最初の更新をする
static void Swordy_Init(Swordy* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SET_FACING(p, FALSE);
  INIT_BODY(p, sSwordyHitboxDefs, 4, NULL);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  p->elfx = NULL;
  p->unk_b8 = 0;
  p->deleteAsVirus = TRUE;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  if (IsFrozen(p)) {
    SetSpriteAnimation(p, MOTION(OM063_SWORDY, 0));
    UpdateSpriteAnimation(p);
  }
  Swordy_Update(p);
}

// 倒されていれば Die へ, そうでなければ属性攻撃を受けてから今のモードの処理をする, 凍っている間は止まる
static void Swordy_Update(Swordy* p) {
  if ((p->body).status & BODY_STATUS_DEAD) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Swordy_Die(p);
    return;
  }
  (sSwordyUpdates1[p->mode[1]])(p);
  Swordy_ApplyElementHit(p);
  if (IsFrozen(p)) {
    if (p->elfx == NULL) {
      p->frozenMode = p->mode[1];
      p->mode[1] = 0, p->mode[2] = 0;
      if (Element_IsEffectDone(p->elfx)) p->elfx = NULL;
    }
    return;
  }
  (sSwordyUpdates2[p->mode[1]])(p);
}

// 倒されたとき, ウイルスとして消えるか爆発して, スコアとディスクの判定をして消える
static void Swordy_Die(Swordy* p) {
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
      SetSpriteAnimation(p, MOTION(OM063_SWORDY, 2));
      EXIT_BODY(p);
      VELOCITY(p)->x = VELOCITY(p)->y = 0;
      if (p->deleteAsVirus) {
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(12);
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

static bool32 nop_0807c230(Swordy* p) { return TRUE; }

// ゼロの高さまで上下に寄ってからゼロの方を向いて 60 フレーム構え, 横に突進し, 480 ピクセル進んだら上に抜けていく
static void Swordy_Mode0(Swordy* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM063_SWORDY, 0));
      Hitbox_SetDefs(&p->body, sSwordyHitboxDefs);
      if (pZero2->pos.y - PIXEL(8) > p->pos.y) {
        p->work[3] = FALSE;
      } else {
        p->work[3] = TRUE;
      }
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!p->work[3]) {
        p->pos.y += PIXEL(1.5);
        if (pZero2->pos.y - PIXEL(8) < p->pos.y) {
          p->pos.y = pZero2->pos.y - PIXEL(8);
          p->mode[2]++;
        }
      } else {
        p->pos.y -= PIXEL(1.5);
        if (pZero2->pos.y - PIXEL(8) > p->pos.y) {
          p->pos.y = pZero2->pos.y - PIXEL(8);
          p->mode[2]++;
        }
      }
      if (pZero2->pos.x > p->pos.x) {
        if (!(p->flags & X_FLIP)) SET_FACING(p, !(p->flags & X_FLIP));
      } else {
        if (p->flags & X_FLIP) SET_FACING(p, !(p->flags & X_FLIP));
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      if (pZero2->pos.x > p->pos.x) {
        if (!(p->flags & X_FLIP)) SET_FACING(p, !(p->flags & X_FLIP));
        VELOCITY(p)->x = PIXEL(1.5);
      } else {
        if (p->flags & X_FLIP) SET_FACING(p, !(p->flags & X_FLIP));
        VELOCITY(p)->x = -PIXEL(1.5);
      }
      UNK_COORD(p)->x = 0;
      VELOCITY(p)->y = 0;
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      SetSpriteAnimation(p, MOTION(OM063_SWORDY, 1));
      PlaySound(MUS_DUMMY);
      Hitbox_SetDefs(&p->body, &sSwordyHitboxDefs[2]);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->pos.x += VELOCITY(p)->x;
      UNK_COORD(p)->x += VELOCITY(p)->x;
      if (abs(UNK_COORD(p)->x) > PIXEL(480)) {
        VELOCITY(p)->y += PIXEL(0.5);
        p->pos.y -= VELOCITY(p)->y;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static bool32 nop_0807c47c(Swordy* p) { return TRUE; }

// 電撃でしびれている間, エフェクトが消えたらモード 0 に戻る
static void Swordy_Mode1(Swordy* p) {
  if (p->mode[2] == 0) p->mode[2] = 1;
  if (Element_IsEffectDone(p->elfx)) {
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

static bool32 nop_0807c4ac(Swordy* p) { return TRUE; }

static void Swordy_Mode2(Swordy* p) {}

static bool32 nop_0807c4b4(Swordy* p) { return TRUE; }

// 凍っている間は床まで落ちて止まり, エフェクトが消えたらモード 0 に戻る
static void Swordy_Mode3(Swordy* p) {
  switch (p->mode[2]) {
    case 0: {
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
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
    p->elfx = NULL;
    p->mode[1] = 0, p->mode[2] = 0;
  }
}

static bool32 Swordy_ApplyElementHit(Swordy* p) {
  if (p->elfx == NULL && ((p->body).status & BODY_STATUS_WHITE)) {
    p->elfx = Element_ApplyEffect(0, (void*)p, &sSwordyElementCoord);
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
