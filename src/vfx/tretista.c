#include "entity_pool.h"
#include "global.h"
#include "random.h"
#include "sound.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vfx/enemy_debris.h"
#include "vm.h"

// トレテスタ・ケルベリアンの VFX (撃破時の装甲の破片, コンテナが壊れるときの破片など)

// Entity.work[1]
enum {
  TRETISTA_BODY = 0,          // 未使用, 全身の絵 (CM171_TRETISTA anim 39) を親 (owner) のそばへ動かし, 最後に煙を出して消える
  TRETISTA_CONTAINER_DEBRIS,  // コンテナの破片, モーションは呼び出し側が渡す (TretistaProj_Container)
  TRETISTA_ARMOR_DEBRIS,      // 装甲の破片, モーションは呼び出し側が渡す, 本体の撃破時に本体 (Tretista_Death1) と, ヘルバウンサーズで飛び出した肩の犬 (HellBouncer_Update) が出す
  TRETISTA_3,                 // 未使用, 用途不明 (FUN_080bedc0)
};

static void TretistaVFX_Init(EnemyDebris*);
static void TretistaVFX_Update(EnemyDebris*);
static void TretistaVFX_Die(EnemyDebris*);

const VFXRoutine gTretistaVFXRoutine = {
    [ENTITY_INIT] = (void*)TretistaVFX_Init,
    [ENTITY_UPDATE] = (void*)TretistaVFX_Update,
    [ENTITY_DIE] = (void*)TretistaVFX_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x080BEC34
EnemyDebris* Unused_CreateTretistaBody(Entity* e, Coords32* c, u8 kind) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_TRETISTA);
    p->work[0] = kind, p->work[1] = TRETISTA_BODY;
    p->pos.x = c->x, p->pos.y = c->y;
    p->owner = (void*)e;
  }
  return p;
}

// 0x080BEC8C
Entity* CreateTretistaContainerDebris(Coords32* c, u8 kind, MotionID m, u32 n) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_TRETISTA);
    p->work[0] = kind, p->work[1] = TRETISTA_CONTAINER_DEBRIS;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m;
    p->speedIdx = n;
  }
  return (void*)p;
}

// 0x080BECF8
Entity* CreateTretistaArmorDebris(Coords32* c, u8 kind, MotionID m, u32 n) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_TRETISTA);
    p->work[0] = kind, p->work[1] = TRETISTA_ARMOR_DEBRIS;
    p->pos.x = c->x, p->pos.y = c->y;
    p->partMotion = m;
    p->speedIdx = n;
  }
  return (void*)p;
}

// 0x080BED5C
Entity* FUN_080bed5c(Entity* e, Coords32* c, u8 kind, u8 param_4) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_TRETISTA);
    p->work[0] = kind;
    p->unk_7c = param_4;
    p->work[1] = TRETISTA_ARMOR_DEBRIS;
    p->pos.x = c->x;
    p->pos.y = c->y;
    p->owner = (void*)e;
  }
  return (void*)p;
}

Entity* FUN_080bedc0(Entity* e, Coords32* c, u8 kind, u8 xflip) {
  EnemyDebris* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_TRETISTA);
    p->work[0] = kind;
    p->unk_7c = xflip;
    p->work[1] = TRETISTA_3;
    p->pos.x = c->x;
    p->pos.y = c->y;
    p->owner = (void*)e;
  }
  return (void*)p;
}

static const EnemyDebrisFunc sTretistaVFXModes[4];
static const Coords32* const sTretistaDebrisSpeeds[5];

static void TretistaVFX_Init(EnemyDebris* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteTableChara(p);
  if (p->work[0] == 0) {
    SET_FACING(p, FALSE);
    VELOCITY(p)->x = PIXEL(1) / 2;
  } else {
    SET_FACING(p, TRUE);
    VELOCITY(p)->x = -PIXEL(1) / 2;
  }
  VELOCITY(p)->y = 0;

  if (p->work[1] == TRETISTA_BODY) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[1] == TRETISTA_CONTAINER_DEBRIS) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[1] == TRETISTA_ARMOR_DEBRIS) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 2, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[1] == TRETISTA_3) {
    p->work[2] = 0xFF;
    SET_VFX_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 3, p->mode[2] = 0, p->mode[3] = 0;
  }
  TretistaVFX_Update(p);
}

static void TretistaVFX_Update(EnemyDebris* p) { (sTretistaVFXModes[(p->mode)[1]])(p); }

static void TretistaVFX_Die(EnemyDebris* p) {
  p->flags &= ~DISPLAY;
  SET_VFX_ROUTINE(p, ENTITY_EXIT);
}

// モーションと n で決まる向きへ飛び, 少し経つと点滅し始め, 床に着くか時間切れで煙になって消える
static void TretistaVFX_UpdateContainerDebris(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0 || ((attr = Collision_GetAttrAt(p->pos.x, p->pos.y)) != 0 && !(attr & TATTR_SOFT_PLATFORM) && VELOCITY(p)->y > 0)) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sTretistaDebrisSpeeds[p->partMotion % 5];
      s32 dx;
      VELOCITY(p)->y = speeds[p->speedIdx].y - (RANDOM(gRng) & 0xFF);
      dx = speeds[p->speedIdx].x - PIXEL(1.5);
      VELOCITY(p)->x = dx + (RANDOM(gRng) & 0x1FF);
      SetSpriteAnimation(p, p->partMotion);
      p->work[2] = 90;
      p->work[3] = 0;
      UNK_COORD(p)->x = (RANDOM(gRng) & 7) + 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      if (p->work[3] > UNK_COORD(p)->x) {
        if (p->work[3] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 全身の絵を親の横へ寄せていき, 表示は親に合わせ, スクリプトの合図が来たら煙を出して消える
static void TretistaVFX_UpdateBody(EnemyDebris* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM171_TRETISTA, 39));
      p->work[2] = 30;
      if (VELOCITY(p)->x > 0) {
        UNK_COORD(p)->x = ((Entity*)p->owner)->pos.x + PIXEL(12);
      } else {
        UNK_COORD(p)->x = ((Entity*)p->owner)->pos.x - PIXEL(12);
      }
      VELOCITY(p)->y = 0x80;
      UNK_COORD(p)->y = ((Entity*)p->owner)->pos.y + PIXEL(6);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x += Q8_MUL_FLOOR(UNK_COORD(p)->x - p->pos.x, Q8(0.063));
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.063));
      UpdateSpriteAnimation(p);
      if (((Entity*)p->owner)->flags & DISPLAY) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      break;
    }
    case 2: {
      if ((((Entity*)p->owner)->actor)->signals & (1 << 7)) {
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &p->pos);
        PlaySound(SE_ENEMY_EXPLODE);
        SET_VFX_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

// 動きは TretistaVFX_UpdateContainerDebris と同じで, 初速のばらつきを変えて 3/4 に落とした装甲の破片
static void TretistaVFX_UpdateArmorDebris(EnemyDebris* p) {
  TileAttr attr;
  if (--p->work[2] == 0 || ((attr = Collision_GetAttrAt(p->pos.x, p->pos.y)) != 0 && !(attr & TATTR_SOFT_PLATFORM) && VELOCITY(p)->y > 0)) {
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      const Coords32* speeds = sTretistaDebrisSpeeds[p->partMotion % 5];
      s32 dx;
      VELOCITY(p)->y = speeds[p->speedIdx].y - RANDOM(gRng) % 192;
      // FAKEMATCH(plus-minus-n)
      dx = speeds[p->speedIdx].x - PIXEL(0.5);
      dx += RANDOM(gRng) & 0xFF;
      VELOCITY(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, Q8(0.75));
      VELOCITY(p)->x = Q8_MUL_FLOOR(dx, Q8(0.75));
      SetSpriteAnimation(p, p->partMotion);
      p->work[2] = 90;
      p->work[3] = 0;
      UNK_COORD(p)->x = (RANDOM(gRng) & 7) + 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[3]++;
      if (p->work[3] > UNK_COORD(p)->x) {
        if (p->work[3] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      VELOCITY(p)->y += 32;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

// 向きだけ決めて 30 フレーム待ってから消える, 用途は不明
static void TretistaVFX_Mode3(EnemyDebris* p) {
  switch (p->mode[2]) {
    case 0: {
      SET_FACING(p, p->unk_7c & 1);
      p->work[3] = 3;
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->work[2] == 0 || --p->work[2] == 0) {
        p->work[2] = 10;
        if (p->work[3] == 0 || --p->work[3] == 0) {
          SET_VFX_ROUTINE(p, ENTITY_DIE);
        }
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static const EnemyDebrisFunc sTretistaVFXModes[4] = {
    TretistaVFX_UpdateContainerDebris,
    TretistaVFX_UpdateBody,
    TretistaVFX_UpdateArmorDebris,
    TretistaVFX_Mode3,
};

// 破片の初速, モーションごとに 4 通りあり, Create 側の n で選ぶ
// clang-format off
static const Coords32 sTretistaDebrisSpeedRows[5][4] = {
    {{PIXEL(1.125), -PIXEL(4)}, {-PIXEL(0.6875), -PIXEL(3.375)}, {-PIXEL(0.6875), -PIXEL(4)}, {PIXEL(1.125), -PIXEL(2.375)}},
    {{-PIXEL(0.6875), -PIXEL(2.375)}, {-PIXEL(0.6875), -PIXEL(4)}, {PIXEL(1.125), -PIXEL(2.375)}, {PIXEL(1.125), -PIXEL(4)}},
    {{-PIXEL(0.6875), -PIXEL(4)}, {PIXEL(1.125), -PIXEL(3.375)}, {PIXEL(1.125), -PIXEL(4)}, {-PIXEL(0.6875), -PIXEL(3.375)}},
    {{PIXEL(1.375), -PIXEL(2.375)}, {-PIXEL(0.75), -PIXEL(4)}, {PIXEL(1.375), -PIXEL(4)}, {-PIXEL(0.75), -PIXEL(2.375)}},
    {{-PIXEL(0.875), -PIXEL(4)}, {PIXEL(1.5), -PIXEL(3.375)}, {-PIXEL(0.875), -PIXEL(3.375)}, {PIXEL(1.5), -PIXEL(4)}},
};
// clang-format on

static const Coords32* const sTretistaDebrisSpeeds[5] = {
    sTretistaDebrisSpeedRows[0],
    sTretistaDebrisSpeedRows[1],
    sTretistaDebrisSpeedRows[2],
    sTretistaDebrisSpeedRows[3],
    sTretistaDebrisSpeedRows[4],
};
