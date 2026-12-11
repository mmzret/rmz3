#include "entity_pool.h"
#include "global.h"
#include "score.h"
#include "vfx.h"
#include "vfx/player.h"
#include "weapon.h"

static void ShieldSweep_Init(WeaponCommon* p);
static void ShieldSweep_Update(WeaponCommon* p);
static void ShieldSweep_Die(WeaponCommon* p);

const WeaponRoutine gShieldSweepRoutine = {
    [ENTITY_INIT] = (void*)ShieldSweep_Init,
    [ENTITY_UPDATE] = (void*)ShieldSweep_Update,
    [ENTITY_DIE] = (void*)ShieldSweep_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void MenuExit_ShieldSweep(WeaponCommon* p) {
  if (ZERO_B4((p->props).z)->unequippedWeapons & (1 << WEAPON_SHIELD)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

Entity* CreateShieldSweep(Player* z, Entity* q, u8 n) {
  u8 element;
  WeaponCommon* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4D(z).mainCopy == WEAPON_SHIELD) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SHIELD_SWEEP);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
      element = (ZERO_B4(z)->status).element;
      SetWeaponElement(0, element);
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_SHIELD_SWEEP);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
      element = (ZERO_B4(z)->status).element;
      SetWeaponElement(1, element);
    }
    (p->props).z = z;
    p->owner = q;
    p->work[0] = n, p->work[1] = 0;
  }
  return (void*)p;
}

static void ShieldSweep_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

static void ShieldSweep_Init(WeaponCommon* p) {
  Entity* q = p->owner;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  SetSpriteTableChara(p);
  p->flags |= FLIPABLE;
  p->flags |= DISPLAY;
  SET_FACING(p, (q->flags & X_FLIP) != 0);
  if (p->flags & X_FLIP) {
    UNK_COORD(p)->x = -PIXEL(6);
  } else {
    UNK_COORD(p)->x = PIXEL(6);
  }
  if (p->work[0] == 0) {
    SetSpriteAnimation(p, MOTION(CM141_SHIELD_SWEEP, 0));
    p->work[2] = 0;
  } else {
    SetSpriteAnimation(p, MOTION(CM141_SHIELD_SWEEP, 1));
    p->pos = q->pos;
  }
  HitboxBody_SetOnHit(ShieldSweep_OnHit, &p->body);
  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  ShieldSweep_Update(p);
}

// 床を這うシールドの足元に付いていき, 1 フレームおきに火花のパーティクルを出す, シールドが這うのをやめたら消える
static void ShieldSweep_Update(WeaponCommon* p) {
  Entity* q = p->owner;
  UpdateSpriteAnimation(p);
  if (p->work[0] == 0) {
    if ((q->mode[0] > ENTITY_UPDATE) || (q->mode[1] != 3)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    } else if (VELOCITY(q)->y == 0) {
      p->flags |= DISPLAY;
      p->pos.x = q->pos.x + UNK_COORD(p)->x;
      p->pos.y = q->pos.y + PIXEL(13);
      if (p->work[2]++ & 1) {
        if ((p->work[2] >> 1) & 1) {
          CreatePlayerVFX(&p->pos, PLAYER_VFX_ROCK, !((p->flags >> 4) & 1));
        } else {
          CreatePlayerVFX(&p->pos, PLAYER_VFX_ROCK_S, !((p->flags >> 4) & 1));
        }
      }
    } else {
      p->flags &= ~DISPLAY;
    }
  } else if (p->motion.state == ANIM_END) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    ShieldSweep_Die(p);
  }
}

static void ShieldSweep_Die(WeaponCommon* p) {
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

// 0x0803C40C
static void ShieldSweep_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_HIT) IncWeaponUseCount(&gScore, WEAPON_SHIELD);
}
