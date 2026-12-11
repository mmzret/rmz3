#include "sram.h"

#include "global.h"
#include "system_data.h"

// SramState.step
enum {
  STEP_NONE = 0,   // 何もしない
  STEP_WRITE = 1,  // 書き込み
  STEP_READ = 2,   // 読み込み
};

SramState gSramState;  // 0x02001EE0

static SectorHeader gSaveHeader;  // 0x02000010, Sram_ReadStep がセクタのヘッダを読む先

static SectorHeader sDummySectorHeader = {magic : 0x20202020};  // 0x080FECAC
static u8 sINTI[] = "INTI";                                     // 0x080FECBC

void Sram_Reset(void) {
  gSramState.mode = 0;
  *((u16*)&gSramState.step) = 0;
}

void Sram_Update(void) {
  static void (*const sSramRoutine[3])(SramState*) = {
      [STEP_NONE] = nop_080033d4,
      [STEP_WRITE] = Sram_WriteStep,
      [STEP_READ] = Sram_ReadStep,
  };  // 0x08338CC0
  SramState* s = &gSramState;
  (sSramRoutine[s->step])(s);
}

/**
 * @param datasize セクタのデータ部分のサイズ
 * @return TRUE: ok, FALSE: broken or none
 * @note 0x08003228
 */
bool32 Sram_ValidateSector(u8 sector, s32 datasize) {
  u16 retry;
  SectorHeader h = sDummySectorHeader;

  if (sector >= SECTOR_NUM) return FALSE;

  for (retry = SRAM_RETRY_MAX; retry != 0; retry--) {
    ReadSram(SRAM_START + (SECTOR_SIZE * sector), (u8*)&h, sizeof(SectorHeader));
    if ((h.magic == *(u32*)sINTI) && (h.size == datasize) && (h.unk_c == 11) && (h.sector == sector)) {
      return TRUE;
    }
    ReadSram(SRAM_START + (SECTOR_SIZE * (6 + sector)), (u8*)&h, sizeof(SectorHeader));
    if ((h.magic == *(u32*)sINTI) && (h.size == datasize) && (h.unk_c == 11) && (h.sector == sector)) {
      return TRUE;
    }
  }

  return FALSE;
}

/**
 * @brief ゲームのセーブデータ削除時に使う
 * @param sector 0..4: ゲームのセーブスロット, 5: システムデータ
 * @return 0: ok, -1: error
 * @note 0x080032E4
 */
s32 Sram_DeleteSector(u8 sector) {
  bool32 ok1, ok2;
  vu32 dummy = 0;

  if (sector >= SECTOR_NUM) return -1;
  ok1 = WriteSramEx((const u8*)&dummy, SRAM_START + (SECTOR_SIZE * sector), 4);
  ok2 = WriteSramEx((const u8*)&dummy, SRAM_START + (SECTOR_SIZE * (sector + 6)), 4);
  return ok1 | ok2;
}

s32 Sram_StartWrite(u8 sector, void* data, u32 bytesize) {
  if (sector >= SECTOR_NUM) return -1;
  if (gSramState.mode != 0) return -1;
  if (bytesize > (SECTOR_SIZE + 16)) return -1;
  gSramState.sector = sector;
  gSramState.start = data;
  gSramState.length = bytesize;
  gSramState.writeResult = 0;
  gSramState.mode = 2;
  *((u16*)&gSramState.step) = STEP_WRITE;
  return 0;
}

s32 Sram_StartRead(u8 sector, void* data, u32 bytesize) {
  if (sector >= SECTOR_NUM) return -1;
  if (gSramState.mode != 0) return -1;
  if (!Sram_ValidateSector(sector, bytesize)) return -1;
  if (bytesize > (SECTOR_SIZE + 16)) return -1;
  gSramState.sector = sector;
  gSramState.start = data;
  gSramState.length = bytesize;
  gSramState.readResult = 0;
  gSramState.mode = 1;
  *((u16*)&gSramState.step) = STEP_READ;
  return 0;
}

void nop_080033d4(SramState* _) { return; }

// セーブデータを 1 フレームに少しずつ書く, ヘッダ, データの順に書き, 終わったらバックアップのセクタにも同じことをする
// 残差は 2 つ, 書き込み失敗で gSramState.writeResult に入れる値が原典では ldrh/orrs 0xFFFF/strh (0xFFFF は retryCount を減らした直後に作られる) なのに, |= -1 や |= 0xFFFF は定数の代入に畳まれる, もう 1 つはヘッダのループで数える変数と h.size に残す値のレジスタが逆
// 試済: |= -1, |= 0xFFFF, writeResult を vs16, retryCount を u16, h.size をループ後に s->length から読む形 (いずれも 0xFFFF は出ない), 未: OR する値が木の段階で定数にならない書き方
NON_MATCH void Sram_WriteStep(SramState* s) {
#ifdef NONMATCHING_C
  u32 size = SRAM_BATCH_SIZE;
  switch (s->busStatus) {
    case SRAM_BUS_START: {
      s->retryCount = SRAM_RETRY_MAX;
      s->useBackup = 0;
      s->busStatus = SRAM_BUS_HEADER;
      FALLTHROUGH;
    }
    case SRAM_BUS_HEADER: {
      SectorHeader h;
      u32 i;
      s->wramAddr = s->start;
      s->sramAddr = SRAM_START + (SECTOR_SIZE * (s->useBackup * SECTOR_NUM + s->sector));
      s->remaining = size = s->length;
      h.magic = *(u32*)sINTI;
      h.checksum = 0;
      for (i = size; i != 0; i--) {
        h.checksum += *s->wramAddr++;
      }
      h.size = size;
      h.unk_c = 11;
      h.unk_d = 6;
      h.sector = s->sector;
      h.unk_f = 1;
      if (WriteSramEx((u8*)&h, s->sramAddr, sizeof(SectorHeader))) {
        if (--s->retryCount == 0) {
          gSramState.writeResult |= 0xFFFF;
          s->busStatus = SRAM_BUS_END;
        }
      } else {
        s->wramAddr = s->start;
        s->sramAddr += sizeof(SectorHeader);
        s->busStatus = SRAM_BUS_DATA;
      }
      break;
    }
    case SRAM_BUS_DATA: {
      if (s->remaining <= size) {
        size = s->remaining;
        s->busStatus = SRAM_BUS_END;
      }
      if (WriteSramEx(s->wramAddr, s->sramAddr, size)) {
        if (--s->retryCount != 0) {
          s->busStatus = SRAM_BUS_HEADER;
        } else {
          gSramState.writeResult |= 0xFFFF;
          s->busStatus = SRAM_BUS_END;
        }
      } else {
        s->wramAddr += SRAM_BATCH_SIZE;
        s->sramAddr += SRAM_BATCH_SIZE;
        s->remaining -= size;
      }
      break;
    }
    case SRAM_BUS_END: {
      if (s->useBackup == 0) {
        s->retryCount = SRAM_RETRY_MAX;
        s->useBackup = 1;
        s->busStatus = SRAM_BUS_HEADER;
      } else {
        if (gSramState.writeResult == 0) gSramState.writeResult = 1;
        s->mode = 0;
        *((u16*)&s->step) = 0;
      }
      break;
    }
  }
#else
  INCFUNC("asm/func/Sram_WriteStep.inc");
#endif
}

// セーブデータを 1 フレームに少しずつ読む, ヘッダの印を確かめてからデータを読み, チェックサムが合わなければ再試行し, だめならバックアップのセクタを読む
// 残差は Sram_WriteStep と同じ, 読み込み失敗で gSramState.readResult に入れる値が原典では ldrh/orrs 0xFFFF/strh (0xFFFF は retryCount を減らした直後に作られる) なのに, |= 0xFFFF は定数の代入に畳まれる, ほかはチェックサムのループで数える変数とヘッダのアドレスのレジスタが逆なだけ
// 試済: |= 0xFFFF, readResult を s32 : 16, ループ変数を関数の先頭で宣言, agbcc 単体で |= の値を 0xFFFF / (u16)~0 / ~0U>>16 / 0x10000-1 / ~x / 局所変数 / retryCount から作る形 (いずれも比較の前に 0xFFFF を作らない), 未: OR する値が木の段階で定数にならず比較の前に作られる書き方
NON_MATCH void Sram_ReadStep(SramState* s) {
#ifdef NONMATCHING_C
  switch (s->busStatus) {
    case SRAM_BUS_START: {
      s->retryCount = SRAM_RETRY_MAX;
      s->useBackup = 0;
      s->busStatus = SRAM_BUS_HEADER;
      FALLTHROUGH;
    }
    case SRAM_BUS_HEADER: {
      s->wramAddr = s->start;
      s->remaining = s->length;
      s->sramAddr = SRAM_START + (SECTOR_SIZE * (s->useBackup * SECTOR_NUM + s->sector));
      ReadSram(s->sramAddr, (u8*)&gSaveHeader, sizeof(SectorHeader));
      if (gSaveHeader.magic == *(u32*)sINTI) {
        s->sramAddr += sizeof(SectorHeader);
        s->busStatus = SRAM_BUS_DATA;
      } else if (--s->retryCount == 0) {
        gSramState.readResult |= 0xFFFF;
        s->busStatus = SRAM_BUS_END;
      }
      break;
    }
    case SRAM_BUS_DATA: {
      u32 size = SRAM_BATCH_SIZE;
      if (s->remaining <= size) {
        size = s->remaining;
        s->busStatus = SRAM_BUS_END;
      }
      ReadSram(s->sramAddr, s->wramAddr, size);
      s->wramAddr += SRAM_BATCH_SIZE;
      s->sramAddr += SRAM_BATCH_SIZE;
      s->remaining -= size;
      break;
    }
    case SRAM_BUS_END: {
      if (gSramState.readResult == 0) {
        u32 i;
        s->wramAddr = s->start;
        for (i = s->length; i != 0; i--) {
          gSaveHeader.checksum -= *s->wramAddr++;
        }
        if (gSaveHeader.checksum != 0) {
          if (--s->retryCount != 0) {
            s->busStatus = SRAM_BUS_HEADER;
            break;
          }
          gSramState.readResult |= 0xFFFF;
        }
      }
      if (gSramState.readResult != 0 && s->useBackup == 0) {
        gSramState.readResult = 0;
        s->retryCount = SRAM_RETRY_MAX;
        s->useBackup = 1;
        s->busStatus = SRAM_BUS_HEADER;
        break;
      }
      if (gSramState.readResult == 0) gSramState.readResult = 1;
      s->mode = 0;
      *((u16*)&s->step) = 0;
      break;
    }
  }
#else
  INCFUNC("asm/func/Sram_ReadStep.inc");
#endif
}
