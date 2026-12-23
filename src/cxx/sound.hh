/*
 * Sound effects: the sounds loaded in the sound chip, and Sony's structures
 * for setting it up. sound_effects.cc plays them.
 */
#ifndef SOUND_HH
#define SOUND_HH
#include "types.hh"
#include "audio.hh"

/* flags 0xF00: how often it plays. 100 = 1 in 4, 200 = 2 in 4, 400 = 3 in 4. */
struct Sound { u32 id, address; s16 volume; u16 flags; };
/* The sounds of one file, loaded together. */
struct Bank { s32 address, size; u16 sounds; };

struct Volume {
    s16 left, right;
    void Set(s16 volume, s16 at) asm("CalculateStereoVolume");
};
struct ExtAttr { Volume volume; s32 reverb, mix; };
struct CommonAttr { u32 mask; Volume main, mode, now; ExtAttr cd, ext; };
struct VoiceAttr {
    u32 voice, mask; Volume volume, mode, now; u16 pitch, note, sampleNote; s16 envelope; u32 address, loop;
    s32 attackMode, sustainMode, releaseMode; u16 attack, decay, sustain, release, sustainLevel, adsr1, adsr2;
};

extern "C" {
extern Sound sounds[] asm("D_8009CC60");
extern Bank banks[] asm("D_8009CFA8");
extern u8 voiceSounds[24] asm("D_8009CC18"); /* which sound each voice plays */
extern VoiceAttr voiceAttr asm("D_8009D1F8");
void SpuSetKey(s32 on, u32 voices);
void SsUtReverbOff();
void SpuSetCommonAttr(CommonAttr *a);
void SpuSetTransferMode(s32 mode);
void SpuSetTransferStartAddr(u32 a);
void SpuRead(void *p, u32 size);
void SpuIsTransferCompleted(s32 wait);
void SpuQuit();
void SpuSetCommonCDVolume(s16 left, s16 right);
void SpuSetVoiceVolume(s32 voice, s16 left, s16 right);
void SpuGetVoicePitch(s32 voice, u16 *pitch);
void SpuSetVoicePitch(s32 voice, u16 pitch);
s32 SpuGetKeyStatus(u32 voices);
void SpuSetVoiceAttr(VoiceAttr *a);
}

#endif
