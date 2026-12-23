/* Playing sounds and music: what sound.cc has for the other files. */
#ifndef AUDIO_HH
#define AUDIO_HH
#include "types.hh"

extern "C" {
/* The options: 1 or 2 for stereo; volumes 0 to 4. */
extern u8 stereo asm("D_800A607E"), effectVolume asm("D_800A607F"), musicVolume asm("D_800A6080");
void InitSPUDefaults();
void UploadAudioToSPU(u32 *data, u16 *settings, s32 size);
void PopSPUUploadBlock();
void SetGameMode(u8 mode);
s32 PlaySoundEffect(u32 id, s32 pan, u8 force);
s32 PlayGameSoundById(u16 number, s32 pan);
void StopSPUVoice(s32 voice);
void StopAllSPUVoices();
void SetVoicePanning(s32 voice, s32 pan);
void StartCDAudioForLevel(u8 level, s32 stage);
void StopCDStreaming();
void SaveAndMuteAllVoicePitches();
void ResumeAllVoicePitches();
void SetStereoMode(u8 mode);
void SetReverbLevel(u8 level);
void SetAudioVolume(u8 level);
void TickCDStreamBuffer();
}

#endif
