#include "entity_pool.h"
#include "global.h"
#include "player.h"
#include "player/zero.h"
#include "sound.h"
#include "vfx.h"

// ゼロの武器チャージエフェクト(メイン、サブ両方)
typedef struct ZChargeEffect {
  ENTITY_HDR;      // 0x00
  ENTITY_SPRITE;   // 0x28
  s32 flashTimer;  // 0x74, 光る間隔を数える, メインとサブで揃える
  u8 charge;       // 0x78, 今のチャージ段階
  u8 _[11];        // 0x79, 不使用
} ZChargeEffect;
static_assert(sizeof(ZChargeEffect) == sizeof(VFX));

static const MotionID sChargeEffectMotions[2];
extern const s16 sChargeEffectXOffsets[6];
extern const s16 sChargeEffectYOffsets[6];

static void ChargeEffect_Init(ZChargeEffect*);
static void ChargeEffect_Update(ZChargeEffect*);
static void ChargeEffect_Die(ZChargeEffect*);

const VFXRoutine gChargeEffectRoutine = {
    [ENTITY_INIT] = (void*)ChargeEffect_Init,
    [ENTITY_UPDATE] = (void*)ChargeEffect_Update,
    [ENTITY_DIE] = (void*)ChargeEffect_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteVFX,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

ZChargeEffect* CreateChargeEffect(Player* player, ZChargeEffect* q, bool8 isSubWeapon) {
  ZChargeEffect* p = AllocEntityLast(gVFXHeaderPtr);
  if (p != NULL) {
    INIT_VFX_ROUTINE(p, VFX_Z_CHARGE);
    p->owner = (void*)player;
    p->link = (void*)q;
    p->work[0] = isSubWeapon, p->work[1] = 0;
  }
  return p;
}

static void ChargeEffect_Init(ZChargeEffect* p) {
  EnableSpriteAnimation_Normal(p);
  p->flags |= FLIPABLE;
  SET_FACING(p, FALSE);
  SET_VFX_ROUTINE(p, ENTITY_UPDATE);
  ChargeEffect_Update(p);
}

// Zero のチャージ段階に合わせて光り, メインとサブの 2 つで点滅とチャージ音の間隔を揃える
static void ChargeEffect_Update(ZChargeEffect* p) {
  Player* z = (Player*)p->owner;
  if (((z->body).hp == 0) || (z->mode[0] > ENTITY_DIE)) {
    SET_VFX_ROUTINE(p, ENTITY_DIE);
    ChargeEffect_Die(p);
    return;
  }

  p->charge = Zero_GetWeaponCharge(z, p->work[0]);
  if (z->mode[1] > 9) {
    p->flags &= ~DISPLAY;
    return;
  }
  p->flags |= DISPLAY;

  if (p->charge != 0) {
    if (p->mode[1] == 0) {
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, sChargeEffectMotions[p->work[0]]);
      p->flashTimer = 0;
      p->mode[1]++;
    }
    if (z->flags & X_FLIP) {
      p->pos.x = z->pos.x - sChargeEffectXOffsets[ZERO_B4(z)->bodyShape];
    } else {
      p->pos.x = z->pos.x + sChargeEffectXOffsets[ZERO_B4(z)->bodyShape];
    }
    p->pos.y = z->pos.y + sChargeEffectYOffsets[ZERO_B4(z)->bodyShape];
    if (p->charge == 2) {
      ForceEntityPalette(p, 15);
    } else {
      ForceEntityPalette(p, 14);
    }
    if (p->flashTimer != 0) p->flashTimer--;
    UpdateSpriteAnimation(p);
  } else {
    p->flags &= ~DISPLAY;
    p->mode[1] = 0;
  }

  if (p->work[0] == 1) {
    ZChargeEffect* q = (ZChargeEffect*)p->link;
    u8 charge;
    if (q->charge + p->charge != 0) {
      if (q->charge == p->charge) {
        if (p->flashTimer >= q->flashTimer) {
          q->flashTimer = p->flashTimer;
          charge = p->charge;
        } else {
          p->flashTimer = q->flashTimer;
          charge = q->charge;
        }
      } else if (q->charge > p->charge) {
        p->flashTimer = q->flashTimer;
        charge = q->charge;
      } else {
        q->flashTimer = p->flashTimer;
        charge = p->charge;
      }
      if (!((ZERO_B4(z)->input).raw & KEY_EVENT) && (p->flashTimer == 0)) {
        p->flashTimer = 24;
        q->flashTimer = 24;
        if (charge == 2) {
          PlaySound(SE_CHARGE_2);
        } else {
          PlaySound(SE_CHARGE_1);
        }
      }
    }
  }
}

static void ChargeEffect_Die(ZChargeEffect* p) { SET_VFX_ROUTINE(p, ENTITY_EXIT); }

static const MotionID sChargeEffectMotions[2] = {
    MOTION(OM000_COMMON_FX, 8),
    MOTION(OM000_COMMON_FX, 18),
};  // 0x0836DAB8

const s16 sChargeEffectXOffsets[6] = {PIXEL(-2), PIXEL(-8), PIXEL(0), PIXEL(-8), PIXEL(-2), PIXEL(-2)};

const s16 sChargeEffectYOffsets[6] = {PIXEL(-20), PIXEL(-12), PIXEL(-20), PIXEL(-12), PIXEL(-20), PIXEL(-20)};
