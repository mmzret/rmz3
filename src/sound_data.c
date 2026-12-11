#include "gba/m4a.h"
#include "global.h"

#define MUSIC_PLAYER_LENGTH 15

static MusicPlayerTrack sMPlayTracks[21];  // 0x02000640

extern MusicPlayerInfo gMPlayInfo_00;
extern MusicPlayerInfo gMPlayInfo_01;
extern MusicPlayerInfo gMPlayInfo_02;
extern MusicPlayerInfo gMPlayInfo_03;
extern MusicPlayerInfo gMPlayInfo_04;
extern MusicPlayerInfo gMPlayInfo_05;
extern MusicPlayerInfo gMPlayInfo_06;
extern MusicPlayerInfo gMPlayInfo_07;
extern MusicPlayerInfo gMPlayInfo_08;
extern MusicPlayerInfo gMPlayInfo_09;
extern MusicPlayerInfo gMPlayInfo_10;
extern MusicPlayerInfo gMPlayInfo_11;
extern MusicPlayerInfo gMPlayInfo_12;
extern MusicPlayerInfo gMPlayInfo_13;
extern MusicPlayerInfo gMPlayInfo_14;

extern const u8 DirectSoundWaveData_unk_08110294[];
extern const u8 DirectSoundWaveData_unk_08110c24[];
extern const u8 DirectSoundWaveData_unk_08110e88[];
extern const u8 DirectSoundWaveData_unk_08113154[];
extern const u8 DirectSoundWaveData_unk_08113840[];
extern const u8 DirectSoundWaveData_unk_08114c1c[];
extern const u8 DirectSoundWaveData_unk_08115430[];
extern const u8 DirectSoundWaveData_unk_08117e68[];
extern const u8 DirectSoundWaveData_unk_081182f4[];
extern const u8 DirectSoundWaveData_unk_08119ae8[];
extern const u8 DirectSoundWaveData_unk_0811a730[];
extern const u8 DirectSoundWaveData_unk_0811b9ac[];
extern const u8 DirectSoundWaveData_unk_08122690[];
extern const u8 DirectSoundWaveData_unk_081233b0[];
extern const u8 DirectSoundWaveData_unk_081239a8[];
extern const u8 DirectSoundWaveData_unk_0812548c[];
extern const u8 DirectSoundWaveData_unk_08126dc4[];
extern const u8 DirectSoundWaveData_unk_08128358[];
extern const u8 DirectSoundWaveData_unk_0812944c[];
extern const u8 DirectSoundWaveData_unk_0812a598[];
extern const u8 DirectSoundWaveData_unk_0812d018[];
extern const u8 DirectSoundWaveData_unk_0812e01c[];
extern const u8 DirectSoundWaveData_unk_0812fa98[];
extern const u8 DirectSoundWaveData_unk_081314ac[];
extern const u8 DirectSoundWaveData_unk_08132a30[];
extern const u8 DirectSoundWaveData_unk_08134538[];
extern const u8 DirectSoundWaveData_unk_08135460[];
extern const u8 DirectSoundWaveData_unk_08135df4[];
extern const u8 DirectSoundWaveData_unk_081371c4[];
extern const u8 DirectSoundWaveData_unk_08137d38[];
extern const u8 DirectSoundWaveData_unk_08139c10[];
extern const u8 DirectSoundWaveData_unk_0813a868[];
extern const u8 DirectSoundWaveData_unk_0813acb8[];
extern const u8 DirectSoundWaveData_unk_0813b20c[];
extern const u8 DirectSoundWaveData_unk_0813c44c[];
extern const u8 DirectSoundWaveData_unk_0813dabc[];
extern const u8 DirectSoundWaveData_unk_08141fa0[];
extern const u8 DirectSoundWaveData_unk_08143110[];
extern const u8 DirectSoundWaveData_unk_08143d90[];
extern const u8 DirectSoundWaveData_unk_0814508c[];
extern const u8 DirectSoundWaveData_unk_08145da4[];
extern const u8 DirectSoundWaveData_unk_08148eb8[];
extern const u8 DirectSoundWaveData_unk_0814c8a0[];
extern const u8 DirectSoundWaveData_unk_081501c8[];
extern const u8 DirectSoundWaveData_unk_0815a450[];
extern const u8 DirectSoundWaveData_unk_0815ace4[];
extern const u8 DirectSoundWaveData_unk_0815b6c4[];
extern const u8 DirectSoundWaveData_unk_0815d274[];
extern const u8 DirectSoundWaveData_unk_0815e2cc[];
extern const u8 DirectSoundWaveData_unk_0815f970[];
extern const u8 DirectSoundWaveData_unk_08160ea4[];
extern const u8 DirectSoundWaveData_unk_08161738[];
extern const u8 DirectSoundWaveData_unk_0816390c[];
extern const u8 DirectSoundWaveData_unk_08166950[];
extern const u8 DirectSoundWaveData_unk_081683d0[];
extern const u8 DirectSoundWaveData_unk_08169a80[];
extern const u8 DirectSoundWaveData_unk_0816a764[];
extern const u8 DirectSoundWaveData_unk_0816b794[];
extern const u8 DirectSoundWaveData_unk_0816e040[];
extern const u8 DirectSoundWaveData_unk_081702e8[];
extern const u8 DirectSoundWaveData_unk_081735f0[];
extern const u8 DirectSoundWaveData_unk_08174ca0[];
extern const u8 DirectSoundWaveData_unk_0817595c[];
extern const u8 DirectSoundWaveData_unk_08176c20[];
extern const u8 DirectSoundWaveData_unk_08178940[];
extern const u8 DirectSoundWaveData_unk_0817b640[];
extern const u8 DirectSoundWaveData_unk_0817c708[];
extern const u8 DirectSoundWaveData_unk_0817dae8[];
extern const u8 DirectSoundWaveData_unk_0817f1bc[];
extern const u8 DirectSoundWaveData_unk_0818343c[];
extern const u8 DirectSoundWaveData_unk_0818508c[];
extern const u8 DirectSoundWaveData_unk_08187bf0[];
extern const u8 DirectSoundWaveData_unk_08189378[];
extern const u8 DirectSoundWaveData_unk_0818ac48[];
extern const u8 DirectSoundWaveData_unk_0818e210[];
extern const u8 DirectSoundWaveData_unk_0818f1f4[];
extern const u8 DirectSoundWaveData_unk_08190f1c[];
extern const u8 DirectSoundWaveData_unk_081924bc[];
extern const u8 DirectSoundWaveData_unk_081969c0[];
extern const u8 DirectSoundWaveData_unk_08197938[];
extern const u8 DirectSoundWaveData_unk_08198864[];
extern const u8 DirectSoundWaveData_unk_0819a3c8[];
extern const u8 DirectSoundWaveData_unk_0819c514[];
extern const u8 DirectSoundWaveData_unk_0819d6d8[];
extern const u8 DirectSoundWaveData_unk_081a04c8[];
extern const u8 DirectSoundWaveData_unk_081a12e4[];
extern const u8 DirectSoundWaveData_unk_081a2ee4[];
extern const u8 DirectSoundWaveData_unk_081a4af0[];
extern const u8 DirectSoundWaveData_unk_081a71f8[];
extern const u8 DirectSoundWaveData_unk_081a91ac[];
extern const u8 DirectSoundWaveData_unk_081a9e24[];
extern const u8 DirectSoundWaveData_unk_081aafc4[];
extern const u8 DirectSoundWaveData_unk_081ac48c[];
extern const u8 DirectSoundWaveData_unk_081ade90[];
extern const u8 DirectSoundWaveData_unk_081b23c4[];
extern const u8 DirectSoundWaveData_unk_081b4a2c[];
extern const u8 DirectSoundWaveData_unk_081b57f0[];
extern const u8 DirectSoundWaveData_unk_081b66d8[];
extern const u8 DirectSoundWaveData_unk_081b9144[];
extern const u8 DirectSoundWaveData_unk_081bb7bc[];
extern const u8 DirectSoundWaveData_unk_081be04c[];
extern const u8 DirectSoundWaveData_unk_081c1a30[];
extern const u8 DirectSoundWaveData_unk_081c320c[];
extern const u8 DirectSoundWaveData_unk_081c3e54[];
extern const u8 DirectSoundWaveData_unk_081c7a64[];
extern const u8 DirectSoundWaveData_unk_081c97e0[];
extern const u8 DirectSoundWaveData_unk_081cbd58[];
extern const u8 DirectSoundWaveData_unk_081cdfa8[];
extern const u8 DirectSoundWaveData_unk_081d1640[];
extern const u8 DirectSoundWaveData_unk_081d550c[];
extern const u8 DirectSoundWaveData_unk_081d6540[];
extern const u8 DirectSoundWaveData_unk_081d6c70[];
extern const u8 DirectSoundWaveData_unk_081d9f1c[];
extern const u8 DirectSoundWaveData_unk_081de3ec[];
extern const u8 DirectSoundWaveData_unk_081e2060[];
extern const u8 DirectSoundWaveData_unk_081e3bf0[];
extern const u8 DirectSoundWaveData_unk_081e87e8[];
extern const u8 DirectSoundWaveData_unk_081ed10c[];
extern const u8 DirectSoundWaveData_unk_081f1bf0[];
extern const u8 DirectSoundWaveData_unk_081f3220[];
extern const u8 DirectSoundWaveData_unk_081f4cb8[];
extern const u8 DirectSoundWaveData_unk_081f675c[];
extern const u8 DirectSoundWaveData_unk_081fbaf0[];
extern const u8 DirectSoundWaveData_unk_081fcc90[];
extern const u8 DirectSoundWaveData_unk_08200260[];
extern const u8 DirectSoundWaveData_unk_0820195c[];
extern const u8 DirectSoundWaveData_unk_082066d8[];
extern const u8 DirectSoundWaveData_unk_0820b9dc[];
extern const u8 DirectSoundWaveData_unk_08212ca4[];
extern const u8 DirectSoundWaveData_unk_08216898[];
extern const u8 DirectSoundWaveData_unk_0821a5ac[];
extern const u8 DirectSoundWaveData_unk_08220d20[];
extern const u8 DirectSoundWaveData_unk_0822171c[];
extern const u8 DirectSoundWaveData_unk_08222680[];
extern const u8 DirectSoundWaveData_unk_08223c34[];
extern const u8 DirectSoundWaveData_unk_082245c4[];
extern const u8 DirectSoundWaveData_unk_0822a250[];
extern const u8 DirectSoundWaveData_unk_0822e24c[];
extern const u8 DirectSoundWaveData_unk_08231c60[];
extern const u8 DirectSoundWaveData_unk_0823856c[];
extern const u8 DirectSoundWaveData_unk_08238d74[];
extern const u8 DirectSoundWaveData_unk_0823c4d4[];
extern const u8 DirectSoundWaveData_unk_0823e9f8[];
extern const u8 DirectSoundWaveData_unk_082410fc[];
extern const u8 DirectSoundWaveData_unk_08245c38[];
extern const u8 DirectSoundWaveData_unk_0824c608[];
extern const u8 DirectSoundWaveData_unk_0824e3cc[];
extern const u8 DirectSoundWaveData_unk_08250490[];
extern const u8 DirectSoundWaveData_unk_0825403c[];
extern const u8 DirectSoundWaveData_unk_08255ac0[];
extern const u8 DirectSoundWaveData_unk_08257794[];
extern const u8 DirectSoundWaveData_unk_0825b8d8[];
extern const u8 DirectSoundWaveData_unk_0825dbbc[];
extern const u8 DirectSoundWaveData_unk_08261a54[];
extern const u8 DirectSoundWaveData_unk_08264088[];
extern const u8 DirectSoundWaveData_unk_0826602c[];
extern const u8 DirectSoundWaveData_unk_0826908c[];
extern const u8 DirectSoundWaveData_unk_082695cc[];
extern const u8 DirectSoundWaveData_unk_0826b4f8[];
extern const u8 DirectSoundWaveData_unk_0826e5ec[];
extern const u8 DirectSoundWaveData_unk_08271668[];
extern const u8 DirectSoundWaveData_unk_082732e4[];
extern const u8 DirectSoundWaveData_unk_08276988[];
extern const u8 DirectSoundWaveData_unk_08278b44[];
extern const u8 DirectSoundWaveData_unk_082795d8[];
extern const u8 DirectSoundWaveData_unk_0827aa18[];
extern const u8 DirectSoundWaveData_unk_0827bf30[];
extern const u8 DirectSoundWaveData_unk_0827dd14[];
extern const u8 DirectSoundWaveData_unk_0827f8ac[];
extern const u8 DirectSoundWaveData_unk_0828220c[];
extern const u8 DirectSoundWaveData_unk_08283898[];
extern const u8 DirectSoundWaveData_unk_08285014[];
extern const u8 DirectSoundWaveData_unk_08286ec8[];
extern const u8 DirectSoundWaveData_unk_082890b8[];
extern const u8 DirectSoundWaveData_unk_0828bc88[];
extern const u8 DirectSoundWaveData_unk_0828cde0[];
extern const u8 DirectSoundWaveData_unk_0828e6d8[];
extern const u8 DirectSoundWaveData_unk_08290124[];
extern const u8 DirectSoundWaveData_unk_08290cbc[];
extern const u8 DirectSoundWaveData_unk_08291b24[];
extern const u8 DirectSoundWaveData_unk_08293e94[];
extern const u8 DirectSoundWaveData_unk_0829706c[];
extern const u8 DirectSoundWaveData_unk_0829d180[];
extern const u8 DirectSoundWaveData_unk_082a0a44[];
extern const u8 DirectSoundWaveData_unk_082a2424[];
extern const u8 DirectSoundWaveData_unk_082a4dd8[];
extern const u8 DirectSoundWaveData_unk_082a6f40[];
extern const u8 DirectSoundWaveData_unk_082a7ef4[];
extern const u8 DirectSoundWaveData_unk_082a8a6c[];
extern const u8 DirectSoundWaveData_unk_082ab314[];
extern const u8 DirectSoundWaveData_unk_082ada38[];
extern const u8 DirectSoundWaveData_unk_082aff20[];
extern const u8 DirectSoundWaveData_unk_082b24ac[];
extern const u8 DirectSoundWaveData_unk_082b4314[];
extern const u8 DirectSoundWaveData_unk_082b7874[];
extern const u8 DirectSoundWaveData_unk_082b94c4[];
extern const u8 DirectSoundWaveData_unk_082ba04c[];
extern const u8 DirectSoundWaveData_unk_082badcc[];
extern const u8 DirectSoundWaveData_unk_082bbf8c[];
extern const u8 DirectSoundWaveData_unk_082bd6f8[];
extern const u8 DirectSoundWaveData_unk_082be9fc[];
extern const u8 DirectSoundWaveData_unk_082c0e1c[];
extern const u8 DirectSoundWaveData_unk_082c2494[];
extern const u8 DirectSoundWaveData_unk_082c5820[];
extern const u8 DirectSoundWaveData_unk_082c8c64[];
extern const u8 DirectSoundWaveData_unk_082c8dbc[];
extern const u8 DirectSoundWaveData_unk_082ca484[];
extern const u8 DirectSoundWaveData_unk_082cc434[];
extern const u8 DirectSoundWaveData_unk_082ce0c4[];
extern const u8 DirectSoundWaveData_unk_082d03e4[];
extern const u8 DirectSoundWaveData_unk_082d33d4[];
extern const u8 DirectSoundWaveData_unk_082d6444[];
extern const u8 DirectSoundWaveData_unk_082d7b98[];
extern const u8 DirectSoundWaveData_unk_082d9060[];
extern const u8 DirectSoundWaveData_unk_082d9ee8[];
extern const u8 DirectSoundWaveData_unk_082db714[];
extern const u8 DirectSoundWaveData_unk_082dcee0[];
extern const u8 DirectSoundWaveData_unk_082ded00[];
extern const u8 DirectSoundWaveData_unk_082e0dfc[];
extern const u8 DirectSoundWaveData_unk_082e3a38[];
extern const u8 DirectSoundWaveData_unk_082e5ddc[];
extern const u8 DirectSoundWaveData_unk_082e682c[];
extern const u8 DirectSoundWaveData_unk_082e8da0[];
extern const u8 DirectSoundWaveData_unk_082e97d0[];
extern const u8 DirectSoundWaveData_unk_082eaa24[];
extern const u8 DirectSoundWaveData_unk_082eba40[];
extern const u8 DirectSoundWaveData_unk_082ed794[];
extern const u8 DirectSoundWaveData_unk_082ee0c4[];
extern const u8 DirectSoundWaveData_unk_082f082c[];
extern const u8 DirectSoundWaveData_unk_082f21d8[];
extern const u8 DirectSoundWaveData_unk_082f41a8[];
extern const u8 DirectSoundWaveData_unk_082f50c0[];
extern const u8 DirectSoundWaveData_unk_082f73dc[];
extern const u8 DirectSoundWaveData_unk_082f8634[];
extern const u8 DirectSoundWaveData_unk_082f9214[];
extern const u8 DirectSoundWaveData_unk_082fa094[];
extern const u8 DirectSoundWaveData_unk_082fc464[];
extern const u8 DirectSoundWaveData_unk_082fe94c[];
extern const u8 DirectSoundWaveData_unk_082ff658[];
extern const u8 DirectSoundWaveData_unk_0830017c[];
extern const u8 DirectSoundWaveData_unk_083010a4[];
extern const u8 DirectSoundWaveData_unk_08302ba8[];
extern const u8 DirectSoundWaveData_unk_08304d4c[];
extern const u8 DirectSoundWaveData_unk_08305e30[];
extern const u8 DirectSoundWaveData_unk_083077d8[];
extern const u8 DirectSoundWaveData_unk_08309a84[];
extern const u8 DirectSoundWaveData_unk_0830a800[];
extern const u8 DirectSoundWaveData_unk_08312b68[];
extern const u8 DirectSoundWaveData_unk_08314f1c[];
extern const u8 DirectSoundWaveData_unk_08316548[];
extern const u8 DirectSoundWaveData_unk_08318644[];
extern const u8 DirectSoundWaveData_unk_08319f40[];
extern const u8 DirectSoundWaveData_unk_0831c184[];
extern const u8 DirectSoundWaveData_unk_0831d4fc[];
extern const u8 DirectSoundWaveData_unk_0831e9dc[];
extern const u8 DirectSoundWaveData_unk_08322e60[];

const ToneData voicegroup000[128] = {
    [0] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08110294,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 216,
           },
    [1] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08110c24,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [2] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08110e88,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [3] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08113154,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [4] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08113840,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [5] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08114c1c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [6] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08115430,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [7] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08117e68,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [8] = {
           type : 8,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081182f4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [9] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08119ae8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [10] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0811a730,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [11] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0811b9ac,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [12] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08122690,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [13] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081233b0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [14] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [15] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081239a8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [16] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [17] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [18] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0812548c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [19] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08126dc4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [20] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08128358,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [21] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0812944c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [22] = {
           type : 8,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0812a598,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [23] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0812d018,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [24] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [25] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0812e01c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [26] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0812fa98,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [27] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081314ac,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [28] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08132a30,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [29] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [30] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08134538,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [31] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08135460,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [32] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [33] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08135df4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [34] = {
           type : 8,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081371c4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [35] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08137d38,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [36] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08139c10,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [37] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0813a868,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [38] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0813acb8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [39] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [40] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0813b20c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [41] = {
           type : 8,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0813c44c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [42] = {
           type : 8,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0813dabc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [43] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08141fa0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [44] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08143110,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [45] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08143d90,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [46] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0814508c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [47] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08145da4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [48] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08148eb8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 165,
           },
    [49] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0814c8a0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [50] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081501c8,
           attack : 255,
           decay : 0,
           sustain : 206,
           release : 127,
           },
    [51] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0815a450,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [52] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0815ace4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [53] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0815b6c4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [54] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0815d274,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [55] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0815e2cc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [56] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0815f970,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [57] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [58] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08160ea4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [59] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [60] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [61] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [62] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [63] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [64] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [65] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08161738,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [66] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0816390c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [67] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [68] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08166950,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [69] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [70] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081683d0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [71] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08169a80,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [72] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0816a764,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [73] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0816b794,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [74] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0816e040,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [75] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [76] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081702e8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [77] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081735f0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [78] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08174ca0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [79] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0817595c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [80] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08176c20,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [81] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08178940,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [82] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0817b640,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [83] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0817c708,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [84] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0817dae8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [85] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0817f1bc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [86] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0818343c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [87] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [88] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0818508c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [89] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08187bf0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [90] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08189378,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [91] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0818ac48,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [92] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0818e210,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [93] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0818f1f4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [94] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08190f1c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [95] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081924bc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [96] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081969c0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [97] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08197938,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [98] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [99] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08198864,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [100] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0819a3c8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [101] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0819c514,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [102] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0819d6d8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [103] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081a04c8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [104] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081a12e4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [105] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081a2ee4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [106] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081a4af0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [107] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [108] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081a71f8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [109] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081a91ac,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [110] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081a9e24,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [111] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081aafc4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [112] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081ac48c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [113] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [114] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081ade90,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [115] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081b23c4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [116] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081b4a2c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [117] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081b57f0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [118] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [119] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081b66d8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [120] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081b9144,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [121] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081bb7bc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [122] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081be04c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [123] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081c1a30,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [124] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081c320c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [125] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081c3e54,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [126] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081c7a64,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [127] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081c97e0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
};

const ToneData voicegroup001[128] = {
    [0] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08110294,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 216,
           },
    [1] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081cbd58,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [2] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081cdfa8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 60,
           },
    [3] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081d1640,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 60,
           },
    [4] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081d550c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 60,
           },
    [5] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081d6540,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 60,
           },
    [6] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081d6c70,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 38,
           },
    [7] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081d9f1c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 38,
           },
    [8] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08139c10,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [9] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081de3ec,
           attack : 128,
           decay : 0,
           sustain : 255,
           release : 89,
           },
    [10] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081e2060,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 165,
           },
    [11] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08115430,
           attack : 255,
           decay : 0,
           sustain : 206,
           release : 235,
           },
    [12] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081e3bf0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 165,
           },
    [13] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08115430,
           attack : 255,
           decay : 0,
           sustain : 206,
           release : 0,
           },
    [14] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08115430,
           attack : 255,
           decay : 0,
           sustain : 206,
           release : 204,
           },
    [15] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [16] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [17] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081e87e8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [18] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081ed10c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [19] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081f1bf0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [20] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081f3220,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [21] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081f4cb8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [22] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081ed10c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [23] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081f675c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 60,
           },
    [24] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081fbaf0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 60,
           },
    [25] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081fcc90,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 60,
           },
    [26] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08200260,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 60,
           },
    [27] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0820195c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 188,
           },
    [28] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082066d8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [29] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0820b9dc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [30] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08212ca4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [31] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08216898,
           attack : 13,
           decay : 0,
           sustain : 255,
           release : 226,
           },
    [32] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08216898,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 188,
           },
    [33] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0821a5ac,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 188,
           },
    [34] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_081f1bf0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [35] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08220d20,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [36] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0822171c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [37] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08222680,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [38] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08223c34,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [39] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082245c4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 89,
           },
    [40] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0822a250,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [41] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0822e24c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 89,
           },
    [42] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08231c60,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 89,
           },
    [43] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0823856c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [44] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08238d74,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [45] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [46] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0823c4d4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [47] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0823e9f8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [48] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082410fc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 165,
           },
    [49] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08245c38,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [50] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0824c608,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [51] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0824e3cc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 89,
           },
    [52] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08166950,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [53] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08250490,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [54] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0825403c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [55] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08255ac0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [56] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08257794,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [57] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0825b8d8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [58] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0825dbbc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [59] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08261a54,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 165,
           },
    [60] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [61] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [62] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [63] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [64] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [65] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [66] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [67] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [68] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [69] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [70] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [71] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [72] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [73] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [74] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [75] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [76] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [77] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [78] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [79] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [80] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [81] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [82] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [83] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [84] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [85] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [86] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [87] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [88] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [89] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [90] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [91] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [92] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [93] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [94] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [95] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [96] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [97] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [98] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [99] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [100] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [101] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [102] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [103] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [104] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [105] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [106] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [107] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [108] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [109] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [110] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [111] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [112] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [113] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [114] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [115] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [116] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [117] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [118] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08264088,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [119] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [120] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [121] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [122] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [123] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [124] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [125] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [126] = {
           type : 4,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000000,
           attack : 0,
           decay : 0,
           sustain : 12,
           release : 2,
           },
    [127] = {
           type : 4,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000001,
           attack : 0,
           decay : 0,
           sustain : 12,
           release : 2,
           },
};

const ToneData voicegroup002[122] = {
    [0] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08110294,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 216,
           },
    [1] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0826602c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [2] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0826908c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [3] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082695cc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [4] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0826b4f8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [5] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0826e5ec,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [6] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08271668,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [7] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082732e4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [8] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08276988,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [9] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08278b44,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [10] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082795d8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [11] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0827aa18,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [12] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0827bf30,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [13] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0827dd14,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [14] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0827f8ac,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [15] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0828220c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [16] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08283898,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [17] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08285014,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [18] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08286ec8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [19] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082890b8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [20] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0828bc88,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [21] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0828cde0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [22] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [23] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [24] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [25] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [26] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [27] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [28] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0828e6d8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [29] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08290124,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [30] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08290cbc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [31] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08291b24,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [32] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08293e94,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [33] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0829706c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [34] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0829d180,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [35] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082a0a44,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [36] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082a2424,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [37] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082a4dd8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [38] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082a6f40,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [39] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082a7ef4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [40] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [41] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082a8a6c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [42] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082ab314,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [43] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [44] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082ada38,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [45] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [46] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082aff20,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [47] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082b24ac,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [48] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [49] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082b4314,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [50] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082b7874,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [51] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082b94c4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [52] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082ba04c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [53] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082badcc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [54] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082bbf8c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [55] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082bd6f8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [56] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082be9fc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [57] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082c0e1c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [58] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082c2494,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [59] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082c5820,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [60] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082c8c64,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [61] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [62] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [63] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [64] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [65] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08161738,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [66] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [67] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082c8dbc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [68] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082ca484,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [69] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082cc434,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [70] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082ce0c4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [71] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082d03e4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [72] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082d33d4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [73] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082d6444,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [74] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082d7b98,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [75] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082d9060,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [76] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082d9ee8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [77] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082db714,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [78] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082dcee0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [79] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082ded00,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [80] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082e0dfc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [81] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082e3a38,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [82] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082e5ddc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [83] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082e682c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [84] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082e8da0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [85] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082e97d0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [86] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082eaa24,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [87] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082eba40,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [88] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082ed794,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [89] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082ee0c4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [90] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082f082c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [91] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082f21d8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [92] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082f41a8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [93] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082f50c0,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [94] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082f73dc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [95] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082f8634,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [96] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082f9214,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [97] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082fa094,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [98] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082fc464,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [99] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082fe94c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [100] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_082ff658,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [101] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0830017c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [102] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_083010a4,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [103] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08302ba8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [104] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08304d4c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [105] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08305e30,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [106] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_083077d8,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [107] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08309a84,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [108] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0830a800,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [109] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08312b68,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [110] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08314f1c,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 127,
           },
    [111] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [112] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08316548,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [113] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08318644,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [114] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08319f40,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [115] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [116] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0831c184,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [117] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0831d4fc,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
    [118] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [119] = {
           type : 1,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)0x00000002,
           attack : 0,
           decay : 0,
           sustain : 15,
           release : 0,
           },
    [120] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_0831e9dc,
           attack : 255,
           decay : 0,
           sustain : 206,
           release : 127,
           },
    [121] = {
           type : 0,
           key : 60,
           length : 0,
           pan_sweep : 0,
           wav : (WaveData*)&DirectSoundWaveData_unk_08322e60,
           attack : 255,
           decay : 0,
           sustain : 255,
           release : 0,
           },
};

const MusicPlayer gMPlayTable[MUSIC_PLAYER_LENGTH] = {
    [0] = {&gMPlayInfo_04, &sMPlayTracks[0],  6, 0},
    [1] = {&gMPlayInfo_07, &sMPlayTracks[6],  1, 0},
    [2] = {&gMPlayInfo_08, &sMPlayTracks[7],  1, 0},
    [3] = {&gMPlayInfo_13, &sMPlayTracks[8],  1, 0},
    [4] = {&gMPlayInfo_11, &sMPlayTracks[9],  1, 0},
    [5] = {&gMPlayInfo_01, &sMPlayTracks[10], 1, 0},
    [6] = {&gMPlayInfo_03, &sMPlayTracks[11], 1, 0},
    [7] = {&gMPlayInfo_06, &sMPlayTracks[12], 1, 0},
    [8] = {&gMPlayInfo_12, &sMPlayTracks[13], 1, 0},
    [9] = {&gMPlayInfo_02, &sMPlayTracks[14], 1, 0},
    [10] = {&gMPlayInfo_09, &sMPlayTracks[15], 2, 0},
    [11] = {&gMPlayInfo_14, &sMPlayTracks[17], 1, 0},
    [12] = {&gMPlayInfo_10, &sMPlayTracks[18], 1, 0},
    [13] = {&gMPlayInfo_00, &sMPlayTracks[19], 1, 0},
    [14] = {&gMPlayInfo_05, &sMPlayTracks[20], 1, 0},
};

// 曲のヘッダ, 曲ごとに sound/songs/*.mid から mid2agb で作る
extern SongHeader se_cursor;
extern SongHeader se_yes;
extern SongHeader se_no;
extern SongHeader se_not_allowed;
extern SongHeader se_toggle;
extern SongHeader se_notification;
extern SongHeader se_walk;
extern SongHeader se_dash_1;
extern SongHeader se_dash_2;
extern SongHeader se_zero_stun;
extern SongHeader se_zero_death;
extern SongHeader se_walljump;
extern SongHeader se_ladder;
extern SongHeader se_analysis;
extern SongHeader se_water_surface;
extern SongHeader se_slash_rolling;
extern SongHeader se_slash_up;
extern SongHeader se_reflect_laser;
extern SongHeader se_tenretsujin;
extern SongHeader se_reppugeki;
extern SongHeader se_saber;
extern SongHeader se_z_buster;
extern SongHeader se_charge_1;
extern SongHeader se_charge_2;
extern SongHeader se_charge_saver_voice;
extern SongHeader se_charge_buster;
extern SongHeader se_charge_shield_voice;
extern SongHeader se_unk_1c;
extern SongHeader se_cutscene;
extern SongHeader se_mission_voice;
extern SongHeader se_hp_recover;
extern SongHeader se_subtank_recover;
extern SongHeader se_subtank_filled;
extern SongHeader se_gain_ecrystal;
extern SongHeader se_use_elf;
extern SongHeader se_gain_disk;
extern SongHeader se_time_elf;
extern SongHeader se_time_elf_hurry;
extern SongHeader se_unk_27;
extern SongHeader se_elf_upgrade;
extern SongHeader se_enemy_damage;
extern SongHeader se_enemy_explode;
extern SongHeader se_blocked;
extern SongHeader se_enemy_shot;
extern SongHeader se_enemy_bomb;
extern SongHeader se_caution;
extern SongHeader se_light;
extern SongHeader se_boss_explode;
extern SongHeader se_unk_31;
extern SongHeader se_in_sea;
extern SongHeader se_menu_slide;
extern SongHeader se_result;
extern SongHeader se_unk_35;
extern SongHeader se_recoil_rod;
extern SongHeader se_charge_recoil;
extern SongHeader se_thousand;
extern SongHeader se_copyx_explode;
extern SongHeader se_electric_pantheon;
extern SongHeader se_electric_snakecord;
extern SongHeader se_electric;
extern SongHeader se_flame;
extern SongHeader se_freeze;
extern SongHeader se_ice_break;
extern SongHeader se_ice_40;
extern SongHeader se_unk_41;
extern SongHeader se_blizzack_voice;
extern SongHeader se_blizzack_bomb;
extern SongHeader se_blizzack_blizard;
extern SongHeader se_copyx_mode_change;
extern SongHeader se_copyx_ya;
extern SongHeader se_copyx_stun;
extern SongHeader se_copyx_fireshot;
extern SongHeader se_copyx_elecshot;
extern SongHeader se_copyx_recover_voice;
extern SongHeader se_copyx_recover;
extern SongHeader se_copyx_sliding;
extern SongHeader se_copyx_ex;
extern SongHeader se_hanu_voice_1;
extern SongHeader se_hanu_voice_2;
extern SongHeader se_hanu_voice_3;
extern SongHeader se_hanu_tailfire_se;
extern SongHeader se_hanu_reflect;
extern SongHeader se_anubis_magic;
extern SongHeader se_anubis_boomerang;
extern SongHeader se_unk_55;
extern SongHeader se_unk_56;
extern SongHeader se_unk_58;
extern SongHeader se_unk_59;
extern SongHeader se_ciel_scream;
extern SongHeader se_deathtanz_kizandeyaru;
extern SongHeader se_deathtanz_jump;
extern SongHeader se_deathtanz_wall_atk;
extern SongHeader se_deathtanz_back_stab;
extern SongHeader se_deathtanz_ex;
extern SongHeader se_deathtanz_stun;
extern SongHeader se_deathtanz_death;
extern SongHeader se_virus_deletion;
extern SongHeader se_unk_63;
extern SongHeader se_unk_64;
extern SongHeader se_childre_voice_1;
extern SongHeader se_unk_66;
extern SongHeader se_unk_67;
extern SongHeader se_childre_noroma;
extern SongHeader se_childre_oraora;
extern SongHeader se_childre_yahhh;
extern SongHeader se_unk_6b;
extern SongHeader se_childre_kurae;
extern SongHeader se_childre_stun;
extern SongHeader se_childre_death;
extern SongHeader se_blazin_tail_flame;
extern SongHeader se_blazin_frill_boom;
extern SongHeader se_blazin_ex;
extern SongHeader se_blazin_prebattle;
extern SongHeader se_blazin_stun;
extern SongHeader se_blazin_death;
extern SongHeader se_unk_77;
extern SongHeader se_eruption;
extern SongHeader se_volteel_prebattle;
extern SongHeader se_volteel_swimming;
extern SongHeader se_volteel_voice_7b;
extern SongHeader se_volteel_spark_chaser_1;
extern SongHeader se_volteel_electric_cage;
extern SongHeader se_volteel_spark_chaser_2;
extern SongHeader se_volteel_ex;
extern SongHeader se_unk_80;
extern SongHeader se_volteel_stun;
extern SongHeader se_volteel_death;
extern SongHeader se_hellbat_prebattle;
extern SongHeader se_hellbat_disappear;
extern SongHeader se_hellbat_bat_shower;
extern SongHeader se_hellbat_echo_wave;
extern SongHeader se_hellbat_thunder_reverb;
extern SongHeader se_hellbat_ex_voice;
extern SongHeader se_hellbat_ex;
extern SongHeader se_hellbat_stun;
extern SongHeader se_hellbat_death;
extern SongHeader se_glacierle_metal;
extern SongHeader se_glacierle_prebattle;
extern SongHeader se_glacierle_hammer_punch;
extern SongHeader se_unk_8f;
extern SongHeader se_glacierle_jump;
extern SongHeader se_unk_91;
extern SongHeader se_glacierle_icerain;
extern SongHeader se_unk_93;
extern SongHeader se_glacierle_ex_voice;
extern SongHeader se_glacierle_ex;
extern SongHeader se_glacierle_stun;
extern SongHeader se_glacierle_death;
extern SongHeader se_tensou_voice;
extern SongHeader se_tensou;
extern SongHeader se_tensou_back;
extern SongHeader se_stage_door;
extern SongHeader se_stage_door_close;
extern SongHeader se_door_2d_open;
extern SongHeader se_door_2d_close;
extern SongHeader se_elevator;
extern SongHeader bgm_guarder_room;
extern SongHeader bgm_recap;
extern SongHeader bgm_prologue;
extern SongHeader bgm_x;
extern SongHeader bgm_omega;
extern SongHeader bgm_weil;
extern SongHeader bgm_antan;
extern SongHeader bgm_omega_missile;
extern SongHeader bgm_baby_elf;
extern SongHeader bgm_breakout;
extern SongHeader bgm_volcano;
extern SongHeader bgm_watercity;
extern SongHeader bgm_reborn_factory;
extern SongHeader bgm_old_residential;
extern SongHeader bgm_finalcountdown;
extern SongHeader bgm_endless_battle3;
extern SongHeader bgm_forest;
extern SongHeader bgm_sennyu;
extern SongHeader bgm_neoarcadia3;
extern SongHeader bgm_energy_factory;
extern SongHeader bgm_setsugen;
extern SongHeader bgm_library;
extern SongHeader bgm_highspeed_lift;
extern SongHeader bgm_under_arcadia;
extern SongHeader bgm_last_stage;
extern SongHeader bgm_rbase;
extern SongHeader bgm_omega_battle;
extern SongHeader bgm_boss_battle;
extern SongHeader bgm_middle_boss;
extern SongHeader bgm_result;
extern SongHeader bgm_title;
extern SongHeader bgm_omega2_battle;
extern SongHeader bgm_zero_return;
extern SongHeader bgm_omegazero_appear;
extern SongHeader bgm_cannon_ball;
extern SongHeader bgm_epilogue;
extern SongHeader bgm_ending;
extern SongHeader se_unk_c6;
extern SongHeader se_unk_c7;
extern SongHeader se_unk_c8;
extern SongHeader se_cubit_transform;
extern SongHeader se_cubit_jump;
extern SongHeader se_unk_cb;
extern SongHeader se_cubit_warp;
extern SongHeader se_cubit_onibi_charge;
extern SongHeader se_cubit_onibi;
extern SongHeader se_cubit_kaen_guruma;
extern SongHeader se_cubit_flame_rain;
extern SongHeader se_cubit_damage;
extern SongHeader se_cubit_death;
extern SongHeader se_tretista_voice_d3;
extern SongHeader se_tretista_grawl;
extern SongHeader se_tretista_throw;
extern SongHeader se_tretista_hell_bouncers;
extern SongHeader se_tretista_assemble_puppy;
extern SongHeader se_tretista_fold_pipe;
extern SongHeader se_tretista_gas_voice;
extern SongHeader se_tretista_gas;
extern SongHeader se_tretista_laser_crow;
extern SongHeader se_tretista_damage;
extern SongHeader se_tretista_death;
extern SongHeader se_tretista_landing;
extern SongHeader bgm_darkelf;
extern SongHeader se_unk_e0;
extern SongHeader se_unk_e1;
extern SongHeader se_unk_e2;
extern SongHeader se_paqua_mod_voice_e3;
extern SongHeader se_paqua_mod_voice_e4;
extern SongHeader se_paqua_mod_voice_e5;
extern SongHeader se_paqua_mod_laser;
extern SongHeader se_omega1_growl;
extern SongHeader se_omega1_death;
extern SongHeader se_omegazero_voice_e9;
extern SongHeader se_omegazero_voice_ea;
extern SongHeader se_omegazero_voice_eb;
extern SongHeader se_omegazero_voice_ec;
extern SongHeader se_omegazero_voice_ed;
extern SongHeader se_omegazero_charge_saber;
extern SongHeader se_omegazero_ryuenjin;
extern SongHeader se_omegazero_rekkoha;
extern SongHeader se_omegazero_messenkou;
extern SongHeader se_omegazero_damage_f2;
extern SongHeader se_omegazero_meshia;
extern SongHeader se_fefnir_damage;
extern SongHeader se_fefnir_atk;
extern SongHeader se_leviathan_damage;
extern SongHeader se_leviathan_atk;
extern SongHeader se_harpuia_damage;
extern SongHeader se_harpuia_atk;
extern SongHeader se_phantom_start;
extern SongHeader se_phantom_zan;
extern SongHeader se_phantom_shuriken;
extern SongHeader se_phantom_retsu;
extern SongHeader se_phantom_utsusemi;
extern SongHeader se_phantom_damage;
extern SongHeader se_phantom_se;
extern SongHeader se_unk_101;
extern SongHeader se_unk_102;
extern SongHeader se_unk_103;
extern SongHeader se_unk_104;
extern SongHeader se_unk_105;
extern SongHeader se_unk_106;
extern SongHeader se_shell_crawler;
extern SongHeader se_unk_108;
extern SongHeader se_unk_109;
extern SongHeader se_unk_10a;
extern SongHeader se_unk_10b;
extern SongHeader se_unk_10c;
extern SongHeader se_unk_10d;
extern SongHeader se_rbase_typing;
extern SongHeader se_rbase_pre_door;
extern SongHeader se_unk_110;
extern SongHeader se_unk_111;
extern SongHeader se_cyberspace_warp;
extern SongHeader se_unk_113;
extern SongHeader se_baby_elf_laugh;
extern SongHeader se_baby_elf_laugh_2;
extern SongHeader se_baby_elf_116;
extern SongHeader se_baby_elf_117;
extern SongHeader se_baby_elf_118;
extern SongHeader se_baby_elf_death;
extern SongHeader se_unk_11a;
extern SongHeader se_release_seal;
extern SongHeader se_unk_11c;
extern SongHeader se_unk_11d;
extern SongHeader se_camera_beep;
extern SongHeader se_unk_11f;
extern SongHeader se_unk_120;
extern SongHeader se_unk_121;
extern SongHeader se_unk_122;
extern SongHeader se_sea_level;
extern SongHeader se_unk_124;
extern SongHeader se_tensou_beep;
extern SongHeader se_unk_126;
extern SongHeader se_unk_127;
extern SongHeader se_blazin_fire_shower;
extern SongHeader se_unk_129;
extern SongHeader se_arcadia_ringtone;
extern SongHeader se_unk_12b;
extern SongHeader se_omega1_laser;
extern SongHeader se_omega1_hoop;
extern SongHeader se_omega1_teleport;
extern SongHeader se_unk_12f;
extern SongHeader se_omega_zx_buster_1;
extern SongHeader se_omega_zx_131;
extern SongHeader se_omega_zx_binding_ball;
extern SongHeader se_omega_zx_spark_chaser;
extern SongHeader se_omega_zx_laser;
extern SongHeader se_omega_zx_buster_2;
extern SongHeader bgm_extra;
extern SongHeader se_minigame_score;
extern SongHeader se_minigame_hiscore;
extern SongHeader se_unk_139;
extern SongHeader se_unk_13a;
extern SongHeader se_omegazero_damage_13b;
extern SongHeader se_ciel_zero_call;
extern SongHeader se_original_x_appear;
extern SongHeader se_unk_13e;
extern SongHeader se_rumble;
extern SongHeader se_rock_fall;
extern SongHeader se_unk_141;
extern SongHeader se_unk_142;
extern SongHeader se_unk_143;
extern SongHeader se_unk_144;
extern SongHeader se_claveker_atk;
extern SongHeader se_gallisni_atk;
extern SongHeader se_unk_147;
extern SongHeader se_rbase_door_open;
extern SongHeader se_rbase_door_close;
extern SongHeader se_teleport;
extern SongHeader bgm_mission_instruction;
extern SongHeader se_unk_14c;
extern SongHeader se_unk_14d;
extern SongHeader se_flopper_explode;
extern SongHeader se_unk_14f;

// トラックの無い曲のヘッダ, gSongTable のすぐ後ろに先頭の 4 バイトだけが置かれている
static const u8 sDummySongHeader[4];

// 曲番号ごとの, 曲のヘッダと鳴らすミュージックプレイヤー
const Song gSongTable[336] = {
    [MUS_DUMMY] = {(SongHeader*)sDummySongHeader, 0,  0 },
    [SE_CURSOR] = {&se_cursor,                    9,  9 },
    [SE_YES] = {&se_yes,                       9,  9 },
    [SE_NO] = {&se_no,                        9,  9 },
    [SE_NOT_ALLOWED] = {&se_not_allowed,               9,  9 },
    [SE_TOGGLE] = {&se_toggle,                    9,  9 },
    [SE_NOTIFICATION] = {&se_notification,              12, 12},
    [SE_WALK] = {&se_walk,                      5,  5 },
    [SE_DASH_1] = {&se_dash_1,                    5,  5 },
    [SE_DASH_2] = {&se_dash_2,                    5,  5 },
    [SE_ZERO_STUN] = {&se_zero_stun,                 5,  5 },
    [SE_ZERO_DEATH] = {&se_zero_death,                1,  1 },
    [SE_WALLJUMP] = {&se_walljump,                  5,  5 },
    [SE_LADDER] = {&se_ladder,                    5,  5 },
    [SE_ANALYSIS] = {&se_analysis,                  9,  9 },
    [SE_WATER_SURFACE] = {&se_water_surface,             11, 11},
    [SE_SLASH_ROLLING] = {&se_slash_rolling,             1,  1 },
    [SE_SLASH_UP] = {&se_slash_up,                  1,  1 },
    [SE_REFLECT_LASER] = {&se_reflect_laser,             1,  1 },
    [SE_TENRETSUJIN] = {&se_tenretsujin,               1,  1 },
    [SE_REPPUGEKI] = {&se_reppugeki,                 1,  1 },
    [SE_SABER] = {&se_saber,                     1,  1 },
    [SE_Z_BUSTER] = {&se_z_buster,                  1,  1 },
    [SE_CHARGE_1] = {&se_charge_1,                  8,  8 },
    [SE_CHARGE_2] = {&se_charge_2,                  8,  8 },
    [SE_CHARGE_SAVER_VOICE] = {&se_charge_saver_voice,        1,  1 },
    [SE_CHARGE_BUSTER] = {&se_charge_buster,             1,  1 },
    [SE_CHARGE_SHIELD_VOICE] = {&se_charge_shield_voice,       1,  1 },
    [SE_UNK_1c] = {&se_unk_1c,                    11, 11},
    [SE_CUTSCENE] = {&se_cutscene,                  9,  9 },
    [SE_MISSION_VOICE] = {&se_mission_voice,             10, 10},
    [SE_HP_RECOVER] = {&se_hp_recover,                9,  9 },
    [SE_SUBTANK_RECOVER] = {&se_subtank_recover,           9,  9 },
    [SE_SUBTANK_FILLED] = {&se_subtank_filled,            9,  9 },
    [SE_GAIN_ECRYSTAL] = {&se_gain_ecrystal,             9,  9 },
    [SE_USE_ELF] = {&se_use_elf,                   9,  9 },
    [SE_GAIN_DISK] = {&se_gain_disk,                 10, 10},
    [SE_TIME_ELF] = {&se_time_elf,                  13, 13},
    [SE_TIME_ELF_HURRY] = {&se_time_elf_hurry,            13, 13},
    [SE_UNK_27] = {&se_unk_27,                    5,  5 },
    [SE_ELF_UPGRADE] = {&se_elf_upgrade,               10, 10},
    [SE_ENEMY_DAMAGE] = {&se_enemy_damage,              2,  2 },
    [SE_ENEMY_EXPLODE] = {&se_enemy_explode,             2,  2 },
    [SE_BLOCKED] = {&se_blocked,                   2,  2 },
    [SE_ENEMY_SHOT] = {&se_enemy_shot,                3,  3 },
    [SE_ENEMY_BOMB] = {&se_enemy_bomb,                3,  3 },
    [SE_CAUTION] = {&se_caution,                   10, 10},
    [SE_LIGHT] = {&se_light,                     7,  7 },
    [SE_BOSS_EXPLODE] = {&se_boss_explode,              10, 10},
    [SE_UNK_31] = {&se_unk_31,                    2,  2 },
    [SE_IN_SEA] = {&se_in_sea,                    6,  6 },
    [SE_MENU_SLIDE] = {&se_menu_slide,                9,  9 },
    [SE_RESULT] = {&se_result,                    9,  9 },
    [SE_UNK_35] = {&se_unk_35,                    2,  2 },
    [SE_RECOIL_ROD] = {&se_recoil_rod,                1,  1 },
    [SE_CHARGE_RECOIL] = {&se_charge_recoil,             1,  1 },
    [SE_THOUSAND] = {&se_thousand,                  1,  1 },
    [SE_COPYX_EXPLODE] = {&se_copyx_explode,             10, 10},
    [SE_ELECTRIC_PANTHEON] = {&se_electric_pantheon,         3,  3 },
    [SE_ELECTRIC_SNAKECORD] = {&se_electric_snakecord,        2,  2 },
    [SE_ELECTRIC] = {&se_electric,                  11, 11},
    [SE_FLAME] = {&se_flame,                     11, 11},
    [SE_FREEZE] = {&se_freeze,                    11, 11},
    [SE_ICE_BREAK] = {&se_ice_break,                 11, 11},
    [SE_ICE_40] = {&se_ice_40,                    11, 11},
    [SE_UNK_41] = {&se_unk_41,                    2,  2 },
    [SE_BLIZZACK_VOICE] = {&se_blizzack_voice,            4,  4 },
    [SE_BLIZZACK_BOMB] = {&se_blizzack_bomb,             3,  3 },
    [SE_BLIZZACK_BLIZARD] = {&se_blizzack_blizard,          3,  3 },
    [SE_COPYX_MODE_CHANGE] = {&se_copyx_mode_change,         4,  4 },
    [SE_COPYX_YA] = {&se_copyx_ya,                  4,  4 },
    [SE_COPYX_STUN] = {&se_copyx_stun,                4,  4 },
    [SE_COPYX_FIRESHOT] = {&se_copyx_fireshot,            11, 11},
    [SE_COPYX_ELECSHOT] = {&se_copyx_elecshot,            3,  3 },
    [SE_COPYX_RECOVER_VOICE] = {&se_copyx_recover_voice,       4,  4 },
    [SE_COPYX_RECOVER] = {&se_copyx_recover,             3,  3 },
    [SE_COPYX_SLIDING] = {&se_copyx_sliding,             4,  4 },
    [SE_COPYX_EX] = {&se_copyx_ex,                  3,  3 },
    [SE_HANU_VOICE_1] = {&se_hanu_voice_1,              4,  4 },
    [SE_HANU_VOICE_2] = {&se_hanu_voice_2,              4,  4 },
    [SE_HANU_VOICE_3] = {&se_hanu_voice_3,              4,  4 },
    [SE_HANU_TAILFIRE_SE] = {&se_hanu_tailfire_se,          4,  4 },
    [SE_HANU_REFLECT] = {&se_hanu_reflect,              11, 11},
    [SE_ANUBIS_MAGIC] = {&se_anubis_magic,              3,  3 },
    [SE_ANUBIS_BOOMERANG] = {&se_anubis_boomerang,          4,  4 },
    [SE_UNK_55] = {&se_unk_55,                    4,  4 },
    [SE_UNK_56] = {&se_unk_56,                    2,  2 },
    [SE_SILENCE_57] = {(SongHeader*)sDummySongHeader, 0,  0 },
    [SE_UNK_58] = {&se_unk_58,                    10, 10},
    [SE_UNK_59] = {&se_unk_59,                    3,  3 },
    [SE_CIEL_SCREAM] = {&se_ciel_scream,               11, 11},
    [SE_DEATHTANZ_KIZANDEYARU] = {&se_deathtanz_kizandeyaru,     10, 10},
    [SE_DEATHTANZ_JUMP] = {&se_deathtanz_jump,            4,  4 },
    [SE_DEATHTANZ_WALL_ATK] = {&se_deathtanz_wall_atk,        4,  4 },
    [SE_DEATHTANZ_BACK_STAB] = {&se_deathtanz_back_stab,       4,  4 },
    [SE_DEATHTANZ_EX] = {&se_deathtanz_ex,              4,  4 },
    [SE_DEATHTANZ_STUN] = {&se_deathtanz_stun,            4,  4 },
    [SE_DEATHTANZ_DEATH] = {&se_deathtanz_death,           4,  4 },
    [SE_VIRUS_DELETION] = {&se_virus_deletion,            7,  7 },
    [SE_UNK_63] = {&se_unk_63,                    3,  3 },
    [SE_UNK_64] = {&se_unk_64,                    3,  3 },
    [SE_CHILDRE_VOICE_1] = {&se_childre_voice_1,           4,  4 },
    [SE_UNK_66] = {&se_unk_66,                    3,  3 },
    [SE_UNK_67] = {&se_unk_67,                    3,  3 },
    [SE_CHILDRE_NOROMA] = {&se_childre_noroma,            4,  4 },
    [SE_CHILDRE_ORAORA] = {&se_childre_oraora,            4,  4 },
    [SE_CHILDRE_YAHHH] = {&se_childre_yahhh,             4,  4 },
    [SE_UNK_6b] = {&se_unk_6b,                    3,  3 },
    [SE_CHILDRE_KURAE] = {&se_childre_kurae,             4,  4 },
    [SE_CHILDRE_STUN] = {&se_childre_stun,              4,  4 },
    [SE_CHILDRE_DEATH] = {&se_childre_death,             4,  4 },
    [SE_BLAZIN_TAIL_FLAME] = {&se_blazin_tail_flame,         4,  4 },
    [SE_BLAZIN_FRILL_BOOM] = {&se_blazin_frill_boom,         4,  4 },
    [SE_UNK_71] = {(SongHeader*)sDummySongHeader, 0,  0 },
    [SE_BLAZIN_EX] = {&se_blazin_ex,                 4,  4 },
    [SE_BLAZIN_PREBATTLE] = {&se_blazin_prebattle,          4,  4 },
    [SE_BLAZIN_STUN] = {&se_blazin_stun,               4,  4 },
    [SE_BLAZIN_DEATH] = {&se_blazin_death,              4,  4 },
    [SE_UNK_76] = {(SongHeader*)sDummySongHeader, 0,  0 },
    [SE_UNK_77] = {&se_unk_77,                    4,  4 },
    [SE_ERUPTION] = {&se_eruption,                  6,  6 },
    [SE_VOLTEEL_PREBATTLE] = {&se_volteel_prebattle,         4,  4 },
    [SE_VOLTEEL_SWIMMING] = {&se_volteel_swimming,          4,  4 },
    [SE_VOLTEEL_VOICE_7b] = {&se_volteel_voice_7b,          4,  4 },
    [SE_VOLTEEL_SPARK_CHASER_1] = {&se_volteel_spark_chaser_1,    4,  4 },
    [SE_VOLTEEL_ELECTRIC_CAGE] = {&se_volteel_electric_cage,     4,  4 },
    [SE_VOLTEEL_SPARK_CHASER_2] = {&se_volteel_spark_chaser_2,    4,  4 },
    [SE_VOLTEEL_EX] = {&se_volteel_ex,                4,  4 },
    [SE_UNK_80] = {&se_unk_80,                    3,  3 },
    [SE_VOLTEEL_STUN] = {&se_volteel_stun,              4,  4 },
    [SE_VOLTEEL_DEATH] = {&se_volteel_death,             4,  4 },
    [SE_HELLBAT_PREBATTLE] = {&se_hellbat_prebattle,         4,  4 },
    [SE_HELLBAT_DISAPPEAR] = {&se_hellbat_disappear,         4,  4 },
    [SE_HELLBAT_BAT_SHOWER] = {&se_hellbat_bat_shower,        4,  4 },
    [SE_HELLBAT_ECHO_WAVE] = {&se_hellbat_echo_wave,         4,  4 },
    [SE_HELLBAT_THUNDER_REVERB] = {&se_hellbat_thunder_reverb,    4,  4 },
    [SE_HELLBAT_EX_VOICE] = {&se_hellbat_ex_voice,          4,  4 },
    [SE_HELLBAT_EX] = {&se_hellbat_ex,                3,  3 },
    [SE_HELLBAT_STUN] = {&se_hellbat_stun,              4,  4 },
    [SE_HELLBAT_DEATH] = {&se_hellbat_death,             4,  4 },
    [SE_GLACIERLE_METAL] = {&se_glacierle_metal,           3,  3 },
    [SE_GLACIERLE_PREBATTLE] = {&se_glacierle_prebattle,       4,  4 },
    [SE_GLACIERLE_HAMMER_PUNCH] = {&se_glacierle_hammer_punch,    4,  4 },
    [SE_UNK_8f] = {&se_unk_8f,                    3,  3 },
    [SE_GLACIERLE_JUMP] = {&se_glacierle_jump,            4,  4 },
    [SE_UNK_91] = {&se_unk_91,                    3,  3 },
    [SE_GLACIERLE_ICERAIN] = {&se_glacierle_icerain,         4,  4 },
    [SE_UNK_93] = {&se_unk_93,                    3,  3 },
    [SE_SILENCE_94] = {(SongHeader*)sDummySongHeader, 0,  0 },
    [SE_GLACIERLE_EX_VOICE] = {&se_glacierle_ex_voice,        4,  4 },
    [SE_GLACIERLE_EX] = {&se_glacierle_ex,              3,  3 },
    [SE_GLACIERLE_STUN] = {&se_glacierle_stun,            4,  4 },
    [SE_GLACIERLE_DEATH] = {&se_glacierle_death,           4,  4 },
    [SE_TENSOU_VOICE] = {&se_tensou_voice,              9,  9 },
    [SE_TENSOU] = {&se_tensou,                    1,  1 },
    [SE_TENSOU_BACK] = {&se_tensou_back,               3,  3 },
    [SE_STAGE_DOOR] = {&se_stage_door,                7,  7 },
    [SE_STAGE_DOOR_CLOSE] = {&se_stage_door_close,          7,  7 },
    [SE_DOOR_2D_OPEN] = {&se_door_2d_open,              7,  7 },
    [SE_DOOR_2D_CLOSE] = {&se_door_2d_close,             7,  7 },
    [SE_ELEVATOR] = {&se_elevator,                  6,  6 },
    [BGM_GUARDER_ROOM] = {&bgm_guarder_room,             0,  0 },
    [BGM_RECAP] = {&bgm_recap,                    0,  0 },
    [BGM_PROLOGUE] = {&bgm_prologue,                 0,  0 },
    [BGM_X] = {&bgm_x,                        0,  0 },
    [BGM_OMEGA] = {&bgm_omega,                    0,  0 },
    [BGM_WEIL] = {&bgm_weil,                     0,  0 },
    [BGM_ANTAN] = {&bgm_antan,                    0,  0 },
    [BGM_OMEGA_MISSILE] = {&bgm_omega_missile,            0,  0 },
    [BGM_BABY_ELF] = {&bgm_baby_elf,                 0,  0 },
    [BGM_BREAKOUT] = {&bgm_breakout,                 0,  0 },
    [BGM_VOLCANO] = {&bgm_volcano,                  0,  0 },
    [BGM_WATERCITY] = {&bgm_watercity,                0,  0 },
    [BGM_REBORN_FACTORY] = {&bgm_reborn_factory,           0,  0 },
    [BGM_OLD_RESIDENTIAL] = {&bgm_old_residential,          0,  0 },
    [BGM_FINALCOUNTDOWN] = {&bgm_finalcountdown,           0,  0 },
    [BGM_ENDLESS_BATTLE3] = {&bgm_endless_battle3,          0,  0 },
    [BGM_FOREST] = {&bgm_forest,                   0,  0 },
    [BGM_SENNYU] = {&bgm_sennyu,                   0,  0 },
    [BGM_NEOARCADIA3] = {&bgm_neoarcadia3,              0,  0 },
    [BGM_ENERGY_FACTORY] = {&bgm_energy_factory,           0,  0 },
    [BGM_SETSUGEN] = {&bgm_setsugen,                 0,  0 },
    [BGM_LIBRARY] = {&bgm_library,                  0,  0 },
    [BGM_HIGHSPEED_LIFT] = {&bgm_highspeed_lift,           0,  0 },
    [BGM_UNDER_ARCADIA] = {&bgm_under_arcadia,            0,  0 },
    [BGM_LAST_STAGE] = {&bgm_last_stage,               0,  0 },
    [BGM_RBASE] = {&bgm_rbase,                    0,  0 },
    [BGM_OMEGA_BATTLE] = {&bgm_omega_battle,             0,  0 },
    [BGM_BOSS_BATTLE] = {&bgm_boss_battle,              0,  0 },
    [BGM_MIDDLE_BOSS] = {&bgm_middle_boss,              0,  0 },
    [BGM_RESULT] = {&bgm_result,                   0,  0 },
    [BGM_TITLE] = {&bgm_title,                    0,  0 },
    [BGM_OMEGA2_BATTLE] = {&bgm_omega2_battle,            0,  0 },
    [BGM_ZERO_RETURN] = {&bgm_zero_return,              0,  0 },
    [BGM_OMEGAZERO_APPEAR] = {&bgm_omegazero_appear,         0,  0 },
    [BGM_CANNON_BALL] = {&bgm_cannon_ball,              0,  0 },
    [BGM_EPILOGUE] = {&bgm_epilogue,                 0,  0 },
    [BGM_ENDING] = {&bgm_ending,                   0,  0 },
    [SE_UNK_c6] = {&se_unk_c6,                    6,  6 },
    [SE_UNK_c7] = {&se_unk_c7,                    10, 10},
    [SE_UNK_c8] = {&se_unk_c8,                    10, 10},
    [SE_CUBIT_TRANSFORM] = {&se_cubit_transform,           4,  4 },
    [SE_CUBIT_JUMP] = {&se_cubit_jump,                4,  4 },
    [SE_UNK_cb] = {&se_unk_cb,                    3,  3 },
    [SE_CUBIT_WARP] = {&se_cubit_warp,                4,  4 },
    [SE_CUBIT_ONIBI_CHARGE] = {&se_cubit_onibi_charge,        4,  4 },
    [SE_CUBIT_ONIBI] = {&se_cubit_onibi,               4,  4 },
    [SE_CUBIT_KAEN_GURUMA] = {&se_cubit_kaen_guruma,         4,  4 },
    [SE_CUBIT_FLAME_RAIN] = {&se_cubit_flame_rain,          4,  4 },
    [SE_CUBIT_DAMAGE] = {&se_cubit_damage,              4,  4 },
    [SE_CUBIT_DEATH] = {&se_cubit_death,               4,  4 },
    [SE_TRETISTA_VOICE_d3] = {&se_tretista_voice_d3,         4,  4 },
    [SE_TRETISTA_GRAWL] = {&se_tretista_grawl,            4,  4 },
    [SE_TRETISTA_THROW] = {&se_tretista_throw,            4,  4 },
    [SE_TRETISTA_HELL_BOUNCERS] = {&se_tretista_hell_bouncers,    4,  4 },
    [SE_TRETISTA_ASSEMBLE_PUPPY] = {&se_tretista_assemble_puppy,   3,  3 },
    [SE_TRETISTA_FOLD_PIPE] = {&se_tretista_fold_pipe,        4,  4 },
    [SE_TRETISTA_GAS_VOICE] = {&se_tretista_gas_voice,        4,  4 },
    [SE_TRETISTA_GAS] = {&se_tretista_gas,              3,  3 },
    [SE_TRETISTA_LASER_CROW] = {&se_tretista_laser_crow,       4,  4 },
    [SE_TRETISTA_DAMAGE] = {&se_tretista_damage,           4,  4 },
    [SE_TRETISTA_DEATH] = {&se_tretista_death,            4,  4 },
    [SE_TRETISTA_LANDING] = {&se_tretista_landing,          3,  3 },
    [BGM_DARKELF] = {&bgm_darkelf,                  0,  0 },
    [SE_UNK_e0] = {&se_unk_e0,                    14, 14},
    [SE_UNK_e1] = {&se_unk_e1,                    14, 14},
    [SE_UNK_e2] = {&se_unk_e2,                    2,  2 },
    [SE_PAQUA_MOD_VOICE_e3] = {&se_paqua_mod_voice_e3,        4,  4 },
    [SE_PAQUA_MOD_VOICE_e4] = {&se_paqua_mod_voice_e4,        4,  4 },
    [SE_PAQUA_MOD_VOICE_e5] = {&se_paqua_mod_voice_e5,        4,  4 },
    [SE_PAQUA_MOD_LASER] = {&se_paqua_mod_laser,           3,  3 },
    [SE_OMEGA1_GROWL] = {&se_omega1_growl,              4,  4 },
    [SE_OMEGA1_DEATH] = {&se_omega1_death,              4,  4 },
    [SE_OMEGAZERO_VOICE_e9] = {&se_omegazero_voice_e9,        3,  3 },
    [SE_OMEGAZERO_VOICE_ea] = {&se_omegazero_voice_ea,        4,  4 },
    [SE_OMEGAZERO_VOICE_eb] = {&se_omegazero_voice_eb,        4,  4 },
    [SE_OMEGAZERO_VOICE_ec] = {&se_omegazero_voice_ec,        4,  4 },
    [SE_OMEGAZERO_VOICE_ed] = {&se_omegazero_voice_ed,        4,  4 },
    [SE_OMEGAZERO_CHARGE_SABER] = {&se_omegazero_charge_saber,    4,  4 },
    [SE_OMEGAZERO_RYUENJIN] = {&se_omegazero_ryuenjin,        4,  4 },
    [SE_OMEGAZERO_REKKOHA] = {&se_omegazero_rekkoha,         10, 10},
    [SE_OMEGAZERO_MESSENKOU] = {&se_omegazero_messenkou,       4,  4 },
    [SE_OMEGAZERO_DAMAGE_f2] = {&se_omegazero_damage_f2,       4,  4 },
    [SE_OMEGAZERO_MESHIA] = {&se_omegazero_meshia,          4,  4 },
    [SE_FEFNIR_DAMAGE] = {&se_fefnir_damage,             4,  4 },
    [SE_FEFNIR_ATK] = {&se_fefnir_atk,                4,  4 },
    [SE_LEVIATHAN_DAMAGE] = {&se_leviathan_damage,          4,  4 },
    [SE_LEVIATHAN_ATK] = {&se_leviathan_atk,             4,  4 },
    [SE_HARPUIA_DAMAGE] = {&se_harpuia_damage,            4,  4 },
    [SE_HARPUIA_ATK] = {&se_harpuia_atk,               4,  4 },
    [SE_PHANTOM_START] = {&se_phantom_start,             4,  4 },
    [SE_PHANTOM_ZAN] = {&se_phantom_zan,               4,  4 },
    [SE_PHANTOM_SHURIKEN] = {&se_phantom_shuriken,          4,  4 },
    [SE_PHANTOM_RETSU] = {&se_phantom_retsu,             4,  4 },
    [SE_PHANTOM_UTSUSEMI] = {&se_phantom_utsusemi,          4,  4 },
    [SE_PHANTOM_DAMAGE] = {&se_phantom_damage,            4,  4 },
    [SE_PHANTOM_SE] = {&se_phantom_se,                3,  3 },
    [SE_UNK_101] = {&se_unk_101,                   3,  3 },
    [SE_UNK_102] = {&se_unk_102,                   14, 14},
    [SE_UNK_103] = {&se_unk_103,                   4,  4 },
    [SE_UNK_104] = {&se_unk_104,                   3,  3 },
    [SE_UNK_105] = {&se_unk_105,                   3,  3 },
    [SE_UNK_106] = {&se_unk_106,                   7,  7 },
    [SE_SHELL_CRAWLER] = {&se_shell_crawler,             4,  4 },
    [SE_UNK_108] = {&se_unk_108,                   4,  4 },
    [SE_UNK_109] = {&se_unk_109,                   4,  4 },
    [SE_UNK_10a] = {&se_unk_10a,                   4,  4 },
    [SE_UNK_10b] = {&se_unk_10b,                   6,  6 },
    [SE_UNK_10c] = {&se_unk_10c,                   10, 10},
    [SE_UNK_10d] = {&se_unk_10d,                   6,  6 },
    [SE_RBASE_TYPING] = {&se_rbase_typing,              0,  0 },
    [SE_RBASE_PRE_DOOR] = {&se_rbase_pre_door,            3,  3 },
    [SE_UNK_110] = {&se_unk_110,                   4,  4 },
    [SE_UNK_111] = {&se_unk_111,                   7,  7 },
    [SE_CYBERSPACE_WARP] = {&se_cyberspace_warp,           3,  3 },
    [SE_UNK_113] = {&se_unk_113,                   2,  2 },
    [SE_BABY_ELF_LAUGH] = {&se_baby_elf_laugh,            4,  4 },
    [SE_BABY_ELF_LAUGH_2] = {&se_baby_elf_laugh_2,          4,  4 },
    [SE_BABY_ELF_116] = {&se_baby_elf_116,              10, 10},
    [SE_BABY_ELF_117] = {&se_baby_elf_117,              3,  3 },
    [SE_BABY_ELF_118] = {&se_baby_elf_118,              3,  3 },
    [SE_BABY_ELF_DEATH] = {&se_baby_elf_death,            4,  4 },
    [SE_UNK_11a] = {&se_unk_11a,                   7,  7 },
    [SE_RELEASE_SEAL] = {&se_release_seal,              10, 10},
    [SE_UNK_11c] = {&se_unk_11c,                   10, 10},
    [SE_UNK_11d] = {&se_unk_11d,                   6,  6 },
    [SE_CAMERA_BEEP] = {&se_camera_beep,               4,  4 },
    [SE_UNK_11f] = {&se_unk_11f,                   4,  4 },
    [SE_UNK_120] = {&se_unk_120,                   6,  6 },
    [SE_UNK_121] = {&se_unk_121,                   6,  6 },
    [SE_UNK_122] = {&se_unk_122,                   11, 11},
    [SE_SEA_LEVEL] = {&se_sea_level,                 11, 11},
    [SE_UNK_124] = {&se_unk_124,                   14, 14},
    [SE_TENSOU_BEEP] = {&se_tensou_beep,               10, 10},
    [SE_UNK_126] = {&se_unk_126,                   6,  6 },
    [SE_UNK_127] = {&se_unk_127,                   6,  6 },
    [SE_BLAZIN_FIRE_SHOWER] = {&se_blazin_fire_shower,        3,  3 },
    [SE_UNK_129] = {&se_unk_129,                   3,  3 },
    [SE_ARCADIA_RINGTONE] = {&se_arcadia_ringtone,          2,  2 },
    [SE_UNK_12b] = {&se_unk_12b,                   4,  4 },
    [SE_OMEGA1_LASER] = {&se_omega1_laser,              3,  3 },
    [SE_OMEGA1_HOOP] = {&se_omega1_hoop,               3,  3 },
    [SE_OMEGA1_TELEPORT] = {&se_omega1_teleport,           3,  3 },
    [SE_UNK_12f] = {&se_unk_12f,                   3,  3 },
    [SE_OMEGA_ZX_BUSTER_1] = {&se_omega_zx_buster_1,         3,  3 },
    [SE_OMEGA_ZX_131] = {&se_omega_zx_131,              3,  3 },
    [SE_OMEGA_ZX_BINDING_BALL] = {&se_omega_zx_binding_ball,     3,  3 },
    [SE_OMEGA_ZX_SPARK_CHASER] = {&se_omega_zx_spark_chaser,     3,  3 },
    [SE_OMEGA_ZX_LASER] = {&se_omega_zx_laser,            3,  3 },
    [SE_OMEGA_ZX_BUSTER_2] = {&se_omega_zx_buster_2,         3,  3 },
    [BGM_EXTRA] = {&bgm_extra,                    0,  0 },
    [SE_MINIGAME_SCORE] = {&se_minigame_score,            7,  7 },
    [SE_MINIGAME_HISCORE] = {&se_minigame_hiscore,          10, 10},
    [SE_UNK_139] = {&se_unk_139,                   3,  3 },
    [SE_UNK_13a] = {&se_unk_13a,                   3,  3 },
    [SE_OMEGAZERO_DAMAGE_13b] = {&se_omegazero_damage_13b,      7,  7 },
    [SE_CIEL_ZERO_CALL] = {&se_ciel_zero_call,            10, 10},
    [SE_ORIGINAL_X_APPEAR] = {&se_original_x_appear,         3,  3 },
    [SE_UNK_13e] = {&se_unk_13e,                   3,  3 },
    [SE_RUMBLE] = {&se_rumble,                    14, 14},
    [SE_ROCK_FALL] = {&se_rock_fall,                 14, 14},
    [SE_UNK_141] = {&se_unk_141,                   6,  6 },
    [SE_UNK_142] = {&se_unk_142,                   6,  6 },
    [SE_UNK_143] = {&se_unk_143,                   6,  6 },
    [SE_UNK_144] = {&se_unk_144,                   7,  7 },
    [SE_CLAVEKER_ATK] = {&se_claveker_atk,              4,  4 },
    [SE_GALLISNI_ATK] = {&se_gallisni_atk,              7,  7 },
    [SE_UNK_147] = {&se_unk_147,                   4,  4 },
    [SE_RBASE_DOOR_OPEN] = {&se_rbase_door_open,           10, 10},
    [SE_RBASE_DOOR_CLOSE] = {&se_rbase_door_close,          10, 10},
    [SE_TELEPORT] = {&se_teleport,                  4,  4 },
    [BGM_MISSION_INSTRUCTION] = {&bgm_mission_instruction,      0,  0 },
    [SE_UNK_14c] = {&se_unk_14c,                   3,  3 },
    [SE_UNK_14d] = {&se_unk_14d,                   10, 10},
    [SE_FLOPPER_EXPLODE] = {&se_flopper_explode,           2,  2 },
    [SE_UNK_14f] = {&se_unk_14f,                   2,  2 },
};

static const u8 sDummySongHeader[4] = {0};  // 0x08110290

// 音色 (voicegroup) が使う波形データ, 先頭 16 バイトは WaveData のヘッダ
const u8 DirectSoundWaveData_unk_08110294[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08110294.bin");
const u8 DirectSoundWaveData_unk_08110c24[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08110c24.bin");
const u8 DirectSoundWaveData_unk_08110e88[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08110e88.bin");
const u8 DirectSoundWaveData_unk_08113154[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08113154.bin");
const u8 DirectSoundWaveData_unk_08113840[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08113840.bin");
const u8 DirectSoundWaveData_unk_08114c1c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08114c1c.bin");
const u8 DirectSoundWaveData_unk_08115430[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08115430.bin");
const u8 DirectSoundWaveData_unk_08117e68[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08117e68.bin");
const u8 DirectSoundWaveData_unk_081182f4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081182f4.bin");
const u8 DirectSoundWaveData_unk_08119ae8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08119ae8.bin");
const u8 DirectSoundWaveData_unk_0811a730[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0811a730.bin");
const u8 DirectSoundWaveData_unk_0811b9ac[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0811b9ac.bin");
const u8 DirectSoundWaveData_unk_08122690[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08122690.bin");
const u8 DirectSoundWaveData_unk_081233b0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081233b0.bin");
const u8 DirectSoundWaveData_unk_081239a8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081239a8.bin");
const u8 DirectSoundWaveData_unk_0812548c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0812548c.bin");
const u8 DirectSoundWaveData_unk_08126dc4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08126dc4.bin");
const u8 DirectSoundWaveData_unk_08128358[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08128358.bin");
const u8 DirectSoundWaveData_unk_0812944c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0812944c.bin");
const u8 DirectSoundWaveData_unk_0812a598[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0812a598.bin");
const u8 DirectSoundWaveData_unk_0812d018[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0812d018.bin");
const u8 DirectSoundWaveData_unk_0812e01c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0812e01c.bin");
const u8 DirectSoundWaveData_unk_0812fa98[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0812fa98.bin");
const u8 DirectSoundWaveData_unk_081314ac[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081314ac.bin");
const u8 DirectSoundWaveData_unk_08132a30[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08132a30.bin");
const u8 DirectSoundWaveData_unk_08134538[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08134538.bin");
const u8 DirectSoundWaveData_unk_08135460[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08135460.bin");
const u8 DirectSoundWaveData_unk_08135df4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08135df4.bin");
const u8 DirectSoundWaveData_unk_081371c4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081371c4.bin");
const u8 DirectSoundWaveData_unk_08137d38[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08137d38.bin");
const u8 DirectSoundWaveData_unk_08139c10[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08139c10.bin");
const u8 DirectSoundWaveData_unk_0813a868[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0813a868.bin");
const u8 DirectSoundWaveData_unk_0813acb8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0813acb8.bin");
const u8 DirectSoundWaveData_unk_0813b20c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0813b20c.bin");
const u8 DirectSoundWaveData_unk_0813c44c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0813c44c.bin");
const u8 DirectSoundWaveData_unk_0813dabc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0813dabc.bin");
const u8 DirectSoundWaveData_unk_08141fa0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08141fa0.bin");
const u8 DirectSoundWaveData_unk_08143110[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08143110.bin");
const u8 DirectSoundWaveData_unk_08143d90[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08143d90.bin");
const u8 DirectSoundWaveData_unk_0814508c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0814508c.bin");
const u8 DirectSoundWaveData_unk_08145da4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08145da4.bin");
const u8 DirectSoundWaveData_unk_08148eb8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08148eb8.bin");
const u8 DirectSoundWaveData_unk_0814c8a0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0814c8a0.bin");
const u8 DirectSoundWaveData_unk_081501c8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081501c8.bin");
const u8 DirectSoundWaveData_unk_0815a450[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0815a450.bin");
const u8 DirectSoundWaveData_unk_0815ace4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0815ace4.bin");
const u8 DirectSoundWaveData_unk_0815b6c4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0815b6c4.bin");
const u8 DirectSoundWaveData_unk_0815d274[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0815d274.bin");
const u8 DirectSoundWaveData_unk_0815e2cc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0815e2cc.bin");
const u8 DirectSoundWaveData_unk_0815f970[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0815f970.bin");
const u8 DirectSoundWaveData_unk_08160ea4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08160ea4.bin");
const u8 DirectSoundWaveData_unk_08161738[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08161738.bin");
const u8 DirectSoundWaveData_unk_0816390c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0816390c.bin");
const u8 DirectSoundWaveData_unk_08166950[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08166950.bin");
const u8 DirectSoundWaveData_unk_081683d0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081683d0.bin");
const u8 DirectSoundWaveData_unk_08169a80[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08169a80.bin");
const u8 DirectSoundWaveData_unk_0816a764[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0816a764.bin");
const u8 DirectSoundWaveData_unk_0816b794[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0816b794.bin");
const u8 DirectSoundWaveData_unk_0816e040[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0816e040.bin");
const u8 DirectSoundWaveData_unk_081702e8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081702e8.bin");
const u8 DirectSoundWaveData_unk_081735f0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081735f0.bin");
const u8 DirectSoundWaveData_unk_08174ca0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08174ca0.bin");
const u8 DirectSoundWaveData_unk_0817595c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0817595c.bin");
const u8 DirectSoundWaveData_unk_08176c20[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08176c20.bin");
const u8 DirectSoundWaveData_unk_08178940[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08178940.bin");
const u8 DirectSoundWaveData_unk_0817b640[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0817b640.bin");
const u8 DirectSoundWaveData_unk_0817c708[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0817c708.bin");
const u8 DirectSoundWaveData_unk_0817dae8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0817dae8.bin");
const u8 DirectSoundWaveData_unk_0817f1bc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0817f1bc.bin");
const u8 DirectSoundWaveData_unk_0818343c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0818343c.bin");
const u8 DirectSoundWaveData_unk_0818508c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0818508c.bin");
const u8 DirectSoundWaveData_unk_08187bf0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08187bf0.bin");
const u8 DirectSoundWaveData_unk_08189378[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08189378.bin");
const u8 DirectSoundWaveData_unk_0818ac48[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0818ac48.bin");
const u8 DirectSoundWaveData_unk_0818e210[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0818e210.bin");
const u8 DirectSoundWaveData_unk_0818f1f4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0818f1f4.bin");
const u8 DirectSoundWaveData_unk_08190f1c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08190f1c.bin");
const u8 DirectSoundWaveData_unk_081924bc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081924bc.bin");
const u8 DirectSoundWaveData_unk_081969c0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081969c0.bin");
const u8 DirectSoundWaveData_unk_08197938[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08197938.bin");
const u8 DirectSoundWaveData_unk_08198864[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08198864.bin");
const u8 DirectSoundWaveData_unk_0819a3c8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0819a3c8.bin");
const u8 DirectSoundWaveData_unk_0819c514[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0819c514.bin");
const u8 DirectSoundWaveData_unk_0819d6d8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0819d6d8.bin");
const u8 DirectSoundWaveData_unk_081a04c8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081a04c8.bin");
const u8 DirectSoundWaveData_unk_081a12e4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081a12e4.bin");
const u8 DirectSoundWaveData_unk_081a2ee4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081a2ee4.bin");
const u8 DirectSoundWaveData_unk_081a4af0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081a4af0.bin");
const u8 DirectSoundWaveData_unk_081a71f8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081a71f8.bin");
const u8 DirectSoundWaveData_unk_081a91ac[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081a91ac.bin");
const u8 DirectSoundWaveData_unk_081a9e24[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081a9e24.bin");
const u8 DirectSoundWaveData_unk_081aafc4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081aafc4.bin");
const u8 DirectSoundWaveData_unk_081ac48c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081ac48c.bin");
const u8 DirectSoundWaveData_unk_081ade90[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081ade90.bin");
const u8 DirectSoundWaveData_unk_081b23c4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081b23c4.bin");
const u8 DirectSoundWaveData_unk_081b4a2c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081b4a2c.bin");
const u8 DirectSoundWaveData_unk_081b57f0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081b57f0.bin");
const u8 DirectSoundWaveData_unk_081b66d8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081b66d8.bin");
const u8 DirectSoundWaveData_unk_081b9144[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081b9144.bin");
const u8 DirectSoundWaveData_unk_081bb7bc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081bb7bc.bin");
const u8 DirectSoundWaveData_unk_081be04c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081be04c.bin");
const u8 DirectSoundWaveData_unk_081c1a30[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081c1a30.bin");
const u8 DirectSoundWaveData_unk_081c320c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081c320c.bin");
const u8 DirectSoundWaveData_unk_081c3e54[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081c3e54.bin");
const u8 DirectSoundWaveData_unk_081c7a64[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081c7a64.bin");
const u8 DirectSoundWaveData_unk_081c97e0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081c97e0.bin");
const u8 DirectSoundWaveData_unk_081cbd58[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081cbd58.bin");
const u8 DirectSoundWaveData_unk_081cdfa8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081cdfa8.bin");
const u8 DirectSoundWaveData_unk_081d1640[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081d1640.bin");
const u8 DirectSoundWaveData_unk_081d550c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081d550c.bin");
const u8 DirectSoundWaveData_unk_081d6540[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081d6540.bin");
const u8 DirectSoundWaveData_unk_081d6c70[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081d6c70.bin");
const u8 DirectSoundWaveData_unk_081d9f1c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081d9f1c.bin");
const u8 DirectSoundWaveData_unk_081de3ec[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081de3ec.bin");
const u8 DirectSoundWaveData_unk_081e2060[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081e2060.bin");
const u8 DirectSoundWaveData_unk_081e3bf0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081e3bf0.bin");
const u8 DirectSoundWaveData_unk_081e87e8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081e87e8.bin");
const u8 DirectSoundWaveData_unk_081ed10c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081ed10c.bin");
const u8 DirectSoundWaveData_unk_081f1bf0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081f1bf0.bin");
const u8 DirectSoundWaveData_unk_081f3220[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081f3220.bin");
const u8 DirectSoundWaveData_unk_081f4cb8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081f4cb8.bin");
const u8 DirectSoundWaveData_unk_081f675c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081f675c.bin");
const u8 DirectSoundWaveData_unk_081fbaf0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081fbaf0.bin");
const u8 DirectSoundWaveData_unk_081fcc90[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_081fcc90.bin");
const u8 DirectSoundWaveData_unk_08200260[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08200260.bin");
const u8 DirectSoundWaveData_unk_0820195c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0820195c.bin");
const u8 DirectSoundWaveData_unk_082066d8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082066d8.bin");
const u8 DirectSoundWaveData_unk_0820b9dc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0820b9dc.bin");
const u8 DirectSoundWaveData_unk_08212ca4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08212ca4.bin");
const u8 DirectSoundWaveData_unk_08216898[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08216898.bin");
const u8 DirectSoundWaveData_unk_0821a5ac[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0821a5ac.bin");
const u8 DirectSoundWaveData_unk_08220d20[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08220d20.bin");
const u8 DirectSoundWaveData_unk_0822171c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0822171c.bin");
const u8 DirectSoundWaveData_unk_08222680[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08222680.bin");
const u8 DirectSoundWaveData_unk_08223c34[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08223c34.bin");
const u8 DirectSoundWaveData_unk_082245c4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082245c4.bin");
const u8 DirectSoundWaveData_unk_0822a250[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0822a250.bin");
const u8 DirectSoundWaveData_unk_0822e24c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0822e24c.bin");
const u8 DirectSoundWaveData_unk_08231c60[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08231c60.bin");
const u8 DirectSoundWaveData_unk_0823856c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0823856c.bin");
const u8 DirectSoundWaveData_unk_08238d74[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08238d74.bin");
const u8 DirectSoundWaveData_unk_0823c4d4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0823c4d4.bin");
const u8 DirectSoundWaveData_unk_0823e9f8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0823e9f8.bin");
const u8 DirectSoundWaveData_unk_082410fc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082410fc.bin");
const u8 DirectSoundWaveData_unk_08245c38[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08245c38.bin");
const u8 DirectSoundWaveData_unk_0824c608[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0824c608.bin");
const u8 DirectSoundWaveData_unk_0824e3cc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0824e3cc.bin");
const u8 DirectSoundWaveData_unk_08250490[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08250490.bin");
const u8 DirectSoundWaveData_unk_0825403c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0825403c.bin");
const u8 DirectSoundWaveData_unk_08255ac0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08255ac0.bin");
const u8 DirectSoundWaveData_unk_08257794[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08257794.bin");
const u8 DirectSoundWaveData_unk_0825b8d8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0825b8d8.bin");
const u8 DirectSoundWaveData_unk_0825dbbc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0825dbbc.bin");
const u8 DirectSoundWaveData_unk_08261a54[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08261a54.bin");
const u8 DirectSoundWaveData_unk_08264088[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08264088.bin");
const u8 DirectSoundWaveData_unk_0826602c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0826602c.bin");
const u8 DirectSoundWaveData_unk_0826908c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0826908c.bin");
const u8 DirectSoundWaveData_unk_082695cc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082695cc.bin");
const u8 DirectSoundWaveData_unk_0826b4f8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0826b4f8.bin");
const u8 DirectSoundWaveData_unk_0826e5ec[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0826e5ec.bin");
const u8 DirectSoundWaveData_unk_08271668[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08271668.bin");
const u8 DirectSoundWaveData_unk_082732e4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082732e4.bin");
const u8 DirectSoundWaveData_unk_08276988[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08276988.bin");
const u8 DirectSoundWaveData_unk_08278b44[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08278b44.bin");
const u8 DirectSoundWaveData_unk_082795d8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082795d8.bin");
const u8 DirectSoundWaveData_unk_0827aa18[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0827aa18.bin");
const u8 DirectSoundWaveData_unk_0827bf30[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0827bf30.bin");
const u8 DirectSoundWaveData_unk_0827dd14[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0827dd14.bin");
const u8 DirectSoundWaveData_unk_0827f8ac[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0827f8ac.bin");
const u8 DirectSoundWaveData_unk_0828220c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0828220c.bin");
const u8 DirectSoundWaveData_unk_08283898[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08283898.bin");
const u8 DirectSoundWaveData_unk_08285014[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08285014.bin");
const u8 DirectSoundWaveData_unk_08286ec8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08286ec8.bin");
const u8 DirectSoundWaveData_unk_082890b8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082890b8.bin");
const u8 DirectSoundWaveData_unk_0828bc88[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0828bc88.bin");
const u8 DirectSoundWaveData_unk_0828cde0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0828cde0.bin");
const u8 DirectSoundWaveData_unk_0828e6d8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0828e6d8.bin");
const u8 DirectSoundWaveData_unk_08290124[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08290124.bin");
const u8 DirectSoundWaveData_unk_08290cbc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08290cbc.bin");
const u8 DirectSoundWaveData_unk_08291b24[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08291b24.bin");
const u8 DirectSoundWaveData_unk_08293e94[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08293e94.bin");
const u8 DirectSoundWaveData_unk_0829706c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0829706c.bin");
const u8 DirectSoundWaveData_unk_0829d180[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0829d180.bin");
const u8 DirectSoundWaveData_unk_082a0a44[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082a0a44.bin");
const u8 DirectSoundWaveData_unk_082a2424[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082a2424.bin");
const u8 DirectSoundWaveData_unk_082a4dd8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082a4dd8.bin");
const u8 DirectSoundWaveData_unk_082a6f40[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082a6f40.bin");
const u8 DirectSoundWaveData_unk_082a7ef4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082a7ef4.bin");
const u8 DirectSoundWaveData_unk_082a8a6c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082a8a6c.bin");
const u8 DirectSoundWaveData_unk_082ab314[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082ab314.bin");
const u8 DirectSoundWaveData_unk_082ada38[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082ada38.bin");
const u8 DirectSoundWaveData_unk_082aff20[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082aff20.bin");
const u8 DirectSoundWaveData_unk_082b24ac[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082b24ac.bin");
const u8 DirectSoundWaveData_unk_082b4314[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082b4314.bin");
const u8 DirectSoundWaveData_unk_082b7874[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082b7874.bin");
const u8 DirectSoundWaveData_unk_082b94c4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082b94c4.bin");
const u8 DirectSoundWaveData_unk_082ba04c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082ba04c.bin");
const u8 DirectSoundWaveData_unk_082badcc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082badcc.bin");
const u8 DirectSoundWaveData_unk_082bbf8c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082bbf8c.bin");
const u8 DirectSoundWaveData_unk_082bd6f8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082bd6f8.bin");
const u8 DirectSoundWaveData_unk_082be9fc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082be9fc.bin");
const u8 DirectSoundWaveData_unk_082c0e1c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082c0e1c.bin");
const u8 DirectSoundWaveData_unk_082c2494[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082c2494.bin");
const u8 DirectSoundWaveData_unk_082c5820[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082c5820.bin");
const u8 DirectSoundWaveData_unk_082c8c64[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082c8c64.bin");
const u8 DirectSoundWaveData_unk_082c8dbc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082c8dbc.bin");
const u8 DirectSoundWaveData_unk_082ca484[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082ca484.bin");
const u8 DirectSoundWaveData_unk_082cc434[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082cc434.bin");
const u8 DirectSoundWaveData_unk_082ce0c4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082ce0c4.bin");
const u8 DirectSoundWaveData_unk_082d03e4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082d03e4.bin");
const u8 DirectSoundWaveData_unk_082d33d4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082d33d4.bin");
const u8 DirectSoundWaveData_unk_082d6444[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082d6444.bin");
const u8 DirectSoundWaveData_unk_082d7b98[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082d7b98.bin");
const u8 DirectSoundWaveData_unk_082d9060[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082d9060.bin");
const u8 DirectSoundWaveData_unk_082d9ee8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082d9ee8.bin");
const u8 DirectSoundWaveData_unk_082db714[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082db714.bin");
const u8 DirectSoundWaveData_unk_082dcee0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082dcee0.bin");
const u8 DirectSoundWaveData_unk_082ded00[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082ded00.bin");
const u8 DirectSoundWaveData_unk_082e0dfc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082e0dfc.bin");
const u8 DirectSoundWaveData_unk_082e3a38[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082e3a38.bin");
const u8 DirectSoundWaveData_unk_082e5ddc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082e5ddc.bin");
const u8 DirectSoundWaveData_unk_082e682c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082e682c.bin");
const u8 DirectSoundWaveData_unk_082e8da0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082e8da0.bin");
const u8 DirectSoundWaveData_unk_082e97d0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082e97d0.bin");
const u8 DirectSoundWaveData_unk_082eaa24[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082eaa24.bin");
const u8 DirectSoundWaveData_unk_082eba40[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082eba40.bin");
const u8 DirectSoundWaveData_unk_082ed794[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082ed794.bin");
const u8 DirectSoundWaveData_unk_082ee0c4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082ee0c4.bin");
const u8 DirectSoundWaveData_unk_082f082c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082f082c.bin");
const u8 DirectSoundWaveData_unk_082f21d8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082f21d8.bin");
const u8 DirectSoundWaveData_unk_082f41a8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082f41a8.bin");
const u8 DirectSoundWaveData_unk_082f50c0[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082f50c0.bin");
const u8 DirectSoundWaveData_unk_082f73dc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082f73dc.bin");
const u8 DirectSoundWaveData_unk_082f8634[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082f8634.bin");
const u8 DirectSoundWaveData_unk_082f9214[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082f9214.bin");
const u8 DirectSoundWaveData_unk_082fa094[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082fa094.bin");
const u8 DirectSoundWaveData_unk_082fc464[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082fc464.bin");
const u8 DirectSoundWaveData_unk_082fe94c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082fe94c.bin");
const u8 DirectSoundWaveData_unk_082ff658[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_082ff658.bin");
const u8 DirectSoundWaveData_unk_0830017c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0830017c.bin");
const u8 DirectSoundWaveData_unk_083010a4[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_083010a4.bin");
const u8 DirectSoundWaveData_unk_08302ba8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08302ba8.bin");
const u8 DirectSoundWaveData_unk_08304d4c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08304d4c.bin");
const u8 DirectSoundWaveData_unk_08305e30[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08305e30.bin");
const u8 DirectSoundWaveData_unk_083077d8[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_083077d8.bin");
const u8 DirectSoundWaveData_unk_08309a84[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08309a84.bin");
const u8 DirectSoundWaveData_unk_0830a800[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0830a800.bin");
const u8 DirectSoundWaveData_unk_08312b68[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08312b68.bin");
const u8 DirectSoundWaveData_unk_08314f1c[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08314f1c.bin");
const u8 DirectSoundWaveData_unk_08316548[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08316548.bin");
const u8 DirectSoundWaveData_unk_08318644[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08318644.bin");
const u8 DirectSoundWaveData_unk_08319f40[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08319f40.bin");
const u8 DirectSoundWaveData_unk_0831c184[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0831c184.bin");
const u8 DirectSoundWaveData_unk_0831d4fc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0831d4fc.bin");
const u8 DirectSoundWaveData_unk_0831e9dc[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_0831e9dc.bin");
const u8 DirectSoundWaveData_unk_08322e60[] ALIGNED(4) = INCBIN_U8("sound/direct_sound_samples/unk_08322e60.bin");
