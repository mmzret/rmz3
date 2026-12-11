#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "score.h"
#include "weapon.h"
#include "world.h"

typedef struct SoulLauncher {
  HITBOX_ENTITY_HDR;
  struct SoulLauncherProps {
    Player* z;      // 0xB4
    u8 unk_b8[8];   // 0xB8
    bool8 hasHit;   // 0xC0, 炎でない弾が当たったら立て, 以後は当たり判定を消す
    u8 element;     // 0xC1
    u8 unk_c2[42];  // 0xC2
  } props;
} SoulLauncher;
static_assert(sizeof(SoulLauncher) == sizeof(Weapon));

static const HitboxDef sSoulLauncherHitboxDefs[2];

void SoulLauncher_MenuExit(SoulLauncher* p) {
  Player* z = (Player*)p->owner;
  if (((&p->props)->element != (ZERO_B4(z)->status).element) || (ZERO_B4(z)->unequippedWeapons & (1 << WEAPON_ROD))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// EX スキル ソウルランチャーの弾を出す, n は 4 発のうち何発目か (横の速さが変わる), isFlame なら炎属性の弾
Entity* CreateSoulLauncher(Player* z, u8 n, bool8 isFlame) {
  SoulLauncher* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4(z)->mainCopy == WEAPON_ROD) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SOUL_LANCHER);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SOUL_LANCHER);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
    }
    p->owner = (void*)z;
    p->work[0] = n, p->work[1] = isFlame;
    (&p->props)->element = (ZERO_B4(z)->status).element;
  }
  return (void*)p;
}

static const HitboxDef sSoulLauncherHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 1,
     attr : {atk : {type : ATK_SOUL_LAUNCHER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_SOUL_LAUNCHER},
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
};  // 0x08361558

static void SoulLauncher_Init(SoulLauncher* p);
static void SoulLauncher_Update(SoulLauncher* p);
static void SoulLauncher_Die(SoulLauncher* p);
static u16 SoulLauncher_GetAttrAt(s32 x, s32 y);
static void SoulLauncher_OnHit(HitboxBody* body, Coords32* _, Coords32* __);

const WeaponRoutine gSoulLauncherRoutine = {
    [ENTITY_INIT] = (void*)SoulLauncher_Init,
    [ENTITY_UPDATE] = (void*)SoulLauncher_Update,
    [ENTITY_DIE] = (void*)SoulLauncher_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static const s32 sSoulLauncherDx[4] = {-PIXEL(2), -PIXEL(1), PIXEL(1), PIXEL(2)};  // 0x0836159C

static void SoulLauncher_Init(SoulLauncher* p) {
  u8 atk;
  Player* z = (Player*)p->owner;

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  if (p->work[1] == TRUE) {
    SetSpriteAnimation(p, MOTION(CM103_SOUL_LAUNCHAR_FLAME, 0));
  } else {
    SetSpriteAnimation(p, MOTION(CM103_SOUL_LAUNCHAR_FLAME, 3));
  }
  SET_FACING(p, FALSE);

  // ゼロの頭上から降らせる
  if (z->flags & X_FLIP) {
    p->pos.x = z->pos.x + PIXEL(11);
  } else {
    p->pos.x = z->pos.x - PIXEL(11);
  }
  p->pos.y = z->pos.y - PIXEL(72);
  VELOCITY(p)->x = sSoulLauncherDx[p->work[0]];
  VELOCITY(p)->y = -PIXEL(7);
  p->mode[1] = 5;
  p->work[2] = 0x40;
  (&p->props)->hasHit = FALSE;

  INIT_BODY(p, sSoulLauncherHitboxDefs, 1, NULL);
  if (p->work[1] == FALSE) {
    atk = Zero_CalcRodBonus(z) + 8;
    Hitbox_InitWeaponBody(&p->body, sSoulLauncherHitboxDefs, atk, ELEMENT_NONE, -1, -1);
  } else {
    atk = Zero_CalcRodBonus(z) + 10;
    Hitbox_InitWeaponBody(&p->body, sSoulLauncherHitboxDefs, atk, ELEMENT_FLAME, -1, -1);
  }
  HitboxBody_SetOnHit(SoulLauncher_OnHit, &p->body);
  SoulLauncher_Update(p);
}

// 打ち上げてから落とし, 地形に当たったら消える, 炎の弾はしばらく地面で燃えてから消える
static void SoulLauncher_Update(SoulLauncher* p) {
  s32 dy;
  TileAttr attr;

  if ((&p->props)->hasHit) {
    EXIT_BODY(p);
  }
  p->pos.x += Collision_GetConveyorSpeedAt(p->pos.x, p->pos.y + PIXEL(8));

  switch (p->mode[1]) {
    // 落ちてきて地形に当たったら, 炎の弾はその場で燃え, それ以外は消える
    case 0: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += 0x40;
      if (VELOCITY(p)->y > PIXEL(7)) VELOCITY(p)->y = PIXEL(7);
      if (SoulLauncher_GetAttrAt(p->pos.x, p->pos.y) == 0) break;

      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if (dy >= -PIXEL(8)) p->pos.y += dy;
      if (p->work[1]) {
        p->mode[1] = 1;
        break;
      }
      SET_WEAPON_ROUTINE(p, ENTITY_DIE);
      SoulLauncher_Die(p);
      break;
    }

    // 地面で燃え続ける
    case 1:
      SetSpriteAnimation(p, MOTION(CM103_SOUL_LAUNCHAR_FLAME, 1));
      p->work[2] = 0x40;
      p->mode[1] = 2;
    case 2:
      UpdateSpriteAnimation(p);
      if (SoulLauncher_GetAttrAt(p->pos.x, p->pos.y + 1) == 0) p->pos.y += VELOCITY(p)->y;
      dy = Collision_PushOutUp(p->pos.x, p->pos.y);
      if ((dy >= -PIXEL(8)) && (dy < 0)) p->pos.y += dy;
      if (--p->work[2] == 0xFF) p->mode[1] = 3;
      break;

    // 燃え尽きる
    case 3:
      SetSpriteAnimation(p, MOTION(CM103_SOUL_LAUNCHAR_FLAME, 2));
      p->mode[1] = 4;
    case 4:
      UpdateSpriteAnimation(p);
      if (SoulLauncher_GetAttrAt(p->pos.x, p->pos.y + 1) == 0) {
        p->pos.y += VELOCITY(p)->y;
        dy = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (dy >= -PIXEL(8)) p->pos.y += dy;
      }
      if (IsSpriteAnimEnd(p)) {
        SET_WEAPON_ROUTINE(p, ENTITY_DIE);
        SoulLauncher_Die(p);
      }
      break;

    // 打ち上げ, 天井に当たるか時間切れで落ち始める
    case 5:
      UpdateSpriteAnimation(p);
      p->pos.y += VELOCITY(p)->y;
      attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
      if ((attr != 0) && !(attr & TATTR_SOFT_PLATFORM)) {
        dy = Collision_PushOutDown(p->pos.x, p->pos.y);
        if (dy < -VELOCITY(p)->y) p->pos.y += dy;
        VELOCITY(p)->y = 0;
        p->mode[1] = 0;
      } else if (--p->work[2] == 0xFF) {
        VELOCITY(p)->y = 0;
        p->mode[1] = 0;
      }
      break;
  }
}

static void SoulLauncher_Die(SoulLauncher* p) {
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

static void SoulLauncher_OnHit(HitboxBody* body, Coords32* _, Coords32* __) {
  if (body->hitStatus & BODY_STATUS_HIT) {
    SoulLauncher* p = (SoulLauncher*)body->owner;
    IncWeaponUseCount(&gScore, WEAPON_ROD);
    if (p->work[1] == 0) (&p->props)->hasHit = TRUE;
  }
}

// 弾が当たる地形の属性, はしごは地形として扱わない
static u16 SoulLauncher_GetAttrAt(s32 x, s32 y) {
  TileAttr attr = Collision_GetAttrAt(x, y);
  if (attr == TILE_LADDER) attr = 0;
  return attr;
}
