#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "weapon.h"

// チャージしたリコイルロッドが敵に当たったときに飛び散る光の粒, 見た目だけで当たり判定はない
typedef struct {
  HITBOX_ENTITY_HDR;               // 0x00
  struct WeaponCommonProps props;  // 0xB4
} RodHitBurst;
static_assert(sizeof(RodHitBurst) == sizeof(Weapon));

static void RodHitBurst_Init(RodHitBurst*);
static void RodHitBurst_Update(RodHitBurst*);
static void RodHitBurst_Die(RodHitBurst*);

const WeaponRoutine gRodHitBurstRoutine = {
    [ENTITY_INIT] = (void*)RodHitBurst_Init,
    [ENTITY_UPDATE] = (void*)RodHitBurst_Update,
    [ENTITY_DIE] = (void*)RodHitBurst_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void RodHitBurst_MenuExit(RodHitBurst* p) {
  if (ZERO_B4((p->props).z)->unequippedWeapons & (1 << WEAPON_ROD)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

Entity* CreateRodHitBurst(Player* player, u8 n) {
  u8 element;
  RodHitBurst* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4D(player).mainCopy == WEAPON_ROD) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_ROD_HIT_BURST);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
      element = (ZERO_B4(player)->status).element;
      SetWeaponElement(0, element);
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_ROD_HIT_BURST);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
      element = (ZERO_B4(player)->status).element;
      SetWeaponElement(1, element);
    }
    (p->props).z = player;
    p->work[0] = n;
    p->work[1] = ++ZERO_B4(player)->rodHitBurstSerial;
  }
  return (void*)p;
}

static const s8 sRodHitBurstOffsetX[4] = {-22, -11, 3, 22};  // 0x083616CC, ゼロから見た出現位置の x (ピクセル, ゼロの向きで左右反転)

static const s8 sRodHitBurstOffsetY[4] = {-14, -40, 2, -13};  // 0x083616D0, 出現位置の y (ピクセル), なぜか添字はゼロの work[0]

static const u8 sRodHitBurstAngles[4] = {0x80, 0xC0, 0x40, 0x00};  // 0x083616D4, 飛ぶ向き (8bit 角度)

static const MotionID sRodHitBurstAnimations[4] = {
    MOTION(CM104_ROD_HIT_BURST, 0),
    MOTION(CM104_ROD_HIT_BURST, 1),
    MOTION(CM104_ROD_HIT_BURST, 1),
    MOTION(CM104_ROD_HIT_BURST, 0),
};  // 0x083616D8

// チャージロッドが当たった所から, 光の粒を n ごとの向きに飛ばす
static void RodHitBurst_Init(RodHitBurst* p) {
  u8 angle;
  Player* player = (p->props).z;

  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, sRodHitBurstAnimations[p->work[0]]);
  p->flags |= DISPLAY;
  SET_FACING(p, (player->flags & X_FLIP) != 0);

  if ((p->work[0] == 0) || (p->work[0] == 3)) {
    if (player->flags & X_FLIP) {
      angle = sRodHitBurstAngles[0] + 0x80;
    } else {
      angle = sRodHitBurstAngles[0];
    }
  } else {
    angle = sRodHitBurstAngles[p->work[0]];
  }

  if (player->flags & X_FLIP) {
    p->pos.x = player->pos.x - PIXEL(sRodHitBurstOffsetX[p->work[0]]);
  } else {
    p->pos.x = player->pos.x + PIXEL(sRodHitBurstOffsetX[p->work[0]]);
  }
  p->pos.y = player->pos.y + PIXEL(sRodHitBurstOffsetY[player->work[0]]);

  VELOCITY(p)->x = COS(angle) * 4;
  if (p->work[0] == 3) {
    VELOCITY(p)->x = -VELOCITY(p)->x;
    SET_FACING(p, (player->flags & X_FLIP) == 0);
  }
  VELOCITY(p)->y = SIN(angle) * 4;
  UNK_COORD(p)->x = VELOCITY(p)->x / 26;
  UNK_COORD(p)->y = VELOCITY(p)->y / 26;

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  RodHitBurst_Update(p);
}

static void RodHitBurst_Update(RodHitBurst* p) {
  // 後から同じものが出たら古い方は消える
  if (p->work[1] != ZERO_B4((p->props).z)->rodHitBurstSerial) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  UpdateSpriteAnimation(p);
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  VELOCITY(p)->x -= UNK_COORD(p)->x;
  VELOCITY(p)->y -= UNK_COORD(p)->y;
  if (IsSpriteAnimEnd(p)) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    RodHitBurst_Die(p);
  }
}

static void RodHitBurst_Die(RodHitBurst* p) {
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}
