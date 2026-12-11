#ifndef GUARD_GBA_M4A_INTERNAL_H
#define GUARD_GBA_M4A_INTERNAL_H

#include "gba/gba.h"

// ASCII encoding of 'Smsh' in reverse
// This is presumably short for SMASH, the developer of MKS4AGB.
#define ID_NUMBER 0x68736D53

#define C_V 0x40  // center value for PAN, BEND, and TUNE

#define SOUND_MODE_REVERB_VAL 0x0000007F
#define SOUND_MODE_REVERB_SET 0x00000080
#define SOUND_MODE_MAXCHN 0x00000F00
#define SOUND_MODE_MAXCHN_SHIFT 8
#define SOUND_MODE_MASVOL 0x0000F000
#define SOUND_MODE_MASVOL_SHIFT 12
#define SOUND_MODE_FREQ_05734 0x00010000
#define SOUND_MODE_FREQ_07884 0x00020000
#define SOUND_MODE_FREQ_10512 0x00030000
#define SOUND_MODE_FREQ_13379 0x00040000
#define SOUND_MODE_FREQ_15768 0x00050000
#define SOUND_MODE_FREQ_18157 0x00060000
#define SOUND_MODE_FREQ_21024 0x00070000
#define SOUND_MODE_FREQ_26758 0x00080000
#define SOUND_MODE_FREQ_31536 0x00090000
#define SOUND_MODE_FREQ_36314 0x000A0000
#define SOUND_MODE_FREQ_40137 0x000B0000
#define SOUND_MODE_FREQ_42048 0x000C0000
#define SOUND_MODE_FREQ 0x000F0000
#define SOUND_MODE_FREQ_SHIFT 16
#define SOUND_MODE_DA_BIT_9 0x00800000
#define SOUND_MODE_DA_BIT_8 0x00900000
#define SOUND_MODE_DA_BIT_7 0x00A00000
#define SOUND_MODE_DA_BIT_6 0x00B00000
#define SOUND_MODE_DA_BIT 0x00B00000
#define SOUND_MODE_DA_BIT_SHIFT 20

// 波形データの構造
typedef struct WaveData {
  u16 type;       // 0x00, タイプ
  u16 status;     // 0x02, ステータス
  u32 freq;       // 0x04, 周波数計算値
  u32 loopStart;  // 0x08, ループ開始位置
  u32 size;       // 0x0C, サンプリング数
  s8 data[1];     // 0x10, サンプリングデータ配列(可変長)
} WaveData;

#define TONEDATA_TYPE_CGB 0x07
#define TONEDATA_TYPE_FIX 0x08
#define TONEDATA_TYPE_SPL 0x40  // key split
#define TONEDATA_TYPE_RHY 0x80  // rhythm

#define TONEDATA_P_S_PAN 0xc0
#define TONEDATA_P_S_PAM TONEDATA_P_S_PAN

// 音色データの構造
typedef struct ToneData {
  u8 type;        // 0x0, タイプ
  u8 key;         // 0x1, オリジナルキー
  u8 length;      // 0x2, 音の長さ（互換サウンド)
  u8 pan_sweep;   // 0x3, パンポット or スイープ（互換サウンド１）
  WaveData* wav;  // 0x4, 波形データのアドレス
  u8 attack;      // 0x8, アタック
  u8 decay;       // 0x9, ディケイ
  u8 sustain;     // 0xA, サスティン
  u8 release;     // 0xB, リリース
} ToneData;       // 12 bytes
static_assert(sizeof(ToneData) == 12);

#define SOUND_CHANNEL_SF_START 0x80
#define SOUND_CHANNEL_SF_STOP 0x40
#define SOUND_CHANNEL_SF_LOOP 0x10
#define SOUND_CHANNEL_SF_IEC 0x04
#define SOUND_CHANNEL_SF_ENV 0x03
#define SOUND_CHANNEL_SF_ENV_ATTACK 0x03
#define SOUND_CHANNEL_SF_ENV_DECAY 0x02
#define SOUND_CHANNEL_SF_ENV_SUSTAIN 0x01
#define SOUND_CHANNEL_SF_ENV_RELEASE 0x00
#define SOUND_CHANNEL_SF_ON (SOUND_CHANNEL_SF_START | SOUND_CHANNEL_SF_STOP | SOUND_CHANNEL_SF_IEC | SOUND_CHANNEL_SF_ENV)

#define CGB_CHANNEL_MO_PIT 0x02
#define CGB_CHANNEL_MO_VOL 0x01

#define CGB_NRx2_ENV_DIR_DEC 0x00
#define CGB_NRx2_ENV_DIR_INC 0x08

typedef struct CgbChannel {
  u8 statusFlags;
  u8 type;
  u8 rightVolume;
  u8 leftVolume;
  u8 attack;
  u8 decay;
  u8 sustain;
  u8 release;
  u8 key;
  u8 envelopeVolume;
  u8 envelopeGoal;
  u8 envelopeCounter;
  u8 pseudoEchoVolume;
  u8 pseudoEchoLength;
  u8 dummy1;
  u8 dummy2;
  u8 gateTime;
  u8 midiKey;
  u8 velocity;
  u8 priority;
  u8 rhythmPan;
  u8 dummy3[3];
  u8 dummy5;
  u8 sustainGoal;
  u8 n4;  // NR[1-4]4 register (initial, length bit)
  u8 pan;
  u8 panMask;
  u8 modify;
  u8 length;
  u8 sweep;
  u32 frequency;
  u32* wavePointer;     // instructs CgbMain to load targeted wave
  u32* currentPointer;  // stores the currently loaded wave
  struct MusicPlayerTrack* track;
  void* prevChannelPointer;
  void* nextChannelPointer;
  u8 dummy4[8];
} CgbChannel;
static_assert(sizeof(CgbChannel) == 64);

struct MusicPlayerTrack;

typedef struct SoundChannel {
  u8 statusFlags;
  u8 type;
  u8 rightVolume;
  u8 leftVolume;
  u8 attack;
  u8 decay;
  u8 sustain;
  u8 release;
  u8 key;  // midi key as it was translated into final pitch
  u8 envelopeVolume;
  u8 envelopeVolumeRight;
  u8 envelopeVolumeLeft;
  u8 pseudoEchoVolume;
  u8 pseudoEchoLength;
  u8 dummy1;
  u8 dummy2;
  u8 gateTime;
  u8 midiKey;  // midi key as it was used in the track data
  u8 velocity;
  u8 priority;
  u8 rhythmPan;
  u8 dummy3[3];
  u32 count;
  u32 fw;
  u32 frequency;
  struct WaveData* wav;
  s8* currentPointer;
  struct MusicPlayerTrack* track;
  void* prevChannelPointer;
  void* nextChannelPointer;
  u32 dummy4;
  u16 xpi;
  u16 xpc;
} SoundChannel;
static_assert(sizeof(SoundChannel) == 64);

#define MAX_DIRECTSOUND_CHANNELS 12

#define PCM_DMA_BUF_SIZE 792  // size of Direct Sound buffer

struct MusicPlayerInfo;

#if __STDC_VERSION__ < 202311L
typedef void (*MPlayFunc)();
#else
typedef void (*MPlayFunc)(...);
#endif
typedef void (*PlyNoteFunc)(u32, struct MusicPlayerInfo*, struct MusicPlayerTrack*);
typedef void (*CgbSoundFunc)(void);
typedef void (*CgbOscOffFunc)(u8);
typedef u32 (*MidiKeyToCgbFreqFunc)(u8, u8, u8);
typedef void (*ExtVolPitFunc)(void);
typedef void (*MPlayMainFunc)(struct MusicPlayerInfo*);

typedef struct SoundInfo {
  // This field is normally equal to ID_NUMBER but it is set to other
  // values during sensitive operations for locking purposes.
  // This field should be volatile but isn't. This could potentially cause
  // race conditions.
  u32 ident;

  vu8 pcmDmaCounter;

  // Direct Sound
  u8 reverb;
  u8 maxChans;
  u8 masterVolume;
  u8 freq;

  u8 mode;
  u8 c15;           // periodically counts from 14 down to 0 (15 states)
  u8 pcmDmaPeriod;  // number of V-blanks per PCM DMA
  u8 maxLines;
  u8 gap[3];
  s32 pcmSamplesPerVBlank;
  s32 pcmFreq;
  s32 divFreq;
  struct CgbChannel* cgbChans;
  MPlayMainFunc MPlayMainHead;
  struct MusicPlayerInfo* musicPlayerHead;
  CgbSoundFunc CgbSound;
  CgbOscOffFunc CgbOscOff;
  MidiKeyToCgbFreqFunc MidiKeyToCgbFreq;
  MPlayFunc* MPlayJumpTable;
  PlyNoteFunc plynote;
  ExtVolPitFunc ExtVolPit;
  u8 gap2[16];
  SoundChannel chans[MAX_DIRECTSOUND_CHANNELS];
  s8 ALIGNED(4) pcmBuffer[PCM_DMA_BUF_SIZE * 2];
} SoundInfo;

typedef struct SongHeader {
  u8 trackCount;   // 0x00
  u8 blockCount;   // 0x01
  u8 priority;     // 0x02
  u8 reverb;       // 0x03
  ToneData* tone;  // 0x04
  u8* part[1];     // 0x08
} SongHeader;

#define MPT_FLG_VOLSET 0x01
#define MPT_FLG_VOLCHG 0x03
#define MPT_FLG_PITSET 0x04
#define MPT_FLG_PITCHG 0x0C
#define MPT_FLG_START 0x40
#define MPT_FLG_EXIST 0x80

typedef struct MusicPlayerTrack {
  u8 flags;
  u8 wait;
  u8 patternLevel;
  u8 repN;
  u8 gateTime;
  u8 key;
  u8 velocity;
  u8 runningStatus;
  u8 keyM;
  u8 pitM;
  s8 keyShift;
  s8 keyShiftX;
  s8 tune;
  u8 pitX;
  s8 bend;
  u8 bendRange;
  u8 volMR;
  u8 volML;
  u8 vol;
  u8 volX;
  s8 pan;
  s8 panX;
  s8 modM;
  u8 mod;
  u8 modT;
  u8 lfoSpeed;
  u8 lfoSpeedC;
  u8 lfoDelay;
  u8 lfoDelayC;
  u8 priority;
  u8 pseudoEchoVolume;
  u8 pseudoEchoLength;
  SoundChannel* chan;
  ToneData tone;
  u8 gap[10];
  u16 unk_3A;
  u32 unk_3C;
  u8* cmdPtr;
  u8* patternStack[3];
} MusicPlayerTrack;
static_assert(sizeof(MusicPlayerTrack) == 80);

#define MUSICPLAYER_STATUS_TRACK 0x0000ffff
#define MUSICPLAYER_STATUS_PAUSE 0x80000000

#define MAX_MUSICPLAYER_TRACKS 16

#define TEMPORARY_FADE 0x0001
#define FADE_IN 0x0002
#define FADE_VOL_MAX 64
#define FADE_VOL_SHIFT 2

// a.k.a. MusicPlayerArea
typedef struct MusicPlayerInfo {
  SongHeader* songHeader;
  u32 status;
  u8 trackCount;
  u8 priority;
  u8 cmd;
  u8 unk_B;
  u32 clock;
  u8 gap[8];
  u8* memAccArea;
  u16 tempoD;
  u16 tempoU;
  u16 tempoI;
  u16 tempoC;
  u16 fadeOI;
  u16 fadeOC;
  u16 fadeOV;
  struct MusicPlayerTrack* tracks;
  ToneData* tone;
  u32 ident;
  MPlayMainFunc MPlayMainNext;
  struct MusicPlayerInfo* musicPlayerNext;
} MusicPlayerInfo;
static_assert(sizeof(MusicPlayerInfo) == 64);

typedef struct {
  struct MusicPlayerInfo* info;    // 0x0
  struct MusicPlayerTrack* track;  // 0x4
  u8 unk_8;                        // 0x8
  u16 unk_A;                       // 0xA
} MusicPlayer;
static_assert(sizeof(MusicPlayer) == 12);

typedef struct {
  SongHeader* header;  // 0x0
  u16 ms;              // 0x4
  u16 me;              // 0x6
} Song;
static_assert(sizeof(Song) == 8);

extern const MusicPlayer gMPlayTable[];
extern const Song gSongTable[];

extern u8 gMPlayMemAccArea[];

extern char SoundMainRAM[];

extern MPlayFunc gMPlayJumpTable[];

typedef void (*XcmdFunc)(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
extern const XcmdFunc gXcmdTable[];

extern struct CgbChannel gCgbChans[];

extern const u8 gScaleTable[];
extern const u32 gFreqTable[];
extern const u16 gPcmSamplesPerVBlankTable[];

extern const u8 gCgbScaleTable[];
extern const s16 gCgbFreqTable[];
extern const u8 gNoiseTable[];

extern char gNumMusicPlayers[];
extern char gMaxLines[];

#define NUM_MUSIC_PLAYERS ((u16)gNumMusicPlayers)
#define MAX_LINES ((u32)gMaxLines)

u32 umul3232H32(u32 multiplier, u32 multiplicand);
void SoundMain(void);
void SoundMainBTM(void);
void TrackStop(struct MusicPlayerInfo* mplayInfo, struct MusicPlayerTrack* track);
void MPlayMain(struct MusicPlayerInfo*);
void RealClearChain(void* x);

void MPlayContinue(struct MusicPlayerInfo* mplayInfo);
void MPlayStart(struct MusicPlayerInfo* mplayInfo, SongHeader* songHeader);
void m4aMPlayStop(struct MusicPlayerInfo* mplayInfo);
void FadeOutBody(struct MusicPlayerInfo* mplayInfo);
void TrkVolPitSet(struct MusicPlayerInfo* mplayInfo, struct MusicPlayerTrack* track);
void MPlayFadeOut(struct MusicPlayerInfo* mplayInfo, u16 speed);
void ClearChain(void* x);
void Clear64byte(void* addr);
void SoundInit(struct SoundInfo* soundInfo);
void MPlayExtender(struct CgbChannel* cgbChans);
void m4aSoundMode(u32 mode);
void MPlayOpen(struct MusicPlayerInfo* mplayInfo, struct MusicPlayerTrack* track, u8 a3);
void CgbSound(void);
void CgbOscOff(u8);
void CgbModVol(struct CgbChannel* chan);
u32 MidiKeyToCgbFreq(u8, u8, u8);
void DummyFunc(void);
void MPlayJumpTableCopy(MPlayFunc* mplayJumpTable);
void SampleFreqSet(u32 freq);
void m4aSoundVSyncOn(void);
void m4aSoundVSyncOff(void);

void m4aMPlayTempoControl(struct MusicPlayerInfo* mplayInfo, u16 tempo);
void m4aMPlayVolumeControl(struct MusicPlayerInfo* mplayInfo, u16 trackBits, u16 volume);
void m4aMPlayPitchControl(struct MusicPlayerInfo* mplayInfo, u16 trackBits, s16 pitch);
void m4aMPlayPanpotControl(struct MusicPlayerInfo* mplayInfo, u16 trackBits, s8 pan);
void ClearModM(struct MusicPlayerTrack* track);
void m4aMPlayModDepthSet(struct MusicPlayerInfo* mplayInfo, u16 trackBits, u8 modDepth);
void m4aMPlayLFOSpeedSet(struct MusicPlayerInfo* mplayInfo, u16 trackBits, u8 lfoSpeed);

// sound command handler functions
void ply_fine(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_goto(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_patt(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_pend(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_rept(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_memacc(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_prio(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_tempo(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_keysh(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_voice(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_vol(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_pan(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_bend(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_bendr(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_lfos(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_lfodl(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_mod(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_modt(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_tune(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_port(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xcmd(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_endtie(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_note(u32 note_cmd, struct MusicPlayerInfo*, struct MusicPlayerTrack*);

// extended sound command handler functions
void ply_xxx(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xwave(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xtype(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xatta(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xdeca(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xsust(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xrele(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xiecv(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xiecl(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xleng(struct MusicPlayerInfo*, struct MusicPlayerTrack*);
void ply_xswee(struct MusicPlayerInfo*, struct MusicPlayerTrack*);

#endif  // GUARD_GBA_M4A_INTERNAL_H