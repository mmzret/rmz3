#ifndef __INCLUDE_SOUND_H__
#define __INCLUDE_SOUND_H__

#include "types.h"

// Sound API

void StopAllMusics(void);
void TurnDownBGM(void);
void TurnUpBGM(void);
void PlayBGM(SoundID n);
void FadeOutBGM(SoundID n);
bool32 _isSoundPlaying(SoundID n);
s16 PlaySound(SoundID id);
void StopSound(s16 n);
void FadeOutSound(SoundIDs16 n, u16 frames);
bool32 isSoundPlaying(SoundID n);
void SetStageNoiseVolume(SoundID n);

#endif  // __INCLUDE_SOUND_H__
