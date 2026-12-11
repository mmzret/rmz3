#ifndef __INCLUDE_WEAPON_H__
#define __INCLUDE_WEAPON_H__

#include "constants/constants.h"
#include "entity.h"
#include "entity_macros.h"
#include "gba/gba.h"
#include "hitbox.h"
#include "player.h"
#include "weapon_id.h"

// Entity.kind = 1(ENTITY_WEAPON), ゼロの武器
struct Weapon {
  HITBOX_ENTITY_HDR;  // 0x00
  u8 buffer[56];      // 0xB4
};
static_assert(sizeof(struct Weapon) == 236);

extern EntityHeader* gWeaponHeaderPtr;
extern Weapon gWeapons[24];

void InitWeaponHeader(EntityHeader* h, Weapon* w, s16 len);

// sSaberActions(0835f010)'s idx
#define SABER_TRIPLE_1 0
#define SABER_TRIPLE_2 1
#define SABER_TRIPLE_3 2
#define SABER_WALK 3
#define SABER_DASH 4
#define SABER_AIR 5
#define SABER_WALL 6
#define SABER_LADDER 7
#define SABER_CHARGE 8
#define SABER_CHARGE_AIR 9
#define SABER_CHARGE_WALL 10
#define SABER_CHARGE_LADDER 11
#define SABER_SLASH_UP 12
#define SABER_ZANEIDAN 13    // Throw Blade
#define SABER_TENRETUJIN 14  // Split heavens
#define SABER_TENRETUJIN_FIRE 15
#define SABER_TENRETUJIN_2 16
#define SABER_TENRETUJIN_FIRE_2 17
#define SABER_REPUGEKI 18  // Gale Attack
#define SABER_UNK_19 19
#define SABER_AIR_ROLLING 20
#define SABER_DASH_ROLLING 21
#define SABER_SMASH 22  // ラクサイガ
#define SABER_SMASH_ELEC 23
#define SABER_ACTION_COUNT SABER_SMASH_ELEC + 1

typedef void (*WeaponFunc)(Weapon*);
typedef WeaponFunc WeaponRoutine[5];
extern const WeaponRoutine* const gWeaponFnTable[WEAPON_MOVE_COUNT];

#define INIT_WEAPON_ROUTINE(entity, entityID) INIT_ENTITY_ROUTINE(gWeaponFnTable, entity, entityID)
#define SET_WEAPON_ROUTINE(entity, modeID) SET_ENTITY_ROUTINE(gWeaponFnTable, entity, modeID)

extern const u16 gWeaponTileNum[WEAPON_KINDS];
extern const u8 gWeaponPalIDs[WEAPON_KINDS];

void DeleteWeapon(Entity*);
void SetWeaponElement(u16 n, u16 val);
void KillAllWeapons(WeaponFunc);

Weapon* CreateBlizzardArrow(Player* player, Coords32* pos, u8 n, bool8 xflip);

void ZSaber_Delete(Weapon*);
void ShieldFly_Delete(HitboxEntity*);

// CreateWeaponBuster の kind, バスターの攻撃の種類 (ZBuster の work[0]), 0..2 はチャージの段階と同じ並び
enum ZBusterKind {
  BUSTER_LEMON,           // ノーマルショット
  BUSTER_SEMI_CHARGE,     // セミチャージショット
  BUSTER_FULL_CHARGE,     // フルチャージショット
  BUSTER_REFLECT_LASER,   // EXスキル リフレクトレーザー (EXSKILL_ID_LASER)
  BUSTER_BURST_SHOT,      // EXスキル バーストショット (EXSKILL_ID_BURST)
  BUSTER_BLIZZARD_ARROW,  // EXスキル ブリザードアロー (EXSKILL_ID_BLIZZ)
  BUSTER_KIND_COUNT,
};

Weapon* CreateWeaponBuster(Player* z, Coords32* c, u8 kind, bool8 xflip, bool8 yflip);
Weapon* CreateWeaponSaber(Player* z, u8 action);
Weapon* Zero_CreateBuster(Player* z, s32 x, s32 y, bool8 isDirRight);
Entity* CreateWeaponShieldGuard(Player* z, u8 n);
Weapon* CreateWeaponRod(Player* z);

// CreateWeaponShieldFly の kind, シールドの投げ方
typedef enum {
  SHIELD_FLY_NORMAL = 0,  // 普通に投げる
  SHIELD_FLY_SWEEP = 1,   // クロールシールド
  SHIELD_FLY_ORBIT = 2,   // サーキュラシールド
} ShieldFlyKind;

Entity* CreateWeaponShieldFly(Player* z, u8 kind);
Entity* CreateShieldSweep(Player* z, Entity* q, u8 n);
Weapon* CreateShieldSweepElec(Player* z, s32 x, s32 y);
Entity* CreateSmashElec(Player* z, Coords32* c, u8 leftOrRight);
Weapon* CreateThrowBlade(Player* z, Weapon* w, bool8 isIce);
Entity* CreateSaberWave(Player* z, Weapon* w, bool8 r2);
void CreateMinigameFireball(s32 x, s32 y);

u8 Zero_CalcBusterBonus(Player*);
u8 Zero_CalcSaberBonus(Player*);
u8 Zero_CalcRodBonus(Player*);
u8 Zero_CalcShieldBonus(Player*);

typedef struct WeaponCommon {
  HITBOX_ENTITY_HDR;
  struct WeaponCommonProps {
    Player* z;
    /*
      props[n][0]: 属性？
      props[n][1]: 攻撃力？
      props[n][2]: bit6: イレタスの効果が乗っているか
    */
    u8 props[2][8];
    u8 unk_c8[36];
  } props;  // props (56bytes, offset: 0xB4..)
} WeaponCommon;
static_assert(sizeof(WeaponCommon) == sizeof(Weapon));

void DrawWeapon(Renderer*);

#endif  // __INCLUDE_WEAPON_H__
