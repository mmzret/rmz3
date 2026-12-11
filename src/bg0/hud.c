#include "hud.h"

#include "bg.h"
#include "boss.h"
#include "gfx.h"
#include "global.h"
#include "graphic.h"
#include "palette.h"
#include "player.h"
#include "progress.h"
#include "score.h"
#include "window.h"

HUD gHUD;

static void HUD_DrawHPAndWeapons(HUD*);
static void HUD_DrawBossHP(HUD*);
static void HUD_WriteTimeLeftTiles(HUD*);

// BG マップの (x, y) から右へ並ぶ 2 タイルを, u32 として 1 回で書き込む先
#define BGMAP_PAIR(bgmap, x, y) (*(u32*)&(bgmap)[(y) * 32 + (x)])
// 左右に並ぶ 2 タイルの BgMapEntry を, BGMAP_PAIR に書き込む u32 にまとめる
#define TILE_PAIR(left, right) (((right) << 16) | (left))

extern const Graphic gGraphic_HUD;
extern const Palette gPalette_HUD;

extern const Graphic gGraphic_Unk17;
extern const Palette gPalette_Unk17;

extern const Graphic gGraphic_LogoDemo;
extern const Palette gPalette_LogoDemo;

// HUD の描画先を bg0 にして, 表示する対象 (ゼロ, ボス, 残り時間) をすべて外す
void HUD_Reset(BgMapEntry* bg0) {
  gHUD.bg0 = bg0;
  gHUD.offset_y = 0;
  gHUD.z = NULL;
  gHUD.boss = NULL;
  gHUD.timeLeft = NULL;
}

// HUD を描く, 初回は絵を読み込み, デモプレイ中は体力ゲージの代わりにタイトルロゴを左上に出す
void HUD_Draw(void) {
  gWindowRegBuffer.winin[2] |= WINOUT_WIN01_BG0;
  if (gHUD.offset_y == 0) {
    if (!FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
      LoadGraphic(&gGraphic_Unk17, (void*)CHAR_BASE(0));
      LoadPalette(&gPalette_Unk17, 0);
      LoadGraphic(&gGraphic_HUD, (void*)CHAR_BASE(0));
      LoadPalette(&gPalette_HUD, 0);
    } else {
      LoadGraphic(&gGraphic_LogoDemo, (void*)CHAR_BASE(0));
      LoadPalette(&gPalette_LogoDemo, 0);
    }
    gHUD.offset_y = 1;
  }

  if (!FLAG(gRunProgress.progress.flags, DEMO_PLAY)) {
    HUD_DrawHPAndWeapons(&gHUD);
    HUD_DrawBossHP(&gHUD);
  } else {
    gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
    if (gHUD.offset_y < 32) gHUD.offset_y++;
    SHADOW_BGVOFS(0) = 32 - gHUD.offset_y;
    Bg_LoadMapTo(gHUD.bg0, gBgMapOffsets, BG_LOGO_DEMO, 0, 0);  // デモプレイ中はタイトルロゴを左上に表示
  }
}

// 残り時間が設定されているときだけ, 画面上部に残り時間を出す
void HUD_DrawTimeLeft(void) {
  if (gHUD.timeLeft != NULL) {
    gWindowRegBuffer.winin[2] |= WINOUT_WIN01_BG0;
    HUD_WriteTimeLeftTiles(&gHUD);
  }
}

// ゼロの体力ゲージと, 装備しているメインとサブの武器のアイコンを画面左側に描く
// 残差は命令の並びが同じでレジスタ割り当てだけ, 原典は hp が r7 で main を r3 から r1 へ写してから比べる (こちらは hp が r8, main/sub が r6/r7), else 側の行アドレスを r8 に置く
// 試済: element を s16, ofs を s32, 加算の順, bg0 を動かす, 宣言順, main/sub を s32, maxHP を u8/s32/s16 (s16 が最良), 未: main/sub の読み方, hud->z をローカルにする
NON_MATCH static void HUD_DrawHPAndWeapons(HUD* hud) {
#ifdef NONMATCHING_C
  BgMapEntry* bg0 = hud->bg0;
  if (hud->z != NULL) {
    s32 ofs;
    u8 main, sub;
    s16 maxHP;
    s16 hp;
    gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
    hp = (hud->z->body).hp;
    maxHP = Player_GetBaseMaxHP(hud->z);
    {
      PlayerStatus* status = &ZERO_B4(hud->z)->status;
      s16 element;
      main = status->weapons[0];
      sub = status->weapons[1];
      element = status->element;
      // チップの属性で武器アイコンの色を変える
      ofs = (element & 1) * TILE_PAIR(8, 8) + (element & 2) * TILE_PAIR(0x30, 0x30);
    }
    BGMAP_PAIR(bg0, 0, 10) = TILE_PAIR(0x120B, 0x120C);
    BGMAP_PAIR(bg0, 0, 11) = TILE_PAIR(0x122B, 0x122C);
    if (main == sub) {
      BGMAP_PAIR(bg0, 0, 12) = sub * TILE_PAIR(2, 2) + TILE_PAIR(0x120D, 0x120E) + ofs;
      BGMAP_PAIR(bg0, 0, 13) = sub * TILE_PAIR(2, 2) + TILE_PAIR(0x122D, 0x122E) + ofs;
    } else {
      BGMAP_PAIR(bg0, 0, 12) = main * TILE_PAIR(2, 2) + TILE_PAIR(0x120D, 0x120E) + ofs;
      BGMAP_PAIR(bg0, 0, 13) = main * TILE_PAIR(2, 2) + TILE_PAIR(0x124D, 0x124E) + ofs;
      BGMAP_PAIR(bg0, 0, 14) = sub * TILE_PAIR(2, 2) + TILE_PAIR(0x120D, 0x120E) + ofs;
      BGMAP_PAIR(bg0, 0, 15) = sub * TILE_PAIR(2, 2) + TILE_PAIR(0x122D, 0x122E) + ofs;
    }
    bg0 += 9 * 32;  // ゲージは下から 1 行ずつ上へ描く
    if (hp <= maxHP) {
      u16 i;
      for (i = 0; i < maxHP; i += 4, bg0 -= 32) {
        if (i + 4 <= hp) {
          BGMAP_PAIR(bg0, 0, 0) = TILE_PAIR(0x1220, 0x1221);
        } else if (i > hp) {
          BGMAP_PAIR(bg0, 0, 0) = TILE_PAIR(0x12A0, 0x12A1);
        } else {
          BGMAP_PAIR(bg0, 0, 0) = TILE_PAIR(0x12A0, 0x12A1) - (hp & 3) * TILE_PAIR(0x20, 0x20);
        }
      }
    } else {
      u16 i;
      hp -= maxHP;
      for (i = 0; i < maxHP; i += 4, bg0 -= 32) {
        if (i + 4 <= hp) {
          BGMAP_PAIR(bg0, 0, 0) = TILE_PAIR(0x1222, 0x1223);
        } else if (i > hp) {
          BGMAP_PAIR(bg0, 0, 0) = TILE_PAIR(0x12A2, 0x12A3);
        } else {
          BGMAP_PAIR(bg0, 0, 0) = TILE_PAIR(0x12A2, 0x12A3) - (hp & 3) * TILE_PAIR(0x20, 0x20);
        }
      }
    }
    BGMAP_PAIR(bg0, 0, 0) = TILE_PAIR(0x1200, 0x1201);
    bg0[2] = 0x122A;
    bg0[32 + 2] = 0x1204 + (gScore.total)->rank;
    bg0[64 + 2] = 0x124A;
  }
#else
  INCFUNC("asm/func/HUD_DrawHPAndWeapons.inc");
#endif
}

// ボスの体力ゲージを画面右側に描く, 体力 32 ごとにゲージの色を変えて 1 本に重ねる
static void HUD_DrawBossHP(HUD* hud) {
  BgMapEntry* bg0 = hud->bg0;
  Boss* boss = hud->boss;
  if (boss != NULL) {
    u32* p;
    s16 hp;
    s16 len = 32;  // ゲージ 1 本分の体力
    gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
    hp = (boss->body).hp;
    BGMAP_PAIR(bg0, 28, 10) = TILE_PAIR(0x124B, 0x124C);
    BGMAP_PAIR(bg0, 28, 11) = TILE_PAIR(0x126B, 0x126C);
    p = &BGMAP_PAIR(bg0, 28, 9);  // 下から 1 行ずつ上へ描く
    if (hp <= 32) {
      u16 i;
      for (i = 0; i < len; i += 4, p -= 16) {
        if (i + 4 <= hp) {
          *p = TILE_PAIR(0x1224, 0x1225);
        } else if (i > hp) {
          *p = TILE_PAIR(0x12A4, 0x12A5);
        } else {
          *p = TILE_PAIR(0x12A4, 0x12A5) - (hp & 3) * TILE_PAIR(0x20, 0x20);
        }
      }
    } else if (hp <= 64) {
      u16 i;
      hp -= 32;
      for (i = 0; i < len; i += 4, p -= 16) {
        if (i + 4 <= hp) {
          *p = TILE_PAIR(0x1226, 0x1227);
        } else if (i > hp) {
          *p = TILE_PAIR(0x12A6, 0x12A7);
        } else {
          *p = TILE_PAIR(0x12A6, 0x12A7) - (hp & 3) * TILE_PAIR(0x20, 0x20);
        }
      }
    } else {
      u16 i;
      hp -= 64;
      for (i = 0; i < len; i += 4, p -= 16) {
        if (i + 4 <= hp) {
          *p = TILE_PAIR(0x1228, 0x1229);
        } else if (i > hp) {
          *p = TILE_PAIR(0x12A8, 0x12A9);
        } else {
          *p = TILE_PAIR(0x12A8, 0x12A9) - (hp & 3) * TILE_PAIR(0x20, 0x20);
        }
      }
    }
    *p = TILE_PAIR(0x1202, 0x1203);
  }
}

// 残り時間 (フレーム数) を「秒 2 桁:100 分の 1 秒 2 桁」の数字のタイルにして BG0 に書き込む
static void HUD_WriteTimeLeftTiles(HUD* hud) {
  s32 timeLeft;
  s32 secTens, secOnes, tenths, hundredths;  // 残り時間の各桁 (秒の十の位, 秒の一の位, 10 分の 1 秒, 100 分の 1 秒)
  BgMapEntry* bg0 = hud->bg0;
  gVideoRegBuffer.dispcnt |= DISPCNT_BG0_ON;
  timeLeft = *hud->timeLeft;

  secTens = (timeLeft / 600);
  bg0[52] = (secTens << 1) + 0x1380;
  bg0[53] = (secTens << 1) + 0x1381;
  bg0[52 + 32] = (secTens << 1) + 0x1395;
  bg0[53 + 32] = (secTens << 1) + 0x1396;

  secOnes = ((timeLeft / 60) % 10);
  bg0[54] = (secOnes << 1) + 0x1380;
  bg0[55] = (secOnes << 1) + 0x1381;
  bg0[54 + 32] = (secOnes << 1) + 0x1395;
  bg0[55 + 32] = (secOnes << 1) + 0x1396;
  bg0[56] = 0x1394;
  bg0[88] = 0x1394 + 0x15;

  timeLeft %= 60;
  tenths = (timeLeft / 6);
  bg0[57] = (tenths << 1) + 0x1380;
  bg0[58] = (tenths << 1) + 0x1381;
  bg0[57 + 32] = (tenths << 1) + 0x1395;
  bg0[58 + 32] = (tenths << 1) + 0x1396;

  hundredths = (((timeLeft * 100) / 60) % 10);
  bg0[59] = (hundredths << 1) + 0x1380;
  bg0[60] = (hundredths << 1) + 0x1381;
  bg0[59 + 32] = (hundredths << 1) + 0x1395;
  bg0[60 + 32] = (hundredths << 1) + 0x1396;
}
