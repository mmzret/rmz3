#include "game/minigame.h"

#include "bg.h"
#include "blend.h"
#include "enemy.h"
#include "entity_system.h"
#include "game.h"
#include "global.h"
#include "hud.h"
#include "mosaic.h"
#include "palette.h"
#include "palette_animation.h"
#include "pickup.h"
#include "player.h"
#include "process.h"
#include "projectile.h"
#include "sprite.h"
#include "vfx.h"
#include "weapon.h"
#include "window.h"
#include "world.h"

void World_Exit(void);

static void Minigame_Init(GameState*);
static void Minigame_Update(GameState*);
static void Minigame_Exit(GameState*);

void Scene_Minigame(GameState* g) {
  static const GameLoopFunc sMinigameSteps[3] = {
      Minigame_Init,
      Minigame_Update,
      Minigame_Exit,
  };
  (sMinigameSteps[g->mode[2]])(g);
}

void ZeroMinigame_Init(GameState* g);
void CielMinigame_Init(GameState* g);
void CopyXMinigame_Init(GameState* g);
void HarpuiaMinigame_Init(GameState* g);
void FefnirMinigame_Init(GameState* g);
void LeviathanMinigame_Init(GameState* g);
void PhantomMinigame_Init(GameState* g);

static void Minigame_Init(GameState* g) {
  static const GameLoopFunc sMinigameInits[MINIGAME_COUNT] = {
      [MINIGAME_ZERO] = ZeroMinigame_Init,
      [MINIGAME_CIEL] = CielMinigame_Init,
      [MINIGAME_COPY_X] = CopyXMinigame_Init,
      [MINIGAME_HARPUIA] = HarpuiaMinigame_Init,
      [MINIGAME_FEFNIR] = FefnirMinigame_Init,
      [MINIGAME_LEVIATHAN] = LeviathanMinigame_Init,
      [MINIGAME_PHANTOM] = PhantomMinigame_Init,
  };

  ViewCenter* viewCenter = &g->viewCenterUI;
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
  gPaletteManager.post_process = NULL;
  RemoveAllPaletteAnimations();
  gBlendRegBuffer.bldcnt = 0;
  gWindowRegBuffer.dispcnt = 0;
  gWindowRegBuffer.winin[2] = 0xFF;
  gMOSAIC = 0x0;
  gPaletteManager.buf[0] = RGB_BLACK;
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_BLACK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BGMODE_MASK;
  gVideoRegBuffer.dispcnt &= ~DISPCNT_BG_ALL_ON;
  gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
  g->fieldFrame = 0xFFFFFFFF;
  g->inMenu = FALSE;
  ViewCenter_Init(viewCenter, &g->unk_0dc4, 0, 0);
  Renderer_Init(&g->rendererMain);
  Renderer_SetViewCenter(&g->rendererMain, viewCenter);
  Hitbox_ResetManager();
  ResetEntityEnvironment();
  gRng = (g->save).stageID;
  s32_0202f334 = -1;
  gFieldFramePtr = &g->fieldFrame;
  pZero2 = g->z2;

  InitPlayerHeader(&g->entityHeaders[ENTITY_PLAYER], gPlayers, 1);
  InitWeaponHeader(&g->entityHeaders[ENTITY_WEAPON], gWeapons, 24);
  InitEnemyHeader(&g->entityHeaders[ENTITY_ENEMY], gEnemies, 18);
  InitProjectileHeader(&g->entityHeaders[ENTITY_PROJECTILE], gProjectiles, 24);
  InitVFXHeader(&g->entityHeaders[ENTITY_VFX], gVFXs, 64);
  InitSolidHeader(&g->entityHeaders[ENTITY_SOLID], gSolids, 22);
  InitPickupHeader(&g->entityHeaders[ENTITY_ITEM], gPickups, 10);
  HUD_Reset(gGameState.bg0);

  // Fill by white for damaged entity palette (OBJ13)
  *(u32*)&gPaletteManager.buf[464] = *(u32*)&gPaletteManager.buf[466] = *(u32*)&gPaletteManager.buf[468] = *(u32*)&gPaletteManager.buf[470] = *(u32*)&gPaletteManager.buf[472] = *(u32*)&gPaletteManager.buf[474] = *(u32*)&gPaletteManager.buf[476] =
      *(u32*)&gPaletteManager.buf[478] = 0xFFFFFFFF;

  (sMinigameInits[g->mode[1]])(g);
  g->frames = 0;
  g->mode[2]++;
}

bool32 ZeroMinigame_Update(GameState* g);
bool32 CielMinigame_Update(GameState* g);
bool32 CopyXMinigame_Update(GameState* g);
bool32 HarpuiaMinigame_Update(GameState* g);
bool32 FefnirMinigame_Update(GameState* g);
bool32 LeviathanMinigame_Update(GameState* g);
bool32 PhantomMinigame_Update(GameState* g);

static const MinigameFunc sMinigameUpdates[MINIGAME_COUNT] = {
    [MINIGAME_ZERO] = ZeroMinigame_Update,
    [MINIGAME_CIEL] = CielMinigame_Update,
    [MINIGAME_COPY_X] = CopyXMinigame_Update,
    [MINIGAME_HARPUIA] = HarpuiaMinigame_Update,
    [MINIGAME_FEFNIR] = FefnirMinigame_Update,
    [MINIGAME_LEVIATHAN] = LeviathanMinigame_Update,
    [MINIGAME_PHANTOM] = PhantomMinigame_Update,
};  // 0x08386AB4

// 0x080F8F5C
// ミニゲーム中の毎フレームの処理, フェードを進めて今のミニゲームを動かし, エンティティの更新と当たり判定と描画をまとめて行う
static void Minigame_Update(GameState* g) {
  if (g->frames < 32) {
    g->frames++;
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames;
  } else if (g->frames > 32) {
    g->frames--;
    gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = g->frames - FILTER_NONE;
  }
  g->fieldFrame++;

  Renderer_Clear(&g->rendererMain);
  gMatrixCount = 0;
  MemFill32(0, gWhitePaintFlags, sizeof(gWhitePaintFlags));

  if ((sMinigameUpdates[g->mode[1]])(g) == 0) g->mode[2]++;

  if (g->mode[1] != MINIGAME_CIEL) {
    MemCopy32(gWorld.map.colliders, gWorld.map.collidersPrev, gWorld.map.colliderLen * sizeof(Collider));
    gWorld.map.colliderLenPrev = gWorld.map.colliderLen;
    gWorld.map.colliderLen = 0;
  }

  UpdateColliderEntities(gSolidHeaderPtr);
  UpdateColliderEntities(gEnemyHeaderPtr);
  UpdateEntities(gZeroHeaderPtr);
  UpdateProjectiles();
  UpdateEntities(gWeaponHeaderPtr);
  UpdateEntities(gPickupHeaderPtr);
  UpdateVFXs();
  Hitbox_ClearAll();
  RegisterHitboxes(gSolidHeaderPtr);
  RegisterHitboxes(gEnemyHeaderPtr);
  RegisterHitboxes(gZeroHeaderPtr);
  RegisterHitboxes(gProjectileHeaderPtr);
  RegisterHitboxes(gWeaponHeaderPtr);
  RegisterHitboxes(gPickupHeaderPtr);
  if (g->mode[1] != MINIGAME_CIEL) World_Update(&g->unk_0dc4);
  Hitbox_UpdateManager();
  RunDamageEffect(gSolidHeaderPtr);
  RunDamageEffect(gEnemyHeaderPtr);
  RunDamageEffect(gZeroHeaderPtr);
  RunDamageEffect(gPickupHeaderPtr);

  DrawCollidableEntity(gSolidHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gEnemyHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gZeroHeaderPtr, &g->rendererMain);
  DrawWeapon(&g->rendererMain);
  DrawEntity(gProjectileHeaderPtr, &g->rendererMain);
  DrawEntity(gVFXHeaderPtr, &g->rendererMain);
  DrawCollidableEntity(gPickupHeaderPtr, &g->rendererMain);
  if (g->mode[1] != MINIGAME_CIEL) World_Draw(&g->rendererMain);
  Renderer_Flush(&g->rendererMain);

  if (gIsPlayDamageSE && (!(gHitboxManager.sweep & SWEEP_ALL_ENEMY))) PlaySound(SE_ENEMY_DAMAGE);
  gIsPlayDamageSE = FALSE;
}

bool32 ZeroMinigame_Exit(GameState* g);
bool32 CielMinigame_Exit(GameState* g);
bool32 CopyXMinigame_Exit(GameState* g);
bool32 HarpuiaMinigame_Exit(GameState* g);
bool32 FefnirMinigame_Exit(GameState* g);
bool32 LeviathanMinigame_Exit(GameState* g);
bool32 PhantomMinigame_Exit(GameState* g);

static void Minigame_Exit(GameState* g) {
  bool32 result;
  static const MinigameFunc sMinigameExits[MINIGAME_COUNT] = {
      [MINIGAME_ZERO] = ZeroMinigame_Exit,
      [MINIGAME_CIEL] = CielMinigame_Exit,
      [MINIGAME_COPY_X] = CopyXMinigame_Exit,
      [MINIGAME_HARPUIA] = HarpuiaMinigame_Exit,
      [MINIGAME_FEFNIR] = FefnirMinigame_Exit,
      [MINIGAME_LEVIATHAN] = LeviathanMinigame_Exit,
      [MINIGAME_PHANTOM] = PhantomMinigame_Exit,
  };

  result = (sMinigameExits[g->mode[1]])(g);
  if (result == FALSE) {
    World_Exit();
    RemoveAllPaletteAnimations();
    ExitProcess();
  }
}
