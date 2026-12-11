#include "camera.h"
#include "entity.h"
#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "motion.h"
#include "player.h"
#include "player/zero.h"
#include "quake.h"
#include "score.h"
#include "sound.h"
#include "stagerun.h"
#include "vfx.h"
#include "vfx/player.h"
#include "vm.h"
#include "weapon.h"
#include "world.h"

// Buster Bullet
#define BULLET_MOD_DEFAULT 0
#define BULLET_MOD_BLACK 1
#define BULLET_MOD_REALISTIC 2

typedef struct ZBuster {
  HITBOX_ENTITY_HDR;  // 0x00
  struct ZBusterProps {
    Player* z;      // 0xB4
    Coords32 c;     // 0xB8, ゼロの座標から見た発射位置
    u8 unk_c0;      // 0xC0
    u8 element;     // 0xC1
    u8 unk_c2;      // 0xC2
    u8 unk_c3;      // 0xC3
    u8 unk_c4[40];  // 0xC4
  } props;          // props (56bytes, offset: 0xB4..)
} ZBuster;
static_assert(sizeof(ZBuster) == sizeof(Weapon));

typedef void (*ZBusterFunc)(ZBuster*);

Entity* CreateReflectLaser(Player* z, Entity* leader, u8 n);
Weapon* CreateBurstShot(Player* z, Weapon* q, u8 n, s32 x, s32 y);
static bool8 ZBuster_IsBlocked(ZBuster* w);
static void ZBuster_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);
static void ZBuster_Update(ZBuster* w);
static u8 ZBuster_ShouldDelete(ZBuster* w);
static bool8 ZBuster_UpdateEmerging(ZBuster* p, const s16* steps);
static const MotionID sFullBulletMotions[4];

static const HitboxDef sBusterHitboxDefs[];

static const u8 sBusterElements[4];
static const s16 sBusterDespawnDistances[9];

// メニューを閉じたとき, 属性や EX スキルが変わって今の装備では出ない弾を消す
void ZBuster_MenuExit(ZBuster* p) {
  struct ZBusterProps* b = &p->props;
  Player* z = b->z;
  if (ZERO_B4(z)->unequippedWeapons & (1 << WEAPON_BUSTER)) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if (p->work[0] < BUSTER_FULL_CHARGE) return;

  if ((ZERO_B4(z)->status).element != b->element) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  switch (p->work[0]) {
    case BUSTER_FULL_CHARGE: {
      if ((ZERO_B4(z)->status).element == ELEMENT_NONE) {
        if ((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_ID_LASER)) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      } else if ((ZERO_B4(z)->status).element == ELEMENT_FLAME) {
        if ((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_ID_BURST)) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      } else if ((ZERO_B4(z)->status).element == ELEMENT_ICE) {
        if ((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_ID_BLIZZ)) {
          p->flags &= ~DISPLAY;
          p->flags &= ~FLIPABLE;
          EXIT_BODY(p);
          SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
        }
      }
      break;
    }
    case BUSTER_BURST_SHOT: {
      if (!(((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_ID_BURST)) >> EXSKILL_ID_BURST)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
    case BUSTER_BLIZZARD_ARROW: {
      if (!(((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_ID_BLIZZ)) >> EXSKILL_ID_BLIZZ)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

Weapon* CreateWeaponBuster(Player* z, Coords32* c, u8 kind, bool8 xflip, bool8 yflip) {
  ZBuster* p;

  KillAllWeapons(ZSaber_Delete);
  p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4D(z).mainCopy == WEAPON_BUSTER) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_Z_BUSTER);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
      SetWeaponElement(0, (ZERO_B4(z)->status).element);
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_Z_BUSTER);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
      SetWeaponElement(1, (ZERO_B4(z)->status).element);
    }
    (p->props).z = z;
    (p->props).c = *c;
    p->pos.x = z->pos.x + c->x;
    p->pos.y = z->pos.y + c->y;
    p->work[0] = kind, p->work[1] = 0;
    SET_FACING(p, xflip);
    SET_YFLIP(p, yflip);
    (&p->props)->element = (ZERO_B4(z)->status).element;
  }
  return (void*)p;
}

static void ZBuster_InitLemonBullet(ZBuster* p);
static void ZBuster_InitSemiBullet(ZBuster* p);
static void ZBuster_InitFullBullet(ZBuster* p);
static void ZBuster_InitReflectLaser(ZBuster* p);
static void ZBuster_InitBurstShot(ZBuster* p);
static void ZBuster_InitBlizzardArrow(ZBuster* p);

static void ZBuster_Init(ZBuster* p) {
  static const ZBusterFunc sInitalizer[BUSTER_KIND_COUNT] = {
      [BUSTER_LEMON] = ZBuster_InitLemonBullet,
      [BUSTER_SEMI_CHARGE] = ZBuster_InitSemiBullet,
      [BUSTER_FULL_CHARGE] = ZBuster_InitFullBullet,
      [BUSTER_REFLECT_LASER] = ZBuster_InitReflectLaser,
      [BUSTER_BURST_SHOT] = ZBuster_InitBurstShot,
      [BUSTER_BLIZZARD_ARROW] = ZBuster_InitBlizzardArrow,
  };

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  (sInitalizer[p->work[0]])(p);
  (&p->props)->unk_c0 = 0;
  (&p->props)->unk_c3 = 1;

  ZERO_B4((p->props).z)->bulletCount++;
  HitboxBody_SetOnHit(ZBuster_OnHit, &p->body);
  ZBuster_Update(p);
}

static void ZBuster_UpdateLemonBullet(ZBuster* p);
static void ZBuster_UpdateSemiBullet(ZBuster* p);
static void ZBuster_UpdateFullBullet(ZBuster* p);
static void ZBuster_UpdateReflectLaser(ZBuster* p);
static void ZBuster_UpdateBurstShot(ZBuster* p);
static void ZBuster_UpdateBlizzardArrow(ZBuster* p);

static void ZBuster_Update(ZBuster* p) {
  static const ZBusterFunc sBulletUpdates[BUSTER_KIND_COUNT] = {
      [BUSTER_LEMON] = ZBuster_UpdateLemonBullet,
      [BUSTER_SEMI_CHARGE] = ZBuster_UpdateSemiBullet,
      [BUSTER_FULL_CHARGE] = ZBuster_UpdateFullBullet,
      [BUSTER_REFLECT_LASER] = ZBuster_UpdateReflectLaser,
      [BUSTER_BURST_SHOT] = ZBuster_UpdateBurstShot,
      [BUSTER_BLIZZARD_ARROW] = ZBuster_UpdateBlizzardArrow,
  };

  if ((&p->props)->unk_c0 != 0) {
    if (p->work[0] == BUSTER_BLIZZARD_ARROW) {
      EXIT_BODY(p);
      (&p->props)->unk_c0 = 0;
      return;
    }

    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  (sBulletUpdates[p->work[0]])(p);
  UpdateSpriteAnimation(p);
}

static void ZBuster_Die(ZBuster* p) {
  EXIT_BODY(p);
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

static void ZBuster_Delete(ZBuster* p) {
  ZERO_B4((p->props).z)->bulletCount--;
  DeleteEntity((void*)p);
}

static const HitboxDef sLemonBulletHitboxDefs[2];

static void ZBuster_InitLemonBullet(ZBuster* p) {
  bool16 isVShot;
  u8 atk, element;
  Player* z = (p->props).z;

  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);

  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;

  {
    u8 bullet = gSystemSaveData.bullet;
    if (bullet == BULLET_MOD_REALISTIC) {
      SetSpriteAnimation(p, MOTION(CM133_LEMON, 2));
    } else if (bullet == BULLET_MOD_BLACK) {
      SetSpriteAnimation(p, MOTION(CM133_LEMON, 1));
    } else {
      SetSpriteAnimation(p, MOTION(CM133_LEMON, 0));
    }
  }

  PlaySound(SE_Z_BUSTER);

  element = (&p->props)->element;
  isVShot = FALSE;
  if (element == ELEMENT_THUNDER) {
    isVShot = ((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_ID_VSHOT)) >> EXSKILL_ID_VSHOT;
  }

  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = PIXEL(4.75);
    if (isVShot) {
      if (p->flags & Y_FLIP) {
        VELOCITY(p)->y = PIXEL(1.19);
      } else {
        VELOCITY(p)->y = -PIXEL(1.19);
      }
    } else {
      VELOCITY(p)->y = 0;
    }
  } else {
    VELOCITY(p)->x = -PIXEL(4.75);
    if (isVShot) {
      if (p->flags & Y_FLIP) {
        VELOCITY(p)->y = PIXEL(1.19);
      } else {
        VELOCITY(p)->y = -PIXEL(1.19);
      }
    } else {
      VELOCITY(p)->y = 0;
    }
  }

  INIT_BODY(p, &sBusterHitboxDefs[0], 1, NULL);

  // ダッシュ中に撃った弾は威力が 1 上がる
  if ((*(u32*)((&p->props)->z->mode) & 0xFFFF00) == GAMEMODE(0, ZERO_GROUND, GROUND_DASH, 0)) {
    atk = 3;
  } else {
    atk = 2;
  }
  atk = Zero_CalcBusterBonus(z) + atk;
  Hitbox_InitWeaponBody(&p->body, &sBusterHitboxDefs[0], atk, -1, -1, -1);
}

static void ZBuster_InitSemiBullet(ZBuster* p) {
  bool16 isVShot;
  u8 element;
  Player* z = (p->props).z;

  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);

  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM134_SEMI_CHARGE_SHOT_START, 0));
  PlaySound(SE_CHARGE_BUSTER);

  element = (&p->props)->element;
  isVShot = FALSE;
  if (element == ELEMENT_THUNDER) {
    isVShot = ((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_ID_VSHOT)) >> EXSKILL_ID_VSHOT;
  }

  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = PIXEL(6);
    if (isVShot) {
      if (p->flags & Y_FLIP) {
        VELOCITY(p)->y = PIXEL(1.5);
      } else {
        VELOCITY(p)->y = -PIXEL(1.5);
      }
    } else {
      VELOCITY(p)->y = 0;
    }
  } else {
    VELOCITY(p)->x = -PIXEL(6);
    if (isVShot) {
      if (p->flags & Y_FLIP) {
        VELOCITY(p)->y = PIXEL(1.5);
      } else {
        VELOCITY(p)->y = -PIXEL(1.5);
      }
    } else {
      VELOCITY(p)->y = 0;
    }
  }

  INIT_BODY(p, &sBusterHitboxDefs[2], 1, NULL);
  Hitbox_InitWeaponBody(&p->body, &sBusterHitboxDefs[2], (u8)(Zero_CalcBusterBonus(z) + 6), -1, -1, -1);
}

static void ZBuster_InitFullBullet(ZBuster* p) {
  bool16 isVShot;
  u8 element, atk;
  Player* z = (p->props).z;

  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);

  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM136_FULL_CHARGE_SHOT_START, 0));
  PlaySound(SE_CHARGE_BUSTER);

  element = (&p->props)->element;
  isVShot = FALSE;
  if (element == ELEMENT_THUNDER) {
    isVShot = ((ZERO_B4(z)->status).exSkill & (1 << EXSKILL_ID_VSHOT)) >> EXSKILL_ID_VSHOT;
  }

  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = PIXEL(7);
    if (isVShot) {
      if (p->flags & Y_FLIP) {
        VELOCITY(p)->y = PIXEL(1.75);
      } else {
        VELOCITY(p)->y = -PIXEL(1.75);
      }
    } else {
      VELOCITY(p)->y = 0;
    }
  } else {
    VELOCITY(p)->x = -PIXEL(7);
    if (isVShot) {
      if (p->flags & Y_FLIP) {
        VELOCITY(p)->y = PIXEL(1.75);
      } else {
        VELOCITY(p)->y = -PIXEL(1.75);
      }
    } else {
      VELOCITY(p)->y = 0;
    }
  }

  INIT_BODY(p, &sBusterHitboxDefs[4], 1, NULL);
  atk = Zero_CalcBusterBonus(z) + 12;
  if (isVShot) {
    Hitbox_InitWeaponBody(&p->body, &sBusterHitboxDefs[12], atk, sBusterElements[(&p->props)->element], -1, -1);
  } else {
    Hitbox_InitWeaponBody(&p->body, &sBusterHitboxDefs[4], atk, sBusterElements[(&p->props)->element], -1, -1);
  }
}

// リフレクトレーザーを撃つ, 最初の角度はゼロの laserAngle に残しておく
static void ZBuster_InitReflectLaser(ZBuster* p) {
  s32 dx;
  Player* z = (p->props).z;

  // 壁の中で撃ったときは押し出す
  if (Collision_GetAttrAt(p->pos.x, p->pos.y) != 0) {
    if (p->flags & X_FLIP) {
      dx = Collision_PushOutLeft(p->pos.x, p->pos.y);
      if (dx < 0) p->pos.x += dx;
    } else {
      dx = Collision_PushOutRight(p->pos.x, p->pos.y);
      if (dx > 0) p->pos.x += dx;
    }
  }

  p->work[2] = 0;
  EnableSpriteAnimation_Affine2(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM080_SEMI_BUSTER, 4));
  PlaySound(SE_REFLECT_LASER);

  if (p->flags & X_FLIP) {
    p->pos.x -= PIXEL(5);
    VELOCITY(p)->x = PIXEL(7);
    p->angle = 0x80;
    p->work[3] = 0;
    if ((ZERO_B4(z)->input).pad & PAD_UP) {
      (&z->mg)->buster.laserAngle = 0x60;
    } else {
      (&z->mg)->buster.laserAngle = 0xA0;
    }
  } else {
    p->pos.x += PIXEL(5);
    VELOCITY(p)->x = -PIXEL(7);
    p->angle = 0;
    if ((ZERO_B4(z)->input).pad & PAD_UP) {
      (&z->mg)->buster.laserAngle = 0x20;
    } else {
      (&z->mg)->buster.laserAngle = 0xE0;
    }
  }
  VELOCITY(p)->y = 0;
  SET_FACING(p, FALSE);
  p->spr.oam.priority = 2;
  p->renderPrio = 15;

  INIT_BODY(p, &sBusterHitboxDefs[6], 1, NULL);
  Hitbox_InitWeaponBody(&p->body, &sBusterHitboxDefs[6], (u8)(Zero_CalcBusterBonus(z) + 10), -1, -1, -1);
  CreateReflectLaser(z, (Entity*)p, 0);
}

static void ZBuster_InitBurstShot(ZBuster* p) {
  Player* z = (p->props).z;

  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);

  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM083_BURST_SHOT_FIREWORK, 3));
  PlaySound(SE_CHARGE_BUSTER);
  if (p->flags & X_FLIP) {
    VELOCITY(p)->x = PIXEL(6);
  } else {
    VELOCITY(p)->x = -PIXEL(6);
  }
  VELOCITY(p)->y = 0;
  p->work[2] = 0x14;

  INIT_BODY(p, &sBusterHitboxDefs[8], 1, NULL);
  Hitbox_InitWeaponBody(&p->body, &sBusterHitboxDefs[8], (u8)(Zero_CalcBusterBonus(z) + 6), ELEMENT_FLAME, ATKFLAG_ENCHANTABLE, -1);
}

static void ZBuster_InitBlizzardArrow(ZBuster* p) {
  Player* z = (p->props).z;

  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);

  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, MOTION(CM082_BLIZZ_ARROW, 0));
  PlaySound(SE_CHARGE_BUSTER);

  INIT_BODY(p, &sBusterHitboxDefs[10], 1, NULL);
  p->work[2] = 0;
  Hitbox_InitWeaponBody(&p->body, &sBusterHitboxDefs[10], (u8)(Zero_CalcBusterBonus(z) + 10), ELEMENT_ICE, -1, -1);
}

static void ZBuster_UpdateLemonBullet(ZBuster* p) {
  bool8 dir;
  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;

  if ((p->mode[1] == 0) && ZBuster_IsBlocked(p)) {  // 跳弾
    CreatePlayerVFX(&p->pos, PLAYER_VFX_RICOCHET, (p->flags >> 4) & 1);
    VELOCITY(p)->x = -VELOCITY(p)->x;
    if (dir = RANDOM(gRng) & 1, dir) {
      VELOCITY(p)->y = VELOCITY(p)->x;
    } else {
      VELOCITY(p)->y = -VELOCITY(p)->x;
    }
    PlaySound(SE_BLOCKED);
    EXIT_BODY(p);
    p->mode[1]++;
  }

  if (ZBuster_ShouldDelete(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
}

// 0x08037810
static void ZBuster_UpdateSemiBullet(ZBuster* p) {
  static const s16 sSemiBulletSteps[4] = {PIXEL(0), PIXEL(4), PIXEL(10), PIXEL(8)};  // 0x0835ee7c

  if (p->mode[1] == 0) {
    if (ZBuster_UpdateEmerging(p, sSemiBulletSteps)) {
      SetSpriteAnimation(p, MOTION(CM135_SEMI_CHARGE_SHOT, 0));
      p->mode[1]++;
    }
  } else {
    p->pos.x += VELOCITY(p)->x;
    p->pos.y += VELOCITY(p)->y;
  }

  if (ZBuster_IsBlocked(p)) {
    CreatePlayerVFX(&p->pos, PLAYER_VFX_RICOCHET, (p->flags >> 4) & 1);
    PlaySound(SE_BLOCKED);
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
  } else if (ZBuster_ShouldDelete(p)) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
  }
}

static void ZBuster_UpdateFullBullet(ZBuster* p) {
  static const s16 sFullBulletSteps[4] = {PIXEL(3), PIXEL(4), PIXEL(8), PIXEL(2)};

  if (p->mode[1] == 0) {
    if (ZBuster_UpdateEmerging(p, sFullBulletSteps)) {
      const MotionID* m = sFullBulletMotions;
      SetSpriteAnimation(p, m[(&p->props)->element]);
      p->mode[1]++;
    }
  } else {
    p->pos.x += VELOCITY(p)->x;
    p->pos.y += VELOCITY(p)->y;
  }

  if (ZBuster_IsBlocked(p)) {
    CreatePlayerVFX(&p->pos, PLAYER_VFX_RICOCHET, (p->flags >> 4) & 1);
    PlaySound(SE_BLOCKED);
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
  } else if (ZBuster_ShouldDelete(p)) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
  }
}

// 地形に当たると, 当たった面の傾きに合わせて向きを変えて反射する, 4 回反射すると消える
static void ZBuster_UpdateReflectLaser(ZBuster* p) {
  TileAttr attr;
  s32 dx, dy;
  u8 angle;
  Player* z = (p->props).z;

  p->pos.x += VELOCITY(p)->x;
  p->pos.y += VELOCITY(p)->y;
  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr != 0) {
    if (GetTileAttr(p->pos.x - VELOCITY(p)->x, p->pos.y - VELOCITY(p)->y) != 0) {
      attr = GetTileAttr(p->pos.x - VELOCITY(p)->x, p->pos.y - VELOCITY(p)->y);
    }
    if (attr == TILE_LADDER_FLOOR || attr == TILE_LADDER) {
      attr = 0;
    }
    attr &= 0xF;
    if (attr > 13) attr = 1;

    if (attr != 0) {
      // 4 回反射したら消える
      if (p->work[2] > 3) {
        SET_WEAPON_ROUTINE(p, ENTITY_DIE);
        p->pos.x -= VELOCITY(p)->x;
        p->pos.y -= VELOCITY(p)->y;
        return;
      }

      if (VELOCITY(p)->x > 0) {
        dx = Collision_PushOutLeft(p->pos.x, p->pos.y);
        if (dx == 1) dx = 0;
      } else {
        dx = Collision_PushOutRight(p->pos.x, p->pos.y);
        if (dx == -1) dx = 0;
      }
      if (VELOCITY(p)->y > 0) {
        dy = Collision_PushOutUp(p->pos.x, p->pos.y);
        if (dy == 1) dy = 0;
      } else {
        dy = Collision_PushOutDown(p->pos.x, p->pos.y);
        if (dy == -1) dy = 0;
      }
      if (abs(dy) == 1) dy = 0;
      if ((dx != 0) && (dy != 0)) {
        if (abs(dx) > abs(dy)) {
          dx = 0;
        } else {
          dy = 0;
        }
      }

      if (((gWorld.map.id & 0x7F) == ST_BASE) && (Camera_GetDistance(CAM, &p->pos) != 0)) {
        SET_WEAPON_ROUTINE(p, ENTITY_DIE);
        return;
      }

      if ((abs(dx) > PIXEL(7)) || (abs(dy) > PIXEL(7))) {
        p->work[3] += 0x80;
        dx = -VELOCITY(p)->x;
        dy = -VELOCITY(p)->y;
      } else if (p->work[2] == 0) {
        if (VELOCITY(p)->x < 0) {
          if (attr > 9) {
            p->work[3] = 0xEC - p->work[3];
          } else if (attr > 7) {
            p->work[3] = 0xDA - p->work[3];
          } else {
            p->work[3] = (&z->mg)->buster.laserAngle;
          }
        } else {
          if ((attr > 7) || (attr == 1)) {
            p->work[3] = (&z->mg)->buster.laserAngle;
          } else if (attr > 3) {
            p->work[3] = 0x14 - p->work[3];
          } else {
            p->work[3] = 0x26 - p->work[3];
          }
        }
      } else {
        if (VELOCITY(p)->x < 0) {
          if (attr > 9) {
            p->work[3] = 0xEC - p->work[3];
          } else if (attr > 7) {
            p->work[3] = 0xDA - p->work[3];
          } else if (abs(dx) > abs(dy)) {
            p->work[3] = 0x80 - p->work[3];
          } else {
            p->work[3] = -p->work[3];
          }
        } else {
          if ((attr > 7) || (attr == 1)) {
            if (abs(dx) > abs(dy)) {
              p->work[3] = 0x80 - p->work[3];
            } else {
              p->work[3] = -p->work[3];
            }
          } else if (attr > 3) {
            p->work[3] = 0x14 - p->work[3];
          } else {
            p->work[3] = 0x26 - p->work[3];
          }
        }
      }

      angle = 0x80 - p->work[3];
      p->angle = angle;
      angle += 0x80;
      VELOCITY(p)->x = COS(angle) * 7;
      VELOCITY(p)->y = SIN(angle) * 7;
      p->pos.x += dx;
      p->pos.y += dy;
      p->work[2]++;
    }
  }

  if (ZBuster_IsBlocked(p)) {
    CreatePlayerVFX(&p->pos, PLAYER_VFX_RICOCHET, (p->flags >> 4) & 1);
    PlaySound(SE_BLOCKED);
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
  } else if (Camera_GetDistance(CAM, &p->pos) > sBusterDespawnDistances[p->work[0]]) {
    SET_WEAPON_ROUTINE(p, ENTITY_DIE);
  }
}

// バーストショット, まっすぐ飛び, 何かに当たるか時間切れで止まると, 角度を回しながら炎の弾を撒いて炸裂する
// 残差は 1 発目の RANDOM & 1 で定数 1 を r9 から読み直す 1 命令 (原典は直前の r0 をそのまま使う) と, それに伴う ldrsh の添字レジスタ
// Tier A (比較の左右, MOTION_VALUE のローカル化で 1 か所解消), Tier C (ローカルの宣言順, 向きを u8 ローカルに置く) は試済, 未: per-TU フラグ
NON_MATCH static void ZBuster_UpdateBurstShot(ZBuster* p) {
#ifdef NONMATCHING_C
  if (p->mode[1] == 0) {
    u8 hit;
    MotionID m = MOTION_VALUE(p);

    if ((m == MOTION(CM083_BURST_SHOT_FIREWORK, 3)) && IsSpriteAnimEnd(p)) {
      SetSpriteAnimation(p, MOTION(CM081_BURST_SHOT, 0));
    }
    p->pos.x += VELOCITY(p)->x;

    hit = ZBuster_ShouldDelete(p);
    if (hit == 2) {
      SET_WEAPON_ROUTINE(p, ENTITY_DIE);
      return;
    }
    if (ZBuster_IsBlocked(p)) {
      CreatePlayerVFX(&p->pos, PLAYER_VFX_RICOCHET, (p->flags >> 4) & 1);
      PlaySound(SE_BLOCKED);
      hit = 1;
    }

    // 何かに当たるか時間切れで止まって炸裂する
    if (hit || (--p->work[2] == 0xFF) || ((p->body).status & BODY_STATUS_HIT)) {
      p->mode[1]++;
      VELOCITY(p)->x = 0;
      p->work[2] = RANDOM(gRng);
      p->work[3] = 0;
      p->flags &= ~DISPLAY;
      EXIT_BODY(p);
    }
  } else {
    Player* z = (p->props).z;
    u8 angle = p->work[2];
    s32 speed = VELOCITY(p)->x;

    // 反対向きの 2 発ずつ, 角度を回しながら炎の弾を撒く
    PlaySound(SE_FLOPPER_EXPLODE);
    CreateBurstShot(z, (Weapon*)p, RANDOM(gRng) & 1, Q8_MUL_FLOOR(speed, COS(angle)), Q8_MUL_FLOOR(speed, SIN(angle)));
    angle = p->work[2] + 0x80;
    CreateBurstShot(z, (Weapon*)p, RANDOM(gRng) & 1, Q8_MUL_FLOOR(speed, COS(angle)), Q8_MUL_FLOOR(speed, SIN(angle)));
    VELOCITY(p)->x += PIXEL(1.5);
    p->work[2] += 0x20 + (RANDOM(gRng) & 0xF);
    if (p->work[3]++ > 15) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
  }
#else
  INCFUNC("asm/func/ZBuster_UpdateBurstShot.inc");
#endif
}

static void ZBuster_UpdateBlizzardArrow(ZBuster* p) {
  Player* z = (p->props).z;
  switch (p->mode[1]) {
    case 0: {
      if (p->motion.state == ANIM_NEXT_GOTO) {
        p->work[2]++;
        if (p->work[2] > 4) {
          p->mode[1]++;
          break;
        }
        if (p->work[2] > 1) {
          CreateBlizzardArrow(z, &p->pos, p->work[2] - 2, (p->flags >> 4) & 1);
        }
      }
      break;
    }

    case 1: {
      SetSpriteAnimation(p, MOTION(CM082_BLIZZ_ARROW, 1));
      p->work[2] = 0;
      p->mode[1]++;
      break;
    }

    case 2: {
      if (IsSpriteAnimEnd(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
      break;
    }
  }
}

// 0x08037ED8
static u8 ZBuster_ShouldDelete(ZBuster* p) {
  struct ZBusterProps* b = &((ZBuster*)p)->props;
  Player* z = b->z;
  TileAttr attr;
  if (b->unk_c3 != 0) {
    b->unk_c3--;
    return 0;
  }
  attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
  if (attr == TILE_LADDER_FLOOR || attr == TILE_LADDER) {
    attr = 0;
  }
  if (attr & TATTR_SOFT_PLATFORM) {
    attr = 0;
  }
  if (attr & 0xF) {
    CreatePlayerVFX(&p->pos, PLAYER_VFX_WALL_HIT, (p->flags & X_FLIP) != 0);
    return 1;
  }
  if ((z->body).status & BODY_STATUS_HIT_NO_DAMAGE) {
    return 1;
  }
  if (Camera_GetDistance(CAM, &p->pos) > sBusterDespawnDistances[p->work[0]]) {
    return 2;
  }
  return 0;
}

// チャージ弾が銃口から出てくる間, 位置をゼロに合わせてコマごとに前へずらし, 出終わったら TRUE を返す
// ゼロが振り向いたらそれ以降はゼロから離れる (mode[2])
static bool8 ZBuster_UpdateEmerging(ZBuster* p, const s16* steps) {
  struct ZBusterProps* b = &p->props;
  Player* z = b->z;
  bool8 done = FALSE;
  u8 i = p->motion.cmdIdx;

  if ((((z->flags & X_FLIP) == 0) != ((p->flags & X_FLIP) != 0)) && (p->mode[2] == 0)) {
    p->pos.x = z->pos.x + b->c.x;
    if (p->motion.duration < 2) {
      i++;
      if (i > 3) done = TRUE;
    }
    if (p->flags & X_FLIP) {
      for (; i != 0; i--) p->pos.x += steps[i];
    } else {
      for (; i != 0; i--) p->pos.x -= steps[i];
    }
  } else {
    p->mode[2] = 1;
    if (p->motion.duration < 2) {
      if (p->flags & X_FLIP) {
        p->pos.x += steps[i];
      } else {
        p->pos.x -= steps[i];
      }
      if (i + 1 > 3) done = TRUE;
    }
  }
  return done;
}

// 0x08038070
static void ZBuster_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_HIT) {
    ZBuster* p = (ZBuster*)body->owner;

    IncWeaponUseCount(&gScore, WEAPON_BUSTER);
    if (!(body->opponent->status & BODY_STATUS_DEAD) || (p->work[0] == BUSTER_LEMON)) {
      if (p->work[0] != BUSTER_BURST_SHOT) (&p->props)->unk_c0 = 1;
    }
  }
}

// 弾丸がブロックされたか(硬いものにあたって弾かれたか)
static bool8 ZBuster_IsBlocked(ZBuster* p) {
  u32 status = (p->body).status;
  if (status & BODY_STATUS_BLOCKED) return TRUE;
  return FALSE;
}

// カメラからこの距離より離れた弾は消える, 添字は work[0] (ZBusterKind), 6..8 は ZBusterKind にない
static const s16 sBusterDespawnDistances[9] = {
    PIXEL(4),
    PIXEL(36),
    PIXEL(40),
    PIXEL(64),
    PIXEL(40),
    PIXEL(40),
    PIXEL(40),
    PIXEL(40),
    PIXEL(40),
};

static const u8 sBusterElements[4] = {0, 1, 2, 3};

static const HitboxDef sBusterHitboxDefs[14] = {
    // Lemon
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 2,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(8), PIXEL(8)},
     },
    // Semi charge
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {flags : ATKFLAG_B0, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_B0},
     range : {PIXEL(2), PIXEL(0), PIXEL(18), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(2), PIXEL(0), PIXEL(18), PIXEL(16)},
     },
    // Full charge
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(6), PIXEL(0), PIXEL(24), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(6), PIXEL(0), PIXEL(24), PIXEL(20)},
     },
    // Laser shot
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_LASER_SHOT, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_LASER_SHOT},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    // Burst shot
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_BURST_SHOT, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_BURST_SHOT},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    // Blizzard arrow
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_BLIZZARD_ARROW, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_BLIZZARD_ARROW},
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
     },
    // VShot
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(6), PIXEL(0), PIXEL(24), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(6), PIXEL(0), PIXEL(24), PIXEL(20)},
     },
};  // 0x0835EEA4

const WeaponRoutine gBusterRoutine = {
    [ENTITY_INIT] = (void*)ZBuster_Init,
    [ENTITY_UPDATE] = (void*)ZBuster_Update,
    [ENTITY_DIE] = (void*)ZBuster_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)ZBuster_Delete,
};

static const MotionID sFullBulletMotions[4] = {
    [ELEMENT_NONE] = MOTION(CM137_FULL_CHARGE_SHOT, 0),
    [ELEMENT_THUNDER] = MOTION(CM138_FULL_CHARGE_SHOT_THUNDER, 0),
    [ELEMENT_FLAME] = MOTION(CM139_FULL_CHARGE_SHOT_FLAME, 0),
    [ELEMENT_ICE] = MOTION(CM140_FULL_CHARGE_SHOT_ICE, 0),
};
