#include "vfx/actor.h"

#include "blend.h"
#include "boss.h"
#include "entity.h"
#include "entity_pool.h"
#include "gfx.h"
#include "global.h"
#include "graphics/chara.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "palette.h"
#include "palette_animation.h"
#include "player.h"
#include "progress.h"
#include "projectile/omega1w_laser.h"
#include "quake.h"
#include "random.h"
#include "solid.h"
#include "sound.h"
#include "stage/missile_factory.h"
#include "stagerun.h"
#include "tile.h"
#include "vfx.h"
#include "vfx/after_image.h"
#include "vfx/battle.h"
#include "vfx/broken_part.h"
#include "vfx/circle_window.h"
#include "vfx/player.h"
#include "window.h"
#include "world.h"

// 基本的にスクリプト(ScriptCmd*)によって生成される、スクリプトの登場人物のようなもの
// どの種類の Actor かは Solid.work[0] に格納される (solid_id.h の ACTOR_XXXX を参照)

static void Actor_Init(Solid*);
static void Actor_Update(Solid*);
static void Actor_Die(Solid*);

static const Rect sMissilePlatformSize;
static const Coords32 sInjuredOmegaExplosionOffset;
static const s32 sBossHumanRadii[8];
static const Rect sLastLeviathanColliderSize;
static const HitboxDef sHitboxDefs_08370B58[11];
static const HitboxDef sHitboxDefs_08370C68[16];
static const BrokenPartDef sProloguePantheonBrokenParts[4];
static const HitboxDef sCrashedPantheonHitboxDef;
static const HitboxDef sSpacecraftDebrisHitboxDef;

const SolidRoutine gScriptActorRoutine = {
    [ENTITY_INIT] = (void*)Actor_Init,
    [ENTITY_UPDATE] = (void*)Actor_Update,
    [ENTITY_DIE] = (void*)Actor_Die,
    [ENTITY_DISAPPEAR] = (void*)DeleteSolid,
    [ENTITY_EXIT] = (void*)DeleteEntity,
};

/**
 * @param kind ACTOR_*
 */
Solid* CreateScriptActor(Solid* q, u8 kind) {
  Solid* p = AllocEntityLast(gSolidHeaderPtr);
  if (p != NULL) {
    INIT_SOLID_ROUTINE(p, SOLID_ACTOR);
    p->work[0] = kind;
    p->pos.x = q->pos.x, p->pos.y = q->pos.y;
    p->owner = (Entity*)q;
  }
  return p;
}

static u16 Actor_TeleportOut(Entity*, MotionID, bool8);

// ボス (ベビーエルフ) を転送で退場させる, キャラのスプライトかどうかは flags2 の CHARA で決める
u16 Actor_TeleportOutBoss(Boss* p, MotionID m) { return Actor_TeleportOut((void*)p, m, !!(p->flags2 & CHARA)); }

static void Actor_InitObject(Solid*);
static void Actor_InitChara(Solid*);
static void Actor_InitZeroWalk(Solid*);
static void Actor_InitSpacecraftDebris(Solid*);
static void Actor_InitOmegaTeleportOut(Solid*);
static void Actor_InitMissilePlatform(Solid*);
static void Actor_InitOmegaTeleportIn(Solid*);
static void Actor_InitOmegaZeroLight(Solid*);

static void Actor_Init(Solid* p) {
  // clang-format off
  static const SolidFunc sActorInits[] = {
      [ACTOR_DUMMY] =                Actor_InitObject,
      [ACTOR_ZERO_WALK] =            Actor_InitZeroWalk,
      [ACTOR_CIEL_WALK] =            Actor_InitChara,
      [ACTOR_RESISTANCE_WALK] =      Actor_InitObject,
      [ACTOR_CIEL_4] =               Actor_InitChara,
      [ACTOR_RESISTANCE_MOB_5] =     Actor_InitObject,
      [ACTOR_HARPUIA_6] =            Actor_InitChara,
      [ACTOR_PANTHEON_HUNTER_7] =    Actor_InitObject,
      [ACTOR_SPACECRAFT_DEBRIS] =    Actor_InitSpacecraftDebris,
      [ACTOR_CRASHED_PANTHEON] =     Actor_InitObject,
      [ACTOR_OMEGA_HAND] =           Actor_InitObject,
      [ACTOR_SPACECRAFT_LEVIATHAN] = Actor_InitChara,
      [ACTOR_SPACECRAFT_FEFNIR] =    Actor_InitChara,
      [ACTOR_SPACECRAFT_FEFNIR_FIREBALL] = Actor_InitObject,
      [ACTOR_SAVE_SELECT_CIEL] =     Actor_InitChara,
      [ACTOR_TRANS_SERVER] =         Actor_InitObject,
      [ACTOR_OPERATOR] =             Actor_InitObject,
      [ACTOR_SPARK] =                Actor_InitObject,
      [ACTOR_SPACECRAFT_HARPUIA] =   Actor_InitChara,
      [ACTOR_SPACECRAFT_WEIL] =      Actor_InitChara,
      [ACTOR_SPACECRAFT_COPY_X] =    Actor_InitChara,
      [ACTOR_OMEGA_TELEPORT_OUT] =   Actor_InitOmegaTeleportOut,
      [ACTOR_RESISTANCE_LEAVE] =     Actor_InitObject,
      [ACTOR_MISSILE_PLATFORM] =     Actor_InitMissilePlatform,
      [ACTOR_SEARCH_CURSOR] =        Actor_InitObject,
      [ACTOR_BOSS_HUMAN] =           Actor_InitObject,
      [ACTOR_OCEAN_DARK_ELF] =       Actor_InitObject,
      [ACTOR_OCEAN_CHILDRE] =        Actor_InitChara,
      [ACTOR_OMEGA_TELEPORT_IN] =    Actor_InitOmegaTeleportIn,
      [ACTOR_COLLAPSING_FLOOR] =     Actor_InitObject,
      [ACTOR_RISING_FLOOR] =         Actor_InitObject,
      [ACTOR_OMEGA_DEFEAT_FLASH] =   Actor_InitObject,
      [ACTOR_OMEGA_ZERO_LIGHT] =     Actor_InitOmegaZeroLight,
      [ACTOR_ENDING_ZERO] =          Actor_InitChara,
      [ACTOR_ENDING_X] =             Actor_InitObject,
      [ACTOR_ENDING_CIEL] =          Actor_InitChara,
      [ACTOR_ENDING_CERVEAU] =       Actor_InitObject,
      [ACTOR_ENDING_RESISTANCE] =    Actor_InitObject,
      [ACTOR_ENDING_DARK_ELF] =      Actor_InitObject,
      [ACTOR_ZERO_AFTER_OZ] =        Actor_InitChara,
      [ACTOR_INJURED_OMEGA] =        Actor_InitChara,
      [ACTOR_DARKELF_HEAL] =         Actor_InitObject,
      [ACTOR_LAST_HARPUIA] =         Actor_InitChara,
      [ACTOR_LAST_FEFNIR] =          Actor_InitChara,
      [ACTOR_LAST_FEFNIR_FIREBALL] = Actor_InitObject,
      [ACTOR_LAST_LEVIATHAN] =       Actor_InitChara,
      [ACTOR_LAST_X] =               Actor_InitObject,
      [ACTOR_OLD_RESIDENTIAL_WEIL] = Actor_InitChara,
      [ACTOR_COPY_X_SEATED] =        Actor_InitChara,
      [ACTOR_NEO_ARCADIA_HARPUIA] =  Actor_InitChara,
      [ACTOR_NEO_ARCADIA_WEIL] =     Actor_InitChara,
      [ACTOR_MISSILE_FACTORY_ZERO] = Actor_InitChara,
      [ACTOR_MISSILE_FACTORY_OMEGA] = Actor_InitObject,
      [ACTOR_OMEGA_FRONT_HAND] =     Actor_InitObject,
      [ACTOR_OMEGA_BACK_HAND] =      Actor_InitObject,
      [ACTOR_MISSILE_FACTORY_DARK_ELF] = Actor_InitObject,
      [ACTOR_MISSILE_FACTORY_HARPUIA] = Actor_InitChara,
      [ACTOR_AREA_X2_X] =            Actor_InitObject,
      [ACTOR_RESISTANCE_MOB_58] =    Actor_InitObject,
      [ACTOR_RESISTANCE_MOB_59] =    Actor_InitObject,
      [ACTOR_SUB_ARCADIA_WEIL] =     Actor_InitChara,
      [ACTOR_HARPUIA_61] =           Actor_InitChara,
      [ACTOR_ZERO_62] =              Actor_InitChara,
      [ACTOR_CERVEAU_63] =           Actor_InitObject,
      [ACTOR_RESISTANCE_MOB_64] =    Actor_InitObject,
      [ACTOR_RESISTANCE_BASE_X] =    Actor_InitObject,
  };
  // clang-format on
  (sActorInits[p->work[0]])(p);
}

static void Actor_UpdateDummy(Solid*);
static void Actor_UpdateZeroWalk(Solid*);
static void Actor_UpdateCielWalk(Solid*);
static void Actor_UpdateResistanceWalk(Solid*);
static void Actor_UpdateCiel4(Solid*);
static void Actor_UpdateResistanceMob5(Solid*);
static void Actor_UpdateHarpuia6(Solid*);
static void Actor_UpdatePantheonHunter7(Solid*);
static void Actor_UpdateSpacecraftDebris(Solid*);
static void Actor_UpdateCrashedPantheon(Solid*);
static void Actor_UpdateOmegaHand(Solid*);
static void Actor_UpdateSpacecraftLeviathan(Solid*);
static void Actor_UpdateSpacecraftFefnir(Solid*);
static void Actor_UpdateSpacecraftFefnirFireball(Solid*);
static void Actor_UpdateSaveSelectCiel(Solid*);
static void Actor_UpdateTransServer(Solid*);
static void Actor_UpdateOperator(Solid*);
static void Actor_UpdateSpark(Solid*);
static void Actor_UpdateSpacecraftHarpuia(Solid*);
static void Actor_UpdateSpacecraftWeil(Solid*);
static void Actor_UpdateSpacecraftCopyX(Solid*);
static void Actor_UpdateOmegaTeleportOut(Solid*);
static void Actor_UpdateResistanceLeave(Solid*);
static void Actor_UpdateMissilePlatform(Solid*);
static void Actor_UpdateSearchCursor(Solid*);
static void Actor_UpdateBossHuman(Solid*);
static void Actor_UpdateOceanDarkElf(Solid*);
static void Actor_UpdateOceanChildre(Solid*);
static void Actor_UpdateOmegaTeleportIn(Solid*);
static void Actor_UpdateCollapsingFloor(Solid*);
static void Actor_UpdateRisingFloor(Solid*);
static void Actor_UpdateOmegaDefeatFlash(Solid*);
static void Actor_UpdateOmegaZeroLight(Solid*);
static void Actor_UpdateEndingZero(Solid*);
static void Actor_UpdateEndingX(Solid*);
static void Actor_UpdateEndingCiel(Solid*);
static void Actor_UpdateEndingCerveau(Solid*);
static void Actor_UpdateEndingResistance(Solid*);
static void Actor_UpdateEndingDarkElf(Solid*);
static void Actor_UpdateZeroAfterOZ(Solid*);
static void Actor_UpdateInjuredOmega(Solid*);
static void Actor_UpdateDarkElfHeal(Solid*);
static void Actor_UpdateLastHarpuia(Solid*);
static void Actor_UpdateLastFefnir(Solid*);
static void Actor_UpdateLastFefnirFireball(Solid*);
static void Actor_UpdateLastLeviathan(Solid*);
static void Actor_UpdateLastX(Solid*);
static void Actor_UpdateOldResidentialWeil(Solid*);
static void Actor_UpdateCopyXSeated(Solid*);
static void Actor_UpdateNeoArcadiaHarpuia(Solid*);
static void Actor_UpdateNeoArcadiaWeil(Solid*);
static void Actor_UpdateMissileFactoryZero(Solid*);
static void Actor_UpdateMissileFactoryOmega(Solid*);
static void Actor_UpdateOmegaFrontHand(Solid*);
static void Actor_UpdateOmegaBackHand(Solid*);
static void Actor_UpdateMissileFactoryDarkElf(Solid*);
static void Actor_UpdateMissileFactoryHarpuia(Solid*);
static void Actor_UpdateAreaX2X(Solid*);
static void Actor_UpdateResistanceMob58(Solid*);
static void Actor_UpdateResistanceMob59(Solid*);
static void Actor_UpdateSubArcadiaWeil(Solid*);
static void Actor_UpdateHarpuia61(Solid*);
static void Actor_UpdateZero62(Solid*);
static void Actor_UpdateCerveau63(Solid*);
static void Actor_UpdateResistanceMob64(Solid*);
static void Actor_UpdateResistanceBaseX(Solid*);

static void Actor_Update(Solid* p) {
  // clang-format off
  static const SolidFunc sActorUpdates[] = {
      [ACTOR_DUMMY] =                Actor_UpdateDummy,
      [ACTOR_ZERO_WALK] =            Actor_UpdateZeroWalk,
      [ACTOR_CIEL_WALK] =            Actor_UpdateCielWalk,
      [ACTOR_RESISTANCE_WALK] =      Actor_UpdateResistanceWalk,
      [ACTOR_CIEL_4] =               Actor_UpdateCiel4,
      [ACTOR_RESISTANCE_MOB_5] =     Actor_UpdateResistanceMob5,
      [ACTOR_HARPUIA_6] =            Actor_UpdateHarpuia6,
      [ACTOR_PANTHEON_HUNTER_7] =    Actor_UpdatePantheonHunter7,
      [ACTOR_SPACECRAFT_DEBRIS] =    Actor_UpdateSpacecraftDebris,
      [ACTOR_CRASHED_PANTHEON] =     Actor_UpdateCrashedPantheon,
      [ACTOR_OMEGA_HAND] =           Actor_UpdateOmegaHand,
      [ACTOR_SPACECRAFT_LEVIATHAN] = Actor_UpdateSpacecraftLeviathan,
      [ACTOR_SPACECRAFT_FEFNIR] =    Actor_UpdateSpacecraftFefnir,
      [ACTOR_SPACECRAFT_FEFNIR_FIREBALL] = Actor_UpdateSpacecraftFefnirFireball,
      [ACTOR_SAVE_SELECT_CIEL] =     Actor_UpdateSaveSelectCiel,
      [ACTOR_TRANS_SERVER] =         Actor_UpdateTransServer,
      [ACTOR_OPERATOR] =             Actor_UpdateOperator,
      [ACTOR_SPARK] =                Actor_UpdateSpark,
      [ACTOR_SPACECRAFT_HARPUIA] =   Actor_UpdateSpacecraftHarpuia,
      [ACTOR_SPACECRAFT_WEIL] =      Actor_UpdateSpacecraftWeil,
      [ACTOR_SPACECRAFT_COPY_X] =    Actor_UpdateSpacecraftCopyX,
      [ACTOR_OMEGA_TELEPORT_OUT] =   Actor_UpdateOmegaTeleportOut,
      [ACTOR_RESISTANCE_LEAVE] =     Actor_UpdateResistanceLeave,
      [ACTOR_MISSILE_PLATFORM] =     Actor_UpdateMissilePlatform,
      [ACTOR_SEARCH_CURSOR] =        Actor_UpdateSearchCursor,
      [ACTOR_BOSS_HUMAN] =           Actor_UpdateBossHuman,
      [ACTOR_OCEAN_DARK_ELF] =       Actor_UpdateOceanDarkElf,
      [ACTOR_OCEAN_CHILDRE] =        Actor_UpdateOceanChildre,
      [ACTOR_OMEGA_TELEPORT_IN] =    Actor_UpdateOmegaTeleportIn,
      [ACTOR_COLLAPSING_FLOOR] =     Actor_UpdateCollapsingFloor,
      [ACTOR_RISING_FLOOR] =         Actor_UpdateRisingFloor,
      [ACTOR_OMEGA_DEFEAT_FLASH] =   Actor_UpdateOmegaDefeatFlash,
      [ACTOR_OMEGA_ZERO_LIGHT] =     Actor_UpdateOmegaZeroLight,
      [ACTOR_ENDING_ZERO] =          Actor_UpdateEndingZero,
      [ACTOR_ENDING_X] =             Actor_UpdateEndingX,
      [ACTOR_ENDING_CIEL] =          Actor_UpdateEndingCiel,
      [ACTOR_ENDING_CERVEAU] =       Actor_UpdateEndingCerveau,
      [ACTOR_ENDING_RESISTANCE] =    Actor_UpdateEndingResistance,
      [ACTOR_ENDING_DARK_ELF] =      Actor_UpdateEndingDarkElf,
      [ACTOR_ZERO_AFTER_OZ] =        Actor_UpdateZeroAfterOZ,
      [ACTOR_INJURED_OMEGA] =        Actor_UpdateInjuredOmega,
      [ACTOR_DARKELF_HEAL] =         Actor_UpdateDarkElfHeal,
      [ACTOR_LAST_HARPUIA] =         Actor_UpdateLastHarpuia,
      [ACTOR_LAST_FEFNIR] =          Actor_UpdateLastFefnir,
      [ACTOR_LAST_FEFNIR_FIREBALL] = Actor_UpdateLastFefnirFireball,
      [ACTOR_LAST_LEVIATHAN] =       Actor_UpdateLastLeviathan,
      [ACTOR_LAST_X] =               Actor_UpdateLastX,
      [ACTOR_OLD_RESIDENTIAL_WEIL] = Actor_UpdateOldResidentialWeil,
      [ACTOR_COPY_X_SEATED] =        Actor_UpdateCopyXSeated,
      [ACTOR_NEO_ARCADIA_HARPUIA] =  Actor_UpdateNeoArcadiaHarpuia,
      [ACTOR_NEO_ARCADIA_WEIL] =     Actor_UpdateNeoArcadiaWeil,
      [ACTOR_MISSILE_FACTORY_ZERO] = Actor_UpdateMissileFactoryZero,
      [ACTOR_MISSILE_FACTORY_OMEGA] = Actor_UpdateMissileFactoryOmega,
      [ACTOR_OMEGA_FRONT_HAND] =     Actor_UpdateOmegaFrontHand,
      [ACTOR_OMEGA_BACK_HAND] =      Actor_UpdateOmegaBackHand,
      [ACTOR_MISSILE_FACTORY_DARK_ELF] = Actor_UpdateMissileFactoryDarkElf,
      [ACTOR_MISSILE_FACTORY_HARPUIA] = Actor_UpdateMissileFactoryHarpuia,
      [ACTOR_AREA_X2_X] =            Actor_UpdateAreaX2X,
      [ACTOR_RESISTANCE_MOB_58] =    Actor_UpdateResistanceMob58,
      [ACTOR_RESISTANCE_MOB_59] =    Actor_UpdateResistanceMob59,
      [ACTOR_SUB_ARCADIA_WEIL] =     Actor_UpdateSubArcadiaWeil,
      [ACTOR_HARPUIA_61] =           Actor_UpdateHarpuia61,
      [ACTOR_ZERO_62] =              Actor_UpdateZero62,
      [ACTOR_CERVEAU_63] =           Actor_UpdateCerveau63,
      [ACTOR_RESISTANCE_MOB_64] =    Actor_UpdateResistanceMob64,
      [ACTOR_RESISTANCE_BASE_X] =    Actor_UpdateResistanceBaseX,
  };
  // clang-format on
  (sActorUpdates[p->work[0]])(p);
}

static void Actor_DieCommon(Solid*);

static void Actor_Die(Solid* p) {
  // clang-format off
  static const SolidFunc sActorDies[] = {
      [ACTOR_DUMMY] =                Actor_DieCommon,
      [ACTOR_ZERO_WALK] =            Actor_DieCommon,
      [ACTOR_CIEL_WALK] =            Actor_DieCommon,
      [ACTOR_RESISTANCE_WALK] =      Actor_DieCommon,
      [ACTOR_CIEL_4] =               Actor_DieCommon,
      [ACTOR_RESISTANCE_MOB_5] =     Actor_DieCommon,
      [ACTOR_HARPUIA_6] =            Actor_DieCommon,
      [ACTOR_PANTHEON_HUNTER_7] =    Actor_DieCommon,
      [ACTOR_SPACECRAFT_DEBRIS] =    Actor_DieCommon,
      [ACTOR_CRASHED_PANTHEON] =     Actor_DieCommon,
      [ACTOR_OMEGA_HAND] =           Actor_DieCommon,
      [ACTOR_SPACECRAFT_LEVIATHAN] = Actor_DieCommon,
      [ACTOR_SPACECRAFT_FEFNIR] =    Actor_DieCommon,
      [ACTOR_SPACECRAFT_FEFNIR_FIREBALL] = Actor_DieCommon,
      [ACTOR_SAVE_SELECT_CIEL] =     Actor_DieCommon,
      [ACTOR_TRANS_SERVER] =         Actor_DieCommon,
      [ACTOR_OPERATOR] =             Actor_DieCommon,
      [ACTOR_SPARK] =                Actor_DieCommon,
      [ACTOR_SPACECRAFT_HARPUIA] =   Actor_DieCommon,
      [ACTOR_SPACECRAFT_WEIL] =      Actor_DieCommon,
      [ACTOR_SPACECRAFT_COPY_X] =    Actor_DieCommon,
      [ACTOR_OMEGA_TELEPORT_OUT] =   Actor_DieCommon,
      [ACTOR_RESISTANCE_LEAVE] =     Actor_DieCommon,
      [ACTOR_MISSILE_PLATFORM] =     Actor_DieCommon,
      [ACTOR_SEARCH_CURSOR] =        Actor_DieCommon,
      [ACTOR_BOSS_HUMAN] =           Actor_DieCommon,
      [ACTOR_OCEAN_DARK_ELF] =       Actor_DieCommon,
      [ACTOR_OCEAN_CHILDRE] =        Actor_DieCommon,
      [ACTOR_OMEGA_TELEPORT_IN] =    Actor_DieCommon,
      [ACTOR_COLLAPSING_FLOOR] =     Actor_DieCommon,
      [ACTOR_RISING_FLOOR] =         Actor_DieCommon,
      [ACTOR_OMEGA_DEFEAT_FLASH] =   Actor_DieCommon,
      [ACTOR_OMEGA_ZERO_LIGHT] =     Actor_DieCommon,
      [ACTOR_ENDING_ZERO] =          Actor_DieCommon,
      [ACTOR_ENDING_X] =             Actor_DieCommon,
      [ACTOR_ENDING_CIEL] =          Actor_DieCommon,
      [ACTOR_ENDING_CERVEAU] =       Actor_DieCommon,
      [ACTOR_ENDING_RESISTANCE] =    Actor_DieCommon,
      [ACTOR_ENDING_DARK_ELF] =      Actor_DieCommon,
      [ACTOR_ZERO_AFTER_OZ] =        Actor_DieCommon,
      [ACTOR_INJURED_OMEGA] =        Actor_DieCommon,
      [ACTOR_DARKELF_HEAL] =         Actor_DieCommon,
      [ACTOR_LAST_HARPUIA] =         Actor_DieCommon,
      [ACTOR_LAST_FEFNIR] =          Actor_DieCommon,
      [ACTOR_LAST_FEFNIR_FIREBALL] = Actor_DieCommon,
      [ACTOR_LAST_LEVIATHAN] =       Actor_DieCommon,
      [ACTOR_LAST_X] =               Actor_DieCommon,
      [ACTOR_OLD_RESIDENTIAL_WEIL] = Actor_DieCommon,
      [ACTOR_COPY_X_SEATED] =        Actor_DieCommon,
      [ACTOR_NEO_ARCADIA_HARPUIA] =  Actor_DieCommon,
      [ACTOR_NEO_ARCADIA_WEIL] =     Actor_DieCommon,
      [ACTOR_MISSILE_FACTORY_ZERO] = Actor_DieCommon,
      [ACTOR_MISSILE_FACTORY_OMEGA] = Actor_DieCommon,
      [ACTOR_OMEGA_FRONT_HAND] =     Actor_DieCommon,
      [ACTOR_OMEGA_BACK_HAND] =      Actor_DieCommon,
      [ACTOR_MISSILE_FACTORY_DARK_ELF] = Actor_DieCommon,
      [ACTOR_MISSILE_FACTORY_HARPUIA] = Actor_DieCommon,
      [ACTOR_AREA_X2_X] =            Actor_DieCommon,
      [ACTOR_RESISTANCE_MOB_58] =    Actor_DieCommon,
      [ACTOR_RESISTANCE_MOB_59] =    Actor_DieCommon,
      [ACTOR_SUB_ARCADIA_WEIL] =     Actor_DieCommon,
      [ACTOR_HARPUIA_61] =           Actor_DieCommon,
      [ACTOR_ZERO_62] =              Actor_DieCommon,
      [ACTOR_CERVEAU_63] =           Actor_DieCommon,
      [ACTOR_RESISTANCE_MOB_64] =    Actor_DieCommon,
      [ACTOR_RESISTANCE_BASE_X] =    Actor_DieCommon,
  };
  // clang-format on
  (sActorDies[p->work[0]])(p);
}

// 白く光らせ, 縦に伸ばして上へ消す転送の退場, 消えきったら 1 を返す (chara はキャラのスプライト表を使うか)
static u16 Actor_TeleportOut(Entity* p, MotionID m, bool8 chara) {
  switch (p->mode[3]) {
    case 0: {
      p->work[2] = 30;
      p->mode[3]++;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2] & 1) {
        PaintEntityWhite(p);
      } else {
        UpdateEntityPaletteID(p);
      }
      if (--p->work[2] == 0) {
        p->work[2] = 8;
        p->mode[3]++;
      }
      break;
    }
    case 2: {
      EnableSpriteAnimation_Affine(p);
      if (chara) {
        SetSpriteTableChara(p);
      }
      SetSpriteAnimation(p, m);
      p->mode[3]++;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      PaintEntityWhite(p);
      (p->spr).mag.x = p->work[2] * -(Q8(1) / 64) + Q8(1.125);
      (p->spr).mag.y = p->work[2] * (Q8(1) / 64) + Q8(0.875);
      if (--p->work[2] != 0) {
        return 0;
      }
      p->work[2] = 4;
      p->mode[3]++;
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      PaintEntityWhite(p);
      (p->spr).mag.x = p->work[2] * Q8(0.25) + Q8(0.125);
      (p->spr).mag.y = p->work[2] * -Q8(0.125) + Q8(1.375);
      if (--p->work[2] != 0) {
        return 0;
      }
      VELOCITY(p)->y = -PIXEL(12);
      PlaySound(SE_TENSOU_BACK);
      p->mode[3]++;
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      PaintEntityWhite(p);
      (p->spr).mag.x = Q8(0.125);
      VELOCITY(p)->y -= PIXEL(0.25);
      p->pos.y += VELOCITY(p)->y * 2;
      if (PIXEL(48) < Camera_GetDistance(CAM, &p->pos)) {
        p->flags &= ~DISPLAY;
        p->mode[3] = 0;
        return 1;
      }
      break;
    }
  }

  return 0;
}

// 画面の上から落として着地させ, 横に潰してから戻す転送の登場, 終わったら 1 を返す (chara はキャラのスプライト表を使うか)
static u16 Actor_TeleportIn(Entity* p, MotionID m, bool8 chara) {
  switch (p->mode[3]) {
    case 0: {
      EnableSpriteAnimation_Affine(p);
      if (chara) SetSpriteTableChara(p);
      SetSpriteAnimation(p, m);
      (p->spr).mag.x = Q8(0.125), (p->spr).mag.y = Q8(2);
      PaintEntityWhite(p);
      UNK_COORD(p)->y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->pos.y = CAM->pos.y - PIXEL(96);
      p->mode[3]++;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.y += PIXEL(28);
      if (p->pos.y > UNK_COORD(p)->y) {
        p->pos.y = UNK_COORD(p)->y;
        PlaySound(SE_TENSOU_BACK);
        p->work[2] = 1;
        p->mode[3]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      (p->spr).mag.x = p->work[2] * Q8(0.25) + Q8(0.125);
      (p->spr).mag.y = p->work[2] * -Q8(0.125) + Q8(1.375);
      if (++p->work[2] > 4) {
        p->work[2] = 1;
        p->mode[3]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      (p->spr).mag.x = p->work[2] * -(Q8(1) / 64) + Q8(1.125);
      (p->spr).mag.y = p->work[2] * (Q8(1) / 64) + Q8(0.875);
      if (++p->work[2] > 8) {
        p->mode[3]++;
      }
      break;
    }
    case 4: {
      EnableSpriteAnimation_Normal(p);
      if (chara) SetSpriteTableChara(p);
      SetSpriteAnimation(p, m);
      p->work[2] = 30;
      p->mode[3]++;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->work[2] & 1) {
        UpdateEntityPaletteID(p);
      } else {
        PaintEntityWhite(p);
      }
      if (--p->work[2] == 0) {
        p->mode[3] = 0;
        return 1;
      }
    }
  }
  return 0;
}

static void Actor_InitObject(Solid* p) {
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Actor_Update(p);
}

static void Actor_InitChara(Solid* p) {
  p->flags |= DISPLAY;
  p->flags |= FLIPABLE;
  EnableSpriteAnimation_Normal(p);
  SetSpriteTableChara(p);
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Actor_Update(p);
}

static void Actor_UpdateDummy(Solid* p) {
  SET_SOLID_ROUTINE(p, ENTITY_DIE);
  Actor_Die(p);
}

static void Actor_DieCommon(Solid* p) {
  p->flags &= ~DISPLAY;
  EXIT_BODY(p);
  p->flags2 &= ~ENTI_PHYSICS;
  SET_SOLID_ROUTINE(p, ENTITY_EXIT);
}

static void Actor_InitZeroWalk(Solid* p) {
  if (FLAG(gRunProgress.progress.flags, FLAG_HARD)) {
    Player_LoadZeroPalette((Entity*)p, BODY_CHIP_PROTO);
  } else if (FLAG(gRunProgress.progress.flags, FLAG_ULTIMATE)) {
    Player_LoadZeroPalette((Entity*)p, BODY_CHIP_ULTIMA);
  } else {
    Player_LoadZeroPalette((Entity*)p, BODY_CHIP_NONE);
  }
  Actor_InitChara(p);
}

static void Actor_UpdateZeroWalk(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->renderPrio = 16;
      p->pos.y = Collision_FindFloorY(p->pos.x + PIXEL(240), p->pos.y);
      p->link = NULL;
      p->renderPrio = 16;
      SetSpriteAnimation(p, MOTION(CM196_ZERO_WALK, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += PIXEL(0.313);
      if (p->actor->signals & 1) {
        if (p->motion.state == 4) {
          SetSpriteAnimation(p, MOTION(CM051_ZERO_STANCE, 3));
          p->work[2] = 16;
          p->mode[1]++;
        }
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SET_FACING(p, 0);
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(CM051_ZERO_STANCE, 1));
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SET_FACING(p, TRUE);
        SetSpriteAnimation(p, MOTION(CM003_ZERO_DASH, 0));
        CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_START, (p->flags & X_FLIP) != 0);
        PlaySound(SE_DASH_1);
        p->work[2] = 32;
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (p->work[2] != 0) {
        p->work[2]--;
        if (p->link == NULL) {
          p->link = CreateAfterImages((Entity*)p);
        }
      } else if (p->link != NULL) {
        p->link->work[1] = 1;
      }
      p->pos.x += PIXEL(3.5);
      break;
    }
  }
}

static void Actor_UpdateCielWalk(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x + PIXEL(240), p->pos.y);
      SetSpriteAnimation(p, MOTION(CM194_CIEL, 15));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += Q8(0.313);
      if ((p->actor->signals & (1 << 0)) && (p->motion.state == ANIM_NEXT_GOTO)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 17));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 19));
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 2)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 17));
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateResistanceWalk(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x + PIXEL(240), p->pos.y);
      if (p->work[1] == 0) {
        LOAD_OBJECT_GRAPHIC(OM130_PROLOGUE_RESISTANCE);
      }
      SetSpriteAnimation(p, MOTION(OM130_PROLOGUE_RESISTANCE, 2));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += Q8(0.313);
      if ((p->motion.state == ANIM_NEXT_GOTO) && p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(OM130_PROLOGUE_RESISTANCE, 0));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        LOAD_OBJECT_GRAPHIC(OM130_PROLOGUE_RESISTANCE);
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateCiel4(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      SetSpriteAnimation(p, MOTION(CM194_CIEL, 16));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 20));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 17));
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      SET_FACING(p, 0);
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 18));
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateResistanceMob5(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      if (p->work[1] == 0) {
        LOAD_OBJECT_GRAPHIC(OM140_RESISTANCE_MOB);
      }
      SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 5));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 6));
        p->work[2] = 45;
        p->mode[1]++;
      }
      if (p->actor->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 7));
        p->work[2] = 14;
        p->mode[1] = 3;
      }
      break;
    }
    case 2: {
      if (p->work[2]++ > 44) {
        PlaySound(SE_UNK_59);
        p->work[2] = 0;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->pos.x += Q8(1.75);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 5));
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SET_FACING(p, FALSE);
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 6));
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateHarpuia6(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      if (Actor_TeleportIn((Entity*)p, MOTION(CM190_HARPUIA, 0), TRUE) != 0) {
        p->mode[1] += 2;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 28));
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 29));
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 0));
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 2)) {
        p->work[2] = 30;
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      if (Actor_TeleportOut((Entity*)p, MOTION(CM190_HARPUIA, 0), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      break;
    }
  }
}

static void Actor_UpdatePantheonHunter7(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      LOAD_OBJECT_GRAPHIC_EX(OM019_PANTHEON_HUNTER, 904, 9);
      SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 9));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += PIXEL(1);
      break;
    }
  }
}

static void Actor_InitSpacecraftDebris(Solid* p) {
  s16 col = (p->pos.x >> 12) % 15;
  s16 row = (p->pos.y >> 12) % 10;
  if (GetTileAttr(p->pos.x, p->pos.y) == 0) {
    p->flags &= ~DISPLAY;
    p->flags &= ~FLIPABLE;
    EXIT_BODY(p);
    SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
    return;
  }
  p->flags &= ~DISPLAY;
  p->flags |= FLIPABLE;
  UNK_COORD(p)->x = p->pos.x;
  UNK_COORD(p)->y = p->pos.y;
  SET_OBJECT_VRAM(OM186_UNK, 764, 6);
  if (row == 1) {
    LOAD_OBJECT_GRAPHIC(OM186_UNK);
  }
  if (row == 0) {
    INIT_BODY(p, &sSpacecraftDebrisHitboxDef, 0, NULL);
    EnableSpriteAnimation_Normal(p);
    p->work[1] = 0;
    VELOCITY(p)->y = (col - 15) * 64;
    VELOCITY(p)->x = (3 - (col * 17) % 7) * 128;
    p->work[2] = RANDOM(gRng) & 0x7F;
    if (col > 13) {
      SetSpriteAnimation(p, MOTION(OM186_UNK, 2));
    } else if (col > 11) {
      SetSpriteAnimation(p, MOTION(OM186_UNK, 1));
    } else {
      SetSpriteAnimation(p, MOTION(OM186_UNK, 0));
    }
    p->pos.y -= PIXEL(15);
  } else {
    EnableSpriteAnimation_Rotatable(p);
    p->work[1] = 1;
    VELOCITY(p)->y = -PIXEL(1);
    p->work[2] = (row & 3) - 1;
    if (row <= 2) {
      SetSpriteAnimation(p, MOTION(OM186_UNK, 6));
      p->work[1] = 2;
      VELOCITY(p)->x = PIXEL(-4 - (row * 17) % 3);
    } else {
      VELOCITY(p)->x = PIXEL(-3 - (row * 17) % 3);
      if (row > 7) {
        SetSpriteAnimation(p, MOTION(OM186_UNK, 8));
      } else {
        SetSpriteAnimation(p, MOTION(OM186_UNK, 7));
      }
    }
    p->pos.x += PIXEL(8);
    p->pos.y -= PIXEL(8);
  }
  p->renderPrio = 10 - row;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Actor_Update(p);
}

static void Actor_UpdateSpacecraftDebris(Solid* p) {
  Coords32 c;
  switch (p->mode[1]) {
    case 0: {
      UpdateSpriteAnimation(p);
      if (p->work[1] == 0) {
        if (--p->work[2] == 0xFF) {
          p->work[2] = (RANDOM(gRng) & 0x7F) + 30;
          CreateActorVFX(ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD, 0, p->pos.x - PIXEL(16), UNK_COORD(p)->y + PIXEL(8));
        }
      }
      if (Collision_GetAttrAt(UNK_COORD(p)->x, UNK_COORD(p)->y) != 0) {
        break;
      }
      p->flags |= DISPLAY;
      if (p->work[1] == 0) {
        AppendQuake(4, &p->pos);
        if (!isSoundPlaying(SE_UNK_11d)) {
          PlaySound(SE_UNK_11d);
        }
        c.x = p->pos.x - PIXEL(16);
        c.y = UNK_COORD(p)->y - PIXEL(2);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        c.y = UNK_COORD(p)->y + PIXEL(8);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        // IDIOM(plus-minus-n)
        CreateActorVFXWithSpeed(ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD, 3, p->pos.x - PIXEL(16), UNK_COORD(p)->y + PIXEL(8), ((RANDOM(gRng) & 7) - 4) * 128, -(RANDOM(gRng) & 7) * 128);
        // IDIOM(plus-minus-n)
        CreateActorVFXWithSpeed(ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD, 5, p->pos.x - PIXEL(16), UNK_COORD(p)->y + PIXEL(4), ((RANDOM(gRng) & 7) - 4) * 128, -(RANDOM(gRng) & 7) * 128);
        // IDIOM(plus-minus-n)
        CreateActorVFXWithSpeed(ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD, 4, p->pos.x - PIXEL(16), UNK_COORD(p)->y, ((RANDOM(gRng) & 7) - 4) * 128, -(RANDOM(gRng) & 7) * 128);
        p->mode[1]++;
      } else {
        AppendQuake(16, &p->pos);
        PlaySound(SE_UNK_41);
        c.x = p->pos.x - PIXEL(16);
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        c.x = p->pos.x - PIXEL(8);
        c.y = p->pos.y + PIXEL(16);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        if (p->work[1] == 2) {
          c.x = p->pos.x;
          c.y = UNK_COORD(p)->y;
          CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        }
        CreateActorVFXWithSpeed(ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD, 3, p->pos.x - PIXEL(16), UNK_COORD(p)->y - PIXEL(8), PIXEL((RANDOM(gRng) & 7) - 6), -(RANDOM(gRng) & 7) * 128);
        CreateActorVFXWithSpeed(ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD, 5, p->pos.x - PIXEL(8), UNK_COORD(p)->y - PIXEL(8), PIXEL((RANDOM(gRng) & 7) - 6), -(RANDOM(gRng) & 7) * 128);
        CreateActorVFXWithSpeed(ACTOR_VFX_SPACECRAFT_DEBRIS_SHARD, 4, p->pos.x - PIXEL(8), UNK_COORD(p)->y + PIXEL(8), PIXEL((RANDOM(gRng) & 7) - 6), -(RANDOM(gRng) & 7) * 128);
        p->mode[1] = 3;
      }
      break;
    }
    case 1: {
      c.x = p->pos.x;
      c.y = p->pos.y + PIXEL(16);
      if (Collision_PushOutUpTilesOnly(c.x, c.y)) {
        c.x = p->pos.x - PIXEL(8);
        c.y = p->pos.y + PIXEL(16);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        c.x += PIXEL(16);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        if (!isSoundPlaying(SE_UNK_41)) {
          PlaySound(SE_UNK_41);
        }
        EXIT_BODY(p);
        VELOCITY(p)->y = 0;
        AppendQuake(2, &p->pos);
        p->work[3] = 0;
        p->mode[1]++;
      }
      FALLTHROUGH;
    }
    case 2: {
      if (p->mode[1] == 2) {
        if (p->work[3]++ & 1) {
          p->flags &= ~DISPLAY;
        } else {
          p->flags |= DISPLAY;
        }
        p->pos.x += VELOCITY(p)->x;
      }
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y < PIXEL(7)) {
        VELOCITY(p)->y += PIXEL(0.165);
      }
      if (VELOCITY(p)->y > 0) {
        p->pos.y += VELOCITY(p)->y;
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(48)) {
        p->flags &= ~DISPLAY;
        EXIT_BODY(p);
        p->flags2 &= ~ENTI_PHYSICS;
        SET_SOLID_ROUTINE(p, ENTITY_EXIT);
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 3: {
      c.x = p->pos.x;
      c.y = p->pos.y + PIXEL(8);
      if (Collision_PushOutUpTilesOnly(c.x, c.y)) {
        c.x = p->pos.x - PIXEL(8);
        c.y = p->pos.y + PIXEL(16);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        c.x += PIXEL(16);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        EXIT_BODY(p);
        VELOCITY(p)->y = -VELOCITY(p)->y >> 1;
        VELOCITY(p)->x >>= 1;
        p->work[2] = (RANDOM(gRng) & 15) - 7;
        AppendQuake(2, &p->pos);
        p->work[3] = 0;
        p->mode[1]++;
      }
      FALLTHROUGH;
    }
    case 4: {
      if (p->mode[1] == 4) {
        if (p->work[3]++ & 1) {
          p->flags &= ~DISPLAY;
        } else {
          p->flags |= DISPLAY;
        }
      }
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y < PIXEL(7)) {
        VELOCITY(p)->y += PIXEL(0.165);
      }
      if (VELOCITY(p)->y > 0) {
        p->pos.y += VELOCITY(p)->y;
      }
      p->pos.x += VELOCITY(p)->x;
      p->angle += p->work[2];
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(48)) {
        p->flags &= ~DISPLAY;
        EXIT_BODY(p);
        p->flags2 &= ~ENTI_PHYSICS;
        SET_SOLID_ROUTINE(p, ENTITY_EXIT);
      }
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateCrashedPantheon(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gObjectTilenums[OM019_PANTHEON_HUNTER] = 644;
      gObjectPalIDs[OM019_PANTHEON_HUNTER] = 5;
      if (p->work[1] == 0) {
        LOAD_OBJECT_GRAPHIC(OM019_PANTHEON_HUNTER);
      }
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 1));
      INIT_BODY(p, &sCrashedPantheonHitboxDef, 0, NULL);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_DEAD) {
        SetSpriteAnimation(p, MOTION(OM019_PANTHEON_HUNTER, 3));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        Coords32 c;
        c.x = p->pos.x;
        c.y = p->pos.y - PIXEL(24);
        CreateBrokenPart(&c, &sProloguePantheonBrokenParts[0], 0, p->flags & X_FLIP);
        CreateBrokenPart(&c, &sProloguePantheonBrokenParts[1], 0, p->flags & X_FLIP);
        CreateBrokenPart(&c, &sProloguePantheonBrokenParts[2], 0, p->flags & X_FLIP);
        c.y = p->pos.y - PIXEL(16);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION, &c);
        c.x = p->pos.x + PIXEL(16 - (RANDOM(gRng) & 0x1F));
        c.y = p->pos.y - PIXEL(RANDOM(gRng) & 0x1F);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        c.x = p->pos.x + PIXEL(16 - (RANDOM(gRng) & 0x1F));
        c.y = p->pos.y - PIXEL(RANDOM(gRng) & 0x1F);
        CreateBattleVFX(BATTLE_VFX_EXPLOSION_S, &c);
        PlaySound(SE_ENEMY_EXPLODE);
        p->flags &= ~DISPLAY;
        EXIT_BODY(p);
        p->mode[1]++;
      }
      break;
    }
  }
}

static void Actor_UpdateOmegaHand(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      LOAD_OBJECT_GRAPHIC(OM009_OMEGA_HAND);
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      p->angle = 0x40;
      SET_YFLIP(p, TRUE);
      UNK_COORD(p)->x = Collision_FindLeftWallX(p->pos.x, p->pos.y) + PIXEL(28);
      p->pos.x = CAM->pos.x + PIXEL(156) - 1;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(8);
      if (p->pos.x < UNK_COORD(p)->x) {
        AppendQuake(16, &p->pos);
        p->pos.x = UNK_COORD(p)->x;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        p->work[2] = 30;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      p->pos.x += PIXEL(2);
      if (p->pos.x >= CAM->pos.x + PIXEL(152) - 1) {
        p->flags &= ~DISPLAY;
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      s32 x;
      if (!(p->actor->signals & (1 << 1))) {
        break;
      }
      p->flags |= DISPLAY;
      LOAD_OBJECT_GRAPHIC(OM009_OMEGA_HAND);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      p->angle = 0x20;
      SET_YFLIP(p, FALSE);
      INIT_BODY(p, &sHitboxDefs_08370B58[0], 1, NULL);
      x = CAM->pos.x;
      p->pos.x = x + PIXEL(152) - 1;
      UNK_COORD(p)->y = Collision_FindFloorY(x + PIXEL(32) - 1, p->pos.y);
      p->pos.y = UNK_COORD(p)->y - PIXEL(48);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(6);
      p->pos.y = (p->pos.y * 63 + UNK_COORD(p)->y) >> 6;
      if ((p->body).status & BODY_STATUS_HIT) {
        AppendQuake(4, &p->pos);
        VELOCITY(p)->x = 0;
        p->work[2] = 15;
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      p->pos.y = (p->pos.y * 63 + (UNK_COORD(p)->y - PIXEL(48))) >> 6;
      p->angle = (p->angle * 15 + 0x4F) >> 4;
      if (p->work[2] != 0) {
        p->work[2]--;
      } else {
        VELOCITY(p)->x = (VELOCITY(p)->x * 31 + PIXEL(6)) >> 5;
        p->pos.x += VELOCITY(p)->x;
        if (p->pos.x >= CAM->pos.x + PIXEL(152) - 1) {
          p->flags &= ~DISPLAY;
          p->mode[1]++;
        }
      }
      break;
    }
    case 8: {
      break;
    }
  }
}

// 残差は case 0 のキャラのタイル番号とパレット番号の書き込みだけ (対象は 2 つの配列のアドレスを先に作ってから値を書く), 同じ書き込みの LastLeviathan などは順番どおり
// 試済: 文の順, カンマ, 番号を変数で受ける, ポインタに受ける, 未: この case の別の文の書き方
NON_MATCH static void Actor_UpdateSpacecraftLeviathan(Solid* p) {
#ifdef NONMATCHING_C
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM189_LEVIATHAN] = 972;
      gCharaPalIDs[CM189_LEVIATHAN] = 8;
      SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 16));
      SET_FACING(p, TRUE);
      INIT_BODY(p, &sHitboxDefs_08370B58[1], 9, NULL);
      UNK_COORD(p)->x = Collision_FindLeftWallX(p->pos.x, p->pos.y) + PIXEL(8);
      p->pos.x = CAM->pos.x + PIXEL(136) - 1;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(8);
      if (p->pos.x < UNK_COORD(p)->x) {
        PlaySound(SE_UNK_56);
        p->pos.x = UNK_COORD(p)->x;
        (p->body).invincibleTime = 90;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 18));
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        VELOCITY(p)->y = 0;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->y < PIXEL(7)) {
        VELOCITY(p)->y += PIXEL(0.165);
      }
      p->pos.y += VELOCITY(p)->y;
      if (Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y + PIXEL(6))) {
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(6);
        SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 27));
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      if (Actor_TeleportOut((Entity*)p, MOTION(CM189_LEVIATHAN, 27), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      break;
    }
  }
#else
  INCFUNC("asm/func/Actor_UpdateSpacecraftLeviathan.inc");
#endif
}

static void Actor_UpdateSpacecraftFefnir(Solid* p) {
  Coords32 c;
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM161_FEFNIR] = 845;
      gCharaPalIDs[CM161_FEFNIR] = 9;
      SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 20));
      SET_FACING(p, TRUE);
      INIT_BODY(p, &sHitboxDefs_08370B58[1], 9, NULL);
      (p->body).invincibleTime = 90;
      PlaySound(SE_FEFNIR_DAMAGE);
      p->pos.x = CAM->pos.x + PIXEL(136) - 1;
      p->work[2] = 20;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(3);
      if (--p->work[2] == 0) {
        p->work[2] = 8;
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 0));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(2);
      if ((p->work[2] & 3) == 0) {
        c.x = p->pos.x - PIXEL(12);
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        c.x = p->pos.x + PIXEL(8);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
      }
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 27));
        VELOCITY(p)->x = PIXEL(2);
        p->work[2] = 32;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = (VELOCITY(p)->x * 15) >> 4;
      p->pos.x -= VELOCITY(p)->x;
      if ((p->work[2] & 7) == 0) {
        c.x = p->pos.x - PIXEL(12);
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        c.x = p->pos.x + PIXEL(8);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
      }
      if (--p->work[2] == 0) {
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 28));
        p->work[2] = 60;
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 9));
        LOAD_OBJECT_GRAPHIC_EX(OM033_FEFNIR_FIREBALL, 512, 4);
        p->mode[1]++;
      }
      break;
    }
    case 6:
    case 8:
    case 10: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 11));
        CreateScriptActor(p, ACTOR_SPACECRAFT_FEFNIR_FIREBALL);
        PlaySound(SE_FEFNIR_ATK);
        AppendQuake(2, &p->pos);
        p->mode[1]++;
      }
      break;
    }
    case 7:
    case 9:
    case 11: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 12: {
      UpdateSpriteAnimation(p);
      SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 0));
      p->mode[1] = 14;
      break;
    }
    case 13: {
      break;
    }
    case 14: {
      UpdateSpriteAnimation(p);
      if (!((p->body).status & BODY_STATUS_WHITE)) {
        break;
      }
      SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 20));
      PlaySound(SE_FEFNIR_DAMAGE);
      PlaySound(SE_HANU_REFLECT);
      p->work[2] = 8;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 15: {
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(2);
      if ((p->work[2] & 3) == 0) {
        c.x = p->pos.x - PIXEL(12);
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        c.x = p->pos.x + PIXEL(8);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
      }
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 27));
        VELOCITY(p)->x = PIXEL(4);
        p->work[2] = 24;
        p->mode[1]++;
      }
      break;
    }
    case 16: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = (VELOCITY(p)->x * 7) >> 3;
      p->pos.x -= VELOCITY(p)->x;
      if ((p->work[2] & 7) == 0) {
        c.x = p->pos.x - PIXEL(12);
        c.y = p->pos.y;
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        c.x = p->pos.x + PIXEL(8);
        CreateBattleVFX(BATTLE_VFX_PUFF, &c);
      }
      if (--p->work[2] == 0) {
        p->mode[1]++;
      }
      break;
    }
    case 17: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 2)) {
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 28));
        p->mode[1]++;
      }
      break;
    }
    case 18: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 0));
        p->mode[1]++;
      }
      break;
    }
    case 19: {
      if (Actor_TeleportOut((Entity*)p, MOTION(CM161_FEFNIR, 0), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 20: {
      break;
    }
  }
}

static void Actor_UpdateSpacecraftFefnirFireball(Solid* p) {
  Entity* q = p->owner;
  switch (p->mode[1]) {
    case 0: {
      EnableSpriteAnimation_Affine(p);
      (p->spr).mag.x = Q8(1.5);
      (p->spr).mag.y = Q8(1.5);
      SetSpriteAnimation(p, MOTION(OM033_FEFNIR_FIREBALL, 0));
      SET_FACING(p, TRUE);
      p->pos.x = q->pos.x + PIXEL(30);
      p->pos.y = q->pos.y - PIXEL(30);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += PIXEL(4);
      if (p->pos.x > CAM->pos.x + PIXEL(184) - 1) {
        SET_SOLID_ROUTINE(p, ENTITY_DIE);
      }
      break;
    }
  }
}

static void Actor_UpdateSaveSelectCiel(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateTransServer(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(28);
      SetSpriteAnimation(p, MOTION(OM202_TRANS_SERVER, 0));
      p->renderPrio = 31;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateOperator(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.x += p->work[1] ? PIXEL(12) : -PIXEL(12);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(27);
      SetSpriteAnimation(p, MOTION(OM201_OPERATOR, p->work[1]));
      p->renderPrio = 31;
      SET_FACING(p, p->work[1] == 0);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateSpark(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      if (p->work[1] & 0x10) {
        PlaySound(SE_BLOCKED);
        gObjectTilenums[OM236_SPARK] = 896;
        gObjectPalIDs[OM236_SPARK] = 8;
      }
      LOAD_OBJECT_GRAPHIC(OM236_SPARK);
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM236_SPARK, 1));
      p->spr.oam.objMode = ST_OAM_OBJ_BLEND;
      p->spr.oam.priority = 1;
      INIT_BODY(p, &sHitboxDefs_08370B58[2 + (p->work[1] & 0xF)], 9, NULL);
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(80);
      gBlendRegBuffer.bldcnt = BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL;
      p->work[2] = 8;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->work[2] > 6) {
        gBlendRegBuffer.bldalpha = BLDALPHA_BLEND(16, 16);
      } else {
        gBlendRegBuffer.bldalpha = BLDALPHA_BLEND((p->work[2] * 3) & 0x1F, 16);
      }
      if (--p->work[2] == 0) {
        p->flags &= ~DISPLAY;
        gBlendRegBuffer.bldcnt = 0;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      break;
    }
  }
}

static void Actor_UpdateSpacecraftHarpuia(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM190_HARPUIA] = 960;
      gCharaPalIDs[CM190_HARPUIA] = 9;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (Actor_TeleportIn((Entity*)p, MOTION(CM190_HARPUIA, 0), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 1));
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        PlaySound(SE_UNK_101);
      }
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 2));
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 3));
        p->work[2] = 64;
        UNK_COORD(p)->y = p->pos.y;
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      UNK_COORD(p)->y -= SIN(p->work[2]);
      p->pos.y = (p->pos.y * 7 + UNK_COORD(p)->y) >> 3;
      if (--p->work[2] == 0) {
        p->work[2] = 0;
        VELOCITY(p)->y = p->pos.y;
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      p->work[2]++;
      UNK_COORD(p)->y = VELOCITY(p)->y + SIN(p->work[2]) * 4;
      p->pos.y = (p->pos.y * 7 + UNK_COORD(p)->y) >> 3;
      if (p->actor->signals & (1 << 1)) {
        p->work[2] = 64;
        UNK_COORD(p)->y = p->pos.y;
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      UNK_COORD(p)->y += PIXEL(1) + SIN(p->work[2]);
      p->pos.y = (p->pos.y * 7 + UNK_COORD(p)->y) >> 3;
      if (Collision_PushOutUpTilesOnly(p->pos.x, p->pos.y)) {
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 14));
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p) && (p->actor->signals & (1 << 2))) {
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      if (Actor_TeleportOut((Entity*)p, MOTION(CM190_HARPUIA, 14), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 10: {
      break;
    }
  }
}

static void Actor_UpdateSpacecraftWeil(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM197_WEIL] = 0x380;
      gCharaPalIDs[CM197_WEIL] = 8;
      SetSpriteAnimation(p, MOTION(CM197_WEIL, 1));
      UNK_COORD(p)->x = p->pos.x;
      p->pos.x += PIXEL(16);
      UNK_COORD(p)->y = p->pos.y;
      p->pos.y = CAM->pos.y - PIXEL(80);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x = (p->pos.x * 127 + UNK_COORD(p)->x) >> 7;
      p->pos.y = (p->pos.y * 127 + UNK_COORD(p)->y) >> 7;
      if (p->actor->signals & (1 << 0)) {
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      if (Actor_TeleportOut((Entity*)p, MOTION(CM197_WEIL, 1), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
  }
}

static void Actor_UpdateSpacecraftCopyX(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM179_COPY_X] = 0x340;
      gCharaPalIDs[CM179_COPY_X] = 7;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (Actor_TeleportIn((Entity*)p, MOTION(CM179_COPY_X, 25), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      if (Actor_TeleportOut((Entity*)p, MOTION(CM179_COPY_X, 25), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      break;
    }
  }
}

// 残差 (28 対 28 命令): SET_SOLID_ROUTINE の定数 1 を, 原典は winin[2] |= 0xFE の直後に movs r3, #1 で先に作る (こちらは表を引いたあと r2 に作る)
//   一致済みの Actor_InitOmegaTeleportIn は winin[1] = 0 が winin[2] より先なだけの同じ形で, 1 は表のあとに作られて一致している (Out だけ 1 が早い)
// 試済: 文の順序, winin[1] と work[2] の連鎖代入 (両向き), winin[2] と winin[1] をカンマでつなぐ, u32 mode = ENTITY_UPDATE を渡す (r5 が増えて悪化)
// 一致済みの Actor_InitOmegaZeroLight (winin[1] = WININ_WIN0_BG2 の後に winin[2]) も 1 は表のあとに作る, 1 が早いのは, この前に 1 を使う式が何かあって cse が使い回した形と見ている
// 未: 0 を一時変数に置く形, SET_SOLID_ROUTINE を展開して mode と onUpdate の順を変える
NON_MATCH static void Actor_InitOmegaTeleportOut(Solid* p) {
#ifdef NONMATCHING_C
  gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[2] |= 0xFE;
  gWindowRegBuffer.winin[1] = 0;
  p->work[2] = 0;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Actor_Update(p);
#else
  INCFUNC("asm/func/Actor_InitOmegaTeleportOut.inc");
#endif
}

// オメガが転送で去るときの光の柱を, ウィンドウ1の幅と高さを変えて描く
static void Actor_UpdateOmegaTeleportOut(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.x = 0, p->pos.y = PIXEL(147);
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = SIN(p->work[3] << 1) * 48;
      if (++p->work[3] >= 32) {
        p->mode[1]++;
        p->work[3] = 16;
      }
      break;
    }
    case 2: {
      if (--p->work[3] != 0) {
        p->work[3] = 4;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      p->pos.x += PIXEL(2);
      if (--p->work[3] != 0) {
        p->work[3] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      p->work[3]--;
      p->pos.x = SIN(p->work[3] << 3) * 48 + PIXEL(8);
      if (p->work[3] == 0) {
        p->mode[1]++;
        PlaySound(SE_OMEGA1_TELEPORT);
      }
      break;
    }
    case 5: {
      p->pos.x = (p->pos.x * 3) >> 2;
      p->pos.y = (p->pos.y * 3) >> 2;
      if (p->pos.y <= PIXEL(4)) {
        gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      break;
    }
  }
  // pos.x は柱の半分の幅, pos.y は柱の下端 (どちらも画面のピクセルの Q8), 奇数フレームは少し広げて光を揺らす
  p->work[2]++;
  // 横は X=188 を中心に左右へ半分の幅ずつ, 縦は画面の上端から pos.y まで
  gWindowRegBuffer.winH.half[1] = WIN_RANGE2(188 - ((p->pos.x >> 8) + (p->work[2] & 1) * 8), (188 + ((p->pos.x >> 8) + (p->work[2] & 1) * 8)) & 0xFF);
  gWindowRegBuffer.winV.half[1] = ((p->pos.y >> 8) + (p->work[2] & 1) * 4) & 0xFF;
  (*(u16*)(&gPaletteManager.buf[0])) = RGB_WHITE;
}

static void Actor_UpdateResistanceLeave(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      SET_OBJECT_VRAM(OM130_PROLOGUE_RESISTANCE, 589, 8);
      if (p->work[1] == 0) {
        LOAD_OBJECT_GRAPHIC(OM130_PROLOGUE_RESISTANCE);
      }
      SetSpriteAnimation(p, MOTION(OM130_PROLOGUE_RESISTANCE, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SET_FACING(p, FALSE);
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM130_PROLOGUE_RESISTANCE, 2));
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(0.5);
      if (p->pos.x < CAM->pos.x - PIXEL(136)) {
        p->flags &= ~DISPLAY;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      break;
    }
  }
}

static void Actor_InitMissilePlatform(Solid* p) {
  p->flags2 |= ENTI_PHYSICS;
  p->size = &sMissilePlatformSize;
  p->physicsAttr = TATTR_CONVEYOR1 | SHAPE_BLOCK;
  VELOCITY(p)->x = 0;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Actor_Update(p);
}

static void Actor_UpdateMissilePlatform(Solid* p) {
  if ((p->actor->signals & (1 << 0)) && Camera_GetDistance(CAM, &p->pos) < PIXEL(16)) {
    VELOCITY(p)->x += PIXEL(0.016);
    if (VELOCITY(p)->x > PIXEL(7)) {
      VELOCITY(p)->x = PIXEL(7);
    }
    p->pos.x += VELOCITY(p)->x;
    p->pos.y -= VELOCITY(p)->x;
  }
}

static void Actor_UpdateSearchCursor(Solid* p) {
  if (p->mode[1] == 0) {
    Coords32* c = (Coords32*)p->owner;
    LOAD_OBJECT_GRAPHIC(OM211_MENU_CURSOR_BORDER);
    SetSpriteAnimation(p, MOTION(OM211_MENU_CURSOR_BORDER, 1));
    p->pos.x = c->x, p->pos.y = c->y;
    p->mode[1]++;
  }
  UpdateSpriteAnimation(p);
}

static void Actor_UpdateBossHuman(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      u8 kind;
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      kind = p->work[1];
      p->work[1] &= 0xF;
      LOAD_OBJECT_GRAPHIC(OM245_HELLBAT_HUMAN + p->work[1]);
      SetSpriteAnimation(p, MOTION(OM245_HELLBAT_HUMAN + p->work[1], 0));
      if (kind < 16) {
        UpdateSpriteAnimation(p);
        p->mode[1] += 2;
        break;
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (Actor_TeleportIn((Entity*)p, MOTION(OM245_HELLBAT_HUMAN + p->work[1], 0), FALSE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        StartPaletteAnimation(PANIM_248, (GetEntityPaletteID(p) << 5) | 0x200);
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if ((u8)StepPaletteAnimation(PANIM_248) == 3) {
        RemovePaletteAnimation(PANIM_248);
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      StartPaletteAnimation(PANIM_249, (GetEntityPaletteID(p) << 5) | 0x200);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if ((u8)StepPaletteAnimation(PANIM_249) == 4) {
        RemovePaletteAnimation(PANIM_249);
        StartPaletteAnimation(PANIM_250, (GetEntityPaletteID(p) << 5) | 0x200);
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if ((u8)StepPaletteAnimation(PANIM_250) != 3) {
        break;
      }
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y - sBossHumanRadii[p->work[1]] * 128;
      p->owner = CreateCircleWindow(UNK_COORD(p), CIRCLE_NORMAL, 0);
      ((CircleWindow*)p->owner)->u.circle.color[0] = 31;
      ((CircleWindow*)p->owner)->u.circle.color[1] = 31;
      ((CircleWindow*)p->owner)->u.circle.color[2] = 31;
      PlaySound(SE_UNK_58);
      p->work[2] = 0;
      VELOCITY(p)->x = sBossHumanRadii[p->work[1]];
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      p->work[2]++;
      if (p->work[2] < 32) {
        ((CircleWindow*)p->owner)->u.circle.radius = SIN(p->work[2] << 1) * VELOCITY(p)->x;
      } else if (p->work[2] == 32) {
        ((CircleWindow*)p->owner)->u.circle.radius = PIXEL(VELOCITY(p)->x - 2);
        p->flags &= ~DISPLAY;
      } else if (p->work[2] <= 53) {
        ((CircleWindow*)p->owner)->u.circle.radius = PIXEL(VELOCITY(p)->x - 4);
      } else if (p->work[2] <= 63) {
        ((CircleWindow*)p->owner)->u.circle.radius = SIN((64 - p->work[2]) << 3) * (VELOCITY(p)->x - 4);
      } else {
        s16 i;
        for (i = 0; i < 256; i += 8) {
          CreateActorVFXWithSpeed(ACTOR_VFX_BOSS_HUMAN_PARTICLE, i, p->pos.x, p->pos.y, sBossHumanRadii[p->work[1]], 0);
        }
        ((CircleWindow*)p->owner)->u.circle.erase = TRUE;
        RemovePaletteAnimation(PANIM_250);
        StartPaletteAnimation(PANIM_251 + p->work[1], (GetEntityPaletteID(p) << 5) | 0x200);
        p->mode[1]++;
      }
      ((CircleWindow*)p->owner)->u.circle.radius += (p->work[2] & 1) * PIXEL(8);
      break;
    }
    case 8: {
      if ((u8)StepPaletteAnimation(PANIM_251 + p->work[1]) == 3) {
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      RemovePaletteAnimation(PANIM_251 + p->work[1]);
      break;
    }
  }
}

static void Actor_UpdateOceanDarkElf(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      UNK_COORD(p)->x = gObjectTilenums[OM081_DARK_ELF];
      UNK_COORD(p)->y = gObjectPalIDs[OM081_DARK_ELF];
      VELOCITY(p)->x = p->pos.x;
      VELOCITY(p)->y = p->pos.y;
      LOAD_OBJECT_GRAPHIC_EX(OM081_DARK_ELF, 773, 8);
      SetSpriteAnimation(p, MOTION(OM081_DARK_ELF, 0));
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((p->work[2] & 15) == 0) {
        CreateActorVFX(ACTOR_VFX_DARK_ELF_SPARKLE, 0, p->pos.x, p->pos.y);
      }
      p->work[2]++;
      VELOCITY(p)->x += PIXEL(2);
      p->pos.x = VELOCITY(p)->x + COS(p->work[2] << 1) * 2;
      p->pos.y = VELOCITY(p)->y + SIN(p->work[2] << 2) * 4;
      if (p->pos.x >= CAM->pos.x + PIXEL(152) - 1) {
        p->flags &= ~DISPLAY;
        SET_OBJECT_VRAM(OM081_DARK_ELF, UNK_COORD(p)->x, UNK_COORD(p)->y);
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      break;
    }
  }
}

static void Actor_UpdateOceanChildre(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      UNK_COORD(p)->x = gCharaTilenums[CM164_CHILDRE];
      UNK_COORD(p)->y = gCharaPalIDs[CM164_CHILDRE];
      SET_CHARA_VRAM(CM164_CHILDRE, 773, 9);
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 8));
        p->mode[1]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 0));
      SET_FACING(p, FALSE);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 4: {
      if (!(p->actor->signals & (1 << 0))) {
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 8));
        p->mode[1]++;
      }
      UpdateSpriteAnimation(p);
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 0));
      SET_FACING(p, TRUE);
      p->work[2] = 16;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 5));
        VELOCITY(p)->y = -PIXEL(5);
        VELOCITY(p)->x = p->pos.y;
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      p->pos.x += PIXEL(1.44);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if ((VELOCITY(p)->y > 0) && (MOTION_VALUE(p) != MOTION(CM164_CHILDRE, 6))) {
        SetSpriteAnimation(p, MOTION(CM164_CHILDRE, 6));
      }
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->x + PIXEL(52) < p->pos.y) {
        SET_CHARA_VRAM(CM164_CHILDRE, UNK_COORD(p)->x, UNK_COORD(p)->y);
        p->flags &= ~DISPLAY;
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      break;
    }
  }
}

static void Actor_InitOmegaTeleportIn(Solid* p) {
  gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[1] = 0;
  gWindowRegBuffer.winin[2] |= 0xFE;
  p->work[2] = 0;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Actor_Update(p);
}

// オメガが転送で現れるときの光の柱を, ウィンドウ1の幅と高さを変えて描く
static void Actor_UpdateOmegaTeleportIn(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.x = 0, p->pos.y = PIXEL(147);
      PlaySound(SE_OMEGA1_TELEPORT);
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.x = SIN(p->work[3] << 2) * 48;
      if (++p->work[3] >= 16) {
        p->mode[1]++;
        p->work[3] = 32;
      }
      break;
    }
    case 2: {
      if (--p->work[3] != 0) {
        break;
      }
      p->work[3] = 32;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3: {
      p->pos.x = SIN(p->work[3] << 1) * 48;
      if (--p->work[3] == 0) {
        gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      break;
    }
  }
  // pos.x は柱の半分の幅, pos.y は柱の下端 (どちらも画面のピクセルの Q8), 奇数フレームは少し広げて光を揺らす
  p->work[2]++;
  // 横は X=188 を中心に左右へ半分の幅ずつ, 縦は画面の上端から pos.y まで
  gWindowRegBuffer.winH.half[1] = WIN_RANGE2(188 - ((p->pos.x >> 8) + (p->work[2] & 1) * 8), (188 + ((p->pos.x >> 8) + (p->work[2] & 1) * 8)) & 0xFF);
  gWindowRegBuffer.winV.half[1] = ((p->pos.y >> 8) + (p->work[2] & 1) * 4) & 0xFF;
  (*(u16*)(&gPaletteManager.buf[0])) = RGB_WHITE;
}

static void Actor_UpdateCollapsingFloor(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x - PIXEL(240), p->pos.y) + 1;
      LOAD_OBJECT_GRAPHIC_EX(OM001_UNK, 974, 9);
      SetSpriteAnimation(p, MOTION(OM001_UNK, 0));
      AppendQuake(8, &p->pos);
      p->work[2] = 0;
      VELOCITY(p)->y = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y += PIXEL(0.063);
      p->pos.y += VELOCITY(p)->y;
      AppendQuake(2, &p->pos);
      p->work[2]++;
      if (p->work[2] & 3) {
        Coords32 pos;
        pos.x = p->pos.x - PIXEL(64);
        pos.y = p->pos.y + (RANDOM(gRng) % PIXEL(16));
        CreateBattleVFX(BATTLE_VFX_PUFF, &pos);
      }
      if (Camera_GetDistance(CAM, &p->pos) > PIXEL(8)) {
        p->flags &= ~DISPLAY;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      AppendQuake(2, &p->pos);
      break;
    }
  }
}

// ゼロを乗せたまま傾きながら浮き上がる床の破片, まわりに岩を飛ばす
// 残差は case 0 で OM185 の番号のアドレスを作るとき, 直前に OM001 で読んだ gObjectTilenums の先頭を使い回すかどうかと, それに伴うレジスタの違い
// 試済: 番号の設定を直接の代入, LOAD_OBJECT_GRAPHIC_EX を 2 回, OM185 の番号を変数で受ける, 未: 番号を書く 4 つの文のほかの書き方
NON_MATCH static void Actor_UpdateRisingFloor(Solid* p) {
#ifdef NONMATCHING_C
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x - PIXEL(160), p->pos.y) + PIXEL(1) + 1;
      SET_OBJECT_VRAM(OM001_UNK, 974, 9);
      SET_OBJECT_VRAM(OM185_OMEGA_ZX_FLOATING_ROCK, 943, 10);
      LOAD_OBJECT_GRAPHIC(OM001_UNK);
      LOAD_OBJECT_GRAPHIC(OM185_OMEGA_ZX_FLOATING_ROCK);
      SetSpriteAnimation(p, MOTION(OM001_UNK, 0));
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (!(p->actor->signals & (1 << 0))) {
        break;
      }
      {
        s32 i;
        Coords32 c;
        AppendQuake(16, &p->pos);
        for (i = 0; i < 4; i++) {
          c.x = p->pos.x - PIXEL(64);
          c.y = p->pos.y + (RANDOM(gRng) & 0xFFF);
          CreateBattleVFX(BATTLE_VFX_PUFF, &c);
        }
      }
      UNK_COORD(p)->x = pZero2->pos.y;
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM001_UNK, 0));
      VELOCITY(p)->y = 0;
      UNK_COORD(p)->y = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->y++;
      UNK_COORD(p)->y += VELOCITY(p)->y;
      p->angle = UNK_COORD(p)->y >> 11;
      p->pos.y -= VELOCITY(p)->y >> 2;
      UNK_COORD(p)->x -= VELOCITY(p)->y >> 1;
      pZero2->pos.y = UNK_COORD(p)->x;
      if (p->actor->signals & (1 << 1)) {
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      pZero2->pos.y = UNK_COORD(p)->x;
      break;
    }
  }
  if (p->mode[1] <= 2) {
    p->work[2]++;
    if (!(p->work[2] & 1)) {
      CreateActorVFX(ACTOR_VFX_FLOATING_ROCK, 0, 0, 0);
    }
    AppendQuake(2, &p->pos);
  }
#else
  INCFUNC("asm/func/Actor_UpdateRisingFloor.inc");
#endif
}

// 倒したオメガの位置から白い円を広げて縮める
static void Actor_UpdateOmegaDefeatFlash(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->flags &= ~DISPLAY;
      p->owner = CreateCircleWindow(&p->pos, CIRCLE_NORMAL, 0);
      ((CircleWindow*)p->owner)->u.circle.winin1 = 0;
      ((CircleWindow*)p->owner)->u.circle.color[0] = 31;
      ((CircleWindow*)p->owner)->u.circle.color[1] = 31;
      ((CircleWindow*)p->owner)->u.circle.color[2] = 31;
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      p->work[2]++;
      ((CircleWindow*)p->owner)->u.circle.radius = SIN(p->work[2] >> 1) * 384;
      ((CircleWindow*)p->owner)->u.circle.radius += (p->work[2] & 1) * PIXEL(16);
      if (p->work[2] == 129) {
        ((CircleWindow*)p->owner)->u.circle.erase = TRUE;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      break;
    }
  }
}

static void Actor_InitOmegaZeroLight(Solid* p) {
  gWindowRegBuffer.dispcnt |= DISPCNT_WIN1_ON;
  gWindowRegBuffer.winin[1] = WININ_WIN0_BG2;
  gWindowRegBuffer.winin[2] |= 0xFE;
  p->work[2] = 0;
  SET_SOLID_ROUTINE(p, ENTITY_UPDATE);
  Actor_Update(p);
}

// オメガゼロが現れる前の光の柱を, ウィンドウ1を下から伸ばしてから横に広げて描く
static void Actor_UpdateOmegaZeroLight(Solid* p) {
  s32 halfWidth;
  s16 right, top;
  s32 winV;
  switch (p->mode[1]) {
    case 0: {
      p->pos.x = PIXEL(4), p->pos.y = PIXEL(146);
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      p->pos.y -= PIXEL(8);
      if (++p->work[3] < 64) {
        break;
      }
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 2: {
      p->pos.x = SIN(p->work[3]) * 184;
      if (++p->work[3] < 64) {
        break;
      }
      p->work[3] = 16;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3: {
      if (--p->work[3] == 0) {
        gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN1_ON;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      break;
    }
  }
  // pos.x は柱の半分の幅, pos.y は柱の上端 (どちらも画面のピクセルの Q8), 奇数フレームは幅と上端を 8 ピクセル広げて光を揺らす
  p->work[2]++;
  halfWidth = (p->pos.x >> 8) + (p->work[2] & 1) * 8;
  // 横は X=192 を中心に左右へ halfWidth, 右端は画面の端 (240) で止める
  right = halfWidth + 192;
  gWindowRegBuffer.winH.half[1] = WIN_RANGE2(192 - halfWidth, right > DISPLAY_WIDTH ? DISPLAY_WIDTH : right & 0xFF);
  // 縦は上端から Y=147 (奇数フレームは 155) まで, 上端が画面の上にはみ出たら上端の 8 ビットは 0 のままにする
  top = (p->pos.y >> 8) - (p->work[2] & 1) * 8;
  winV = ((p->work[2] & 1) * 8 + 147) & 0xFF;
  if (top >= 0) {
    winV |= top << 8;
  }
  gWindowRegBuffer.winV.half[1] = winV;
  // ウィンドウ1の中は何も表示しないので, 背景色の白が光として見える
  (*(u16*)(&gPaletteManager.buf[0])) = RGB_WHITE;
}

static void Actor_UpdateEndingZero(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->flags &= ~DISPLAY;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      gPaletteManager.unk_404 = 64;
      gPaletteManager.unk_406 = 448;
      if (!(p->actor->signals & (1 << 0))) {
        break;
      }
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM053_ZERO_TELEPORT_END, 3));
      UpdateSpriteAnimation(p);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 2: {
      gPaletteManager.unk_404 = 64;
      gPaletteManager.unk_406 = 448;
      if (!(p->actor->signals & (1 << 1))) {
        break;
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3: {
      if (!(p->actor->signals & (1 << 2))) {
        break;
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 3)) {
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      SetSpriteAnimation(p, MOTION(CM053_ZERO_TELEPORT_END, 1));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      p->work[2] = 4;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      SetSpriteAnimation(p, MOTION(CM051_ZERO_STANCE, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 4)) {
        p->mode[1]++;
      }
      break;
    }
    case 11: {
      SetSpriteAnimation(p, MOTION(CM196_ZERO_WALK, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 12: {
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(0.313);
      if (p->actor->signals & (1 << 5)) {
        p->mode[1]++;
      }
      break;
    }
    case 13: {
      SetSpriteAnimation(p, MOTION(CM051_ZERO_STANCE, 3));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 14: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateEndingX(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(24);
      LOAD_OBJECT_GRAPHIC_EX(OM184_X, 901, 5);
      SetSpriteAnimation(p, MOTION(OM184_X, 2));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM184_X, 2));
      }
      if ((RANDOM(gRng) & 0x1F) == 0) {
        SetSpriteAnimation(p, MOTION(OM184_X, 3));
      }
      if (p->work[1]) {
        if (RANDOM(gRng) & 1) {
          p->flags |= DISPLAY;
        } else {
          p->flags &= ~DISPLAY;
        }
      }
      break;
    }
  }
}

static void Actor_UpdateEndingCiel(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      SetSpriteAnimation(p, MOTION(CM194_CIEL, 13));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 12));
        p->work[2] = 6;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 1));
        p->work[2] = 6;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
        p->work[2] = 6;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 6));
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
        p->work[2] = 6;
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 1));
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 2)) {
        SetSpriteAnimation(p, MOTION(CM194_CIEL, 0));
        p->work[2] = 6;
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] != 0) {
        break;
      }
      SetSpriteAnimation(p, MOTION(CM194_CIEL, 6));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      SET_FACING(p, p->pos.x < p->actor->lookAt->pos.x);
      break;
    }
  }
}

static void Actor_UpdateEndingCerveau(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      LOAD_OBJECT_GRAPHIC_EX(OM194_CERVEAU, 544, 5);
      SetSpriteAnimation(p, MOTION(OM194_CERVEAU, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateEndingResistance(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      if (p->work[1] == 0) {
        LOAD_OBJECT_GRAPHIC_EX(OM130_PROLOGUE_RESISTANCE, 608, 6);
        SetSpriteAnimation(p, MOTION(OM130_PROLOGUE_RESISTANCE, 0));
      } else {
        LOAD_OBJECT_GRAPHIC_EX(OM140_RESISTANCE_MOB, 662, 6);
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 5));
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SET_FACING(p, FALSE);
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 7));
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(1);
      if (p->pos.x < CAM->pos.x - PIXEL(144)) {
        p->flags &= ~DISPLAY;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      break;
    }
  }
}

static void Actor_UpdateEndingDarkElf(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      VELOCITY(p)->x = p->pos.x;
      VELOCITY(p)->y = p->pos.y;
      UNK_COORD(p)->y = p->pos.y - PIXEL(80);
      LOAD_OBJECT_GRAPHIC_EX(OM081_DARK_ELF, 896, 7);
      p->palID = 1;
      SetSpriteAnimation(p, MOTION(OM081_DARK_ELF, 0));
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]++;
      p->pos.x = VELOCITY(p)->x + COS(p->work[2]) * 2;
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[2] << 1) * 4;
      if ((p->work[2] & 15) == 0) {
        CreateActorVFX(ACTOR_VFX_DARK_ELF_SPARKLE, 0, p->pos.x, p->pos.y);
      }
      if (p->actor->signals & (1 << 0)) {
        p->work[3]++;
        VELOCITY(p)->x += PIXEL(1) - SIN(64 - (p->work[3] >> 2));
        UNK_COORD(p)->y -= PIXEL(1) - SIN(64 - (p->work[3] >> 2));
        if (Camera_GetDistance(CAM, &p->pos) > PIXEL(32)) {
          p->flags &= ~DISPLAY;
          p->mode[1]++;
        }
      } else {
        UNK_COORD(p)->y = (UNK_COORD(p)->y * 127 + VELOCITY(p)->y) >> 7;
      }
      break;
    }
    case 2: {
      break;
    }
  }
}

static void Actor_UpdateZeroAfterOZ(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        INIT_BODY(p, &sHitboxDefs_08370C68[0], 1, NULL);
        SetSpriteAnimation(p, MOTION(CM003_ZERO_DASH, 0));
        CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_START, (p->flags & X_FLIP) != 0);
        PlaySound(SE_DASH_1);
        p->link = NULL;
        p->work[2] = 32;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->link == NULL) {
        p->link = CreateAfterImages((Entity*)p);
      }
      p->pos.x += PIXEL(3.5);
      if ((p->body).status & BODY_STATUS_WHITE) {
        if (p->link != NULL) {
          p->link->work[1] = 1;
        }
        SetSpriteAnimation(p, MOTION(CM050_ZERO_STUN, 0));
        PlaySound(SE_ZERO_STUN);
        VELOCITY(p)->x = PIXEL(3.75);
        VELOCITY(p)->y = -PIXEL(0.75);
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->pos.x -= VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (Collision_PushOutUp(p->pos.x, p->pos.y)) {
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
        VELOCITY(p)->y = 0;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = (VELOCITY(p)->x * 15) >> 4;
      p->pos.x -= VELOCITY(p)->x;
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
        p->work[2] = 2;
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = (VELOCITY(p)->x * 7) >> 3;
      p->pos.x -= VELOCITY(p)->x;
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM053_ZERO_TELEPORT_END, 0));
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = (VELOCITY(p)->x * 3) >> 2;
      p->pos.x -= VELOCITY(p)->x;
      if (VELOCITY(p)->x <= 3) {
        SetSpriteAnimation(p, MOTION(CM063_OMEGA_ZERO, 5));
        p->renderPrio = 31;
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(CM053_ZERO_TELEPORT_END, 1));
        p->work[2] = 3;
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      if (--p->work[2] != 0) {
        UpdateSpriteAnimation(p);
      } else {
        p->flags &= ~DISPLAY;
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      break;
    }
  }
}

static void Actor_UpdateInjuredOmega(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      Player_LoadZeroPalette(NULL, BODY_CHIP_OMEGA);
      p->tileNum = 512;
      p->palID = 4;
      SetSpriteAnimation(p, MOTION(CM063_OMEGA_ZERO, 5));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        UNK_COORD(p)->x = p->pos.x;
        UNK_COORD(p)->y = p->pos.y - PIXEL(12);
        PlaySound(SE_UNK_11a);
        p->owner = CreateCircleWindow(UNK_COORD(p), CIRCLE_TR_DMA, 0);
        ((CircleWindow*)p->owner)->u.circle.winin1 = 0;
        ((CircleWindow*)p->owner)->u.circle.color[0] = 0;
        ((CircleWindow*)p->owner)->u.circle.color[1] = 0;
        ((CircleWindow*)p->owner)->u.circle.color[2] = 0;
        ((CircleWindow*)p->owner)->u.circle.radius = 0;
        p->work[2] = 0;
        p->work[3] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      p->work[3]++;
      ((CircleWindow*)p->owner)->u.circle.radius = SIN(p->work[2] >> 1) * 24;
      ((CircleWindow*)p->owner)->u.circle.radius += (p->work[3] & 1) * PIXEL(8);
      if (p->actor->signals & (1 << 0)) {
        if ((s8)p->work[2] >= 0) {
          p->work[2] += 3;
        }
      } else if (p->work[2] > 3) {
        p->work[2] -= 3;
      } else {
        ((CircleWindow*)p->owner)->u.circle.erase = TRUE;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        UNK_COORD(p)->x = p->pos.x;
        UNK_COORD(p)->y = p->pos.y - PIXEL(12);
        INIT_BODY(p, &sHitboxDefs_08370C68[1], 1, NULL);
        PlaySound(SE_UNK_11a);
        p->owner = CreateCircleWindow(UNK_COORD(p), CIRCLE_TR_DMA, 0);
        ((CircleWindow*)p->owner)->u.circle.winin1 = 0;
        ((CircleWindow*)p->owner)->u.circle.color[0] = 0;
        ((CircleWindow*)p->owner)->u.circle.color[1] = 0;
        ((CircleWindow*)p->owner)->u.circle.color[2] = 0;
        ((CircleWindow*)p->owner)->u.circle.radius = 0;
        p->work[2] = 0;
        p->work[3] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      p->work[3]++;
      if (p->work[2] < 64) {
        p->work[2] += 16;
      }
      if ((p->work[3] & 1) && ((p->work[3] <= 3) || !(RANDOM(gRng) & 1))) {
        ((CircleWindow*)p->owner)->u.circle.radius = SIN(p->work[2]) * 64;
      } else {
        ((CircleWindow*)p->owner)->u.circle.radius = 0;
      }
      if (p->work[3] > 64) {
        ((CircleWindow*)p->owner)->u.circle.erase = TRUE;
        EXIT_BODY(p);
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 2)) {
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM053_ZERO_TELEPORT_END, 1));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      p->work[2] = 3;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        p->mode[1]++;
      }
      break;
    }
    case 10: {
      SetSpriteAnimation(p, MOTION(CM051_ZERO_STANCE, 0));
      INIT_BODY(p, &sHitboxDefs_08370C68[2], 1, NULL);
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      if ((((p->spriteID << 8) | p->motion.id) != MOTION(CM000_ZERO_NEUTRAL, 0)) && IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      }
      if ((p->body).status & BODY_STATUS_WHITE) {
        p->work[2]++;
        if (p->work[2] & 1) {
          SetSpriteAnimation(p, MOTION(CM049_ZERO_STUN, 0));
        } else {
          SetSpriteAnimation(p, MOTION(CM050_ZERO_STUN, 0));
        }
        PlaySound(SE_OMEGAZERO_DAMAGE_13b);
      }
      if (p->actor->signals & (1 << 3)) {
        UNK_COORD(p)->x = p->pos.x;
        UNK_COORD(p)->y = p->pos.y - PIXEL(12);
        INIT_BODY(p, &sHitboxDefs_08370C68[1], 1, NULL);
        PlaySound(SE_UNK_11a);
        p->owner = CreateCircleWindow(UNK_COORD(p), CIRCLE_TR_DMA, 0);
        ((CircleWindow*)p->owner)->u.circle.winin1 = 0;
        ((CircleWindow*)p->owner)->u.circle.color[0] = 0;
        ((CircleWindow*)p->owner)->u.circle.color[1] = 0;
        ((CircleWindow*)p->owner)->u.circle.color[2] = 0;
        ((CircleWindow*)p->owner)->u.circle.radius = 0;
        p->work[2] = 0;
        p->work[3] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 12: {
      UpdateSpriteAnimation(p);
      if ((((p->spriteID << 8) | p->motion.id) != MOTION(CM000_ZERO_NEUTRAL, 0)) && IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      }
      p->work[3]++;
      if (p->work[2] < 64) {
        p->work[2] += 16;
      }
      if ((p->work[3] & 1) && ((p->work[3] <= 3) || !(RANDOM(gRng) & 1))) {
        ((CircleWindow*)p->owner)->u.circle.radius = SIN(p->work[2]) * 64;
      } else {
        ((CircleWindow*)p->owner)->u.circle.radius = 0;
      }
      if (p->work[3] > 64) {
        ((CircleWindow*)p->owner)->u.circle.erase = TRUE;
        if (!(p->actor->signals & (1 << 4))) {
          INIT_BODY(p, &sHitboxDefs_08370C68[2], 1, NULL);
          p->mode[1] = 11;
        } else {
          INIT_BODY(p, &sHitboxDefs_08370C68[3], 1, NULL);
          SetSpriteAnimation(p, MOTION(CM053_ZERO_TELEPORT_END, 0));
          p->mode[1]++;
        }
      }
      break;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      if (p->motion.state == ANIM_NEXT_GOTO) {
        SetSpriteAnimation(p, MOTION(CM063_OMEGA_ZERO, 5));
        p->mode[1]++;
      }
      break;
    }
    case 14: {
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_WHITE) {
        SetSpriteAnimation(p, MOTION(CM050_ZERO_STUN, 0));
        if ((gStageRun.missionStatus & MISSION_STAY) && !(gStageRun.vm.active & VM_ACTIVE)) {
          gStageRun.missionStatus &= ~MISSION_STAY;
          gStageRun.missionStatus |= MISSION_SUCCESS;
        }
        p->link = CreateBossExplosion((Entity*)p, (Coords32*)&sInjuredOmegaExplosionOffset);
        p->mode[1]++;
      }
      break;
    }
    case 15: {
      UpdateSpriteAnimation(p);
      if (p->link->mode[0] > 1) {
        gStageRun.vm.active |= VM_FLAG1;
        p->mode[1]++;
      }
      break;
    }
  }
}

static void Actor_UpdateDarkElfHeal(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      VELOCITY(p)->x = p->pos.x;
      VELOCITY(p)->y = p->pos.y;
      UNK_COORD(p)->y = p->pos.y - PIXEL(72);
      LOAD_OBJECT_GRAPHIC_EX(OM081_DARK_ELF, 560, 5);
      p->renderPrio = 18;
      EnableSpriteAnimation_Affine(p);
      SetSpriteAnimation(p, MOTION(OM081_DARK_ELF, 0));
      p->work[2] = 0;
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if ((s8)p->work[3] >= 0) {
        p->work[3]++;
        (p->spr).mag.x = p->work[3] * 2;
        (p->spr).mag.y = p->work[3] * 2;
      }
      VELOCITY(p)->y = (VELOCITY(p)->y * 63 + UNK_COORD(p)->y) >> 6;
      if (p->actor->signals & (1 << 0)) {
        p->work[3] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      p->work[3]++;
      if ((p->work[3] & 3) == 0) {
        CreateActorVFX(ACTOR_VFX_DARK_ELF_HEAL, 0, p->pos.x, p->pos.y);
      }
      if (p->actor->signals & (1 << 1)) {
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 2)) {
        UNK_COORD(p)->x = VELOCITY(p)->x;
        UNK_COORD(p)->y = VELOCITY(p)->y;
        p->work[3] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = UNK_COORD(p)->x + ((RANDOM(gRng) % 5) - 2) * PIXEL(1);
      VELOCITY(p)->y = UNK_COORD(p)->y + ((RANDOM(gRng) % 5) - 2) * PIXEL(1);
      p->work[3]++;
      if (p->work[3] & 1) {
        ForceEntityPalette(p, (RANDOM(gRng) & 1) + 5);
      }
      break;
    }
  }
  p->work[2]++;
  p->pos.x = VELOCITY(p)->x + COS(p->work[2]) * 2;
  p->pos.y = VELOCITY(p)->y + SIN(p->work[2] << 1) * 4;
}

static void Actor_UpdateLastHarpuia(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM190_HARPUIA] = 960;
      gCharaPalIDs[CM190_HARPUIA] = 9;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (Actor_TeleportIn((Entity*)p, MOTION(CM190_HARPUIA, 3), TRUE) != 0) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 20));
        VELOCITY(p)->x = 0;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->x < PIXEL(4)) {
        VELOCITY(p)->x += PIXEL(0.25);
      }
      p->pos.x += VELOCITY(p)->x;
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 21));
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->x < PIXEL(4)) {
        VELOCITY(p)->x += PIXEL(0.25);
      }
      p->pos.x += VELOCITY(p)->x;
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->x < PIXEL(4)) {
        VELOCITY(p)->x += PIXEL(0.25);
      }
      p->pos.x += VELOCITY(p)->x;
      if (p->pos.x > PIXEL(2840)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 22));
        PlaySound(SE_HARPUIA_ATK);
        p->work[2] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (++p->work[2] == 6) {
        INIT_BODY(p, &sHitboxDefs_08370C68[4], 1, NULL);
      }
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 23));
        PlaySound(SE_HARPUIA_ATK);
        p->work[2] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (++p->work[2] == 10) {
        INIT_BODY(p, &sHitboxDefs_08370C68[5], 1, NULL);
      }
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 24));
        PlaySound(SE_HARPUIA_ATK);
        p->work[2] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (++p->work[2] == 10) {
        INIT_BODY(p, &sHitboxDefs_08370C68[6], 1, NULL);
      }
      if (IsSpriteAnimEnd(p)) {
        INIT_BODY(p, &sHitboxDefs_08370C68[7], 1, NULL);
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_WHITE) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 12));
        PlaySound(SE_HARPUIA_DAMAGE);
        VELOCITY(p)->x = PIXEL(3);
        VELOCITY(p)->y = -PIXEL(4);
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      p->pos.x -= VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.125);
      if (VELOCITY(p)->y >= -PIXEL(1)) {
        VELOCITY(p)->x = (VELOCITY(p)->x * 15) >> 4;
      }
      if (VELOCITY(p)->y >= 0) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 13));
        VELOCITY(p)->y = 0;
        UNK_COORD(p)->y = p->pos.y;
        p->work[2] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = (VELOCITY(p)->x * 7) >> 3;
      p->pos.x -= VELOCITY(p)->x;
      p->work[2]++;
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[2] << 1) * 4;
      break;
    }
  }
}

static void Actor_UpdateLastFefnir(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM161_FEFNIR] = 0x340;
      gCharaPalIDs[CM161_FEFNIR] = 8;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (Actor_TeleportIn((Entity*)p, MOTION(CM161_FEFNIR, 0), TRUE) != 0) {
        SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 9));
        LOAD_OBJECT_GRAPHIC_EX(OM033_FEFNIR_FIREBALL, 807, 7);
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->motion.state == ANIM_NEXT_GOTO) {
        p->mode[1]++;
      }
      break;
    }
    case 3:
    case 5:
    case 7: {
      Solid* q;
      UpdateSpriteAnimation(p);
      SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 11));
      q = CreateScriptActor(p, ACTOR_LAST_FEFNIR_FIREBALL);
      q->work[1] = (p->mode[1] - 3) / 2;
      PlaySound(SE_FEFNIR_ATK);
      AppendQuake(2, &p->pos);
      p->mode[1]++;
      break;
    }
    case 4:
    case 6:
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      SetSpriteAnimation(p, MOTION(CM161_FEFNIR, 0));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateLastFefnirFireball(Solid* p) {
  Entity* q = p->owner;
  switch (p->mode[1]) {
    case 0: {
      EnableSpriteAnimation_Affine(p);
      (p->spr).mag.x = Q8(1.5);
      (p->spr).mag.y = Q8(1.5);
      SetSpriteAnimation(p, MOTION(OM033_FEFNIR_FIREBALL, 0));
      SET_FACING(p, TRUE);
      p->pos.x = q->pos.x + PIXEL(30);
      p->pos.y = q->pos.y - PIXEL(30);
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += PIXEL(4);
      if (++p->work[2] == 16) {
        INIT_BODY(p, &sHitboxDefs_08370C68[8 + p->work[1]], 1, NULL);
      }
      if ((p->body).status & BODY_STATUS_HIT) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static void Actor_UpdateLastLeviathan(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM189_LEVIATHAN] = 704;
      gCharaPalIDs[CM189_LEVIATHAN] = 7;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      Coords32 c;
      c.x = p->pos.x;
      c.y = Collision_FindFloorY(p->pos.x, p->pos.y) + 1;
      Collider_Add(0x8000, SHAPE_BLOCK, &c, &sLastLeviathanColliderSize);
      if (Actor_TeleportIn((Entity*)p, MOTION(CM189_LEVIATHAN, 0), TRUE) != 0) {
        SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 5));
        p->work[2] = 20;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 9));
        PlaySound(SE_LEVIATHAN_ATK);
        INIT_BODY(p, &sHitboxDefs_08370C68[11], 1, NULL);
        p->work[2] = 20;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 11));
        PlaySound(SE_LEVIATHAN_ATK);
        INIT_BODY(p, &sHitboxDefs_08370C68[12], 1, NULL);
        p->work[2] = 10;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 12));
        p->work[2] = 10;
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 20));
        p->work[2] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (++p->work[2] == 20) {
        PlaySound(SE_LEVIATHAN_ATK);
        INIT_BODY(p, &sHitboxDefs_08370C68[13], 1, NULL);
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      INIT_BODY(p, &sHitboxDefs_08370C68[14], 1, NULL);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if ((p->body).status & BODY_STATUS_WHITE) {
        SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 16));
        PlaySound(SE_LEVIATHAN_DAMAGE);
        VELOCITY(p)->x = PIXEL(5);
        VELOCITY(p)->y = -PIXEL(1.25);
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      p->pos.x -= VELOCITY(p)->x;
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y += PIXEL(0.25);
      if (Collision_PushOutUp(p->pos.x, p->pos.y + PIXEL(20))) {
        p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(20);
        VELOCITY(p)->y = 0;
        p->mode[1]++;
      }
      break;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = (VELOCITY(p)->x * 7) >> 3;
      p->pos.x -= VELOCITY(p)->x;
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 0));
        p->work[2] = 2;
        p->mode[1]++;
      }
      break;
    }
    case 11: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = (VELOCITY(p)->x * 7) >> 3;
      p->pos.x -= VELOCITY(p)->x;
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM189_LEVIATHAN, 15));
        p->mode[1]++;
      }
      break;
    }
    case 12: {
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x = (VELOCITY(p)->x * 7) >> 3;
      p->pos.x -= VELOCITY(p)->x;
      if (VELOCITY(p)->x <= 3) {
        p->mode[1]++;
      }
      break;
    }
    case 13: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateLastX(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      s16 i;
      LOAD_OBJECT_GRAPHIC_EX(OM253_UNK, 695, 10);
      p->renderPrio = 18;
      SetSpriteAnimation(p, MOTION(OM253_UNK, 0));
      // unk_coord.y は落下の加速度, 96 フレームで速度が 0 になって止まる位置に来るよう, 先に上へずらしておく
      VELOCITY(p)->y = 0;
      UNK_COORD(p)->y = PIXEL(0.063);
      for (i = 0; i < 96; i++) {
        VELOCITY(p)->y += UNK_COORD(p)->y;
        p->pos.y -= VELOCITY(p)->y;
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y -= UNK_COORD(p)->y;
      if (VELOCITY(p)->y == 0) {
        UNK_COORD(p)->x = p->pos.x;
        UNK_COORD(p)->y = p->pos.y;
        p->work[3] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      // 止まった位置 (unk_coord) のまわりを漂う
      UpdateSpriteAnimation(p);
      p->work[3]++;
      p->pos.x = UNK_COORD(p)->x + SIN(p->work[3] + 128) * 2;
      p->pos.y = UNK_COORD(p)->y + SIN(p->work[3] << 1) * 4;
      break;
    }
  }
}

static void Actor_UpdateOldResidentialWeil(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM197_WEIL] = 364;
      gCharaPalIDs[CM197_WEIL] = 6;
      SetSpriteAnimation(p, MOTION(CM197_WEIL, 1));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 2)) {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 3));
        } else {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 1));
        }
      }
      if (p->actor->signals & (1 << 0)) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 1)) {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 2));
        }
      }
      if (!(p->actor->signals & (1 << 0))) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 3)) {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 4));
        }
      }
      if (p->actor->signals & (1 << 1)) {
        if ((((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 1)) || (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 3))) {
          p->mode[1]++;
        }
      }
      break;
    }
    case 2: {
      if (Actor_TeleportOut((Entity*)p, (p->spriteID << 8) | p->motion.id, TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
  }
}

static void Actor_UpdateCopyXSeated(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM179_COPY_X] = 0x200;
      gCharaPalIDs[CM179_COPY_X] = 4;
      SetSpriteAnimation(p, MOTION(CM179_COPY_X, 29));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateNeoArcadiaHarpuia(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM190_HARPUIA] = 0x280;
      gCharaPalIDs[CM190_HARPUIA] = 5;
      SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 0));
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 32));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 0));
      p->pos.x += PIXEL(8);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateNeoArcadiaWeil(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM197_WEIL] = 0x300;
      gCharaPalIDs[CM197_WEIL] = 6;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (Actor_TeleportIn((Entity*)p, MOTION(CM197_WEIL, 1), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 2)) {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 3));
        } else {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 1));
        }
      }
      if (p->actor->signals & (1 << 0)) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 1)) {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 2));
        }
      }
      if (!(p->actor->signals & (1 << 0))) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 3)) {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 4));
        }
      }
      break;
    }
  }
}

static void Actor_UpdateMissileFactoryZero(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->flags |= DISPLAY;
      SetSpriteAnimation(p, MOTION(CM053_ZERO_TELEPORT_END, 3));
      p->renderPrio = 8;
      UpdateSpriteAnimation(p);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (!(p->actor->signals & (1 << 0))) {
        break;
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(CM003_ZERO_DASH, 0));
        CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_START, (p->flags & X_FLIP) != 0);
        PlaySound(SE_DASH_1);
        p->link = NULL;
        p->work[2] = 32;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->link == NULL) {
        p->link = CreateAfterImages((Entity*)p);
      }
      p->pos.x += PIXEL(3.5);
      if (--p->work[2] == 0) {
        if (p->link != NULL) {
          p->link->work[1] = 1;
        }
        SetSpriteAnimation(p, MOTION(CM003_ZERO_DASH, 1));
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (!IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM001_ZERO_DYING, 0));
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 2)) {
        SetSpriteAnimation(p, MOTION(CM051_ZERO_STANCE, 0));
        p->work[2] = 42;
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      p->work[2]--;
      if (p->motion.state == ANIM_NEXT_GOTO) {
        SetSpriteAnimation(p, MOTION(CM052_ZERO_TELEPORT_START, 0));
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        PlaySound(SE_TENSOU);
        SetSpriteAnimation(p, MOTION(CM052_ZERO_TELEPORT_START, 1));
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      p->flags &= ~DISPLAY;
      break;
    }
  }
}

// ミサイル工場のオメガ (第1形態) の本体, 2 本の腕を出し, 合図で光の円を広げたりレーザーを撃ったりする
static void Actor_UpdateMissileFactoryOmega(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      LOAD_OBJECT_GRAPHIC_EX(OM011_OMEGA_RECOVER, 532, 5);
      LOAD_OBJECT_GRAPHIC_EX(OM010_OMEGA_RING, 768, 10);
      SetSpriteAnimation(p, MOTION(OM011_OMEGA_RECOVER, 0));
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(1.5);
      UNK_COORD(p)->x = p->pos.x;
      UNK_COORD(p)->y = p->pos.y;
      CreateScriptActor(p, ACTOR_OMEGA_FRONT_HAND);
      CreateScriptActor(p, ACTOR_OMEGA_BACK_HAND);
      MissileFactory_SetOmega(p);
      gWorld.state[2] = 1;
      p->work[2] = 0;
      p->work[1] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        p->mode[2] = 1;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        p->mode[2] = 2;
        p->work[3] = 6;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[3] == 0) {
        AppendQuake(8, &p->pos);
        PlaySound(SE_UNK_11a);
        p->owner = CreateCircleWindow(&p->pos, CIRCLE_NORMAL, 0);
        ((CircleWindow*)p->owner)->u.circle.winin1 = 0;
        ((CircleWindow*)p->owner)->u.circle.color[0] = 0;
        ((CircleWindow*)p->owner)->u.circle.color[1] = 0;
        ((CircleWindow*)p->owner)->u.circle.color[2] = 0;
        ((CircleWindow*)p->owner)->u.circle.radius = 0;
        p->work[2] = 0;
        p->work[3] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (++p->work[3] == 128) {
        p->work[3] = 126;
      }
      if (p->actor->signals & (1 << 3)) {
        if (p->work[2] > 63) {
          PlaySound(SE_OMEGA_ZX_BUSTER_2);
          StartPaletteAnimation(PANIM_276, 672);
          StartPaletteAnimation(PANIM_278, 224);
        }
        if (p->work[2] > 8) {
          p->work[2] -= 8;
        } else {
          if (p->owner != NULL) {
            ((CircleWindow*)p->owner)->u.circle.erase = TRUE;
          }
          p->owner = NULL;
          p->work[2] = 120;
          p->mode[1]++;
        }
      } else if (p->work[2] < 64) {
        p->work[2] += 16;
      }
      if (p->owner != NULL) {
        if ((p->work[3] & 1) && ((p->work[3] <= 3) || !(RANDOM(gRng) & 1))) {
          ((CircleWindow*)p->owner)->u.circle.radius = SIN(p->work[2]) * 64;
        } else {
          ((CircleWindow*)p->owner)->u.circle.radius = SIN(p->work[2] >> 1) * 24;
          ((CircleWindow*)p->owner)->u.circle.radius += (p->work[3] & 1) * PIXEL(8);
        }
      }
      StepPaletteAnimation(PANIM_276);
      StepPaletteAnimation(PANIM_278);
      if (p->actor->signals & (1 << 2)) {
        UNK_COORD(p)->x -= 8;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (p->work[3] != 0) {
        p->work[3]--;
      }
      StepPaletteAnimation(PANIM_276);
      if (((u8)StepPaletteAnimation(PANIM_278) == 4) && (p->work[3] == 0)) {
        RemovePaletteAnimation(PANIM_276);
        RemovePaletteAnimation(PANIM_278);
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      StartPaletteAnimation(PANIM_272, 672);
      StartPaletteAnimation(PANIM_279, 224);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      StepPaletteAnimation(PANIM_272);
      if ((u8)StepPaletteAnimation(PANIM_279) == 3) {
        RemovePaletteAnimation(PANIM_272);
        RemovePaletteAnimation(PANIM_279);
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      StartPaletteAnimation(PANIM_271, 672);
      StartPaletteAnimation(PANIM_277, 224);
      StepPaletteAnimation(PANIM_271);
      StepPaletteAnimation(PANIM_277);
      RemovePaletteAnimation(PANIM_271);
      RemovePaletteAnimation(PANIM_277);
      p->work[3] = 60;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      if (p->work[3] != 0) {
        p->work[3]--;
        break;
      }
      p->mode[2] = 3;
      if (p->actor->signals & (1 << 4)) {
        p->mode[2] = 4;
        VELOCITY(p)->x = 0;
        p->work[3] = 30;
        p->mode[1]++;
      }
      break;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (p->work[3] != 0) {
        p->work[3]--;
        break;
      }
      if (p->actor->signals & (1 << 5)) {
        p->actor->signals &= ~(1 << 5);
        CreateOmega1wLaserAt(p->pos.x, p->pos.y - PIXEL(100), 30);
      }
      if (p->actor->signals & (1 << 6)) {
        p->actor->signals &= ~(1 << 6);
        CreateOmega1wLaserAt(p->pos.x, p->pos.y - PIXEL(100), 40);
      }
      if (p->actor->signals & (1 << 7)) {
        p->actor->signals &= ~(1 << 7);
        CreateOmega1wLaserAt(p->pos.x, p->pos.y - PIXEL(100), 50);
      }
      if (p->actor->signals & (1 << 4)) {
        if (VELOCITY(p)->x < 96) {
          VELOCITY(p)->x += 8;
        }
      } else if (VELOCITY(p)->x != 0) {
        VELOCITY(p)->x -= 4;
      }
      UNK_COORD(p)->x -= VELOCITY(p)->x;
      break;
    }
  }
  p->work[1]++;
  if (p->work[1] & 1) {
    p->flags |= DISPLAY;
  } else {
    p->flags &= ~DISPLAY;
  }
  if (!((p->mode[1] == 4) || (p->mode[1] == 5) || (p->mode[1] == 6) || (p->mode[1] == 7) || (p->mode[1] == 8))) {
    p->work[2]++;
    p->pos.x = UNK_COORD(p)->x;
    p->pos.y = UNK_COORD(p)->y + SIN(p->work[2]);
  } else {
    AppendQuake(2, &p->pos);
    p->pos.x = UNK_COORD(p)->x + (RANDOM(gRng) & 0x1FF);
    p->pos.y = UNK_COORD(p)->y + (RANDOM(gRng) & 0x1FF);
    if (p->owner != NULL) {
      p->owner->pos.x = p->pos.x;
      p->owner->pos.y = p->pos.y - PIXEL(64);
    }
  }
}

static void Actor_UpdateOmegaFrontHand(Solid* p) {
  Entity* q = p->owner;
  switch (p->mode[1]) {
    case 0: {
      gObjectTilenums[OM009_OMEGA_HAND] = 570;
      gObjectPalIDs[OM009_OMEGA_HAND] = 5;
      LOAD_OBJECT_GRAPHIC(OM009_OMEGA_HAND);
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      p->renderPrio = 28;
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[2]++;
      p->pos.x = q->pos.x + PIXEL(21);
      p->pos.y = q->pos.y - PIXEL(56) + SIN(p->work[2]);
      if ((q->mode[2] == 1) || (q->mode[2] == 4)) {
        p->mode[1]++;
      }
      break;
    }
    case 2:
    case 6: {
      if (q->mode[2] == 4) {
        PlaySound(SE_HANU_REFLECT);
      }
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 2));
      p->angle = 0x28;
      SET_FACING(p, FALSE);
      p->work[2] = 6;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3:
    case 7: {
      UpdateSpriteAnimation(p);
      p->pos.x = q->pos.x + PIXEL(5);
      p->pos.y = q->pos.y - PIXEL(72);
      if (q->mode[2] == 4) {
        if (p->work[2] != 0) {
          p->work[2]--;
          if ((p->work[2] / 3) & 1) {
            p->pos.x -= PIXEL(2);
            p->pos.y -= PIXEL(2);
          }
        }
      } else if (--p->work[2] == 0) {
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      PlaySound(SE_HANU_REFLECT);
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      p->angle = 0x58;
      p->work[2] = 12;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      p->pos.x = q->pos.x + PIXEL(1);
      p->pos.y = q->pos.y - PIXEL(88);
      if (p->work[2] != 0) {
        p->work[2]--;
        if ((p->work[2] / 3) & 1) {
          p->pos.x -= PIXEL(2);
          p->pos.y -= PIXEL(2);
        }
      }
      if (q->mode[2] == 2) {
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      PlaySound(SE_HANU_REFLECT);
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      p->angle = 0x20;
      SET_FACING(p, TRUE);
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      p->pos.x = q->pos.x + PIXEL(41);
      p->pos.y = q->pos.y - PIXEL(60);
      p->work[2]++;
      if ((p->work[2] / 3) & 1) {
        p->pos.x -= PIXEL(1);
        p->pos.y -= PIXEL(1);
      }
      if (q->mode[2] == 3) {
        p->mode[1]++;
      }
      break;
    }
    case 10: {
      PlaySound(SE_HANU_REFLECT);
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      SET_FACING(p, FALSE);
      UpdateSpriteAnimation(p);
      p->mode[1] = 1;
      break;
    }
  }
}

static void Actor_UpdateOmegaBackHand(Solid* p) {
  Entity* q = p->owner;
  switch (p->mode[1]) {
    case 0: {
      gObjectTilenums[OM009_OMEGA_HAND] = 570;
      gObjectPalIDs[OM009_OMEGA_HAND] = 5;
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      p->spr.oam.priority = 3;
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x = q->pos.x - PIXEL(19);
      p->pos.y = q->pos.y - PIXEL(58) + SIN(p->work[2]);
      if ((q->mode[2] == 1) || (q->mode[2] == 4)) {
        p->mode[1]++;
      }
      break;
    }
    case 2:
    case 6: {
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      p->angle = 0x30;
      SET_FACING(p, FALSE);
      p->work[2] = 6;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3:
    case 7: {
      UpdateSpriteAnimation(p);
      p->pos.x = q->pos.x - PIXEL(35);
      p->pos.y = q->pos.y - PIXEL(74);
      if (q->mode[2] == 4) {
        if (p->work[2] != 0) {
          p->work[2]--;
          if ((p->work[2] / 3) & 1) {
            p->pos.x += PIXEL(2);
            p->pos.y -= PIXEL(2);
          }
        }
      } else if (--p->work[2] == 0) {
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 1));
      p->angle = 0x58;
      SET_FACING(p, TRUE);
      p->spr.oam.priority = 2;
      p->renderPrio = 29;
      p->work[2] = 12;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      p->pos.x = q->pos.x - PIXEL(7);
      p->pos.y = q->pos.y - PIXEL(90);
      if (p->work[2] != 0) {
        p->work[2]--;
        if ((p->work[2] / 3) & 1) {
          p->pos.x += PIXEL(2);
          p->pos.y -= PIXEL(2);
        }
      }
      if (q->mode[2] == 2) {
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      EnableSpriteAnimation_Rotatable(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      p->angle = 0x20;
      SET_FACING(p, FALSE);
      p->spr.oam.priority = 3;
      p->work[2] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      p->pos.x = q->pos.x - PIXEL(27);
      p->pos.y = q->pos.y - PIXEL(68);
      p->work[2]++;
      if ((p->work[2] / 3) & 1) {
        p->pos.x += PIXEL(1);
        p->pos.y -= PIXEL(1);
      }
      if (q->mode[2] == 3) {
        p->mode[1]++;
      }
      break;
    }
    case 10: {
      EnableSpriteAnimation_Normal(p);
      SetSpriteAnimation(p, MOTION(OM009_OMEGA_HAND, 0));
      UpdateSpriteAnimation(p);
      p->mode[1] = 0;
      break;
    }
  }
}

static void Actor_UpdateMissileFactoryDarkElf(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      VELOCITY(p)->x = p->pos.x;
      VELOCITY(p)->y = p->pos.y;
      LOAD_OBJECT_GRAPHIC_EX(OM081_DARK_ELF, 702, 6);
      EnableSpriteAnimation_Affine(p);
      SetSpriteAnimation(p, MOTION(OM081_DARK_ELF, 0));
      p->work[2] = 0;
      p->work[3] = 1;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->work[3]++;
      if ((p->work[3] & 15) == 0) {
        CreateActorVFX(ACTOR_VFX_DARK_ELF_SPARKLE, 0, p->pos.x, p->pos.y);
      }
      if (p->actor->signals & (1 << 0)) {
        VELOCITY(p)->x += PIXEL(0.375);
      }
      if (p->actor->signals & (1 << 1)) {
        p->work[3] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      u16 mag;
      UpdateSpriteAnimation(p);
      VELOCITY(p)->x += PIXEL(0.5);
      p->work[3]++;
      mag = Q8(2) - (COS(p->work[3]) >> 8);
      (p->spr).mag.x = (mag > Q8(1.125)) ? Q8(1.125) : mag;
      (p->spr).mag.y = (COS(p->work[3]) + Q8(1)) >> 1;
      if (p->work[3] > 80) {
        p->flags &= ~DISPLAY;
        p->mode[1]++;
      }
      break;
    }
  }
  p->work[2]++;
  p->pos.x = VELOCITY(p)->x + COS(p->work[2]) * 2;
  p->pos.y = VELOCITY(p)->y + SIN(p->work[2] << 1) * 4;
}

static void Actor_UpdateMissileFactoryHarpuia(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM190_HARPUIA] = 960;
      gCharaPalIDs[CM190_HARPUIA] = 9;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (Actor_TeleportIn((Entity*)p, MOTION(CM190_HARPUIA, 0), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 1));
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        PlaySound(SE_UNK_101);
      }
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 2));
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 3));
        p->work[2] = 64;
        UNK_COORD(p)->y = p->pos.y;
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      UNK_COORD(p)->y -= SIN(p->work[2]);
      p->pos.y = (p->pos.y * 7 + UNK_COORD(p)->y) >> 3;
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 17));
        p->work[2] = 0;
        VELOCITY(p)->y = p->pos.y;
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        PlaySound(SE_UNK_124);
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 18));
        p->mode[1]++;
      }
      break;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        StopSound(SE_UNK_124);
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 19));
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        INIT_BODY(p, &sHitboxDefs_08370C68[15], 1, NULL);
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 3));
        VELOCITY(p)->x = 0;
        p->work[3] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      UpdateSpriteAnimation(p);
      if (VELOCITY(p)->x != 0) {
        VELOCITY(p)->x += PIXEL(0.125);
        if (VELOCITY(p)->x > PIXEL(7)) {
          VELOCITY(p)->x = PIXEL(7);
        }
        VELOCITY(p)->y += VELOCITY(p)->x;
        if (Collision_PushOutUp(p->pos.x, VELOCITY(p)->y)) {
          VELOCITY(p)->y = Collision_FindFloorY(p->pos.x, VELOCITY(p)->y);
        }
      }
      if (p->work[3] != 0) {
        p->work[3]--;
        if (p->work[3] & 2) {
          PaintEntityWhite((Entity*)p);
        } else {
          UpdateEntityPaletteID((Entity*)p);
        }
        if (p->work[3] == 22) {
          SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 13));
        }
      }
      if (p->actor->signals & (1 << 2)) {
        p->pos.y = Collision_FindFloorY(p->pos.x, VELOCITY(p)->y);
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 14));
        p->mode[1]++;
      } else if ((p->body).status & BODY_STATUS_WHITE) {
        SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 12));
        p->work[3] = 30;
        VELOCITY(p)->x++;
        if (!isSoundPlaying(SE_HARPUIA_DAMAGE)) {
          PlaySound(SE_HARPUIA_DAMAGE);
        }
      }
      break;
    }
    case 10: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 3)) {
        p->mode[1]++;
      }
      break;
    }
    case 11: {
      if (Actor_TeleportOut((Entity*)p, MOTION(CM190_HARPUIA, 11), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 12: {
      break;
    }
  }
  if ((p->mode[1] == 6) || (p->mode[1] == 7) || (p->mode[1] == 8) || (p->mode[1] == 9)) {
    p->work[2]++;
    UNK_COORD(p)->y = VELOCITY(p)->y + SIN(p->work[2]) * 4;
    p->pos.y = (p->pos.y * 7 + UNK_COORD(p)->y) >> 3;
  }
}

static void Actor_UpdateAreaX2X(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      s32 i;
      LOAD_OBJECT_GRAPHIC_EX(OM184_X, 576, 6);
      SetSpriteAnimation(p, MOTION(OM184_X, 0));
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(24);
      if (p->work[1] != 0) {
        SetSpriteAnimation(p, MOTION(OM184_X, 2));
        VELOCITY(p)->y = 0;
        p->mode[1] = 3;
        break;
      }
      VELOCITY(p)->y = 0;
      UNK_COORD(p)->y = PIXEL(0.063);
      for (i = 0; i < 96; i++) {
        VELOCITY(p)->y += UNK_COORD(p)->y;
        p->pos.y -= VELOCITY(p)->y;
      }
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y -= UNK_COORD(p)->y;
      if (VELOCITY(p)->y == 0) {
        gPaletteManager.unk_404 = 64;
        gPaletteManager.unk_406 = 448;
        SetSpriteAnimation(p, MOTION(OM184_X, 1));
        VELOCITY(p)->y = 0;
        p->flags |= DISPLAY;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM184_X, 2));
        PlaySound(SE_ORIGINAL_X_APPEAR);
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM184_X, 2));
      }
      if ((RANDOM(gRng) & 0x1F) == 0) {
        SetSpriteAnimation(p, MOTION(OM184_X, 3));
      }
      if (p->actor->signals & (1 << 0)) {
        StopSound(SE_ORIGINAL_X_APPEAR);
        gPaletteManager.unk_404 = 64;
        gPaletteManager.unk_406 = 448;
        SetSpriteAnimation(p, MOTION(OM184_X, 0));
        p->spr.c = UNK_COORD(p);
        p->flags |= DISPLAY;
        VELOCITY(p)->y = -PIXEL(1);
        p->work[3] = 64;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        p->pos.y += VELOCITY(p)->y;
        if (Camera_GetDistance(CAM, &p->pos) >= PIXEL(16)) {
          p->flags &= ~DISPLAY;
          p->mode[1]++;
        }
      }
      break;
    }
    case 5: {
      break;
    }
  }
  if ((((p->spriteID << 8) | p->motion.id) == MOTION(OM184_X, 0)) && (VELOCITY(p)->y < 0)) {
    p->work[3]++;
    UNK_COORD(p)->x = p->pos.x + COS(p->work[3]) * 4;
    UNK_COORD(p)->y = p->pos.y - SIN(p->work[3] << 1) * 8;
  }
}

static void Actor_UpdateResistanceMob58(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      LOAD_OBJECT_GRAPHIC(OM140_RESISTANCE_MOB);
      SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 6));
      UpdateSpriteAnimation(p);
      if (p->work[1] != 0) {
        p->mode[1] = 5;
        break;
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 5));
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SET_FACING(p, FALSE);
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        SET_FACING(p, TRUE);
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 6));
        UpdateSpriteAnimation(p);
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      if (Camera_GetDistance(CAM, &p->pos) >= PIXEL(16)) {
        p->flags &= ~DISPLAY;
        p->flags &= ~FLIPABLE;
        EXIT_BODY(p);
        SET_SOLID_ROUTINE(p, ENTITY_DISAPPEAR);
      }
      break;
    }
  }
}

static void Actor_UpdateResistanceMob59(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      LOAD_OBJECT_GRAPHIC(OM140_RESISTANCE_MOB);
      SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 7));
      UNK_COORD(p)->x = p->pos.x;
      p->pos.x = CAM->pos.x + PIXEL(136) - 1;
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x -= PIXEL(1);
      if (p->pos.x < UNK_COORD(p)->x) {
        p->pos.x = UNK_COORD(p)->x;
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 5));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (!(p->actor->signals & (1 << 0))) {
        break;
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 3: {
      if (Actor_TeleportOut((Entity*)p, MOTION(OM140_RESISTANCE_MOB, 5), FALSE) != 0) {
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      break;
    }
  }
}

static void Actor_UpdateSubArcadiaWeil(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM197_WEIL] = 704;
      gCharaPalIDs[CM197_WEIL] = 9;
      SetSpriteAnimation(p, MOTION(CM197_WEIL, 1));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 2)) {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 3));
        } else {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 1));
        }
      }
      if (p->actor->signals & (1 << 0)) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 1)) {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 2));
        }
      }
      if (!(p->actor->signals & (1 << 0))) {
        if (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 3)) {
          SetSpriteAnimation(p, MOTION(CM197_WEIL, 4));
        }
      }
      if (p->actor->signals & (1 << 1)) {
        if ((((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 1)) || (((p->spriteID << 8) | p->motion.id) == MOTION(CM197_WEIL, 3))) {
          p->mode[1]++;
        }
      }
      break;
    }
    case 2: {
      if (Actor_TeleportOut((Entity*)p, (p->spriteID << 8) | p->motion.id, TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
  }
}

static void Actor_UpdateHarpuia61(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      gCharaTilenums[CM190_HARPUIA] = 0x240;
      gCharaPalIDs[CM190_HARPUIA] = 6;
      SetSpriteAnimation(p, MOTION(CM190_HARPUIA, 0));
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      if (Actor_TeleportOut((Entity*)p, MOTION(CM190_HARPUIA, 0), TRUE) != 0) {
        p->mode[1]++;
      }
      break;
    }
  }
}

static void Actor_UpdateZero62(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      SetSpriteAnimation(p, MOTION(CM000_ZERO_NEUTRAL, 0));
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 0)) {
        SetSpriteAnimation(p, MOTION(CM051_ZERO_STANCE, 0));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (p->motion.state == ANIM_NEXT_GOTO) {
        SetSpriteAnimation(p, MOTION(CM196_ZERO_WALK, 0));
        p->work[2] = 0;
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      p->pos.x += PIXEL(0.375);
      if (p->motion.state == ANIM_NEXT_GOTO) {
        p->work[2]++;
      }
      if (p->work[2] == 2) {
        SetSpriteAnimation(p, MOTION(CM051_ZERO_STANCE, 3));
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        SetSpriteAnimation(p, MOTION(CM051_ZERO_STANCE, 1));
        p->mode[1]++;
      }
      break;
    }
    case 5: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        p->mode[1]++;
      }
      break;
    }
    case 6: {
      SetSpriteAnimation(p, MOTION(CM003_ZERO_DASH, 1));
      SET_FACING(p, FALSE);
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 7: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(CM003_ZERO_DASH, 0));
        CreatePlayerVFX(&p->pos, PLAYER_VFX_DASH_START, (p->flags & X_FLIP) != 0);
        PlaySound(SE_DASH_1);
        p->link = NULL;
        p->mode[1]++;
      }
      break;
    }
    case 8: {
      UpdateSpriteAnimation(p);
      if (p->link == NULL) {
        p->link = CreateAfterImages((Entity*)p);
      }
      p->pos.x -= PIXEL(3.5);
      if (p->pos.x < CAM->pos.x - PIXEL(152)) {
        if (p->link != NULL) {
          p->link->work[1] = 1;
        }
        p->flags &= ~DISPLAY;
        p->mode[1]++;
      }
      break;
    }
    case 9: {
      break;
    }
  }
}

static void Actor_UpdateCerveau63(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      LOAD_OBJECT_GRAPHIC(OM194_CERVEAU);
      SetSpriteAnimation(p, MOTION(OM194_CERVEAU, 3));
      p->pos.y = Collision_FindFloorY(p->pos.x + PIXEL(160), p->pos.y);
      p->work[2] = 90;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += PIXEL(0.5);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM194_CERVEAU, 0));
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateResistanceMob64(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      SET_OBJECT_VRAM(OM140_RESISTANCE_MOB, 640, 7);
      if (p->work[1] == 0) {
        LOAD_OBJECT_GRAPHIC(OM140_RESISTANCE_MOB);
      }
      SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 2));
      if (p->work[1] & 2) {
        p->renderPrio = 15;
      }
      UNK_COORD(p)->x = p->pos.x;
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y);
      if (p->work[1] & 1) {
        VELOCITY(p)->x = PIXEL(1);
        p->pos.x = CAM->pos.x - PIXEL(136);
      } else {
        VELOCITY(p)->x = -PIXEL(1);
        p->pos.x = CAM->pos.x + PIXEL(136) - 1;
      }
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.x += VELOCITY(p)->x;
      if (((VELOCITY(p)->x < 0) && (p->pos.x <= UNK_COORD(p)->x)) || ((VELOCITY(p)->x > 0) && (p->pos.x >= UNK_COORD(p)->x))) {
        p->pos.x = UNK_COORD(p)->x;
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 0));
        p->work[2] = 8;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (--p->work[2] == 0) {
        SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 1));
        UpdateSpriteAnimation(p);
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      if (!(p->actor->signals & (1 << 0))) {
        break;
      }
      SetSpriteAnimation(p, MOTION(OM140_RESISTANCE_MOB, 3));
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      break;
    }
  }
}

static void Actor_UpdateResistanceBaseX(Solid* p) {
  switch (p->mode[1]) {
    case 0: {
      s32 i;
      LOAD_OBJECT_GRAPHIC_EX(OM184_X, 896, 8);
      SetSpriteAnimation(p, MOTION(OM184_X, 0));
      p->pos.y = Collision_FindFloorY(p->pos.x, p->pos.y) - PIXEL(24);
      VELOCITY(p)->y = 0;
      UNK_COORD(p)->y = PIXEL(0.063);
      for (i = 0; i < 96; i++) {
        VELOCITY(p)->y += UNK_COORD(p)->y;
        p->pos.y -= VELOCITY(p)->y;
      }
      p->work[3] = 0;
      p->mode[1]++;
      FALLTHROUGH;
    }
    case 1: {
      UpdateSpriteAnimation(p);
      p->pos.y += VELOCITY(p)->y;
      VELOCITY(p)->y -= UNK_COORD(p)->y;
      if (VELOCITY(p)->y == 0) {
        gPaletteManager.unk_404 = 64;
        gPaletteManager.unk_406 = 448;
        SetSpriteAnimation(p, MOTION(OM184_X, 1));
        VELOCITY(p)->y = 0;
        p->flags |= DISPLAY;
        p->mode[1]++;
      }
      break;
    }
    case 2: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM184_X, 2));
        PlaySound(SE_ORIGINAL_X_APPEAR);
        p->mode[1]++;
      }
      break;
    }
    case 3: {
      UpdateSpriteAnimation(p);
      if (IsSpriteAnimEnd(p)) {
        SetSpriteAnimation(p, MOTION(OM184_X, 2));
      }
      if ((RANDOM(gRng) & 0x1F) == 0) {
        SetSpriteAnimation(p, MOTION(OM184_X, 3));
      }
      if (p->actor->signals & (1 << 0)) {
        StopSound(SE_ORIGINAL_X_APPEAR);
        gPaletteManager.unk_404 = 64;
        gPaletteManager.unk_406 = 448;
        SetSpriteAnimation(p, MOTION(OM184_X, 0));
        p->spr.c = UNK_COORD(p);
        p->flags |= DISPLAY;
        VELOCITY(p)->y = -PIXEL(1);
        p->work[3] = 64;
        p->mode[1]++;
      }
      break;
    }
    case 4: {
      UpdateSpriteAnimation(p);
      if (p->actor->signals & (1 << 1)) {
        p->pos.y += VELOCITY(p)->y;
        if (Camera_GetDistance(CAM, &p->pos) >= PIXEL(16)) {
          p->flags &= ~DISPLAY;
          p->mode[1]++;
        }
      }
      break;
    }
    case 5: {
      break;
    }
  }
  if ((((p->spriteID << 8) | p->motion.id) == MOTION(OM184_X, 0)) && (VELOCITY(p)->y < 0)) {
    p->work[3]++;
    UNK_COORD(p)->x = p->pos.x + COS(p->work[3]) * 4;
    UNK_COORD(p)->y = p->pos.y - SIN(p->work[3] << 1) * 8;
  }
}

static const HitboxDef sSpacecraftDebrisHitboxDef = {
  kind : HITBOX_ATTACK,
  faction : FACTION_ALLY,
  damage : 1,
  remaining : 0,
  layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
  range : {PIXEL(0), PIXEL(8), PIXEL(32), PIXEL(16)},
};

static const HitboxDef sCrashedPantheonHitboxDef = {
  kind : HITBOX_HURT,
  faction : FACTION_ENEMY,
  attr : {hurtMask : 0xFFFFFFFF},
  hitzone : 1,
  remaining : 1,
  range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
};

static const BrokenPartDef sProloguePantheonBrokenParts[4] = {
    {
     m : MOTION(OM019_PANTHEON_HUNTER, 6),
     lifetime : 0xFF,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(0.5), PIXEL(-5)},
     velocityRandMask : {0xFF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(2), PIXEL(2)},
     },
    {
     m : MOTION(OM019_PANTHEON_HUNTER,                                7),
     lifetime : 0xFE,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(0.5), PIXEL(-2)},
     velocityRandMask : {0x7F, 0x7F},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(2), PIXEL(2)},
     },
    {
     m : MOTION(OM019_PANTHEON_HUNTER,  8),
     lifetime : 0xFE,
     flags : BROKEN_PART_DIE_PUFF | BROKEN_PART_BLINK,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(1), PIXEL(-3)},
     velocityRandMask : {0x1FF, 0x1FF},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(2), PIXEL(2)},
     },
    {
     m : MOTION(OM019_PANTHEON_HUNTER, 5),
     lifetime : 0xFF,
     flags : BROKEN_PART_DIE_EXPLOSION,
     offset : {PIXEL(0), PIXEL(0)},
     velocity : {PIXEL(0), PIXEL(0)},
     velocityRandMask : {0, 0},
     accel : {PIXEL(0), PIXEL(0.25)},
     wallCheckDist : {PIXEL(8), PIXEL(2)},
     },
};  // 0x08370AE8

static const HitboxDef sHitboxDefs_08370B58[11] = {
    [0] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(32)},
           },
    [1] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_BOSS,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
           },
    [2] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(120)},
           },
    [3] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           attr : {atk : {comboLv : 1}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(120)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           attr : {atk : {comboLv : 2}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(120)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           attr : {atk : {comboLv : 3}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(120)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           attr : {atk : {comboLv : 4}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(120)},
           },
    [7] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           attr : {atk : {comboLv : 5}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(120)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           attr : {atk : {comboLv : 6}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(120)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           attr : {atk : {comboLv : 7}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(120)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ALLY,
           damage : 1,
           attr : {atk : {comboLv : 8}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(32), PIXEL(120)},
           },
};  // 0x08370B58

static const Rect sMissilePlatformSize = {PIXEL(8), PIXEL(8), PIXEL(16), PIXEL(16)};  // 0x08370C60

static const HitboxDef sHitboxDefs_08370C68[16] = {
    [0] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
           },
    [1] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), -PIXEL(128), PIXEL(120)},
           },
    [2] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
           },
    [3] = {
           kind : HITBOX_HURT,
           faction : FACTION_ENEMY,
           role : ROLE_PLAYER,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(14), PIXEL(16), PIXEL(28)},
           },
    [4] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(24), -PIXEL(16), PIXEL(16), PIXEL(16)},
           },
    [5] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           attr : {atk : {comboLv : 1}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(24), -PIXEL(16), PIXEL(16), PIXEL(16)},
           },
    [6] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           attr : {atk : {comboLv : 2}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(24), -PIXEL(16), PIXEL(16), PIXEL(16)},
           },
    [7] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
           },
    [8] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
           },
    [9] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           attr : {atk : {comboLv : 1}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
           },
    [10] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           attr : {atk : {comboLv : 2}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(16)},
           },
    [11] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(24), -PIXEL(16), PIXEL(16), PIXEL(16)},
           },
    [12] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           attr : {atk : {comboLv : 1}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(24), -PIXEL(16), PIXEL(16), PIXEL(16)},
           },
    [13] = {
           kind : HITBOX_ATTACK,
           faction : FACTION_ENEMY,
           damage : 1,
           attr : {atk : {comboLv : 2}},
           remaining : 0,
           layer : {atk : ATK_LAYER(ATK_NORMAL, ELEMENT_NONE)},
           range : {-PIXEL(24), -PIXEL(16), PIXEL(16), PIXEL(16)},
           },
    [14] = {
           kind : HITBOX_HURT,
           faction : FACTION_ALLY,
           role : ROLE_PLAYER,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
           },
    [15] = {
           kind : HITBOX_HURT,
           faction : FACTION_NEUTRAL,
           attr : {hurtMask : 0xFFFFFFFF},
           hitzone : 1,
           remaining : 0,
           range : {PIXEL(0), -PIXEL(16), PIXEL(16), PIXEL(32)},
           },
};  // 0x08370C68

static const s32 sBossHumanRadii[8] = {56, 32, 48, 64, 56, 48, 72, 48};

static const Coords32 sInjuredOmegaExplosionOffset = {PIXEL(0), PIXEL(-24)};

static const Rect sLastLeviathanColliderSize = {PIXEL(0), PIXEL(0), PIXEL(16), PIXEL(40)};
