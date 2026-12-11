#include "player.h"

#include "cyberelf.h"
#include "cyberelf_collection.h"
#include "entity_pool.h"
#include "gfx.h"
#include "palette.h"
#include "sound.h"

static Entity* sPlayer;        // 0x02000034
EntityHeader* gZeroHeaderPtr;  // 0x0203029C

static inline bool32 IsCyberElfUsed(Player* p, CyberElfID id) {
  CyberElfID* satelites;
  if (gElfFlags[id] & ELF_FLAG_UNLOCKED) {
    if (gElfFlags[id] & ELF_FLAG_USED) {
      return TRUE;
    }
    satelites = (ZERO_B4(p)->status).satelites;
    if ((ZERO_B4(p)->inCyberSpace) || ((satelites[0] == id) || (satelites[1] == id))) {
      return TRUE;
    }
  }
  return FALSE;
}

/**
 * @brief プレイヤー用の EntityHeader を初期化し, 各プレイヤーに一意の ID を振る
 * @details gZeroHeaderPtr と sPlayer もここで設定する
 * @param h 初期化する EntityHeader
 * @param p プレイヤーの配列
 * @param len 配列の長さ
 * @note 0x08025628
 */
void InitPlayerHeader(EntityHeader* h, Player* p, s16 len) {
  s16 i;

  InitEntityHeader(h, ENTITY_PLAYER, (Entity*)p, sizeof(Player), len);
  for (i = 0; i < len; i++) {
    p[i].uniqueID = gEntityIDGenerator + i;
  }
  gEntityIDGenerator += len;
  gZeroHeaderPtr = h;
  sPlayer = (void*)p;
}

/**
 * @brief 操作するプレイヤー (sPlayer の枠) を確保する
 * @return 確保したプレイヤー
 */
Entity* Player_Alloc(void) {
  Entity* p = AllocEntityFirst(gZeroHeaderPtr);
  if ((p != NULL) && (p != sPlayer)) {  // not equal
    Entity* q = Player_Alloc();
    DeleteEntityEx(gZeroHeaderPtr, p);
    p = q;
  }
  p->work[0] = 0;
  p->tileNum = 0, p->palID = 0;
  p->flags2 |= WHITE_PAINTABLE;
  p->invincibleID = p->uniqueID;
  return p;
}

/**
 * @brief スクリプトエンジンが使う 2 体目のプレイヤーを, 末尾の枠から確保する
 * @details タイル番号 512, パレット 4 を使い, work[0] を 1 にする
 * @return 確保したプレイヤー
 */
Entity* Player_AllocForScript(void) {
  Entity* p = AllocEntityLast(gZeroHeaderPtr);
  if ((p != NULL) && (p == sPlayer)) {  // equal
    Entity* q = Player_AllocForScript();
    DeleteEntityEx(gZeroHeaderPtr, p);
    p = q;
  }
  p->work[0] = 1;
  p->tileNum = 512, p->palID = 4;
  p->flags2 |= WHITE_PAINTABLE;
  p->invincibleID = p->uniqueID;
  return p;
}

/**
 * @brief プレイヤーを ENTITY_EXIT にして消す
 * @param p プレイヤー
 */
void RemovePlayer(Entity* p) { SET_PLAYER_ROUTINE(p, ENTITY_EXIT); }

/**
 * @brief ゼロの本体と影のパレットを OBJ パレットに読み込む
 * @details BODY_CHIP_OMEGA だけは本体を 4 番, 影を 8 番に, それ以外は本体を 0 番, 影を 12 番に読み込む
 * @param c BodyChip
 */
void Player_LoadZeroPalette(Entity* _, u32 c) {
  static const rgb555 sZeroPalettes[9][16] = {
      [BODY_CHIP_NONE] = {0xCA49, 0x2128, 0xB4A0, 0xC588, 0x6AD2, 0xFFFF, 0x8A1B, 0x82FF, 0x43BF, 0x575F, 0xA053, 0xAC9A, 0xB15F, 0x469F, 0x95AB, 0x9EB1},
      [BODY_CHIP_LIGHT] = {0xCA49, 0x2128, 0xB4A0, 0xC588, 0x6AD2, 0xFFFF, 0x8A1B, 0x82FF, 0x43BF, 0x575F, 0xA9A0, 0xAE26, 0xAB8E, 0xCBF8, 0x95AB, 0x9EB1},
      [BODY_CHIP_ABSORBER] = {0xCA49, 0x2128, 0xB4A0, 0xC588, 0x6AD2, 0xFFFF, 0x8A1B, 0x82FF, 0x43BF, 0x575F, 0xB189, 0xC62C, 0x6713, 0xFFFC, 0x95AB, 0x9EB1},
      [BODY_CHIP_THUNDER] = {0xCA49, 0x2128, 0xB4A0, 0xC588, 0x6AD2, 0xFFFF, 0x8A1B, 0x82FF, 0x43BF, 0x575F, 0x914D, 0x0612, 0x033F, 0xD3DF, 0x95AB, 0x9EB1},
      [BODY_CHIP_FLAME] = {0xCA49, 0x2128, 0xB4A0, 0xC588, 0x6AD2, 0xFFFF, 0x8A1B, 0x82FF, 0x43BF, 0x575F, 0x1534, 0x097F, 0x0A9F, 0xA37F, 0x95AB, 0x9EB1},
      [BODY_CHIP_ICE] = {0xCA49, 0x2128, 0xB4A0, 0xC588, 0x6AD2, 0xFFFF, 0x8A1B, 0x82FF, 0x43BF, 0x575F, 0xBD09, 0x5200, 0x6EC7, 0xFBEF, 0x95AB, 0x9EB1},
      [BODY_CHIP_PROTO] = {0xCA49, 0x2128, 0xB4A0, 0xC508, 0xEA52, 0xFFFF, 0x8A1B, 0x82FF, 0x43BF, 0x575F, 0x2D25, 0x3987, 0x39EB, 0x5AF0, 0x95AB, 0x9EB1},
      [BODY_CHIP_ULTIMA] = {0xCA49, 0x2128, 0x246A, 0x38EF, 0xDE3B, 0xFFFF, 0x8A1B, 0x82FF, 0x43BF, 0x575F, 0x1C4E, 0xA053, 0xAC9A, 0xB15F, 0x95AB, 0x9EB1},
      [BODY_CHIP_OMEGA] = {0xCA49, 0x2128, 0x30C0, 0x3988, 0xDEF2, 0xF7FD, 0xAA74, 0xB73B, 0x5BDF, 0xE35F, 0x106D, 0xA092, 0xA4B9, 0x24BF, 0xB985, 0xBE0A},
  };  // 0x0835E074

  static const rgb555 sZeroShadowPalettes[9][16] = {
      [BODY_CHIP_NONE] = {0xCA49, 0x180C, 0x1C91, 0x2116, 0x299B, 0x565E, 0x1813, 0x20D7, 0x299B, 0xCE1E, 0x180E, 0x1C92, 0x2117, 0x299B, 0x1C92, 0x2117},
      [BODY_CHIP_LIGHT] = {0xCA49, 0xA167, 0x8D87, 0x95EB, 0x1E6F, 0xAF34, 0x8D87, 0x122B, 0x12B0, 0x92F1, 0x8D87, 0x920B, 0x12AE, 0x92F1, 0x920B, 0x12AE},
      [BODY_CHIP_ABSORBER] = {0xCA49, 0x2128, 0xB189, 0xC62C, 0xD690, 0x6713, 0xB1C9, 0x422C, 0x4AAE, 0x56F0, 0xB189, 0x39EB, 0x4A6D, 0x56F0, 0xC62C, 0xD690},
      [BODY_CHIP_THUNDER] = {0xCA49, 0x04ED, 0x814E, 0x05B2, 0x0A77, 0xA2FB, 0x99AE, 0x1233, 0x9656, 0xA2B8, 0x998E, 0x15B2, 0x1257, 0x8AFB, 0x9573, 0x0DD7},
      [BODY_CHIP_FLAME] = {0xCA49, 0x1D2E, 0x1534, 0x11B9, 0x8E3E, 0x8ABF, 0x21D9, 0x961E, 0x0A9F, 0x22DC, 0x1534, 0x11B9, 0x95FA, 0x9A3C, 0x8DDB, 0x0A9F},
      [BODY_CHIP_ICE] = {0xCA49, 0x2128, 0xBCAB, 0xD56B, 0x6E47, 0xE6CD, 0xD56B, 0x6E47, 0xEA8A, 0xE6CD, 0xBCAB, 0xD56B, 0x61E9, 0x6E47, 0xD56B, 0x61E9},
      [BODY_CHIP_PROTO] = {0xCA49, 0xB128, 0xB4A0, 0x3949, 0xCA0D, 0xDAD1, 0x3949, 0xCA0D, 0x528F, 0xD28F, 0x2D25, 0x3949, 0xBD8A, 0x45EB, 0x3949, 0xBD8A},
      [BODY_CHIP_ULTIMA] = {0xCA49, 0x192C, 0x1C4E, 0xA053, 0xA8D6, 0xB99B, 0xA053, 0xA8D6, 0xB159, 0x399B, 0x1C4E, 0xA053, 0xA876, 0xAC9A, 0xA053, 0xA876},
      [BODY_CHIP_OMEGA] = {0xCA49, 0xB128, 0xB4A0, 0x3949, 0xCA0D, 0xDAD1, 0x3949, 0xCA0D, 0x528F, 0xD28F, 0x2D25, 0x3949, 0xBD8A, 0x45EB, 0x3949, 0xBD8A},
  };  // 0x0835E194

  if (c == BODY_CHIP_OMEGA) {
    CpuFastCopy(sZeroPalettes[c], &gPaletteManager.buf[256 + 64], 32);
    CpuFastCopy(sZeroShadowPalettes[c], &gPaletteManager.buf[256 + 128], 32);
    return;
  }

  CpuFastCopy(sZeroPalettes[c], &gPaletteManager.buf[256 + 0], 32);
  CpuFastCopy(sZeroShadowPalettes[c], &gPaletteManager.buf[256 + 192], 32);
  return;
}

/**
 * @brief シャドウダッシュ中のパレットを OBJ パレットの 0 番に読み込む
 * @param c BodyChip
 */
void Player_LoadShadowDashPalette(Player* _, u32 c) {
  static const rgb555 sZeroShadowDashPalette[9][16] = {
      [BODY_CHIP_NONE] = {0xCA49, 0x180C, 0x20B0, 0x2958, 0xBA3F, 0xF39F, 0xA8B8, 0x3E1F, 0x52BF, 0xDF7F, 0x9850, 0x80F8, 0x297C, 0xAA3E, 0x1C92, 0x2117},
      [BODY_CHIP_LIGHT] = {0xCA49, 0xA167, 0x0DE7, 0x964B, 0x2332, 0x47B7, 0x8D87, 0x928B, 0x0F0E, 0x3F96, 0x8D87, 0x920B, 0x12CE, 0x1371, 0x920B, 0x12AE},
      [BODY_CHIP_ABSORBER] = {0xCA49, 0x2128, 0x2D46, 0xC62C, 0x56F1, 0xF3D8, 0xB1C9, 0x422C, 0x4AAE, 0x63DE, 0xB189, 0x39EB, 0xCE8E, 0x5F51, 0xC62C, 0xD690},
      [BODY_CHIP_THUNDER] = {0xCA49, 0x04ED, 0x814E, 0x8614, 0xA31F, 0x6FFE, 0x0170, 0x8614, 0xA31F, 0x5FBF, 0x998E, 0x9A13, 0x9E99, 0xA31F, 0x9573, 0x0DD7},
      [BODY_CHIP_FLAME] = {0xCA49, 0x1D2E, 0x1532, 0x161A, 0x92BF, 0xC35F, 0x1534, 0x11DA, 0x0E7F, 0x57BF, 0x1534, 0x11B9, 0x963C, 0x9ABF, 0x8DDB, 0x0A9F},
      [BODY_CHIP_ICE] = {0xCA49, 0x2128, 0xBCAB, 0xD56B, 0xF267, 0xFFB8, 0xD56B, 0x6E47, 0xF267, 0xEF7C, 0xBCAB, 0xD56B, 0xE609, 0x76A7, 0xD56B, 0x61E9},
      [BODY_CHIP_PROTO] = {0xCA49, 0xB128, 0xB4A0, 0x4166, 0x5A4D, 0xF397, 0x3949, 0xCA0D, 0x528F, 0xE79C, 0x2D25, 0x3589, 0x49EA, 0xD66B, 0x3949, 0xBD8A},
      [BODY_CHIP_ULTIMA] = {0xCA49, 0x192C, 0x1C4E, 0x2CB2, 0xB916, 0xDEBF, 0xA095, 0x2D5C, 0x45FF, 0xE75F, 0x1C4E, 0xA053, 0xAC9B, 0xB8DF, 0xA053, 0xA876},
      [BODY_CHIP_OMEGA] = {0xCA49, 0xB128, 0xB4A0, 0x4166, 0x5A4D, 0xF397, 0x3949, 0xCA0D, 0x528F, 0xE79C, 0x2D25, 0x3589, 0x49EA, 0xD66B, 0x3949, 0xBD8A},
  };  // 0x0835E2B4
  CpuFastCopy(sZeroShadowDashPalette[c], &gPaletteManager.buf[256 + 0], 32);
}

/**
 * @brief サブタンクを使ったときの回復を 1 だけ進める
 * @param z プレイヤー
 * @return まだ回復を続けるなら TRUE, 最大 HP に達した (または元から最大だった) なら FALSE
 */
bool8 Player_UseSubtank(Player* z) {
  s16* hp = &(z->body).hp;
  if (*hp >= (u8)Player_GetMaxHP(z)) {
    return FALSE;
  }

  *hp = *hp + 1;
  PlaySound(SE_HP_RECOVER);
  if (*hp == (u8)Player_GetMaxHP(z)) {
    return FALSE;
  }
  return TRUE;
}

/**
 * @brief マルティナの効果で最大 HP が 2 倍になっているか
 * @param z プレイヤー
 * @return 使用済み, サイバー空間にいる, サテライトに装備している, のどれかなら TRUE
 */
bool8 Player_IsMaxHPDoubled(Player* z) {
  const u8* satelites;
  if (gElfFlags[ELF_MARTINA] & ELF_FLAG_UNLOCKED) {
    if (gElfFlags[ELF_MARTINA] & ELF_FLAG_USED) return TRUE;

    satelites = ZERO_B4(z)->status.satelites;
    if (ZERO_B4(z)->inCyberSpace) return TRUE;
    if ((satelites[0] == ELF_MARTINA) || (satelites[1] == ELF_MARTINA)) return TRUE;
  }
  return FALSE;
}

/**
 * @brief 最大 HP を返す
 * @param z プレイヤー
 * @return 16 にナースのエルフ 1 体ごとに 4 を足し, マルティナが有効なら 2 倍にした値
 */
u8 Player_GetMaxHP(Player* z) {
  u8 i;
  u8 hp = 16;

  // 最大HPを 4 目盛りずつ増やすエルフ (ELF_MILVY から ELF_RILPHY)
  for (i = 0; i < 4; i++) {
    if (IsCyberElfUsed(z, ELF_MILVY + i)) {
      hp += 4;
    }
  }

  if (Player_IsMaxHPDoubled(z)) {
    hp <<= 1;
  }
  return hp;
}

/**
 * @brief マルティナで 2 倍にする前の最大 HP を返す
 * @param z プレイヤー
 * @return 最大 HP (マルティナが有効なら半分にした値)
 */
u8 Player_GetBaseMaxHP(Player* z) {
  u8 maxHP;
  bool8 martina = Player_IsMaxHPDoubled(z);
  if (!martina) {
    maxHP = Player_GetMaxHP(z);
  } else {
    maxHP = Player_GetMaxHP(z);
    maxHP /= 2;
  }
  return maxHP;
}

/**
 * @brief E クリスタルを増やす
 * @param z プレイヤー
 * @param amount 増やす量
 * @return 増やした結果が 10000 未満なら TRUE, 元から 10000 以上か 9999 で止めたなら FALSE
 */
bool8 Player_AddECrystal(Player* z, u16 amount) {
  PlayerAsset* a = (PlayerAsset*)&(ZERO_B4(z)->status);
  if (a->EC < 10000) {
    a->EC += amount;
    PlaySound(SE_GAIN_ECRYSTAL);
    if (a->EC < 10000) {
      return TRUE;
    }
    a->EC = 9999;
  }
  return FALSE;
}

/**
 * @brief 満タンでない最初のサブタンクを 1 だけ回復する
 * @param z プレイヤー
 * @return 回復してまだ満タンでなければ TRUE, 満タンになった (またはどれも満タン) なら FALSE
 */
bool8 Player_FillSubtank(Player* z) {
  u8* tanks;
  u8* tank;
  u8 hp;

  u32 i;
  for (i = 0; i < 4; i++) {
    tanks = (ZERO_B4(z)->status).subtankHP;
    tank = &tanks[i];
    hp = *tank;
    if (hp < 32) {
      *tank = hp + 1;
      if (*tank == 32) {
        PlaySound(SE_SUBTANK_FILLED);
        return FALSE;
      }
      PlaySound(SE_SUBTANK_RECOVER);
      return TRUE;
    }
  }

  return FALSE;
}

/**
 * @brief くっついた雪玉などの分だけ, プレイヤーの slowdown (動きを遅くする量) を足す
 * @param z プレイヤー
 * @param val 足す量
 * @return 足した後の slowdown (255 で止める)
 */
u8 Player_AddSlowdown(Player* z, u8 val) {
  if (0xff < ZERO_B4(z)->slowdown + val) {
    ZERO_B4(z)->slowdown = 0xff;
  } else {
    ZERO_B4(z)->slowdown = ZERO_B4(z)->slowdown + val;
  }
  return ZERO_B4(z)->slowdown;
}

/**
 * @brief 外れた雪玉などの分だけ, プレイヤーの slowdown (動きを遅くする量) を引く
 * @param z プレイヤー
 * @param val 引く量
 * @return 引いた後の slowdown (0 で止める)
 */
u8 Player_RemoveSlowdown(Player* z, u8 val) {
  if (ZERO_B4(z)->slowdown - val < 0) {
    ZERO_B4(z)->slowdown = 0;
  } else {
    ZERO_B4(z)->slowdown = ZERO_B4(z)->slowdown - val;
  }
  return ZERO_B4(z)->slowdown;
}

/**
 * @brief このフレームに新しく押された十字キーと A, B の数を数える (連打の判定に使う)
 * @param z プレイヤー
 * @return 押されたボタンの数
 */
u8 Player_CountButtonMashing(Player* z) {
  u8 result = 0;
  if ((ZERO_B4(z)->input).pressed & DPAD_UP) result++;
  if ((ZERO_B4(z)->input).pressed & DPAD_DOWN) result++;
  if ((ZERO_B4(z)->input).pressed & DPAD_LEFT) result++;
  if ((ZERO_B4(z)->input).pressed & DPAD_RIGHT) result++;
  if ((ZERO_B4(z)->input).pressed & B_BUTTON) result++;
  if ((ZERO_B4(z)->input).pressed & A_BUTTON) result++;
  return result;
}

/**
 * @brief プレイヤーの入力とチャージを消す
 * @param z プレイヤー
 */
void Player_ResetInput(Player* z) {
  ((ZERO_B4(z)->input).pad) = 0;
  ZERO_B4(z)->status.charge[0] = 0;
  ZERO_B4(z)->status.charge[1] = 0;
}

/**
 * @brief サテライトエルフの動きを初期状態 (elfMotion = 2) に戻す
 * @param z プレイヤー
 */
void Player_ResetSatelliteElfPosition(Player* z) { ZERO_B4(z)->elfMotion = 2; }

/**
 * @brief 今の状態の基本のモーションを返す
 * @param z プレイヤー
 * @return 死亡中なら CM001_ZERO_DYING, それ以外は CM000_ZERO_NEUTRAL
 */
MotionID Player_GetDefaultMotion(Player* z) {
  if (ZERO_B4(z)->status.dying != 0) {
    return MOTION(CM001_ZERO_DYING, 0);
  }
  return MOTION(CM000_ZERO_NEUTRAL, 0);
}

extern const PlayerRoutine gZeroRoutine;
extern const PlayerRoutine gFefnirMiniRoutine;
extern const PlayerRoutine gPhantomMiniRoutine;
extern const PlayerRoutine gHarpuiaMiniRoutine;
extern const PlayerRoutine gCopyXMiniRoutine;
extern const PlayerRoutine gLeviathanMiniRoutine;
extern const PlayerRoutine gZeroMiniRoutine;

const PlayerRoutine* const gPlayerFnTable[PLAYER_ENTITY_COUNT] = {
    [PLAYER_ZERO] = &gZeroRoutine,
    [PLAYER_MINIGAME_FEFNIR] = &gFefnirMiniRoutine,
    [PLAYER_MINIGAME_PHANTOM] = &gPhantomMiniRoutine,
    [PLAYER_MINIGAME_HARPUIA] = &gHarpuiaMiniRoutine,
    [PLAYER_MINIGAME_COPY_X] = &gCopyXMiniRoutine,
    [PLAYER_MINIGAME_LEVIATHAN] = &gLeviathanMiniRoutine,
    [PLAYER_MINIGAME_ZERO] = &gZeroMiniRoutine,
};  // 0x0835E3D4
