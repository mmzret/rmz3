#ifndef __INCLUDE_CYBERELF_COLLECTION_H__
#define __INCLUDE_CYBERELF_COLLECTION_H__

// サイバーエルフを集めた状態と育成, 定義は src/cyberelf.c (エルフの Entity は cyberelf.h)

#include "constants/cyberelf.h"
#include "gba/gba.h"
#include "types.h"

// GameSaveData.elf のエルフ 1 体分 (1 バイト, gElfFlags から読み書きする) のビット
#define ELF_FLAG_UNLOCKED (1 << 0)
#define ELF_FLAG_USED (1 << 1)
#define ELF_FLAG_UPGRADED (1 << 2)  // 改造済み (ELF_UPGRADE_POWER のエルフは効果が強化されている)
#define ELF_FLAG_GROWUP1 (1 << 3)
#define ELF_FLAG_GROWUP2 (1 << 4)

extern u8* gElfFlags;  // 多分常に GameState.save.elf

// ElfBreedInfo.attr.bits.upgradeKind, E クリスタルを使った改造の種類
#define ELF_UPGRADE_NONE 0    // 改造できない
#define ELF_UPGRADE_SWITCH 1  // フュージョンとサテライトを切り替えられる
#define ELF_UPGRADE_POWER 2   // 効果を強化できる (モットの残機 3 → 5 など)

typedef struct ElfBreedInfo {
  union PACKED {
    u8 raw;
    // 土台の型は u8, u32 にすると ElfListIcon_UpdateStatus が一致しない (改造の種類を 2 回取り出すところ)
    struct PACKED {
      u8 growthSteps : 3;   // bit0..2, 成長できる回数 (成長に必要な E クリスタルの段階の数)
      u8 upgradeKind : 3;   // bit3..5, E クリスタルを使った改造の種類 (ELF_UPGRADE_*)
      u8 sateliteOnly : 1;  // bit6, サテライト専用
      u8 switchable : 1;    // bit7, フュージョンとサテライトを切り替えられる (改造の種類が ELF_UPGRADE_SWITCH のエルフと同じ)
    } bits;
  } attr;      // 0x00
  u8 kind;     // 0x01, 使ったときに出すエルフの Entity ID (CYBERELF_*), sElfCreateFuncs の添字
  u8 variant;  // 0x02, その Entity の中での効果の違い, 生成関数の variant に渡す
  u8 costRow;  // 0x03, gElfEcCosts の行
} ElfBreedInfo;
static_assert(sizeof(ElfBreedInfo) == 4);
extern const ElfBreedInfo gElfBreedInfo[CYBERELF_LENGTH];

// エルフの成長と改造に要る E クリスタルの量, ElfBreedInfo.costRow ごとに 3 つずつ並び, 改造, 1 段階目, 2 段階目の成長の順
extern const u16 gElfEcCosts[12][3];

// gElfFlags の1バイトをビットフィールドとして見たもの
typedef struct ElfFlagsBits {
  u32 unlocked : 1;  // ELF_FLAG_UNLOCKED
  u32 used : 1;      // ELF_FLAG_USED
  u32 upgraded : 1;  // ELF_FLAG_UPGRADED
  u32 growth : 2;    // ELF_FLAG_GROWUP1, ELF_FLAG_GROWUP2
} ElfFlagsBits;

bool8 CyberElf_AreAllUnlocked(Player* _);
bool8 CyberElf_AreAllGrown(Player* _);
u8 CyberElf_CalcPenalty(Player* z);
void CyberElf_ResetFlags(void* p);
void CyberElf_ResetFlagsHard(void* p);
void CyberElf_UnlockAllForUltimate(void* p);
bool8 CyberElf_IsPermanent(CyberElfID n);

#endif  // __INCLUDE_CYBERELF_COLLECTION_H__
