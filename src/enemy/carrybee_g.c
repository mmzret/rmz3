#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "mod.h"
#include "player.h"
#include "progress.h"
#include "random.h"
#include "score.h"
#include "stagerun.h"
#include "system_data.h"
#include "trig.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "world.h"

Entity* CreatePantheonHunter(Coords32* c, u8 r1, u8 r2);
struct Projectile* CreateCarrybeeGMissile(Coords32* c, u8 kind);
Entity* CreateCarrybeeGDebris(Coords32* c, u8 kind, MotionID m, u32 n);

// キャリービー (work[0] == 0) と, それについて回るプロペラ (work[0] == 1, owner が本体)
// 本体は落としたパンテオンハンターを hunter, link, owner の 3 つに持つ
typedef struct CarrybeeG {
  HITBOX_ENTITY_HDR;  // 0x00
  s32 baseY;          // 0xB4, 浮かぶ高さ, unk_coord.y をここへ寄せていく
  s32 unk_b8;         // 0xB8
  Entity* hunter;     // 0xBC, 落としたパンテオンハンター (1 体目)
  u8 hunterWait[3];   // 0xC0, 落としたパンテオンハンターを手前に描くまでの残り (hunter, link, owner の順)
  bool8 counted;      // 0xC3, gWorld.work.desert.carrybeeCount に数えたか
} CarrybeeG;
static_assert(sizeof(CarrybeeG) == sizeof(Enemy));

typedef bool32 (*CarrybeeGBoolFunc)(CarrybeeG*);
typedef void (*CarrybeeGFunc)(CarrybeeG*);

void CarrybeeG_Init(CarrybeeG* p);
void CarrybeeG_Update(CarrybeeG* p);
void CarrybeeG_Die(CarrybeeG* p);
void CarrybeeG_Disappear(CarrybeeG* p);
static void CarrybeeG_OnHit(HitboxBody*, Coords32*, Coords32*);

const EnemyRoutine gCarrybeeGRoutine = {
    [ENTITY_INIT] = (void*)CarrybeeG_Init,
    [ENTITY_UPDATE] = (void*)CarrybeeG_Update,
    [ENTITY_DIE] = (void*)CarrybeeG_Die,
    [ENTITY_DISAPPEAR] = (void*)CarrybeeG_Disappear,
    [ENTITY_EXIT] = (EnemyFunc)DeleteEntity,
};

CarrybeeG* CreateCarrybeeG(Coords32* c) {
  CarrybeeG* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CARRYBEE_G);
    p->pos = *c;
    p->work[0] = 0;
  }
  return p;
}

CarrybeeG* CreateCarrybeeGPropeller(Entity* e, u8 _) {
  CarrybeeG* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_CARRYBEE_G);
    p->work[0] = 1;
    p->owner = e;
  }
  return p;
}

bool32 true_0808af78(CarrybeeG* p);
bool32 true_0808b008(CarrybeeG* p);
bool32 true_0808b108(CarrybeeG* p);
bool32 true_0808b2b0(CarrybeeG* p);
bool32 true_0808b418(CarrybeeG* p);

static const CarrybeeGBoolFunc sCarrybeeGUpdates1[5] = {
    true_0808af78,
    true_0808b008,
    true_0808b108,
    true_0808b2b0,
    true_0808b418,
};

void CarrybeeG_Mode0(CarrybeeG* p);
void CarrybeeG_Mode1(CarrybeeG* p);
void CarrybeeG_Mode2(CarrybeeG* p);
void CarrybeeG_Mode3(CarrybeeG* p);
void CarrybeeG_Mode4(CarrybeeG* p);

static const CarrybeeGFunc sCarrybeeGUpdates2[5] = {
    CarrybeeG_Mode0,
    CarrybeeG_Mode1,
    CarrybeeG_Mode2,
    CarrybeeG_Mode3,
    CarrybeeG_Mode4,
};

static const HitboxDef sCarrybeeGHitboxDefs[9] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), -PIXEL(7), PIXEL(22), PIXEL(19)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 7,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(30), -PIXEL(4), PIXEL(69), PIXEL(39)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 6,
     range : {PIXEL(30), -PIXEL(4), PIXEL(69), PIXEL(39)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 5,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(36), -PIXEL(7), PIXEL(62), PIXEL(22)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 4,
     range : {-PIXEL(36), -PIXEL(7), PIXEL(62), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {-PIXEL(18), PIXEL(10), PIXEL(26), PIXEL(11)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 2,
     range : {-PIXEL(18), PIXEL(10), PIXEL(26), PIXEL(11)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     damage : 3,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(6), PIXEL(23), PIXEL(57), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(6), PIXEL(23), PIXEL(57), PIXEL(16)},
     },
};

// 本体はプロペラを作り, 改造カードに合わせて体力を決めて数に入れる, プロペラは本体に付いた姿で始める
// 保留: 命令数は一致, プロペラ側の mode[1] = 4 の 4 と mode[2], mode[3] の 0 のレジスタ (原典は 4 が r1, 0 が r0) が入れ替わるだけ, 静的インラインで包む / mode[3] = mode[2] = 0 / if と else の入れ替え / 3 文に分ける / 4 をローカルに受けるのは試済
NON_MATCH void CarrybeeG_Init(CarrybeeG* p) {
#ifdef NONMATCHING_C
  EnableSpriteAnimation_Normal(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  HitboxBody_SetOnHit(CarrybeeG_OnHit, &p->body);
  if (p->work[0] == 0) CreateCarrybeeGPropeller((Entity*)p, 0);
  if (p->work[0] == 0) {
    p->counted = TRUE;
    if (FLAG(gSystemSaveData.flags, MOD_CARRYBEE_G) && !FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      INIT_BODY(p, &sCarrybeeGHitboxDefs[1], 64, NULL);
    } else {
      INIT_BODY(p, &sCarrybeeGHitboxDefs[1], 48, NULL);
    }
    p->hunter = NULL;
    p->link = NULL;
    p->owner = NULL;
    p->hunterWait[0] = 0;
    p->hunterWait[1] = 0;
    p->hunterWait[2] = 0;
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
    p->renderPrio = 20;
    if (IsFrozen(p)) {
      SetSpriteAnimation(p, MOTION(OM110_CARRYBEE_G, 0));
      UpdateSpriteAnimation(p);
    }
  } else {
    Hitbox_SetDefs(&p->body, &sCarrybeeGHitboxDefs[0]);
    SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 4, p->mode[2] = 0, p->mode[3] = 0;
    p->renderPrio = 22;
    if (IsFrozen(p)) {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = (p->owner)->uniqueID;
      p->pos = (p->owner)->pos;
      SetSpriteAnimation(p, MOTION(OM110_CARRYBEE_G, 6));
      UpdateSpriteAnimation(p);
    }
  }
  p->work[1] = 0;
  if (p->work[0] == 0) gWorld.work.desert.carrybeeCount++;
  p->baseY = p->pos.y;
  CarrybeeG_Update(p);
#else
  INCFUNC("asm/func/CarrybeeG_Init.inc");
#endif
}

// 本体が倒されたら ENTITY_DIE へ, 凍ったプロペラは本体に付いていき, 本体は落としたパンテオンハンターがいなくなったら枠を空けて, 少しあとに手前に描く
void CarrybeeG_Update(CarrybeeG* p) {
  if (((p->body).status & BODY_STATUS_DEAD) && p->work[0] == 0) {
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    CarrybeeG_Die(p);
    return;
  }
  (sCarrybeeGUpdates1[p->mode[1]])(p);
  if (p->work[0] != 0 && IsFrozen(p)) {
    if ((p->owner)->mode[0] > ENTITY_DIE) {
      EXIT_BODY(p);
      p->flags &= ~DISPLAY;
      SET_ENEMY_ROUTINE(p, ENTITY_DIE);
      p->work[1] = 1;
      return;
    }
    if ((p->owner)->mode[0] > ENTITY_UPDATE) {
      p->pos = (p->owner)->pos;
      if (++p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      EXIT_BODY(p);
      UpdateSpriteAnimation(p);
    }
  }
  if (IsFrozen(p)) return;
  if (p->work[0] == 0) {
    if (p->hunter != NULL) {
      if (p->hunter->mode[0] > ENTITY_UPDATE) p->hunter = NULL;
      if (p->hunterWait[0] == 0 || --p->hunterWait[0] == 0) p->hunter->renderPrio = 24;
    }
    if (p->link != NULL) {
      if (p->link->mode[0] > ENTITY_UPDATE) p->link = NULL;
      if (p->hunterWait[1] == 0 || --p->hunterWait[1] == 0) p->link->renderPrio = 24;
    }
    if (p->owner != NULL) {
      if (p->owner->mode[0] > ENTITY_UPDATE) p->owner = NULL;
      if (p->hunterWait[2] == 0 || --p->hunterWait[2] == 0) p->owner->renderPrio = 24;
    }
  }
  (sCarrybeeGUpdates2[p->mode[1]])(p);
}

// 本体は爆発しながらゆっくり落ちて 120 フレーム点滅し, アイテム, スコア, ディスクの判定をして消える, メットール出現中はすぐ消える
void CarrybeeG_Die(CarrybeeG* p) {
  Coords32 c, c2;
  if (p->work[0] == 0) {
    if (IS_METTAUR) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    switch (p->mode[2]) {
      case 0: {
        SetSpriteAnimation(p, MOTION(OM110_CARRYBEE_G, 9));
        p->mode[2] = 10;
        EXIT_BODY(p);
        VELOCITY(p)->x = VELOCITY(p)->y = 0;
        FALLTHROUGH;
      }
      case 1:
      case 10: {
        UpdateSpriteAnimation(p);
        p->work[2] = 120;
        VELOCITY(p)->y = 0;
        VELOCITY(p)->x = 128;
        gWorld.work.desert.carrybeeCount--;
        p->counted = FALSE;
        p->mode[2]++;
        break;
      }
      case 11: {
        VELOCITY(p)->y += 16;
        if (VELOCITY(p)->y > PIXEL(1.75)) VELOCITY(p)->y = PIXEL(1.75);
        p->pos.y += VELOCITY(p)->y;
        p->pos.x += VELOCITY(p)->x;
        if ((p->work[2] % 6) == 0) {
          u32 n;
          c.x = p->pos.x;
          c.y = p->pos.y;
          // IDIOM(plus-minus-n)
          c.x += JITTER(gRng, PIXEL(40));
          // IDIOM(plus-minus-n)
          c.y += JITTER(gRng, PIXEL(24));
          CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
          PlaySound(SE_ENEMY_EXPLODE);
          n = RANDOM(gRng) & 3;
          c2.x = c.x, c2.y = c.y;
          CreateCarrybeeGDebris(&c2, (p->flags & X_FLIP) != 0, MOTION(OM110_CARRYBEE_G, 7), n);
          CreateCarrybeeGDebris(&c2, (p->flags & X_FLIP) != 0, MOTION(OM110_CARRYBEE_G, 8), n);
          CreateCarrybeeGDebris(&c2, (p->flags & X_FLIP) != 0, MOTION(OM110_CARRYBEE_G, 7), n);
        }
        UpdateSpriteAnimation(p);
        if (p->work[2] & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
        if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
        break;
      }
      case 12: {
        c.x = p->pos.x;
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        if (p->work[1] == 0) {
          TryDropItem(0, &p->pos);
          if (gScore.enemyCount < 9999) gScore.enemyCount++;
          DropEnemyDisk(p, &p->pos);
        }
        p->flags &= ~DISPLAY;
        SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
        break;
      }
    }
    return;
  }
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->flags &= ~DISPLAY;
  SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
}

// 本体は数から外してから消える
void CarrybeeG_Disappear(CarrybeeG* p) {
  if (p->work[0] == 0 && p->counted == TRUE) gWorld.work.desert.carrybeeCount--;
  DeleteEnemy((Entity*)p);
}

bool32 true_0808af78(CarrybeeG* _) { return TRUE; }

// 画面の上から降りてきて, 画面の中心より 64px 上まで来たら mode 1 に移る
void CarrybeeG_Mode0(CarrybeeG* p) {
  p->baseY = CAM->pos.y - PIXEL(64);
  switch (p->mode[2]) {
    case 0: {
      p->unk_b8 = 0;
      UNK_COORD(p)->x = pZero2->pos.x;
      VELOCITY(p)->x = PIXEL(70);
      SetSpriteAnimation(p, MOTION(OM110_CARRYBEE_G, 0));
      Hitbox_SetDefs(&p->body, &sCarrybeeGHitboxDefs[1]);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y += PIXEL(2);
      if (p->pos.y > p->baseY) {
        UNK_COORD(p)->y = p->pos.y;
        p->mode[1] = 1, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 true_0808b008(CarrybeeG* _) { return TRUE; }

// 画面の中心より 64px 上で上下に揺れながら浮かび, 64 フレームごとにパンテオンハンターを落とせるか見る (落とせれば mode 2), 256 フレームのうち 64 フレーム目に mode 3 へ移る
void CarrybeeG_Mode1(CarrybeeG* p) {
  p->baseY = CAM->pos.y - PIXEL(64);
  switch (p->mode[2]) {
    case 0: {
      p->work[3] = 64;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      UNK_COORD(p)->y += Q8_MUL_FLOOR(p->baseY - UNK_COORD(p)->y, Q8(0.032));
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[2]) * 15;
      if (p->work[3] == 0 || --p->work[3] == 0) {
        if ((p->hunter == NULL || p->link == NULL || p->owner == NULL) && (gEnemyHeaderPtr->length - gEnemyHeaderPtr->remaining <= 5) && !FLAG(gRunProgress.progress.flags, ARMOR_ELF_ENABLED) && !IS_METTAUR &&
            (!FLAG(gRunProgress.progress.flags, IN_CYBERSPACE) || !IS_MMBN4_DATA_SAVED())) {
          p->mode[1] = 2, p->mode[2] = 0;
        } else {
          p->work[3] = 64;
        }
      } else if (p->work[2] == 64) {
        p->mode[1] = 3, p->mode[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 true_0808b108(CarrybeeG* _) { return TRUE; }

// 揺れながら腹を開き, 空いている枠にパンテオンハンターを 1 体落として腹を閉じ, mode 1 に戻る
void CarrybeeG_Mode2(CarrybeeG* p) {
  p->baseY = CAM->pos.y - PIXEL(64);
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM110_CARRYBEE_G, 1));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      UNK_COORD(p)->y += Q8_MUL_FLOOR(p->baseY - UNK_COORD(p)->y, Q8(0.032));
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[2]) * 15;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[3] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      p->work[2]++;
      UNK_COORD(p)->y += Q8_MUL_FLOOR(p->baseY - UNK_COORD(p)->y, Q8(0.032));
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[2]) * 15;
      UpdateSpriteAnimation(p);
      if (p->work[3] == 0 || --p->work[3] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      Coords32 c;
      p->work[3] = 10;
      c = p->pos;
      c.x -= PIXEL(10);
      c.y += PIXEL(27);
      if (p->hunter == NULL) {
        p->hunter = CreatePantheonHunter(&c, 2, 0);
        p->hunter->renderPrio = 21;
        p->hunterWait[0] = 32;
      } else if (p->link == NULL) {
        p->link = CreatePantheonHunter(&c, 2, 0);
        p->link->renderPrio = 21;
        p->hunterWait[1] = 32;
      } else if (p->owner == NULL) {
        p->owner = CreatePantheonHunter(&c, 2, 0);
        p->owner->renderPrio = 21;
        p->hunterWait[2] = 32;
      }
      SetSpriteAnimation(p, MOTION(OM110_CARRYBEE_G, 3));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->work[2]++;
      UNK_COORD(p)->y += Q8_MUL_FLOOR(p->baseY - UNK_COORD(p)->y, Q8(0.032));
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[2]) * 15;
      UpdateSpriteAnimation(p);
      if (p->work[3] == 0 || --p->work[3] == 0) p->mode[2]++;
      break;
    }
    case 6: {
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_0808b2b0(CarrybeeG* _) { return TRUE; }

// 揺れを止めて砲を出し, ミサイルを 1 発撃って砲をしまい, mode 1 に戻る
void CarrybeeG_Mode3(CarrybeeG* p) {
  p->baseY = CAM->pos.y - PIXEL(64);
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM110_CARRYBEE_G, 4));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UNK_COORD(p)->y += Q8_MUL_FLOOR(p->baseY - UNK_COORD(p)->y, Q8(0.032));
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[2]) * 15;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      p->work[3] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UNK_COORD(p)->y += Q8_MUL_FLOOR(p->baseY - UNK_COORD(p)->y, Q8(0.032));
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[2]) * 15;
      UpdateSpriteAnimation(p);
      if (p->work[3] == 0 || --p->work[3] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      Coords32 c;
      p->work[3] = 10;
      c = p->pos;
      c.x += PIXEL(43);
      c.y += PIXEL(3);
      CreateCarrybeeGMissile(&c, 0);
      SetSpriteAnimation(p, MOTION(OM110_CARRYBEE_G, 5));
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      UNK_COORD(p)->y += Q8_MUL_FLOOR(p->baseY - UNK_COORD(p)->y, Q8(0.032));
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[2]) * 15;
      UpdateSpriteAnimation(p);
      if (p->work[3] == 0 || --p->work[3] == 0) p->mode[2]++;
      break;
    }
    case 6: {
      UNK_COORD(p)->y += Q8_MUL_FLOOR(p->baseY - UNK_COORD(p)->y, Q8(0.032));
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[2]) * 15;
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

bool32 true_0808b418(CarrybeeG* _) { return TRUE; }

// プロペラが本体に付いて回り, 本体が倒れたら点滅して消えるのを待つ, 本体が消えるかメットール出現中なら一緒に倒れる
void CarrybeeG_Mode4(CarrybeeG* p) {
  if ((p->owner)->mode[0] > ENTITY_DIE) {
    EXIT_BODY(p);
    p->flags &= ~DISPLAY;
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->work[1] = 1;
    CarrybeeG_Die(p);
    return;
  }
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    p->work[1] = 1;
    CarrybeeG_Die(p);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = (p->owner)->uniqueID;
      SetSpriteAnimation(p, MOTION(OM110_CARRYBEE_G, 6));
      Hitbox_SetDefs(&p->body, &sCarrybeeGHitboxDefs[0]);
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos = (p->owner)->pos;
      UpdateSpriteAnimation(p);
      if ((p->owner)->mode[0] > ENTITY_UPDATE) p->mode[2]++;
      break;
    }
    case 2: {
      p->pos = (p->owner)->pos;
      if (++p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      p->flags &= ~DISPLAY;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void CarrybeeG_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}
