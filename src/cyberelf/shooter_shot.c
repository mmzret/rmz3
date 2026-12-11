#include "angle.h"
#include "camera.h"
#include "cyberelf.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "player/zero_mode.h"
#include "stagerun.h"
#include "tile.h"

// 援護射撃のサイバーエルフ (ShooterElf) が撃つ弾, work[0] が弾の種類 (SHOOTER_SHOT_*)

typedef struct ShooterShot {
  HITBOX_ENTITY_HDR;
  Player* player;   // 0xB4
  void* parent_b8;  // 0xB8
  u8 shotAngle;     // 0xBC, 敵を狙う弾の飛ぶ向き
  u8 unk_bd[7];     // 0xBD
} ShooterShot;
static_assert(sizeof(ShooterShot) == sizeof(CyberElf));

typedef void (*ShooterShotFunc)(ShooterShot*);

static const ShooterShotFunc sShooterShotUpdates[4];
static const HitboxDef sShooterShotHitboxDefs[15];

static void ShooterShot_Init(ShooterShot* p);
void ShooterShot_Update(ShooterShot* p);
void ShooterShot_Die(ShooterShot* p);

const ElfRoutine gShooterShotRoutine = {
    [ENTITY_INIT] = (void*)ShooterShot_Init,
    [ENTITY_UPDATE] = (void*)ShooterShot_Update,
    [ENTITY_DIE] = (void*)ShooterShot_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteElf,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

Entity* CreateShooterShot(Player* player, Entity* q, u8 kind) {
  ShooterShot* p = AllocEntityLast(gElfHeaderPtr);
  if (p != NULL) {
    INIT_ELF_ROUTINE(p, CYBERELF_SHOOTER_SHOT);
    p->player = player;
    p->parent_b8 = q;
    p->work[0] = kind, p->work[1] = 0;
  }
  return (Entity*)p;
}

void ShooterShot_InitStraight(ShooterShot* p);
void ShooterShot_InitAimed(ShooterShot* p);
void ShooterShot_InitBomb(ShooterShot* p);
void ShooterShot_InitExplosion(ShooterShot* p);

static void ShooterShot_Init(ShooterShot* p) {
  static const ShooterShotFunc sShooterShotInitializers[4] = {
      [SHOOTER_SHOT_STRAIGHT] = ShooterShot_InitStraight,
      [SHOOTER_SHOT_AIMED] = ShooterShot_InitAimed,
      [SHOOTER_SHOT_BOMB] = ShooterShot_InitBomb,
      [SHOOTER_SHOT_EXPLOSION] = ShooterShot_InitExplosion,
  };  // 0x08371DF8

  SET_ELF_ROUTINE(p, ENTITY_UPDATE);
  p->palID = 1;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags2 &= ~CHARA;
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  (sShooterShotInitializers[(p->work)[0]])(p);
  ShooterShot_Update(p);
}

void ShooterShot_UpdateStraight(ShooterShot* p);
void ShooterShot_UpdateAimed(ShooterShot* p);
void ShooterShot_UpdateBomb(ShooterShot* p);
void ShooterShot_UpdateExplosion(ShooterShot* p);
u8 ShooterShot_ShouldDelete(ShooterShot* p);
u8 Zero_GetBeeAtkBoost(void);
u8 Zero_GetArchimAtkBoost(void);
Enemy* CyberElf_FindStoppableEnemy(Coords32* c);
Coords32 CyberElf_GetEnemyTargetPoint(Entity* p);

static const ShooterShotFunc sShooterShotUpdates[4] = {
    [SHOOTER_SHOT_STRAIGHT] = ShooterShot_UpdateStraight,
    [SHOOTER_SHOT_AIMED] = ShooterShot_UpdateAimed,
    [SHOOTER_SHOT_BOMB] = ShooterShot_UpdateBomb,
    [SHOOTER_SHOT_EXPLOSION] = ShooterShot_UpdateExplosion,
};  // 0x08371E08

static const HitboxDef sShooterShotHitboxDefs[15] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 2,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 4,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 5,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [7] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 6,
           hitzone : 0x00,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [9] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 0xFF,
           remaining : 0,
           range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 3,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
    [11] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 4,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
    [12] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 5,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 6,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
    [14] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 7,
           hitzone : 0x00,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(22), PIXEL(22)},
           },
};  // 0x08371E18

void ShooterShot_Update(ShooterShot* p) {
  Player* z = p->player;
  UpdateSpriteAnimation(p);
  if (gPause) return;
  if (ZERO_B4(z)->elfMotion) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_ELF_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  (sShooterShotUpdates[p->work[0]])(p);
}

void ShooterShot_Die(ShooterShot* p) {
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  SET_ELF_ROUTINE(p, ENTITY_EXIT);
}

// 横へ飛ぶ弾の初期化, ゼロの向きに撃つ, 壁ずり中は壁と反対の向きに撃つ
void ShooterShot_InitStraight(ShooterShot* p) {
  Player* z = p->player;
  Entity* q = p->parent_b8;
  u8 boost;
  SetSpriteAnimation(p, MOTION(OM002_LEMON, 0));
  SET_FACING_2(p, (z->flags & X_FLIP) != 0);
  if (z->mode[1] == ZERO_WALL) {
    MotionID m = MOTION_VALUE(z);
    if (m == MOTION(CM005_ZERO_WALL, 0)) {
      if (z->motion.cmdIdx > 2) SET_FACING_2(p, !(p->flags & X_FLIP));
    } else {
      SET_FACING_2(p, !(z->flags & X_FLIP));
    }
  }
  UpdateSpriteAnimation(p);
  boost = Zero_GetBeeAtkBoost();
  INIT_BODY(p, &sShooterShotHitboxDefs[boost * 2], 1, NULL);
  p->pos = q->pos;
  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = PIXEL(6);
  } else {
    VELOCITY(p)->x = -PIXEL(6);
  }
}

// 敵を狙う弾の初期化, 止められる種類の敵がいればそちらへ, いなければゼロの向きに撃つ
void ShooterShot_InitAimed(ShooterShot* p) {
  Player* z = p->player;
  Entity* q = p->parent_b8;
  u8 boost;
  SetSpriteAnimation(p, MOTION(OM002_LEMON, 0));
  SET_FACING_2(p, FALSE);
  UpdateSpriteAnimation(p);
  boost = Zero_GetBeeAtkBoost();
  INIT_BODY(p, &sShooterShotHitboxDefs[boost * 2], 1, NULL);
  p->pos = q->pos;
  p->link = (Entity*)CyberElf_FindStoppableEnemy(&p->pos);
  if (p->link != NULL) {
    Coords32 c = CyberElf_GetEnemyTargetPoint(p->link);
    p->shotAngle = CalcAngle(c.x - p->pos.x, c.y - p->pos.y);
    VELOCITY(p)->x = COS(p->shotAngle) * 6;
    VELOCITY(p)->y = SIN(p->shotAngle) * 6;
  } else {
    if (z->mode[1] == ZERO_WALL) {
      MotionID m = MOTION_VALUE(z);
      if (m == MOTION(CM005_ZERO_WALL, 0)) {
        if (z->motion.cmdIdx > 2) SET_FACING_2(p, !(p->flags & X_FLIP));
      } else {
        SET_FACING_2(p, !(z->flags & X_FLIP));
      }
    }
    if (z->flags & X_FLIP) {
      VELOCITY(p)->x = PIXEL(6);
    } else {
      VELOCITY(p)->x = -PIXEL(6);
    }
    VELOCITY(p)->y = 0;
  }
}

// 放物線を描く爆弾の初期化, ゼロの向きの斜め上へ投げる, 壁ずり中は壁と反対の向きに投げる
void ShooterShot_InitBomb(ShooterShot* p) {
  Player* z = p->player;
  Entity* q = p->parent_b8;
  u8 boost;
  SetSpriteAnimation(p, MOTION(OM002_LEMON, 0));
  SET_FACING_2(p, (z->flags & X_FLIP) != 0);
  if (z->mode[1] == ZERO_WALL) {
    MotionID m = MOTION_VALUE(z);
    if (m == MOTION(CM005_ZERO_WALL, 0)) {
      if (z->motion.cmdIdx > 2) SET_FACING_2(p, !(p->flags & X_FLIP));
    } else {
      SET_FACING_2(p, !(z->flags & X_FLIP));
    }
  }
  UpdateSpriteAnimation(p);
  boost = Zero_GetArchimAtkBoost();
  INIT_BODY(p, &sShooterShotHitboxDefs[boost * 2], 1, NULL);
  p->pos = q->pos;
  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = PIXEL(4);
  } else {
    VELOCITY(p)->x = -PIXEL(4);
  }
  VELOCITY(p)->y = -PIXEL(3);
  p->work[2] = 180;
}

// 爆発の初期化, 爆弾の位置に出る
void ShooterShot_InitExplosion(ShooterShot* p) {
  Entity* q = p->parent_b8;
  u8 boost;
  SetSpriteAnimation(p, 1);
  SET_FACING_2(p, (q->flags & X_FLIP) != 0);
  UpdateSpriteAnimation(p);
  boost = Zero_GetArchimAtkBoost();
  INIT_BODY(p, &sShooterShotHitboxDefs[10 + boost], 1, NULL);
  p->pos = q->pos;
  PlaySound(SE_UNK_27);
}

// 横へまっすぐ飛ぶ, 地形や敵に当たるか画面から離れたら消える
void ShooterShot_UpdateStraight(ShooterShot* p) {
  p->pos.x += VELOCITY(p)->x;
  if (ShooterShot_ShouldDelete(p) || (p->body.status & BODY_STATUS_HIT)) {
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    ShooterShot_Die(p);
  } else if (p->body.status & BODY_STATUS_BLOCKED) {
    PlaySound(SE_BLOCKED);
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    ShooterShot_Die(p);
  }
}

// 決めた向きへまっすぐ飛ぶ, 地形や敵に当たるか画面から離れたら消える
void ShooterShot_UpdateAimed(ShooterShot* p) {
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  if (ShooterShot_ShouldDelete(p) || (p->body.status & BODY_STATUS_HIT)) {
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    ShooterShot_Die(p);
  } else if (p->body.status & BODY_STATUS_BLOCKED) {
    PlaySound(SE_BLOCKED);
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    ShooterShot_Die(p);
  }
}

// 放物線を描いて落ちる, 地形や敵に当たるか時間が来たら爆発 (種類 3) を出して消える
void ShooterShot_UpdateBomb(ShooterShot* p) {
  Player* z = p->player;
  u8 ret;
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->y += PIXEL(0.25);
  if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
  ret = ShooterShot_ShouldDelete(p);
  p->work[2]--;
  if ((ret == 1) || (p->body.status & (BODY_STATUS_HIT | BODY_STATUS_BLOCKED)) || (p->work[2] == 0)) {
    CreateShooterShot(z, (Entity*)p, 3);
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    ShooterShot_Die(p);
  }
}

// 爆発, 一度当たったら当たり判定を消し, アニメが終わったら消える
void ShooterShot_UpdateExplosion(ShooterShot* p) {
  if (p->body.status & BODY_STATUS_HIT) {
    EXIT_BODY(p);
  }
  if (p->motion.state == ANIM_END) {
    SET_ELF_ROUTINE(p, ENTITY_DIE);
    ShooterShot_Die(p);
  }
}

// 弾を消すべきか, 地形に当たったら 1, 画面から離れたら 2, どちらでもなければ 0 を返す
u8 ShooterShot_ShouldDelete(ShooterShot* p) {
  TileAttr attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr == TILE_LADDER_FLOOR || attr == TILE_LADDER) {
    attr = 0;
  }
  if (attr & 0xF) {
    return 1;
  }
  if (Camera_GetDistance(CAM, &p->pos) > PIXEL(16)) {
    return 2;
  }
  return 0;
}
