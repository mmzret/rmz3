#include "sound.h"

#include "gba/m4a.h"
#include "global.h"

static SoundID SoundID1;  // 0x02000020
static SoundID SoundID2;  // 0x02000022

u32 gSongCount;  // 0x020021A4

extern char gNumSongs[];  // 絶対リンカシンボル (= 336); ランタイム値としてロードさせるために使う

void InitSound(void) {
  m4aSoundInit();
  gSongCount = (u16)gNumSongs;  // SONG_COUNT を即値ストアに定数畳み込みさせず、リテラルプールからロードしてキャストさせるため、絶対リンカシンボル gNumSongs (= 336) を経由する
  SoundID1 = MUS_DUMMY;
  SoundID2 = MUS_DUMMY;
}

void StopAllMusics(void) {
  m4aMPlayAllStop();
  SoundID1 = MUS_DUMMY;
  SoundID2 = MUS_DUMMY;
}

void SoundHBlank(void) {
  if (SoundID1 != 0) {
    SoundID1--;
  } else {
    if (SoundID2 != 0) {
      m4aSongNumStart(SoundID2);
      SoundID2 = 0, SoundID1 = 8;
    }
  }
  m4aSoundMain();
}

void SoundVBlank(void) { m4aSoundVSync(); }

// メニュー画面を開いた時など、BGMの音量を落とす
void TurnDownBGM(void) {
  s32 i;
  for (i = 0; i < NUM_MUSIC_PLAYERS; i++) {
    m4aMPlayVolumeControl(gMPlayTable[i].info, 0xFFFF, 0x60);
  }
}

// メニュー画面から戻った時に、BGMを通常音量に戻す
void TurnUpBGM(void) {
  s32 i;
  for (i = 0; i < NUM_MUSIC_PLAYERS; i++) {
    m4aMPlayVolumeControl(gMPlayTable[i].info, 0xFFFF, 0x100);
  }
}

void PlayBGM(SoundID n) { m4aSongNumStart(n); }

void FadeOutBGM(SoundID n) {
  bool32 playing = _isSoundPlaying(n);
  if (playing) {
    m4aMPlayFadeOut(gMPlayTable[gSongTable[n].ms].info, 6);
  }
}

bool32 _isSoundPlaying(SoundID n) {
  const struct MusicPlayerInfo* p = gMPlayTable[gSongTable[n].ms].info;
  if (p->songHeader == gSongTable[n].header) {
    s32 status32 = p->status;
    u16 status16 = (u16)p->status;
    if ((status16 != 0) && (status32 >= 0)) {
      return TRUE;
    }
  }
  return FALSE;
}

s16 PlaySound(SoundID id) {
  if (gSongTable[id].ms == gSongTable[SE_ENEMY_DAMAGE].ms) {
    if ((SoundID2 == MUS_DUMMY) || (SoundID2 == SE_ENEMY_DAMAGE)) {
      SoundID2 = id;
    }
    return id;
  }

  if (id == MUS_DUMMY) {
    DEBUG_PRINT("PlaySound: MUS_DUMMY");
    return MUS_DUMMY;
  }
  m4aSongNumStart(id);
  return id;
}

void StopSound(s16 n) {
  if ((n >= 0) && _isSoundPlaying(n)) {
    m4aSongNumStop(n);
  }
}

// n の音が鳴っていれば, frames フレームほどかけてフェードアウトさせる (m4a の速さは 16 フレーム単位)
void FadeOutSound(SoundIDs16 n, u16 frames) {
  struct MusicPlayerInfo* p = gMPlayTable[gSongTable[n].ms].info;
  if (p->songHeader == gSongTable[n].header) {
    m4aMPlayFadeOut(p, frames / 16);
  }
}

// まだ音が終わっていないか
bool32 isSoundPlaying(SoundID n) {
  if (_isSoundPlaying(n) == 0) {
    return FALSE;
  } else {
    return TRUE;
  }
}

// ベルトコンベアや時間系エルフのカチコチ音などBGMとは違うがずっと流れている環境音の音量を設定する
void SetStageNoiseVolume(SoundID n) {
  bool32 b = _isSoundPlaying(n);
  if (b != 0) {
    m4aMPlayVolumeControl(gMPlayTable[gSongTable[n].ms].info, 0xFFFF, 0x100);
  }
}
