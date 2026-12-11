#include "enemy/omega1g_sword.h"

#include "enemy.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "quake.h"
#include "random.h"
#include "vfx.h"
#include "vfx/battle.h"
#include "vm.h"
#include "world.h"

typedef bool32 (*Omega1gSwordBoolFunc)(Omega1gSword*);
typedef void (*Omega1gSwordFunc)(Omega1gSword*);

Entity* CreateOmega1gSwordRubble(Coords32* c, u8 n, MotionID m);
void* CreateOmega1gSwordDebris(Coords32* c, u8 n, u16 lowPriority, MotionID m);
Entity* CreateOmega1gRubble(Coords32* c, s32 val1, s32 val2, Entity* e);

void Omega1gSword_Init(Omega1gSword* p);
void Omega1gSword_Update(Omega1gSword* p);
void Omega1gSword_Die(Omega1gSword* p);
static void Omega1gSword_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2);

const EnemyRoutine gOmegaGoldSwordRoutine = {
    [ENTITY_INIT] = (void*)Omega1gSword_Init,
    [ENTITY_UPDATE] = (void*)Omega1gSword_Update,
    [ENTITY_DIE] = (void*)Omega1gSword_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteEnemy,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

// 0x0808B798
Entity* CreateOmega1gSword(Coords32* c, u8 r1, void* omega1) {
  Omega1gSword* p = AllocEntityLast(gEnemyHeaderPtr);
  if (p != NULL) {
    INIT_ENEMY_ROUTINE(p, ENEMY_OMEGA1G_SWORD);
    p->pos = *c;
    p->work[0] = r1;
    p->owner = omega1;
  }
  return (Entity*)p;
}

bool32 FUN_0808bb84(Omega1gSword* p);
bool32 FUN_0808bbe4(Omega1gSword* p);
bool32 Omega1gSword_CheckAttackStart(Omega1gSword* p);
bool32 FUN_0808bd8c(Omega1gSword* p);
bool32 FUN_0808c330(Omega1gSword* p);

static const Omega1gSwordBoolFunc sOmegaGoldSwordUpdates1[5] = {
    FUN_0808bb84,
    FUN_0808bbe4,
    Omega1gSword_CheckAttackStart,
    FUN_0808bd8c,
    FUN_0808c330,
};

void Omega1gSword_Mode0(Omega1gSword* p);
void Omega1gSword_Mode1(Omega1gSword* p);
void Omega1gSword_Mode2(Omega1gSword* p);
void Omega1gSword_Mode3(Omega1gSword* p);
void Omega1gSword_Mode4(Omega1gSword* p);

static const Omega1gSwordFunc sOmegaGoldSwordUpdates2[5] = {
    Omega1gSword_Mode0,
    Omega1gSword_Mode1,
    Omega1gSword_Mode2,
    Omega1gSword_Mode3,
    Omega1gSword_Mode4,
};

void Omega1gSword_Death0(Omega1gSword* p);
void Omega1gSword_Death1(Omega1gSword* p);

static const Omega1gSwordFunc sOmegaGoldSwordDeads[2] = {
    Omega1gSword_Death0,
    Omega1gSword_Death1,
};

static const HitboxDef sOmegaGoldSwordHitboxDefs[6] = {
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(65), PIXEL(24), PIXEL(43)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 3,
     remaining : 4,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(5), -PIXEL(50), PIXEL(44), PIXEL(38)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(39), PIXEL(43), PIXEL(15)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     damage : 6,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(16), PIXEL(14), PIXEL(98)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 1,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(39), PIXEL(39), PIXEL(15)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     role : ROLE_BOSS,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 5,
     hardness : METAL,
     remaining : 0,
     layer : {noDamage : 0xFFFFFFFF},
     range : {PIXEL(0), PIXEL(16), PIXEL(10), PIXEL(98)},
     },
};

// 縦向き (MOTION 6, 7) のときに砕けた剣の破片を出す位置
static const Coords32 sVerticalDebrisOffsets[4] = {
    {PIXEL(0), -PIXEL(107)},
    {PIXEL(0), -PIXEL(76) },
    {PIXEL(0), -PIXEL(48) },
    {PIXEL(0), -PIXEL(24) },
};

static const MotionID sVerticalDebrisMotions[4][3] = {
    {MOTION(OM101_OMEGA_WHITE_SWORD, 12), MOTION(OM101_OMEGA_WHITE_SWORD, 13), MOTION(OM101_OMEGA_WHITE_SWORD, 13)},
    {MOTION(OM101_OMEGA_WHITE_SWORD, 8),  MOTION(OM101_OMEGA_WHITE_SWORD, 9),  MOTION(OM101_OMEGA_WHITE_SWORD, 10)},
    {MOTION(OM101_OMEGA_WHITE_SWORD, 11), MOTION(OM101_OMEGA_WHITE_SWORD, 8),  MOTION(OM101_OMEGA_WHITE_SWORD, 9) },
    {MOTION(OM101_OMEGA_WHITE_SWORD, 11), MOTION(OM101_OMEGA_WHITE_SWORD, 10), MOTION(OM101_OMEGA_WHITE_SWORD, 8) },
};

// 斜めのときに砕けた剣の破片を出す位置
static const Coords32 sTiltedDebrisOffsets[4] = {
    {-PIXEL(23), -PIXEL(110)},
    {-PIXEL(2),  -PIXEL(91) },
    {PIXEL(16),  -PIXEL(73) },
    {PIXEL(34),  -PIXEL(53) },
};

static const MotionID sTiltedDebrisMotions[4][3] = {
    {MOTION(OM101_OMEGA_WHITE_SWORD, 12), MOTION(OM101_OMEGA_WHITE_SWORD, 13), MOTION(OM101_OMEGA_WHITE_SWORD, 13)},
    {MOTION(OM101_OMEGA_WHITE_SWORD, 8),  MOTION(OM101_OMEGA_WHITE_SWORD, 9),  MOTION(OM101_OMEGA_WHITE_SWORD, 10)},
    {MOTION(OM101_OMEGA_WHITE_SWORD, 11), MOTION(OM101_OMEGA_WHITE_SWORD, 8),  MOTION(OM101_OMEGA_WHITE_SWORD, 9) },
    {MOTION(OM101_OMEGA_WHITE_SWORD, 11), MOTION(OM101_OMEGA_WHITE_SWORD, 10), MOTION(OM101_OMEGA_WHITE_SWORD, 8) },
};

// clang-format off
// 剣が地面にぶつかったときに瓦礫を出す位置
static const Coords32 sRubbleOffsets[6] = {
    {PIXEL(0), -PIXEL(89)},
    {PIXEL(12), -PIXEL(75)},
    {PIXEL(27), -PIXEL(61)},
    {PIXEL(41), -PIXEL(47)},
    {PIXEL(30), -PIXEL(38)},
    {PIXEL(35), -PIXEL(76)},
};
// clang-format on

void Omega1gSword_Init(Omega1gSword* p) {
  EnableSpriteAnimation_Normal(p);
  SET_FACING(p, FALSE);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  INIT_BODY(p, sOmegaGoldSwordHitboxDefs, 1, Omega1gSword_OnHit);
  VELOCITY(p)->x = VELOCITY(p)->y = 0;
  SET_ENEMY_ROUTINE(p, ENTITY_UPDATE);
  p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  p->spr.oam.priority = 3;
  p->unk_b4.x = -PIXEL(19);
  p->unk_b4.y = -PIXEL(58);
  p->isVertical = FALSE;
  p->flags2 |= WHITE_PAINTABLE;
  p->invincibleID = (p->owner)->uniqueID;
  Omega1gSword_Update(p);
}

// オメガ (owner) が倒されたら, 剣もやられ処理に移る
void Omega1gSword_Update(Omega1gSword* p) {
  if ((p->owner)->mode[0] > ENTITY_UPDATE) {
    p->spr.oam.priority = 3;
    SET_ENEMY_ROUTINE(p, ENTITY_DIE);
    Omega1gSword_Die(p);
    return;
  }
  (sOmegaGoldSwordUpdates1[p->mode[1]])(p);
  (sOmegaGoldSwordUpdates2[p->mode[1]])(p);
}

void Omega1gSword_Die(Omega1gSword* p) { (sOmegaGoldSwordDeads[p->mode[1]])(p); }

// 向きに合わせて剣を破片に砕き, しばらく待ってから消える (Omega1gSword_Death1)
void Omega1gSword_Death0(Omega1gSword* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;
      p->work[2] = 120;
      if (MOTION_VALUE(p) == MOTION(OM101_OMEGA_WHITE_SWORD, 6) || MOTION_VALUE(p) == MOTION(OM101_OMEGA_WHITE_SWORD, 7)) {
        s32 i;
        for (i = 0; i < 4; i++) {
          Coords32 c;
          u8 n = RANDOM(gRng) & 3;
          c.x = p->pos.x + sVerticalDebrisOffsets[i].x;
          c.y = p->pos.y + sVerticalDebrisOffsets[i].y + PIXEL(64);
          CreateOmega1gSwordDebris(&c, n, 0, sVerticalDebrisMotions[i][0]);
          CreateOmega1gSwordDebris(&c, n, 0, sVerticalDebrisMotions[i][1]);
          CreateOmega1gSwordDebris(&c, n, 0, sVerticalDebrisMotions[i][2]);
        }
      } else {
        s32 i;
        for (i = 0; i < 4; i++) {
          Coords32 c;
          u8 n = RANDOM(gRng) & 3;
          c.x = p->pos.x + sTiltedDebrisOffsets[i].x;
          c.y = p->pos.y + sTiltedDebrisOffsets[i].y + PIXEL(64);
          CreateOmega1gSwordDebris(&c, n, 1, sTiltedDebrisMotions[i][0]);
          CreateOmega1gSwordDebris(&c, n, 1, sTiltedDebrisMotions[i][1]);
          CreateOmega1gSwordDebris(&c, n, 1, sTiltedDebrisMotions[i][2]);
        }
      }
      if (MOTION_VALUE(p) == MOTION(OM101_OMEGA_WHITE_SWORD, 1)) {
        p->flags &= ~DISPLAY;
        p->mode[2] = 2;
        break;
      }
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 5));
      UpdateSpriteAnimation(p);
      p->flags &= ~DISPLAY;
      p->mode[2]++;
      break;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      if (p->work[2] != 0 && --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 3: {
      p->mode[1] = 1, p->mode[2] = 0;
      break;
    }
  }
}

void Omega1gSword_Death1(Omega1gSword* p) {
  if (p->mode[2] == 0) {
    p->flags &= ~DISPLAY;
    SET_ENEMY_ROUTINE(p, ENTITY_EXIT);
  }
}

bool32 FUN_0808bb84(Omega1gSword* p) { return TRUE; }

// オメガの上に現れ, スクリプトからの合図 (ScriptActor.flags の bit0) を待つ
void Omega1gSword_Mode0(Omega1gSword* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 0));
      p->pos.y = (p->owner)->pos.y - PIXEL(64);
      p->pos.x = (p->owner)->pos.x;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (((p->owner)->actor)->signals & 1) {
        p->mode[1] = 1, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_0808bbe4(Omega1gSword* p) { return TRUE; }

// オメガの上に出て 60 フレーム待ち, 剣が地面にぶつかって瓦礫を飛ばしてから, オメガについて回る段階 (Omega1gSword_Mode2) に移る
void Omega1gSword_Mode1(Omega1gSword* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 0));
      p->pos.y = (p->owner)->pos.y - PIXEL(64);
      p->pos.x = (p->owner)->pos.x;
      p->work[2] = 60;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2] == 0 || --p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 2: {
      s32 i;
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 1));
      PlaySound(SE_UNK_41);
      for (i = 0; i < 6; i++) {
        Coords32 c;
        u8 n = RANDOM(gRng) & 3;
        c.x = p->pos.x + sRubbleOffsets[i].x;
        c.y = p->pos.y + sRubbleOffsets[i].y + PIXEL(64);
        CreateOmega1gSwordRubble(&c, n, MOTION(OM101_OMEGA_WHITE_SWORD, 14));
        CreateOmega1gSwordRubble(&c, n, MOTION(OM101_OMEGA_WHITE_SWORD, 15));
        CreateOmega1gSwordRubble(&c, n, MOTION(OM101_OMEGA_WHITE_SWORD, 16));
      }
      p->mode[1] = 2, p->mode[2] = 0;
      break;
    }
  }
}

// オメガ (owner) が剣を振る行動 (Omega1g_Mode6) に入ったら, 剣の攻撃 (Omega1gSword_Mode3) を始める
bool32 Omega1gSword_CheckAttackStart(Omega1gSword* p) {
  if ((p->owner)->mode[1] == 6) {
    p->mode[1] = 3, p->mode[2] = 0;
  }
  return TRUE;
}

// オメガの上について回り, オメガが剣を振る行動に入るのを待つ
void Omega1gSword_Mode2(Omega1gSword* p) {
  switch (p->mode[2]) {
    case 0: {
      p->flags2 |= WHITE_PAINTABLE;
      p->invincibleID = (p->owner)->uniqueID;
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 1));
      SET_FACING(p, FALSE);
      VELOCITY(p)->y = 0, VELOCITY(p)->x = 0;
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y = (p->owner)->pos.y - PIXEL(64);
      p->pos.x = (p->owner)->pos.x;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

bool32 FUN_0808bd8c(Omega1gSword* p) { return TRUE; }

// 振りかぶってからゼロの真上へ移り, 縦向きで地面に 3 回突き刺してからオメガの上に戻る
void Omega1gSword_Mode3(Omega1gSword* p) {
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 2));
      VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 2: {
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 3));
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 4: {
      VELOCITY(p)->y = VELOCITY(p)->x = -PIXEL(0.5);
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 5: {
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 6: {
      p->work[2] = 10;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 8: {
      VELOCITY(p)->y = VELOCITY(p)->x = -PIXEL(0.5);
      UNK_COORD(p)->y = UNK_COORD(p)->x = -PIXEL(0.125);
      p->work[2] = 18;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 9: {
      VELOCITY(p)->x += UNK_COORD(p)->x;
      VELOCITY(p)->y += UNK_COORD(p)->y;
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    // ゼロの真上の高い所に縦向きで現れる
    case 10: {
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 6));
      Hitbox_SetDefs(&p->body, &sOmegaGoldSwordHitboxDefs[1]);
      p->isVertical = TRUE;
      p->pos.x = pZero2->pos.x;
      p->pos.y = (p->owner)->pos.y - PIXEL(224);
      p->work[3] = 3;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 11: {
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 6));
      UNK_COORD(p)->y = (p->owner)->pos.y - PIXEL(144);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 12: {
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.125));
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 13: {
      VELOCITY(p)->x = 0;
      VELOCITY(p)->y = 0;
      p->work[2] = 64;
      p->mode[2]++;
      FALLTHROUGH;
    }
    // ゼロの真上へ横に寄っていく
    case 14: {
      if (p->pos.x > pZero2->pos.x) {
        UNK_COORD(p)->x = -PIXEL(2);
      } else {
        UNK_COORD(p)->x = PIXEL(2);
      }
      VELOCITY(p)->x += Q8_MUL_FLOOR(UNK_COORD(p)->x - VELOCITY(p)->x, Q8(0.125));
      p->pos.x += VELOCITY(p)->x;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    // 落ちて地面に刺さる
    case 15: {
      p->spr.oam.priority = 3;
      PlaySound(SE_UNK_12f);
      VELOCITY(p)->y = PIXEL(3);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 16: {
      s32 dy;
      VELOCITY(p)->y += PIXEL(0.5);
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      p->pos.y += VELOCITY(p)->y;
      if (p->work[3] == 1) {
        dy = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(32));
        if (dy == 0) break;
        p->pos.y += dy;
        p->mode[2]++;
        break;
      }
      dy = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(64));
      if (dy == 0) break;
      p->pos.y += dy;
      p->mode[2]++;
      break;
    }
    case 17: {
      Coords32 c;
      c.x = p->pos.x;
      c.y = p->pos.y + PIXEL(48);
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 7));
      if (--p->work[3] == 0) {
        AppendQuake(8, &c);
        PlaySound(SE_UNK_41);
        CreateOmega1gRubble(&c, 0, 0xC01, (Entity*)p);
        CreateOmega1gRubble(&c, 1, 0xC01, (Entity*)p);
        CreateOmega1gRubble(&c, (RANDOM(gRng) & 1) + 2, 0xC01, (Entity*)p);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        // IDIOM(plus-minus-n)
        c.x += PIXEL((RANDOM(gRng) & 15) - 8);
        c.y += PIXEL((RANDOM(gRng) & 15) - 10);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        // IDIOM(plus-minus-n)
        c.x += PIXEL((RANDOM(gRng) & 15) - 8);
        c.y += PIXEL((RANDOM(gRng) & 15) - 10);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
      } else {
        AppendQuake(4, &c);
      }
      p->work[2] = 20;
      UpdateSpriteAnimation(p);
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 18: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (--p->work[2] == 0) p->mode[2]++;
      }
      break;
    }
    // 3 回刺すまで繰り返す
    case 19: {
      p->spr.oam.priority = 3;
      if (p->work[3] == 0) {
        p->mode[2]++;
      } else {
        p->mode[2] = 11;
      }
      break;
    }
    case 20: {
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 6));
      UNK_COORD(p)->y = (p->owner)->pos.y - PIXEL(154);
      p->work[2] = 30;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 21: {
      p->pos.y += Q8_MUL_FLOOR(UNK_COORD(p)->y - p->pos.y, Q8(0.125));
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    // オメガの上に戻る
    case 22: {
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 3));
      Hitbox_SetDefs(&p->body, sOmegaGoldSwordHitboxDefs);
      p->isVertical = FALSE;
      p->pos.x = (p->owner)->pos.x - PIXEL(64);
      p->pos.y = (p->owner)->pos.y - PIXEL(128);
      p->work[2] = 18;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 23: {
      s32 y;
      p->pos.x += Q8_MUL_FLOOR((p->owner)->pos.x - p->pos.x, Q8(0.125));
      y = p->pos.y + PIXEL(64);
      p->pos.y += Q8_MUL_FLOOR((p->owner)->pos.y - y, Q8(0.125));
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) p->mode[2]++;
      break;
    }
    case 24: {
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 4));
      p->pos.y = (p->owner)->pos.y - PIXEL(64);
      p->pos.x = (p->owner)->pos.x;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 25: {
      p->pos.y = (p->owner)->pos.y - PIXEL(64);
      p->pos.x = (p->owner)->pos.x;
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) p->mode[2]++;
      break;
    }
    case 26: {
      SetSpriteAnimation(p, MOTION(OM101_OMEGA_WHITE_SWORD, 1));
      p->work[2] = 60;
      p->mode[2] = 30;
      FALLTHROUGH;
    }
    case 30: {
      p->pos.y = (p->owner)->pos.y - PIXEL(64);
      p->pos.x = (p->owner)->pos.x;
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1] = 2, p->mode[2] = 0;
      }
      break;
    }
  }
}

bool32 FUN_0808c330(Omega1gSword* p) { return TRUE; }

// 当たり判定をなくして落ちていく
void Omega1gSword_Mode4(Omega1gSword* p) {
  switch (p->mode[2]) {
    case 0: {
      EXIT_BODY(p);
      VELOCITY(p)->x = 0, VELOCITY(p)->y = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      VELOCITY(p)->y += PIXEL(0.25);
      if (VELOCITY(p)->y > PIXEL(0.25)) VELOCITY(p)->y = PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y;
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Omega1gSword_OnHit(HitboxBody* body, Coords32* c1, Coords32* c2) {}
