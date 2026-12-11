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

typedef struct ZSaber {
  HITBOX_ENTITY_HDR;
  // props (56bytes, offset: 0xB4..)
  struct ZSaberProps {
    Player* z;      // 0xB4
    u8 props[8];    // 0xB8
    u8 element;     // 0xC0
    u8 atk;         // 0xC1
    u8 nature;      // 0xC2
    bool8 unk;      // 0xC3
    u8 unk_c4[40];  // 0xC4
  } props;
} ZSaber;
static_assert(sizeof(ZSaber) == sizeof(Weapon));

typedef void (*ZSaberFunc)(ZSaber*);

static const u8 gSaberElements[4];
static const HitboxDef gSaberGeneralHitboxDefs[2];
static const HitboxDef* const* const gSaberHitboxDefs[25];

static const bool8 gIlethasables[25];
static const ZSaberFunc sSaberActions[SABER_ACTION_COUNT];
static const MotionID sSaberMotions[SABER_ACTION_COUNT];
static const SoundID sSaberSEs[SABER_ACTION_COUNT];
static const u8 sSaberDamages[SABER_ACTION_COUNT];
static const HitboxDef* const sSaberAirHitbox[7];

static void ZSaber_Update(ZSaber* p);

static void ZSaber_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2);

void ZSaber_Delete(Weapon* p) {
  if (p->id == WEAPON_MOVE_Z_SABER) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  }
}

// 残差は else 側の id=1 の movs と gWeaponFnTable の ldr の順番が逆なだけ
// 兄弟 (CreateWeaponRod/ShieldGuard/ShieldFly/Buster) と同じ形, 分岐の反転, element ローカルの有無と位置, -> 表記も試済, 兄弟は全て ldr が先
// INIT_ENTITY_ROUTINE の頭で id を u8 の局所変数に取る (static inline の引数に相当) と命令列は一致するが, 共有マクロをそう変えると 278 個のオブジェクトが崩れる, saber だけがそうなる自然な理由は未発見
NON_MATCH Weapon* CreateWeaponSaber(Player* z, u8 action) {
#ifdef NONMATCHING_C
  ZSaber* p;
  u8 element;

  KillAllWeapons(ZSaber_Delete);
  p = AllocEntityLast(gWeaponHeaderPtr);
  if (p != NULL) {
    if (ZERO_B4D(z).mainCopy == WEAPON_SABER) {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_Z_SABER);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[0], p->palID = gWeaponPalIDs[0];
      element = gSaberElements[(ZERO_B4(z)->status).element];
      SetWeaponElement(0, element);
    } else {
      INIT_WEAPON_ROUTINE(p, WEAPON_MOVE_Z_SABER);
      p->flags2 &= ~ENTITY_FLAGS2_B6;
      p->renderPrio = 16;
      p->tileNum = gWeaponTileNum[1], p->palID = gWeaponPalIDs[1];
      element = gSaberElements[(ZERO_B4(z)->status).element];
      SetWeaponElement(1, element);
    }
    ZERO_B4D(z).saberAction = action;
    (p->props).z = z;
    p->work[0] = action, p->work[1] = (ZERO_B4(z)->status).element;
  }
  return (void*)p;
#else
  INCFUNC("asm/func/CreateWeaponSaber.inc");
#endif
}

static void ZSaber_Init(ZSaber* p) {
  const HitboxDef* collisions;
  Player* z = (p->props).z;

  SET_WEAPON_ROUTINE(p, ENTITY_UPDATE);
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  SetSpriteAnimation(p, sSaberMotions[p->work[0]]);
  collisions = gSaberHitboxDefs[p->work[0]][0];
  INIT_BODY(p, collisions, 1, NULL);

  if (sSaberSEs[p->work[0]] != MUS_DUMMY) {
    if (p->work[0] == SABER_ZANEIDAN) {
      if (ZERO_B4(z)->tripleSlashCounter != 0) {
        PlaySound(SE_SLASH_UP);  // Saber wave by Cottus
      } else {
        PlaySound(sSaberSEs[p->work[0]]);  // Saber blade (EXSkill)
      }
    } else {
      PlaySound(sSaberSEs[p->work[0]]);
    }
  }

  // ザンエイダン, 三段斬りの途中から出したときは斬撃波を, それ以外は投げる刃を出す
  if (p->work[0] == SABER_ZANEIDAN) {
    Player* owner = (&p->props)->z;
    if (ZERO_B4(owner)->tripleSlashCounter != 0) {
      CreateSaberWave(owner, (void*)p, FALSE);
    } else if ((ZERO_B4(owner)->status).element == ELEMENT_ICE) {
      CreateThrowBlade(owner, (void*)p, TRUE);
    } else {
      CreateThrowBlade(owner, (void*)p, FALSE);
    }
  }

  if ((p->work[0] != SABER_TENRETUJIN) && (p->work[0] != SABER_TENRETUJIN_2) && (p->work[0] != SABER_SMASH) && (collisions->attr.atk.flags & ATKFLAG_ENCHANTABLE)) {
    (&p->props)->element = gSaberElements[p->work[1]];
  } else {
    (&p->props)->element = gSaberElements[0];
  }
  (&p->props)->atk = sSaberDamages[p->work[0]];
  (&p->props)->atk += Zero_CalcSaberBonus(z);
  if (Zero_IsElfUsed(z, ELF_ILETHAS) && gIlethasables[p->work[0]]) {
    (&p->props)->nature = collisions->attr.atk.flags | ATKFLAG_CANCEL;
  } else {
    (&p->props)->nature = collisions->attr.atk.flags;
  }
  if (p->work[0] == SABER_TENRETUJIN_FIRE_2) {
    (&p->props)->element = gSaberElements[p->work[1]];
    (&p->props)->nature |= ATKFLAG_ENCHANTABLE;
  }
  Hitbox_InitWeaponBody(&p->body, collisions, (&p->props)->atk, (&p->props)->element, (&p->props)->nature, -1);
  p->work[2] = 0;
  (&p->props)->unk = TRUE;
  HitboxBody_SetOnHit(ZSaber_OnHit, &p->body);
  ZSaber_Update(p);
}

static void ZSaber_Update(ZSaber* p) {
  struct ZSaberProps* b4 = &p->props;
  Player* z = b4->z;

  if (p->work[0] != ZERO_B4(z)->saberAction) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if (b4->unk && ((p->body).status & BODY_STATUS_BLOCKED)) {
    PlaySound(SE_BLOCKED);
    b4->unk = FALSE;
  }

  // 壁斬りの途中でゼロが壁から離れたら, セイバーは逆向きにする
  if (p->work[0] == SABER_WALL) {
    if (z->mode[1] == ZERO_WALL) {
      SET_FACING(p, (z->flags & X_FLIP) != 0);
    } else {
      SET_FACING(p, (z->flags & X_FLIP) == 0);
    }
  } else {
    SET_FACING(p, (z->flags & X_FLIP) != 0);
  }

  p->pos.x = z->pos.x;
  p->pos.y = z->pos.y;

  (sSaberActions[p->work[0]])(p);
}

static void ZSaber_Die(ZSaber* p) {
  p->flags &= ~DISPLAY;
  SET_WEAPON_ROUTINE(p, ENTITY_EXIT);
}

static void ZSaber_OnHit(HitboxBody* body, Coords32* r1, Coords32* r2) {
  if (body->hitStatus & BODY_STATUS_HIT) IncWeaponUseCount(&gScore, WEAPON_SABER);
}

static void ZSaber_TripleSlash(ZSaber* p) {
  UpdateSpriteAnimation(p);

  {
    HitboxBody* body = &p->body;
    const HitboxDef* collisions = (gSaberHitboxDefs[p->work[0]])[(p->motion.cmdIdx)];
    Hitbox_InitWeaponBody(body, collisions, (&p->props)->atk, (&p->props)->element, (&p->props)->nature, -1);
  }

  if (IsSpriteAnimEnd(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
}

static void ZSaber_AirSlash(ZSaber* p) {
  Player* z = (p->props).z;

  // ゼロが空中斬りを最初からやり直したら, この斬撃は消える
  if (p->mode[1] != 0) {
    MotionID m = MOTION_VALUE(z);
    if ((m == MOTION(CM025_ZERO_SABER_AIR, 0)) && (z->motion.cmdIdx == 0)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
  }

  // 最初の 2 フレームは表示しない
  if (p->mode[1] == 0) {
    if (p->work[2] > 1) {
      p->flags |= DISPLAY;
      p->mode[1]++;
    } else {
      Hitbox_SetDefs(&p->body, gSaberGeneralHitboxDefs);
      p->flags &= ~DISPLAY;
      p->work[2]++;
    }
  }

  if (p->mode[1] == 1) {
    UpdateSpriteAnimation(p);
    if (p->motion.cmdIdx > 3) {
      MotionID m = MOTION_VALUE(z);
      if (m != MOTION(CM025_ZERO_SABER_AIR, 0)) {
        p->mode[1]++;
      } else {
        (&p->props)->atk = 10;
        (&p->props)->atk += Zero_CalcSaberBonus(z);
        (&p->props)->element = gSaberElements[0];
      }
    }
    Hitbox_InitWeaponBody(&p->body, gSaberHitboxDefs[p->work[0]][p->motion.cmdIdx], (&p->props)->atk, (&p->props)->element, (&p->props)->nature, -1);
    return;
  }

  if (p->mode[1] == 2) {
    if (p->mode[2] == 0) {
      SetSpriteAnimation(p, MOTION(CM098_SABER_CHARGE, 1));
      Hitbox_SetDefs(&p->body, gSaberGeneralHitboxDefs);
      p->mode[2]++;
    }
    UpdateSpriteAnimation(p);
    if (IsSpriteAnimEnd(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
  }
}

static void ZSaber_ChargeAttack(ZSaber* p) {
  struct ZSaberProps* b4 = &p->props;
  Player* z = b4->z;

  if (p->mode[2] == 0) {
    u8 action = ZERO_B4(z)->chargeSaber + SABER_CHARGE - 1;
    MotionID m, cur;

    if (ZERO_B4(z)->chargeSaber == 0) {
      SET_WEAPON_ROUTINE(p, ENTITY_DIE);
      return;
    }

    // ゼロのチャージ斬りの種類が変わったら, 今のコマのままモーションを差し替える
    m = sSaberMotions[action];
    cur = MOTION_VALUE(p);
    if (m != cur) {
      if ((m == MOTION(CM098_SABER_CHARGE, 2)) && (p->motion.cmdIdx > 6)) {
        GotoSpriteAnimation(p, m, 7, 1);
      } else {
        GotoSpriteAnimation(p, m, p->motion.cmdIdx, p->motion.duration);
      }
    }
    if ((p->work[0] == SABER_CHARGE) && (p->motion.cmdIdx == 3) && (p->motion.duration < 2)) {
      CreateChargeSaberImpact(&p->pos, (p->flags >> 4) & 1);
    }
    UpdateSpriteAnimation(p);
    Hitbox_InitWeaponBody(&p->body, gSaberHitboxDefs[action][p->motion.cmdIdx], (&p->props)->atk, (&p->props)->element, (&p->props)->nature, -1);
    if (IsSpriteAnimEnd(p)) {
      if (m != MOTION(CM098_SABER_CHARGE, 2)) {
        SET_WEAPON_ROUTINE(p, ENTITY_DIE);
        return;
      }
      p->mode[2] = 1, p->mode[3] = 0;
      (&p->props)->atk = 10;
      (&p->props)->atk += Zero_CalcSaberBonus(z);
      (&p->props)->element = gSaberElements[0];
    }
    return;
  }

  if (p->mode[2] == 1) {
    MotionID m;
    if (p->mode[3] == 0) {
      GotoSpriteAnimation(p, MOTION(CM098_SABER_CHARGE, 0), 4, 2);
      p->mode[3]++;
    }
    UpdateSpriteAnimation(p);
    Hitbox_InitWeaponBody(&p->body, gSaberHitboxDefs[SABER_AIR][p->motion.cmdIdx], b4->atk, b4->element, b4->nature, -1);
    m = MOTION_VALUE(z);
    if ((m != MOTION(CM025_ZERO_SABER_AIR, 0)) && (m != MOTION(CM025_ZERO_SABER_AIR, 2))) {
      p->mode[2] = 2, p->mode[3] = 0;
    }
    return;
  }

  if (p->mode[3] == 0) {
    SetSpriteAnimation(p, MOTION(CM098_SABER_CHARGE, 1));
    p->mode[3]++;
  }
  UpdateSpriteAnimation(p);
  Hitbox_SetDefs(&p->body, gSaberGeneralHitboxDefs);
  if (IsSpriteAnimEnd(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
}

// 天裂刃, テンレツジン, Split Heavens
static void ZSaber_SplitThrow(ZSaber* p) {
  Player* z = (p->props).z;

  if (z->mode[1] != ZERO_AIR) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  if (p->mode[2] == 0) {
    if (z->mode[2] != 1) {
      MotionID m = MOTION_VALUE(p);
      if (m == MOTION(CM092_TENRETSUJIN, 1)) {
        SetSpriteAnimation(p, MOTION(CM092_TENRETSUJIN, 2));
      } else {
        SetSpriteAnimation(p, MOTION(CM092_TENRETSUJIN, 5));
      }
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, gSaberGeneralHitboxDefs);
      p->mode[2]++;
      return;
    }

    UpdateSpriteAnimation(p);

    {
      HitboxBody* body = &p->body;
      const HitboxDef* collisions = (gSaberHitboxDefs[p->work[0]])[(p->motion.cmdIdx)];
      Hitbox_InitWeaponBody(body, collisions, (&p->props)->atk, (&p->props)->element, (&p->props)->nature, -1);
    }
    return;
  }

  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
}

static void ZSaber_Gale(ZSaber* p) {
  Player* z = (p->props).z;

  if (z->mode[1] != ZERO_GROUND) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }

  p->work[2]++;
  if (p->mode[2] == 0) {
    u8 val;

    MotionID m = MOTION_VALUE(z);
    if (m != MOTION(CM024_ZERO_GALE, 0)) {
      MotionID m = MOTION_VALUE(p);
      if (m == MOTION(CM097_GALE_ATTACK, 0)) {
        SetSpriteAnimation(p, MOTION(CM097_GALE_ATTACK, 1));
      } else {
        SetSpriteAnimation(p, MOTION(CM097_GALE_ATTACK, 3));
      }
      UpdateSpriteAnimation(p);
      Hitbox_SetDefs(&p->body, gSaberGeneralHitboxDefs);
      p->mode[2]++;
      return;
    }

    UpdateSpriteAnimation(p);
    val = p->work[2] >> 2;
    if (val > 2) val = 2;

    {
      HitboxBody* body = &p->body;
      const HitboxDef* collisions = (gSaberHitboxDefs[p->work[0]])[0];
      Hitbox_InitWeaponBody(body, collisions, (&p->props)->atk, (&p->props)->element, (&p->props)->nature, val + 1);
    }
    return;
  }

  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
}

static void ZSaber_JumpRolling(ZSaber* p) {
  struct ZSaberProps* b4 = &p->props;
  Player* z = b4->z;

  if (p->mode[2] == 0) {
    MotionID m = MOTION_VALUE(z);

    // ゼロが回転斬りのモーションでなくなり, コマもずれたら消える
    if ((m != MOTION(CM026_ZERO_SABER_AIR_ROLLING, 0)) && (z->motion.cmdIdx != p->motion.cmdIdx)) {
      p->flags &= ~DISPLAY;
      p->flags &= ~FLIPABLE;
      EXIT_BODY(p);
      SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
      return;
    }
    UpdateSpriteAnimation(p);
    Hitbox_InitWeaponBody(&p->body, gSaberHitboxDefs[p->work[0]][p->motion.cmdIdx], (&p->props)->atk, (&p->props)->element, (&p->props)->nature, (p->motion.cmdIdx >> 1) + 1);
    if (IsSpriteAnimEnd(p)) {
      p->mode[2] = 1, p->mode[3] = 0;
      (&p->props)->atk = 10;
      (&p->props)->atk += Zero_CalcSaberBonus(z);
      (&p->props)->element = gSaberElements[0];
    }
    return;
  }

  if (p->mode[2] == 1) {
    MotionID m;
    if (p->mode[3] == 0) {
      GotoSpriteAnimation(p, MOTION(CM098_SABER_CHARGE, 0), 4, 2);
      p->mode[3]++;
    }
    UpdateSpriteAnimation(p);
    Hitbox_InitWeaponBody(&p->body, gSaberHitboxDefs[SABER_AIR][p->motion.cmdIdx], b4->atk, b4->element, b4->nature, -1);
    m = MOTION_VALUE(z);
    if ((m != MOTION(CM025_ZERO_SABER_AIR, 0)) && (m != MOTION(CM026_ZERO_SABER_AIR_ROLLING, 0))) {
      p->mode[2] = 2, p->mode[3] = 0;
    }
    return;
  }

  if (p->mode[3] == 0) {
    SetSpriteAnimation(p, MOTION(CM098_SABER_CHARGE, 1));
    p->mode[3]++;
  }
  UpdateSpriteAnimation(p);
  Hitbox_SetDefs(&p->body, gSaberGeneralHitboxDefs);
  if (IsSpriteAnimEnd(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
}

static void ZSaber_DashRolling(ZSaber* p) {
  MotionID m;
  Player* z = (p->props).z;
  UpdateSpriteAnimation(p);

  m = MOTION_VALUE(z);
  if ((m != MOTION(CM026_ZERO_SABER_AIR_ROLLING, 1)) || ((z->motion.cmdIdx != p->motion.cmdIdx))) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
  } else {
    HitboxBody* body = &p->body;
    const HitboxDef* collisions = (gSaberHitboxDefs[p->work[0]])[p->motion.cmdIdx];
    Hitbox_InitWeaponBody(body, collisions, (&p->props)->atk, (&p->props)->element, (&p->props)->nature, (p->motion.cmdIdx >> 1) + 1);
  }
}

// 0x08038D94
static void ZSaber_Smash(ZSaber* p) {
  Player* z = p->props.z;

  if (p->mode[2] == 0) {
    MotionID m = MOTION_VALUE(z);
    switch (m) {
      case MOTION(CM027_ZERO_SABER_SMASH, 1): {
        if (p->work[0] == SABER_SMASH) {
          SetSpriteAnimation(p, MOTION(CM100_RAKUSAIGA, 1));
        } else {
          SetSpriteAnimation(p, MOTION(CM100_RAKUSAIGA, 3));
          if (((ZERO_B4(z)->status).element == ELEMENT_THUNDER) && (ZERO_B4(z)->saberSmashElecCount == 0)) {
            CreateSmashElec(z, &p->pos, 0);
            CreateSmashElec(z, &p->pos, 1);
          }
        }
        UpdateSpriteAnimation(p);
        p->flags |= DISPLAY;
        p->mode[2]++;
        break;
      }

      default: {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_WEAPON_ROUTINE(p, ENTITY_DISAPPEAR);
        break;
      }

      case MOTION(CM027_ZERO_SABER_SMASH, 0): {
        p->flags &= ~DISPLAY;
        if (p->work[2] > 1) {
          UpdateSpriteAnimation(p);
          p->flags |= DISPLAY;
          Hitbox_InitWeaponBody(&p->body, gSaberHitboxDefs[p->work[0]][p->motion.cmdIdx], (&p->props)->atk, (&p->props)->element, (&p->props)->nature, -1);
          p->mode[3]++;
          break;
        }
        p->work[2]++;
        break;
      }
    }

    return;
  }

  UpdateSpriteAnimation(p);
  if (IsSpriteAnimEnd(p)) SET_WEAPON_ROUTINE(p, ENTITY_DIE);
}

// clang-format off

// idx: w->work[0]
static const ZSaberFunc sSaberActions[SABER_ACTION_COUNT] = {
    [SABER_TRIPLE_1] =           ZSaber_TripleSlash,
    [SABER_TRIPLE_2] =           ZSaber_TripleSlash,
    [SABER_TRIPLE_3] =           ZSaber_TripleSlash,
    [SABER_WALK] =               ZSaber_TripleSlash,
    [SABER_DASH] =               ZSaber_TripleSlash,
    [SABER_AIR] =                ZSaber_AirSlash,
    [SABER_WALL] =               ZSaber_TripleSlash,
    [SABER_LADDER] =             ZSaber_TripleSlash,
    [SABER_CHARGE] =             ZSaber_ChargeAttack,
    [SABER_CHARGE_AIR] =         ZSaber_ChargeAttack,
    [SABER_CHARGE_WALL] =        ZSaber_ChargeAttack,
    [SABER_CHARGE_LADDER] =      ZSaber_ChargeAttack,
    [SABER_SLASH_UP] =           ZSaber_TripleSlash,
    [SABER_ZANEIDAN] =           ZSaber_TripleSlash,
    [SABER_TENRETUJIN] =         ZSaber_TripleSlash,
    [SABER_TENRETUJIN_FIRE] =    ZSaber_TripleSlash,
    [SABER_TENRETUJIN_2] =       ZSaber_SplitThrow,
    [SABER_TENRETUJIN_FIRE_2] =  ZSaber_SplitThrow,
    [SABER_REPUGEKI] =           ZSaber_Gale,
    [SABER_UNK_19] =             ZSaber_Gale,
    [SABER_AIR_ROLLING] =        ZSaber_JumpRolling,
    [SABER_DASH_ROLLING] =       ZSaber_DashRolling,
    [SABER_SMASH] =              ZSaber_Smash,
    [SABER_SMASH_ELEC] =         ZSaber_Smash,
};
// clang-format on

// clang-format off
static const MotionID sSaberMotions[SABER_ACTION_COUNT] = {
    [SABER_TRIPLE_1] = MOTION(CM088_TRIPLE_SLASH_1, 0),
    [SABER_TRIPLE_2] = MOTION(CM089_TRIPLE_SLASH_2, 0),
    [SABER_TRIPLE_3] = MOTION(CM090_TRIPLE_SLASH_3, 0),
    [SABER_WALK] = MOTION(CM095_SABER_WALK, 0),
    [SABER_DASH] = MOTION(CM096_SABER_DASH, 0),
    [SABER_AIR] = MOTION(CM098_SABER_CHARGE, 0),
    [SABER_WALL] =  MOTION(CM101_SABER_CHARGE_AIR, 0),
    [SABER_LADDER] = MOTION(CM102_SABER, 0),
    [SABER_CHARGE] = MOTION(CM094_SABER_CHARGE, 0),
    [SABER_CHARGE_AIR] = MOTION(CM098_SABER_CHARGE, 2),
    [SABER_CHARGE_WALL] = MOTION(CM101_SABER_CHARGE_AIR, 1),
    [SABER_CHARGE_LADDER] = MOTION(CM102_SABER, 1),
    [SABER_SLASH_UP] = MOTION(CM091_SLUSH_UP, 0),
    [SABER_ZANEIDAN] = MOTION(CM093_ZANEIDAN, 0),
    [SABER_TENRETUJIN] = MOTION(CM092_TENRETSUJIN, 0),
    [SABER_TENRETUJIN_FIRE] = MOTION(CM092_TENRETSUJIN, 3),
    [SABER_TENRETUJIN_2] = MOTION(CM092_TENRETSUJIN, 1),
    [SABER_TENRETUJIN_FIRE_2] = MOTION(CM092_TENRETSUJIN, 4),
    [SABER_REPUGEKI] = MOTION(CM097_GALE_ATTACK, 0),
    [SABER_UNK_19] =  MOTION(CM097_GALE_ATTACK, 2),
    [SABER_AIR_ROLLING] = MOTION(CM099_SABER, 0),
    [SABER_DASH_ROLLING] = MOTION(CM099_SABER, 1),
    [SABER_SMASH] = MOTION(CM100_RAKUSAIGA, 0),
    [SABER_SMASH_ELEC] = MOTION(CM100_RAKUSAIGA, 2),
};
// clang-format on

// clang-format off
static const SoundID sSaberSEs[SABER_ACTION_COUNT] = {
    [SABER_TRIPLE_1] =           SE_SABER,
    [SABER_TRIPLE_2] =           SE_SABER,
    [SABER_TRIPLE_3] =           SE_SABER,
    [SABER_WALK] =               SE_SABER,
    [SABER_DASH] =               SE_SABER,
    [SABER_AIR] =                SE_SABER,
    [SABER_WALL] =               SE_SABER,
    [SABER_LADDER] =             SE_SABER,
    [SABER_CHARGE] =             SE_CHARGE_SAVER_VOICE,
    [SABER_CHARGE_AIR] =         SE_CHARGE_SAVER_VOICE,
    [SABER_CHARGE_WALL] =        SE_CHARGE_SAVER_VOICE,
    [SABER_CHARGE_LADDER] =      SE_CHARGE_SAVER_VOICE,
    [SABER_SLASH_UP] =           SE_SLASH_UP,
    [SABER_ZANEIDAN] =           SE_TENRETSUJIN,
    [SABER_TENRETUJIN] =         MUS_DUMMY,
    [SABER_TENRETUJIN_FIRE] =    MUS_DUMMY,
    [SABER_TENRETUJIN_2] =       SE_TENRETSUJIN,
    [SABER_TENRETUJIN_FIRE_2] =  SE_TENRETSUJIN,
    [SABER_REPUGEKI] =           SE_REPPUGEKI,
    [SABER_UNK_19] =             SE_REPPUGEKI,
    [SABER_AIR_ROLLING] =        SE_SLASH_ROLLING,
    [SABER_DASH_ROLLING] =       SE_SLASH_ROLLING,
    [SABER_SMASH] =              SE_REPPUGEKI,
    [SABER_SMASH_ELEC] =         SE_REPPUGEKI,
};
// clang-format on

// clang-format off
static const u8 sSaberDamages[SABER_ACTION_COUNT] = {
    [SABER_TRIPLE_1] =           8,
    [SABER_TRIPLE_2] =           8,
    [SABER_TRIPLE_3] =           8,
    [SABER_WALK] =               6,
    [SABER_DASH] =               10,
    [SABER_AIR] =                8,
    [SABER_WALL] =               8,
    [SABER_LADDER] =             8,
    [SABER_CHARGE] =             16,
    [SABER_CHARGE_AIR] =         16,
    [SABER_CHARGE_WALL] =        16,
    [SABER_CHARGE_LADDER] =      16,
    [SABER_SLASH_UP] =           10,
    [SABER_ZANEIDAN] =           10,
    [SABER_TENRETUJIN] =         14,
    [SABER_TENRETUJIN_FIRE] =    14,
    [SABER_TENRETUJIN_2] =       14,
    [SABER_TENRETUJIN_FIRE_2] =  14,
    [SABER_REPUGEKI] =           12,
    [SABER_UNK_19] =             12,
    [SABER_AIR_ROLLING] =        4,
    [SABER_DASH_ROLLING] =       6,
    [SABER_SMASH] =              16,
    [SABER_SMASH_ELEC] =         16,
};
// clang-format on

static const u8 gSaberElements[4] = {0, 1, 2, 3};

static const HitboxDef sTripleSlash1HitboxDefs[3][2] = {
    // 0
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 3,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(224), PIXEL(238), PIXEL(38), PIXEL(26)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 2,
          range : {PIXEL(224), PIXEL(238), PIXEL(38), PIXEL(26)},
        }, },

    // 1
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(248), PIXEL(222), PIXEL(58), PIXEL(8)},
        },   {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(248), PIXEL(222), PIXEL(58), PIXEL(8)},
        }, },

    // 2
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(13), PIXEL(223), PIXEL(16), PIXEL(10)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(13), PIXEL(223), PIXEL(16), PIXEL(10)},
        }, }
};

static const HitboxDef sTripleSlash2HitboxDefs[4][2] = {
    // 0
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 6,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 2}},
          hitzone : 0,
          remaining : 5,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(241), PIXEL(222), PIXEL(56), PIXEL(14)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 4,
          range : {PIXEL(241), PIXEL(222), PIXEL(56), PIXEL(14)},
        }, },

    // 1
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 6,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 2}},
          remaining : 3,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(217), PIXEL(238), PIXEL(26), PIXEL(22)},
        },   {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 2,
          range : {PIXEL(217), PIXEL(238), PIXEL(26), PIXEL(22)},
        }, },

    // 2
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 6,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 2}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(234), PIXEL(0), PIXEL(47), PIXEL(14)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(234), PIXEL(0), PIXEL(47), PIXEL(14)},
        }, },

    // 3
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 6,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 2}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(242), PIXEL(1), PIXEL(30), PIXEL(14)},
        },   {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(242), PIXEL(1), PIXEL(30), PIXEL(14)},
        }, },
};

static const HitboxDef sTripleSlash3HitboxDefs[7][2] = {
    // 0
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 8,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(6), PIXEL(254), PIXEL(8), PIXEL(16)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(6), PIXEL(254), PIXEL(8), PIXEL(16)},
        }, },

    // 1
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 8,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(19), PIXEL(239), PIXEL(9), PIXEL(18)},
        },   {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(19), PIXEL(239), PIXEL(9), PIXEL(18)},
        }, },

    // 2
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 8,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
          remaining : 9,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(20), PIXEL(228), PIXEL(14), PIXEL(36)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 8,
          range : {PIXEL(20), PIXEL(228), PIXEL(14), PIXEL(36)},
        }, },

    // 3
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 8,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
          remaining : 7,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(0), PIXEL(207), PIXEL(34), PIXEL(12)},
        },   {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 6,
          range : {PIXEL(0), PIXEL(207), PIXEL(34), PIXEL(12)},
        }, },

    // 4
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 8,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
          remaining : 5,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(226), PIXEL(207), PIXEL(28), PIXEL(12)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 4,
          range : {PIXEL(226), PIXEL(207), PIXEL(28), PIXEL(12)},
        }, },

    // 5
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 8,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
          remaining : 3,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(214), PIXEL(231), PIXEL(23), PIXEL(34)},
        },   {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 2,
          range : {PIXEL(214), PIXEL(231), PIXEL(23), PIXEL(34)},
        }, },

    // 6
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 8,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(223), PIXEL(253), PIXEL(29), PIXEL(10)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(223), PIXEL(253), PIXEL(29), PIXEL(10)},
        }, },
};

static const HitboxDef sSaberWalkHitboxDefs[5][2] = {
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 3,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(-33), PIXEL(-21), PIXEL(18), PIXEL(21)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 2,
          range : {PIXEL(-33), PIXEL(-21), PIXEL(18), PIXEL(21)},
        }, },
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(5), PIXEL(-33), PIXEL(57), PIXEL(11)},
        },   {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(5), PIXEL(-33), PIXEL(57), PIXEL(11)},
        }, },
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 3,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(-33), PIXEL(-21), PIXEL(18), PIXEL(21)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 2,
          range : {PIXEL(-33), PIXEL(-21), PIXEL(18), PIXEL(21)},
        }, },
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(5), PIXEL(-33), PIXEL(57), PIXEL(11)},
        },   {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(5), PIXEL(-33), PIXEL(57), PIXEL(11)},
        }, },
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(22), PIXEL(-33), PIXEL(22), PIXEL(11)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(22), PIXEL(-33), PIXEL(22), PIXEL(11)},
        }, },
};

static const HitboxDef sSaberDashHitboxDefs[4][2] = {
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 5,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(-22), PIXEL(-24), PIXEL(52), PIXEL(20)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 4,
          range : {PIXEL(-22), PIXEL(-24), PIXEL(52), PIXEL(20)},
        }, },
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 3,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(-38), PIXEL(-7), PIXEL(19), PIXEL(16)},
        },   {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 2,
          range : {PIXEL(-38), PIXEL(-7), PIXEL(19), PIXEL(16)},
        }, },
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(-9), PIXEL(2), PIXEL(42), PIXEL(10)},
        }, {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(-9), PIXEL(2), PIXEL(42), PIXEL(10)},
        }, },
    {
     {
          kind : HITBOX_ATTACK,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 4,
          attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
          remaining : 1,
          layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
          range : {PIXEL(7), PIXEL(2), PIXEL(12), PIXEL(10)},
        },   {
          kind : HITBOX_HURT,
          faction : FACTION_ALLY,
          role : ROLE_PLAYER,
          damage : 0,
          attr : {hurtMask : 0xFFFFFFFF},
          hitzone : 0xFF,
          remaining : 0,
          range : {PIXEL(7), PIXEL(2), PIXEL(12), PIXEL(10)},
        }, },
};

static const HitboxDef sSaberAirHitboxDefs[8] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     remaining : 5,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(2), -PIXEL(34), PIXEL(42), PIXEL(22)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 4,
     range : {-PIXEL(2), -PIXEL(34), PIXEL(42), PIXEL(22)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(32), -PIXEL(30), PIXEL(18), PIXEL(20)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {-PIXEL(32), -PIXEL(30), PIXEL(18), PIXEL(20)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(25), -PIXEL(8), PIXEL(31), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(25), -PIXEL(8), PIXEL(31), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(19), -PIXEL(1), PIXEL(21), PIXEL(10)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(19), -PIXEL(1), PIXEL(21), PIXEL(10)},
     },
};

static const HitboxDef sSaberWallHitboxDefs[8] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     hitzone : 0,
     remaining : 5,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(16), -PIXEL(32), PIXEL(46), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 4,
     range : {PIXEL(16), -PIXEL(32), PIXEL(46), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     hitzone : 0,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(36), -PIXEL(16), PIXEL(18), PIXEL(21)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {PIXEL(36), -PIXEL(16), PIXEL(18), PIXEL(21)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(23), PIXEL(0), PIXEL(36), PIXEL(12)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(23), PIXEL(0), PIXEL(36), PIXEL(12)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(15), PIXEL(0), PIXEL(19), PIXEL(9)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(15), PIXEL(0), PIXEL(19), PIXEL(9)},
     },
};

static const HitboxDef sSaberLadderHitboxDefs[8] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     hitzone : 0,
     remaining : 2,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(28), -PIXEL(14), PIXEL(30), PIXEL(26)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 1,
     range : {-PIXEL(28), -PIXEL(14), PIXEL(30), PIXEL(26)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(46), -PIXEL(13), PIXEL(10), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(46), -PIXEL(13), PIXEL(10), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     hitzone : 0,
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(46), -PIXEL(13), PIXEL(10), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {-PIXEL(46), -PIXEL(13), PIXEL(10), PIXEL(17)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 4,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(28), -PIXEL(5), PIXEL(30), PIXEL(9)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(28), -PIXEL(5), PIXEL(30), PIXEL(9)},
     },
};

static const HitboxDef sChargeGroundHitboxDefs[8] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(18), -PIXEL(24), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(18), -PIXEL(24), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 5,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(9), -PIXEL(25), PIXEL(50), PIXEL(24)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 4,
     range : {-PIXEL(9), -PIXEL(25), PIXEL(50), PIXEL(24)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 3,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(30), -PIXEL(14), PIXEL(22), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {-PIXEL(30), -PIXEL(14), PIXEL(22), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(55), -PIXEL(30), PIXEL(30), PIXEL(60)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(55), -PIXEL(30), PIXEL(30), PIXEL(60)},
     },
};

static const HitboxDef sChargeAirHitboxDefs[8] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(5), -PIXEL(15), PIXEL(8), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(5), -PIXEL(15), PIXEL(8), PIXEL(8)},
     },

    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     hitzone : 0,
     remaining : 5,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(5), -PIXEL(38), PIXEL(30), PIXEL(14)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 4,
     range : {-PIXEL(5), -PIXEL(38), PIXEL(30), PIXEL(14)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     hitzone : 0,
     remaining : 3,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(30), -PIXEL(30), PIXEL(22), PIXEL(70)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {-PIXEL(30), -PIXEL(30), PIXEL(22), PIXEL(70)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(49), -PIXEL(27), PIXEL(20), PIXEL(42)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(49), -PIXEL(27), PIXEL(20), PIXEL(42)},
     },
};

static const HitboxDef sChargeWallHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     hitzone : 0,
     remaining : 3,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(22), -PIXEL(32), PIXEL(34), PIXEL(74)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {PIXEL(22), -PIXEL(32), PIXEL(34), PIXEL(74)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(49), -PIXEL(31), PIXEL(20), PIXEL(44)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(49), -PIXEL(31), PIXEL(20), PIXEL(44)},
     },
};

static const HitboxDef sChargeLadderHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     hitzone : 0,
     remaining : 3,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(30), -PIXEL(32), PIXEL(30), PIXEL(74)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {-PIXEL(30), -PIXEL(32), PIXEL(30), PIXEL(74)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 10,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_ENCHANTABLE, comboLv : 1}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(54), -PIXEL(29), PIXEL(20), PIXEL(44)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(54), -PIXEL(29), PIXEL(20), PIXEL(44)},
     },
};

static const HitboxDef sSlashUpHitboxDefs[8] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(15), -PIXEL(12), PIXEL(14), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(15), -PIXEL(12), PIXEL(14), PIXEL(8)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(15), -PIXEL(13), PIXEL(58), PIXEL(36)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {-PIXEL(15), -PIXEL(13), PIXEL(58), PIXEL(36)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(26), -PIXEL(48), PIXEL(33), PIXEL(34)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(26), -PIXEL(48), PIXEL(33), PIXEL(34)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(16), -PIXEL(50), PIXEL(13), PIXEL(28)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(16), -PIXEL(50), PIXEL(13), PIXEL(28)},
     },
};

static const HitboxDef sThrowBladeHitboxDefs[4] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
     remaining : 3,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(19), -PIXEL(18), PIXEL(44), PIXEL(31)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {-PIXEL(19), -PIXEL(18), PIXEL(44), PIXEL(31)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 3}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(15), -PIXEL(12), PIXEL(26), PIXEL(15)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(15), -PIXEL(12), PIXEL(26), PIXEL(15)},
     },
};

static const HitboxDef sSplitHeavensHitboxDefs[10] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : (ATKFLAG_SLASH | ATKFLAG_ENCHANTABLE), comboLv : 4}},
     hitzone : 0,
     remaining : 3,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(27), -PIXEL(6), PIXEL(28), PIXEL(16)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {-PIXEL(27), -PIXEL(6), PIXEL(28), PIXEL(16)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_SLASH), comboLv : 4}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {PIXEL(1), -PIXEL(14), PIXEL(28), PIXEL(13)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {PIXEL(1), -PIXEL(14), PIXEL(28), PIXEL(13)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_SLASH), comboLv : 4}},
     hitzone : 0,
     remaining : 3,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(24), -PIXEL(16), PIXEL(29), PIXEL(57)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 2,
     range : {-PIXEL(24), -PIXEL(16), PIXEL(29), PIXEL(57)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_SLASH), comboLv : 4}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(17), -PIXEL(41), PIXEL(32), PIXEL(21)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(17), -PIXEL(41), PIXEL(32), PIXEL(21)},
     },
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : (ATKFLAG_ENCHANTABLE | ATKFLAG_SLASH), comboLv : 4}},
     hitzone : 0,
     remaining : 1,
     layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(13), -PIXEL(43), PIXEL(26), PIXEL(17)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(13), -PIXEL(43), PIXEL(26), PIXEL(17)},
     },
};

static const HitboxDef sGaleAttackHitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 4}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(37), -PIXEL(10), PIXEL(29), PIXEL(13)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(37), -PIXEL(10), PIXEL(29), PIXEL(13)},
     },
};

static const HitboxDef sAction19HitboxDefs[2] = {
    {
     kind : HITBOX_ATTACK,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 8,
     attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 1}},
     remaining : 1,
     layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
     range : {-PIXEL(46), -PIXEL(10), PIXEL(35), PIXEL(8)},
     },
    {
     kind : HITBOX_HURT,
     faction : FACTION_ALLY,
     role : ROLE_PLAYER,
     damage : 0,
     attr : {hurtMask : 0xFFFFFFFF},
     hitzone : 255,
     remaining : 0,
     range : {-PIXEL(46), -PIXEL(10), PIXEL(35), PIXEL(8)},
     },
};

static const HitboxDef sRollingHitboxDefs[22] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(3), -PIXEL(26), PIXEL(36), PIXEL(44)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {PIXEL(3), -PIXEL(26), PIXEL(36), PIXEL(44)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {-PIXEL(5), -PIXEL(38), PIXEL(42), PIXEL(29)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {-PIXEL(5), -PIXEL(38), PIXEL(42), PIXEL(29)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {-PIXEL(26), -PIXEL(31), PIXEL(31), PIXEL(40)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {-PIXEL(26), -PIXEL(31), PIXEL(31), PIXEL(40)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {-PIXEL(28), -PIXEL(13), PIXEL(30), PIXEL(44)},
           },
    [7] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {-PIXEL(28), -PIXEL(13), PIXEL(30), PIXEL(44)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {-PIXEL(20), PIXEL(10), PIXEL(40), PIXEL(31)},
           },
    [9] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {-PIXEL(20), PIXEL(10), PIXEL(40), PIXEL(31)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(12), PIXEL(42), PIXEL(29)},
           },
    [11] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {PIXEL(0), PIXEL(12), PIXEL(42), PIXEL(29)},
           },
    [12] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(19), PIXEL(3), PIXEL(31), PIXEL(40)},
           },
    [13] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {PIXEL(19), PIXEL(3), PIXEL(31), PIXEL(40)},
           },
    [14] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(22), -PIXEL(14), PIXEL(30), PIXEL(44)},
           },
    [15] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {PIXEL(22), -PIXEL(14), PIXEL(30), PIXEL(44)},
           },
    [16] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(13), -PIXEL(35), PIXEL(40), PIXEL(31)},
           },
    [17] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {PIXEL(13), -PIXEL(35), PIXEL(40), PIXEL(31)},
           },
    [18] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {-PIXEL(25), -PIXEL(19), PIXEL(32), PIXEL(50)},
           },
    [19] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {-PIXEL(25), -PIXEL(19), PIXEL(32), PIXEL(50)},
           },
    [20] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {-PIXEL(23), -PIXEL(7), PIXEL(28), PIXEL(24)},
           },
    [21] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {-PIXEL(23), -PIXEL(7), PIXEL(28), PIXEL(24)},
           },
};

static const HitboxDef sSmashHitboxDefs[6] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 5}},
           hitzone : 0,
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(4), -PIXEL(40), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {PIXEL(4), -PIXEL(40), PIXEL(8), PIXEL(8)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 5}},
           remaining : 3,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {-PIXEL(14), -PIXEL(30), PIXEL(20), PIXEL(22)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 2,
           range : {-PIXEL(14), -PIXEL(30), PIXEL(20), PIXEL(22)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH, comboLv : 5}},
           remaining : 1,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {-PIXEL(16), -PIXEL(1), PIXEL(29), PIXEL(36)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {-PIXEL(16), -PIXEL(1), PIXEL(29), PIXEL(36)},
           },
};

static const HitboxDef sSmashElecHitboxDefs[6] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : (ATKFLAG_SLASH | ATKFLAG_ENCHANTABLE), comboLv : 5}},
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(4), -PIXEL(40), PIXEL(8), PIXEL(8)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {PIXEL(4), -PIXEL(40), PIXEL(8), PIXEL(8)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : (ATKFLAG_SLASH | ATKFLAG_ENCHANTABLE), comboLv : 5}},
           remaining : 3,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
           range : {-PIXEL(14), -PIXEL(30), PIXEL(20), PIXEL(22)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 2,
           range : {-PIXEL(14), -PIXEL(30), PIXEL(20), PIXEL(22)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 8,
           attr : {atk : {type : ATK_SABER, flags : (ATKFLAG_SLASH | ATKFLAG_ENCHANTABLE), comboLv : 5}},
           remaining : 1,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
           range : {-PIXEL(16), -PIXEL(1), PIXEL(21), PIXEL(40)},
           },
    [5] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 255,
           remaining : 0,
           range : {-PIXEL(16), -PIXEL(1), PIXEL(21), PIXEL(40)},
           },
};

static const HitboxDef gSaberGeneralHitboxDefs[2] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {atk : {type : ATK_SABER, flags : ATKFLAG_SLASH}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           damage : 0,
           attr : {atk : {type : ATK_SABER, flags : (ATKFLAG_SLASH | ATKFLAG_ENCHANTABLE)}},
           remaining : 0,
           layer : {atk : ATK_LAYER_ENCHANTABLE(ATK_SABER, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(0), PIXEL(0)},
           },
};

static const HitboxDef* const sTripleSlash1Hitbox[8] = {
    sTripleSlash1HitboxDefs[0],
    sTripleSlash1HitboxDefs[0],
    sTripleSlash1HitboxDefs[1],
    sTripleSlash1HitboxDefs[2],
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
};

const HitboxDef* const sTripleSlash2Hitbox[7] = {
    sTripleSlash2HitboxDefs[0],
    sTripleSlash2HitboxDefs[0],
    sTripleSlash2HitboxDefs[2],
    sTripleSlash2HitboxDefs[3],
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
};

const HitboxDef* const sTripleSlash3Hitbox[11] = {
    sTripleSlash3HitboxDefs[0],
    sTripleSlash3HitboxDefs[1],
    sTripleSlash3HitboxDefs[1],
    sTripleSlash3HitboxDefs[1],
    sTripleSlash3HitboxDefs[2],
    sTripleSlash3HitboxDefs[2],
    sTripleSlash3HitboxDefs[4],
    sTripleSlash3HitboxDefs[6],
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
};

static const HitboxDef* const sSaberWalkHitbox[7] = {
    sSaberWalkHitboxDefs[0],
    sSaberWalkHitboxDefs[0],
    sSaberWalkHitboxDefs[2],
    sSaberWalkHitboxDefs[3],
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
};

static const HitboxDef* const sSaberDashHitbox[7] = {
    sSaberDashHitboxDefs[0],
    sSaberDashHitboxDefs[0],
    sSaberDashHitboxDefs[1],
    sSaberDashHitboxDefs[2],
    sSaberDashHitboxDefs[3],
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
};

static const HitboxDef* const sSaberAirHitbox[7] = {
    &sSaberAirHitboxDefs[0],
    &sSaberAirHitboxDefs[0],
    &sSaberAirHitboxDefs[2],
    &sSaberAirHitboxDefs[4],
    &sSaberAirHitboxDefs[6],
    &sSaberAirHitboxDefs[6],
    &sSaberAirHitboxDefs[6],
};

static const HitboxDef* const sSaberWallHitbox[6] = {
    &sSaberWallHitboxDefs[0],
    &sSaberWallHitboxDefs[0],
    &sSaberWallHitboxDefs[2],
    &sSaberWallHitboxDefs[4],
    &sSaberWallHitboxDefs[6],
    gSaberGeneralHitboxDefs,
};

static const HitboxDef* const sSaberLadderHitbox[6] = {
    &sSaberLadderHitboxDefs[0],
    &sSaberLadderHitboxDefs[0],
    &sSaberLadderHitboxDefs[4],
    &sSaberLadderHitboxDefs[6],
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
};

static const HitboxDef* const sChargeGroundHitbox[9] = {
    &sChargeGroundHitboxDefs[0],
    &sChargeGroundHitboxDefs[0],
    &sChargeGroundHitboxDefs[2],
    &sChargeGroundHitboxDefs[4],
    &sChargeGroundHitboxDefs[4],
    &sChargeGroundHitboxDefs[4],
    &sChargeGroundHitboxDefs[4],
    &sChargeGroundHitboxDefs[4],
    gSaberGeneralHitboxDefs,
};

static const HitboxDef* const sChargeAirHitbox[8] = {
    &sChargeAirHitboxDefs[0],
    &sChargeAirHitboxDefs[0],
    &sChargeAirHitboxDefs[2],
    &sChargeAirHitboxDefs[4],
    &sChargeAirHitboxDefs[4],
    &sChargeAirHitboxDefs[4],
    &sChargeAirHitboxDefs[4],
    &sChargeAirHitboxDefs[4],
};

static const HitboxDef* const sChargeWallHitbox[9] = {
    &gSaberGeneralHitboxDefs[1],
    &gSaberGeneralHitboxDefs[1],
    &sChargeWallHitboxDefs[0],
    &sChargeWallHitboxDefs[0],
    &sChargeWallHitboxDefs[0],
    &sChargeWallHitboxDefs[0],
    &sChargeWallHitboxDefs[0],
    &sChargeWallHitboxDefs[0],
    &gSaberGeneralHitboxDefs[1],
};

static const HitboxDef* const sChargeLadderHitbox[9] = {
    &gSaberGeneralHitboxDefs[1],
    &gSaberGeneralHitboxDefs[1],
    &sChargeLadderHitboxDefs[0],
    &sChargeLadderHitboxDefs[0],
    &sChargeLadderHitboxDefs[0],
    &sChargeLadderHitboxDefs[0],
    &sChargeLadderHitboxDefs[0],
    &sChargeLadderHitboxDefs[0],
    &gSaberGeneralHitboxDefs[1],
};

static const HitboxDef* const sSlashUpHitbox[8] = {
    &sSlashUpHitboxDefs[0],
    &sSlashUpHitboxDefs[2],
    &sSlashUpHitboxDefs[2],
    &sSlashUpHitboxDefs[4],
    &sSlashUpHitboxDefs[6],
    &sSlashUpHitboxDefs[6],
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
};

static const HitboxDef* const sThrowBladeHitbox[8] = {
    gSaberGeneralHitboxDefs,
    &sThrowBladeHitboxDefs[0],
    &sThrowBladeHitboxDefs[0],
    &sThrowBladeHitboxDefs[2],
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
};

static const HitboxDef* const sSplitHeavens1Hitbox[2] = {
    &sSplitHeavensHitboxDefs[2],
    &sSplitHeavensHitboxDefs[0],
};

static const HitboxDef* const sSplitHeavens2Hitbox[7] = {
    &sSplitHeavensHitboxDefs[4],
    &sSplitHeavensHitboxDefs[4],
    &sSplitHeavensHitboxDefs[6],
    &sSplitHeavensHitboxDefs[8],
    &sSplitHeavensHitboxDefs[8],
    &sSplitHeavensHitboxDefs[8],
    &sSplitHeavensHitboxDefs[8],
};

static const HitboxDef* const sGaleAttackHitbox[1] = {
    &sGaleAttackHitboxDefs[0],
};

static const HitboxDef* const sAction19Hitbox[1] = {
    &sAction19HitboxDefs[0],
};

static const HitboxDef* const sAirRollingHitbox[12] = {
    &sRollingHitboxDefs[0],
    &sRollingHitboxDefs[2],
    &sRollingHitboxDefs[4],
    &sRollingHitboxDefs[6],
    &sRollingHitboxDefs[8],
    &sRollingHitboxDefs[10],
    &sRollingHitboxDefs[12],
    &sRollingHitboxDefs[14],
    &sRollingHitboxDefs[16],
    &sRollingHitboxDefs[2],
    &sRollingHitboxDefs[18],
    &sRollingHitboxDefs[20],
};

static const HitboxDef* const sDashRollingHitbox[8] = {
    &sRollingHitboxDefs[6],
    &sRollingHitboxDefs[8],
    &sRollingHitboxDefs[10],
    &sRollingHitboxDefs[12],
    &sRollingHitboxDefs[14],
    &sRollingHitboxDefs[16],
    &sRollingHitboxDefs[2],
    &sRollingHitboxDefs[4],
};

static const HitboxDef* const sSmashHitbox[8] = {
    &sSmashHitboxDefs[0],
    &sSmashHitboxDefs[2],
    &sSmashHitboxDefs[2],
    &sSmashHitboxDefs[4],
    &sSmashHitboxDefs[4],
    &sSmashHitboxDefs[4],
    &sSmashHitboxDefs[4],
    &sSmashHitboxDefs[4],
};

static const HitboxDef* const sSmashElecHitbox[8] = {
    &sSmashElecHitboxDefs[0],
    &sSmashElecHitboxDefs[2],
    &sSmashElecHitboxDefs[2],
    &sSmashElecHitboxDefs[4],
    &sSmashElecHitboxDefs[4],
    &sSmashElecHitboxDefs[4],
    &sSmashElecHitboxDefs[4],
    &sSmashElecHitboxDefs[4],
};

const HitboxDef* const PTR_ARRAY_08360200[18] = {
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
    gSaberGeneralHitboxDefs,
};

// clang-format off
static const HitboxDef *const *const gSaberHitboxDefs[SABER_ACTION_COUNT+1] = {
    [SABER_TRIPLE_1] = sTripleSlash1Hitbox,
    [SABER_TRIPLE_2] = sTripleSlash2Hitbox,
    [SABER_TRIPLE_3] = sTripleSlash3Hitbox,
    [SABER_WALK] = sSaberWalkHitbox,
    [SABER_DASH] = sSaberDashHitbox,
    [SABER_AIR] = sSaberAirHitbox,
    [SABER_WALL] = sSaberWallHitbox,
    [SABER_LADDER] = sSaberLadderHitbox,
    [SABER_CHARGE] = sChargeGroundHitbox,
    [SABER_CHARGE_AIR] = sChargeAirHitbox,
    [SABER_CHARGE_WALL] = sChargeWallHitbox,
    [SABER_CHARGE_LADDER] = sChargeLadderHitbox,
    [SABER_SLASH_UP] = sSlashUpHitbox,
    [SABER_ZANEIDAN] = sThrowBladeHitbox,
    [SABER_TENRETUJIN] = sSplitHeavens1Hitbox,
    [SABER_TENRETUJIN_FIRE] = sSplitHeavens1Hitbox,
    [SABER_TENRETUJIN_2] = sSplitHeavens2Hitbox,
    [SABER_TENRETUJIN_FIRE_2] = sSplitHeavens2Hitbox,
    [SABER_REPUGEKI] = sGaleAttackHitbox,
    [SABER_UNK_19] = sAction19Hitbox,
    [SABER_AIR_ROLLING] = sAirRollingHitbox,
    [SABER_DASH_ROLLING] = sDashRollingHitbox,
    [SABER_SMASH] = sSmashHitbox,
    [SABER_SMASH_ELEC] = sSmashElecHitbox,
    [24] = PTR_ARRAY_08360200,
};
// clang-format on

static const bool8 gIlethasables[25] = {
    1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0,
};

const WeaponRoutine gSaberRoutine = {
    [ENTITY_INIT] = (void*)ZSaber_Init,
    [ENTITY_UPDATE] = (void*)ZSaber_Update,
    [ENTITY_DIE] = (void*)ZSaber_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteWeapon,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};
