#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "score.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/player.h"
#include "weapon.h"

typedef struct {
  HITBOX_ENTITY_HDR;   // 0x00
  Coords32 pieces[2];  // 0xB4, 地形に刺さって割れたあとの 2 つの破片の位置, 速度は d と unk_coord
  u8 unk_c4[40];       // 0xC4
} BlizzardArrow;
static_assert(sizeof(BlizzardArrow) == sizeof(Weapon));

static const HitboxDef sBlizzardArrowHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_BLIZZARD_ARROW, element : ELEMENT_ICE, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_BLIZZARD_ARROW},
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
};  // 0x083615E0

void BlizzardArrow_Init(BlizzardArrow* p);
void BlizzardArrow_Update(BlizzardArrow* p);
void BlizzardArrow_Die(BlizzardArrow* p);
static void BlizzardArrow_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

const WeaponRoutine gBlizzardArrowRoutine = {
    [ENTITY_INIT] = (void*)BlizzardArrow_Init,
    [ENTITY_UPDATE] = (void*)BlizzardArrow_Update,
    [ENTITY_DIE] = (void*)BlizzardArrow_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

void BlizzardArrow_MenuExit(BlizzardArrow* p) {
  Player* z = (Player*)p->owner;
  if ((ZERO_B4(z)->status).element != ELEMENT_ICE) {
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

static const s32 sBlizzardArrowYOffsets[3] = {PIXEL(0), -PIXEL(4), PIXEL(4)};  // 0x08361624

Weapon* CreateBlizzardArrow(Player* z, Coords32* c, u8 n, bool8 xflip) {
  Weapon* p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4(z)->mainCopy == WEAPON_BUSTER) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_BLIZZARD_ARROW);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_BLIZZARD_ARROW);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
    }
    p->owner = (Entity*)z;
    SET_FACING(p, xflip);
    p->pos = *c;
    p->work[0] = n, p->work[1] = 0;
  }
  return p;
}

void BlizzardArrow_Init(BlizzardArrow* p) {
  Player* z = (Player*)p->owner;
  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM082_BLIZZ_ARROW, 2));
  if (p->flags & X_FLIP) {
    p->pos.x += PIXEL(13);
  } else {
    p->pos.x -= PIXEL(13);
  }
  VELOCITY(p)->y = sBlizzardArrowYOffsets[p->work[0]];
  UNK_COORD(p)->y = -(VELOCITY(p)->y / 8);
  p->work[3] = 0;
  INIT_BODY(p, &sBlizzardArrowHitboxDefs[0], 1, NULL);
  Hitbox_InitWeaponBody(&p->body, &sBlizzardArrowHitboxDefs[0], (u8)(Zero_CalcBusterBonus(z) + 4), -1, -1, p->work[0] + 2);
  HitboxBody_SetOnHit(BlizzardArrow_OnHit, &p->body);
  BlizzardArrow_Update(p);
}

// 上下に広がってから前へ加速して飛び, 地形に刺さるか弾かれたら 2 つに割れて落ちる
void BlizzardArrow_Update(BlizzardArrow* p) {
  if (p->work[3]) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
    BlizzardArrow_Die(p);
    return;
  }
  switch (p->mode[1]) {
    case 0: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += UNK_COORD(p)->y;
      p->pos.y += VELOCITY(p)->y;
      if ((p->motion).cmdIdx > 1) {
        VELOCITY(p)->x = 0;
        UNK_COORD(p)->x = PIXEL(0.5);
        p->mode[1]++;
      }
      break;
    }
    case 1: {
      TileAttr attr;
      UpdateSpriteAnimation(p);
      if (p->flags & X_FLIP) {
        if (VELOCITY(p)->x < PIXEL(7)) VELOCITY(p)->x += UNK_COORD(p)->x;
      } else {
        if (VELOCITY(p)->x > -PIXEL(7)) VELOCITY(p)->x -= UNK_COORD(p)->x;
      }
      p->pos.x += VELOCITY(p)->x;
      attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
      if (attr != 0) {
        if (attr & TATTR_SOFT_PLATFORM) attr = 0;
        if (attr & 0xF) {
          p->mode[1]++;
          break;
        }
      }
      if ((p->body).status & BODY_STATUS_BLOCKED) {
        CreatePlayerVFX(&p->pos, PLAYER_VFX_RICOCHET, (p->flags >> 4) & 1);
        PlaySound(SE_BLOCKED);
        p->mode[1]++;
      } else if (Camera_GetDistance(CAM, &p->pos) > PIXEL(40)) {
        SET_WEAPON_ROUTINE(p, ENTITY_DIE);
        BlizzardArrow_Die(p);
      }
      break;
    }
    case 2: {
      if (RANDOM(gRng) & 1) {
        SetSpriteAnimation(p, MOTION(CM082_BLIZZ_ARROW, 3));
      } else {
        SetSpriteAnimation(p, MOTION(CM082_BLIZZ_ARROW, 4));
      }
      EXIT_BODY(p);
      p->pieces[0] = p->pos;
      p->pieces[1] = p->pos;
      if (p->flags & X_FLIP) {
        VELOCITY(p)->x = -((RANDOM(gRng) & 0x1FF) + 0x80);
        UNK_COORD(p)->x = -((RANDOM(gRng) & 0x1FF) + 0x80);
      } else {
        VELOCITY(p)->x = (RANDOM(gRng) & 0x1FF) + 0x80;
        UNK_COORD(p)->x = (RANDOM(gRng) & 0x1FF) + 0x80;
      }
      VELOCITY(p)->y = -(((RANDOM(gRng) & 0xF) + 8) << 6);
      UNK_COORD(p)->y = -(((RANDOM(gRng) & 0xF) + 8) << 6);
      SET_FACING(p, RANDOM(gRng) & 1);
      SET_YFLIP(p, RANDOM(gRng) & 1);
      p->work[2] = 64;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      {
        Coords32* pieces = p->pieces;
        pieces[0].x += VELOCITY(p)->x;
        pieces[0].y += VELOCITY(p)->y;
        pieces[1].x += UNK_COORD(p)->x;
        pieces[1].y += UNK_COORD(p)->y;
      }
      VELOCITY(p)->y += PIXEL(0.25);
      UNK_COORD(p)->y += 64;
      if (--p->work[2] != 0) {
        if (p->work[2] & 1) {
          p->pos = p->pieces[0];
        } else {
          p->pos = p->pieces[1];
        }
      } else {
        SET_WEAPON_ROUTINE(p, ENTITY_DIE);
        BlizzardArrow_Die(p);
      }
      break;
    }
  }
}

void BlizzardArrow_Die(BlizzardArrow* p) {
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

// 当たったらバスターの使用回数を数え, 相手が倒れなかったとき (真ん中の矢は倒しても) 消える
static void BlizzardArrow_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_HIT) {
    BlizzardArrow* p = (BlizzardArrow*)body->owner;
    IncWeaponUseCount(&gScore, WEAPON_BUSTER);
    if (!(body->opponent->status & BODY_STATUS_DEAD) || (p->work[0] == 0)) p->work[3] = 1;
  }
}
