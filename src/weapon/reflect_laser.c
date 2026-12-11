#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "weapon.h"

typedef struct ReflectLaser {
  HITBOX_ENTITY_HDR;
  // props (56bytes, offset: 0xB4..)
  struct ReflectLaserProps {
    Entity* leader;          // 0xB4, 追いかける相手 (バスターの弾か 1 つ前の光線)
    Coords32 leaderPrevPos;  // 0xB8, leader の 1 フレーム前の座標
    u8 unk_c0;               // 0xC0
    u8 unk_c1[43];           // 0xC1
  } props;
} ReflectLaser;
static_assert(sizeof(ReflectLaser) == sizeof(Weapon));

static const HitboxDef sReflectLaserHitboxDefs[2];
static const MotionID sReflectLaserMotions[8];

static const HitboxDef sReflectLaserHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {comboLv : 1}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 0xFF,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
};  // 0x08361504

static void ReflectLaser_Init(ReflectLaser* p);
static void ReflectLaser_Update(ReflectLaser* p);
static void ReflectLaser_Die(ReflectLaser* p);

const WeaponRoutine gReflectLaserRoutine = {
    [ENTITY_INIT] = (void*)ReflectLaser_Init,
    [ENTITY_UPDATE] = (void*)ReflectLaser_Update,
    [ENTITY_DIE] = (void*)ReflectLaser_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void MenuExit_ReflectLaser(ReflectLaser* p) {
  Player* z = (Player*)p->owner;
  if ((ZERO_B4(z)->status).element != ELEMENT_NONE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  if (ZERO_B4(z)->unequippedWeapons & (1 << WEAPON_BUSTER)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

Entity* CreateReflectLaser(Player* z, Entity* leader, u8 n) {
  ReflectLaser* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4(z)->mainCopy == WEAPON_BUSTER) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_REFLECT_LASER);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_REFLECT_LASER);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
    }
    p->owner = (void*)z;
    (p->props).leader = leader;
    p->work[0] = n, p->work[1] = 0;
  }
  return (void*)p;
}

// どこからも呼ばれない CreateReflectLaser の別版, link と work[1] も呼び出し元が決める
static Entity* unused_CreateReflectLaser(Player* z, Entity* leader, void* r2, u8 n, u8 r4) {
  ReflectLaser* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4(z)->mainCopy == WEAPON_BUSTER) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_REFLECT_LASER);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_REFLECT_LASER);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
    }
    p->owner = (void*)z;
    (p->props).leader = leader;
    p->link = r2;
    p->work[0] = n, p->work[1] = r4;
  }
  return (void*)p;
}

static void ReflectLaser_Init(ReflectLaser* p) {
  Entity* leader = (&p->props)->leader;
  Player* z = (Player*)p->owner;

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, sReflectLaserMotions[p->work[0]]);
  SET_FACING(p, FALSE);

  // 3 本に 1 本だけ当たり判定を持つ
  if ((p->work[0] % 3) == 0) {
    INIT_BODY(p, sReflectLaserHitboxDefs, 1, NULL);
    Hitbox_InitWeaponBody(&p->body, sReflectLaserHitboxDefs, (u8)(Zero_CalcBusterBonus(z) + 10), -1, -1, -1);
  }

  ((&p->props)->leaderPrevPos).x = leader->pos.x;
  ((&p->props)->leaderPrevPos).y = leader->pos.y;
  p->work[2] = 0;
  // work[0] が 6 になるまで次の光線をつなげて出す, 奇数ならこの光線を, 偶数ならこの光線と同じ相手を追わせる
  if (p->work[0] <= 5) {
    Player* owner = (Player*)p->owner;
    if (p->work[0] & 1) {
      CreateReflectLaser(owner, (Entity*)p, p->work[0] + 1);
    } else {
      CreateReflectLaser(owner, leader, p->work[0] + 1);
    }
  }
  ReflectLaser_Update(p);
}

// 0x0803AF78
static void ReflectLaser_Update(ReflectLaser* p) {
  Entity* leader = (&p->props)->leader;
  if (leader->mode[0] >= ENTITY_DIE) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  UpdateSpriteAnimation(p);
  if (p->work[0] & 1) {
    p->pos.x = ((&p->props)->leaderPrevPos).x;
    p->pos.y = ((&p->props)->leaderPrevPos).y;
  } else {
    p->pos.x = leader->pos.x + ((((&p->props)->leaderPrevPos).x - leader->pos.x) >> 1);
    p->pos.y = leader->pos.y + ((((&p->props)->leaderPrevPos).y - leader->pos.y) >> 1);
  }
  ((&p->props)->leaderPrevPos).x = leader->pos.x;
  ((&p->props)->leaderPrevPos).y = leader->pos.y;
}

static void ReflectLaser_Die(ReflectLaser* p) {
  EXIT_BODY(p);
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

static const MotionID sReflectLaserMotions[8] = {
    MOTION(CM080_SEMI_BUSTER, 0),
    MOTION(CM080_SEMI_BUSTER, 0),
    MOTION(CM080_SEMI_BUSTER, 0),
    MOTION(CM080_SEMI_BUSTER, 1),
    MOTION(CM080_SEMI_BUSTER, 1),
    MOTION(CM080_SEMI_BUSTER, 2),
    MOTION(CM080_SEMI_BUSTER, 2),
    MOTION(CM080_SEMI_BUSTER, 2),
};  // 0x08361548
