#include "entity_pool.h"
#include "global.h"
#include "hitbox.h"
#include "player.h"
#include "progress.h"
#include "projectile.h"
#include "sound.h"
#include "tile.h"
#include "vfx/battle.h"
#include "world.h"

// キャリビーG の ミサイル + そのミサイルを撃つ部分

static void CarrybeeGMissile_Init(Projectile* p);
static void CarrybeeGMissile_Update(Projectile* p);
static void CarrybeeGMissile_Die(Projectile* p);
static const ProjectileFunc sCarrybeeGMissileUpdates[2];
static const HitboxDef sCarrybeeGMissileHitboxDefs[3];

const ProjectileRoutine gCarrybeeGMissileRoutine = {
    [ENTITY_INIT] = (void*)CarrybeeGMissile_Init,
    [ENTITY_UPDATE] = (void*)CarrybeeGMissile_Update,
    [ENTITY_DIE] = (void*)CarrybeeGMissile_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteProjectile,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

static Projectile* unused_CreateCarrybeeGMissileLauncher(void* e, u8 kind) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_37);
    p->work[0] = kind, p->work[1] = 1;
    p->owner = e;
  }
  return p;
}

Projectile* CreateCarrybeeGMissile(Coords32* c, u8 kind) {
  Projectile* p = AllocEntityLast(gProjectileHeaderPtr);
  if (p != NULL) {
    INIT_PROJECTILE_ROUTINE(p, PROJ_37);
    p->work[0] = kind, p->work[1] = 0;
    p->pos.x = c->x, p->pos.y = c->y;
  }
  return p;
}

static void CarrybeeGMissile_Init(Projectile* p) {
  if (p->work[1] == 0) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sCarrybeeGMissileHitboxDefs[1], 4, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 0, p->mode[2] = 0, p->mode[3] = 0;
  } else if (p->work[1] == 1) {
    EnableSpriteAnimation_Normal(p);
    p->flags |= DISPLAY;
    p->flags |= FLIPABLE;
    INIT_BODY(p, &sCarrybeeGMissileHitboxDefs[0], 1, NULL);
    SET_PROJECTILE_ROUTINE(p, ENTITY_UPDATE);
    p->mode[1] = 1, p->mode[2] = 0, p->mode[3] = 0;
  }
  p->work[2] = 255;
  CarrybeeGMissile_Update(p);
}

static void CarrybeeGMissile_Update(Projectile* p) {
  if (IS_METTAUR) {
    p->flags &= ~DISPLAY;
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    CarrybeeGMissile_Die(p);
    return;
  }
  (sCarrybeeGMissileUpdates[p->mode[1]])(p);
}

static void CarrybeeGMissile_Die(Projectile* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  SET_PROJECTILE_ROUTINE(p, ENTITY_EXIT);
}

// 落ちて床で弾んでから噴射し, ゼロへ向きを変えながら追いかける, 撃たれるか地形に当たるか時間切れで爆発する
// 残差は追尾し直すときの速さの混ぜ方だけ, 原典は (vx * 192) >> 8 を << 6 と >> 8 のまま残し vx, vy を r6, r7 に置く, こちらは (vx * 3) >> 2 に畳まれる
// 試済: vx, vy を関数全体の変数に, 式を 1 つにまとめる形, 未: vx の定義が combine から見えなくなる書き方
NON_MATCH void CarrybeeGMissile_UpdateMissile(Projectile* p) {
#ifdef NONMATCHING_C
  u32* status = &(p->body).status;
  if (*status & BODY_STATUS_DEAD) {
    EXIT_BODY(p);
    PlaySound(SE_UNK_35);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if (*status & BODY_STATUS_HIT) {
    EXIT_BODY(p);
    PlaySound(SE_UNK_35);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else if (--p->work[2] == 0) {
    EXIT_BODY(p);
    CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
  } else {
    TileAttr attr = Collision_GetAttrAt(p->pos.x, p->pos.y);
    if ((attr != 0) && !(attr & TATTR_SOFT_PLATFORM)) {
      EXIT_BODY(p);
      CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &p->pos);
      SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
      return;
    }
    switch (p->mode[2]) {
      case 0: {
        SetSpriteAnimation(p, MOTION(OM111_ROCKET, 8));
        SET_FACING(p, FALSE);
        VELOCITY(p)->y = 0;
        p->work[2] = 255;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 1: {
        s32 dy;
        VELOCITY(p)->y += PIXEL(0.25);
        if (VELOCITY(p)->y > PIXEL(3.5)) {
          VELOCITY(p)->y = PIXEL(3.5);
        }
        p->pos.y += VELOCITY(p)->y;
        dy = Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(24));
        if (dy != 0) {
          p->pos.y += dy;
          p->mode[2]++;
        }
        UpdateSpriteAnimation(p);
        break;
      }
      case 2: {
        PlaySound(SE_UNK_64);
        VELOCITY(p)->x = 32;
        p->work[3] = 12;
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 3: {
        VELOCITY(p)->y -= 128;
        if (VELOCITY(p)->y < 0) {
          VELOCITY(p)->y = 0;
        }
        p->pos.y += VELOCITY(p)->y;
        p->pos.x += VELOCITY(p)->x;
        UpdateSpriteAnimation(p);
        if (p->work[3] % 3 == 0) {
          Coords32 c = p->pos;
          c.y += PIXEL(4);
          CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        }
        if (--p->work[3] == 0) {
          UNK_COORD(p)->x = VELOCITY(p)->x;
          UNK_COORD(p)->y = VELOCITY(p)->y;
          p->mode[2]++;
        }
        break;
      }
      case 4: {
        s32 len, y;
        SET_FACING(p, FALSE);
        p->work[3] = 13;
        VELOCITY(p)->x = pZero2->pos.x - p->pos.x;
        y = p->pos.y + PIXEL(16);
        VELOCITY(p)->y = pZero2->pos.y - y;
        len = Sqrt((VELOCITY(p)->x >> 2) * (VELOCITY(p)->x >> 2) + (VELOCITY(p)->y >> 2) * (VELOCITY(p)->y >> 2)) << 2;
        if (len != 0) {
          VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
          VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
        }
        UNK_COORD(p)->x = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(2));
        UNK_COORD(p)->y = Q8_MUL_FLOOR(VELOCITY(p)->y, PIXEL(2));
        if (UNK_COORD(p)->x > 0) {
          if (UNK_COORD(p)->y > 0) {
            if (VELOCITY(p)->y < 95) {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 6));
            } else if (VELOCITY(p)->y < 235) {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 5));
            } else {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 4));
            }
          } else {
            if (VELOCITY(p)->y > -95) {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 6));
            } else if (VELOCITY(p)->y > -235) {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 7));
            } else {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 0));
            }
          }
        } else {
          if (UNK_COORD(p)->y > 0) {
            if (VELOCITY(p)->y < 95) {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 2));
            } else if (VELOCITY(p)->y < 235) {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 3));
            } else {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 4));
            }
          } else {
            if (VELOCITY(p)->y > -95) {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 2));
            } else if (VELOCITY(p)->y > -235) {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 1));
            } else {
              SetSpriteAnimation(p, MOTION(OM111_ROCKET, 0));
            }
          }
        }
        p->mode[2]++;
        FALLTHROUGH;
      }
      case 5: {
        if (p->work[3] != 0) {
          if (--p->work[3] == 0) {
            if (!(pZero2->flags & DISPLAY)) {
              p->work[3] = 13;
            }
          }
        }
        if (p->work[3] == 0) {
          if (pZero2->flags & DISPLAY) {
            s32 len, y, vx, vy;
            p->work[3] = 13;
            VELOCITY(p)->x = pZero2->pos.x - p->pos.x;
            y = p->pos.y + PIXEL(16);
            VELOCITY(p)->y = pZero2->pos.y - y;
            len = Sqrt((VELOCITY(p)->x >> 2) * (VELOCITY(p)->x >> 2) + (VELOCITY(p)->y >> 2) * (VELOCITY(p)->y >> 2)) << 2;
            if (len != 0) {
              VELOCITY(p)->x = (VELOCITY(p)->x << 8) / len;
              VELOCITY(p)->y = (VELOCITY(p)->y << 8) / len;
            }
            vx = Q8_MUL_FLOOR(VELOCITY(p)->x, PIXEL(2));
            vy = Q8_MUL_FLOOR(VELOCITY(p)->y, PIXEL(2));
            UNK_COORD(p)->x = Q8_MUL_FLOOR(UNK_COORD(p)->x, Q8(0.25)) + Q8_MUL_FLOOR(vx, Q8(0.75));
            UNK_COORD(p)->y = Q8_MUL_FLOOR(UNK_COORD(p)->y, Q8(0.25)) + Q8_MUL_FLOOR(vy, Q8(0.75));
            if (UNK_COORD(p)->x > 0) {
              if (UNK_COORD(p)->y > 0) {
                if (VELOCITY(p)->y < 95) {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 6));
                } else if (VELOCITY(p)->y < 235) {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 5));
                } else {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 4));
                }
              } else {
                if (VELOCITY(p)->y > -95) {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 6));
                } else if (VELOCITY(p)->y > -235) {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 7));
                } else {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 0));
                }
              }
            } else {
              if (UNK_COORD(p)->y > 0) {
                if (VELOCITY(p)->y < 95) {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 2));
                } else if (VELOCITY(p)->y < 235) {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 3));
                } else {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 4));
                }
              } else {
                if (VELOCITY(p)->y > -95) {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 2));
                } else if (VELOCITY(p)->y > -235) {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 1));
                } else {
                  SetSpriteAnimation(p, MOTION(OM111_ROCKET, 0));
                }
              }
            }
          }
        }
        if (p->work[3] % 6 == 0) {
          Coords32 c = p->pos;
          c.y += PIXEL(4);
          CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        }
        p->pos.x += UNK_COORD(p)->x;
        p->pos.y += UNK_COORD(p)->y;
        UpdateSpriteAnimation(p);
        break;
      }
    }
  }
#else
  INCFUNC("asm/func/CarrybeeGMissile_UpdateMissile.inc");
#endif
}

// キャリビーG に付いて回る発射台, キャリビーG が倒れたら点滅する
static void CarrybeeGMissile_UpdateLauncher(Projectile* p) {
  if (p->owner->mode[0] > ENTITY_DIE) {
    EXIT_BODY(p);
    SET_PROJECTILE_ROUTINE(p, ENTITY_DIE);
    return;
  }
  switch (p->mode[2]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(OM110_CARRYBEE_G, 6));
      p->work[2] = 0;
      p->mode[2]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos = p->owner->pos;
      UpdateSpriteAnimation(p);
      if (p->owner->mode[0] >= ENTITY_DIE) {
        p->mode[2]++;
      }
      break;
    }
    case 2: {
      p->pos = p->owner->pos;
      if (++p->work[2] & 1) {
        p->flags |= DISPLAY;
      } else {
        p->flags &= ~DISPLAY;
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

void CarrybeeGMissile_UpdateMissile(Projectile* p);
static void CarrybeeGMissile_UpdateLauncher(Projectile* p);

static const ProjectileFunc sCarrybeeGMissileUpdates[2] = {
    CarrybeeGMissile_UpdateMissile,
    CarrybeeGMissile_UpdateLauncher,
};

static const HitboxDef sCarrybeeGMissileHitboxDefs[3] = {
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
     damage : 4,
     attr : {atk : {flags : ATKFLAG_IGNORE_GUARD}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
     range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ENEMY,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 1,
     remaining : 0,
     range : {PIXEL(0), PIXEL(0), PIXEL(10), PIXEL(10)},
     },
};
