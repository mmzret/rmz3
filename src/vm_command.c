#include "bg.h"
#include "element.h"
#include "entity.h"
#include "entity_macros.h"
#include "game.h"
#include "gfx.h"
#include "global.h"
#include "graphics/bg.h"
#include "graphics/object.h"
#include "hitbox.h"
#include "hud.h"
#include "messages.h"
#include "msg_window.h"
#include "palette.h"
#include "palette_animation.h"
#include "player.h"
#include "player/zero_mode.h"
#include "progress.h"
#include "quake.h"
#include "result.h"
#include "score.h"
#include "spawn.h"
#include "sprite.h"
#include "stagerun.h"
#include "text.h"
#include "vfx.h"
#include "vfx/telop.h"
#include "vm.h"
#include "world.h"

extern const MsgID CielGoodluckMsgIDs[];

void VM_SpawnEntity(u8 t, ScriptActorTemplate* arg);

static bool32 ScriptCmd_Goto(VM* vm);
static bool32 ScriptCmd_Wait(VM* vm);
static bool32 ScriptCmd_SetTime(VM* vm);
static bool32 ScriptCmd_Nop(VM* _);
static bool32 ScriptCmd_SetupCamera(VM* vm);
static bool32 ScriptCmd_AdjustCamera(VM* vm);
static bool32 ScriptCmd_BgImage(VM* vm);
static bool32 ScriptCmd_Resume(VM* vm);
static bool32 ScriptCmd_WaitVMFlag(VM* vm);
static bool32 ScriptCmd_ControlInput(VM* vm);
static bool32 ScriptCmd_LoadObjectGraphic(VM* vm);
static bool32 ScriptCmd_Spawn(VM* vm);
static bool32 ScriptCmd_EntityControl(VM* vm);
static bool32 ScriptCmd_SetFlag(VM* vm);
static bool32 ScriptCmd_Cmd0E(VM* vm);
static bool32 ScriptCmd_SetLookAt(VM* vm);
static bool32 ScriptCmd_Emergency(VM* vm);
static bool32 ScriptCmd_Quake(VM* vm);
static bool32 ScriptCmd_EmotionBubble(VM* vm);
static bool32 ScriptCmd_ScrollText(VM* vm);
static bool32 ScriptCmd_Transition(VM* vm);
static bool32 ScriptCmd_PrintString(VM* vm);
static bool32 ScriptCmd_Indicator(VM* vm);
static bool32 ScriptCmd_Message(VM* vm);
static bool32 ScriptCmd_Bgm(VM* vm);
static bool32 ScriptCmd_Se(VM* vm);
static bool32 ScriptCmd_ControlZero(VM* vm);
static bool32 ScriptCmd_StageGimmick(VM* vm);
static bool32 ScriptCmd_SpawnControl(VM* vm);
static bool32 ScriptCmd_HitboxControl(VM* vm);
static bool32 ScriptCmd_LockMenu(VM* vm);
static bool32 ScriptCmd_Cutscene(VM* vm);
static bool32 ScriptCmd_LoadCommonGraphics(VM* vm);
static bool32 ScriptCmd_DropItem(VM* vm);
static bool32 ScriptCmd_ResultScreen(VM* vm);
static bool32 ScriptCmd_CielGoodLuck(VM* vm);
static bool32 ScriptCmd_StopTimeElf(VM* vm);
static bool32 ScriptCmd_PlayMovie(VM* vm);

// clang-format off
const ScriptCmdHandler gVMCommands[38] = {
    [0]  = ScriptCmd_Goto,
    [1]  = ScriptCmd_Wait,
    [2]  = ScriptCmd_SetTime,
    [3]  = ScriptCmd_Nop,
    [4]  = ScriptCmd_SetupCamera,
    [5]  = ScriptCmd_AdjustCamera,
    [6]  = ScriptCmd_BgImage,
    [7]  = ScriptCmd_Resume,
    [8]  = ScriptCmd_WaitVMFlag,
    [9]  = ScriptCmd_ControlInput,
    [10] = ScriptCmd_LoadObjectGraphic,
    [11] = ScriptCmd_Spawn,
    [12] = ScriptCmd_EntityControl,
    [13] = ScriptCmd_SetFlag,
    [14] = ScriptCmd_Cmd0E,
    [15] = ScriptCmd_SetLookAt,
    [16] = ScriptCmd_Emergency,
    [17] = ScriptCmd_Quake,
    [18] = ScriptCmd_EmotionBubble,
    [19] = ScriptCmd_ScrollText,
    [20] = ScriptCmd_Transition,
    [21] = ScriptCmd_PrintString,
    [22] = ScriptCmd_Indicator,
    [23] = ScriptCmd_Message,
    [24] = ScriptCmd_Bgm,
    [25] = ScriptCmd_Se,
    [26] = ScriptCmd_ControlZero,
    [27] = ScriptCmd_StageGimmick,
    [28] = ScriptCmd_SpawnControl,
    [29] = ScriptCmd_HitboxControl,
    [30] = ScriptCmd_LockMenu,
    [31] = ScriptCmd_Cutscene,
    [32] = ScriptCmd_LoadCommonGraphics,
    [33] = ScriptCmd_DropItem,
    [34] = ScriptCmd_ResultScreen,
    [35] = ScriptCmd_CielGoodLuck,
    [36] = ScriptCmd_StopTimeElf,
    [37] = ScriptCmd_PlayMovie,
};
// clang-format on

static bool32 ScriptCmd_Goto(VM* vm) {
  if (((vm->pc)->c).status == 0) {
    vm->pc = (ScriptCmd*)(((vm->pc)->c).work - sizeof(ScriptCmd));
  }
  return FALSE;
}

static bool32 ScriptCmd_Wait(VM* vm) {
  struct ScriptCmdCommon* c = &(vm->pc)->c;
  if (c->status == 0) {
    if (vm->areaChange != 0) {
      vm->pc--;
      return TRUE;
    }
    return FALSE;
  }

  vm->wait = c->work;
  if (c->status == 2) {
    vm->wait -= vm->time;
  }

  if ((s32)vm->wait < 1) {
    vm->wait = 0;
    return FALSE;
  }

  vm->wait--;
  return TRUE;
}

static bool32 ScriptCmd_SetTime(VM* vm) {
  vm->time = ((vm->pc)->c).work;
  return FALSE;
}

static bool32 ScriptCmd_Nop(VM* _) {
  // nop
  return FALSE;
}

// カメラの設定を一括で行う
static bool32 ScriptCmd_SetupCamera(VM* vm) {
  Entity* p;
  CameraTemplate* t = (CameraTemplate*)((vm->pc)->c).work;
  Camera* cam = CAM;
  if (cam->mode == CM0_DISABLED) World_RestoreBackground();
  Camera_LoadTemplate(cam, t);
  if (t->mode != CM1) {
    ScriptActor* se = &vm->actors[t->targetIdx];
    p = se->entity;
    if (p != NULL) {
      cam->player = &p->pos;
      if (t->chaseMode & CHASE_MODE_B3) {
        (cam->target).x = p->pos.x;
        (cam->target).y = p->pos.y;
      }
    }
  }
  return FALSE;
}

/*
adjust_camera
カメラの微調整

type:
  00:
  01:
  02:
  03: カメラのX座標セット
  04: カメラのY座標セット
*/
static bool32 ScriptCmd_AdjustCamera(VM* vm) {
  Camera* cam = CAM;
  switch (((vm->pc)->c).status) {
    case 0: {  // change_camera_mode
      Camera_SetMode(cam, ((vm->pc)->c).work);
      break;
    }
    case 1: {  // set_chase_mode
      cam->chaseMode = (u8)((vm->pc)->c).work;
      cam->counter = 0;
      break;
    }
    case 2: {
      if (cam->mode != CM1) {
        ScriptActor* s = &(vm->actors[((vm->pc)->c).work]);
        Entity* p = s->entity;
        if (p != NULL) {
          cam->player = &p->pos;
        }
      }
      break;
    }
    case 3: {  // set_camera_target_x
      cam->target.x = ((vm->pc)->c).work;
      break;
    }
    case 4: {  // set_camera_target_y
      cam->target.y = ((vm->pc)->c).work;
      break;
    }
    case 5: {
      cam->forceScrollSpeed.x = ((vm->pc)->c).work;
      break;
    }
    case 6: {
      cam->forceScrollSpeed.y = ((vm->pc)->c).work;
      break;
    }
    case 7: {
      cam->dx = ((vm->pc)->c).work;
      break;
    }
    case 8: {
      cam->ddx = ((vm->pc)->c).work;
      break;
    }
    case 9: {
      cam->dy = ((vm->pc)->c).work;
      break;
    }
    case 10: {
      cam->ddy = ((vm->pc)->c).work;
      break;
    }
    case 11: {
      cam->boundsX.min = ((vm->pc)->c).work;
      break;
    }
    case 12: {
      cam->boundsX.max = ((vm->pc)->c).work;
      break;
    }
    case 13: {
      cam->boundsY.min = ((vm->pc)->c).work;
      break;
    }
    case 14: {
      cam->boundsY.max = ((vm->pc)->c).work;
      break;
    }
    case 15: {
      cam->chaseMode |= CHASE_MODE_B3;
      cam->counter = 0;
      break;
    }
    case 16: {
      Camera_SetMode(cam, CM0_DISABLED);
      World_SaveDispRegister();
      gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
      break;
    }
    case 17: {
      Camera_SetMode(cam, CM6);
      World_RestoreBackground();
      break;
    }
  }
  return FALSE;
}

// 0x080225B4
// BG1 にカットシーンの 1 枚絵を出す/消す, 背景色を変える
static bool32 ScriptCmd_BgImage(VM* vm) {
  const ScriptCmd* c = vm->pc;
  switch ((c->bgImage).mode) {
    case BG_IMAGE_SHOW: {
      SHADOW_BGCNT(1) = (BGCNT_SCREENBASE(2) | BGCNT_256COLOR | BGCNT_CHARBASE(1));
      SET_SHADOW_BGOFS(1, 0, 0);
      gVideoRegBuffer.dispcnt |= (DISPCNT_OBJ_ON | DISPCNT_BG1_ON);
      LoadGraphic(BG_GRAPHIC((c->bgImage).bg), BG_CHAR_OFFSET(1));
      LoadPalette(BG_PALETTE((c->bgImage).bg), 0);
      Bg_LoadMap(USE_BG1, gBgMapOffsets, (c->bgImage).bg, 0, 0);
      PauseAllPaletteAnimations();
      break;
    }
    case BG_IMAGE_HIDE: {
      gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG1_ON | DISPCNT_OBJ_ON);
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      ResumeAllPaletteAnimations();
      break;
    }
    case BG_IMAGE_SHOW_TALL: {
      SHADOW_BGCNT(1) = (BGCNT_TXT256x512 | BGCNT_SCREENBASE(2) | BGCNT_256COLOR | BGCNT_CHARBASE(1));
      SHADOW_BGHOFS(1) = 0;
      SHADOW_BGVOFS(1) = 160;
      gVideoRegBuffer.dispcnt |= (DISPCNT_OBJ_ON | DISPCNT_BG1_ON);
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG0_ON;
      LoadGraphic(BG_GRAPHIC((c->bgImage).bg), BG_CHAR_OFFSET(1));
      LoadPalette(BG_PALETTE((c->bgImage).bg), 0);
      Bg_LoadMap(USE_BG1, gBgMapOffsets, (c->bgImage).bg, 0, 0);
      Bg_LoadMapTo(SCREEN_ADDR(1) + BG_SCREEN_SIZE, gBgMapOffsets, (c->bgImage).bg + 1, 0, 0);
      PauseAllPaletteAnimations();
      break;
    }
    case BG_IMAGE_SHOW_SCROLL: {
      SHADOW_BGCNT(1) = (BGCNT_TXT256x512 | BGCNT_SCREENBASE(2) | BGCNT_256COLOR | BGCNT_CHARBASE(1));
      SHADOW_BGHOFS(1) = 0;
      SHADOW_BGVOFS(1) = 96;
      gVideoRegBuffer.dispcnt |= (DISPCNT_OBJ_ON | DISPCNT_BG1_ON);
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG0_ON;
      LoadGraphic(BG_GRAPHIC((c->bgImage).bg), BG_CHAR_OFFSET(1));
      LoadPalette(BG_PALETTE((c->bgImage).bg), 0);
      Bg_LoadMap(USE_BG1, gBgMapOffsets, (c->bgImage).bg, 0, 0);
      PauseAllPaletteAnimations();
      break;
    }
    case BG_IMAGE_WAIT_SCROLL: {
      if (SHADOW_BGVOFS(1) != 0) {
        SHADOW_BGVOFS(1)--;
        vm->pc--;
        return TRUE;
      }
      TextPrinter_LoadAsciiFont();
      break;
    }
    case BG_IMAGE_BACKDROP: {
      gPaletteManager.buf[0] = (c->bgImage).color;
      break;
    }
    case BG_IMAGE_SHOW_4BPP: {
      SHADOW_BGCNT(1) = (BGCNT_SCREENBASE(2) | BGCNT_16COLOR | BGCNT_CHARBASE(1));
      SET_SHADOW_BGOFS(1, 0, 0);
      gVideoRegBuffer.dispcnt |= (DISPCNT_OBJ_ON | DISPCNT_BG1_ON);
      LoadGraphic(BG_GRAPHIC((c->bgImage).bg), BG_CHAR_OFFSET(1));
      LoadPalette(BG_PALETTE((c->bgImage).bg), 0);
      Bg_LoadMap(USE_BG1, gBgMapOffsets, (c->bgImage).bg, 0, 0);
      PauseAllPaletteAnimations();
      break;
    }
  }
  return FALSE;
}

static bool32 ScriptCmd_Resume(VM* vm) {
  if (((vm->pc)->c).status == 0) {
    Player* z = (Player*)vm->actors[0].entity;
    Camera* cam = CAM;
    if (cam->mode == CM0_DISABLED) {
      World_RestoreBackground();
      Camera_SetMode(cam, CM6);
      cam->chaseMode = CHASE_MODE_B3;
      cam->counter = 0;
    }
    cam->player = &z->pos;
    cam->pos.x = z->pos.x;
    cam->pos.y = z->pos.y;
    cam->dx = 0, cam->dy = 0;
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
  } else {
    gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
    gHitboxManager.sweep = 0;
  }

  return FALSE;
}

// VM.active の 特定のbit が セット or クリア されるまで待機する
// このゲームでは VM_FLAG1 のセット　まで待機する用途でしか使われていない
static bool32 ScriptCmd_WaitVMFlag(VM* vm) {
  if (((vm->pc)->c).status != 0) {
    // cmd08_wait_set
    if ((gStageRun.vm.active & ((vm->pc)->c).work) != 0) {
      return FALSE;
    }
  } else if ((gStageRun.vm.active & ((vm->pc)->c).work) == 0) {
    return FALSE;  // cmd08_wait_clear
  }
  vm->pc--;
  return TRUE;
}

/*
status:
  0: プレイヤーのキー入力を無効に
  1: キー入力への干渉をやめる
  2: プレイヤーのキー入力を無効にし、valで指定したキー入力を強制する
*/
static bool32 ScriptCmd_ControlInput(VM* vm) {
  switch (((vm->pc)->c).status) {
    case 0: {
      vm->forcedKey = KEY_EVENT;
      break;
    }
    case 1: {
      vm->forcedKey = 0;
      break;
    }
    case 2: {
      vm->forcedKey = (((vm->pc)->c).work) | KEY_EVENT;
      break;
    }
  }
  return FALSE;
}

// cmd10
static bool32 ScriptCmd_LoadObjectGraphic(VM* vm) {
  u32 n = *((s16*)&((vm->pc)->c).work);
  LOAD_OBJECT_GRAPHIC(n);
  return FALSE;
}

static bool32 ScriptCmd_Spawn(VM* vm) {
  u8 slot = ((vm->pc)->spawn).slot;
  VM_SpawnEntity(slot, ((vm->pc)->spawn).tmpl);

  // create Player?
  if ((!((vm->pc)->spawn).val2) && (slot == 0)) {
    Player* z = (Player*)vm->actors[0].entity;
    z->pos.y = Collision_FindFloorY(z->pos.x, z->pos.y);
  }
  return FALSE;
}

// cmd0c
static bool32 ScriptCmd_EntityControl(VM* vm) {
  struct ScriptCmdCommon* c = &(vm->pc)->c;
  ScriptActor* se = &vm->actors[c->status];
  Entity* e = se->entity;

  if (e != NULL) {
    switch (c->val2) {
      case 0: {  // set_entity_coords
        e->pos.x = ((Coords32*)c->work)->x;
        e->pos.y = ((Coords32*)c->work)->y;
        break;
      }
      case 1: {  // copy_entity_coords (unused)
        Entity* target = vm->actors[c->work].entity;
        if (target != NULL) {
          e->pos.x = target->pos.x;
          e->pos.y = target->pos.y;
        }
        break;
      }
      case 2: {  // turn_left, turn_right
        if (c->work) {
          e->flags |= X_FLIP;
        } else {
          e->flags &= ~X_FLIP;
        }
        if (e->flags & USE_COMMON_OAM_RENDERER) {
          SET_SPRITE_XFLIP(e->spr, c->work);
        }
        break;
      }
      case 3: {  // set_entity_yflip (unused)
        if (c->work) {
          e->flags |= Y_FLIP;
        } else {
          e->flags &= ~Y_FLIP;
        }
        if (e->flags & USE_COMMON_OAM_RENDERER) {
          SET_SPRITE_YFLIP(e->spr, c->work);
        }
        break;
      }
      case 4: {  // visible
        e->flags &= ~DISPLAY;
        break;
      }
      case 5: {  // visible
        e->flags |= DISPLAY;
        break;
      }
      case 6: {  // destroy
        VM_DeleteEntity(c->status);
        break;
      }
      case 7: {  // detach_entity
        se->entity = NULL;
        break;
      }
    }
  }

  return FALSE;
}

// 0x08022AC8
// 進行フラグか, spawn した Entity の ScriptActor.flags のビットを立てる/下ろす
static bool32 ScriptCmd_SetFlag(VM* vm) {
  s32 mode = ((vm->pc)->flag).mode;
  if (mode & CMD_FLAG_GAME) {
    if (mode & CMD_FLAG_SET) {
      SET_FLAG(gRunProgress.progress.flags, ((vm->pc)->flag).val);
    } else {
      CLEAR_FLAG(gRunProgress.progress.flags, ((vm->pc)->flag).val);
    }
    return FALSE;
  }

  if (vm->actors[((vm->pc)->flag).slot].entity != NULL) {
    if (mode) {
      vm->actors[((vm->pc)->flag).slot].signals |= ((vm->pc)->flag).val;
    } else {
      vm->actors[((vm->pc)->flag).slot].signals &= ~((vm->pc)->flag).val;
    }
  }
  return FALSE;
}

static bool32 ScriptCmd_Cmd0E(VM* vm) {
  struct ScriptCmdCommon* c = &(vm->pc)->c;
  if (vm->actors[c->status].entity != NULL) {
    (vm->actors[c->status].unk_0A)[c->val2] = (u16)c->work;
  }
  return FALSE;
}

// spawn した Entity に, 向く相手として別の spawn した Entity を覚えさせる
static bool32 ScriptCmd_SetLookAt(VM* vm) {
  const u8 n = ((vm->pc)->c).status;
  if (vm->actors[n].entity != NULL) {
    Entity* p = vm->actors[((vm->pc)->c).val2].entity;
    if (p != NULL) {
      vm->actors[n].lookAt = p;
    }
  }
  return FALSE;
}

// パレットに赤フィルタをかける
static bool32 ScriptCmd_Emergency(VM* vm) {
  switch (((vm->pc)->emergency).op2) {
    case 0: {  // emergency_on
      vm->emergency = EMERGENCY_ENABLED | ((vm->pc)->emergency).offset;
      break;
    }
    case 1: {  // emergency_off
      vm->emergency |= EMERGENCY_END;
      break;
    }
  }
  return FALSE;
}

static bool32 ScriptCmd_Quake(VM* vm) {
  struct ScriptCmdCommon* c = &(vm->pc)->c;
  switch (c->status) {
    case 0: {
      vm->magnitude = (u16)c->work | 0x8000;
      break;
    }
    case 1: {
      vm->magnitude = 0;
      break;
    }
    case 2: {
      AppendQuake(*(u8*)&c->work, &CAM->pos);
      break;
    }
  }
  return FALSE;
}

// emotion_bubble
// びっくりマークなどの吹き出し(Emotion Bubble)を出す
static bool32 ScriptCmd_EmotionBubble(VM* vm) {
  u16 kind = ((vm->pc)->emotion).kind;
  Coords32 offset = {.x = ((s32)((vm->pc)->emotion).px) << 8, .y = ((s32)((vm->pc)->emotion).py) << 8};

  Entity* e = vm->actors[((vm->pc)->emotion).slot].entity;
  if (e != NULL) {
    CreateEmotionBubble(kind, &e->pos, &offset);
  }
  return FALSE;
}

// プロローグのあらすじやスタッフロールの文字列を下から上へ流す
static bool32 ScriptCmd_ScrollText(VM* vm) {
  switch (((vm->pc)->scroll).mode) {
    case SCROLL_MODE_INIT: {
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      SHADOW_BGHOFS(0) = 0;
      SHADOW_BGVOFS(0) = 0;
      vm->textScroll = 0;
      break;
    }
    case SCROLL_MODE_RECAP: {
      if ((vm->time & 3) == 0) {
        vm->textScroll++;
      }
      // 1 行 (16 ピクセル) 未満の分は BG0 の縦スクロールでずらし, 1 行分流れるたびに描く行を 1 行上へ詰める
      SHADOW_BGVOFS(0) = vm->textScroll & 15;
      if (vm->textScroll < ((vm->pc)->scroll).scrollEnd) {
        // 画面は 10 行分, 埋まるまでは下から描き始め, 埋まってからは上に流れ出た行を飛ばして描く
        if ((vm->textScroll >> 4) < 10) {
          TextPrinter_PrintRows(STRING(((vm->pc)->scroll).string), 0, (10 - (vm->textScroll >> 4)) * 2, 0, (vm->textScroll >> 4) + 1);
        } else {
          TextPrinter_PrintRows(STRING(((vm->pc)->scroll).string), 0, 0, (vm->textScroll >> 4) - 10, (vm->textScroll >> 4) + 1);
        }
        vm->pc--;
        return TRUE;
      }
      // 流し終えたら BG0 を消す
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG0_ON;
      SHADOW_BGVOFS(0) = 0;
      break;
    }
    case SCROLL_MODE_CREDITS: {
      if ((vm->time & 1) == 0) {
        vm->textScroll++;
      }
      // 1 行 (16 ピクセル) 未満の分は BG0 の縦スクロールでずらし, 1 行分流れるたびに描く行を 1 行上へ詰める
      SHADOW_BGVOFS(0) = vm->textScroll & 15;
      if (vm->textScroll < ((vm->pc)->scroll).scrollEnd) {
        // 画面は 10 行分, 埋まるまでは下から描き始め, 埋まってからは上に流れ出た行を飛ばして描く
        if ((vm->textScroll >> 4) < 10) {
          TextPrinter_PrintRows(STRING(((vm->pc)->scroll).string), 6, (10 - (vm->textScroll >> 4)) * 2, 0, (vm->textScroll >> 4) + 1);
        } else {
          TextPrinter_PrintRows(STRING(((vm->pc)->scroll).string), 6, 0, (vm->textScroll >> 4) - 10, (vm->textScroll >> 4) + 1);
        }
        vm->pc--;
        return TRUE;
      }
      // 流し終えたら BG0 を消す
      gVideoRegBuffer.dispcnt &= ~DISPCNT_BG0_ON;
      SHADOW_BGVOFS(0) = 0;
      break;
    }
  }
  return FALSE;
}

// 0x08022DF0
static bool32 ScriptCmd_Transition(VM* vm) {
  struct ScriptCmdCommon* c = &(vm->pc)->c;
  if (c->status == 0) {  // wait_transition_end
    if (vm->transition != TRANSITION_NONE) {
      vm->pc = (void*)(c - 1);
      return TRUE;
    }
  } else {
    // start_transition XX
    vm->transition = c->status;
    if (vm->transition & TRANSITION_Z) {
      gPaletteManager.buf[0] = RGB_BLACK;
    }
  }
  return FALSE;
}

// 文字列(string.s) を表示させる
// プロローグの "あれから2ヶ月後" の表示でしか使われていない (トランジションと組み合わせて使われることを想定されてる？)
static bool32 ScriptCmd_PrintString(VM* vm) {
  struct ScriptCmdCommon* c = &(vm->pc)->c;
  if (c->work == 0) {  // print_string_end
    *(u32*)&vm->string = 0;
    gVideoRegBuffer.dispcnt &= ~DISPCNT_BG0_ON;
  } else {
    *(u32*)&vm->string = ((c->work & 0xFFFF) | ((u32)c->status << 16) | ((u32)c->val2 << 24));
    gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
  }
  return FALSE;
}

/*
残機数を示すコマンド
レジスタンスベースによるステージへの転送時、リトライ時などに実行される
*/
static bool32 ScriptCmd_Indicator(VM* vm) {
  Entity* indicator;
  Boss* boss = (Boss*)vm->actors[1].entity;
  struct ScriptCmdCommon* c = &(vm->pc)->c;

  if (c->status == 0) {
    if (vm->indicator == NULL) {
      return FALSE;
    }
    goto _REDO;
  }
  if (gVFXHeaderPtr->remaining == 0) {
  _REDO:
    vm->pc = (void*)(c - 1);
    return TRUE;
  }

  // Remove old indicator
  indicator = (Entity*)vm->indicator;
  if (indicator != NULL) {
    indicator->flags &= ~DISPLAY;
    indicator->flags &= ~FLIPABLE;
    SET_VFX_ROUTINE(indicator, ENTITY_DISAPPEAR);
  }

  switch (((vm->pc)->c).status - 1) {
    case 0: {
      if (!IS_MISSION) {
        vm->indicator = CreateExlifeIndicator((gScore.total)->extraLife);
        PlaySound(SE_CUTSCENE);
        break;
      }

      if (((vm->pc)->c).val2 == 2) {
        PlaySound(SE_MISSION_VOICE);
      } else {
        PlaySound(SE_CUTSCENE);
      }
      vm->indicator = CreateTelop(TELOP_MISSION_START);
      if (((vm->pc)->c).val2 == 3) {
        break;
      }
      CreateExlifeIndicator((gScore.total)->extraLife);
      break;
    }

    case 1:
    case 5: {
      if ((gScore.total)->extraLife != 0) {
        if (IS_MISSION) {
          vm->indicator = CreateTelop(TELOP_MISSION_FAILED);
          break;
        }
        vm->indicator = NULL;
        break;
      }
      vm->indicator = CreateTelop(TELOP_GAME_OVER);
      break;
    }

    case 2: {
      vm->indicator = CreateTelop(TELOP_MISSION_COMPLETED);
      PlaySound(SE_CUTSCENE);
      break;
    }

    case 3: {
      PlaySound(SE_CAUTION);
      if (boss != NULL) {
        gHUD.boss = boss;
      }
      vm->indicator = CreateTelop(TELOP_WARNING);
      break;
    }
  }

  return FALSE;
}

/*
status:
  0: メッセージの描画 (val = MsgID)
  1:
  2: Message.modeが特定の値になるまで待機
  3: あとで出す台詞を VM.pendingMsgIDs に取っておく
  4: 取っておいた台詞 (VM.pendingMsgIDs) を種類を指定して出す
  5: 取っておいた台詞を出す
  6: 取っておいた台詞を消す
  7: メッセージを強制終了
*/
static bool32 ScriptCmd_Message(VM* vm) {
  switch (((vm->pc)->c).status) {
    case 0: {  // print_message
      MsgWin_Show(*(MsgID*)&(((vm->pc)->c).work), (u16)((vm->pc)->c).val2);
      break;
    }
    case 1: {
      if (FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
        MsgWin_Show(*(MsgID*)&((vm->pc)->c).work, 0x50);
        break;
      }
      if (((vm->pc)->c).val2 == 0) {
        MsgWin_ShowMessage(*(MsgID*)&((vm->pc)->c).work);
      } else {
        MsgWin_Continue(*(MsgID*)&((vm->pc)->c).work);
      }
      break;
    }
    case 2: {  // wait_msgbox_end
      if (((vm->pc)->c).val2 == 0) {
        if (IS_MSG_OPEN()) {
          vm->pc--;
          return TRUE;
        }
      } else if (IS_MSG_BUSY()) {
        vm->pc--;
        return TRUE;
      }
      break;
    }
    case 3: {  // set_pending_message
      vm->pendingMsgIDs[((vm->pc)->c).val2] = ((vm->pc)->c).work;
      break;
    }
    case 4: {
      if (vm->pendingMsgIDs[((vm->pc)->c).val2] != 0xFFFF) {
        MsgWin_Show(vm->pendingMsgIDs[((vm->pc)->c).val2], *(u16*)&((vm->pc)->c).work);
        vm->pendingMsgIDs[((vm->pc)->c).val2] = 0xFFFF;
      }
      break;
    }
    case 5: {
      if (vm->pendingMsgIDs[((vm->pc)->c).val2] != 0xFFFF) {
        MsgWin_ShowMessage(vm->pendingMsgIDs[((vm->pc)->c).val2]);
        vm->pendingMsgIDs[((vm->pc)->c).val2] = 0xFFFF;
      }
      break;
    }
    case 6: {
      vm->pendingMsgIDs[((vm->pc)->c).val2] = 0xFFFF;
      break;
    }
    case 7: {  // kill_message
      MSG->flags |= MSG_FLAG_TERMINATE;
      break;
    }
  }
  return FALSE;
}

/*
status:
 0: 今のBGMを止めて新しいBGM(val)を流す
 1: BGMをなくす
 2: BGMが終わるまで待機(このコマンドを再度やり直す)
*/
static bool32 ScriptCmd_Bgm(VM* vm) {
  struct ScriptCmdCommon* c = &(vm->pc)->c;
  switch (c->status) {
    case 0: {
      if (vm->bgm != MUS_NONE) {
        FadeOutBGM(vm->bgm & 0xFFFF);
      }
      PlayBGM(*(u16*)&((vm->pc)->c).work);
      vm->bgm = ((vm->pc)->c).work;
      break;
    }

    case 1: {
      if (vm->bgm != MUS_NONE) {
        FadeOutBGM(vm->bgm & 0xFFFF);
        vm->bgm = MUS_NONE;
      }
      break;
    }

    case 2: {
      if (vm->bgm != MUS_NONE) {
        if (_isSoundPlaying(vm->bgm)) {
          vm->pc--;
          return TRUE;
        }
      }
      break;
    }
  }
  return FALSE;
}

/*
status:
 0: コマンドで指定したSEを流す
 1: コマンドで指定したSEを止める
 2: コマンドで指定したSEをフェードアウトさせる(val4=SoundID)
*/
static bool32 ScriptCmd_Se(VM* vm) {
  struct ScriptCmdCommon* c = &(vm->pc)->c;
  switch (c->status) {
    case 0: {
      PlaySound(c->work);
      break;
    }
    case 1: {
      StopSound(c->work);
      break;
    }
    case 2: {
      FadeOutSound(c->work, c->val2);
      break;
    }
    default: {
      break;
    }
  }
  return FALSE;
}

/*
ゼロにアクションを強制させる
status:
 00: ゼロの座標を強制的に移動 & 固定
 01: ゼロの座標固定を解除
 02: ゼロを仁王立ちさせる
 03:
 04:
 05:
 06:
 07:
 08:
 09: ゼロを指定した座標まで歩いて移動させる
 10: テレポートしてきたモーションさせる
 11:
 12: セイバー以外の武器を禁止 オメガにトドメさすとき？
 13: エルフのポジションをリセット
*/
static bool32 ScriptCmd_ControlZero(VM* vm) {
  Player* z = (Player*)vm->actors[0].entity;
  if (((vm->pc)->c).status == 12) {
    (&gGameState.save.status)->weapons[0] = WEAPON_SABER;
    (&gGameState.save.status)->weapons[1] = WEAPON_SABER;
  }
  if (z != NULL) {
    switch (((vm->pc)->c).status) {
      case 0: {
        (vm->forceCoord).x = z->pos.x;
        (vm->forceCoord).y = z->pos.y;
        break;
      }
      case 1: {
        (vm->forceCoord).x = (vm->forceCoord).y = -1;
        break;
      }
      case 2: {
        z->mode[1] = ZERO_TALK;
        z->mode[2] = TALK_STEP_0;
        z->mode[3] = 0;
        break;
      }
      case 3: {
        gInChat = FALSE;
        break;
      }
      case 4: {
        z->mode[1] = ZERO_TELEPORT;
        z->mode[2] = TELEPORT_STEP_0;
        z->mode[3] = TELEPORT_STEP_2;
        break;
      }
      case 5: {
        gInTransport = TRUE;
        z->mode[1] = ZERO_TELEPORT;
        z->mode[2] = TELEPORT_STEP_3;
        z->mode[3] = 0;
        PlaySound(SE_TENSOU);
        break;
      }
      case 6: {
        z->mode[1] = ZERO_TELEPORT;
        z->mode[2] = TELEPORT_STEP_4;
        z->mode[3] = 0;
        gInTransport = FALSE;
        PlaySound(SE_TENSOU);
        break;
      }
      case 7: {
        if (z->mode[1] != ZERO_GROUND) {
          vm->pc--;
          return TRUE;
        }
        break;
      }
      case 8: {
        if ((*(u32*)(z->mode) & 0xFFFF00) != 0) {
          vm->pc--;
          return TRUE;
        }
        break;
      }
      case 9: {
        const s32 d = z->pos.x - ((vm->pc)->c).work;
        if (d < -PIXEL(2)) {
          vm->forcedKey = KEY_EVENT | DPAD_RIGHT;
          vm->pc--;
          return TRUE;
        } else if (d > PIXEL(2)) {
          vm->forcedKey = KEY_EVENT | DPAD_LEFT;
          vm->pc--;
          return TRUE;
        }
        z->pos.x = ((vm->pc)->c).work;
        vm->forcedKey = KEY_EVENT;
        break;
      }
      case 10: {
        z->mode[1] = ZERO_CYBER;
        z->mode[2] = CYBER_DOOR_STEP_2;
        z->mode[3] = 0;
        break;
      }
      case 11: {
        ZERO_B4(z)->inCyberSpace = TRUE;
        break;
      }
      case 12: {
        (ZERO_B4(z)->status).weapons[0] = WEAPON_SABER;
        (ZERO_B4(z)->status).weapons[1] = WEAPON_SABER;
        break;
      }
      case 13: {
        Player_ResetSatelliteElfPosition(z);
        break;
      }
    }
  }
  return FALSE;
}

// ステージに変化を与えるためのコマンド
static bool32 ScriptCmd_StageGimmick(VM* vm) {
  const struct ScriptCmdCommon* c = &(vm->pc)->c;
  switch (c->status) {
    case 0: {
      World_Exit();
      World_Reset(((vm->pc)->c).val2, &gWorld.map.cameraPos);
      break;
    }
    case 1: {
      gWorld.state[c->val2] = (u8)c->work;
      break;
    }
  }

  return FALSE;
}

static bool32 ScriptCmd_SpawnControl(VM* vm) {
  const struct ScriptCmdCommon* c = &(vm->pc)->c;
  switch (c->status) {
    case 0: {
      gSpawnManager.spawnDisabled |= (1 << 0);
      break;
    }
    case 1: {
      gSpawnManager.spawnDisabled &= ~(1 << 0);
      break;
    }
    case 2: {
      Spawn_ClipRange(c->work, gSpawnManager.boundsY.max);
      break;
    }
    case 3: {
      Spawn_ClipRange(gSpawnManager.boundsY.min, c->work);
      break;
    }
  }
  return FALSE;
}

static bool32 ScriptCmd_HitboxControl(VM* vm) {
  switch (((vm->pc)->c).status) {
    case 0: {
      gHitboxManager.sweep |= (1 << 1);
      break;
    }

    case 1: {
      gHitboxManager.sweep = 0;
      break;
    }

    case 2: {
      gHitboxManager.disabled |= HITBOXMAN_DISABLED;
      break;
    }

    case 3: {
      gHitboxManager.disabled &= ~HITBOXMAN_DISABLED;
      break;
    }
  }

  return FALSE;
}

static bool32 ScriptCmd_LockMenu(VM* vm) {
  switch (((vm->pc)->c).status) {
    case 0: {
      gStageRun.missionStatus |= DISABLE_MENU;
      break;
    }
    case 1: {
      gStageRun.missionStatus &= ~DISABLE_MENU;
      break;
    }
  }
  return FALSE;
}

static bool32 ScriptCmd_Cutscene(VM* vm) {
  struct ScriptCmdCommon* c = &(vm->pc)->c;
  switch (c->status) {
    case 0: {  // cutscene_start, イベント区間の開始を示す
      vm->eventID = c->val2;
      if (!FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
        if (FLAG(gSystemSaveData.flags, vm->eventID)) {  // すでに見たことのあるイベントならスキップ可能にする
          gStageRun.missionStatus |= SKIPPABLE_CUTSCENE;
        }
      }
      break;
    }
    case 1: {  // cutscene_end, イベント区間の終了を示す
      if (!FLAG(gSystemSaveData.flags, vm->eventID)) {
        SET_FLAG(gSystemSaveData.flags, vm->eventID);  // 初見のイベントなら見たことをあらわすフラグを立てる
        SystemData_Save();
      }
      gStageRun.missionStatus &= ~SKIPPABLE_CUTSCENE;
      break;
    }
  }
  return FALSE;
}

// 汎用的なグラフィックデータを読み込んでおくためのコマンド
static bool32 ScriptCmd_LoadCommonGraphics(VM* vm) {
  LOAD_OBJECT_GRAPHIC(OM000_COMMON_FX);
  LOAD_OBJECT_GRAPHIC(OM003_EMOTION_BUBBLE);
  LOAD_OBJECT_GRAPHIC(OM209_NUMBER);
  Element_ReloadGraphic();
  return FALSE;
}

static bool32 ScriptCmd_DropItem(VM* vm) {
  const struct ScriptCmdCommon* c = &(vm->pc)->c;
  ScriptActor* se = &vm->actors[c->work];
  Entity* e = se->entity;
  if (c->status == 0) {
    TryDropItem(c->val2, (Coords32*)c->work);
  } else if (e != NULL) {
    TryDropItem(c->val2, &e->pos);
  }
  return FALSE;
}

/**
 * @brief opcode=34, リザルト画面
 * @note 0x080236C0
 */
static bool32 ScriptCmd_ResultScreen(VM* vm) {
  const struct ScriptCmdCommon* c = &(vm->pc)->c;
  if (c->status == 0) {
    // start_result_screen
    ResultScreen_Init(&gGameState.scene.result);
  } else {
    // wait_for_result_screen_end
    bool32 status = ResultScreen_Update(&gGameState.scene.result);  // 0: 終了, 1: 処理中
    if (status == 1) {
      vm->pc--;
      return TRUE;
    }
  }
  return FALSE;
}

// ゼロがミッションに出撃した後のシエルの独り言
static bool32 ScriptCmd_CielGoodLuck(VM* vm) {
  if (((vm->pc)->c).status == 0) {
    if (CielGoodluckMsgIDs[(gScore.total)->lastStage] != 0) {
      MsgWin_ShowMessage(CielGoodluckMsgIDs[(gScore.total)->lastStage]);
    }
  } else if (FLAG(gRunProgress.progress.flags, FLAG_FIRST4_DONE) == 0) {
    MsgWin_ShowMessage(MSG_CIEL_GOODLUCK(0));
  } else if (FLAG(gRunProgress.progress.flags, FLAG_MID3_DONE) == 0) {
    MsgWin_ShowMessage(MSG_CIEL_GOODLUCK(1));
  } else if (FLAG(gRunProgress.progress.flags, FLAG_AREAX2_DONE) == 0) {
    MsgWin_ShowMessage(MSG_CIEL_GOODLUCK(2));
  } else if (FLAG(gRunProgress.progress.flags, FLAG_LATER4_DONE) == 0) {
    MsgWin_ShowMessage(MSG_CIEL_GOODLUCK(3));
  } else if (FLAG(gRunProgress.progress.flags, FLAG_SUBARCADIA_DONE) == 0) {
    MsgWin_ShowMessage(MSG_CIEL_GOODLUCK(4));
  } else {
    MsgWin_ShowMessage(MSG_CIEL_GOODLUCK(5));
  }
  return FALSE;
}

// ストパーラ系のエルフの効果を強制終了する
static bool32 ScriptCmd_StopTimeElf(VM* vm) {
  if (gTimeElfTimer != 0) {
    CLEAR_FLAG(gRunProgress.progress.flags, TIME_ELF_ENABLED);
    TurnUpBGM();
    gTimeElfTimer = 0;
  }
  StopSound(SE_TIME_ELF);
  StopSound(SE_TIME_ELF_HURRY);
  return FALSE;
}

// Object の絵 (OMxxx) の最初の 1 枚をその場で描く, scale は 256 で等倍 (512 まで), それ以外は拡大縮小して描く
static void Movie_DrawObjectSprite(u8 id, s32 x, s32 y, u16 scale) {
  Sprite s;
  Viewport dp;
  Coords32 c;

  dp.topLeft.x = 0, dp.topLeft.y = 0;
  c.x = x, c.y = y;
  if (scale != 256) {
    Sprite_InitScaleRotateDouble(&s, ((Metasprite**)gObjectMetaspriteTable)[id], &c);
  } else {
    Sprite_InitRegular(&s, ((Metasprite**)gObjectMetaspriteTable)[id], &c);
  }
  s.oam.tileNum = gObjectTilenums[id];
  s.oam.paletteNum = gObjectPalIDs[id];
  s.spriteIdx = 0;
  if (scale != 256) {
    if (scale > 512) {
      scale = 512;
    }
    s.mag.x = scale;
    s.mag.y = scale;
    s.oam.matrixNum = id & 0x1F;  // アフィン行列は 32 個しかないので収める
    Sprite_ScaleRotate(&s, 0);
    TaskCB_DrawScaleRotateSpriteDouble(&s, &dp);
  } else {
    TaskCB_DrawRegularSprite(&s, &dp);
  }
}

// play_movie, ムービーシーンを再生する
// このゲームでの ムービーシーンは 次の3つ (静止した一枚絵だけのものはここには該当しない)
// - プロローグで落ちてきた宇宙船を発見したときのムービー
// - オリジナルゼロが出てきたときのムービー
// - 後半の4ミッションを終えた後にオメガによる洗脳が始まるときのムービー
// 残差: レジスタンスが飛び去る所の掛け算でレジスタが入れ替わる (r0/r1), 3 段目の COS(time) >> 6 が ldrsh + asrs ではなく ldrh + lsls/asrs に畳まれる
// 試済: 座標の式の書き方 (足し算の順, 括弧), dx を負にする, COS を s32 のローカルで受ける (ldrsh は一致するが strh の cross-jump が崩れる), 未: COS の自然な形
NON_MATCH static bool32 ScriptCmd_PlayMovie(VM* vm) {
#ifdef NONMATCHING_C
  switch (((vm->pc)->movie).step) {
    case MOVIE_FIND_SPACECRAFT + MOVIE_SETUP: {
      // 宇宙船の絵を BG1 に, シエル, ゼロ, レジスタンスの絵を Object に読み込む
      SHADOW_BGCNT(1) = (BGCNT_SCREENBASE(2) | BGCNT_256COLOR | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(3));
      gVideoRegBuffer.dispcnt = (gVideoRegBuffer.dispcnt & ~DISPCNT_BG_ALL_ON) | (DISPCNT_OBJ_ON | DISPCNT_BG1_ON);
      SHADOW_BGHOFS(1) = 0;
      SHADOW_BGVOFS(1) = 80;
      LoadGraphic(BG_GRAPHIC(BG_CS_OMEGA_SHIP), BG_CHAR_OFFSET(1));
      LoadPalette(BG_PALETTE(BG_CS_OMEGA_SHIP), 0);
      Bg_LoadMap(USE_BG1, gBgMapOffsets, BG_CS_OMEGA_SHIP, 0, 0);
      LOAD_OBJECT_GRAPHIC(OM131_SPACECRAFT_RESISTANCES);
      LOAD_OBJECT_GRAPHIC(OM132_SPACECRAFT_ZERO);
      LOAD_OBJECT_GRAPHIC(OM133_SPACECRAFT_CIEL);
      PauseAllPaletteAnimations();
      vm->time = 0;
      break;
    }
    case MOVIE_FIND_SPACECRAFT + MOVIE_PLAY: {
      // 1 秒経ったら, 3 人を少しずつ下へ, シエルとゼロは右へ, レジスタンスは左へずらしていく
      s32 d = (vm->time - 60) * 16;
      if (d < 0) {
        d = 0;
      }
      // 宇宙船の絵は途中から上下に揺らす
      if (vm->time > 220) {
        SHADOW_BGVOFS(1) = ((COS((vm->time - 220) * 128 / 120) * 5) >> 5) + 40;
      }

      // シエル: 1 秒経ったら拡大しながら手前に来て, 100 フレームから右へ飛び去る
      if (vm->time > 60) {
        if (vm->time < 100) {
          Movie_DrawObjectSprite(OM133_SPACECRAFT_CIEL, d + PIXEL(208), d + PIXEL(112), vm->time + 196);
        } else if (vm->time < 160) {
          s32 dx = (vm->time - 100) * 8 * (vm->time - 100);
          s32 x = d + PIXEL(208);
          Movie_DrawObjectSprite(OM133_SPACECRAFT_CIEL, dx + x, d + PIXEL(112), vm->time + 196);
        }
      } else {
        Movie_DrawObjectSprite(OM133_SPACECRAFT_CIEL, d + PIXEL(208), d + PIXEL(112), 256);
      }

      // レジスタンス: 160 フレームから拡大し, 200 フレームから左へ飛び去る
      if (vm->time > 160) {
        if (vm->time < 200) {
          Movie_DrawObjectSprite(OM131_SPACECRAFT_RESISTANCES, PIXEL(64) - d, d + PIXEL(112), vm->time + 96);
        } else if (vm->time < 280) {
          s32 dx = (vm->time - 200) * 8 * (vm->time - 200);
          s32 x = PIXEL(64) - d;
          Movie_DrawObjectSprite(OM131_SPACECRAFT_RESISTANCES, x - dx, d + PIXEL(112), vm->time + 96);
        }
      } else {
        Movie_DrawObjectSprite(OM131_SPACECRAFT_RESISTANCES, PIXEL(64) - d, d + PIXEL(112), 256);
      }

      // ゼロ: 180 フレームから拡大し, 220 フレームから右へ飛び去る
      if (vm->time > 180) {
        if (vm->time < 220) {
          Movie_DrawObjectSprite(OM132_SPACECRAFT_ZERO, d + PIXEL(176), d + PIXEL(96), vm->time + 76);
        } else if (vm->time < 280) {
          s32 dx = (vm->time - 220) * 8 * (vm->time - 220);
          s32 x = d + PIXEL(176);
          Movie_DrawObjectSprite(OM132_SPACECRAFT_ZERO, dx + x, d + PIXEL(96), vm->time + 76);
        }
      } else {
        Movie_DrawObjectSprite(OM132_SPACECRAFT_ZERO, d + PIXEL(176), d + PIXEL(96), 256);
      }

      if (vm->time < 340) {
        vm->pc--;
        return TRUE;
      }
      TextPrinter_LoadAsciiFont();
      break;
    }
    case MOVIE_OMEGA_ZERO_APPEAR + MOVIE_SETUP: {
      // 砕けるアーマーを BG2 に, オリジナルゼロを BG1 に重ねる
      TextPrinter_ResetGlyphs();
      gVideoRegBuffer.dispcnt = (gVideoRegBuffer.dispcnt & ~DISPCNT_BG_ALL_ON) | (DISPCNT_WIN0_ON | DISPCNT_OBJ_ON | DISPCNT_BG2_ON | DISPCNT_BG1_ON);
      SHADOW_BGCNT(2) = (BGCNT_SCREENBASE(30) | BGCNT_PRIORITY(2));
      SHADOW_BGHOFS(2) = 0;
      SHADOW_BGVOFS(2) = 0;
      LoadGraphic(BG_GRAPHIC(BG_CS_OMEGA_ARMOR_BREAK), BG_CHAR_OFFSET(0));
      LoadPalette(BG_PALETTE(BG_CS_OMEGA_ARMOR_BREAK), 0);
      Bg_LoadMap(USE_BG2, gBgMapOffsets, BG_CS_OMEGA_ARMOR_BREAK, 0, 0);
      SHADOW_BGCNT(1) = (BGCNT_SCREENBASE(29) | BGCNT_256COLOR | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(3));
      SHADOW_BGHOFS(1) = 0;
      SHADOW_BGVOFS(1) = 96;
      LoadGraphic(BG_GRAPHIC(BG_CS_OMEGA_ZERO), BG_CHAR_OFFSET(1));
      LoadPalette(BG_PALETTE(BG_CS_OMEGA_ZERO), 0);
      Bg_LoadMap(USE_BG1, gBgMapOffsets, BG_CS_OMEGA_ZERO, 0, 0);
      PauseAllPaletteAnimations();
      StartPaletteAnimation(PANIM_273, 0);
      vm->time = 0;
      break;
    }
    case MOVIE_OMEGA_ZERO_APPEAR + MOVIE_PLAY: {
      StepPaletteAnimation(PANIM_273);

      // 2 枚の BG をそれぞれ別の周期で上下に揺らす
      if ((vm->time >= 64) && (vm->time <= 192)) {
        SHADOW_BGVOFS(1) = ((SIN(vm->time) * 3) >> 4) + 48;
      }
      if (vm->time < 64) {
        SHADOW_BGVOFS(2) = (SIN(vm->time) * 5) >> 4;
      } else if ((vm->time >= 64) && (vm->time <= 192)) {
        SHADOW_BGVOFS(2) = ((SIN(vm->time) * 9) >> 6) + 44;
      } else {
        SHADOW_BGVOFS(2) = 8 + (COS(vm->time) >> 6);
      }

      // 揺れが収まったら台詞を出し, BG1 を別の絵に切り替える
      if (vm->time == 256) {
        MsgWin_ShowMessage(MSG_WEIL_LABO(34));  // クックックッ… キサマが伝説のレプリロイド？ おめでたいヤツよの…
        SHADOW_BGCNT(1) = (BGCNT_SCREENBASE(24) | BGCNT_256COLOR | BGCNT_CHARBASE(1) | BGCNT_PRIORITY(3));
        Bg_LoadMap(USE_BG1, gBgMapOffsets, BG_CS_OMEGA_ZERO, 0, 0);
      }

      // 台詞の間は時間を巻き戻して待ち, 台詞が閉じたら暗転させて 1000 フレーム以降へ飛ばす
      if ((vm->time >= 257) && (vm->time <= 999)) {
        if (vm->time == 704) {
          vm->time = 448;
        }
        if (!IS_MSG_OPEN()) {
          gStageRun.vm.transition = TRANSITION_OUT | TRANSITION_WHITE;
          vm->time += 768;
        }
      } else if ((vm->time > 999) && (gStageRun.vm.transition == TRANSITION_NONE)) {
        break;
      }
      vm->pc--;
      return TRUE;
    }
    case MOVIE_OMEGA_ZERO_APPEAR + MOVIE_END: {
      if (gStageRun.vm.transition != TRANSITION_NONE) {
        vm->pc--;
        return TRUE;
      }
      RemovePaletteAnimation(PANIM_273);
      TextPrinter_LoadAsciiFont();
      FALLTHROUGH;
    }
    case MOVIE_FIND_SPACECRAFT + MOVIE_END: {
      gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG1_ON | DISPCNT_OBJ_ON);
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      ResumeAllPaletteAnimations();
      break;
    }
    case MOVIE_BRAIN_CONTROL + MOVIE_SETUP: {
      DisableBG0();
      SHADOW_BGCNT(1) = (BGCNT_SCREENBASE(31) | BGCNT_256COLOR | BGCNT_PRIORITY(3));
      gVideoRegBuffer.dispcnt = (gVideoRegBuffer.dispcnt & ~DISPCNT_BG_ALL_ON) | (DISPCNT_OBJ_ON | DISPCNT_BG1_ON);
      SHADOW_BGHOFS(1) = 0;
      SHADOW_BGVOFS(1) = 96;
      LoadGraphic(BG_GRAPHIC(BG_CS_BRAIN_CONTROL), BG_CHAR_OFFSET(0));
      LoadPalette(BG_PALETTE(BG_CS_BRAIN_CONTROL), 0);
      Bg_LoadMap(USE_BG1, gBgMapOffsets, BG_CS_BRAIN_CONTROL, 0, 0);
      PauseAllPaletteAnimations();
      vm->time = 0;
      break;
    }
    case MOVIE_BRAIN_CONTROL + MOVIE_PLAY: {
      // 絵を揺らしてから, 別のマップに切り替えて止める
      if ((vm->time >= 64) && (vm->time <= 192)) {
        SHADOW_BGVOFS(1) = ((SIN(vm->time) + 256) * 3) >> 4;
      }
      if (vm->time == 192) {
        SHADOW_BGVOFS(1) = 0;
        SHADOW_BGCNT(1) = (SHADOW_BGCNT(1) & ~BGCNT_SCREENBASE(31)) | BGCNT_SCREENBASE(2);
        Bg_LoadMap(USE_BG1, gBgMapOffsets, BG_CS_BRAIN_CONTROL, 0, 0);
      }
      if (vm->time <= 192) {
        vm->pc--;
        return TRUE;
      }
      EnableBG0(gGameState.bg0, SCREEN_BASE(0), 704 * sizeof(BgMapEntry), RGB(0, 30, 0));
      TextPrinter_LoadAsciiFont();
      break;
    }
    case MOVIE_BRAIN_CONTROL + MOVIE_END: {
      gVideoRegBuffer.dispcnt &= ~(DISPCNT_BG1_ON | DISPCNT_OBJ_ON);
      gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
      ResumeAllPaletteAnimations();
      break;
    }
  }
  return FALSE;
#else
  INCFUNC("asm/func/ScriptCmd_PlayMovie.inc");
#endif
}
