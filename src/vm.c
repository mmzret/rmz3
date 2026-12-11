#include "bg.h"
#include "blend.h"
#include "entity.h"
#include "game.h"
#include "gfx.h"
#include "global.h"
#include "hud.h"
#include "intr.h"
#include "memory.h"
#include "mosaic.h"
#include "palette.h"
#include "palette_animation.h"
#include "player.h"
#include "player/collision.h"
#include "player/zero.h"
#include "quake.h"
#include "spawn.h"
#include "stagerun.h"
#include "text.h"
#include "window.h"
#include "world.h"

static Coords32 sMaxCoords = {MAX_X, MAX_Y};  // 0x080FECE4

static bool32 VM_RunScript(VM* vm);
static void VM_PrintString(VM* vm);
static void VM_UpdateInput(VM* vm);
static void VM_StepEmergency(VM* vm);
static void VM_StepQuake(VM* vm);
static void VM_StepTransition(VM* vm);
static void VM_ClearDeadIndicator(VM* vm);
static void VM_ForceZeroX(VM* vm);
static void VM_UpdatePlayerBounds(VM* vm);

// ステージを始めるときに, VM の状態と画面の効果を初期状態に戻し, 音楽を止める
void VM_Init(VM* vm, u32 stageID) {
  s32 i;

  vm->unk_000 = stageID;
  vm->unk_001 = 0;
  vm->eventID = vm->areaChange = 0;

  for (i = 0; i < SCRIPT_ACTOR_COUNT; i++) {
    vm->actors[i].entity = NULL;
  }

  vm->time = 0;
  vm->wait = 0;
  vm->forcedKey = 0;
  vm->transition = TRANSITION_NONE;
  vm->unk_14a = 0;
  vm->emergency = 0;
  vm->magnitude = 0;
  vm->string.raw = 0;
  vm->indicator = NULL;
  vm->bgm = MUS_NONE;
  vm->pendingMsgIDs[0] = vm->pendingMsgIDs[1] = 0xFFFF;
  (vm->forceCoord).x = (vm->forceCoord).y = -1;

  gStageRun.vm.active = 0;
  gPaletteManager.buf[0] = RGB_BLACK;
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_BLACK;
  StopAllMusics();
}

// ステージを終えるときに, スクリプトが変えた画面の効果を元に戻し, 音楽を止める
void VM_Exit(VM* _) {
  gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
  gPaletteManager.post_process = NULL;
  RemoveAllPaletteAnimations();
  gBlendRegBuffer.bldcnt = 0;
  gWindowRegBuffer.dispcnt = 0;
  gWindowRegBuffer.winin[2] = 0xFF;
  gMOSAIC = 0;
  gPaletteManager.buf[0] = RGB_BLACK;
  gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
  StopAllMusics();
}

// コマンド列の実行を始める, タイムエルフの効果が残っていれば切る
void VM_SetScript(VM* vm, const ScriptCmd* script) {
  vm->pc = (ScriptCmd*)script;
  vm->start = (ScriptCmd*)script;
  gStageRun.vm.active |= VM_ACTIVE;
  gMOSAIC = 0;
  if (gTimeElfTimer != 0) {
    CLEAR_FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED);
    TurnUpBGM();
    gTimeElfTimer = 0;
  }
  StopSound(SE_TIME_ELF);
  StopSound(SE_TIME_ELF_HURRY);
}

/*
コマンド列を実行する
返り値:
  0: まだコマンドが残ってる
  1: 終端コマンド(0xFF)まで実行完了
*/
bool32 VM_Update(VM* vm) {
  bool32 done = FALSE;
  if (gStageRun.vm.active & VM_ACTIVE) {
    done = VM_RunScript(vm);
  }
  vm->time++;

  VM_UpdateInput(vm);
  VM_StepEmergency(vm);
  VM_StepQuake(vm);
  VM_StepTransition(vm);
  VM_ClearDeadIndicator(vm);
  VM_ForceZeroX(vm);
  VM_UpdatePlayerBounds(vm);
  return done;
}

static void VM_RenderWipeZ(VM* vm);

// Z のワイプと, print_string で出している文字列を描く
void VM_Render(VM* vm) {
  VM_RenderWipeZ(vm);
  VM_PrintString(vm);
}

// シールドブーメラン を受け取る会話の時にのみ呼ばれる
void VM_SetScriptWithEntity(VM* vm, const ScriptCmd* script, Entity* e) {
  ScriptActor* se = &vm->actors[2];
  if (se->entity == NULL) {
    e->flags |= SCRIPTED;
    e->actor = se;
    vm->actors[2].entity = e;
    se->unk_08 = 2;
    se->signals = 0;
    se->unk_0A[0] = se->unk_0A[1] = se->unk_0A[2] = 0;
    VM_SetScript(vm, script);
  }
}

// spawn コマンドの本体, テンプレートから Entity を作って枠 n に入れる
void VM_SpawnEntity(u8 n, ScriptActorTemplate* template) {
  ScriptActor* se = &gStageRun.vm.actors[n];
  if (se->entity == NULL) {
    Entity* e;

    if ((template->kind[0] == ENTITY_PLAYER) && (template->kind[2] != PLAYER_ZERO)) {
      e = Player_AllocForScript();
      if (e != NULL) {
        e->renderPrio = 16;
        INIT_PLAYER_ROUTINE(e, template->kind[1]);
      }
    } else {
      e = Spawn_CreateEntity(template->kind[0], template->kind[1]);
    }

    se->entity = e;
    if (e != NULL) {
      e->flags |= SCRIPTED;
      e->actor = se;
      e->work[0] = template->kind[2], e->work[1] = template->kind[3];
      e->pos.x = (template->coords).x, e->pos.y = (template->coords).y;
      if (template->xflip) {
        e->flags |= X_FLIP;
      } else {
        e->flags &= ~X_FLIP;
      }
      if (template->yflip) {
        e->flags |= Y_FLIP;
      } else {
        e->flags &= ~Y_FLIP;
      }
      se->unk_08 = n;
      se->signals = 0;
      se->unk_0A[0] = se->unk_0A[1] = se->unk_0A[2] = 0;
      if (n == 0) {
        pZero2 = (Player*)e;
        gHUD.z = (Player*)e;
        LoadZeroStatus((Player*)e, &gGameState.save.status);
        Player_LoadZeroPalette(e, (ZERO_B4((Player*)e)->status).body);
      }
      if (n == 1) CLEAR_FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED);
    }
  }
}

// 枠 n の Entity を消す, ゼロならステータスを保存し, 枠 1 なら HUD のボスを外す
void VM_DeleteEntity(u8 n) {
  ScriptActor* s = &gStageRun.vm.actors[n];
  Entity* e = s->entity;
  if (e != NULL) {
    if ((gStageRun.id != 0) && (n == 0)) {
      gHUD.z = NULL;
      Player_ResetSatelliteElfPosition(gGameState.z2);
      StoreZeroStatus(gGameState.z2, &gGameState.save.status);
    }
    if (n == 1) gHUD.boss = NULL;
    Spawn_DeleteEntity(e);
    s->entity = NULL;
  }
}

/**
 * @brief スクリプト (src/stage/<stage>/script.c のコマンド列) を実行する
 * @return TRUE: 終端コマンド(end)まで実行を終えた, FALSE: wait コマンドなどで一時停止(halt)している
 * @note 0x08021E5C
 */
static bool32 VM_RunScript(VM* vm) {
  if (vm->wait != 0) {
    vm->wait--;
    return FALSE;
  }

  while (((vm->pc)->c).op != 0xFF) {
    const bool32 halted = (gVMCommands[((vm->pc)->c).op])(vm);
    if (halted) {  // wait コマンドや wait_transition_end コマンドなどでコマンドの実行が一時停止した (pcのデクリメント処理はそれぞれのコマンドハンドラが行う)
      vm->pc++;
      return FALSE;
    }
    vm->pc++;
  }
  gStageRun.vm.active &= ~VM_ACTIVE;
  return TRUE;  // 終端コマンドまで実行完了
}

// ゲームに渡すキー入力を決める, forcedKey が 0 なら実際の入力, 0xFFFF なら入力なし, それ以外ならその値
// 0x08021EC4
static void VM_UpdateInput(VM* vm) {
  Player* p = (Player*)vm->actors[0].entity;
  if (vm->forcedKey == 0) {
    gStageRun.input = gInput[0].held & 0x7FFF;
    gStageRun.input2 = gInput[1].held & 0x7FFF;
  } else if (vm->forcedKey == 0xFFFF) {
    gStageRun.input = 0;
    gStageRun.input2 = 0;
    if (p != NULL) Player_ResetInput(p);
  } else {
    gStageRun.input = vm->forcedKey;
    gStageRun.input2 = vm->forcedKey;
  }
}

// 画面の切り替え (暗転, 白転, Z のワイプ) を 1 フレーム進める
static void VM_StepTransition(VM* vm) {
  u32 mode = vm->transition;
  u32 counter = mode >> 16;
  if (mode != TRANSITION_NONE) {
    if (mode & TRANSITION_Z) {
      gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_NONE;
      vm->transition += (0x3 << 16);              // counter += 3
      if (vm->transition > (64 << 16)) {          // counter > 64
        if (!(vm->transition & TRANSITION_IN)) {  // 画面が見える状態からZで真っ黒になったとき
          PlaySound(SE_UNK_c7);
          gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_BLACK;
        }
        vm->transition = TRANSITION_NONE;
        gWindowRegBuffer.dispcnt &= ~DISPCNT_WIN0_ON;
      }
    } else {
      if (!(mode & TRANSITION_IN)) {
        counter = 64 - counter;
      }
      if (mode & TRANSITION_WHITE) {
        gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = FILTER_WHITE - (counter >> 1);
        vm->transition += (0x1 << 16);  // counter++
      } else {
        gPaletteManager.filter[0] = gPaletteManager.filter[1] = gPaletteManager.filter[2] = (counter >> 1);
        vm->transition += (0x2 << 16);  // counter += 2
      }
      if (vm->transition > ((64 << 16) | 5)) {
        vm->transition = TRANSITION_NONE;
      }
    }
  }
}

// Zマークを作りながらの暗転(or Zマークを作りながらの暗転からの復帰)
// 残差は 1 つ目のループの頭だけ, 原典は y = 0, size + 50, 80 - size の順に作り, size + 110 はループの中で毎回計算する (こちらは 80 - size が先で size + 110 がループの外に出る)
// 試済: x を u16 にして x > 240 の 1 つで判定 (2 つ目のループはこれと size + 80 - y で一致), base を外して式に書く (強度削減が消える), 未: base を置く位置
NON_MATCH static void VM_RenderWipeZ(VM* vm) {
#ifdef NONMATCHING_C
  u32 transition = vm->transition;
  if (transition & TRANSITION_Z) {
    s32 size;
    // Z の大きさ, 出すときは 0 から 64 へ, 消すときは 64 から 0 へ
    if (transition & TRANSITION_IN) {
      size = (256 - COS(transition >> 16)) >> 2;
    } else {
      size = COS(transition >> 16) >> 2;
    }
    gWindowRegBuffer.dispcnt |= DISPCNT_WIN0_ON;
    gWindowRegBuffer.winin[0] = 0;
    gWindowRegBuffer.winV.half[0] = DISPLAY_HEIGHT;
    if (size == 0) {
      gWindowRegBuffer.winH.half[0] = DISPLAY_WIDTH;
    } else {
      u16* buf = Malloc(DISPLAY_HEIGHT * 2);
      if (buf != NULL) {
        s32 y, base;
        gIntrManager.rasterTransfers[1].nextSrc = buf;
        gIntrManager.rasterTransfers[1].nextDst = (void*)REG_ADDR_WIN0H;
        gIntrManager.rasterTransfers[1].nextCnt = ((DMA_ENABLE | DMA_START_HBLANK | DMA_REPEAT | DMA_DEST_RELOAD | DMA_16BIT) << 16) | 1;
        // 右端: 上の帯の下から斜めの線を引き, その下は画面の右端まで
        base = 80 - size;
        for (y = 0; y < DISPLAY_HEIGHT; y++) {
          u16 x;
          if (y < size + 50) {
            x = 0;
          } else if (y < size + 110) {
            // 画面の外 (負の数も含む) なら 0
            x = (((base - y) * 3) >> 1) + 120;
            if (x > DISPLAY_WIDTH) x = 0;
          } else {
            x = DISPLAY_WIDTH;
          }
          buf[y] = x;
        }
        // 左端: 上は画面の左端から, 途中から斜めの線を引く
        for (y = 0; y < DISPLAY_HEIGHT; y++) {
          if (y < 50 - size) {
            buf[y] = DISPLAY_WIDTH;
          } else if (y < 110 - size) {
            u16 x = (((size + 80 - y) * 3) >> 1) + 120;
            if (x > DISPLAY_WIDTH) x = DISPLAY_WIDTH;
            buf[y] |= x << 8;
          }
        }
      }
    }
  }
#else
  INCFUNC("asm/func/VM_RenderWipeZ.inc");
#endif
}

// print_string (ScriptCmd_PrintString) でリクエストされた文字列があれば描画する (コマンド側で文字列の描画の終了がリクエストされるまで毎フレーム描画される)
static void VM_PrintString(VM* vm) {
  const s32 s = vm->string.raw;
  if (s != 0) {
    u8 x = s >> 16;
    u8 y = s >> 24;
    TextPrinter_Print(STRING(s & 0xFFFF), x, y);
  }
}

// インジケータの Entity が消えていたら, その参照を外す
static void VM_ClearDeadIndicator(VM* vm) {
  Entity* p = vm->indicator;
  if ((p != NULL) && (ENTITY_UPDATE < p->mode[0])) {
    vm->indicator = NULL;
  }
}

// forceCoord.x が設定されていれば, ゼロの X 座標をそこに固定する
static void VM_ForceZeroX(VM* vm) {
  s32 x;
  Entity* e = vm->actors[0].entity;
  if ((e != NULL) && (x = (vm->forceCoord).x, 0 < x)) {
    e->pos.x = x;
  }
}

// gWorld.range の見えない壁に阻まれる処理
static void VM_UpdatePlayerBounds(VM* vm) {
  Player* player = (Player*)vm->actors[0].entity;
  Coords32 c1 = {x : 0, y : 0};
  Coords32 c2 = {x : sMaxCoords.x, y : sMaxCoords.y};

  if (player != NULL) {
    Camera* cam = CAM;
    if (cam->mode >= CM4) {
      c1.x = cam->boundsX.min, c1.y = cam->boundsY.min;
      c2.x = cam->boundsX.max, c2.y = cam->boundsY.max;
    }
    if (c1.x < gWorld.range.left) c1.x = gWorld.range.left;
    if (c1.y < gWorld.range.top) c1.y = gWorld.range.top;
    if (c2.x > gWorld.range.right) c2.x = gWorld.range.right;
    if (c2.y > gWorld.range.bottom) c2.y = gWorld.range.bottom;
    Player_SetBounds(player, c1.x, c1.y, c2.x, c2.y);

    player = (Player*)vm->actors[1].entity;
    if ((player != NULL) && (player->kind == ENTITY_PLAYER)) {
      Player_SetBounds(player, c1.x, c1.y, c2.x, c2.y);
    }
  }
}

/**
 * @brief update Emergency effect (blend red)
 * @note 0x080222A4
 */
static void VM_StepEmergency(VM* vm) {
  if ((vm->emergency & ((u16)~EMERGENCY_END)) != 0) {  // = (vm->emergency & EMERGENCY_ENABLED) != 0
    s32 red = 8 - (COS(vm->emergency << 2) >> 5);
    vm->emergency = (vm->emergency & 0xFF00) | ((vm->emergency + 1) & 0xFF);
    gPaletteManager.filter[0] = 0x20 + (red >> 1);                       // R
    gPaletteManager.filter[2] = gPaletteManager.filter[1] = 0x20 - red;  // G, B

    if ((vm->emergency & EMERGENCY_END) && (red == 0)) {
      vm->emergency = 0;
    }
  }
}

// 画面の揺れを 1 フレーム進める, カメラが無効なときは BG のオフセットに直接反映する
static void VM_StepQuake(VM* vm) {
  if (vm->magnitude != 0) {
    s32 rng = RANDOM(gRng) & 0xF;
    if (rng <= (vm->magnitude & 0xFF)) {
      AppendQuake(rng, &CAM->pos);
    }
    // カメラが無効なときは自分で反映させる
    if (CAM->mode == CM0_DISABLED) {
      Coords32 c;
      CalcQuake(&CAM->target, &c);
      SHADOW_BGHOFS(1) = c.x >> 8, SHADOW_BGVOFS(1) = c.y >> 8;
    }
  }
}
