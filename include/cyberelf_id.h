#ifndef __INCLUDE_CYBERELF_ID_H__
#define __INCLUDE_CYBERELF_ID_H__

// CyberElf.id, gElfFnTable の添字
#define CYBERELF_MAX_HP 0   // 最大 HP を上げる, ElfBreedInfo.variant は MAX_HP_ELF_*
#define CYBERELF_RECOVER 1  // HP を回復する, ElfBreedInfo.variant は RECOVER_ELF_*
#define CYBERELF_NURSE_B 2
#define CYBERELF_NURSE_B_BARRIER 3  // CYBERELF_NURSE_B がゼロの周りに張る, エネルギー弾を吸って HP の回復量に変える当たり判定
#define CYBERELF_NURSE_E 4
#define CYBERELF_5 5
#define CYBERELF_STAGE_EFFECT 6  // ステージ (周回) 全体に効く効果をオンにする, ElfBreedInfo.variant は STAGE_EFFECT_*
#define CYBERELF_POWER_UP 7      // ゼロの体に入って強くする, ElfBreedInfo.variant は入る場所 (POWER_UP_ELF_*)
#define CYBERELF_FOLLOWER 8
#define CYBERELF_SEA_OTTER 9
#define CYBERELF_SHOOTER 10       // プレイヤーのそばを飛んで敵を撃つ, ElfBreedInfo.variant は撃つ弾の種類 (SHOOTER_SHOT_*)
#define CYBERELF_SHOOTER_SHOT 11  // CYBERELF_SHOOTER が撃つ弾
#define CYBERELF_BIRD 12

// CYBERELF_MAX_HP の ElfBreedInfo.variant
#define MAX_HP_ELF_PLUS4 0   // 最大 HP を 4 目盛り上げる
#define MAX_HP_ELF_DOUBLE 1  // 最大 HP を 2 倍にする

// CYBERELF_RECOVER の ElfBreedInfo.variant, 改造済みならこれに 1 を足した段階で回復する
#define RECOVER_ELF_PARTIAL 0  // HP を 8 目盛り回復する (改造済みなら 16 目盛り)
#define RECOVER_ELF_FULL 2     // HP を全回復する (改造済みなら空いているサブタンクも 1 つ満タンにする)

// CYBERELF_STAGE_EFFECT の ElfBreedInfo.variant
#define STAGE_EFFECT_ITEM_DOUBLE 0    // 取得アイテムの量を 2 倍にする (バイズ)
#define STAGE_EFFECT_ITEM_DROP 1      // 雑魚敵が必ずアイテムを落とす (ドルフィーナ)
#define STAGE_EFFECT_METTAUR 2        // 雑魚敵をメットールに変える
#define STAGE_EFFECT_ERASE_ENEMIES 3  // ステージの雑魚敵を消す
#define STAGE_EFFECT_TIME_STOP 4      // 雑魚敵の動きを止める
#define STAGE_EFFECT_BOSS_HALF_HP 5   // ボスの体力を半分にする
#define STAGE_EFFECT_RANK_A 6         // 使ったステージでランクを A にする

// CYBERELF_POWER_UP の ElfBreedInfo.variant, ゼロの体のどこに入るか
#define POWER_UP_ELF_BODY 0  // 胴
#define POWER_UP_ELF_FEET 1  // 足元
#define POWER_UP_ELF_HEAD 2  // 頭

// CYBERELF_SHOOTER_SHOT の種類 (Entity.work[0]), CYBERELF_SHOOTER の variant でもあり, 改造済みなら 1 つ上の種類を撃つ
#define SHOOTER_SHOT_STRAIGHT 0   // 横へ飛ぶ弾 (ビーティック, ビーニップ)
#define SHOOTER_SHOT_AIMED 1      // 敵を狙う弾 (改造したビーティック, ビーニップ)
#define SHOOTER_SHOT_BOMB 2       // 放物線を描く爆弾 (アーチム, アーチル)
#define SHOOTER_SHOT_EXPLOSION 3  // 爆弾の爆発

#endif  // __INCLUDE_CYBERELF_ID_H__
